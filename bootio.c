/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include <stddef.h>
#include "copy-pdc.h"
#include "palo.h"

#if 0
void chassis_write(unsigned int ostat, unsigned int code)
{
    unsigned int c = (ostat << 16) | (code & 0xffff);
    (*PAGE0->mem_pdc) (PDC_CHASSIS, PDC_CHASSIS_DISP, c);
}
#endif

/*
 * Sequential seekread from boot device.
 * Return -1 if failed, or 0 if successful.
 */
int bootdev_sread(char *dest, unsigned int curr_addr, unsigned int n)
{
    int s, i;
    unsigned iodc_retbuf[32];

    if ((unsigned int)dest & 0x3f)
    {
	printf("\nERROR: Boot device I/O buffer not properly aligned.\n");
	return -1;
    } else if (n % 2048)
    {
	printf("\nERROR: Boot device seekread size not a multiple of 2048.\n");
	return -1;
    }
    for (i = 0; i < n / 2048; i++)
    {
	int bs = 2048;
	s = (*PAGE0->mem_boot.iodc_io) (
			    PAGE0->mem_boot.hpa, ENTRY_IO_BOOTIN,
			    PAGE0->mem_boot.spa, PAGE0->mem_boot.dp.layers,
			    iodc_retbuf, curr_addr,
			    dest, 2048, 4096);
	if (s == -6)
	{			/* EOF ? */
	    return -6;
	}
	if (s < 0)
	{
	    printf(
		"\nERROR: Read from boot device failed (status = %d).\n", s);
	    return -1;
	}
	if (s == 0)
	{
	    bs -= iodc_retbuf[0];
	    dest += iodc_retbuf[0];
	    curr_addr += iodc_retbuf[0];
	}
    }

    return 0;
}


/* A bunch of little routines to make reading the boot device easier.
 *    Caller can seekread into unaligned buffers
 *      Caller can seekread arbitrary amounts of data
 *      Caller can sort-of pretend they have a random-access device,
 *              as long as they only "seek" forwards.
 *      Caller need not keep track of where they are as much as before.
 *      Caller doesn't need to handle error returns -- there aren't any
 *              because a good error recovery isn't designed in, nor
 *              does bootdev_sread() check/recover in some cases I think.
 *
 *                                      -Paul Bame
 */

/* data in 'bd_readbuf' was seekread from boot device offset 'bd_bufoffset' */
static int bd_bufoffset = 0;
/* offset of next byte to be seekread from device */
static int bd_nextptr = 0;
/* offset of next byte user desires to seekread */
static int bd_seekptr = 0;

/* pointer to the 64-byte aligned FW_BLOCKSIZE buffer */
static char *bd_readbuf = 0;

static void bd_fatal()
{
    printf("bd_bufoffset: %d\r\n"
	"bd_nextptr: 0x%x\r\n"
	"bd_seekptr: 0x%x\r\n");
    while(1);
}

/* Call this first, bd_* needs a buffer */
unsigned int bd_init(unsigned int next_addr)
{
    /* align next_addr */
    next_addr = (next_addr + 63) & ~63;
    /* this will become our buffer */
    bd_readbuf = (char *)next_addr;

    return next_addr + FW_BLOCKSIZE;
}

/* This should probably engulf bootdev_sread at some point */
static int bd_sequential_read()
{
    int r;

    if ((r = bootdev_sread((char *)bd_readbuf, bd_nextptr, FW_BLOCKSIZE)) < 0)
    {
	printf("bd_sequential_read() sread returned %d\r\n", r);
	return -1;
    }
    bd_bufoffset = bd_nextptr;
    bd_nextptr += FW_BLOCKSIZE;

    return r;
}

int bd_read(char *dest, unsigned int count)
{
    int n;
    int savecount = count;

    while (count > 0)
    {
	/* seekread until the requested seek location is within the buffer */
	while (bd_seekptr >= bd_nextptr)
	{
	    if (bd_sequential_read() < 0)
		return -1;
	}

	n = bd_nextptr - bd_seekptr;	/* # bytes in buffer */
	if (n > count)		/* user might want fewer bytes */
	    n = count;

	/* copy into user's buffer */
	memcpy(dest, bd_readbuf + bd_seekptr - bd_bufoffset, n);
	dest += n;
	bd_seekptr += n;
	count -= n;
    }

    return savecount;
}

/* WARNING!!! no error checking here! */
int bd_getchar()
{
    unsigned char c;

    bd_read(&c, 1);
    return c;
}

unsigned int bd_read_unsigned4byte()
{
    /* really should be using stuff from types.h here!!! */
    /* all through this code, what if sizeof (unsigned) != 4???? */
    unsigned int u;
    bd_read((char *)&u, 4);
    return u;
}

unsigned int bd_tell()
{
    return bd_seekptr;
}

int bd_israndom()
{
    return (PAGE0->mem_boot.cl_class == CL_RANDOM);
}

void bd_seek(unsigned int new_offset)
{
    printf("bd_seek(0x%x)\r\n", new_offset);
    if (new_offset < bd_bufoffset)
    {
	if (!bd_israndom())
	{
	    /* can't seekread backwards! */
	    printf(
	     "bd_seek() can't seek backwards on sequential boot media.\r\n"
	     "current seek 0x%x desired seek 0x%x\r\n",
	     bd_bufoffset, new_offset);
	    bd_fatal();
	}
	else
	{
	    printf("bd_seek() reverse seeks not implemented even on"
			"random-access media :-(.\r\n");
	}
	bd_fatal();
    }
    bd_seekptr = new_offset;
}
/* $Id: bootio.c,v 1.1 2000-02-29 17:41:28 bame Exp $ */
