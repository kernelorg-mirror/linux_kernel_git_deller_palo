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

int prepare_ELF64_loadable(int fd, struct loadable *loadable)
{
    return PREPARE_CONTINUE;
}
