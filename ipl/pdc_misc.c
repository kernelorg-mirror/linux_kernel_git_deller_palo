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

    r = (*PAGE0->mem_pdc) (PDC_RETURN_MASK, wide ? DEFAULT_W : 0, 0, 0);

    if (wide)
    {
	switch(r)
	{
	case 0:		/* it worked */
	    break;
	case -10:	/* can't set that default bit to that value */
	    die("Failed to set default Width bit to wide");
	    break;
	case -2:	/* unsupported PDC call */
	default:
	    /* assume that when this fails, it's an older machine which */
	    /* doesn't support wide mode */
	    die("Looks like this machine doesn't support wide mode");
	    break;
	}
    }
    else /* narrow */
    {
	switch(r)
	{
	case 0:		/* it worked */
	    break;
	case -10:	/* can't set that default bit to that value */
	    /* this would happen on a wide-capable machine which refused
	     * to allow narrow mode to be the default. */
	    die("Failed to set default Width bit to narrow");
	    break;
	case -2:	/* unsupported PDC call */
	default:
	    /* assume that when this fails, it's an older machine which
	     * doesn't support wide mode.
	     * Since it's an older machine, which is narrow, and caller
	     * asked for narrow, this is OK.
	     */
	    break;
	}
    }
}
