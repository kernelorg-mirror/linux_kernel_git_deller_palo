/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <errno.h>
#include <unistd.h>
#include <assert.h>
#include <fcntl.h>
#include <string.h>
#include "load.h"
#include "palo.h"

static const char Id[] = "$Id: palo.c,v 1.3 2000/03/10 18:52:41 bame Exp $";

/* compute the sum of words in an 4-byte aligned region */
int
checksum(void *p, size_t len)
{
    int xsum = 0;
    int *x = (int *)p;
    int i;

    if (0) printf("checksum(%p, %u) = ", p, len);
    len /= 4;

    for (i = 0; i < len; i++)
    {
	xsum += __be32_to_cpu(x[i]);
    }

    if (0) printf("0x%08x\n", xsum);

    return (xsum);
}

int
check_bootloader(int media, int line)
{
    struct firstblock f;
    int ipl_words;
    int xsum;
    unsigned int *ipl;

    printf("check_bootloader %d\n", line);

    STRUCTREAD(media, f, 0);

    if (f.lifmagic0 != 0x80 || f.lifmagic1 != 0x00)
    {
	fprintf(stderr, "0x%x 0x%x\n", f.lifmagic0, f.lifmagic1);
	error(6, "LIF header");
    }

    if (__be32_to_cpu(f.ipl_addr) < 2048 ||
	(__be32_to_cpu(f.ipl_addr) % 2048) != 0)
	error(6, "ipl_addr");

    if (__be32_to_cpu(f.ipl_size) <= 0 ||
	__be32_to_cpu(f.ipl_size) >= 256 * 1024 ||
	(__be32_to_cpu(f.ipl_size) % 2048) != 0)
	error(6, "ipl_size");

    if (__be32_to_cpu(f.ipl_entry) >= __be32_to_cpu(f.ipl_size) ||
	__be32_to_cpu(f.ipl_entry) < 0 ||
	(__be32_to_cpu(f.ipl_entry) % 4) != 0)
	error(6, "ipl_entry");

    ipl_words = __be32_to_cpu(f.ipl_size) / sizeof ipl[0];

    /* seekread the IPL */
    ipl = calloc(ipl_words, sizeof ipl[0]);

    /* would be a good idea to check this call? */
    seekread(media, (char *)ipl, __be32_to_cpu(f.ipl_size),
	__be32_to_cpu(f.ipl_addr));

    /* calculate xsum */
    xsum = checksum(ipl, __be32_to_cpu(f.ipl_size));

    if (xsum != 0)
    {
	fprintf(stderr, "calculated xsum 0x%x got 0x%x\n",
		-xsum, ipl[ipl_words - 1]);
	xsum -= __be32_to_cpu(ipl[ipl_words - 1]);
	fprintf(stderr, "calculated xsum 0x%x got 0x%x\n",
		-xsum, ipl[ipl_words - 1]);
	exit(2);
    }

    printf("ipl: addr %d size %d entry 0x%x",
	f.ipl_addr, f.ipl_size, f.ipl_entry);

    if (strncmp(f.palomagic, PALOMAGIC, 4) != 0)
    {
	error(6, "bad magic");
    }

    if (f.version != PALOHDRVERSION)
    {
	fprintf(stderr, "Warning!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n"
			"Boot loader header version is %d, I only know how\n"
			"to handle version %d.  It MIGHT work anyway.\n",
			f.version, PALOHDRVERSION);
    }

    printf(" ko %d ksz %d rdo %d rdsz %d\n<%s>\n",
	f.kern_offset, f.kern_sz,
	f.rd_offset, f.rd_sz,
	f.cmdline);

    return 1;
}


/* maximum allowed HP boot loader (IPL) size */
#define MAXBLSIZE (256 * 1024)

unsigned
write_bootloader(int media, int bootloader,
	unsigned where,
	unsigned f0end,
	struct firstblock *f)
{
    size_t rblsize;		/* sector-rounded boot loader size */
    struct loadable loadable;
    int xsum1;
    void *blimage;
    int r;

    memset(&loadable, 0, sizeof loadable);

    r = prepare_loadable(bootloader, &loadable);
    if (!r)
	error(12);

    rblsize = loadable.size + 4;
    rblsize = (rblsize + FW_BLOCKSIZE - 1) & ~ (FW_BLOCKSIZE - 1);

    if (0) printf("ipl size %d rounded %d\n", loadable.size, rblsize);

    /* IPL max size is 256k */
    if (rblsize > MAXBLSIZE)
	error(5, loadable.size);

    /* make sure max size boot loader would fit */
    if (where + MAXBLSIZE >= f0end)
	error(9);

    /* load the boot loader into RAM */
    blimage = (void *)calloc(1, MAXBLSIZE);
    assert(blimage != NULL);
    if (!load_loadable(blimage, bootloader, &loadable))
	error(13);

    /* checksum it */
    xsum1 = checksum(blimage, loadable.size);

    /* write checksum into RAM */
    ((int *)blimage)[loadable.size / 4] = __be32_to_cpu(-xsum1);

    if (0) printf("XS1 0x%x XS2 0x%x\n", xsum1,
	    checksum(blimage, loadable.size + 4));

    /* write it out */
    seekwrite(media, blimage, rblsize, where);
    close(bootloader);

    f->ipl_addr = __cpu_to_be32(where);
    f->ipl_size = __cpu_to_be32(rblsize);
    /* entry point relative to where IPL is loaded in RAM by firmware */
    f->ipl_entry = __cpu_to_be32(loadable.entry - loadable.first);

    STRUCTWRITE(media, *f, 0);

    check_bootloader(media, __LINE__);

    free(blimage);
    return where + rblsize;
}

unsigned
write_kernel(int media, int kernel, unsigned where, unsigned end,
	struct firstblock *f)
{
    /* always allow max size boot loader */
    f->kern_offset = __cpu_to_be32(where);
    f->kern_sz = __cpu_to_be32(fsize(kernel));

    if (__be32_to_cpu(f->kern_sz) + where >= end)
	error(14, "kernel");
    lseek(media, __be32_to_cpu(f->kern_offset), SEEK_SET);
    return where + cat(media, kernel);
}

unsigned
write_ramdisk(int media, int rd, unsigned where, unsigned end,
	struct firstblock *f)
{
    /* always allow max size boot loader */
    f->rd_offset = __cpu_to_be32(where);
    f->rd_sz = __cpu_to_be32(fsize(rd));

    if (__be32_to_cpu(f->rd_sz) + where >= end)
	error(14, "ramdisk");

    lseek(media, __be32_to_cpu(f->rd_offset), SEEK_SET);
    where += cat(media, rd);

    return where;
}

/* assumes the previous contents of the file are to be overwritten, */
/* that kernel and bootloader are valid file pointers, and that */
/* commandline will fit given size in fixed_pm. */
void
do_sequential(int media, int kernel,
	const char *commandline, int bootloader, int ramdisk)
{
    struct firstblock f;
    /* always load IPL at second 2k block on sequential media */
    int where = 1 * FW_BLOCKSIZE;
    unsigned end = 10 * 1024 * 1024;

    /* must have a boot loader for initialization */
    assert(bootloader != -1);
    assert(kernel != -1);

    memset(&f, 0, sizeof f);
    f.lifmagic0 = 0x80;
    f.lifmagic1 = 0x00;
    strcpy(f.palomagic, PALOMAGIC);
    f.version = PALOHDRVERSION;
    f.kern_offset = f.kern_sz = 0;
    f.rd_offset = f.rd_sz = 0;

    /* Update the boot loader, ignore size in this case */
    where = write_bootloader(media, bootloader, where, end, &f);

    where = write_kernel(media, kernel, where, end, &f);

    if (ramdisk != -1)
	where = write_ramdisk(media, ramdisk, where, end, &f);

    /* write some padding to the 2k boundary */
    write(media, &f, FW_BLOCKSIZE - (where % FW_BLOCKSIZE));

    if (commandline != 0)
	strcpy(f.cmdline, commandline);

    STRUCTWRITE(media, f, 0);

    check_bootloader(media, __LINE__);
}

#define KSIZE (2 * 1024 * 1024)

void
do_randomaccess(int init, int media, int kernel,
	const char *commandline, int bootloader, int ramdisk,
	unsigned f0start, unsigned f0length)
{
    struct firstblock f;
    int bstart = 0;

    if (0) printf("do_ra(%d, %d, %d, '%s', %d, %d, %u, %u)\n",
	init, media, kernel, commandline, bootloader, ramdisk, f0start,
	f0length);

    assert((f0start % 512) == 0);


    /* figure out where the boot loader should be */
    /* f0start is a sector (512-byte) multiple.  IPL must be aligned 2k */
    bstart = (f0start + 2047) & ~2047;

    if (init)
    {
	/* initialize a partitioned medium */
	unsigned where = bstart;
	unsigned end = f0start + f0length;

	/* must have a boot loader for initialization */
	assert(bootloader != -1);

	STRUCTREAD(media, f, 0);
	f.lifmagic0 = 0x80;
	f.lifmagic1 = 0x00;
	strcpy(f.palomagic, PALOMAGIC);
	f.version = PALOHDRVERSION;
	f.kern_offset = f.kern_sz = 0;
	f.rd_offset = f.rd_sz = 0;

	/* Update the boot loader, ignore size in this case */
	write_bootloader(media, bootloader, where, end, &f);

	where += MAXBLSIZE;

	if (kernel != -1)
	{
	    unsigned p, ksize;
	    p = write_kernel(media, kernel, where, end, &f);

	    ksize = p - where;

	    /* allow for bigger kernels */
	    if (ksize < KSIZE)
		ksize = KSIZE;

	    where = p;
	}

	if (ramdisk != -1)
	    where = write_ramdisk(media, ramdisk, where, end, &f);

	if (commandline != 0)
	    strcpy(f.cmdline, commandline);

	STRUCTWRITE(media, f, 0);
    }
    else	/* update */
    {
	unsigned end = f0start + f0length;

	/* make sure we have a good bootloader on there now */
	check_bootloader(media, __LINE__);

	/* update a partitioned medium */
	STRUCTREAD(media, f, 0);

	if (bootloader != -1)
	{
	    write_bootloader(media, bootloader, bstart, __be32_to_cpu(f.kern_offset), &f);
	}

	if (kernel != -1)
	{
	    write_kernel(media, kernel, __be32_to_cpu(f.kern_offset),
		__be32_to_cpu(f.rd_offset), &f);
	}

	if (ramdisk != -1)
	{
	    write_ramdisk(media, ramdisk, __be32_to_cpu(f.rd_offset), end, &f);
	}

	if (commandline != 0)
	    strcpy(f.cmdline, commandline);

	STRUCTWRITE(media, f, 0);
    }

    check_bootloader(media, __LINE__);
}

int
main(int argc, char *argv[])
{
    int c;
    int sequential = 0;
    int bootloader = -1;
    int kernel = -1;
    char *commandline = 0;
    int media = -1;
    int ramdisk = -1;
    char *medianame = NULL;
    int init = 0;
    extern char *bld_info;

    assert(sizeof (struct firstblock) == 2048);
    {
	struct firstblock f;
	assert((unsigned)&f.kern_offset - (unsigned)&f == 8);
    }

    fputs("palo version " PALOVERSION " ", stdout);
    puts(bld_info);

    while ((c = getopt(argc, argv, "sb:k:c:r:I")) != EOF)
    {
	switch(c)
	{
	case 'I':
	    init++;
	    break;
	case 's':
	    sequential++;
	    break;
	case 'b':
	    if ((bootloader = open(optarg, O_RDONLY)) == -1)
	    {
		perror(optarg);
		return 2;
	    }
	    break;
	case 'k':
	    if ((kernel = open(optarg, O_RDONLY)) == -1)
	    {
		perror(optarg);
		return 2;
	    }
	    break;
	case 'r':
	    if ((ramdisk = open(optarg, O_RDONLY)) == -1)
	    {
		perror(optarg);
		return 2;
	    }
	    break;
	case 'c':
	    commandline = optarg;
	    if (strlen(commandline) > 255)
		error(3);
	    break;
	default:
	    error(0, argv[0]);
	    break;
	}
    }

    if (optind >= argc)
    {
	error(0, argv[0]);
    }

    medianame = argv[optind];

    if (sequential)
    {
	if ((media = open(medianame, O_RDWR|O_CREAT, 0666)) == -1)
	{
	    perror(medianame);
	    return 2;
	}
	if (kernel == NULL || bootloader == NULL)
	{
	    return 2;
	}
	do_sequential(media, kernel, commandline, bootloader, ramdisk);
    }
    else
    {
	struct diskpartition ptab[MAXPARTS];
	int partitioned;
	int f0;

	memset(ptab, 0, sizeof ptab);

	/* non-sequential boot creation requires a file/device */
	if ((media = open(medianame, O_RDWR)) == -1)
	{
	    perror(medianame);
	    if (errno == ENOENT)	/* file probably doesn't exist */
	    {
		error(1);
	    }
	    return 2;
	}

	/* it better have a partition table too... */
	partitioned = load_partitions(media, ptab, MAXPARTS);
	if (!partitioned)
	{
	    error(10);
	}

	/* find the F0 partition */
	for (f0 = 0; f0 < MAXPARTS; f0++)
	{
	    if (ptab[f0].id == 0xf0)
		break;
	}
	if (ptab[f0].id != 0xf0)
	    error(11);

	printf("F0 partition start sector %d length %d\n",
		ptab[f0].start, ptab[f0].length);

	do_randomaccess(init, media, kernel, commandline, bootloader,
	    ramdisk, ptab[f0].start * 512, ptab[f0].length * 512);
    }

    fsync(media);
    close(media);

    return 0;
}
