/*
 * MIPS.S -- What is left of code for exceptions, then hand-written fixed-point math with
 * 64-bit products. MIPS.h declares the math.
 */
#include <ASM.H>

/* Room to keep the global pointer in. */
	.rdata
	.align	2
StoredGP:
	.word	0

	.set	noreorder
	.set	noat

/*
 * What is left of code for exceptions. It stands with the data, and nothing in the
 * program calls it. The names are a best guess.
 */
	.data
	.align	2

/* Room for 41 words. A best guess: the 37 registers that Debug_PrintException takes, and four more. */
ExceptionRegisters:
	.space	41*4

/**
 * void Mips_DevelopmentBreak(void)
 *
 * Call the monitor of the development system. What the number asks for is not known.
 */
	.globl	Mips_DevelopmentBreak
Mips_DevelopmentBreak:
	li	a0, 0x20e
	break	1030
	jr	ra
	nop

/**
 * void Mips_RestoreGP(void)
 *
 * Load the global pointer that Mips_StoreGP has kept.
 */
	.globl	Mips_RestoreGP
Mips_RestoreGP:
	la	t0, StoredGP
	lw	gp, 0(t0)
	jr	ra
	nop

/**
 * Uint32 Mips_StoreGP(void)
 *
 * Keep the global pointer, and return the stack pointer.
 */
	.globl	Mips_StoreGP
Mips_StoreGP:
	la	t0, StoredGP
	sw	gp, 0(t0)
	move	v0, sp
	jr	ra
	nop

	.text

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
 * Sint32 Mips_CVecDotProd(CVector *u, CVector *v)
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
