/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include <asm/pdc.h>
#include "bootloader.h"
#undef PAGE0
#define	PAGE0	((struct zeropage *)0x00000000)

/* don't wait for a character -- return 0 if none is currently available */
int
getchar(void)
{
    DECLARE_ALIGNED_STRING(iodc_string, 128, 64);
    unsigned iodc_retbuf[32];

    struct pz_device *in = (PAGE0->mem_cons.cl_class == CL_DUPLEX) ?
				&PAGE0->mem_cons : &PAGE0->mem_kbd;

    (*(firmware_call)PAGE0->mem_cons.iodc_io)(
		PAGE0->mem_cons.hpa,
		ENTRY_IO_CIN,
		in->spa,
		in->dp.layers,
		(unsigned)iodc_retbuf,
		0,
		(unsigned)iodc_string,
		1,
		0);

    if (iodc_retbuf[0] == 0)
	return 0;
    else
	return iodc_string[0];
}

void
puts(const char *s)
{
    DECLARE_ALIGNED_STRING(iodc_string, 1024, 64);
    unsigned iodc_retbuf[32];
    int r;

    strcpy(iodc_string, s);

    if (s[0] != iodc_string[0] || s[0] == 0)
	while (1);

    r = (*(firmware_call)PAGE0->mem_cons.iodc_io)(
		PAGE0->mem_cons.hpa,
		ENTRY_IO_COUT,
		PAGE0->mem_cons.spa,
		PAGE0->mem_cons.dp.layers,
		(unsigned)iodc_retbuf,
		0,
		(unsigned)iodc_string,
		strlen(iodc_string),
		0);

    if (r != 0)
	while (1);
}

void
putchar(char c)
{
    char buf[2];

    buf[0] = c;
    buf[1] = '\0';
    puts(buf);
}

int printf(const char *fmt, ...)
{
	char buf[1024];
	va_list args;
	int i;

	va_start(args, fmt);
	i = vsprintf(buf, fmt, args);
	va_end(args);
	puts(buf);
	return i;
}
