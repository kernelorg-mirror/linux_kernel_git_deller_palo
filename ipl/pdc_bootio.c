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
    int nbytes = 0;
    static unsigned devaddr = 0;

    if (Debug) printf("pdc_seq_bd_rd(%d, %p, %u, %u)\n\r",
			fd, dest, n, seek);

    if ((unsigned int)dest & 0x3f) {
	printf("\n\rERROR: Boot device I/O buffer not properly aligned.\n\r");
	return -1;
    } else if (n % 2048) {
	printf("\n\rERROR: Boot device read size not a multiple of 2048.\n\r");
	return -1;
    } else if (seek & 0x80000000) {
	/* an unreliable test */
	printf("Information: Boot device can't seek past 2Gb (ignore next error).\n\r");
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
	    printf("NOTE: pdc_bootdev_read() asked to seek to 0x%x from 0x%x, rewinding...\n\r", seek, devaddr);
	    /* IODC needs devaddr 0 to do a rewind */
	    devaddr = 0;
	}
    }

    while (nbytes < n)
    {
	int count = pdc_iodc_bootin(devaddr, dest + nbytes, n - nbytes);

	if (Debug)
	{
	    printf("%u %d, ", devaddr, count);
	    {
		int i;
		for (i = 0; i < 16; i++)
		    printf(" %02x", dest[nbytes + i] & 0xff);
	    }
	    puts("\n\r");
	}

	if (count == 0)
	{
	    break;
	}
	else if (count > 0)
	{
	    if (devaddr >= seek)
	    {
		/* normal seekread */
		nbytes += count;
	    }
	    devaddr += count;
	}
	else
	{
	    /* this could happen after a partial good seekread, which will */
	    /* essentially be lost right now */
	    printf("\n\rERROR: Read from boot device failed (status = %d).\n\r",
		count);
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

/* $Id: pdc_bootio.c,v 1.5 2001/05/15 19:23:11 helgaas Exp $ */
