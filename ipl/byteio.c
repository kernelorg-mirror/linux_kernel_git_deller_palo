/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include "bootloader.h"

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

/* this struct should be considered private except to b2b.c */
struct bs
{
    short fd;	/* fd of underlying device */

    /* block size of underlying device */
    int blocksize;

    /* data in 'bd_readbuf' was seekread from boot device offset 'bd_bufoffset' */
    int devoffset;

    /* offset of next byte to be seekread from device */
    int devnextptr;

    /* pointer to the properly-aligned 'blocksize' buffer */
    char *readbuf;
};

static struct bs *blockio = 0;

static int byteio_read(int fd, char *buf, unsigned count, unsigned devaddr)
{
    struct bs *b = &blockio[fd];
    int nbytes = 0;

    if (Debug) printf("byteio_read(%d, %p, %u, %u)\r\n",
	fd, buf, count, devaddr);

    while (nbytes < count)
    {
	int n;
	int offset;
	int block;

	block = devaddr & ~(b->blocksize - 1);
	offset = devaddr - block;

	if (Debug) printf("block %d b->do %d o %d\r\n",
		block, b->devoffset, offset);

	/* we may already have the block in memory otherwise seekread it */
	if (block != b->devoffset)
	{
	    if ((n = seekread(b->fd, b->readbuf, b->blocksize, block))
			!= b->blocksize)
	    {
		printf("byteio_read: seekread() returned %d expected %d\n",
		    n, b->blocksize);
		    
		return -1;
	    }

	    b->devoffset = block;
	}

	n = b->blocksize - offset;
	if (n > count - nbytes)		/* user might want fewer bytes */
	    n = count - nbytes;

	if (Debug) printf("do %d off %d rb %p n %d nbytes %d\r\n",
		b->devoffset, offset, b->readbuf, n, nbytes);

	/* copy into user's buffer */
	memcpy(buf + nbytes, b->readbuf + offset, n);
	if (Debug) blockprint(devaddr, buf + nbytes, n > 16 ? 16 : n);
	nbytes += n;
	devaddr += n;
    }

    return nbytes;
}

static void byteio_describe(int fd, int *bufalign,
				int *blocksize)
{
    if (bufalign != 0)
	*bufalign = 1;

    if (blocksize != 0)
	*blocksize = 1;
}

/* returns true if OK */
int byteio_open(int otherfd)
{
    int fd = fileio_open(byteio_describe, byteio_read);

    if (blockio == 0)
    {
	int sz = sizeof blockio[0] * MAX_FD;
	blockio = (struct bs *)malloc(sz);
    }

    if (fd >= 0)
    {
	struct bs *b = &blockio[fd];
	int n, align;

	memset(b, 0, sizeof *b);
	b->fd = otherfd;
	describe(otherfd, &align, &b->blocksize);

	b->readbuf = malloc_aligned(b->blocksize, align);

	if ((n = seekread(b->fd, b->readbuf, b->blocksize, b->devoffset))
		!= b->blocksize)
	{
	    printf("byteio_open(%d) first block seekread failed (%d)\r\n",
		b->fd, n);
	    while(1);
	}
    }

    return fd;
}

/* $Id: byteio.c,v 1.1 2000/02/29 17:41:28 bame Exp $ */
