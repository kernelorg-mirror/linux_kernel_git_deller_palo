/* $Id: copy-cache.c,v 1.1 1999-10-26 21:54:19 bame Exp $
 *
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) 1999 Helge Deller (07-13-1999)
 *
 * based on the "PA-RISC 1.1 Firmware Architecture Reference Specification",
 * pages 1-19 and 1-20
 *
 */

#include "copy-pdc.h"
#include "copy-cache.h"

#define FLUSH_CODE 0
#define FLUSH_DATA 1

#define CHECK_FOR_WT	// If WT-DCache, then not necessary to flush !

static void __inline__ cache_flush( 
	    unsigned int addr,  unsigned int count, 
	    unsigned int loops, unsigned int stride, 
	    int cache_type)
{	
    register int loop;
    while (count>0) {
        for (loop = 0; loop < loops; loop++) {
	    if (cache_type==FLUSH_DATA)
		fdce(addr);
	    else
	        fice(addr);
        }
        addr += stride;
	--count;
    }
}


static struct pdc_cache_info pdc_cacheinfo = { 0, }; /* leave this zero-initialized ! */


/* initializes cache-flushing */
void init_cache()
{
    (*PAGE0->mem_pdc)(PDC_CACHE, PDC_CACHE_INFO, &pdc_cacheinfo);
    flush_all_caches(); // Let's flush them from the very start !
}

/* flushes data-cache only */
void flush_datacache()
{
#ifdef CHECK_FOR_WT
	if (pdc_cacheinfo.dc_conf.cc_wt)
	    return; // we have a write-through data-cache -> no need to flush.
#endif
        cache_flush(pdc_cacheinfo.dc_base, pdc_cacheinfo.dc_count, 
	    pdc_cacheinfo.dc_loop, pdc_cacheinfo.dc_stride, FLUSH_DATA );
}

/* not yet ... fdc() needs to be implemented in cache.h !
void flush_datacache_range( unsigned int base, unsigned int end )
{
    register int offset,offset_add;
#ifdef CHECK_FOR_WT
	if (pdc_cacheinfo.dc_conf.cc_wt)
	    return; // we have a write-through data-cache, no need to flush !
#endif
    offset_add = ( (1<<(pdc_cacheinfo.dc_conf.cc_block-1)) * 
		    pdc_cacheinfo.dc_conf.cc_line ) << 4;
    for (offset=base; offset<=end; offset+=offset_add)
	fdc(space,offset);
    fdc(space,end);
}
*/

/* flushes code-cache only */
void flush_codecache()
{
        cache_flush(pdc_cacheinfo.ic_base, pdc_cacheinfo.ic_count, 
	    pdc_cacheinfo.ic_loop, pdc_cacheinfo.ic_stride, FLUSH_CODE );
}

/* flushes code and data-cache */
void flush_all_caches()
{
    flush_codecache();
    flush_datacache();
}

