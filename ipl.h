/*
 *-----------------------------------------------------------------------------
 *
 * Native PARISC/Linux Project (http://www.thepuffingroup.com/parisc)
 *
 * Description:
 * Various definitions needed by IPL.
 *
 * Original Author.: Jason Eckhardt (jle@cygnus.com)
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
 *-----------------------------------------------------------------------------
 */

#ifndef ___IPL_H___
#define ___IPL_H___

#define IPL_DEBUG

extern void mprintf(char *, ...);

/* rom_interface.c */
extern char *enter_text( char *txt, int maxchars );
extern int bootdev_sread(char *, unsigned int, unsigned int);
extern void chassis_write(unsigned int, unsigned int);
extern int pdc_getc(void);
extern void pdc_putc(unsigned char);
extern void pdc_console_init(void);

extern unsigned int bd_init(unsigned int freememaddr);
extern void bd_read(char *dest, unsigned int count);
extern unsigned int bd_read_unsigned4byte();
extern void bd_seek(unsigned int offset);
extern unsigned int bd_tell();

/* why did they use unsigned instead of pointers? */
extern void memdump(unsigned addr, unsigned size);
extern void fillmem(unsigned dest, unsigned n, char value);
extern void movemem(const unsigned source, unsigned dest, unsigned n);
extern char *my_strcmp(char *name1, char *name2, char token);
/* Should src be const?  why pointers in this one? */
extern void my_strcpy(char *dest, char *src);
extern void my_strcat(char *dest, char *src);
extern void screwed(void);
extern void mprintf(char *s,...);
extern char *nindex(char *s, char c, int len);

/* main.S:exec_kernel() will never return ! */
extern void exec_kernel(unsigned entry_point,
		   char *commandline,
		   unsigned Kernel_FreeMemStart,
		   unsigned half_bss_size);


/* yuck, global data */
extern int do_not_use_IODC;

/* used by main.S */
extern unsigned entry_point;	/* entry-point of the Kernel..    */
extern unsigned rstaddr;
extern unsigned Kernel_FreeMemStart;	/* first usable memory-address    */
extern unsigned half_bss_size;	/* size of BSS in 16bit (2 Bytes) */
extern char commandline[];


/* block size used when talking to IODC routines */
#define BLOCKSIZE ((unsigned) 2048)	// never change !!

/* TEMP_KERNEL_LOCATION is a temporary address, to which the complete
   SOM- or ELF-Kernel-Image will be loaded first.
   Then we move the text- & data-Segments to their real location in
   memory, but we should take care about not to overwrite IODC-Blocks
   below the first 64kB (Flag: do_not_use_IODC) ! [this will change later!]
 */
/* prumpf changed this to a bigger number when we switched to linux-2.3 */
#define TEMP_KERNEL_LOCATION 0x1000000

#define DEFAULT_COMMANDLINE     "vmlinux HOME=/ TERM=LINUX console=ttyS0"

#define LIF_VMLINUX_TYPE	1970
#define LIF_RAMDISK_TYPE	1959

#endif /* ___IPL_H___ */

