	.level 1.1      

;
; Execution begins here.
;
; We are called by the PDC as:
;
;	$START$(interactive, endaddr)
;
; Where:
;
;	interactive - 0 if not interactive, 1 if interactive.
;
	.SPACE	$TEXT$
	.SUBSPA	$FIRST$		/* this is very very important! */
	.EXPORT $START$,entry
$START$
	; save the old psw in cr28 and nuke the W bit
	ssm	0,%r1
	mtctl	%r1, %cr28
#if WIDE_SAVVY_ASSEMBLER
#define PSW_W_SM 0x200
	rsm	PSW_W_SM, %r1
#else
	.word	0x02000e61
#endif

	; find out where we were loaded
	blr	0,%arg1
	ldo	($START$-bbb)(%arg1), %arg1
bbb
	ldil	L%($global$), %dp
	ldo	R%($global$)(%dp), %dp

	; set up a stack pointer allowing some "malloc" space after _end
	; compute the free mem ptr.  could do this in C except we
	; need it to set the SP before we can call C.
	.import _end, code
	ldil	L%_end, %sp
	ldo	R%(_end)(%sp), %sp

	; free-mem + FREE gives the initial stack pointer
#define FREE ((64+8) * 1024)
	ldil	L%FREE, %r1
	ldo	R%FREE(%r1), %r1
	add	%r1, %sp, %sp

	copy	%sp, %r10

	; align sp to 2^11 (FOR NOW)
	; depi	0,31,11,%sp

	; push a stack frame
	ldo	64(%sp), %sp

	; store arg0 from the firmware
	stw	%arg0, -64(%sp)
	; stw	%arg1, -60(%sp)

	ldil	L%$START$, %arg2
	ldo	R%$START$(%arg2), %arg2

	; call the C code to copy us to our correct destination
	.import precopy, code
	; precopy(interactive, where-start-is-loaded, where-we-want-it)
	bl	precopy, %r2
	nop

	ldw	-64(%sp), %arg0
	; ldw	-60(%sp), %arg1

	.import iplmain,code
	; call iplmain via a register so we can jump from PIC space
	; to non-PIC space
	ldil	L%iplmain, %r3
	ldo	R%iplmain(%r3), %r3

	; we will "return" to non-PIC space
	ldil	L%ret_iplmain, %r2
	ldo	R%ret_iplmain(%r2), %r2

	; second arg is initial SP
	copy	%r10, %arg1

call_iplmain
	; iplmain(interactive, end_address (ignore this), free-ptr)
	bv	0(%r3)
	nop
ret_iplmain

	ldil	L%ret_kernel, %r2
	ldo	R%ret_kernel(%r2), %r2

	ldil	L%commandline, %arg0
	ldo	R%commandline(%arg0), %arg0
	copy	%arg0, %arg1
	ldo	0(0), %arg2
	ldo	0(0), %arg3

	; C prog returns entry point of kernel -- go there */
	bv	0(%ret0)
	nop
ret_kernel

infinite_loop
	b .
	nop

	.subspa $UNWIND_START$,QUAD=0,ALIGN=8,ACCESS=0x2c,SORT=56
	.subspa $UNWIND$MILLICODE$,QUAD=0,ALIGN=8,ACCESS=0x2c,SORT=62
	.subspa $UNWIND_START$       ;Declare subspace start symbols
$UNWIND_START
	.export $UNWIND_START
	.subspa $UNWIND_END$,QUAD=0,ALIGN=8,ACCESS=0x2c,SORT=72
$UNWIND_END
	.export $UNWIND_END

	.SPACE $PRIVATE$
	.SUBSPA $DATA$
	.EXPORT $global$
$global$
	.word	4
	.export commandline,data
commandline
	.blockz	256+4
