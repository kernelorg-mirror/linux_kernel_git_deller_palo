/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include <stddef.h>
#include "bootloader.h"
#include <linux/time.h>
#include <asm/byteorder.h>
#include "load.h"

int Debug = 0;

void flush_data_cache(char *start, size_t length)
{
    char *end = start + length;

    do
    {
	asm volatile("fdc 0(%0)" : : "r" (start));
	asm volatile("fic 0(%0)" : : "r" (start));
	start += 16;
    } while (start < end);
    asm volatile("fdc 0(%0)" : : "r" (end));

    asm ("sync");
}

static int
parse_number(char *s, char **next)
{
    int n = 0;

    while (is_digit(*s))
    {
	n *= 10;
	n += *s++ - '0';
    }

    *next = s;

    return n;
}

static char *
parse_pfname(char *s, int *partition, char *name)
{
    char *p1, *p2 = NULL;

    if (s != NULL || *s != '\0')
    {
	/* parse the kernel partition number */
	*partition = parse_number(s, &p1);

	/* now the kernel name */
	p2 = strpbrk(p1, " \t");
	if (p2 != NULL)
	{
	    *p2 = '\0';
	    strcpy(name, p1);
	    *p2 = ' ';
	}
	else
	{
	    strcpy(name, p1);
	    p2 = p1 + strlen(p1);
	}
    }

    return p2;
}

/* return pointer to the commandline minus palo stuff */
static char *
parse(const char *cmdline, int *kpart, char *kname, int *rdpart, char *rdname)
{
    char buf[256];
    static char lcmd[256];
    char *suffix1, *suffix2;

    /* need a copy to work on */
    strcpy(buf, cmdline);

    *kpart = -1;
    *rdpart = -1;

    suffix1 = parse_pfname(buf, kpart, kname);

    if (*suffix1 != '\0')
	suffix1++;
    strcpy(lcmd, suffix1);

    /* see if we have a ramdisk */
    if ((suffix2 = strstr(suffix1, " initrd=")) != NULL)
    {
	char *suffix3;
	lcmd[suffix2 - suffix1] = '\0';
	suffix3 = parse_pfname(suffix2 + 8, rdpart, rdname);
	strcat(lcmd, suffix3);
    }

    return lcmd;
}

int
load_kernel(int fd, unsigned *entryp, int *wide)
{
    struct loadable loadable;
    int i;

    if (!prepare_loadable(fd, &loadable, wide))
    {
	printf("Couldn't grok your kernel executable format\r\n");
	return 0;
    }

    /* need to physicalize those huge addresses */
    loadable.entry = PHYS(loadable.entry);
    loadable.first = PHYS(loadable.first);

    printf("\r\nEntry %08x first %08x n %d\r\n",
		loadable.entry, loadable.first, loadable.n);

    for (i = 0; i < loadable.n; i++)
    {
	loadable.segment[i].mem =  PHYS(loadable.segment[i].mem);
	printf("Segment %d load %08x size %d mediaptr 0x%lx\r\n",
		i, loadable.segment[i].mem, loadable.segment[i].length,
		loadable.segment[i].offset);
    }
    loadable.first =  PHYS(loadable.first);

    if (!load_loadable((char *)loadable.first, fd, &loadable))
    {
	printf("Fatal error loading kernel executable\r\n");
	return 0;
    }

    flush_data_cache((char *)loadable.first, loadable.size);

    *entryp = loadable.entry;

    return 1;
}

static int
load_rd(int fd, int size)
{
    extern char *rd_start, *rd_end;
    char *rd;

    if (size <= 0)
	return 0;

    /* no idea if initrd space must be aligned, but once it was before... */
    rd = malloc_aligned(size, 4096);
    printf("Loading ramdisk %d bytes @ %p...", size, rd);
    if (seekread(fd, rd, size, 0) == size)
    {
	rd_start = rd;
	rd_end = rd + size;
    }
    flush_data_cache((char *)rd, size);
    puts("\r\n");

    return (rd_start != 0);
}

/* precopy gets called to copy the code from where was loaded to where
 * it was relocated, before iplmain() is called.  It is being executed
 * from a place other than where it is relocated, so beware mystery bugs.
 */

void
precopy(int is_interactive_notused, char *loaded_start, char *desired_start)
{
    extern char _end;

    /* This seems to work even with a bogus %dp */
    putchar('p');
    memcpy(desired_start, loaded_start, &_end - desired_start);
    flush_data_cache(desired_start, &_end - desired_start);
    putchar('a');
}

static void
interact(struct firstblock *f)
{
    int c;
    char *argv[40], *p;
    const char sep[] = " \t";
    char numbuf[4];
    char tmpbuf[256];
    char fieldbuf[79];
    int i, argc, editfield;

    while (1)
    {
	printf("Current command line:\r\n%s\r\n", f->cmdline);
	p = f->cmdline;
	argc = 0;
	do
	{
	    if ((argv[argc++] = strtok(p, sep)) == NULL)
	    {
		argc--;
		break;
	    }
	    p = NULL;
	} while (1);
	for (i = 0; i < argc; i++)
	{
	    printf("%2d: %s\r\n", i, argv[i]);
	}
	puts("\r\nEdit which field?\r\n(or 'b' to boot with this command line)? ");
	numbuf[0] = '0';
	numbuf[1] = '\0';
	enter_text(numbuf, sizeof numbuf - 1);
	puts("\r\n");

	if (numbuf[0] == 'b')
	    break;

	editfield = parse_number(numbuf, &p);

	if (editfield < argc)
	{
	    strcpy(fieldbuf, argv[editfield]);
	    enter_text(fieldbuf, sizeof fieldbuf - 1);
	    puts("\r\n");
	}
	tmpbuf[0] = '\0';

	for (i = 0; i < argc; i++)
	{
	    if (i == editfield)
	    {
		strcat(tmpbuf, fieldbuf);
	    }
	    else
	    {
		strcat(tmpbuf, argv[i]);
	    }
	    strcat(tmpbuf, " ");
	}
	strcpy(f->cmdline, tmpbuf);
    }
}

unsigned
iplmain(int is_interactive, char *initialstackptr)
{
    extern char _end, _edata;
    int partitioned;
    unsigned entry;
    struct diskpartition partition[MAXPARTS];
    struct firstblock f;
    extern char commandline[];
    int blocked_bootdev;
    int bootdev;
    int wide;

    /* BSS clear */
    bzero(&_edata, &_end - &_edata);

    /* allow 64k stack -- I use a fair amount of stack variables */
    malloc_init(initialstackptr + 64 * 1024);

    putchar('l');	/* if you get this l and no more, string storage */
			/* in $GLOBAL$ is wrong or %dp is wrong */
    puts("o ipl ");
    puts(bld_info);
    puts("\r\n");
    if (0) printf("iplmain(%d)\n\r", is_interactive);
    if (0) printf("initial-sp %p\r\n", initialstackptr);
    blocked_bootdev = pdc_bootdev_open();
    bootdev = byteio_open(blocked_bootdev);

    STRUCTREAD(bootdev, f, 0);
    if (strncmp(f.palomagic, PALOMAGIC, 4) != 0)
    {
	printf("ERROR: bad palo magic on boot device\n");
	while(1);
    }

    if (f.kern_sz > 0)
	printf("0/vmlinux %d bytes @ 0x%x\r\n", f.kern_sz, f.kern_offset);

    if (f.cmdline[0] != '\0')
	printf("0/palo-cmdline '%s'\r\n", f.cmdline);

    if (f.rd_sz > 0)
	printf("0/ramdisk %d bytes @ 0x%x\r\n", f.rd_sz, f.rd_offset);

    memset(&partition, 0, sizeof partition);
    partitioned = load_partitions(bootdev,
		partition, sizeof partition / sizeof partition[0]);


    if (partitioned)
	print_ptab(partition, sizeof partition / sizeof partition[0]);

    if (0 && is_interactive) /* interactive not really supported yet */
    {
    }
    else
    {
	int kern_part, rd_part;
	char kern_name[128], rd_name[128];

	if (f.cmdline[0] == '\0')	/* no command line specified */
	{
	    strcpy(f.cmdline, "0/vmlinux");
	}

	if (is_interactive)
	    interact(&f);

	strcpy(commandline,
		parse(f.cmdline, &kern_part, kern_name, &rd_part, rd_name));

	printf("Kernel: partition %d file %s\r\n", kern_part, kern_name);

	if (rd_part != -1)
	    printf("Ramdisk: partition %d file %s\r\n", rd_part, rd_name);

	if (kern_part == 0 && f.kern_sz == 0)
	{
	    puts("ERROR: No sequential kernel!\r\n");
	    while(1);
	}

	if (kern_part > 0 && !partitioned)
	{
	    printf("ERROR: Requesting kernel from partition %d "
			"on unpartitioned media!\r\n", kern_part);
	    while(1);
	}

	if (rd_part != -1 && rd_part != kern_part)
	{
	    printf("Warning: palo does not support ramdisk on different"
		    " partition than kernel\r\n");
	}

	if (kern_part == 0)
	{
	    int kernfd = offset_open(bootdev, f.kern_offset, f.kern_sz);
	    int rdfd;

	    /* FIXME!!! This *could* overwrite us -- probably should check */
	    /* no need to seek() -- we're here because of size of prior seekread() */
	    if (!load_kernel(kernfd, &entry, &wide))
	    {
		printf("failed to load kernel\r\n");
		while(1);
	    }

	    if (rd_part != -1)
	    {
		rdfd = offset_open(bootdev, f.rd_offset, f.rd_sz);
		if (!load_rd(rdfd, f.rd_sz))
		{
		    printf("failed to load ramdisk - proceeding anyway\r\n");
		}
	    }
	}
	else /* kern_part > 0 && we're partitioned */
	{
	    int kern_fd;
	    int bkern_fd;
	    int part_fd;
	    struct diskpartition *pp;

	    if (kern_part >= MAXPARTS || partition[kern_part - 1].id != 0x83)
	    {
		printf("Partition %d, doesn't look like ext2 to me!\r\n",
			kern_part);
		while(1);
	    }

	    pp = &partition[kern_part - 1];
	
	    part_fd = offset_open(bootdev, 512 * pp->start, 512 * pp->length);

	    printf("ext2_mount(partition %d) returns %d\r\n",
		kern_part, ext2_mount(part_fd, 0, 0));

	    kern_fd = ext2_open(kern_name);
	    printf("ext2_open(%s) = %d\r\n", kern_name, kern_fd);
	    if (kern_fd < 0)
	    {
		printf("open %s failed\r\n", kern_name);
		while(1);
	    }

	    bkern_fd = byteio_open(kern_fd);
	    if (!load_kernel(bkern_fd, &entry, &wide))
	    {
		printf("failed to load kernel\r\n");
		while(1);
	    }
	}
    }

    printf("branching to kernel entry point 0x%08x\r\n", entry);
    /* FIXME!!! need to pass command line to kernel */
    /* could theoretically use a function pointer, but they're ugly on PA */
    pdc_default_width(wide);
    return entry;
}
/* $Id: ipl.c,v 1.9 2000/07/14 22:30:31 bame Exp $ */
