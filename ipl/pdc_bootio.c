/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include <stddef.h>
#include <asm/pdc.h>
#include "bootloader.h"
#undef PAGE0
#define	PAGE0	((struct zeropage *)0x00000000)

/*
 * Sequential seekread from boot device.
 * Return -1 if failed, or 0 if successful.
 */
static int pdc_bootdev_read(int fd,
			char *dest,
			unsigned int n,
			unsigned int seek)
{
    unsigned iodc_retbuf[32];
    int nbytes = 0;
    static unsigned devaddr = 0;

    if (Debug) printf("pdc_seq_bd_rd(%d, %p, %u, %u)\r\n",
			fd, dest, n, seek);

    if ((unsigned int)dest & 0x3f) {
	printf("\nERROR: Boot device I/O buffer not properly aligned.\n");
	return -1;
    } else if (n % 2048) {
	printf("\nERROR: Boot device seekread size not a multiple of 2048.\n");
	return -1;
    } else if (seek & 0x8000000) {
	/* an unreliable test */
	return -1;
    }

    if (PAGE0->mem_boot.cl_class == CL_RANDOM)
    {
	devaddr = seek;
    }
    else
    {
	/* check for rewind semantic */
	if (seek < devaddr)
	{
	    printf("NOTE: pdc_bootdev_read() asked to seek to 0x%x from 0x%x, rewinding...\r\n", seek, devaddr);
	    /* IODC needs devaddr 0 to do a rewind */
	    devaddr = 0;
	}
    }

    while (nbytes < n)
    {
	int r = (*(firmware_call)PAGE0->mem_boot.iodc_io) (
			    PAGE0->mem_boot.hpa, ENTRY_IO_BOOTIN,
			    PAGE0->mem_boot.spa, PAGE0->mem_boot.dp.layers,
			    iodc_retbuf, devaddr,
			    dest + nbytes, n - nbytes, n - nbytes);

	if (Debug)
	{
	    printf("%u %d %d, ", devaddr, r, iodc_retbuf[0]);
	    {
		int i;
		for (i = 0; i < 16; i++)
		    printf(" %02x", dest[nbytes + i] & 0xff);
	    }
	    puts("\r\n");
	}

	if (r == 3)	/* EOF */
	{
	    break;
	}
	else if (r >= 0)	/* should be OK */
	{
	    if (iodc_retbuf[0] == 0)	/* EOF */
	    {
		break;
	    }

	    if (devaddr >= seek)
	    {
		/* normal seekread */
		nbytes += iodc_retbuf[0];
	    }
	    devaddr += iodc_retbuf[0];
	}
	else /* r < 0 or unknown -- an error */
	{
	    /* this could happen after a partial good seekread, which will */
	    /* essentially be lost right now */
	    printf(
		"\nERROR: Read from boot device failed (status = %d).\n", r);
	    nbytes = -1;
	    break;
	}
    }

    return nbytes;
}

static void pdc_bootdev_describe(int fd, int *bufalign,
				    int *blocksize)
{
    if (bufalign != 0)
	*bufalign = 64;

    if (blocksize != 0)
	*blocksize = FW_BLOCKSIZE;
}

/* returns true if OK */
int pdc_bootdev_open()
{
    return fileio_open(pdc_bootdev_describe, pdc_bootdev_read);
}

/* $Id: pdc_bootio.c,v 1.3 2000/09/05 16:04:15 bame Exp $ */
