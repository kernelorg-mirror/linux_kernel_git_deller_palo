/* 
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) Hewlett-Packard (Paul Bame) paul_bame@hp.com
 */
#include "common.h"
#include <stdio.h>

int
is_extended(int id)
{
    switch(id)
    {
    case DOS_EXTENDED_PARTITION:
    case LINUX_EXTENDED_PARTITION:
    case WIN98_EXTENDED_PARTITION:
	return 1;
    }
    return 0;
}

int
load_partitions(int bootdev, struct diskpartition *mptab, int maxparts)
{
    struct firstblock fb;
    struct partition *ptab = &fb.part[0];
    int i;
    int ex = -1;
    int extnum = 4;
    unsigned offset;
	
    /* seekread MBR */
    seekread(bootdev, (char *)&fb, sizeof fb, 0);
    if (fb.dosmagic[0] != 0x55 || fb.dosmagic[1] != 0xaa)
	return 0;

    for (i = 0; i < 4; i++)
    {
	mptab[i].start = __le32_to_cpu(ptab[i].start_sect);
	mptab[i].length = __le32_to_cpu(ptab[i].nr_sects);
	mptab[i].id = ptab[i].sys_ind;
	if (is_extended(ptab[i].sys_ind))
	    ex = i;
    }

    if (ex != -1)
    {
	offset = mptab[ex].start;
	while (extnum < maxparts)
	{
	    seekread(bootdev, (char *)&fb, sizeof fb, 512 * offset);
	    if (fb.dosmagic[0] != 0x55 || fb.dosmagic[1] != 0xaa)
	    {
		printf("Bad DOS magic in extended partition\r\n");
		break;
	    }

	    mptab[extnum].start = __le32_to_cpu(ptab[0].start_sect) + offset;
	    mptab[extnum].length = __le32_to_cpu(ptab[0].nr_sects);
	    mptab[extnum].id = ptab[0].sys_ind;
	    extnum++;
	    if (!is_extended(ptab[1].sys_ind))
		break;
	    offset = mptab[ex].start + __le32_to_cpu(ptab[1].start_sect);
	}
    }

    return 1;
}

void
print_ptab(struct diskpartition *mptab, int maxparts)
{
    int i;
    for (i = 0; i < maxparts; i++)
    {
	if (mptab[i].id != 0)
	    printf("/dev/ida%-2d %02x %10u %10u\r\n",
		i + 1, mptab[i].id,
		mptab[i].start,
		mptab[i].length);
    }
}

