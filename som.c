/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include "common.h"
#include <linux/types.h>
#include "load.h"
#include <linux/time.h>
#include "copy-of-som.h"

int prepare_SOM_loadable(int fd, struct loadable *loadable)
{
    struct som_hdr sh;
    struct som_exec_auxhdr aux;

    STRUCTREAD(fd, sh, 0);
    /* check for a good SOM header */
    if (sh.system_id != SOM_SID_PARISC_1_1 || sh.a_magic != SOM_EXEC_NONSHARE)
    {
	return PREPARE_CONTINUE;
    }

    printf("SOM-format executable\n");

    STRUCTREAD(fd, aux, sh.aux_header_location);

    loadable->segment[0].offset = aux.exec_tfile;
    loadable->segment[0].length = aux.exec_tsize;
    loadable->segment[0].mem = aux.exec_tmem;
    loadable->segment[0].zeros = aux.exec_dmem - (aux.exec_tmem + aux.exec_tsize);
    loadable->segment[1].offset = aux.exec_dfile;
    loadable->segment[1].length = aux.exec_dsize;
    loadable->segment[1].mem = aux.exec_dmem;
    loadable->segment[1].zeros = aux.exec_bsize;	/* include BSS here */

    loadable->entry = aux.exec_entry;
    loadable->first = aux.exec_tmem;
    loadable->size = aux.exec_dmem + aux.exec_dsize - aux.exec_tmem;
    loadable->n = 2;

    return PREPARE_OK;
}
