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


#define DEFAULT_W 0x2
#define DEFAULT_E 0x1
#define PDC_PSW 21
#define PDC_RETURN_MASK 0
#define PDC_RETURN_DEFAULTS 1
#define PDC_SET_DEFAULTS 2

static int die(const char *s)
{
    puts(s);
    puts("\r\n");
    while(1);
}

/* flag=true means enable default wide mode.
 */
void
pdc_default_width(int wide)
{
    int r;
    int mask;
    unsigned retbuf[32];

    /* Ask firmware which default PSW bits we're allowed to set */
    r = (*(firmware_call)PAGE0->mem_pdc) (PDC_PSW, PDC_RETURN_MASK, retbuf, 0, 0);

    switch(r)
    {
    case 0:		/* PDC call worked */
	mask = retbuf[0];
	if (wide && ((mask & DEFAULT_W) == 0))
	{
	    die("Firmware does not allow selection of default wide mode.\r\n"
	    	"Are you trying to boot a 64-bit kernel on a PA1.1 box?"
	    );
	}
	/* get the current default bit settings */
	(*(firmware_call)PAGE0->mem_pdc) (PDC_PSW, PDC_RETURN_DEFAULTS, retbuf, 0, 0);
	if (wide)
	{
	    if ((mask & DEFAULT_W) == 0)
		die("Firmware does not allow selection of default wide mode.\r\n"
		    "Are you trying to boot a 64-bit kernel on a PA1.1 box?"
		);
	    retbuf[0] |= DEFAULT_W;
	}
	else
	{
	    retbuf[0] &= ~DEFAULT_W;
	}
	retbuf[0] &= ~DEFAULT_E;
	/* Ask firmware to set the W bit appropriately */
	r = (*(firmware_call)PAGE0->mem_pdc) (PDC_PSW, PDC_SET_DEFAULTS, retbuf[0], 0, 0);
	if (r < 0)
	{
	    printf("PDC_SET_DEFAULTS returns error %d\r\n", r);
	    die("Requested default wide/narrow mode not set");
	}
	printf("Set default PSW W bit to %d\r\n", wide);
	break;
    case -2:	/* unsupported PDC call */
    default:
	/* assume that when this fails, it's an older machine which */
	/* doesn't support wide mode */
	if (wide)
	{
	    die("Can't select default wide mode, PDC_PSW call does not work");
	}
	else /* narrow */
	{
	    if (0) printf("Warning: narrow mode requested, PDC_PSW call fails\r\n");
	}
	break;
    }
}

int
osbits()
{
    int retbuf[32];
    int r;
    int osbits = 0x2;	/* default to 32-bit OS */

    r = (*(firmware_call)PAGE0->mem_pdc) (PDC_MODEL, PDC_MODEL_CAPABILITIES, retbuf, 0, 0);
    if (r < 0)
    {
	printf("Annoyance: Firmware does not support PDC_MODEL_CAPABILITIES call\r\n");
    }
    else
    {
	osbits = retbuf[0];
	printf("Firmware OS bits = %d\r\n", osbits);
    }

    return osbits;
}
