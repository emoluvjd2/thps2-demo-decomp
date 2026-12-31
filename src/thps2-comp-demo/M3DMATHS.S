/*
 * M3DMATHS.S -- Hand-written vector and matrix routines of the 3D library. A
 * packed matrix has two values to a word. M3DMATHS.h declares the routines the
 * C++ files call. M3DASM.S calls the other two, M3dMaths_TransposeMatrix and
 * M3dMaths_OriginAgainstPlaneTest.
 */
#include "M3DASM_INC.h"

	.text
	.set	noreorder
	.set	noat

/**
 * void M3dMaths_SetIdentityRotation(MATRIX *pMatrix)
 *
 * Set the rotation of a matrix to one that turns nothing.
 */
	.globl	M3dMaths_SetIdentityRotation__FP6MATRIX
M3dMaths_SetIdentityRotation__FP6MATRIX:
	li	t0, 4096
	sw	t0, 0(a0)
	sw	zero, 4(a0)
	sw	t0, 8(a0)
	sw	zero, 12(a0)
	jr	ra
	sw	t0, 16(a0)

/**
 * void M3dMaths_MulRotMatrix(MATRIX *pMatrixIn, MATRIX *pMatrixOut)
 *
 * Multiply the rotation matrix in the GTE by a matrix, one column at a time.
 */
	.globl	M3dMaths_MulRotMatrix__FP6MATRIXT0
M3dMaths_MulRotMatrix__FP6MATRIXT0:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t3, 12(a0)
	mtc2	t0, C2_IR1
	srl	t9, t1, 16
	mtc2	t9, C2_IR2
	mtc2	t3, C2_IR3
	srl	t0, t0, 16
	srl	t3, t3, 16
	MVMVA(1, 0, 3, 3, 0)
	lw	t2, 8(a0)
	mfc2	t5, C2_MAC1
	mfc2	t6, C2_MAC2
	mfc2	t7, C2_MAC3
	mtc2	t0, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	srl	t2, t2, 16
	andi	t5, t5, 0xffff
	MVMVA(1, 0, 3, 3, 0)
	lw	t4, 16(a0)
	sll	t6, t6, 16
	andi	t7, t7, 0xffff
	mfc2	t8, C2_MAC1
	mfc2	t9, C2_MAC2
	mfc2	t0, C2_MAC3
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t4, C2_IR3
	sll	t8, t8, 16
	or	t5, t5, t8
	MVMVA(1, 0, 3, 3, 0)
	sw	t5, 0(a1)
	andi	t9, t9, 0xffff
	sll	t0, t0, 16
	or	t7, t7, t0
	sw	t7, 12(a1)
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	mfc2	t3, C2_MAC3
	andi	t1, t1, 0xffff
	or	t1, t1, t6
	sw	t1, 4(a1)
	sll	t2, t2, 16
	or	t9, t9, t2
	sw	t9, 8(a1)
	jr	ra
	sw	t3, 16(a1)

/**
 * void M3dMaths_MulLcmMatrix(MATRIX *pMatrixIn, MATRIX *pMatrixOut)
 *
 * As M3dMaths_MulRotMatrix, with the light color matrix in the GTE.
 */
	.globl	M3dMaths_MulLcmMatrix__FP6MATRIXT0
M3dMaths_MulLcmMatrix__FP6MATRIXT0:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t3, 12(a0)
	mtc2	t0, C2_IR1
	srl	t9, t1, 16
	mtc2	t9, C2_IR2
	mtc2	t3, C2_IR3
	srl	t0, t0, 16
	srl	t3, t3, 16
	MVMVA(1, 2, 3, 3, 0)
	lw	t2, 8(a0)
	mfc2	t5, C2_MAC1
	mfc2	t6, C2_MAC2
	mfc2	t7, C2_MAC3
	mtc2	t0, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	srl	t2, t2, 16
	andi	t5, t5, 0xffff
	MVMVA(1, 2, 3, 3, 0)
	lw	t4, 16(a0)
	sll	t6, t6, 16
	andi	t7, t7, 0xffff
	mfc2	t8, C2_MAC1
	mfc2	t9, C2_MAC2
	mfc2	t0, C2_MAC3
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t4, C2_IR3
	sll	t8, t8, 16
	or	t5, t5, t8
	MVMVA(1, 2, 3, 3, 0)
	sw	t5, 0(a1)
	andi	t9, t9, 0xffff
	sll	t0, t0, 16
	or	t7, t7, t0
	sw	t7, 12(a1)
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	mfc2	t3, C2_MAC3
	andi	t1, t1, 0xffff
	or	t1, t1, t6
	sw	t1, 4(a1)
	sll	t2, t2, 16
	or	t9, t9, t2
	sw	t9, 8(a1)
	jr	ra
	sw	t3, 16(a1)

/**
 * void M3dMaths_RotMatrixYXZ(SVECTOR *pAngles, MATRIX *pMatrix)
 *
 * Make the matrix that turns about the Z, then the X and then the Y axis.
 * rcossin_tbl has the sine of each of the 4096 angles in the low halfword and
 * its cosine in the high one. The GTE rotation matrix is used for the products
 * and restored.
 */
	.globl	M3dMaths_RotMatrixYXZ__FP7SVECTORP6MATRIX
M3dMaths_RotMatrixYXZ__FP7SVECTORP6MATRIX:
	lw	t1, 0(a0)
	cfc2	t8, C2_R11R12
	cfc2	t9, C2_R31R32
	mtc2	zero, C2_VZ0
	lui	t5, %hi(rcossin_tbl)
	lw	t2, 4(a0)
	andi	t0, t1, 0xfff
	sll	t0, t0, 2		/* t0: sine and cosine of X */
	addu	t0, t0, t5
	lw	t0, %lo(rcossin_tbl)(t0)
	andi	t2, t2, 0xfff
	sll	t2, t2, 2		/* t2: of Z */
	addu	t2, t2, t5
	lw	t2, %lo(rcossin_tbl)(t2)
	ctc2	t0, C2_R11R12
	srl	t7, t0, 16
	ctc2	t7, C2_R31R32
	andi	t3, t2, 0xffff
	mtc2	t3, C2_VXY0
	srl	t1, t1, 14
	andi	t1, t1, 0x3ffc
	MVMVA(1, 0, 0, 3, 0)
	addu	t1, t1, t5
	lw	t1, %lo(rcossin_tbl)(t1)	/* of Y */
	srl	t3, t2, 16
	mtc2	t3, C2_VXY0
	srl	t3, t1, 16
	sll	t6, t1, 16
	subu	t3, t3, t6
	mfc2	t4, C2_IR1
	mfc2	t5, C2_IR3
	MVMVA(1, 0, 0, 3, 0)
	ctc2	t1, C2_R11R12
	ctc2	t3, C2_R31R32
	xor	t4, t4, t2
	andi	t4, t4, 0xffff
	xor	t4, t4, t2
	mtc2	t4, C2_VXY0
	mfc2	t6, C2_IR3
	mfc2	t4, C2_IR1
	MVMVA(1, 0, 0, 3, 0)
	sll	t3, t2, 16
	andi	t4, t4, 0xffff
	subu	t4, t4, t3
	mtc2	t4, C2_VXY0
	mfc2	t4, C2_IR1
	mfc2	t3, C2_IR3
	MVMVA(1, 0, 0, 3, 0)
	sh	t4, 0(a1)
	sh	t3, 12(a1)
	sh	t5, 6(a1)
	mtc2	t7, C2_VXY0
	negu	t5, t0
	mfc2	t4, C2_IR1
	mfc2	t3, C2_IR3
	MVMVA(1, 0, 0, 3, 0)
	sh	t4, 2(a1)
	sh	t3, 14(a1)
	sh	t5, 10(a1)
	sh	t6, 8(a1)
	ctc2	t8, C2_R11R12
	ctc2	t9, C2_R31R32
	mfc2	t4, C2_IR1
	mfc2	t3, C2_IR3
	sh	t4, 4(a1)
	jr	ra
	sh	t3, 16(a1)

/**
 * void M3dMaths_ScaleMatrix(Item *pItem, MATRIX *pMatrix)
 *
 * Multiply each column of a matrix by the item's scale along that axis.
 */
	.globl	M3dMaths_ScaleMatrix__FP4ItemP6MATRIX
M3dMaths_ScaleMatrix__FP4ItemP6MATRIX:
	lh	t0, ITEM_XSCALE(a0)
	lh	t1, 0(a1)
	lh	t2, 6(a1)
	lh	t3, 12(a1)
	mtc2	t0, C2_IR0
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	nop
	nop
	GPF(1)
	lh	t0, ITEM_YSCALE(a0)
	lh	t1, 2(a1)
	lh	t2, 8(a1)
	lh	t3, 14(a1)
	mfc2	t4, C2_IR1
	mfc2	t5, C2_IR2
	mfc2	t6, C2_IR3
	mtc2	t0, C2_IR0
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	sh	t4, 0(a1)
	sh	t5, 6(a1)
	GPF(1)
	sh	t6, 12(a1)
	lh	t0, ITEM_ZSCALE(a0)
	lh	t1, 4(a1)
	lh	t2, 10(a1)
	lh	t3, 16(a1)
	mfc2	t4, C2_IR1
	mfc2	t5, C2_IR2
	mfc2	t6, C2_IR3
	mtc2	t0, C2_IR0
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	sh	t4, 2(a1)
	sh	t5, 8(a1)
	GPF(1)
	sh	t6, 14(a1)
	mfc2	t4, C2_IR1
	mfc2	t5, C2_IR2
	mfc2	t6, C2_IR3
	sh	t4, 4(a1)
	sh	t5, 10(a1)
	sh	t6, 16(a1)
	jr	ra
	nop

/**
 * void M3dMaths_TransposeMatrix(MATRIX *pMatrix)
 *
 * Exchange the rows and columns of a rotation in place, which turns it into the
 * opposite rotation.
 */
	.globl	M3dMaths_TransposeMatrix__FP6MATRIX
M3dMaths_TransposeMatrix__FP6MATRIX:
	lh	t0, 2(a0)
	lh	t1, 4(a0)
	lh	t2, 6(a0)
	lh	t3, 10(a0)
	lh	t4, 12(a0)
	lh	t5, 14(a0)
	sh	t0, 6(a0)
	sh	t1, 12(a0)
	sh	t2, 2(a0)
	sh	t3, 14(a0)
	sh	t4, 4(a0)
	sh	t5, 10(a0)
	jr	ra
	nop

/**
 * Sint32 M3dMaths_SquareRoot0(Sint32 x)
 *
 * Look the square root up from the twelve highest bits of the value, after
 * shifting it by an even number of places. SqrtTable starts with the root of
 * 1024, the lowest value that a shift can leave.
 */
	.globl	M3dMaths_SquareRoot0__Fi
M3dMaths_SquareRoot0__Fi:
	mtc2	a0, C2_LZCS
	lui	v0, %hi(SqrtTable-2048)
	nop
	mfc2	t0, C2_LZCR		/* leading zeros */
	bltz	a0, SquareRootUnshifted
	andi	t0, t0, 0xfe
	sllv	a0, a0, t0
	srl	a0, a0, 20
	sll	a0, a0, 1
	add	a0, v0, a0
	lhu	v0, %lo(SqrtTable-2048)(a0)
	srl	t0, t0, 1
	jr	ra
	srlv	v0, v0, t0
SquareRootUnshifted:
	srl	a0, a0, 20
	sll	a0, a0, 1
	add	a0, v0, a0
	lhu	v0, %lo(SqrtTable-2048)(a0)
	jr	ra
	nop

/**
 * Sint32 M3dMaths_MulDiv64(Sint32 m1, Sint32 m2, Sint32 d)
 *
 * Multiply two values and divide the 64-bit product, bit by bit.
 */
	.globl	M3dMaths_MulDiv64__Fiii
M3dMaths_MulDiv64__Fiii:
	multu	a0, a1
	li	t0, 32
	mfhi	t1
	mflo	t2
DivideBit:
	sll	t1, t1, 1
	srl	t3, t2, 31
	or	t1, t1, t3
	sltu	t3, t1, a2
	bnez	t3, DivideNextBit
	sll	v0, v0, 1
	subu	t1, t1, a2
	ori	v0, v0, 0x1
DivideNextBit:
	addiu	t0, t0, -1
	bnez	t0, DivideBit
	sll	t2, t2, 1
	jr	ra
	nop

/**
 * void M3dMaths_ZeroMat(Uint16 *pMat)
 *
 * Clear the nine values of a rotation.
 */
	.globl	M3dMaths_ZeroMat__FPUs
M3dMaths_ZeroMat__FPUs:
	sw	zero, 0(a0)
	sw	zero, 4(a0)
	sw	zero, 8(a0)
	sw	zero, 12(a0)
	sh	zero, 16(a0)
	jr	ra
	nop

/**
 * void M3dMaths_CopyMat(Uint16 *pSource, Uint16 *pDest)
 *
 * Copy the nine values of a rotation.
 */
	.globl	M3dMaths_CopyMat__FPUsT0
M3dMaths_CopyMat__FPUsT0:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lhu	t4, 16(a0)
	sw	t0, 0(a1)
	sw	t1, 4(a1)
	sw	t2, 8(a1)
	sw	t3, 12(a1)
	sh	t4, 16(a1)
	jr	ra
	nop

/**
 * void M3dMaths_TransposeMat(Uint16 *pSource, Uint16 *pDest)
 *
 * Write a rotation with its rows and columns exchanged to another one.
 */
	.globl	M3dMaths_TransposeMat__FPUsT0
M3dMaths_TransposeMat__FPUsT0:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lhu	t4, 16(a0)
	xor	t5, t0, t1
	andi	t5, t5, 0xffff
	xor	t5, t5, t1
	sw	t5, 0(a1)
	xor	t5, t3, t0
	andi	t5, t5, 0xffff
	xor	t5, t5, t0
	sw	t5, 4(a1)
	xor	t5, t2, t3
	andi	t5, t5, 0xffff
	xor	t5, t5, t3
	sw	t5, 8(a1)
	xor	t5, t1, t2
	andi	t5, t5, 0xffff
	xor	t5, t5, t2
	sw	t5, 12(a1)
	sh	t4, 16(a1)
	jr	ra
	nop

/**
 * void M3dMaths_TransformLastVec(Uint16 *pMat)
 *
 * Turn the vector in the GTE by a matrix.
 */
	.globl	M3dMaths_TransformLastVec__FPUs
M3dMaths_TransformLastVec__FPUs:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lw	t4, 16(a0)
	mfc2	t5, C2_IR1
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	nop
	nop
	MVMVA(1, 0, 3, 3, 0)
	jr	ra
	nop

/**
 * void M3dMaths_TransformVec0(Uint16 *pMat)
 *
 * Turn vector 0 of the GTE by a matrix. The result takes the place of the vector
 * that the routines below work on.
 */
	.globl	M3dMaths_TransformVec0__FPUs
M3dMaths_TransformVec0__FPUs:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lw	t4, 16(a0)
	mfc2	t5, C2_IR1
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	nop
	nop
	MVMVA(1, 0, 0, 3, 0)
	jr	ra
	nop

/**
 * Sint32 M3dMaths_LastVecMagnitude(void)
 *
 * Return the length of the vector in the GTE.
 */
	.globl	M3dMaths_LastVecMagnitude__Fv
M3dMaths_LastVecMagnitude__Fv:
	SQR(0)
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	mfc2	t3, C2_MAC3
	addu	a0, t1, t2
	j	M3dMaths_SquareRoot0__Fi
	addu	a0, a0, t3

/**
 * void M3dMaths_CrossWithLastVec12(Vec *pVec)
 *
 * Replace the vector in the GTE by the cross product of pVec with it, which has
 * 12 bits of fraction.
 */
	.globl	M3dMaths_CrossWithLastVec12__FP3Vec
M3dMaths_CrossWithLastVec12__FP3Vec:
	lw	t1, 0(a0)
	lw	t3, 4(a0)
	srl	t2, t1, 16
	andi	t1, t1, 0xffff
	mfc2	t0, C2_IR1
	ctc2	t1, C2_R11R12
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R33
	nop
	nop
	OP(1)
	jr	ra
	nop

/**
 * void M3dMaths_NormaliseLastVec(void)
 *
 * Give the vector in the GTE a length of 4096.
 */
	.globl	M3dMaths_NormaliseLastVec__Fv
M3dMaths_NormaliseLastVec__Fv:
	mfc2	t7, C2_IR1
	mfc2	t8, C2_IR2
	mfc2	t9, C2_IR3
	move	t6, ra
	jal	M3dMaths_LastVecMagnitude__Fv
	nop
	sll	t7, t7, 12
	div	t7, v0
	mflo	t1
	nop
	sll	t8, t8, 12
	div	t8, v0
	mflo	t2
	nop
	sll	t9, t9, 12
	div	t9, v0
	mflo	t3
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	jr	t6
	nop

/**
 * void M3dMaths_ScaleLastVec12(Sint32 Scale)
 *
 * Multiply the vector in the GTE by a number with 12 bits of fraction.
 */
	.globl	M3dMaths_ScaleLastVec12__Fi
M3dMaths_ScaleLastVec12__Fi:
	mfc2	t0, C2_IR1
	mtc2	a0, C2_IR0
	nop
	nop
	GPF(1)
	jr	ra
	nop

/**
 * void M3dMaths_AddScaledLastVec12(Vec *pVec, Sint32 Scale)
 *
 * Multiply the vector in the GTE by a number with 12 bits of fraction and add
 * pVec to it.
 */
	.globl	M3dMaths_AddScaledLastVec12__FP3Veci
M3dMaths_AddScaledLastVec12__FP3Veci:
	lh	t1, 0(a0)
	lh	t2, 2(a0)
	lh	t3, 4(a0)
	mfc2	t0, C2_IR1
	mtc2	a1, C2_IR0
	mtc2	t1, C2_MAC1
	mtc2	t2, C2_MAC2
	mtc2	t3, C2_MAC3
	nop
	nop
	GPL(1)
	jr	ra
	nop

/**
 * Return in t9 on which side of the plane of a triangle the origin is. The GTE
 * has two corners as D and IR and the third as vector 0. The cross product of
 * the first two is loaded as two rows of the matrix, the lower and the upper
 * halves of its parts, so that the sum of both products keeps all bits.
 */
	.globl	M3dMaths_OriginAgainstPlaneTest
M3dMaths_OriginAgainstPlaneTest:
	OP(0)
	mfc2	t4, C2_MAC1
	mfc2	t5, C2_MAC2
	andi	t6, t4, 0xffff
	sll	t9, t5, 16
	or	t9, t6, t9
	mfc2	t6, C2_MAC3
	ctc2	t9, C2_R31R32
	ctc2	t6, C2_R33
	ori	t9, zero, 0x8000
	addu	t4, t4, t9
	addu	t5, t5, t9
	addu	t6, t6, t9
	ctc2	t4, C2_R13R21
	srl	t5, t5, 16
	srl	t6, t6, 16
	sll	t6, t6, 16
	or	t5, t5, t6
	ctc2	t5, C2_R22R23
	nop
	nop
	MVMVA(0, 0, 0, 3, 0)
	mfc2	t6, C2_MAC3
	mfc2	t4, C2_MAC2
	sra	t9, t6, 16
	jr	ra
	addu	t9, t4, t9
