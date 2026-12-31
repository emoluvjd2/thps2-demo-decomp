	.file	1 "check.ii"
gcc2_compiled.:
__gnu_compiled_cplusplus:
	.text
	.align	2
	.globl	Sum__Fi
	.align	2
	.globl	__6Squarei
	.align	2
	.globl	Area__6Squarei

	.lcomm	calls.12,4
	.rdata
	.align	2
$LC0:
	.ascii	"a shape with an area\000"
	.sdata
	.align	2
$LC1:
	.ascii	"none\000"
	.text
	.align	2
	.globl	Name__FP5Shape
	.globl	gCount
	.sdata
	.align	2
gCount:
	.word	3
	.globl	gTable
	.data
	.align	2
gTable:
	.word	1
	.word	2
	.word	3
	.space	244
	.globl	__vt_6Square
	.sdata
	.align	3
__vt_6Square:
	.word	0
	.word	0
	.word	_._6Square
	.word	Area__6Squarei
	.text
	.align	2
	.globl	_._6Square

	.extern	__vt_5Shape, 16

	.text
	.text
	.ent	Sum__Fi
Sum__Fi:
	.frame	$sp,0,$31		# vars= 0, regs= 0/0, args= 0, extra= 0
	.mask	0x00000000,0
	.fmask	0x00000000,0
	move	$6,$0
	.set	noreorder
	.set	nomacro
	blez	$4,$L5
	move	$7,$0
	.set	macro
	.set	reorder

	lw	$8,gCount
	lui	$2,%hi(gTable) # high
	addiu	$5,$2,%lo(gTable) # low
$L7:
	lw	$3,0($5)
	#nop
	mult	$3,$8
	addu	$5,$5,4
	addu	$6,$6,1
	slt	$2,$6,$4
	mflo	$3
	#nop
	.set	noreorder
	.set	nomacro
	bne	$2,$0,$L7
	addu	$7,$7,$3
	.set	macro
	.set	reorder

$L5:
	.set	noreorder
	.set	nomacro
	j	$31
	move	$2,$7
	.set	macro
	.set	reorder

	.end	Sum__Fi
	.text
	.ent	__6Squarei
__6Squarei:
	.frame	$sp,0,$31		# vars= 0, regs= 0/0, args= 0, extra= 0
	.mask	0x00000000,0
	.fmask	0x00000000,0
	move	$6,$0
	addu	$7,$4,8
	la	$2,__vt_6Square
	li	$3,4			# 0x4
	sw	$2,4($4)
	sw	$3,0($4)
$L17:
	addu	$2,$5,$6
	sh	$2,0($7)
	addu	$6,$6,1
	slt	$2,$6,4
	.set	noreorder
	.set	nomacro
	bne	$2,$0,$L17
	addu	$7,$7,2
	.set	macro
	.set	reorder

	.set	noreorder
	.set	nomacro
	j	$31
	move	$2,$4
	.set	macro
	.set	reorder

	.end	__6Squarei
	.text
	.ent	Area__6Squarei
Area__6Squarei:
	.frame	$sp,0,$31		# vars= 0, regs= 0/0, args= 0, extra= 0
	.mask	0x00000000,0
	.fmask	0x00000000,0
	li	$2,-1840709632			# 0x92490000
	andi	$3,$5,0x3
	sll	$3,$3,1
	addu	$3,$4,$3
	lhu	$6,8($3)
	ori	$2,$2,0x2493
	sll	$6,$6,16
	sra	$8,$6,16
	mult	$8,$2
	mfhi	$2
	#nop
	lw	$7,0($4)
	#nop
	mult	$7,$5
	lw	$3,gCount
	#nop
	addu	$3,$3,1
	sra	$6,$6,31
	sw	$3,gCount
	addu	$2,$2,$8
	sra	$2,$2,2
	subu	$2,$2,$6
	sll	$2,$2,16
	sra	$2,$2,16
	mflo	$7
	#nop
	.set	noreorder
	.set	nomacro
	j	$31
	addu	$2,$7,$2
	.set	macro
	.set	reorder

	.end	Area__6Squarei
	.text
	.ent	Name__FP5Shape
Name__FP5Shape:
	.frame	$sp,24,$31		# vars= 0, regs= 1/0, args= 16, extra= 0
	.mask	0x80000000,-8
	.fmask	0x00000000,0
	lui	$6,%hi(gTable+20) # high
	lw	$2,calls.12
	lw	$3,4($4)
	lw	$5,%lo(gTable+20)($6)
	subu	$sp,$sp,24
	sw	$31,16($sp)
	addu	$2,$2,1
	sw	$2,calls.12
	lw	$2,12($3)
	#nop
	jal	$31,$2
	.set	noreorder
	.set	nomacro
	blez	$2,$L24
	lui	$2,%hi($LC0) # high
	.set	macro
	.set	reorder

	.set	noreorder
	.set	nomacro
	j	$L25
	addiu	$2,$2,%lo($LC0) # low
	.set	macro
	.set	reorder

$L24:
	lui	$2,%hi($LC1) # high
	addiu	$2,$2,%lo($LC1) # low
$L25:
	lw	$31,16($sp)
	#nop
	.set	noreorder
	.set	nomacro
	j	$31
	addu	$sp,$sp,24
	.set	macro
	.set	reorder

	.end	Name__FP5Shape
	.text
	.ent	_._6Square
_._6Square:
	.frame	$sp,24,$31		# vars= 0, regs= 1/0, args= 16, extra= 0
	.mask	0x80000000,-8
	.fmask	0x00000000,0
	subu	$sp,$sp,24
	sw	$31,16($sp)
	jal	_._5Shape
	lw	$31,16($sp)
	#nop
	.set	noreorder
	.set	nomacro
	j	$31
	addu	$sp,$sp,24
	.set	macro
	.set	reorder

	.end	_._6Square
