	.level 1.1      

;!
;! Execution begins here.
;!
;! We are called by the PDC as:
;!
;!	$START$(interactive, endaddr)
;!
;! Where:
;!
;!	interactive - 0 if not interactive, 1 if interactive.
;!
	.text
	.EXPORT $START$,entry
$START$:
	b,n	continue	; This branch instruction may be used
				; by 'palo' to determine whether a boot
				; loader file really is a boot loader, so
				; if you change it palo may start failing.
	.word	0		; This word is available for inserting a
				; checksum when necessary, as on an ISO
				; image where we have to preserve the
				; integrity of this ELF executable file.
continue:
	;! save the old psw in cr28 and nuke the W bit
	ssm	0,%r1
	mtctl	%r1, %cr28

	.level 2.0
#define PSW_W_SM 0x200
	rsm	PSW_W_SM, %r1

	.level 1.1

	;! find out where we were loaded
	blr	0,%arg1
	ldo	($START$-bbb)(%arg1), %arg1
bbb:
	ldil	L%($global$), %dp
	ldo	R%($global$)(%dp), %dp

	;! Initial %sp = align(_end)
	.import _end, code
	ldil	L%_end, %sp
	ldo	R%(_end)(%sp), %sp

	;! At least a double-word-aligned stack is required esp for PDC
	;! align sp to 2^6 for no particularly good reason
	addi	63, %sp, %sp
	depi	0,31,6,%sp

	;! save %sp in case I test unwind() code at some point
	copy	%sp, %r10

	;! push a stack frame
	ldo	64(%sp), %sp

	;! store arg0 from the firmware
	stw	%arg0, -64(%sp)
	;! stw	%arg1, -60(%sp)

	ldil	L%$START$, %arg2
	ldo	R%$START$(%arg2), %arg2

	;! call the C code to copy us to our correct destination
	.import precopy, code
	;! precopy(interactive, where-start-is-loaded, where-we-want-it)
	bl	precopy, %r2
	nop

	ldw	-64(%sp), %arg0
	;! ldw	-60(%sp), %arg1

	.import iplmain,code
	;! call iplmain via a register so we can jump from PIC space
	;! to non-PIC space
	ldil	L%iplmain, %r3
	ldo	R%iplmain(%r3), %r3

	;! we will "return" to non-PIC space
	ldil	L%ret_iplmain, %r2
	ldo	R%ret_iplmain(%r2), %r2

	;! second arg is initial SP
	copy	%r10, %arg1

call_iplmain:
	;! kernel-entry = iplmain(interactive, end_address (ignore this), free-ptr)
	bv	0(%r3)
	nop
ret_iplmain:

	ldil	L%ret_kernel, %r2
	ldo	R%ret_kernel(%r2), %r2

	;! kernel(any-big-number, command-line, rd-start, rd-end)
	ldil	L%commandline, %arg0
	ldo	R%commandline(%arg0), %arg0
	copy	%arg0, %arg1
	ldil	L%(rd_start), %arg2
	ldw	R%(rd_start)(%arg2), %arg2
	ldil	L%(rd_end), %arg3
	ldw	R%(rd_end)(%arg3), %arg3
	bv	0(%ret0)
	nop
ret_kernel:

infinite_loop:
	b .
	nop

	.data
	.align 4
	.export $global$,data
$global$:
	.word	4
	.export commandline,data
	.export rd_start,data
	.export rd_end,data
commandline:
	.blockz	256+4
rd_start:
	.blockz 4
rd_end:
	.blockz 4
