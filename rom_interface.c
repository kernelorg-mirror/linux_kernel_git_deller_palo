/*-----------------------------------------------------------------------------
 *
 * Native PARISC/Linux Project (http://www.thepuffingroup.com/parisc)
 *
 * Description:
 * ROM interface (PDC and IODC) and "page zero" for PA-RISC 1.1 systems
 * or PA-RISC 2.0 systems in narrow mode.
 * I have not included every last detail of the ROM -- just barebones framework
 * to get booted.
 *
 * Original Author.: Jason Eckhardt (jle@cygnus.com)
 * Initial Revision: 1999-02-13
 *
 *-------------
 * Copyright (C) 1999 Jason L. Eckhardt (jle@cygnus.com)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *-------------
 *-----------------------------------------------------------------------------
 */

#ifndef __KERNEL__
#define __KERNEL__
#endif
#define BOOTLOADER

#include <stddef.h>

#include "copy-pdc.h"

#include <asm-parisc/types.h>
#include <linux/kdev_t.h>
#include <linux/console.h>

#include "ipl.h"

/* PDC return parameter buffer (32-words + alignment). */
static char pdc_retbuf_space[32 * 4 + 7];
static int *pdc_retbuf;

/* IODC return parameter buffer (32-words + alignment). */
static char iodc_retbuf_space[32 * 4 + 7];
int *iodc_retbuf;

/* IODC I/O data buffer (4Kbytes + alignment). */
static char iodc_dbuf_space[4096 + 63];
char *iodc_dbuf;

/*
 * pdc_putc:
 * Console character print using IODC.
 *
 * Note that only these special chars are architected for console IODC io:
 * BEL, BS, CR, and LF. Others are passed through.
 * Since the HP console requires CR+LF to perform a 'newline', we translate
 * "\n" to "\r\n".
 */

volatile static int posx = 0;	/* for simple TAB-Simulation... */

void pdc_putc(unsigned char c)
{
    unsigned int n;
    unsigned long flags;

    /* Bail if no console output device. */
    if (!PAGE0->mem_cons.iodc_io)
	return;

    /* IODC requires output data in aligned buffer (0 MOD 64). */
    switch (c)
    {
    case '\n':
	iodc_dbuf[0] = '\r';
	iodc_dbuf[1] = '\n';
	n = 2;
	posx = 0;
	break;
    case '\t':
	pdc_putc(' ');
	while (posx & 7)	/* expand TAB */
	    pdc_putc(' ');
	return;			/* return since IODC can't handle this */
    case '\b':
	posx--;			/* BS */
	/* fall through */
    case 7:
	posx--;			/* BELL */
	/* fall through */
    default:
	iodc_dbuf[0] = c;
	n = 1;
	posx++;
	break;
    }

    (*PAGE0->mem_cons.iodc_io) (
				   PAGE0->mem_cons.hpa, ENTRY_IO_COUT,
			  PAGE0->mem_cons.spa, PAGE0->mem_cons.dp.layers,
				   iodc_retbuf, 0, iodc_dbuf, n, 0);
}

void pdc_console_write(struct console *co, const char *s, unsigned count)
{
    while (count--)
	pdc_putc(*s++);
}

int pdc_console_wait_key(struct console *co)
{
    int status;
    int ch;

    /* Bail if no console input device. */
    if (!PAGE0->mem_kbd.iodc_io)
	return 0;

    /* wait for a keyboard (rs232)-input */
    do
    {
	status = (*PAGE0->mem_kbd.iodc_io) (
					PAGE0->mem_kbd.hpa, ENTRY_IO_CIN,
			    PAGE0->mem_kbd.spa, PAGE0->mem_kbd.dp.layers,
			    iodc_retbuf, 0, iodc_dbuf, sizeof (char), 0);
	ch = *iodc_dbuf;	/* save the character directly to ch */
    }
    while (*iodc_retbuf == 0);	/* wait for a key */
    return ch;
}

int pdc_getc(void)
{
    return pdc_console_wait_key(NULL);
}

void mymemcpy(char *dest, char *source, unsigned len)
{
    while (len--)
    {
	*dest++ = *source++;
    }
}

void pdc_console_init(void)
{
    /*
     * PDC and IODC calls return parameters in a 32-word, 0 MOD 8 aligned
     * buffer.
     * IODC I/O calls require a 0 MOD 64 aligned data buffer.
     */
    pdc_retbuf = (int *)(((unsigned)&pdc_retbuf_space[0] + 7) & ~7);
    iodc_retbuf = (int *)(((unsigned)&iodc_retbuf_space[0] + 7) & ~7);
    iodc_dbuf = (char *)(((unsigned)&iodc_dbuf_space[0] + 63) & ~63);

    /* If the console is duplex then copy the COUT parameters to CIN. */
    if (PAGE0->mem_cons.cl_class == CL_DUPLEX)
	mymemcpy((char *)&PAGE0->mem_kbd, (char *)&PAGE0->mem_cons, sizeof (PAGE0->mem_cons));

}


char *enter_text(char *txt, int maxchars)
{
    char c;
    int pos;
    mprintf(txt);		/* print initial text */
    for (pos = 0; txt[pos]; pos++);	/* calculate no. of chars */
    do
    {
	c = pdc_getc();
	if (c == 13)
	{			/* CR -> finish! */
	    txt[pos] = 0;
	    return txt;
	};
	if (c == '\b')
	{			/* BS -> delete prev. char */
	    if (pos)
	    {
		pos--;
		pdc_putc(c);
		pdc_putc(' ');
		pdc_putc(c);
	    }
	} else
	{
	    if ((pos < maxchars) &&
		((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
		 (c >= '0' && c <= '9') ||
		 (c == '/' || c == '&' || c == ',' || c == ';' ||
		  c == '\\' || c == '=' || c == '^' || c == '$' ||
		  c == ' '))
		)
	    {
		txt[pos] = c;
		pos++;
		pdc_putc(c);
	    }
	}
    }
    while (c != 13);
    return txt;
}

void chassis_write(unsigned int ostat, unsigned int code)
{
    unsigned int c = (ostat << 16) | (code & 0xffff);
    (*PAGE0->mem_pdc) (PDC_CHASSIS, PDC_CHASSIS_DISP, c);
}

/*
 * Sequential read from boot device.
 * Return -1 if failed, or 0 if successful.
 */
int bootdev_sread(char *dest, unsigned int curr_addr, unsigned int n)
{
    int s, i;

    if ((unsigned int)dest & 0x3f)
    {
	mprintf("\nERROR: Boot device I/O buffer not properly aligned.\n");
	return -1;
    } else if (n % 2048)
    {
	mprintf("\nERROR: Boot device read size not a multiple of 2048.\n");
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
	    mprintf("\nERROR: Read from boot device failed (status = %d).\n",
		    s);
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
 *    Caller can read into unaligned buffers
 *      Caller can read arbitrary amounts of data
 *      Caller can sort-of pretend they have a random-access device,
 *              as long as they only "seek" forwards.
 *      Caller need not keep track of where they are as much as before.
 *      Caller doesn't need to handle error returns -- there aren't any
 *              because a good error recovery isn't designed in, nor
 *              does bootdev_sread() check/recover in some cases I think.
 *
 *                                      -Paul Bame
 */

/* data in 'bd_readbuf' was read from boot device offset 'bd_bufoffset' */
static int bd_bufoffset = 0;
/* offset of next byte to be read from device */
static int bd_nextptr = 0;
/* offset of next byte user desires to read */
static int bd_seekptr = 0;

/* pointer to the 64-byte aligned BLOCKSIZE buffer */
static char *bd_readbuf = 0;

static void bd_fatal()
{
    mprintf("bd_bufoffset: 0x%x\nbd_nextptr: 0x%x\nbd_seekptr: 0x%x\n");
    screwed();
}

/* Call this first, bd_* needs a buffer */
unsigned int bd_init(unsigned int next_addr)
{
    /* align next_addr */
    next_addr = (next_addr + 63) & ~63;
    /* this will become our buffer */
    bd_readbuf = (char *)next_addr;
    next_addr += BLOCKSIZE;

    return next_addr;
}

/* This should probably engulf bootdev_sread at some point */
static void bd_sequential_read()
{
    int r;

    if ((r = bootdev_sread((char *)bd_readbuf, bd_nextptr, BLOCKSIZE)) < 0)
    {
	bd_fatal();
    }
    bd_bufoffset = bd_nextptr;
    bd_nextptr += BLOCKSIZE;
}

void bd_read(char *dest, unsigned int count)
{
    int n;

    while (count > 0)
    {
	/* read until the requested seek location is within the buffer */
	while (bd_seekptr >= bd_nextptr)
	{
	    bd_sequential_read();
	}

	n = bd_nextptr - bd_seekptr;	/* # bytes in buffer */
	if (n > count)		/* user might want fewer bytes */
	    n = count;

	/* copy into user's buffer */
	mymemcpy(dest, bd_readbuf + bd_seekptr - bd_bufoffset, n);
	dest += n;
	bd_seekptr += n;
	count -= n;
    }
}

unsigned int bd_read_unsigned4byte()
{
    /* really should be using stuff from types.h here!!! */
    /* all through this code, what if sizeof (unsigned) != 4???? */
    unsigned int u;
    bd_read((char *)&u, 4);
    return u;
}

void bd_seek(unsigned int new_offset)
{
    if (new_offset < bd_bufoffset)
    {
	/* can't read backwards! */
	mprintf("bd_seek(0x%x) ERROR can't read backwards\n", new_offset);
	bd_fatal();
    }
    /* Assume, for now, that we can seek to the new location */
    bd_seekptr = new_offset;
}

unsigned int bd_tell()
{
    return bd_seekptr;
}
