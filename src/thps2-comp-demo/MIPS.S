/*
 * MIPS.S -- Lists of file sizes, and hand-written fixed-point math with 64-bit
 * products. MIPS.h declares all of it.
 */
#include <ASM.H>

/* Room to keep the global pointer in. Nothing uses it. */
	.rdata
	.align	2
StoredGP:
	.word	0

	.text
	.set	noreorder
	.set	noat

/**
 * Lists of file sizes in bytes, in whole sectors of the disc. A list is a name,
 * padded to a word, then the sizes and then -1. An empty name ends the table.
 * Front_Init notes the address, but nothing reads the sizes.
 */
	.align	2
	.globl	SizesFile
SizesFile:
	.ascii	"common\000"
	.align	2
	.word	2048, 2048, 464896, 28672, 53248, 0, -1
	.ascii	"skate_t\000"
	.align	2
	.word	518144, 28672, 53248, 204800, 6144, -1
	.ascii	"skschl_t\000"
	.align	2
	.word	518144, 28672, 53248, 337920, 22528, 483328, -1
	.ascii	"skvans_t\000"
	.align	2
	.word	518144, 28672, 53248, 0, 208896, -1
	.byte	0
	.align	2

/**
 * Sint32 Mips_DotProd2Sign(Sint32 a, Sint32 b, Sint32 c, Sint32 d)
 *
 * The sign of a * b + c * d: -1, 0 or 1.
 */
	.globl	Mips_DotProd2Sign
Mips_DotProd2Sign:
	mult	a0, a1
	mflo	v0
	mfhi	v1
	move	t0, zero
	nop
	mult	a2, a3
	mflo	t2
	mfhi	t3
	addu	v0, v0, t2
	sltu	a3, v0, t2
	addu	v1, v1, a3
	addu	v1, v1, t3
	or	v0, v0, v1
	beqz	v0, SignZero
	ori	t0, t0, 1
	bgez	v1, SignReturn
	nop
	negu	t0, t0
SignReturn:
	jr	ra
	move	v0, t0
SignZero:
	jr	ra
	nop

/**
 * Sint32 Mips_FixMul(Sint32 a, Sint32 b)
 *
 * Multiply two numbers with 12 bits of fraction.
 */
	.globl	Mips_FixMul__Fii
Mips_FixMul__Fii:
	mult	a0, a1
	mflo	v0
	mfhi	v1
	srl	v0, v0, 0xc
	sll	v1, v1, 0x14
	jr	ra
	or	v0, v0, v1

/**
 * Sint32 Mips_DotProd2(Sint32 a, Sint32 b, Sint32 c, Sint32 d)
 *
 * a * b + c * d for numbers with 12 bits of fraction.
 */
	.globl	Mips_DotProd2
Mips_DotProd2:
	mult	a0, a1
	mflo	v0
	mfhi	v1
	nop
	nop
	mult	a2, a3
	mflo	t2
	mfhi	t3
	addu	v0, v0, t2
	sltu	a3, v0, t2
	addu	v1, v1, a3
	addu	v1, v1, t3
	srl	v0, v0, 0xc
	sll	v1, v1, 0x14
	jr	ra
	or	v0, v0, v1

/**
 * Sint32 Mips_CVecDotProd(CVector *a, CVector *b)
 *
 * The dot product of two vectors with 12 bits of fraction.
 */
	.globl	Mips_CVecDotProd__FP7CVectorT0
Mips_CVecDotProd__FP7CVectorT0:
	lw	t0, 0(a0)
	lw	t1, 0(a1)
	nop
	mult	t0, t1
	lw	t0, 4(a0)
	lw	t1, 4(a1)
	mflo	v0
	mfhi	v1
	nop
	nop
	mult	t0, t1
	lw	t0, 8(a0)
	lw	t1, 8(a1)
	mflo	t2
	mfhi	t3
	addu	v0, v0, t2
	sltu	a3, v0, t2
	mult	t0, t1
	addu	v1, v1, a3
	addu	v1, v1, t3
	mflo	t2
	mfhi	t3
	addu	v0, v0, t2
	sltu	a3, v0, t2
	addu	v1, v1, a3
	addu	v1, v1, t3
	srl	v0, v0, 0xc
	sll	v1, v1, 0x14
	jr	ra
	or	v0, v0, v1
