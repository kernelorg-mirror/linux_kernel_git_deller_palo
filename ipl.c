/*
 * $Id: ipl.c,v 1.1 1999-10-26 21:54:19 bame Exp $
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

#define VERSION "0.1"

#define ADJ_LOW(x)  ((x) & ~0xc0000000)
#define ADJ_HIGH(x) ((x) | 0xc0000000)

/* These should be stable and safe */
#include <linux/som.h>
#include <linux/elf.h>

/* This one MUST be shared so we and the kernel agree, or obsoleted... */
#include <asm-parisc/bootdata.h>

#include "copy-pdc.h"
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
char commandline[79] = DEFAULT_COMMANDLINE;

/* GLOBAL, set by util.c */
int do_not_use_IODC = 0;	/* if set, then IODC is not any longer available */

unsigned initrd_start = 0;	/* will be given to kernel ! */
unsigned initrd_end = 0;

/* if we have interactive mode, then ask for a command-line */
static void query_commandline(int is_interactive)
{
    if (is_interactive)
    {				/* query the command-line */
	mprintf("\nPlease enter the command-line: \n");
	enter_text(commandline, sizeof (commandline) - 1);
	mprintf("\n\n");
    }
}

/*
 * load_kernel:
 * Attempt to load the kernel image from boot device.
 *
 * The kernel image is stored following the IPL on the boot device. Read it
 * into memory at location "load_addr" (load_addr must be 0 MOD 64 aligned
 * for IODC I/O).
 * Returns 1 if load succeeded, or 0 if not.
 *
 * Note that we treat the boot device as a sequential one even if it has
 * random access capability. This is so that we can boot from tapes as well
 * as disks and other random access devices.
 *
 */

static unsigned load_kernel(unsigned load_addr, int is_interactive)
{
    unsigned
     u_addr, u_entry, u_size, i, addr, len, destlen, source, dest;
    /* SOM specific... */
    struct som_hdr *hdr;
    struct som_exec_auxhdr *som;

    /* ELF specific... */
    struct elfhdr *elf_header;
    struct elf_phdr *elf_pheader;

    chassis_write(OSTAT_INIT, 0xCEDB);	/* bootstrap loading kernel */

    //////////////////////////////////////////////////////
    //////////////////////////////////////////////////////
    ////////////////// SOM-KERNEL ////////////////////////
    //////////////////////////////////////////////////////
    //////////////////////////////////////////////////////
    flush_all_caches();

    hdr = (void *)TEMP_KERNEL_LOCATION;

    if ((hdr->system_id != SOM_SID_PARISC_1_0) &&	/* magic number - system */
	(hdr->system_id != SOM_SID_PARISC_1_1) &&
	(hdr->system_id != SOM_SID_PARISC_2_0))
	goto load_ELF;		/* no, it was no SOM-Image ! Try ELF ! */


  load_SOM:
    if (hdr->a_magic != SOM_EXEC_NONSHARE)
    {				/* is it a valid SOM-File ?? */
	mprintf("Invalid SOM-Kernel !\n");
	return 0;
    }
    query_commandline(is_interactive);	/* get the command-line */
#if 0
    check_for_loadable_initrd();	/* evtl. load the ramdisk */
#endif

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


    //////////////////////////////////////////////////////
    //////////////////////////////////////////////////////
    ////////////////// ELF-KERNEL ////////////////////////
    //////////////////////////////////////////////////////
    //////////////////////////////////////////////////////


  load_ELF:

    elf_header = (void *)TEMP_KERNEL_LOCATION;

    if ((elf_header->e_ident[0] != ELFMAG0) ||	/* is this an ELF-Kernel ?? */
	(elf_header->e_ident[1] != ELFMAG1) ||
	(elf_header->e_ident[2] != ELFMAG2) ||
	(elf_header->e_ident[3] != ELFMAG3))
    {
	mprintf("\nKernel has unknown type !\n");
	return 0;
    }
    if (elf_header->e_machine != EM_PARISC)
    {				/* is this a PARISC-Kernel ? */
	mprintf("\nThis Kernel is not for PA-RISC-Machines !\n");
	return 0;
    }
    if (elf_header->e_type != ET_EXEC)
    {				/* is it excecutable ? */
	mprintf("\nThis Kernel is not executable !\n");
	return 0;
    }
    query_commandline(is_interactive);	/* get the command-line */
#if 0
    check_for_loadable_initrd();	/* evtl. load the ramdisk */
#endif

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


#ifdef ENABLE_ELF
    return 1;			/* Ok, it was loaded ! */
#else
    memdump(load_addr + entry_point - 0x2000, 0x40);
    mprintf("The ELF-Support was DISABLED in the source-code !\n");
    mprintf("All above information is only for diagnostic-purposes !\n");
    mprintf("(The Kernel was not really loaded !)\n");
    return 0;			/* since ELF doesn't work right now -> return alway zero !! */
#endif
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
    unsigned i, j;
    t_bootdata *bootdata;
    lif_image lifheader;
    lif_entry lifdirentry, vmlinux;
    unsigned int here;

    init_cache();		/* initialize the cache-flushing */

    pdc_console_init();
    chassis_write(OSTAT_INIT, 0xCEC0);	/* bootstrap loaded */
    chassis_write(OSTAT_INIT, 0xCED0);	/* bootstrap in main */

    mprintf("\n------------------------------------------------------------------------------\n\n");
    mprintf("PALO - PARISC/Linux Bootstrap Version "
		VERSION " (%sinteractive)\n",
		is_interactive ? "" : "non-");
    mprintf("By Paul Bame, Helge Deller & Jason Eckhardt\n");
    mprintf("Built " IPL_BLD_DATE " by " IPL_BLD_GUY "@" IPL_BLD_HOST "\n\n");

    next_addr = bd_init(next_addr);	/* setup boot-device I/O buffer */

    /* read LIF header */
    mprintf("Reading LIF header...");
    bd_read(&lifheader, sizeof lifheader);
    /* lifmagic and ipl_* have already been checked by firmware, no re-check */

    /* read the LIF directory */
    bd_seek(LIF_SECTOR_SIZE * lifheader.dir_start);
    here = bd_tell();
    vmlinux.name[0] = '\0';
    while (bd_tell() - here < LIF_SECTOR_SIZE * lifheader.dir_size)
    {
	bd_read(&lifdirentry, sizeof lifdirentry);
	lifdirentry.name[9] = 0;	/* bad manners probably */
	if (lifdirentry.start != 0)
	{
	    mprintf("%s\t%d\t%d\t%d\n",
		    lifdirentry.name,
		    lifdirentry.type,
		    lifdirentry.start,
		    lifdirentry.len);

	    if (my_strcmp(lifdirentry.name, "VMLINUX ", ' ') != NULL)
	    {
		mprintf("Found VMLINUX\n");
		vmlinux = lifdirentry;
	    }
	}
    }

    if (vmlinux.name[0] != '\0')
    {
	flush_all_caches();
	mprintf("Loading kernel...");
	bd_seek(vmlinux.start * LIF_SECTOR_SIZE);
	bd_read(TEMP_KERNEL_LOCATION,
		vmlinux.len * LIF_SECTOR_SIZE);
	mprintf("done.\n");
	flush_all_caches();
    }
    next_addr = (next_addr + 63) & ~63;
    mprintf("jumping to load_kernel()\n");
    /* Who uses next_addr in load_kernel? */
    if (load_kernel(next_addr, is_interactive))
    {

	/* adjust the Kernel_FreeMemStart to 64-byte boundary */
	Kernel_FreeMemStart = (Kernel_FreeMemStart + 63) & ~63;
	// mprintf("free memory starts at    0x%x\n", Kernel_FreeMemStart );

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

    } else
    {
	mprintf("\nERROR: Kernel was not loaded, cannot continue.\n");
    }

    /*
     * We only get here if something went wrong.
     */
    screwed();
}
