/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include "common.h"
#include "load.h"

int load_loadable(char *target, int fd, struct loadable *loadable)
{
    int i;

    if (0) printf("load_loadable(%p, %d, %p), nsegs = %d\r\n",
	target, fd, loadable, loadable->n);

    for (i = 0; i < loadable->n; i++)
    {
	struct loadsegment *seg = &loadable->segment[i];
	int n;
	char *t;

	t = target + (seg->mem - loadable->first);
	memset(t, 0, seg->length + seg->zeros);
	n = seekread(fd, t, seg->length, seg->offset);

	if (0) printf("loaded segment read %d/%d bytes at %p first word is %x\r\n",
		n, seg->length, t, ((unsigned *)t)[0]);

	if (n != seg->length)
	{
	    printf("ERROR: segment %d read() failed\n",
		seg - &loadable->segment[0]);
	    return 0;
	}
    }

    return 1;
}

extern int prepare_SOM_loadable(int fd, struct loadable *loadable);
extern int prepare_ELF32_loadable(int fd, struct loadable *loadable);
extern int prepare_ELF64_loadable(int fd, struct loadable *loadable);

typedef int (*prepfn_t)(int fd, struct loadable *loadable);

static prepfn_t prepfn[] = {
    prepare_ELF32_loadable,
    prepare_SOM_loadable,
    prepare_ELF64_loadable,
    0
};

/* try all the loader functions until one works or fails fatally */
int prepare_loadable(int fd, struct loadable *loadable)
{
    int r = PREPARE_CONTINUE, i;

    for (i = 0; prepfn[i] != 0 && r == PREPARE_CONTINUE; i++)
    {
	r = (*prepfn[i])(fd, loadable);
	if (0) printf("prepare_loadable %p %d\n", prepfn[i], r);
    }

    /* got to end of list without groking file format */
    if (prepfn[i] == 0)
	r = PREPARE_FATAL;

    return (r == PREPARE_OK);
}
