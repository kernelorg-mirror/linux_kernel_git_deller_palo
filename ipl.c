/*
 * $Id: ipl.c,v 1.3 1999-10-28 16:22:59 bame Exp $
 *
 *-----------------------------------------------------------------------------
 *
 * Native PARISC/Linux Project (http://www.thepuffingroup.com/parisc)
 *
 * Program.........: IPL
 * Original Author.: Jason Eckhardt (jle@cygnus.com)
 *
 * Change name to PALO
 * Remove boot loader from parisc kernel tree,
 * add LIF features (multi kernels and ramdisks)
 *			by: Paul Bame <bame@fc.hp.com>
 *
 * first really working version, SOM & ELF32-Support, cleanups ... by: 
 *                   Helge Deller (helge.deller@ruhr-uni-bochum.de)
 *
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
 *
 * Notes:
 * This file contains the C continuation of the IPL.
 *
 */

#define IFDEBUG		 if (0)

#define VERSION "0.1"

#define ADJ_LOW(x)  ((x) & ~0xc0000000)
#define ADJ_HIGH(x) ((x) | 0xc0000000)

/* These should be stable and safe */
#include <linux/som.h>
#include <linux/elf.h>

/* This one MUST be shared so we and the kernel agree, or obsoleted... */
#include <asm-parisc/bootdata.h>

#include "copy-pdc.h"
#include "copy-cache.h"
#include "bld_info.h"
#include "lif.h"
#include "ipl.h"

/* define to test the (buggy ?/!) ELF-Code */
//#define  ENABLE_ELF   /* should we also read ELF-Files ?? */

/* the following variables needs to stay pre-initialized, so
   that they are stored in the data-segment and not the BSS-Segment !     */
/* GLOBAL, used in main.S */
unsigned entry_point = 0;	/* entry-point of the Kernel..    */
unsigned rstaddr = 0;
unsigned Kernel_FreeMemStart = 0;	/* first usable memory-address    */
unsigned half_bss_size = 0;	/* size of BSS in 16bit (2 Bytes) */
char commandline[LIF_SECTOR_SIZE] = DEFAULT_COMMANDLINE;

/* GLOBAL, set by util.c */
int do_not_use_IODC = 0;	/* if set, then IODC is not any longer available */

unsigned initrd_start = 0;	/* will be given to kernel ! */
unsigned initrd_end = 0;

/*
 * If this is a SOM kernel, load it and return 1 setting the entry_point
 * global variable (globals - yuck).  Otherwise return 0.
 */
static int prepare_som_kernel()
{
    struct som_hdr *hdr;
    struct som_exec_auxhdr *som;
    int addr, len;

    hdr = (void *)TEMP_KERNEL_LOCATION;

    if ((hdr->system_id != SOM_SID_PARISC_1_0) &&	/* magic number - system */
	(hdr->system_id != SOM_SID_PARISC_1_1) &&
	(hdr->system_id != SOM_SID_PARISC_2_0))
	return 0;		/* no, it was no SOM-Image ! */

    if (hdr->a_magic != SOM_EXEC_NONSHARE)
    {				/* is it a valid SOM-File ?? */
	mprintf("Invalid SOM-Kernel !\n");
	return 0;
    }

    mprintf("SOM-Kernel:\n");
    mprintf("aux_header_location: %x\n", hdr->aux_header_location);

    som = (void *)(TEMP_KERNEL_LOCATION + (hdr->aux_header_location));
    mprintf("som       : %x\n", som);
    mprintf("exec_dfile: %x\n", som->exec_dfile);
    mprintf("exec_dsize: %x\n", som->exec_dsize);
    mprintf("exec_dmem : %x\n", som->exec_dmem);
    mprintf("exec_tfile: %x\n", som->exec_tfile);
    mprintf("exec_tsize: %x\n", som->exec_tsize);
    mprintf("exec_tmem : %x\n", som->exec_tmem);
    addr = ADJ_LOW(som->exec_tmem);
    len = som->exec_tsize;
    if (som->exec_dfile == 0)
	len += som->exec_dsize;	// data is directly following TEXT !

    movemem(TEMP_KERNEL_LOCATION + (som->exec_tfile), addr, len);
    mprintf("Code at 0x%x, size=0x%x\n", addr, som->exec_tsize);

    Kernel_FreeMemStart = addr + len;	// save temporary...

    len = som->exec_dsize;
    if (som->exec_dfile == 0)
    {
	addr = ADJ_LOW(som->exec_tmem + som->exec_tsize);
    } else
    {
	addr = ADJ_LOW(som->exec_dmem);
	movemem(TEMP_KERNEL_LOCATION + som->exec_dfile, addr, len);
    }
    mprintf("Data at 0x%x, size=0x%x\n", addr, len);
    addr += len;		/* = end of data... */

    /* calculate the address of the first useable memory.... */
    if (addr > Kernel_FreeMemStart)
	Kernel_FreeMemStart = addr;

    /* clear data in BSS (uninitialized data) .... */
    half_bss_size = som->exec_bsize;	/* Half of the size of BSS-Segment */
    len = half_bss_size * 2;
    mprintf("BSS  at 0x%x.\n", addr);
    addr += len;

    /* calculate the address of the first useable memory.... */
    if (addr > Kernel_FreeMemStart)
	Kernel_FreeMemStart = addr;
    entry_point = ADJ_LOW(som->exec_entry);

    return 1;			/* return entry_point to start execution ! */

}

static int prepare_elf_kernel()
{
#ifndef ENABLE_ELF
    return 0;
#else
#error NO WAY!
    ALERT!!!!!!! This code has not been TOUCHED since being brutally
    removed from its original location.

    /* ELF specific... */
    struct elfhdr *elf_header;
    struct elf_phdr *elf_pheader;

    /*
       /////////////////////////////////////////
       // from this point it is only a HACK :-(
       // I think it will not work (but who knows, 
       // until we have a working cross-compiler)       (deller)
       /////////////////////////////////////////
     */

    mprintf("ELF-Kernel:\n");

    /*
       from now on no outputs (mprintf's) any more,
       since Kernel-Image could overwrite the IODC-Contents..!
     */

    Kernel_FreeMemStart = 0;	/* to get the highest value... */
    entry_point = elf_header->e_entry;	/* the kernel-entry-point */
    mprintf("entry point 0x%x\n\n", entry_point);

    load_addr = 0;

    elf_pheader = (struct elf_phdr *)(TEMP_KERNEL_LOCATION + elf_header->e_phoff);
    while (elf_pheader->p_type)
    {				// loop through all segments..

	source = TEMP_KERNEL_LOCATION + elf_pheader->p_offset;
	if (load_addr == 0)
	    load_addr = source;
	dest = elf_pheader->p_paddr;	// OR: p_vaddr !!!!! (???)

	len = elf_pheader->p_filesz;	// size in file

	destlen = elf_pheader->p_memsz;		// size in memory

	mprintf("%s at 0x%x, size=0x%x\n",
		((elf_pheader->p_flags & PF_X) == 0) ? "code" : "data",
		dest, destlen);
#ifdef ENABLE_ELF
//      if (destlen>len) memzero(dest,len);     // zero out memory-region
	movemem(source, dest, len);	// move it to the position...
#endif
	elf_pheader++;		// go to next entry

	if ((dest + len) > Kernel_FreeMemStart)		// calculate highest used address

	    Kernel_FreeMemStart = dest + len;
    }
    half_bss_size = 0000;	/* FIXME !!!!! */


// temp....
    Kernel_FreeMemStart = 0x150000;
    half_bss_size = 0x1000;


    memdump(load_addr + entry_point - 0x2000, 0x40);
    mprintf("The ELF-Support was DISABLED in the source-code !\n");
    mprintf("All above information is only for diagnostic-purposes !\n");
    mprintf("(The Kernel was not really loaded !)\n");
    return 0;			/* since ELF doesn't work right now -> return alway zero !! */
#endif
}

/*
 * prepare_kernel:
 *
 * kernel image is already loaded, try to figure out what it is and move
 * it to where it belongs in memory.  Set entry_point.
 *
 * Returns 1 on success, 0 if none.
 *
 * Note that we treat the boot device as a sequential one even if it has
 * random access capability. This is so that we can boot from tapes as well
 * as disks and other random access devices.
 *
 */
static unsigned prepare_kernel()
{
    chassis_write(OSTAT_INIT, 0xCEDB);	/* bootstrap loading kernel */
    flush_all_caches();

    return prepare_som_kernel() || prepare_elf_kernel();
}

static char toupper(int c)
{
    if (c >= 'a' && c <= 'z')
        c = c - 'a' + 'A';

    return c;
}

/* slow but effective */
static int lifnameequal(lif_entry *le, const char *s)
{
    int i;
    char *lifname = le->name;

    for (i = 0; i < sizeof le->name; i++)
    {
	if (toupper(s[i]) != toupper(lifname[i]))
	    break;
    }

    /* Do we have a match? */
    return s[i] == '\0' && (i == sizeof le->name || lifname[i] == ' ');
}

static lif_entry *lif_lookupname(lif_entry *dir, int ndir, const char *s)
{
    int i;

    for (i = 0; i < ndir; i++)
    {
        if (lifnameequal(&dir[i], s))
	    return &dir[i];
    }

    return NULL;
}

static void init_commandline(lif_entry *lifdir, int ndir)
{
    lif_entry *lif_commandline;
    char *ptr;

    /* CMDLINE has to be present before any ramdisks or kernels it */
    /* references.  This is usually handled by forcing CMDLINE onto */
    /* the LIF volume when it is initialized and thereafter removing */
    /* and re-writing it.  Since the minimum LIF file space reserved */
    /* is 1 sector (256 bytes), the new CMDLINE file should always */
    /* replace the old until it gets illegally large. */
    lif_commandline = lif_lookupname(lifdir, ndir, "CMDLINE");
    IFDEBUG mprintf("LIF CMDLINE %sfound\n", lif_commandline ? "" : "not ");
    if (lif_commandline != NULL && lif_commandline->len > 1)
    {
	mprintf("ERROR! LIF CMDLINE is more than 1 sector - ignoring it! (%d)\n",
		lif_commandline->len);

	/* act as if there was no command line file */
	lif_commandline = NULL;
    }

    if (lif_commandline != NULL)
    {
	mprintf("Reading CMDLINE...");
	/* OK we have a good LIF command line file, grab its contents */
	bd_seek(lif_commandline->start * LIF_SECTOR_SIZE);
	bd_read(&commandline, 1 * LIF_SECTOR_SIZE);
	mprintf("done.\n");

	/* Let's null-terminate the string at the nuline */
	if ((ptr = nindex(commandline, '\n', sizeof commandline)) != NULL)
	    *ptr = '\0';
	/* else what if this fails????? */

	/* and show it to the user */
	IFDEBUG mprintf("CMDLINE: %s\n", commandline);
    }
    else
    {
        IFDEBUG mprintf("Using built-in default command line: %s\n", commandline);
    }

    /* if no command line file was found, use the value initialized */
}

/*
 * copy a string ending in either a blank (LIF), a nuline (user input),
 * or a zero (C) up to
 * at most 'len' bytes in length.  Always be sure dest is zero-terminated.
 */
static void my_lifstrncpy(char *dest, const char *src, int len)
{
    while (len-- && *src != ' ' && *src != '\0' && *src != '\n')
    {
        *dest++ = *src++;
    }
    *dest++ = '\0';
}

static int interact(lif_entry *lifdir, int ndir)
{
    int i, j;
    char buf[80];
    char remainder[LIF_SECTOR_SIZE];		/* for buffering commandline */
    char kname[20];
    char *ptr;

    /* list names of kernels in this LIF volume */
    mprintf("\n\tKernel\tNumber\n\t------\t------\n");
    j = 0;
    for (i = 0; i < ndir; i++)
    {
	if (lifdir[i].type == LIF_VMLINUX_TYPE) {
	    mprintf("\t");
	    for (ptr = lifdir[i].name;
	    		ptr - lifdir[i].name < sizeof lifdir[i].name &&
			*ptr != ' ';
			ptr++) {
		mprintf("%c", *ptr);
	    }
	    mprintf("\t%d\n", j++);
	}
    }

    if (j == 0) {
	mprintf("No Linux kernel images, LIF type %d, found!\n", LIF_VMLINUX_TYPE);
	screwed();
    }

    mprintf("Choose a kernel by number or name\nPALO> ");
    my_strcpy(buf, "0");
    enter_text(buf, sizeof buf - 1);
    mprintf("\n");

#define ISDIGIT(c) ((c) >= '0' && (c) <= '9')

    /* qualify the number */
    if (ISDIGIT(buf[0])) {
	lif_entry *l_vmlinux = NULL;

        if (ISDIGIT(buf[1])) {
	    mprintf("Only single-digit numbers are supported\n");
	    return 0;
	}

	/* got a good number, find the kernel's name */
	j = buf[0] - '0';

	for (i = 0; i < ndir; i++) {
	    if (lifdir[i].type == LIF_VMLINUX_TYPE && j-- == 0) {
		/* remember where this is */
		l_vmlinux = &lifdir[i];
		break;
	    }
	}

	if (l_vmlinux == NULL) {
	    mprintf("Kernel #%c not found\n", buf[0]);
	    return 0;
	}

	my_lifstrncpy(kname, l_vmlinux->name, sizeof l_vmlinux->name);
    }
    else /* user gave a string instead */ {
        my_lifstrncpy(kname, buf, sizeof kname - 1);
	if (lif_lookupname(lifdir, ndir, kname) == NULL) {
	    mprintf("Kernel '%s' not found\n", kname);
	    return 0;
	}
    }
    IFDEBUG mprintf("DEBUG: User specified kernel is named '%s'\n", kname);

    /* modify the commandline to reflect this choice */
    /* first find the end of the current kernel name */
    for (ptr = commandline; *ptr != ' ' && *ptr != '\n' && *ptr != '\0'; ptr++) {
    }

    /* copy the remainder of the commandline to temporary storage */
    my_strcpy(remainder, ptr);

    /* copy kname to commandline */
    my_strcpy(commandline, kname);
    /* add a blank just in case */
    my_strcat(commandline, " ");
    /* append the saved remainder */
    my_strcat(commandline, remainder);

    IFDEBUG mprintf("DEBUG: modified command line: '%s'\n", commandline);
    mprintf("Enter the command line:\nPALO> ");
    enter_text(commandline, sizeof commandline - 1);
    mprintf("\n");
    return 1;
}

static void parse_check_load(lif_entry *lifdir, int ndir)
{
    char *ptr;
    char *undo = NULL;
    char kname[20];
    lif_entry *lif_vmlinux;
    t_bootdata *bootdata;

    /* parse out the LIF kernel name - first token on the line */
    if ((ptr = nindex(commandline, ' ', sizeof commandline)) != NULL)
    {
	undo = ptr;
	*ptr = '\0';
    }

    my_strcpy(kname, commandline);

    /* restore the command line */
    if (undo != NULL)
	*undo = ' ';

    lif_vmlinux = lif_lookupname(lifdir, ndir, kname);

    if (lif_vmlinux == NULL)
    {
	mprintf("ERROR: kernel '%s', not found\n", kname);
	return 0;
    }

    if (lif_vmlinux->start * LIF_SECTOR_SIZE < bd_tell())
    {
	mprintf("ERROR: kernel '%s' must be located after CMDLINE file\n",
		kname);
	return 0;
    }

    /* At some point, need to do the same stuff for the RAMDISK */
    /* but for now, let's get the kernel going */

    flush_all_caches();
    mprintf("Reading kernel file...");
    bd_seek(lif_vmlinux->start * LIF_SECTOR_SIZE);
    bd_read(TEMP_KERNEL_LOCATION,
	    lif_vmlinux->len * LIF_SECTOR_SIZE);
    mprintf("done.\n");
    mprintf("Commandline: '%s'\n", commandline);
    flush_all_caches();

    if (!prepare_kernel())
    {
	mprintf("ERROR couldn't figure out the kernel file\n");
        return 0;
    }

    /* adjust the Kernel_FreeMemStart to 64-byte boundary */
    /* NOTE this is ignored by the current kernel */
    Kernel_FreeMemStart = (Kernel_FreeMemStart + 63) & ~63;
    /* mprintf("free memory starts at    0x%x\n", Kernel_FreeMemStart ); */

    /* NOTE using a fixed address for this is cruddy */
    /* set boot-info-data into structure for Linux-kernel */
    bootdata = (t_bootdata *) ADJ_LOW((unsigned)BOOTDATA_PTR);
    bootdata->data_valid_signature = BOOTDATA_DATA_VALID_SIGNATURE;
    if (initrd_start)
    {
	bootdata->initrd_start = ADJ_HIGH(initrd_start);
	bootdata->initrd_end = ADJ_HIGH(initrd_end);
    } else
    {
	bootdata->initrd_start = bootdata->initrd_end = 0;
    }
    my_strcpy(bootdata->commandline, commandline);

    /* set LED's & print info */
    chassis_write(OSTAT_INIT, 0xCEDF);	/* bootstrap launching kernel */
    mprintf("\nTransferring control to kernel. (At entry point 0x%x)\n", entry_point);

    /* Flush the caches before we start the Kernel... ! */
    flush_all_caches();

    /* now we start our kernel ! */
    exec_kernel(entry_point,
		commandline,
		Kernel_FreeMemStart,
		half_bss_size);
}

/*
 * IPL_main is the continuation of the IPL code which is called by the
 * assembly language stub.
 *
 * We say hello, load the Linux kernel image, and then branch to the kernel
 * entry point.
 *
 * Input:
 *   is_interactive  (0 for non-interactive, 1 for interactive)
 *   next_addr       (address of first doubleword after IPL)
 *
 */

void IPL_main(unsigned is_interactive, unsigned next_addr)
{
    lif_image lifheader;
    lif_entry *lifdir;
    int ndir;

    init_cache();		/* initialize the cache-flushing */

    pdc_console_init();
    chassis_write(OSTAT_INIT, 0xCEC0);	/* bootstrap loaded */
    chassis_write(OSTAT_INIT, 0xCED0);	/* bootstrap in main */

    mprintf("------------------------------------------------------------------------------\n");
    mprintf("\tPALO - PARISC/Linux Bootstrap Version "
		VERSION " (%sinteractive)\n",
		is_interactive ? "" : "non-");
    mprintf("\t\tBy Paul Bame, Helge Deller & Jason Eckhardt\n");
    mprintf("\tBuilt " IPL_BLD_DATE " by " IPL_BLD_GUY "@" IPL_BLD_HOST "\n\n");

    /* This next_addr stuff is a hack, why not wrap it in a simple brk()? */
    next_addr = bd_init(next_addr);	/* setup boot-device I/O buffer */

    mprintf("Reading LIF header...");
    bd_read(&lifheader, sizeof lifheader);
    /* lifmagic and ipl_* have already been checked by firmware, no re-check */

    mprintf("Reading LIF directory...");
    lifdir = (lif_entry *)next_addr;
    next_addr += LIF_SECTOR_SIZE * lifheader.dir_size;
    bd_seek(LIF_SECTOR_SIZE * lifheader.dir_start);
    bd_read(lifdir, LIF_SECTOR_SIZE * lifheader.dir_size);

    ndir = LIF_SECTOR_SIZE * lifheader.dir_size / sizeof (lif_entry);
    mprintf("%d directory slots\n", ndir);

    /* sets the global (yuck) commandline[] */
    init_commandline(lifdir, ndir);

    if (is_interactive)
    {
	while (1)
	{
	    /* interact until we get a syntactically sound command line */
	    while (!interact(lifdir, ndir))
	    	;
	    /* then try to parse and load it */
	    parse_check_load(lifdir, ndir);
	}
    }
    else	/* not interactive */
    {
	parse_check_load(lifdir, ndir);
    }

    /*
     * We only get here if something went wrong.
     */
    screwed();
}
