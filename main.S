;------------------------------------------------------------------------------
;
; Native PARISC/Linux Project (http://www.thepuffingroup.com/parisc)
;
; Program.........: IPL
; Original Author.: Jason Eckhardt (jle@cygnus.com)
; Initial Revision: 1999-02-13
;
;-------------
; Copyright (C) 1999 Jason L. Eckhardt (jle@cygnus.com)
; Copyright (C) 1999 Helge Deller (helge.deller@ruhr-uni-bochum.de)
; Copyright 1996 1995 by Open Software Foundation, Inc.   
;              All Rights Reserved 
; Copyright (c) 1990 mt Xinu, Inc.  All rights reserved.
; Copyright (c) 1990 University of Utah.  All rights reserved.
;
; This program is free software; you can redistribute it and/or modify
; it under the terms of the GNU General Public License as published by
; the Free Software Foundation; either version 2 of the License, or
; (at your option) any later version.
;
; This program is distributed in the hope that it will be useful,
; but WITHOUT ANY WARRANTY; without even the implied warranty of
; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
; GNU General Public License for more details.
;
; You should have received a copy of the GNU General Public License
; along with this program; if not, write to the Free Software
; Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
;-------------
;
; Notes:
; The IPL/ISL (initial program/system loader) is the OS bootstrap code. It
; is the first code that executes after a reboot or power-on.
;
; This file contains the assembly language portions of the IPL. The code
; only sets up a run-time environment so that we can use C for the real
; work.
; The object code is converted to LIF (logical interchange format) and then
; placed at the beginning of the boot media. 
;
; Input processor/system state from PDC:
;   0. No stack pointer!
;   1. Kernel mode.
;   2. All bits in PSW clear except for bit Q.
;   3. CR0, CR8-CR13, CR15, CR16, and CR23 are clear (others undefined).
;   4. GR26 and GR25 contain the two IPL arguments.
;   5. Cache has been flushed or is not valid.
;   6. TLB??
;   7. "Page Zero" is setup. In particular, IODC_IO entry points for the
;      boot device, console device, and keyboard device are setup. This
;      means our boot can simply use IODC_IO calls for console messaging.
;   8. In a multiprocessor system, the other processors are halted or waiting
;      for a rendezvous interrupt.
;
; The entire IPL code size must be no greater than 256Kbytes.
;
;------------------------------------------------------------------------------

	.level 1.1      

RELOC   	.equ 0x500000
STACK_BASE	.equ RELOC+0xA0000 ;;;;;; RELOC-32768

/*
    Linker complains if I don't have this.
*/
	.SPACE $TEXT$
	.SUBSPA $UNWIND_START$,QUAD=0,ALIGN=8,ACCESS=0x2C,SORT=56
	.EXPORT $UNWIND_START
$UNWIND_START
	.SUBSPA $UNWIND_END$,QUAD=0,ALIGN=8,ACCESS=0x2C,SORT=73
	.EXPORT $UNWIND_END
$UNWIND_END


;------------------------------------------------------------------------------
; IPL Entry point.
;
; The PDC launches IPL in the following manner (IPL should never return):
;   gr26 (arg0) = is_interactive (0 for non-interactive, 1 for interactive)
;   gr25 (arg1) = next_addr      (pointer to first doubleword after IPL)
;   branch IPL_entry_point
;
; This code relocates the boot-code to RELOC and starts then IPL_main().
;
;------------------------------------------------------------------------------

	
;
; Execution begins here.
;
; We are called by the PDC as:
;
;	begin(interactive, endaddr)
;
; Where:
;
;	interactive - 0 if not interactive, 1 if interactive.
;
	.SPACE	$TEXT$
	.SUBSPA	$FIRST$
	.EXPORT	begin
	.import IPL_main,code
	.import rstaddr,data
	.EXPORT $START$,entry
$START$
begin
	blr	%r0,%r5			; Get address of `boff' into `r5',
	ldo	begin-boff(%r5),%r5	;   and subtract to get "begin".
boff
	ldil	L%RELOC,%r4
	ldo	R%RELOC(%r4),%r4
	ldo	start-begin(%r4),%rp
	ldil	L%edata,%r3
	ldo	R%edata(%r3),%r3		; Get address of edata.
	ldil	L%begin,%r1
	ldo	R%begin(%r1),%r1		; Get address of begin
	sub	%r3,%r1,%r3		; Subtract to get # to bytes to copy
copyloop				; do
	ldwm	4(%r5),%r1		;   *r4++ = *r5++;
	addib,>= -4,%r3,copyloop		; while (--r3 >= 0);
	stwm	%r1,4(%r4)
	
	ldil	L%$global$,%dp
	ldo	R%$global$(%dp),%dp
	ldil	L%start,%r1
	ldo	R%start(%r1),%r1
	sub	%dp,%r1,%dp		; Subtract to get difference
	add	%rp,%dp,%dp		;   and relocate it.
	
;
; We have relocated ourself to RELOC.  If we are running on a machine
; with separate instruction and data caches, we must flush our data
; cache before trying to execute the code starting at rp.
;
	ldil	L%RELOC,%r22		; Set %t1 to start of relocated code.
	ldo	R%RELOC(%r22),%r22
	ldil	L%edata,%r21		; Set r21 to address of edata
	ldo	R%edata(%r21),%r21
	ldil	L%begin,%r1		; set %r1 to address of begin
	ldo	R%begin(%r1),%r1
	sub	%r21,%r1,%r21		; Subtract to get length
	mtsp	%r0,%sr0			; Set sr0 to kernel space.
	ldo	-1(%r21),%r21
	fdc	%r21(0,%r22)
loop	addib,>,n -16,%r21,loop		; Decrement by cache line size (16).
	fdc	%r21(0,%r22)
	fdc	0(0,%r22)		; Flush first word at addr to handle
	sync				;   arbitrary cache line boundary.
	nop				; Prevent prefetching.
	nop
	nop
	nop
	nop
	nop
	nop
	bv	%r0(%rp)			; Jump to relocated start
	stw	%rp,rstaddr-$global$(%dp) ;   saving address for _rtt.
		
start
	ldil	L%STACK_BASE,%sp
	ldo	R%STACK_BASE(%sp),%sp
	nop ; dep	%r0,31,6,%sp		;   and ensure maximum alignment.
	
	nop;;;bl	pdc_init,%rp		; Initialize PDC and related variables
	ldo	64(%sp),%sp		;   and push our first stack frame.
	nop
	
	b	IPL_main		; Call main(),
	ldw	rstaddr-$global$(%dp),%rp ;   a return will go back to start().
	


/*
 *  exec_kernel(entry_point, &commandline, Kernel_FreeMemStart, half_bss_size );
 *  exec_kernel() calls our kernel...
 */

		
	.EXPORT	exec_kernel,code
	.PROC
	.CALLINFO
	.ENTRY
exec_kernel
	mtsm	%r0			; Disable traps and interrupts.
	mtctl	%r0,%cr17			; Clear two-level IIA Space Queue
	mtctl	%r0,%cr17			;    effectively setting kernel space.
	mtctl	%arg0,%cr18		; Stuff entry point into head of IIA
	ldo	4(%arg0),%arg0		;    Offset Queue, and entry point + 4
	mtctl	%arg0,%cr18		;    into tail of IIA Offset Queue.
	ldi	0x9,%arg0		; Set PSW Q & I bits (collect intrpt
	mtctl	%arg0,%ipsw		;    state, allow external intrpts).
	copy	%arg2,%arg0		; commandline to arg1
					; arg3 is not changed..
	.EXIT
	rfi				; begin execution of kernel.
	nop
	.PROCEND
	

;------------------------------------------------------------------------------
; Define $global$ (C runtime).
;------------------------------------------------------------------------------
	.SPACE $PRIVATE$
	.SUBSPA $GLOBAL$
	.EXPORT $global$
$global$
	.word	0


;
; We are guaranteed that $BSS$ comes after Initialized $DATA$.
; So, when we relocate ourselves, we need to copy everything from
; "begin" to "edata".
;
	.SPACE	$PRIVATE$
	.SUBSPA	$BSS$
edata
	.BLOCK	4
	

	.end
