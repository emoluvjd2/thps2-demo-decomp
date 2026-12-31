/*
 * M3DASM.S -- Hand-written part of the 3D library: culls items, transforms and
 * lights vertices, makes GPU packets of the faces, and tests lines against
 * items. The routines are declared in M3DASM.h and M3DASM_FLAT.h.
 */
#include "M3DASM_INC.h"

/* The vertices of an SModel follow its fields. */
#define MODEL_VERTS		28

/* Depth of a vertex made by the fast routines, in place of its outcode */
#define FastVertex_Z		Vertex_Outcode

/*
 * GPU packets of polygons: where each value is, how many words follow the tag,
 * the size in bytes and the GPU command. Every packet starts with the tag, the
 * first color, which has the command in its top byte, and the first corner. The
 * first texture coordinates come with the palette, the second with the texture
 * page.
 */
/* POLY_F3 */
#define tag_f3			0
#define rgb0_f3			4
#define xy0_f3			8
#define xy1_f3			12
#define xy2_f3			16
#define len_f3			4
#define size_f3			20
#define code_f3			0x20

/* POLY_F4 */
#define tag_f4			0
#define rgb0_f4			4
#define xy0_f4			8
#define xy1_f4			12
#define xy2_f4			16
#define xy3_f4			20
#define len_f4			5
#define size_f4			24
#define code_f4			0x28

/* POLY_FT3 */
#define tag_ft3			0
#define rgb0_ft3		4
#define xy0_ft3			8
#define uv0_ft3			12
#define xy1_ft3			16
#define uv1_ft3			20
#define xy2_ft3			24
#define uv2_ft3			28
#define len_ft3			7
#define size_ft3		32
#define code_ft3		0x24

/* POLY_FT4 */
#define tag_ft4			0
#define rgb0_ft4		4
#define xy0_ft4			8
#define uv0_ft4			12
#define xy1_ft4			16
#define uv1_ft4			20
#define xy2_ft4			24
#define uv2_ft4			28
#define xy3_ft4			32
#define uv3_ft4			36
#define len_ft4			9
#define size_ft4		40
#define code_ft4		0x2c
#define PolyFT_Clut		14
#define PolyFT_TPage		22
#define PolyFT_Corner		8	/* from one corner to the next */

/* POLY_G3 */
#define tag_g3			0
#define rgb0_g3			4
#define xy0_g3			8
#define rgb1_g3			12
#define xy1_g3			16
#define rgb2_g3			20
#define xy2_g3			24
#define len_g3			6
#define size_g3			28
#define code_g3			0x30

/* POLY_G4 */
#define tag_g4			0
#define rgb0_g4			4
#define xy0_g4			8
#define rgb1_g4			12
#define xy1_g4			16
#define rgb2_g4			20
#define xy2_g4			24
#define rgb3_g4			28
#define xy3_g4			32
#define len_g4			8
#define size_g4			36
#define code_g4			0x38
#define PolyG_Corner		8

/* POLY_GT3 */
#define tag_gt3			0
#define rgb0_gt3		4
#define xy0_gt3			8
#define uv0_gt3			12
#define rgb1_gt3		16
#define xy1_gt3			20
#define uv1_gt3			24
#define rgb2_gt3		28
#define xy2_gt3			32
#define uv2_gt3			36
#define len_gt3			9
#define size_gt3		40
#define code_gt3		0x34

/* POLY_GT4 */
#define tag_gt4			0
#define rgb0_gt4		4
#define xy0_gt4			8
#define uv0_gt4			12
#define rgb1_gt4		16
#define xy1_gt4			20
#define uv1_gt4			24
#define rgb2_gt4		28
#define xy2_gt4			32
#define uv2_gt4			36
#define rgb3_gt4		40
#define xy3_gt4			44
#define uv3_gt4			48
#define len_gt4			12
#define size_gt4		52
#define code_gt4		0x3c
#define PolyGT_Clut		14
#define PolyGT_TPage		26
#define PolyGT_Corner		12

/* A quad has this bit in its command, a triangle does not. */
#define code_quad		(code_f4-code_f3)

/* An item farther away than this along an axis is not drawn. */
#define QUITE_LARGE		32767

/*
 * A face that may be cut stays in one piece up to this NCLIP result, which is
 * twice the area of a triangle: 1024 pixels for a triangle or for the larger
 * half of a quad.
 */
#define MAX_UNCUT_NCLIP		2048

	.text
	.set	noreorder
	.set	noat

/**
 * Depths of the grid points of a polygon that is being cut up. Each depth is at
 * the same offset as its point has in the scratchpad.
 */
	.globl	ZScratch
ZScratch:
	.space	1024

/**
 * void M3dAsm_BoundingSpherePreprocessing(Item *pItem, Sint32 WhichInactiveFlag)
 *
 * Mark each item of a list that lies outside the view. An item is culled when
 * it has ITEMFLAGS_INVISIBLE or a bit of WhichInactiveFlag set, when it is more
 * than QUITE_LARGE units away along an axis, when its bounding sphere is behind
 * one of the six planes, or when its bounding box is. With ITEMFLAGS_IGNOREDPQ
 * neither the far plane nor the limit along positive Z counts.
 *
 * The caller has loaded the light matrix with the normals of the far plane, the
 * near plane and one side, the color matrix with those of the other sides, and the
 * background color with half the distances of the first two.
 */
	.globl	M3dAsm_BoundingSpherePreprocessing
M3dAsm_BoundingSpherePreprocessing:
	beqz	a0, CullReturn
	lui	v0, 0x1f80
	addiu	sp, sp, -28
	sw	s0, 0(sp)
	sw	s1, 4(sp)
	sw	s2, 8(sp)
	sw	s3, 12(sp)
	sw	s4, 16(sp)
	sw	s5, 20(sp)
	sw	fp, 24(sp)
	move	fp, a1
	ori	fp, fp, ITEMFLAGS_INVISIBLE

/*
 * The corner of a box that is farthest along a plane's normal follows from the
 * signs of the normal. Find its offset in the corner table for each plane.
 */
	cfc2	t0, C2_L11L12
	cfc2	t1, C2_L13L21
	cfc2	t2, C2_L22L23
	cfc2	t3, C2_L31L32
	cfc2	t4, C2_L33
	srl	s0, t0, 12
	andi	s0, s0, 0x8
	srl	s1, t1, 28
	andi	s1, s1, 0x8
	srl	s2, t3, 12
	andi	s2, s2, 0x8
	srl	t9, t0, 27
	andi	t9, t9, 0x10
	or	s0, s0, t9
	srl	t9, t2, 11
	andi	t9, t9, 0x10
	or	s1, s1, t9
	srl	t9, t3, 27
	andi	t9, t9, 0x10
	or	s2, s2, t9
	srl	t9, t1, 10
	andi	t9, t9, 0x20
	or	s0, s0, t9
	srl	t9, t2, 26
	andi	t9, t9, 0x20
	or	s1, s1, t9
	srl	t9, t4, 10
	andi	t9, t9, 0x20
	or	s2, s2, t9
	cfc2	t0, C2_LR1LR2		/* the other three planes */
	cfc2	t1, C2_LR3LG1
	cfc2	t2, C2_LG2LG3
	cfc2	t3, C2_LB1LB2
	cfc2	t4, C2_LB3
	srl	s3, t0, 12
	andi	s3, s3, 0x8
	srl	s4, t1, 28
	andi	s4, s4, 0x8
	srl	s5, t3, 12
	andi	s5, s5, 0x8
	srl	t9, t0, 27
	andi	t9, t9, 0x10
	or	s3, s3, t9
	srl	t9, t2, 11
	andi	t9, t9, 0x10
	or	s4, s4, t9
	srl	t9, t3, 27
	andi	t9, t9, 0x10
	or	s5, s5, t9
	srl	t9, t1, 10
	andi	t9, t9, 0x20
	or	s3, s3, t9
	srl	t9, t2, 26
	andi	t9, t9, 0x20
	or	s4, s4, t9
	srl	t9, t4, 10
	andi	t9, t9, 0x20
	or	s5, s5, t9
	addu	s0, s0, v0		/* corner table: 8 packed vectors in the scratchpad */
	addu	s1, s1, v0
	addu	s2, s2, v0
	addu	s3, s3, v0
	addu	s4, s4, v0
	addu	s5, s5, v0
	lui	a1, %hi(pCurrentCamera)
	addiu	a1, a1, %lo(pCurrentCamera)
	lw	a1, 0(a1)
	lui	a2, %hi(PSXRegion)
	addiu	a2, a2, %lo(PSXRegion)
	lw	t4, SCAMERA_POSITION_X(a1)
	lw	t5, SCAMERA_POSITION_Y(a1)
	lw	t6, SCAMERA_POSITION_Z(a1)
CullItem:
	lhu	a1, ITEM_FLAGS(a0)
	nop
	and	t0, a1, fp
	bnez	t0, CullHidden
	nop
	lw	t1, ITEM_X(a0)
	lw	t2, ITEM_Y(a0)
	lw	t3, ITEM_Z(a0)
	sra	t1, t1, 12		/* position relative to the camera */
	subu	t7, t1, t4
	slti	t0, t7, QUITE_LARGE
	beqz	t0, CullHidden
	slti	t0, t7, -QUITE_LARGE
	bnez	t0, CullHidden
	sra	t3, t3, 12
	subu	t9, t3, t6
	andi	v1, a1, ITEMFLAGS_IGNOREDPQ
	bnez	v1, CullCheckZ
	slti	t0, t9, QUITE_LARGE
	beqz	t0, CullHidden
CullCheckZ:
	slti	t0, t9, -QUITE_LARGE
	bnez	t0, CullHidden
	sra	t2, t2, 12
	subu	t8, t2, t5
	slti	t0, t8, QUITE_LARGE
	beqz	t0, CullHidden
	slti	t0, t8, -QUITE_LARGE
	bnez	t0, CullHidden

/*
 * Distance of the item's origin from each plane, at half scale.
 */
	sra	t1, t7, 1
	andi	t1, t1, 0xffff
	sra	t2, t8, 1
	sll	t2, t2, 16
	or	t1, t1, t2
	sra	t2, t9, 1
	mtc2	t1, C2_VXY0
	mtc2	t2, C2_VZ0
	lhu	a3, ITEM_MODEL(a0)	/* model of the item */
	lbu	t0, ITEM_REGION(a0)
	MVMVA(1, 1, 0, 1, 0)
	sll	t0, t0, 6
	addu	t0, t0, a2
	lw	t0, PSXREGION_LOCALMODELTABLE(t0)
	sll	a3, a3, 2
	addu	a3, a3, t0
	lw	a3, 0(a3)
	andi	t1, a1, ITEMFLAGS_SCALED
	lw	t0, MODEL_RADIUS(a3)	/* half the bounding radius */
	bnez	t1, CullScaleRadius
	srl	t0, t0, 13
CullTestSphere:
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	mfc2	t3, C2_MAC3
	MVMVA(1, 2, 0, 3, 0)
	negu	t0, t0			/* behind a plane by more than the radius */
	bnez	v1, CullTestNear
	slt	t1, t1, t0
	bnez	t1, CullHidden
CullTestNear:
	slt	t1, t2, t0
	bnez	t1, CullHidden
	slt	t1, t3, t0
	bnez	t1, CullHidden
	nop
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	mfc2	t3, C2_MAC3
	slt	t1, t1, t0
	bnez	t1, CullHidden
	slt	t1, t2, t0
	bnez	t1, CullHidden
	slt	t1, t3, t0
	bnez	t1, CullHidden
	nop

/*
 * The box can only be used for an item that is not turned or scaled and has one
 * model.
 */
	lw	t0, ITEM_RX(a0)
	lhu	t1, ITEM_RZ(a0)
	andi	t2, a1, ITEMFLAGS_ISSUPER|ITEMFLAGS_SCALED
	or	t0, t0, t1
	or	t0, t0, t2
	bnez	t0, CullVisible
	lw	t1, MODEL_BOX_X(a3)
	lw	t2, MODEL_BOX_Y(a3)
	lw	t3, MODEL_BOX_Z(a3)
	addu	t0, t7, t1		/* low halves of the ranges are the maxima */
	sll	t0, t0, 16
	sra	t0, t0, 17
	sh	t0, 0(v0)
	sh	t0, 16(v0)
	sh	t0, 32(v0)
	sh	t0, 48(v0)
	sra	t1, t1, 16		/* high halves are the minima */
	addu	t0, t7, t1
	sra	t0, t0, 1
	sh	t0, 8(v0)
	sh	t0, 24(v0)
	sh	t0, 40(v0)
	sh	t0, 56(v0)
	addu	t0, t8, t2
	sll	t0, t0, 16
	sra	t0, t0, 17
	sh	t0, 2(v0)
	sh	t0, 10(v0)
	sh	t0, 34(v0)
	sh	t0, 42(v0)
	sra	t2, t2, 16
	addu	t0, t8, t2
	sra	t0, t0, 1
	sh	t0, 18(v0)
	sh	t0, 26(v0)
	sh	t0, 50(v0)
	sh	t0, 58(v0)
	addu	t0, t9, t3
	sll	t0, t0, 16
	sra	t0, t0, 17
	sh	t0, 4(v0)
	sh	t0, 12(v0)
	sh	t0, 20(v0)
	sh	t0, 28(v0)
	sra	t3, t3, 16
	addu	t0, t9, t3
	sra	t0, t0, 1
	sh	t0, 36(v0)
	sh	t0, 44(v0)
	sh	t0, 52(v0)
	sh	t0, 60(v0)
	bnez	v1, CullTestBox

/*
 * The item is outside when the corner farthest along a normal is behind it.
 */
	lwc2	C2_VXY0, 0(s0)
	lwc2	C2_VZ0, 4(s0)
	nop
	nop
	MVMVA(1, 1, 0, 1, 0)
	mfc2	t1, C2_IR1
	nop
	nop
	bltz	t1, CullHidden
CullTestBox:
	lwc2	C2_VXY1, 0(s1)
	lwc2	C2_VZ1, 4(s1)
	nop
	nop
	MVMVA(1, 1, 1, 1, 0)
	mfc2	t2, C2_IR2
	lwc2	C2_VXY2, 0(s2)
	lwc2	C2_VZ2, 4(s2)
	bltz	t2, CullHidden
	nop
	MVMVA(1, 1, 2, 1, 0)
	mfc2	t3, C2_IR3
	lwc2	C2_VXY0, 0(s3)
	lwc2	C2_VZ0, 4(s3)
	bltz	t3, CullHidden
	nop
	MVMVA(1, 2, 0, 3, 0)
	mfc2	t1, C2_IR1
	lwc2	C2_VXY1, 0(s4)
	lwc2	C2_VZ1, 4(s4)
	bltz	t1, CullHidden
	nop
	MVMVA(1, 2, 1, 3, 0)
	mfc2	t2, C2_IR2
	lwc2	C2_VXY2, 0(s5)
	lwc2	C2_VZ2, 4(s5)
	bltz	t2, CullHidden
	nop
	MVMVA(1, 2, 2, 3, 0)
	mfc2	t3, C2_IR3
	nop
	bltz	t3, CullHidden
	nop
CullVisible:
	lw	t1, ITEM_NEXTITEM(a0)
	andi	a1, a1, 0xffff-ITEMFLAGS_CULL
	sh	a1, ITEM_FLAGS(a0)
	bnez	t1, CullItem
	move	a0, t1
	j	CullDone
	nop
CullHidden:
	lw	t1, ITEM_NEXTITEM(a0)
	ori	a1, a1, ITEMFLAGS_CULL
	sh	a1, ITEM_FLAGS(a0)
	bnez	t1, CullItem
	move	a0, t1
CullDone:
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	lw	s2, 8(sp)
	lw	s3, 12(sp)
	lw	s4, 16(sp)
	lw	s5, 20(sp)
	lw	fp, 24(sp)
	addiu	sp, sp, 28
CullReturn:
	jr	ra
	nop

/*
 * Scale the radius by the largest of the item's three scales.
 */
CullScaleRadius:
	lh	t1, ITEM_XSCALE(a0)
	lh	t2, ITEM_YSCALE(a0)
	lh	t3, ITEM_ZSCALE(a0)
	subu	t2, t2, t1
	blez	t2, CullScaleZ
	nop
	addu	t1, t2, t1
CullScaleZ:
	subu	t3, t3, t1
	blez	t3, CullApplyScale
	nop
	addu	t1, t3, t1
CullApplyScale:
	mult	t0, t1
	mflo	t0
	j	CullTestSphere
	srl	t0, t0, 12

/**
 * Uint32 M3dAsm_TransformAndOutcodeItemVertices(SVECTOR *pIn, Sint32 NumVerts)
 *
 * Rotate and project the vertices of a model into ProjectedVertices and
 * RotatedVertices. Return the outcodes of all vertices ANDed together.
 *
 * The low byte of an outcode has a bit for each side of the view that the
 * vertex is outside of: right, left, below, above, nearer than Hither and
 * beyond Yon. The high byte is the complement of the low byte.
 */
	.globl	M3dAsm_TransformAndOutcodeItemVertices__FP7SVECTORi
M3dAsm_TransformAndOutcodeItemVertices__FP7SVECTORi:
	beqz	a1, ItemVerticesReturn
	li	v0, 255
	addiu	sp, sp, -32
	sw	s0, 0(sp)
	sw	s1, 4(sp)
	sw	s2, 8(sp)
	sw	s3, 12(sp)
	sw	s4, 16(sp)
	sw	s5, 20(sp)
	sw	s6, 24(sp)
	sw	s7, 28(sp)
	lui	s5, %hi(pCurrentViewport)
	lw	s5, %lo(pCurrentViewport)(s5)
	nop				/* bounds of the viewport */
	lw	s0, Viewport_RightBottom(s5)
	lw	s1, Viewport_LeftTop(s5)
	lw	s4, Viewport_HitherYon(s5)
	srl	s2, s0, 16
	andi	s0, s0, 0xffff
	srl	s3, s1, 16
	andi	s1, s1, 0xffff
	srl	s5, s4, 16
	andi	s4, s4, 0xffff
	ori	s7, zero, 0xffff	/* outcode of the whole model */
	lui	v0, %hi(ProjectedVertices)
	lw	v0, %lo(ProjectedVertices)(v0)
	lui	v1, %hi(RotatedVertices)
	lw	v1, %lo(RotatedVertices)(v1)
	lw	t1, 0(a0)
	lw	t2, 4(a0)
ItemVertex:
	mtc2	t1, C2_VXY0
	mtc2	t2, C2_VZ0
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	RTPS
	lw	t1, 0(a0)
	lw	t2, 4(a0)
	mfc2	t7, C2_IR1
	mfc2	t8, C2_IR2
	mfc2	t9, C2_IR3
	andi	t7, t7, 0xffff
	sll	t8, t8, 16
	or	t7, t7, t8
	sw	t7, Rotated_XY(v1)	/* vertex in camera space */
	mfc2	t7, C2_SXY2
	sh	t9, Vertex_Z(v0)
	sw	t7, Vertex_XY(v0)
	sra	t8, t7, 16
	sll	t7, t7, 16		/* column and row on the screen */
	sra	t7, t7, 16
	slt	t0, s0, t7
	slt	t7, t7, s1
	sll	t7, t7, 1
	or	t0, t0, t7
	slt	t7, s2, t8
	sll	t7, t7, 2
	or	t0, t0, t7
	slt	t7, t8, s3
	sll	t7, t7, 3
	or	t0, t0, t7
	slt	t7, t9, s4
	sll	t7, t7, 4
	or	t0, t0, t7
	slt	t7, s5, t9
	sll	t7, t7, 5
	or	t0, t0, t7
	bgez	t9, ItemVertexStore	/* behind the camera all four sides are swapped */
	nop
	xori	t0, t0, 0xf
ItemVertexStore:
	sll	t7, t0, 8
	xori	t7, t7, 0xff00
	or	t0, t0, t7
	sh	t0, Vertex_Outcode(v0)
	and	s7, s7, t0
	addiu	v0, v0, 8
	addiu	v1, v1, 8
	bnez	a1, ItemVertex
	nop
	lui	t0, 0x1f80
	sw	v0, SCRATCH_FREEVERTEX(t0)
	move	v0, s7
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	lw	s2, 8(sp)
	lw	s3, 12(sp)
	lw	s4, 16(sp)
	lw	s5, 20(sp)
	lw	s6, 24(sp)
	lw	s7, 28(sp)
	addiu	sp, sp, 32
ItemVerticesReturn:
	jr	ra
	nop

/**
 * Uint32 M3dAsm_TransformAndOutcodeSuperVertices(SVECTOR *pIn, Sint32 NumVerts)
 *
 * As M3dAsm_TransformAndOutcodeItemVertices, for a part of an articulated
 * model. Its vertices have four fraction bits. A vertex marked Joint_Save is
 * also kept at the end of the workspace, and one marked Joint_Reuse takes the
 * result of such a vertex of an earlier part, so that the parts join without
 * gaps.
 */
	.globl	M3dAsm_TransformAndOutcodeSuperVertices__FP7SVECTORi
M3dAsm_TransformAndOutcodeSuperVertices__FP7SVECTORi:
	beqz	a1, SuperVerticesReturn
	li	v0, 255
	addiu	sp, sp, -32
	sw	s0, 0(sp)
	sw	s1, 4(sp)
	sw	s2, 8(sp)
	sw	s3, 12(sp)
	sw	s4, 16(sp)
	sw	s5, 20(sp)
	sw	s7, 28(sp)
	lui	s5, %hi(pCurrentViewport)
	lw	s5, %lo(pCurrentViewport)(s5)
	nop
	lw	s0, Viewport_RightBottom(s5)
	lw	s1, Viewport_LeftTop(s5)
	lw	s4, Viewport_HitherYon(s5)
	srl	s2, s0, 16
	andi	s0, s0, 0xffff
	srl	s3, s1, 16
	andi	s1, s1, 0xffff
	srl	s5, s4, 16
	andi	s4, s4, 0xffff
	ori	s7, zero, 0xffff
	lui	v0, %hi(ProjectedVertices)
	lw	v0, %lo(ProjectedVertices)(v0)
	lui	v1, %hi(RotatedVertices)
	lw	v1, %lo(RotatedVertices)(v1)
	move	t3, v0
	addiu	t3, t3, (MAXVERTICES-1)*8	/* last vertex of the workspace */
	lui	a2, %hi(FreeStitchVertex)
	lw	a2, %lo(FreeStitchVertex)(a2)
	lw	t1, 0(a0)
	lw	t2, 4(a0)
SuperVertex:
	sra	t0, t1, 20		/* drop the fraction bits */
	sll	t0, t0, 16
	sll	t1, t1, 16
	sra	t1, t1, 4
	srl	t1, t1, 16
	or	t1, t1, t0
	srl	t0, t2, 16
	sll	t0, t0, 16
	sll	t2, t2, 16
	sra	t2, t2, 4
	srl	t2, t2, 16
	or	t2, t2, t0
	mtc2	t1, C2_VXY0
	mtc2	t2, C2_VZ0
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	RTPS
	srl	t9, t2, 16
	andi	t0, t9, Joint_Reuse
	bnez	t0, SuperVertexReuse
	nop
	lw	t1, 0(a0)
	lw	t2, 4(a0)
	mfc2	t4, C2_IR1
	mfc2	t5, C2_IR2
	mfc2	t6, C2_IR3
	andi	t4, t4, 0xffff
	sll	t5, t5, 16
	or	t4, t4, t5
	mfc2	t5, C2_SXY2
	nop
	sll	t7, t5, 16
	sra	t7, t7, 16
	sra	t8, t5, 16
	slt	t0, s0, t7
	slt	t7, t7, s1
	sll	t7, t7, 1
	or	t0, t0, t7
	slt	t7, s2, t8
	sll	t7, t7, 2
	or	t0, t0, t7
	slt	t7, t8, s3
	sll	t7, t7, 3
	or	t0, t0, t7
	slt	t7, t6, s4
	sll	t7, t7, 4
	or	t0, t0, t7
	slt	t7, s5, t6
	sll	t7, t7, 5
	or	t0, t0, t7
	bgez	t6, SuperVertexStore
	nop
	xori	t0, t0, 0xf
SuperVertexStore:
	sll	t7, t0, 8
	xori	t7, t7, 0xff00
	or	t0, t0, t7
	and	s7, s7, t0
	sll	t0, t0, 16
	andi	t6, t6, 0xffff
	or	t0, t0, t6
	sw	t5, Vertex_XY(v0)
	sw	t0, Vertex_Z(v0)
	sw	t4, Rotated_XY(v1)
	andi	t9, t9, Joint_Save
	beqz	t9, SuperVertexNext
	nop
	sw	t5, Vertex_XY(a2)	/* keep the vertex for the parts that follow */
	sw	t0, Vertex_Z(a2)
	addu	t9, a2, v1
	subu	t9, t9, v0
	sw	t4, 0(t9)
	addiu	a2, a2, -8
SuperVertexNext:
	addiu	v0, v0, 8
	addiu	v1, v1, 8
	bnez	a1, SuperVertex
	nop
	lui	t0, %hi(FreeStitchVertex)
	addiu	t0, t0, %lo(FreeStitchVertex)
	sw	a2, 0(t0)
	lui	t0, 0x1f80
	sw	v0, SCRATCH_FREEVERTEX(t0)
	move	v0, s7
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	lw	s2, 8(sp)
	lw	s3, 12(sp)
	lw	s4, 16(sp)
	lw	s5, 20(sp)
	lw	s7, 28(sp)
	addiu	sp, sp, 32
SuperVerticesReturn:
	jr	ra
	nop
SuperVertexReuse:
	lw	t1, -8(a0)		/* the X coordinate is the offset of the kept vertex */
	nop
	subu	t1, t3, t1
	lw	t7, 0(t1)
	lw	t8, 4(t1)
	addu	t1, t1, v1
	subu	t1, t1, v0
	lw	t9, 0(t1)
	sw	t7, Vertex_XY(v0)
	sw	t8, Vertex_Z(v0)
	sw	t9, Rotated_XY(v1)
	srl	t0, t8, 16
	and	s7, s7, t0
	lw	t1, 0(a0)
	j	SuperVertexNext
	lw	t2, 4(a0)

/**
 * Uint32 M3dAsm_TransformAndOutcodeSuperVerticesDewibbled(
 *     SVECTOR *pIn, Sint32 NumVerts)
 *
 * As M3dAsm_TransformAndOutcodeSuperVertices, but the fraction bits are dropped
 * after the transformation, which keeps small parts from shaking.
 */
	.globl	M3dAsm_TransformAndOutcodeSuperVerticesDewibbled__FP7SVECTORi
M3dAsm_TransformAndOutcodeSuperVerticesDewibbled__FP7SVECTORi:
	beqz	a1, DewibbledVerticesReturn
	li	v0, 255
	addiu	sp, sp, -32
	sw	s0, 0(sp)
	sw	s1, 4(sp)
	sw	s2, 8(sp)
	sw	s3, 12(sp)
	sw	s4, 16(sp)
	sw	s5, 20(sp)
	sw	s7, 28(sp)
	lui	s5, %hi(pCurrentViewport)
	lw	s5, %lo(pCurrentViewport)(s5)
	nop
	lw	s0, Viewport_RightBottom(s5)
	lw	s1, Viewport_LeftTop(s5)
	lw	s4, Viewport_HitherYon(s5)
	srl	s2, s0, 16
	andi	s0, s0, 0xffff
	srl	s3, s1, 16
	andi	s1, s1, 0xffff
	srl	s5, s4, 16
	andi	s4, s4, 0xffff
	ori	s7, zero, 0xffff
	lui	v0, %hi(ProjectedVertices)
	lw	v0, %lo(ProjectedVertices)(v0)
	lui	v1, %hi(RotatedVertices)
	lw	v1, %lo(RotatedVertices)(v1)
	move	t3, v0
	addiu	t3, t3, (MAXVERTICES-1)*8
	lui	a2, %hi(FreeStitchVertex)
	lw	a2, %lo(FreeStitchVertex)(a2)
	lw	t1, 0(a0)
	lw	t2, 4(a0)
DewibbledVertex:
	mtc2	t1, C2_VXY0
	mtc2	t2, C2_VZ0
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	RTPS
	srl	t9, t2, 16
	andi	t0, t9, Joint_Reuse
	bnez	t0, DewibbledVertexReuse
	nop
	lw	t1, 0(a0)
	lw	t2, 4(a0)
	mfc2	t4, C2_IR1
	mfc2	t5, C2_IR2
	mfc2	t6, C2_IR3
	sra	t4, t4, 4		/* drop the fraction bits */
	sra	t5, t5, 4
	sra	t6, t6, 4
	andi	t4, t4, 0xffff
	sll	t5, t5, 16
	or	t4, t4, t5
	mfc2	t5, C2_SXY2
	nop
	sll	t7, t5, 16
	sra	t7, t7, 16
	sra	t8, t5, 16
	slt	t0, s0, t7
	slt	t7, t7, s1
	sll	t7, t7, 1
	or	t0, t0, t7
	slt	t7, s2, t8
	sll	t7, t7, 2
	or	t0, t0, t7
	slt	t7, t8, s3
	sll	t7, t7, 3
	or	t0, t0, t7
	slt	t7, t6, s4
	sll	t7, t7, 4
	or	t0, t0, t7
	slt	t7, s5, t6
	sll	t7, t7, 5
	or	t0, t0, t7
	bgez	t6, DewibbledVertexStore
	nop
	xori	t0, t0, 0xf
DewibbledVertexStore:
	sll	t7, t0, 8
	xori	t7, t7, 0xff00
	or	t0, t0, t7
	and	s7, s7, t0
	sll	t0, t0, 16
	andi	t6, t6, 0xffff
	or	t0, t0, t6
	sw	t5, Vertex_XY(v0)
	sw	t0, Vertex_Z(v0)
	sw	t4, Rotated_XY(v1)
	andi	t9, t9, Joint_Save
	beqz	t9, DewibbledVertexNext
	nop
	sw	t5, Vertex_XY(a2)
	sw	t0, Vertex_Z(a2)
	addu	t9, a2, v1
	subu	t9, t9, v0
	sw	t4, 0(t9)
	addiu	a2, a2, -8
DewibbledVertexNext:
	addiu	v0, v0, 8
	addiu	v1, v1, 8
	bnez	a1, DewibbledVertex
	nop
	lui	t0, %hi(FreeStitchVertex)
	addiu	t0, t0, %lo(FreeStitchVertex)
	sw	a2, 0(t0)
	lui	t0, 0x1f80
	sw	v0, SCRATCH_FREEVERTEX(t0)
	move	v0, s7
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	lw	s2, 8(sp)
	lw	s3, 12(sp)
	lw	s4, 16(sp)
	lw	s5, 20(sp)
	lw	s7, 28(sp)
	addiu	sp, sp, 32
DewibbledVerticesReturn:
	jr	ra
	nop
DewibbledVertexReuse:
	subu	t1, t3, t1
	lw	t7, 0(t1)
	lw	t8, 4(t1)
	addu	t1, t1, v1
	subu	t1, t1, v0
	lw	t9, 0(t1)
	sw	t7, Vertex_XY(v0)
	sw	t8, Vertex_Z(v0)
	sw	t9, Rotated_XY(v1)
	srl	t0, t8, 16
	and	s7, s7, t0
	lw	t1, 0(a0)
	j	DewibbledVertexNext
	lw	t2, 4(a0)

/**
 * Uint32 M3dAsm_TransformAndOutcodeSuperVerticesFast(
 *     SVECTOR *pIn, Sint32 NumVerts)
 *
 * As M3dAsm_TransformAndOutcodeSuperVertices, for a model that is far away. The
 * results go to the start of the scratchpad and hold only what
 * M3dAsm_ProcessPolysFast needs. Bits 13, 14, 29 and 30 of a vertex tell that it
 * is outside left, right, above or below, bit 15 that it is beyond Yon and bit
 * 31 that it is nearer. Return the vertices ANDed together.
 */
	.globl	M3dAsm_TransformAndOutcodeSuperVerticesFast__FP7SVECTORi
M3dAsm_TransformAndOutcodeSuperVerticesFast__FP7SVECTORi:
	lui	t4, %hi(pCurrentViewport)
	lw	t4, %lo(pCurrentViewport)(t4)
	beqz	a1, SuperFastReturn
	lui	v0, 0x6000		/* the bits of the four sides */
	ori	v0, v0, 0x6000
	lui	v1, 0x1f80
	lui	a3, 0x1f80		/* last vertex of the scratchpad */
	addiu	a3, a3, 1016
	lh	t6, Viewport_Yon(t4)
	lw	t4, Viewport_RightBottom(t4)
	lui	t5, 0xbfff
	ori	t5, t5, 0xbfff		/* all but the bits for right and below */
	lui	a2, %hi(FreeStitchVertex)
	lw	a2, %lo(FreeStitchVertex)(a2)
	lui	t7, 0x7fff
	ori	t7, t7, 0x7fff
	lui	t2, 0x8000
	addu	t6, t6, t2
SuperFastVertex:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	sra	t2, t0, 20		/* drop the fraction bits */
	sll	t2, t2, 16
	sll	t0, t0, 16
	sra	t0, t0, 4
	srl	t0, t0, 16
	or	t0, t0, t2
	srl	t2, t1, 16
	sll	t2, t2, 16
	sll	t1, t1, 16
	sra	t1, t1, 4
	srl	t1, t1, 16
	or	t1, t1, t2
	mtc2	t0, C2_VXY0
	mtc2	t1, C2_VZ0
	nop
	nop
	RTPS
	srl	t8, t1, 16
	andi	t9, t8, Joint_Reuse
	bnez	t9, SuperFastVertexReuse
	nop
	mfc2	t2, C2_SXY2
	mfc2	t3, C2_IR3
	subu	t9, t2, t4		/* outside right or below */
	nor	t9, t9, t5		/* a negative coordinate has the bit for left or above */
	and	t2, t2, t5
	or	t2, t2, t9
	subu	t9, t3, t6		/* beyond Yon */
	nor	t9, t9, t7
	and	t2, t2, t7
	or	t2, t2, t9
	andi	t9, t8, Joint_Save
	beqz	t9, SuperFastVertexStore
	nop
	sw	t2, Vertex_XY(a2)
	sh	t3, FastVertex_Z(a2)
	addiu	a2, a2, -8
SuperFastVertexStore:
	sw	t2, Vertex_XY(v1)
	sh	t3, FastVertex_Z(v1)
	and	v0, v0, t2
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	bnez	a1, SuperFastVertex
	addiu	v1, v1, 8
	lui	t0, %hi(FreeStitchVertex)
	addiu	t0, t0, %lo(FreeStitchVertex)
	sw	a2, 0(t0)
SuperFastReturn:
	jr	ra
	nop
SuperFastVertexReuse:
	lw	t0, 0(a0)
	nop
	subu	t0, a3, t0
	lw	t2, Vertex_XY(t0)
	lh	t3, FastVertex_Z(t0)
	j	SuperFastVertexStore
	nop

/**
 * Uint32 M3dAsm_TransformAndOutcodeSuperVerticesFastDewibbled(
 *     SVECTOR *pIn, Sint32 NumVerts)
 *
 * As M3dAsm_TransformAndOutcodeSuperVerticesFast, dropping the fraction bits
 * after the transformation.
 */
	.globl	M3dAsm_TransformAndOutcodeSuperVerticesFastDewibbled__FP7SVECTORi
M3dAsm_TransformAndOutcodeSuperVerticesFastDewibbled__FP7SVECTORi:
	lui	t4, %hi(pCurrentViewport)
	lw	t4, %lo(pCurrentViewport)(t4)
	beqz	a1, DewibbledFastReturn
	lui	v0, 0x6000
	ori	v0, v0, 0x6000
	lui	v1, 0x1f80
	lui	a3, 0x1f80
	addiu	a3, a3, 1016
	lh	t6, Viewport_Yon(t4)
	lw	t4, Viewport_RightBottom(t4)
	lui	t5, 0xbfff
	ori	t5, t5, 0xbfff
	lui	a2, %hi(FreeStitchVertex)
	lw	a2, %lo(FreeStitchVertex)(a2)
	lui	t7, 0x7fff
	ori	t7, t7, 0x7fff
	lui	t2, 0x8000
	addu	t6, t6, t2
DewibbledFastVertex:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	mtc2	t0, C2_VXY0
	mtc2	t1, C2_VZ0
	nop
	nop
	RTPS
	srl	t8, t1, 16
	andi	t9, t8, Joint_Reuse
	bnez	t9, DewibbledFastVertexReuse
	nop
	mfc2	t2, C2_SXY2
	mfc2	t3, C2_IR3
	subu	t9, t2, t4
	nor	t9, t9, t5
	and	t2, t2, t5
	or	t2, t2, t9
	sra	t3, t3, 4		/* drop the fraction bits */
	subu	t9, t3, t6
	nor	t9, t9, t7
	and	t2, t2, t7
	or	t2, t2, t9
	andi	t9, t8, Joint_Save
	beqz	t9, DewibbledFastVertexStore
	nop
	sw	t2, Vertex_XY(a2)
	sh	t3, FastVertex_Z(a2)
	addiu	a2, a2, -8
DewibbledFastVertexStore:
	sw	t2, Vertex_XY(v1)
	sh	t3, FastVertex_Z(v1)
	and	v0, v0, t2
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	bnez	a1, DewibbledFastVertex
	addiu	v1, v1, 8
	lui	t0, %hi(FreeStitchVertex)
	addiu	t0, t0, %lo(FreeStitchVertex)
	sw	a2, 0(t0)
DewibbledFastReturn:
	jr	ra
	nop
DewibbledFastVertexReuse:
	subu	t0, a3, t0
	lw	t2, Vertex_XY(t0)
	lh	t3, FastVertex_Z(t0)
	j	DewibbledFastVertexStore
	nop

/**
 * void M3dAsm_OutcodeVerticesInWater(Sint32 NumVerts, Sint32 ClipWhat)
 *
 * Set the water bits in the outcodes of the vertices just transformed. The
 * depth of a vertex below the surface is found from the second row of the
 * camera's matrix and the distance of WaterNormal. ClipWhat is 0 to mark the
 * vertices above the surface and 0xffff to mark those below.
 */
	.globl	M3dAsm_OutcodeVerticesInWater
M3dAsm_OutcodeVerticesInWater:
	lui	t0, %hi(pCurrentCamera)
	lw	t0, %lo(pCurrentCamera)(t0)
	lui	v0, %hi(ProjectedVertices)
	lw	v0, %lo(ProjectedVertices)(v0)
	lui	v1, %hi(RotatedVertices)
	lw	v1, %lo(RotatedVertices)(v1)
	lw	t1, Camera_TransformR13R21(t0)
	lw	t2, Camera_TransformR22R23(t0)
	lui	t0, %hi(WaterNormal)
	addiu	t0, t0, %lo(WaterNormal)
	lh	t3, 6(t0)
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	negu	t3, t3
	ctc2	t3, C2_TRY
WaterVertex:
	lw	t1, Rotated_XY(v1)
	lw	t2, Vertex_Z(v0)
	mtc2	t1, C2_VXY0
	mtc2	t2, C2_VZ0
	srl	t2, t2, 16
	nop
	MVMVA(1, 0, 0, 0, 0)
	mfc2	t0, C2_IR2
	nop
	srl	t0, t0, 16		/* sign of the depth */
	xor	t0, t0, a1
	andi	t0, t0, 0x8080		/* bit 7 and its complement in bit 15 */
	xor	t2, t2, t0
	sh	t2, Vertex_Outcode(v0)
	addiu	v0, v0, 8
	addiu	v1, v1, 8
	addiu	a0, a0, -1
	bnez	a0, WaterVertex
	nop
	jr	ra
	nop

/**
 * Uint32 M3dAsm_TransformAndOutcodeBackgroundVertices(
 *     SVECTOR *pIn, Sint32 NumVerts)
 *
 * As M3dAsm_TransformAndOutcodeItemVertices, for a background that stays around
 * the camera. The depth of every vertex is 32767, there is no far limit and
 * nothing is written to RotatedVertices.
 */
	.globl	M3dAsm_TransformAndOutcodeBackgroundVertices__FP7SVECTORi
M3dAsm_TransformAndOutcodeBackgroundVertices__FP7SVECTORi:
	beqz	a1, BackgroundReturn
	li	v0, 255
	ctc2	zero, C2_TRX
	ctc2	zero, C2_TRY
	ctc2	zero, C2_TRZ
	addiu	sp, sp, -32
	sw	s0, 0(sp)
	sw	s1, 4(sp)
	sw	s2, 8(sp)
	sw	s3, 12(sp)
	sw	s4, 16(sp)
	sw	s6, 24(sp)
	sw	s7, 28(sp)
	lui	s4, %hi(pCurrentViewport)
	lw	s4, %lo(pCurrentViewport)(s4)
	nop
	lw	s0, Viewport_RightBottom(s4)
	lw	s1, Viewport_LeftTop(s4)
	lw	s4, Viewport_HitherYon(s4)
	srl	s2, s0, 16
	andi	s0, s0, 0xffff
	srl	s3, s1, 16
	andi	s1, s1, 0xffff
	andi	s4, s4, 0xffff
	ori	s7, zero, 0xffff
	lui	v0, %hi(ProjectedVertices)
	lw	v0, %lo(ProjectedVertices)(v0)
	lw	t1, 0(a0)
	lw	t2, 4(a0)
	li	t3, 32767
BackgroundVertex:
	mtc2	t1, C2_VXY0
	mtc2	t2, C2_VZ0
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	RTPS
	lw	t1, 0(a0)
	lw	t2, 4(a0)
	sw	t3, Vertex_Z(v0)
	mfc2	t7, C2_SXY2
	mfc2	t9, C2_IR3
	sw	t7, Vertex_XY(v0)
	sra	t8, t7, 16
	sll	t7, t7, 16
	sra	t7, t7, 16
	slt	t0, s0, t7
	slt	t7, t7, s1
	sll	t7, t7, 1
	or	t0, t0, t7
	slt	t7, s2, t8
	sll	t7, t7, 2
	or	t0, t0, t7
	slt	t7, t8, s3
	sll	t7, t7, 3
	or	t0, t0, t7
	slt	t7, t9, s4
	sll	t7, t7, 4
	or	t0, t0, t7
	bgez	t9, BackgroundVertexStore
	nop
	xori	t0, t0, 0xf
BackgroundVertexStore:
	sll	t7, t0, 8
	xori	t7, t7, 0xff00
	or	t0, t0, t7
	sh	t0, Vertex_Outcode(v0)
	and	s7, s7, t0
	addiu	v0, v0, 8
	bnez	a1, BackgroundVertex
	nop
	move	v0, s7
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	lw	s2, 8(sp)
	lw	s3, 12(sp)
	lw	s4, 16(sp)
	lw	s6, 24(sp)
	lw	s7, 28(sp)
	addiu	sp, sp, 32
BackgroundReturn:
	jr	ra
	nop

/**
 * void M3dAsm_GetReflectionMapping(MATRIX *pTfm, long *pCameraPos, Uint32 *pModel)
 *
 * Find where each vertex of a shiny model mirrors its surroundings, and store the
 * place in the reflection map with the vertex. pTfm turns the model into the
 * world and pCameraPos is its position as the camera sees it. The matrix of the
 * GTE, which turns the model for the camera, is still loaded.
 *
 * The direction from a vertex to the camera is mirrored at its normal, turned
 * into the world and projected onto the map of 64 by 64 texels. Vertices of
 * joints are kept and reused as in M3dAsm_GetDynamicLighting.
 *
 *     a0  vertex                       t8, t9  camera in the model's space
 *     a1  its normal                   t3  last vertex of the workspace
 *     a2  its projected vertex         v0  place of the map in its texture page
 *     a3  vertices left                v1  next vertex to keep
 */
	.globl	M3dAsm_GetReflectionMapping__FP6MATRIXPlPUi
M3dAsm_GetReflectionMapping__FP6MATRIXPlPUi:
	lui	v0, 0x1f80
	cfc2	t0, C2_TRX
	cfc2	t1, C2_TRY
	cfc2	t2, C2_TRZ
	cfc2	t3, C2_OFX
	cfc2	t4, C2_OFY
	cfc2	t5, C2_H
	sw	t0, Reflect_SavedTRX(v0)
	sw	t1, Reflect_SavedTRY(v0)
	sw	t2, Reflect_SavedTRZ(v0)
	sw	t3, Reflect_SavedOFX(v0)
	sw	t4, Reflect_SavedOFY(v0)
	sw	t5, Reflect_SavedH(v0)
	ctc2	zero, C2_TRX		/* directions are projected, not positions */
	ctc2	zero, C2_TRY
	ctc2	zero, C2_TRZ
	ctc2	zero, C2_OFX
	ctc2	zero, C2_OFY
	li	t0, 1024
	ctc2	t0, C2_H
	cfc2	t5, C2_L11L12
	cfc2	t6, C2_L13L21
	cfc2	t7, C2_L22L23
	cfc2	t8, C2_L31L32
	cfc2	t9, C2_L33
	sw	t5, Reflect_SavedLight(v0)
	sw	t6, Reflect_SavedLight+4(v0)
	sw	t7, Reflect_SavedLight+8(v0)
	sw	t8, Reflect_SavedLight+12(v0)
	sw	t9, Reflect_SavedLight+16(v0)
	cfc2	t0, C2_R11R12
	cfc2	t1, C2_R13R21
	cfc2	t2, C2_R22R23
	cfc2	t3, C2_R31R32
	cfc2	t4, C2_R33
	sw	t0, Reflect_SavedRotation(v0)
	sw	t1, Reflect_SavedRotation+4(v0)
	sw	t2, Reflect_SavedRotation+8(v0)
	sw	t3, Reflect_SavedRotation+12(v0)
	sw	t4, Reflect_SavedRotation+16(v0)
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	ctc2	t2, C2_L22L23
	ctc2	t3, C2_L31L32
	ctc2	t4, C2_L33

/*
 * Load the opposite rotation: exchange the rows and columns. The first row has
 * been widened by PixelAspectY, which is 1.6 for a picture 512 pixels wide.
 * Scaling it by 0.625 undoes that.
 */
	li	v0, 2560
	lui	t9, 0xffff
	andi	t5, t0, 0xffff
	sll	t5, t5, 16
	sra	t5, t5, 16
	mult	v0, t5
	mflo	t5
	sra	t5, t5, 12
	andi	t5, t5, 0xffff
	and	t6, t1, t9
	or	t5, t5, t6
	andi	t6, t3, 0xffff
	and	t7, t0, t9
	sra	t7, t7, 16
	mult	v0, t7
	mflo	t7
	sra	t7, t7, 12
	sll	t7, t7, 16
	or	t6, t6, t7
	andi	t7, t2, 0xffff
	and	t8, t3, t9
	or	t7, t7, t8
	andi	t8, t1, 0xffff
	sll	t8, t8, 16
	sra	t8, t8, 16
	mult	v0, t8
	mflo	t8
	sra	t8, t8, 12
	andi	t8, t8, 0xffff
	and	t9, t2, t9
	or	t8, t8, t9
	ctc2	t5, C2_L11L12
	ctc2	t6, C2_L13L21
	ctc2	t7, C2_L22L23
	ctc2	t8, C2_L31L32
	ctc2	t4, C2_L33
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lw	t4, 16(a0)
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33

/*
 * Turn the direction to the camera into the model's space.
 */
	lw	t7, 0(a1)
	lw	t8, 4(a1)
	lw	t9, 8(a1)
	negu	t7, t7
	negu	t8, t8
	negu	t9, t9
	mtc2	t7, C2_IR1
	mtc2	t8, C2_IR2
	mtc2	t9, C2_IR3
	lui	v0, %hi(RefMapU0V0)
	lw	v0, %lo(RefMapU0V0)(v0)
	nop
	MVMVA(1, 1, 3, 3, 0)
	lh	t0, MODEL_NUMVERTS(a2)
	addiu	a0, a2, MODEL_VERTS
	sll	t1, t0, 3
	addu	a1, a0, t1		/* normals follow the vertices */
	move	a3, t0
	mfc2	t7, C2_MAC1
	mfc2	t8, C2_MAC2
	mfc2	t9, C2_MAC3
	andi	t7, t7, 0xffff
	sll	t8, t8, 16
	or	t8, t7, t8
	li	t0, 4096		/* second and third row keep Y and Z */
	ctc2	t0, C2_L22L23
	ctc2	zero, C2_L31L32
	ctc2	t0, C2_L33
	lui	a2, %hi(ProjectedVertices)
	lw	a2, %lo(ProjectedVertices)(a2)
	lui	v1, %hi(FreeStitchVertex)
	lw	v1, %lo(FreeStitchVertex)(v1)
	move	t3, a2
	addiu	t3, t3, (MAXVERTICES-1)*8
ReflectVertex:
	lw	t1, 4(a0)
	lw	t0, 0(a0)
	srl	t2, t1, 16
	andi	t4, t2, Joint_Reuse
	bnez	t4, ReflectVertexReuse
	nop
	lw	t4, 0(a1)
	lw	t5, 4(a1)
	subu	t6, t8, t0		/* first row: from the vertex to the camera */
	subu	t7, t9, t1
	andi	t7, t7, 0xffff
	ctc2	t6, C2_L11L12
	ctc2	t7, C2_L13L21
	mtc2	t4, C2_VXY0
	mtc2	t5, C2_VZ0
	nop
	nop
	MVMVA(1, 1, 0, 3, 0)
	mfc2	t5, C2_IR1
	mtc2	t4, C2_IR1
	sll	t5, t5, 1		/* twice the direction's length along the normal */
	mtc2	t5, C2_IR0
	nop
	nop
	GPF(1)
	mfc2	t4, C2_IR1
	mfc2	t5, C2_IR2
	andi	t4, t4, 0xffff
	sll	t5, t5, 16
	or	t4, t4, t4		/* a mistake: the Y in t5 is lost */
	mfc2	t5, C2_IR3
	subu	t4, t4, t6		/* the mirrored direction */
	subu	t5, t5, t7
	mtc2	t4, C2_VXY0
	mtc2	t5, C2_VZ0
	nop
	nop
	RTPS
	mfc2	t4, C2_SXY2
	nop
	srl	t5, t4, 5		/* 32 units to a texel, from the middle of the map */
	addiu	t5, t5, 32
	andi	t5, t5, 0x3f
	srl	t6, t4, 13
	addiu	t6, t6, 32<<8
	andi	t6, t6, 0x3f00
	or	t4, t5, t6
	add	t4, t4, v0
	sw	t4, Vertex_Special(a2)
	andi	t2, t2, Joint_Save
	beqz	t2, ReflectVertexNext
	nop
	sw	t4, Vertex_Special(v1)
	addiu	v1, v1, -8
ReflectVertexNext:
	addiu	a0, a0, 8
	addiu	a1, a1, 8
	addiu	a2, a2, 8
	addiu	a3, a3, -1
	bnez	a3, ReflectVertex
	nop
	lui	v0, 0x1f80
	lw	t0, Reflect_SavedTRX(v0)
	lw	t1, Reflect_SavedTRY(v0)
	lw	t2, Reflect_SavedTRZ(v0)
	lw	t3, Reflect_SavedOFX(v0)
	lw	t4, Reflect_SavedOFY(v0)
	lw	t5, Reflect_SavedH(v0)
	ctc2	t0, C2_TRX
	ctc2	t1, C2_TRY
	ctc2	t2, C2_TRZ
	ctc2	t3, C2_OFX
	ctc2	t4, C2_OFY
	ctc2	t5, C2_H
	lw	t0, Reflect_SavedLight(v0)
	lw	t1, Reflect_SavedLight+4(v0)
	lw	t2, Reflect_SavedLight+8(v0)
	lw	t3, Reflect_SavedLight+12(v0)
	lw	t4, Reflect_SavedLight+16(v0)
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	ctc2	t2, C2_L22L23
	ctc2	t3, C2_L31L32
	ctc2	t4, C2_L33
	lw	t0, Reflect_SavedRotation(v0)
	lw	t1, Reflect_SavedRotation+4(v0)
	lw	t2, Reflect_SavedRotation+8(v0)
	lw	t3, Reflect_SavedRotation+12(v0)
	lw	t4, Reflect_SavedRotation+16(v0)
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	jr	ra
	nop
ReflectVertexReuse:
	subu	t0, t3, t0
	lw	t4, Vertex_Special(t0)
	j	ReflectVertexNext
	sw	t4, Vertex_Special(a2)

/**
 * void M3dAsm_GetDynamicLighting(SVECTOR *pNormals, Sint32 NumNormals)
 *
 * Light the normals of a model with the matrices in the GTE. Each result is
 * stored with its vertex, without the lowest five bits of each color. Normals of joint vertices
 * are kept and reused as the vertices are.
 */
	.globl	M3dAsm_GetDynamicLighting__FP7SVECTORi
M3dAsm_GetDynamicLighting__FP7SVECTORi:
	lui	v0, %hi(ProjectedVertices)
	lw	v0, %lo(ProjectedVertices)(v0)
	lui	v1, %hi(FreeStitchVertex)
	lw	v1, %lo(FreeStitchVertex)(v1)
	move	t3, v0
	addiu	t3, t3, (MAXVERTICES-1)*8
	lui	t0, 0xff		/* white */
	ori	t0, t0, 0xffff
	mtc2	t0, C2_RGB
	lw	t0, 0(a0)
	lw	t1, 4(a0)
LightNormal:
	mtc2	t0, C2_VXY0
	mtc2	t1, C2_VZ0
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	NCCS
	srl	t2, t1, 16
	andi	t9, t2, Joint_Reuse
	bnez	t9, LightNormalReuse
	nop
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	mfc2	t7, C2_IR1		/* pack the light into one word */
	mfc2	t8, C2_IR2
	mfc2	t9, C2_IR3
	andi	t7, t7, 0xffe0
	andi	t8, t8, 0xffe0
	andi	t9, t9, 0xffe0
	srl	t7, t7, 5
	sll	t8, t8, 6
	sll	t9, t9, 17
	or	t7, t7, t8
	or	t7, t7, t9
	sw	t7, Vertex_Special(v0)
	andi	t2, t2, Joint_Save
	beqz	t2, LightNormalNext
	nop
	sw	t7, Vertex_Special(v1)
	addiu	v1, v1, -8
LightNormalNext:
	bgtz	a1, LightNormal
	addiu	v0, v0, 8
	jr	ra
	nop
LightNormalReuse:
	subu	t0, t3, t0
	lw	t7, Vertex_Special(t0)
	lw	t0, 0(a0)
	sw	t7, Vertex_Special(v0)
	j	LightNormalNext
	lw	t1, 4(a0)

/*
 * The rest of M3dAsm_TransformAndOutcodeBlockVertices, from the first sprite
 * vertex on.
 *
 * A sprite vertex has no position of its own. Its X and Y are the offsets of
 * the vertices at the lower and upper middle of the sprite and its Z is the
 * distance to the side. The vertex is placed at right angles to the line
 * between the two as it appears on the screen, so that the sprite always faces
 * the camera.
 */
AlwaysFacing_Block_Vertices:
	addiu	a0, a0, -8
	addiu	a1, a1, 1
	li	t0, 10485		/* a pixel is 1.6 times as high as it is wide; 2.56 is the square of that */
	ctc2	t0, C2_R11R12
	ctc2	zero, C2_R13R21
	li	t0, 4096
	ctc2	t0, C2_R22R23
	ctc2	zero, C2_R31R32
	ctc2	t0, C2_R33
	ctc2	zero, C2_OFX		/* offsets are relative to the lower vertex */
	ctc2	zero, C2_OFY
	move	a2, a0
	move	a3, v0
/* vertices of this block */
	lui	v1, %hi(ProjectedVertices)
	lw	v1, %lo(ProjectedVertices)(v1)
SpriteVertex:
	lw	t1, 0(a2)
	lw	t3, 4(a2)
	srl	t2, t1, 16
	andi	t1, t1, 0xffff
	addu	t1, t1, v1
	addu	t2, t2, v1
	lw	t4, Vertex_XY(t1)
	lw	t6, Vertex_Z(t1)
	lw	t7, Vertex_XY(t2)
	sra	t5, t4, 16
	sll	t4, t4, 16
	sra	t4, t4, 16
	sll	t6, t6, 16
	sra	t6, t6, 16
	sra	t8, t7, 16
	sll	t7, t7, 16
	sra	t7, t7, 16
	subu	t7, t7, t4		/* from the lower to the upper middle */
	subu	t8, t5, t8
	mtc2	t7, C2_IR1
	mtc2	t8, C2_IR2
	nop
	nop
	SQR(0)				/* direction of the axis on the screen */
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	jal	M3dMaths_SquareRoot0__Fi
	addu	a0, t1, t2
	sll	t7, t7, 12		/* turned by 90 degrees and scaled to length 1 */
	div	t7, v0
	mflo	t2
	nop
	nop
	sll	t8, t8, 12
	div	t8, v0
	mflo	t1
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR0
	nop				/* times the distance to the side */
	nop
	GPF(1)
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	andi	t1, t1, 0xffff
	sll	t2, t2, 16
	or	t1, t1, t2
	mtc2	t1, C2_VXY0
	mtc2	t6, C2_VZ0
	nop
	nop
	RTPS
	mfc2	t1, C2_SXY2
	nop
	sra	t2, t1, 16
	sll	t1, t1, 16
	sra	t1, t1, 16
	addu	t1, t1, t4
	addu	t2, t2, t5		/* position on the screen */
	slt	t0, s0, t1
	slt	t9, t1, s1
	sll	t9, t9, 1
	or	t0, t0, t9
	slt	t9, s2, t2
	sll	t9, t9, 2
	or	t0, t0, t9
	slt	t9, t2, s3
	sll	t9, t9, 3
	or	t0, t0, t9
	slt	t9, t6, s4
	sll	t9, t9, 4
	or	t0, t0, t9
	slt	t9, s5, t6
	sll	t9, t9, 5
	or	t0, t0, t9
	bgez	t6, SpriteVertexStore
	nop
	xori	t0, t0, 0xf
SpriteVertexStore:
	sll	t9, t0, 8
	xori	t9, t9, 0xff00
	or	t0, t0, t9
	and	s7, s7, t0
	sll	t0, t0, 16
	andi	t6, t6, 0xffff
	or	t0, t0, t6
	andi	t1, t1, 0xffff
	sll	t2, t2, 16
	or	t1, t1, t2
	sw	t1, Vertex_XY(a3)
	sw	t0, Vertex_Z(a3)
	addiu	a2, a2, 8
	addiu	a3, a3, 8
	addiu	a1, a1, -1
	bnez	a1, SpriteVertex
	nop
/* restore the center of the screen */
	lui	t0, %hi(pCurrentViewport)
	lw	t0, %lo(pCurrentViewport)(t0)
	nop
	lw	t0, Viewport_Center(t0)
	nop
	srl	t1, t0, 16
	sll	t0, t0, 16
	sll	t1, t1, 16
	ctc2	t0, C2_OFX
	ctc2	t1, C2_OFY
	lui	t0, 0x1f80
	sw	v0, SCRATCH_FREEVERTEX(t0)
	move	v0, s7
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	lw	s2, 8(sp)
	lw	s3, 12(sp)
	lw	s4, 16(sp)
	lw	s5, 20(sp)
	lw	s6, 24(sp)
	lw	s7, 28(sp)
	lw	ra, 32(sp)
	addiu	sp, sp, 36
	jr	ra
	nop

/**
 * Uint32 M3dAsm_TransformAndOutcodeBlockVertices(
 *     SVECTOR *pIn, Sint32 NumVerts, VECTOR *pPosnRelCam)
 *
 * As M3dAsm_TransformAndOutcodeItemVertices, for an item that is not turned.
 * The translation is added to each vertex before the camera's rotation. A
 * vertex marked Joint_Sprite starts the sprite vertices of the model, which are
 * placed by the code above.
 */
	.globl	M3dAsm_TransformAndOutcodeBlockVertices__FP7SVECTORiP6VECTOR
M3dAsm_TransformAndOutcodeBlockVertices__FP7SVECTORiP6VECTOR:
	beqz	a1, BlockVerticesReturn
	li	v0, 255
	addiu	sp, sp, -36
	sw	s0, 0(sp)
	sw	s1, 4(sp)
	sw	s2, 8(sp)
	sw	s3, 12(sp)
	sw	s4, 16(sp)
	sw	s5, 20(sp)
	sw	s6, 24(sp)
	sw	s7, 28(sp)
	sw	ra, 32(sp)
	lui	s5, %hi(pCurrentViewport)
	lw	s5, %lo(pCurrentViewport)(s5)
	nop
	lw	s0, Viewport_RightBottom(s5)
	lw	s1, Viewport_LeftTop(s5)
	lw	s4, Viewport_HitherYon(s5)
	srl	s2, s0, 16
	andi	s0, s0, 0xffff
	srl	s3, s1, 16
	andi	s1, s1, 0xffff
	srl	s5, s4, 16
	andi	s4, s4, 0xffff
	ori	s7, zero, 0xffff
	lw	t4, 0(a2)
	lw	t5, 4(a2)
	lw	t6, 8(a2)
	ctc2	zero, C2_TRX
	ctc2	zero, C2_TRY
	ctc2	zero, C2_TRZ
	lui	v0, %hi(ProjectedVertices)
	lw	v0, %lo(ProjectedVertices)(v0)
	lui	v1, %hi(RotatedVertices)
	lw	v1, %lo(RotatedVertices)(v1)
	lw	t1, 0(a0)
	lw	t3, 4(a0)
	sra	t2, t1, 16
	addu	t1, t1, t4
	addu	t2, t2, t5
	addu	t3, t3, t6
	andi	t1, t1, 0xffff
	sll	t2, t2, 16
	or	t1, t1, t2
BlockVertex:
	mtc2	t1, C2_VXY0
	mtc2	t3, C2_VZ0
	lh	t0, 6(a0)
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	RTPS
	andi	t0, t0, Joint_Sprite
	bnez	t0, AlwaysFacing_Block_Vertices
	nop
	lw	t1, 0(a0)
	lw	t3, 4(a0)
	sra	t2, t1, 16
	addu	t1, t1, t4
	addu	t2, t2, t5
	andi	t1, t1, 0xffff
	sll	t2, t2, 16
	or	t1, t1, t2
	addu	t3, t3, t6
	mfc2	t7, C2_IR1
	mfc2	t8, C2_IR2
	mfc2	t9, C2_IR3
	andi	t7, t7, 0xffff
	sll	t8, t8, 16
	or	t7, t7, t8
	sw	t7, Rotated_XY(v1)
	mfc2	t7, C2_SXY2
	sh	t9, Vertex_Z(v0)
	sw	t7, Vertex_XY(v0)
	sra	t8, t7, 16
	sll	t7, t7, 16
	sra	t7, t7, 16
	slt	t0, s0, t7
	slt	t7, t7, s1
	sll	t7, t7, 1
	or	t0, t0, t7
	slt	t7, s2, t8
	sll	t7, t7, 2
	or	t0, t0, t7
	slt	t7, t8, s3
	sll	t7, t7, 3
	or	t0, t0, t7
	slt	t7, t9, s4
	sll	t7, t7, 4
	or	t0, t0, t7
	slt	t7, s5, t9
	sll	t7, t7, 5
	or	t0, t0, t7
	bgez	t9, BlockVertexError
	nop
	xori	t0, t0, 0xf
BlockVertexError:
	cfc2	t7, C2_FLAG		/* the position did not fit */
	nop
	bgez	t7, BlockVertexStore
	nop
	ori	t0, t0, Outcode_GteError
	srl	t0, t0, 4
	sll	t0, t0, 4
BlockVertexStore:
	sll	t7, t0, 8
	xori	t7, t7, 0xff00
	or	t0, t0, t7
	sh	t0, Vertex_Outcode(v0)
	and	s7, s7, t0
	addiu	v0, v0, 8
	addiu	v1, v1, 8
	bnez	a1, BlockVertex
	nop
	lui	t0, 0x1f80
	sw	v0, SCRATCH_FREEVERTEX(t0)
	move	v0, s7
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	lw	s2, 8(sp)
	lw	s3, 12(sp)
	lw	s4, 16(sp)
	lw	s5, 20(sp)
	lw	s6, 24(sp)
	lw	s7, 28(sp)
	lw	ra, 32(sp)
	addiu	sp, sp, 36
BlockVerticesReturn:
	jr	ra
	nop

/**
 * void M3dAsm_SetAmbient(Sint32 *pColour)
 *
 * Set the light that reaches every surface.
 */
	.globl	M3dAsm_SetAmbient__FPi
M3dAsm_SetAmbient__FPi:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	ctc2	t0, C2_RBK
	ctc2	t1, C2_GBK
	ctc2	t2, C2_BBK
	jr	ra
	nop

/**
 * void M3dAsm_ProcessPolys(Uint32 *pFace, SVECTOR *Normals, Sint32 NumFaces)
 *
 * Make GPU packets of the faces of a model whose vertices have been
 * transformed, and link them into CurrentOrderingTable.
 *
 *     a0  face                         t8  its flags and size
 *     a1  ordering table               s0-s3  offsets of its corners
 *     a3  faces left                   s4  color table of the model
 *     v0  next packet                  s7  scratchpad
 *     v1  ProjectedVertices            t6  depth
 *     AT  end of the packet buffer     t5  finished packet
 *
 * Faces that go through the surface of the water are cut there. The parts on the
 * side that is drawn are written to ClippedFaceBuffer as faces of their own, which are
 * processed when the model is done. Large faces with FACEFLAGS_SUBDIVIDABLE are cut
 * into a grid of smaller ones, because the GPU maps textures without
 * perspective.
 */
	.globl	M3dAsm_ProcessPolys__FPUiP7SVECTORi
M3dAsm_ProcessPolys__FPUiP7SVECTORi:
	beqz	a2, Ret
	addiu	a3, a2, -1
	lui	a1, %hi(CurrentOrderingTable)
	addiu	a1, a1, %lo(CurrentOrderingTable)
	lw	a1, 0(a1)
	addiu	sp, sp, -40
	sw	ra, 0(sp)
	sw	s0, 4(sp)
	sw	s1, 8(sp)
	sw	s2, 12(sp)
	sw	s3, 16(sp)
	sw	s4, 20(sp)
	sw	s5, 24(sp)
	sw	s6, 28(sp)
	sw	s7, 32(sp)
	sw	AT, 36(sp)
	lui	v0, %hi(pPoly)
	lw	v0, %lo(pPoly)(v0)
	lui	v1, %hi(ProjectedVertices)
	lw	v1, %lo(ProjectedVertices)(v1)
	lui	s4, %hi(pColourTable)
	lw	s4, %lo(pColourTable)(s4)
	lui	s7, 0x1f80
	lui	AT, %hi(PolyBufferEnd)	/* room for the largest packet */
	lw	AT, %lo(PolyBufferEnd)(AT)
	sll	v0, v0, 8
	srl	v0, v0, 8
	addiu	AT, AT, -100
	ctc2	zero, C2_TRX
	ctc2	zero, C2_TRY
	ctc2	zero, C2_TRZ
	lui	t0, 0x1000		/* RTPS leaves one in IR0, so points are not faded */
	ctc2	t0, C2_DQB
	ctc2	zero, C2_DQA
	lui	t0, %hi(ClippedFaceBuffer)	/* no cut faces yet */
	addiu	t0, t0, %lo(ClippedFaceBuffer)
	sw	t0, SCRATCH_CLIPPEDFACE(s7)
	sh	zero, SCRATCH_CLIPCOUNT(s7)
PolyLoop:
	lw	t9, SCRATCH_GLOBALFACEFLAGS(s7)
	lw	t8, FACE_FLAGS(a0)
	lw	s1, FACE_VERTEXNUMS(a0)
	sra	t0, t9, 16		/* which flags of the face to keep */
	andi	t9, t9, 0xffff		/* which to set */
	and	t8, t8, t0
	or	t8, t8, t9
	andi	t9, t8, FACEFLAGS_TRANSPARENT|FACEFLAGS_TRANSRATELO
	beqz	t9, Reject
	andi	s0, s1, 0xff
	sll	s0, s0, 3
	addu	t0, s0, v1
	lw	t9, Vertex_XY(t0)
	srl	s1, s1, 8
	andi	t5, s1, 0xff
	sll	t5, t5, 3
	addu	t1, t5, v1
	srl	s1, s1, 8
	andi	s2, s1, 0xff
	sll	s2, s2, 3
	addu	t2, s2, v1
	srl	s3, s1, 8
	sll	s3, s3, 3
	addu	t3, s3, v1
	move	s1, t5
	lwc2	C2_SXY1, Vertex_XY(t1)
	mtc2	t9, C2_SXY0
	lwc2	C2_SXY2, Vertex_XY(t2)
	lw	t0, Vertex_Z(t0)
	lw	t1, Vertex_Z(t1)
	lw	t2, Vertex_Z(t2)
	NCLIP
	lwc2	C2_SXYP, Vertex_XY(t3)
	sw	t9, xy0_f4(v0)		/* first corner goes to the packet */
	mfc2	t9, C2_MAC0
	lw	t3, Vertex_Z(t3)
	and	t7, t0, t1		/* outcodes of all corners */
	NCLIP
	and	t7, t7, t2
	and	t7, t7, t3
	srl	t7, t7, 16
/* low byte: all corners outside, high byte: any corner */
	xori	t7, t7, 0xff00
	andi	t6, t7, 0x20ff		/* all outside of one side or one beyond Yon */
	bnez	t6, Reject
	andi	t6, t7, 0x5000		/* one too near or not transformed */
	bnez	t6, SpecialBFC
	lhu	t6, SCRATCH_REFLECTED(s7)
	mfc2	t4, C2_MAC0
	beqz	t6, TestFacing		/* a mirrored view turns the faces around */
	nop
MirrorAreas:
	neg	t9, t9
	neg	t4, t4
TestFacing:
	neg	t4, t4			/* t9, t4: areas of the two triangles */
	addiu	sp, sp, -4
	sw	s0, 0(sp)
	andi	s0, t8, FACEFLAGS_TRIANGLE
	beqz	s0, TestQuadFacing
	nop
	bgtz	t9, FaceIsFront
	nop
	j	FaceIsBack
	nop
TestQuadFacing:
	bgtz	t9, TakeLargerArea
	nop
	bgtz	t4, TakeLargerArea
	nop
	j	FaceIsBack
	nop
TakeLargerArea:
	slt	s0, t9, t4
	beqz	s0, FaceIsFront
	nop
	move	t9, t4
FaceIsFront:
	lw	s0, 0(sp)
	addiu	sp, sp, 4
	j	BFCaccept
	nop
FaceIsBack:
	andi	s0, t8, FACEFLAGS_DOUBLESIDED
	beqz	s0, SkipBackFace
	nop
	lw	s0, 0(sp)
	addiu	sp, sp, 4
	j	BFCaccept
	nop
SkipBackFace:
	lw	s0, 0(sp)
	addiu	sp, sp, 4
	j	Reject
	nop
BFCaccept:
	mtc2	t9, C2_MAC0
	sltu	t9, v0, AT		/* stop when the packet buffer is full */
	beqz	t9, FullPolys
	andi	t9, t7, 0x8000
	bnez	t9, WaterClip	/* a corner in the water */

/*
 * The face's depth is the largest of its corners' depths.
 */
	sll	t6, t0, 16
	sll	t1, t1, 16
	subu	t9, t6, t1
	bgez	t9, MaxDepth2
	sll	t2, t2, 16
	move	t6, t1
MaxDepth2:
	subu	t9, t6, t2
	bgez	t9, MaxDepth3
	sll	t3, t3, 16
	move	t6, t2
MaxDepth3:
	subu	t9, t6, t3
	bgez	t9, FadeFace
	sra	t6, t6, 16
	sra	t6, t3, 16

/*
 * Faces beyond DpqMin fade to the far color. Those with a fade color of 0 and
 * above become transparent instead, and keep their corners for AddFadePoly.
 */
FadeFace:
	lw	t1, SCRATCH_FADECOLOUR(s7)
	lh	t7, SCRATCH_DPQMIN(s7)
	lh	t9, SCRATCH_DPQSHIFT(s7)
	subu	t7, t6, t7
	blez	t7, SetFadeLevel
	move	t0, zero
	bltz	t1, FadeLevel
	nop
/* add to what is behind it, never cut */
	ori	t8, t8, FACEFLAGS_SUBDIVIDABLE|FACEFLAGS_TRANSRATE|FACEFLAGS_TRANSPARENT
	xori	t8, t8, FACEFLAGS_SUBDIVIDABLE|FACEFLAGS_TRANSRATEHI
	lw	t1, xy0_f4(v0)
	swc2	C2_SXY0, SCRATCH_SXY1(s7)
	swc2	C2_SXY1, SCRATCH_SXY2(s7)
	swc2	C2_SXY2, SCRATCH_SXY3(s7)
	sw	t1, SCRATCH_SXY0(s7)
FadeLevel:
	bltz	t9, FadeLevelRight
	negu	t0, t9
	j	SetFadeLevel
	sllv	t0, t7, t9
FadeLevelRight:
	srav	t0, t7, t0
SetFadeLevel:
	mtc2	t0, C2_IR0
	sh	t0, SCRATCH_DPQ(s7)
	lw	t7, FACE_COLOUR(a0)
	andi	t9, t8, FACEFLAGS_TRIANGLE
	beqz	t9, Quad
	andi	t9, t8, FACEFLAGS_VERTEXCOLOURS

/*
 * Triangles with one color.
 */
Tri:
	bnez	t9, Vertex3
	andi	t9, t8, FACEFLAGS_LIT
	mtc2	t7, C2_RGB
	bnez	t9, LitFace3
	andi	t9, t8, FACEFLAGS_GOURAUD
	bnez	t9, TintFace3
	nop
	DPCS
FlatTri:
	andi	t9, t8, FACEFLAGS_TEXTURED
	bnez	t9, TriangleFlatTexture
	andi	t9, t8, FACEFLAGS_RELATIVEUVS
	bnez	t9, ReflectionMap3
	nop
	swc2	C2_SXY0, xy1_f3(v0)
	swc2	C2_SXY1, xy2_f3(v0)
	mfc2	t0, C2_RGB2
	jal	StoreRgb0
	lui	t9, code_f3<<8
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideF3
	nop
	j	Link
	lui	t2, len_f3<<8
TriangleFlatTexture:
	lw	t1, FACE_TEXTURE(a0)
	lw	t2, FACE_UV01(a0)
	lw	t3, FACE_UV23(a0)
GotReflectionMap3:
	swc2	C2_SXY0, xy1_ft3(v0)
	swc2	C2_SXY1, xy2_ft3(v0)
	andi	t9, t8, FACEFLAGS_TRANSRATE
	sll	t9, t9, 14		/* blend mode of the texture page */
	or	t2, t2, t9
	sw	t1, uv0_ft3(v0)
	sw	t2, uv1_ft3(v0)
	sw	t3, uv2_ft3(v0)
	mfc2	t0, C2_RGB2
	jal	StoreRgb0
	lui	t9, code_ft3<<8
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideFT3
	nop
	j	Link
	lui	t2, len_ft3<<8

/*
 * Triangles with a color for each corner.
 */
Vertex3:
	bnez	t9, LitVertex3
	andi	t9, t8, FACEFLAGS_GOURAUD
	bnez	t9, TintVertex3
	nop
	sll	t1, t7, 2
	andi	t1, t1, 0x3fc
	addu	t1, t1, s4
	lw	t1, 0(t1)
	srl	t2, t7, 6
	andi	t2, t2, 0x3fc
	addu	t2, t2, s4
	srl	t0, t7, 14
	andi	t0, t0, 0x3fc
	addu	t0, t0, s4
	lw	t2, 0(t2)
	lw	t0, 0(t0)
	mtc2	t1, C2_RGB0
	mtc2	t2, C2_RGB1
	mtc2	t0, C2_RGB2
	nop
	nop
	DPCT
GouraudTri:
	andi	t9, t8, FACEFLAGS_TEXTURED
	bnez	t9, TriangleGouraudTexture
	nop
	swc2	C2_SXY0, xy1_g3(v0)
	swc2	C2_SXY1, xy2_g3(v0)
	mfc2	t0, C2_RGB0
	jal	StoreRgb0
	lui	t9, code_g3<<8
	swc2	C2_RGB1, rgb1_g3(v0)
	swc2	C2_RGB2, rgb2_g3(v0)
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideG3
	nop
	j	Link
	lui	t2, len_g3<<8
TriangleGouraudTexture:
	swc2	C2_SXY0, xy1_gt3(v0)
	swc2	C2_SXY1, xy2_gt3(v0)
	lw	t1, FACE_TEXTURE(a0)
	lw	t2, FACE_UV01(a0)
	lw	t3, FACE_UV23(a0)
	andi	t9, t8, FACEFLAGS_TRANSRATE
	sll	t9, t9, 14
	or	t2, t2, t9
	sw	t1, uv0_gt3(v0)
	sw	t2, uv1_gt3(v0)
	sw	t3, uv2_gt3(v0)
	mfc2	t0, C2_RGB0
	jal	StoreRgb0
	lui	t9, code_gt3<<8
	swc2	C2_RGB1, rgb1_gt3(v0)
	swc2	C2_RGB2, rgb2_gt3(v0)
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideGT3
	nop
	j	Link
	lui	t2, len_gt3<<8

/*
 * Quads with one color.
 */
Quad:
	bnez	t9, Vertex4
	andi	t9, t8, FACEFLAGS_LIT
	mtc2	t7, C2_RGB
	bnez	t9, LitFace4
	andi	t9, t8, FACEFLAGS_GOURAUD
	bnez	t9, TintFace4
	nop
	DPCS
FlatQuad:
	andi	t9, t8, FACEFLAGS_TEXTURED
	bnez	t9, QuadFlatTexture
	andi	t9, t8, FACEFLAGS_RELATIVEUVS
	bnez	t9, ReflectionMap4
	nop
	swc2	C2_SXY0, xy1_f4(v0)
	swc2	C2_SXY1, xy2_f4(v0)
	swc2	C2_SXY2, xy3_f4(v0)
	mfc2	t0, C2_RGB2
	jal	StoreRgb0
	lui	t9, code_f4<<8
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideF4
	nop
	j	Link
	lui	t2, len_f4<<8
QuadFlatTexture:
	lw	t1, FACE_TEXTURE(a0)
	lw	t2, FACE_UV01(a0)
	lw	t3, FACE_UV23(a0)
GotReflectionMap4:
	swc2	C2_SXY0, xy1_ft4(v0)
	swc2	C2_SXY1, xy2_ft4(v0)
	swc2	C2_SXY2, xy3_ft4(v0)
	andi	t9, t8, FACEFLAGS_TRANSRATE
	sll	t9, t9, 14
	or	t2, t2, t9
	sw	t1, uv0_ft4(v0)
	sw	t2, uv1_ft4(v0)
	sw	t3, uv2_ft4(v0)
	srl	t3, t3, 16
	sw	t3, uv3_ft4(v0)
	mfc2	t0, C2_RGB2
	jal	StoreRgb0
	lui	t9, code_ft4<<8
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideFT4
	nop
	j	Link
	lui	t2, len_ft4<<8

/*
 * Quads with a color for each corner.
 */
Vertex4:
	bnez	t9, LitVertex4
	andi	t9, t8, FACEFLAGS_GOURAUD
	bnez	t9, TintVertex4
	nop
	sll	t0, t7, 2
	andi	t0, t0, 0x3fc
	addu	t0, t0, s4
	lw	t0, 0(t0)
	srl	t1, t7, 6
	andi	t1, t1, 0x3fc
	addu	t1, t1, s4
	srl	t2, t7, 14
	andi	t2, t2, 0x3fc
	mtc2	t0, C2_RGB
	nop
	lw	t1, 0(t1)
	DPCS
	addu	t2, t2, s4
	srl	t3, t7, 22
	andi	t3, t3, 0x3fc
	addu	t3, t3, s4
	lw	t2, 0(t2)
	lw	t3, 0(t3)
	mtc2	t1, C2_RGB0
	mtc2	t2, C2_RGB1
	mfc2	t9, C2_RGB2
	mtc2	t3, C2_RGB2
	move	t0, t9
	nop
	DPCT
GouraudQuad:
	andi	t9, t8, FACEFLAGS_TEXTURED
	bnez	t9, QuadGouraudTexture
	nop
	swc2	C2_SXY0, xy1_g4(v0)
	swc2	C2_SXY1, xy2_g4(v0)
	swc2	C2_SXY2, xy3_g4(v0)
	jal	StoreRgb0
	lui	t9, code_g4<<8
	swc2	C2_RGB0, rgb1_g4(v0)
	swc2	C2_RGB1, rgb2_g4(v0)
	swc2	C2_RGB2, rgb3_g4(v0)
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideG4
	nop
	j	Link
	lui	t2, len_g4<<8
QuadGouraudTexture:
	swc2	C2_SXY0, xy1_gt4(v0)
	swc2	C2_SXY1, xy2_gt4(v0)
	swc2	C2_SXY2, xy3_gt4(v0)
	lw	t1, FACE_TEXTURE(a0)
	lw	t2, FACE_UV01(a0)
	lw	t3, FACE_UV23(a0)
	andi	t9, t8, FACEFLAGS_TRANSRATE
	sll	t9, t9, 14
	or	t2, t2, t9
	sw	t1, uv0_gt4(v0)
	sw	t2, uv1_gt4(v0)
	sw	t3, uv2_gt4(v0)
	srl	t3, t3, 16
	sw	t3, uv3_gt4(v0)
	jal	StoreRgb0
	lui	t9, code_gt4<<8
	swc2	C2_RGB0, rgb1_gt4(v0)
	swc2	C2_RGB1, rgb2_gt4(v0)
	swc2	C2_RGB2, rgb3_gt4(v0)
	sll	t0, t8, 19
	bltzal	t0, SubdivTest
	nop
	bltz	t0, SubdivideGT4
	nop
	lui	t2, len_gt4<<8

/*
 * Link the packet into the ordering table by its depth, after adding the push
 * back that the face asks for. t2 is the length of the packet.
 */
Link:
	andi	t9, t8, FACEFLAGS_PRIORITYPUSH|FACEFLAGS_PRIORITYPUSH2
	beqz	t9, ClampDepth
	andi	t9, t8, FACEFLAGS_PRIORITYPUSH
	bnez	t9, AddPushback
	lh	t1, SCRATCH_OTPUSHBACK(s7)
	lh	t1, SCRATCH_OTPUSHBACK2(s7)
AddPushback:
	nop
	addu	t6, t6, t1
	bgez	t6, ClampDepth
	nop
	move	t6, zero
ClampDepth:
	sltiu	t1, t6, 16384
	bnez	t1, LinkPacket
	andi	t1, t6, 0xfffc
	li	t1, 16380
LinkPacket:
	add	t0, t1, a1
	move	t5, v0
	andi	t9, t8, FACEFLAGS_TILED
	bnez	t9, Linktwin
	lw	t1, 0(t0)
	sw	t3, 0(t0)
	or	t1, t1, t2
	sw	t1, 0(v0)
	srl	t2, t2, 22
	andi	t9, t8, FACEFLAGS_TRANSPARENT|FACEFLAGS_TEXTURED
	xori	t9, t9, FACEFLAGS_TRANSPARENT
	beqz	t9, Linktpage
	addiu	t2, t2, 4
	addu	v0, v0, t2
Fade:
	lh	t1, SCRATCH_DPQ(s7)
	lw	t2, SCRATCH_FADECOLOUR(s7)
	beqz	t1, FaceFinished
	lw	s0, SCRATCH_SXY0(s7)
	lw	s1, SCRATCH_SXY1(s7)
	lw	s2, SCRATCH_SXY2(s7)
	bgezal	t2, AddFadePoly
	lw	s3, SCRATCH_SXY3(s7)
Reject:
FaceFinished:
	srl	t8, t8, 16
	addu	a0, a0, t8
	bnez	a3, PolyLoop
	addiu	a3, a3, -1

/*
 * All faces of the model are done. Go on with the faces cut at the water.
 */
	lhu	a3, SCRATCH_CLIPCOUNT(s7)
	nop
	beqz	a3, Done
	addiu	a3, a3, -1
	lui	a0, %hi(ClippedFaceBuffer)
	addiu	a0, a0, %lo(ClippedFaceBuffer)
	j	PolyLoop
	sh	zero, SCRATCH_CLIPCOUNT(s7)
FullPolys:
Done:
	lui	t0, %hi(pPoly)
	addiu	t0, t0, %lo(pPoly)
	sw	v0, 0(t0)
	lw	ra, 0(sp)
	lw	s0, 4(sp)
	lw	s1, 8(sp)
	lw	s2, 12(sp)
	lw	s3, 16(sp)
	lw	s4, 20(sp)
	lw	s5, 24(sp)
	lw	s6, 28(sp)
	lw	s7, 32(sp)
	lw	AT, 36(sp)
	addiu	sp, sp, 40
Ret:
	jr	ra
	nop

/*
 * Write the packet's first color word: color t0, command t9 and the semi
 * transparent bit. Return the packet in t3.
 */
StoreRgb0:
	sll	t0, t0, 8
	srl	t0, t0, 8
	or	t0, t0, t9
	andi	t9, t8, FACEFLAGS_TRANSPARENT
	sll	t9, t9, 19
	or	t0, t0, t9
	sw	t0, rgb0_f4(v0)
	jr	ra
	move	t3, v0

/*
 * Return entry t0 of the color table in t0. Nothing calls this; the code above
 * reads the table itself.
 */
GetVertexColour:
	andi	t0, t0, 0x3fc
	addu	t0, t0, s4
	lw	t0, 0(t0)
	jr	ra
	nop

/*
 * Link a face with a texture window: a packet that sets the window comes before
 * the face in the list, and the face's own packet ends with the command that
 * resets it.
 */
	.globl	Linktwin
Linktwin:
	lui	t9, 0x300
	addu	t2, t2, t9
	lw	t9, FACE_TEXWIN(a0)
	or	t1, t1, t2
	sw	t1, 0(v0)
	srl	t2, t2, 22
	addiu	t2, t2, 4
	addu	v0, v0, t2
	sw	v0, 0(t0)
	lui	t1, 0x200
	or	t3, t3, t1
	lui	t1, 0xe200
	sw	zero, -12(v0)
	sw	t1, -8(v0)
	sw	zero, -4(v0)
	sw	t3, 0(v0)
	sw	t9, 4(v0)
	sw	zero, 8(v0)
	j	Fade
	addiu	v0, v0, 12

/*
 * Link an untextured transparent face behind a packet that sets the blend mode.
 */
Linktpage:
	andi	t9, t8, FACEFLAGS_TRANSRATE
	srl	t9, t9, 2
	lui	t1, 0xe100
	or	t9, t9, t1
	ori	t9, t9, 0x200
	addu	t1, v0, t2
	sw	t9, 4(t1)
	lui	t9, 0x100
	or	t9, t9, v0
	sw	t9, 0(t1)
	sw	t1, 0(t0)
	j	Fade
	addiu	v0, t1, 8

/*
 * Draw a polygon with the fade color before a face, which is then added to it.
 * With the distance the face goes to the far color and the polygon from the far
 * color to the fade color. When bit 1 of the color's top byte is set, the polygon
 * is subtracted from the picture instead, less with the distance. t0 is the entry of the
 * ordering table, t1 the fade level, t2 the color and t5 the packet of the face.
 *
 * When the face is a textured quad whose palette has transparent colors, the
 * polygon has the same texture. Otherwise it is untextured.
 */
	.globl	AddFadePoly
AddFadePoly:
	lw	t3, rgb0_f4(t5)
	nop
	srl	t3, t3, 24
	andi	t3, t3, 0x7c
	addi	t9, t3, -code_ft4
	bnez	t9, FadeGouraudQuad
	nop
	lw	t3, uv1_ft4(t5)
	lui	t9, 0x180
	and	t3, t3, t9
	beqz	t3, FadeFlatPalette16
	nop
	lui	t9, %hi(HasTrans256)
	addiu	t9, t9, %lo(HasTrans256)
	j	FadeFlatPalette
	nop
FadeFlatPalette16:
	lui	t9, %hi(HasTrans16)
	addiu	t9, t9, %lo(HasTrans16)
FadeFlatPalette:
	lw	t3, uv0_ft4(t5)
	nop
	srl	t3, t3, 22		/* row of the palette in video memory */
	add	t9, t9, t3
	lb	t3, 0(t9)
	nop
	andi	t3, t3, 0xff
	beqz	t3, FadeUntextured
	nop
	sw	s0, xy0_f4(v0)
	sw	s1, xy1_ft4(v0)
	sw	s2, xy2_ft4(v0)
	sw	s3, xy3_ft4(v0)
	mtc2	t2, C2_RGB
	negu	t1, t1
	addiu	t1, t1, 4096
	mtc2	t1, C2_IR0
	nop
	nop
	DPCS
	mfc2	t9, C2_RGB2
	nop
	sll	t9, t9, 8
	srl	t9, t9, 8
	lui	t3, code_ft4<<8
	or	t3, t3, t9
	sw	t3, rgb0_f4(v0)
	lw	t3, uv0_ft4(t5)
	lw	t9, uv1_ft4(t5)
	lui	t2, 0x3f
	ori	t2, t2, 0xffff
	and	t3, t3, t2
	sw	t3, uv0_ft4(v0)
	lw	t3, uv2_ft4(t5)
	sw	t9, uv1_ft4(v0)
	lw	t9, uv3_ft4(t5)
	sw	t3, uv2_ft4(v0)
	sw	t9, uv3_ft4(v0)
	lw	t2, 0(t0)
	nop
	sub	t9, t5, t2
	beqz	t9, FadeFlatFirst
	nop
	lui	t5, 0xff00
	lw	t3, 0(t2)
	nop
	and	t9, t3, t5		/* put it between the packet of the texture window and the face */
	or	t9, t9, v0
	lui	t5, 0xff
	ori	t5, t5, 0xffff
	sw	t9, 0(t2)
	and	t2, t3, t5
	j	FadeFlatTag
	nop
FadeFlatFirst:
	sw	v0, 0(t0)
FadeFlatTag:
	lui	t5, len_ft4<<8
	or	t2, t2, t5
	sw	t2, 0(v0)
	addiu	v0, v0, size_ft4
	jr	ra
	nop
FadeGouraudQuad:
	addi	t9, t3, -code_gt4
	bnez	t9, FadeUntextured
	nop
	lw	t3, uv1_gt4(t5)
	lui	t9, 0x180
	and	t3, t3, t9
	beqz	t3, FadeGouraudPalette16
	nop
	lui	t9, %hi(HasTrans256)
	addiu	t9, t9, %lo(HasTrans256)
	j	FadeGouraudPalette
	nop
FadeGouraudPalette16:
	lui	t9, %hi(HasTrans16)
	addiu	t9, t9, %lo(HasTrans16)
FadeGouraudPalette:
	lw	t3, uv0_gt4(t5)
	nop
	srl	t3, t3, 22
	add	t9, t9, t3
	lb	t3, 0(t9)
	nop
	andi	t3, t3, 0xff
	beqz	t3, FadeUntextured
	nop
	sw	s0, xy0_f4(v0)
	sw	s1, xy1_ft4(v0)
	sw	s2, xy2_ft4(v0)
	sw	s3, xy3_ft4(v0)
	mtc2	t2, C2_RGB
	negu	t1, t1
	addiu	t1, t1, 4096
	mtc2	t1, C2_IR0
	nop
	nop
	DPCS
	mfc2	t9, C2_RGB2
	nop
	sll	t9, t9, 8
	srl	t9, t9, 8
	lui	t3, code_ft4<<8
	or	t3, t3, t9
	sw	t3, rgb0_f4(v0)
	lw	t3, uv0_gt4(t5)
	lw	t9, uv1_gt4(t5)
	lui	t2, 0x3f
	ori	t2, t2, 0xffff
	and	t3, t3, t2
	sw	t3, uv0_ft4(v0)
	lw	t3, uv2_gt4(t5)
	sw	t9, uv1_ft4(v0)
	lw	t9, uv3_gt4(t5)
	sw	t3, uv2_ft4(v0)
	sw	t9, uv3_ft4(v0)
	lw	t2, 0(t0)
	nop
	sub	t9, t5, t2
	beqz	t9, FadeGouraudFirst
	nop
	lui	t5, 0xff00
	lw	t3, 0(t2)
	nop
	and	t9, t3, t5
	or	t9, t9, v0
	lui	t5, 0xff
	ori	t5, t5, 0xffff
	sw	t9, 0(t2)
	and	t2, t3, t5
	j	FadeGouraudTag
	nop
FadeGouraudFirst:
	sw	v0, 0(t0)
FadeGouraudTag:
	lui	t5, len_ft4<<8
	or	t2, t2, t5
	sw	t2, 0(v0)
	addiu	v0, v0, size_ft4
	jr	ra
	nop
FadeUntextured:
	mtc2	t2, C2_RGB
	srl	t2, t2, 24
	andi	t2, t2, 0x2
	move	t5, zero
	beqz	t2, FadeOpaque
	move	t3, v0
	lui	t2, 0xe100		/* subtract from the picture */
	ori	t2, t2, 0x240
	sw	t2, 4(t3)
	sw	zero, 8(t3)
	addiu	v0, v0, 8
	j	FadePacket
	li	t5, 2
FadeOpaque:
	negu	t1, t1
	addiu	t1, t1, 4096
FadePacket:
	mtc2	t1, C2_IR0
	lw	t2, 0(t0)
	sw	t3, 0(t0)
	DPCS
	sw	s0, xy0_f4(v0)
	sw	s1, xy1_f4(v0)
	sw	s2, xy2_f4(v0)
	sw	s3, xy3_f4(v0)
	andi	t9, t8, FACEFLAGS_TRIANGLE
	srl	t9, t9, 1
	xori	t1, t9, code_f4
	mfc2	t0, C2_RGB2
	nop
	sll	t0, t0, 6
	srl	t0, t0, 6
	sll	t1, t1, 24
	or	t0, t0, t1
	sw	t0, rgb0_f4(v0)
	beqz	t9, FadePacketLength
	addiu	t5, t5, len_f4
	addiu	t5, t5, len_f3-len_f4
FadePacketLength:
	sll	t5, t5, 24
	or	t2, t2, t5
	sw	t2, 0(t3)
	srl	t2, t2, 22
	addiu	t2, t2, 4
	addu	v0, t3, t2
	jr	ra
	nop

/*
 * Shading for the packet code above. The three groups are for triangles with
 * one color, triangles with three colors and quads. Each lights the face by its
 * own normal, by those of its corners, or by the color of the item.
 */
TintFace3:
	jal	GetAndTransferTint
	nop
	DCPL
	j	FlatTri
	nop
LitFace3:
	bnez	t9, GouraudShadeFace3
	nop
FlatShadeFace3:
	lhu	t3, FACE_NORMAL(a0)
	jal	GetAndTransferPrelighting
	addu	t3, t3, v1
	DCPL
	j	FlatTri
	nop
LitVertex3:
	bnez	t9, GouraudShadeVertex3
	nop
	lhu	t3, FACE_NORMAL(a0)
	jal	GetPrelighting
	addu	t3, t3, v1
	j	FlatShadeVertex3
	nop
TintVertex3:
	jal	GetAndTransferTint
	nop
FlatShadeVertex3:
	jal	GetVertexColourTransferColourAndPrelighting
	sll	t0, t7, 2
	jal	GetVertexColourTransferColourAndPrelighting
	srl	t0, t7, 6
	jal	GetVertexColourTransferColourAndPrelighting
	srl	t0, t7, 14
	DCPL
	j	GouraudTri
	nop
GouraudShadeVertex3:
	sll	t0, t7, 2
	jal	GetAndTransferVertexColourAndPrelighting
	addu	t3, s0, v1
	srl	t0, t7, 6
	jal	GetAndTransferVertexColourAndPrelighting
	addu	t3, s1, v1
	srl	t0, t7, 14
	jal	GetAndTransferVertexColourAndPrelighting
	addu	t3, s2, v1
	DCPL
	j	GouraudTri
	nop
GouraudShadeFace3:
	jal	GetAndTransferPrelighting
	addu	t3, s0, v1
	jal	GetAndTransferPrelighting
	addu	t3, s1, v1
	jal	GetAndTransferPrelighting
	addu	t3, s2, v1
	DCPL
	j	GouraudTri
	nop
TintFace4:
	jal	GetAndTransferTint
	nop
	DCPL
	j	FlatQuad
	nop
LitFace4:
	bnez	t9, GouraudShadeFace4
	nop
FlatShadeFace4:
	lhu	t3, FACE_NORMAL(a0)
	jal	GetAndTransferPrelighting
	addu	t3, t3, v1
	DCPL
	j	FlatQuad
	nop
LitVertex4:
	andi	t9, t8, FACEFLAGS_GOURAUD
	bnez	t9, GouraudShadeVertex4
	nop
	lhu	t3, FACE_NORMAL(a0)
	jal	GetPrelighting
	addu	t3, t3, v1
	j	FlatShadeVertex4
	nop
TintVertex4:
	jal	GetAndTransferTint
	nop
FlatShadeVertex4:
	jal	GetVertexColourTransferColourAndPrelighting
	sll	t0, t7, 2
	jal	GetVertexColourTransferColourAndPrelighting
	srl	t0, t7, 6
	jal	GetVertexColourTransferColourAndPrelighting
	srl	t0, t7, 14
	jal	GetVertexColourTransferColourAndPrelighting
	srl	t0, t7, 22
	mfc2	t0, C2_RGB0
	DCPL
	j	GouraudQuad
	nop
GouraudShadeVertex4:
	sll	t0, t7, 2
	jal	GetAndTransferVertexColourAndPrelighting
	addu	t3, s0, v1
	srl	t0, t7, 6
	jal	GetAndTransferVertexColourAndPrelighting
	addu	t3, s1, v1
	srl	t0, t7, 14
	jal	GetAndTransferVertexColourAndPrelighting
	addu	t3, s2, v1
	srl	t0, t7, 22
	jal	GetAndTransferVertexColourAndPrelighting
	addu	t3, s3, v1
	mfc2	t0, C2_RGB0
	DCPL
	j	GouraudQuad
	nop
GouraudShadeFace4:
	jal	GetAndTransferPrelighting
	addu	t3, s0, v1
	jal	GetAndTransferPrelighting
	addu	t3, s1, v1
	jal	GetAndTransferPrelighting
	addu	t3, s2, v1
	jal	GetAndTransferPrelighting
	addu	t3, s3, v1
	mfc2	t0, C2_RGB0
	DCPL
	j	GouraudQuad
	nop

/*
 * Texture coordinates of the reflection map, made for each vertex before.
 */
ReflectionMap3:
	addu	t1, s0, v1
	addu	t2, s1, v1
	addu	t3, s2, v1
	lw	s6, SCRATCH_REFMAPCLUT(s7)
	lw	t1, Vertex_Special(t1)
	lw	t2, Vertex_Special(t2)
	or	t1, t1, s6
	lw	s6, SCRATCH_REFMAPTPAGE(s7)
	lw	t3, Vertex_Special(t3)
	or	t2, t2, s6
	j	GotReflectionMap3
	nop
ReflectionMap4:
	addu	t1, s0, v1
	addu	t2, s1, v1
	addu	t3, s2, v1
	addu	t9, s3, v1
	lw	s6, SCRATCH_REFMAPCLUT(s7)
	lw	t1, Vertex_Special(t1)
	lw	t2, Vertex_Special(t2)
	or	t1, t1, s6
	lw	s6, SCRATCH_REFMAPTPAGE(s7)
	lw	t3, Vertex_Special(t3)
	lw	t9, Vertex_Special(t9)
	or	t2, t2, s6
	sll	t9, t9, 16
	or	t3, t3, t9
	j	GotReflectionMap4
	nop

/*
 * Get the light of vertex t3 as three values with 12 fraction bits.
 */
GetPrelighting:
	lw	t1, Vertex_Special(t3)
	nop
	srl	t2, t1, 6
	srl	t3, t1, 17
	jr	ra
	sll	t1, t1, 5

/*
 * Start the next color and load the light of vertex t3 into the GTE.
 */
GetAndTransferPrelighting:
	lw	t1, Vertex_Special(t3)
	DCPL
	srl	t2, t1, 6
	srl	t3, t1, 17
	sll	t1, t1, 5
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	jr	ra
	nop

/*
 * Start the next color with light t1-t3 and entry t0 of the color table.
 */
GetVertexColourTransferColourAndPrelighting:
	DCPL
	andi	t0, t0, 0x3fc
	addu	t0, t0, s4
	lw	t0, 0(t0)
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	mtc2	t0, C2_RGB
	jr	ra
	nop

/*
 * Start the next color with the light of vertex t3 and entry t0 of the color
 * table.
 */
GetAndTransferVertexColourAndPrelighting:
	lw	t1, Vertex_Special(t3)
	DCPL
	andi	t0, t0, 0x3fc
	addu	t0, t0, s4
	lw	t0, 0(t0)
	srl	t2, t1, 6
	srl	t3, t1, 17
	sll	t1, t1, 5
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	mtc2	t0, C2_RGB
	jr	ra
	nop

/*
 * Load the color of the item as light.
 */
GetAndTransferTint:
	lw	t1, SCRATCH_TINT(s7)
	nop
	srl	t2, t1, 6
	srl	t3, t1, 17
	sll	t1, t1, 5
	mtc2	t1, C2_IR1
	mtc2	t2, C2_IR2
	mtc2	t3, C2_IR3
	jr	ra
	nop

/*
 * A corner is too near to be projected. Only a face that can be cut is still
 * drawn. It faces the camera when the origin is in front of its plane.
 */
SpecialBFC:
	andi	t9, t8, FACEFLAGS_SUBDIVIDABLE
	beqz	t9, Reject
	nop
	addu	t9, s0, v1
	lw	t4, Vertex_RotatedXY(t9)
	lw	t9, Vertex_Z(t9)
	ctc2	t4, C2_R11R12
	srl	t4, t4, 16
	ctc2	t4, C2_R22R23
	ctc2	t9, C2_R33
	addu	t9, s1, v1
	lw	t4, Vertex_RotatedXY(t9)
	lw	t9, Vertex_Z(t9)
	mtc2	t4, C2_IR1
	srl	t4, t4, 16
	mtc2	t4, C2_IR2
	mtc2	t9, C2_IR3
	addu	t9, s2, v1
	lwc2	C2_VXY0, Vertex_RotatedXY(t9)
	lwc2	C2_VZ0, Vertex_Z(t9)
	jal	M3dMaths_OriginAgainstPlaneTest
	nop
	bltz	t9, Reject
	nop
	j	BFCaccept
	lui	t9, 0x7fff		/* cut into as many parts as possible */

/*
 * Return in t0 a negative value when the face is large enough to be cut.
 */
SubdivTest:
	mfc2	t9, C2_MAC0
	li	t0, MAX_UNCUT_NCLIP
	jr	ra
	subu	t0, t0, t9

/*
 * Prepare to cut a face: save the registers in the free words of the grid and
 * find the number of parts from the area t9. a2 returns the parts to a side, at
 * most 7, and the quotient left in lo is the distance from one to the next.
 */
SubdivSetup:
	sw	a0, SCRATCH_FACE(t0)
	sw	a1, SCRATCH_ORDERINGTABLE(t0)
	sw	a2, SCRATCH_SAVEDA2(t0)
	sw	a3, SCRATCH_FACECOUNT(t0)
	sw	v0, SCRATCH_PACKET(t0)
	sw	s7, SCRATCH_SAVEDS7(t0)
	sw	t6, SCRATCH_DEPTH(t0)
	sw	t8, SCRATCH_FACEFLAGS(t0)
	sw	s6, SCRATCH_SAVEDS6(t0)
	sw	s5, SCRATCH_SAVEDS5(t0)
	sw	s4, SCRATCH_SAVEDS4(t0)
	lw	t0, rgb0_f4(v0)		/* its command, for a quad */
	lui	t1, code_quad<<8
	or	t0, t0, t1
	mtc2	t0, C2_RGB
	move	a0, t9
	move	t9, ra
	jal	M3dMaths_SquareRoot0__Fi
	nop
	move	ra, t9
	move	a2, v0
	lui	t0, 0x1f80
	lw	a0, SCRATCH_FACE(t0)
	lw	v0, SCRATCH_PACKET(t0)
	li	t1, 224			/* side of a square of the same area */
	subu	t1, t1, a2
	bgtz	t1, CutPartCount
	nop
	li	a2, 224
CutPartCount:
	lui	s4, %hi(pCurrentViewport)
	lw	s4, %lo(pCurrentViewport)(s4)
	lui	t1, 0x2
	divu	t1, a2
	addiu	a2, a2, 31
	srl	a2, a2, 5
	lw	s4, Viewport_RightBottom(s4)
	lui	s5, 0xbfff
	jr	ra
	ori	s5, s5, 0xbfff

/*
 * Load the texture coordinates of the corners in packets t7, t8 and t9 as a
 * matrix.
 */
SetupUVs:
	lw	t1, uv0_ft4(t7)
	lw	t2, uv0_ft4(t8)
	lw	t3, uv0_ft4(t9)
	andi	t4, t1, 0xff
	andi	t5, t2, 0xff
	sll	t4, t4, 4
	sll	t5, t5, 20
	or	t4, t4, t5
	ctc2	t4, C2_L11L12
	andi	t4, t3, 0xff
	andi	t5, t1, 0xff00
	sll	t4, t4, 4
	sll	t5, t5, 12
	or	t4, t4, t5
	ctc2	t4, C2_L13L21
	andi	t4, t2, 0xff00
	andi	t5, t3, 0xff00
	srl	t4, t4, 4
	sll	t5, t5, 12
	or	t4, t4, t5
	ctc2	t4, C2_L22L23
	ctc2	zero, C2_L31L32
	ctc2	zero, C2_L33
	jr	ra
	nop

/*
 * Load the colors of the corners as a matrix.
 */
SetupRGBs:
	lw	t1, rgb0_f4(t7)
	lw	t2, rgb0_f4(t8)
	lw	t3, rgb0_f4(t9)
	andi	t4, t1, 0xff
	andi	t5, t2, 0xff
	sll	t4, t4, 4
	sll	t5, t5, 20
	or	t4, t4, t5
	ctc2	t4, C2_LR1LR2
	andi	t4, t3, 0xff
	andi	t5, t1, 0xff00
	sll	t4, t4, 4
	sll	t5, t5, 12
	or	t4, t4, t5
	ctc2	t4, C2_LR3LG1
	andi	t4, t2, 0xff00
	andi	t5, t3, 0xff00
	srl	t4, t4, 4
	sll	t5, t5, 12
	or	t4, t4, t5
	ctc2	t4, C2_LG2LG3
	srl	t4, t1, 12
	srl	t5, t2, 12
	andi	t4, t4, 0xff0
	andi	t5, t5, 0xff0
	sll	t5, t5, 16
	or	t4, t4, t5
	ctc2	t4, C2_LB1LB2
	srl	t4, t3, 12
	andi	t4, t4, 0xff0
	ctc2	t4, C2_LB3
	jr	ra
	nop

/*
 * Load the positions of the vertices t1, t2 and t3 as a matrix.
 */
SetupXYs:
	lhu	t4, Vertex_Z(t1)
	lw	t1, Vertex_RotatedXY(t1)
	lhu	t5, Vertex_Z(t2)
	lw	t2, Vertex_RotatedXY(t2)
	lhu	t6, Vertex_Z(t3)
	lw	t3, Vertex_RotatedXY(t3)
	andi	t7, t1, 0xffff
	sll	t8, t2, 16
	or	t7, t7, t8
	ctc2	t7, C2_R11R12
	xor	t7, t3, t1
	andi	t7, t7, 0xffff
	xor	t7, t7, t1
	ctc2	t7, C2_R13R21
	srl	t7, t2, 16
	srl	t8, t3, 16
	sll	t8, t8, 16
	or	t7, t7, t8
	ctc2	t7, C2_R22R23
	sll	t8, t5, 16
	or	t7, t4, t8
	ctc2	t7, C2_R31R32
	ctc2	t6, C2_R33
	jr	ra
	nop

/*
 * Fill the grid for one triangle. Each point is a mix of the corners: the
 * weights t1, t2 and t3 go through the three matrices, which gives its place on
 * the screen, its color and its texture coordinates.
 *
 *     a1  first point                  a3  distance between points
 *     t4  offset to the next point     t5  offset to the next row
 *     t6  rows                         a2  points of a row
 */
Interpolate:
	addiu	sp, sp, -8
	sw	s1, 0(sp)
	sw	s2, 4(sp)
	lui	a0, 0x1f80
	sub	a0, a1, a0
	lui	s1, %hi(ZScratch)	/* depths go to the same places in ZScratch */
	addiu	s1, s1, %lo(ZScratch)
	addu	s1, a0, s1
FillGridRow:
	move	a0, a1
	move	s2, s1
	bnez	t6, FillGridWeight
	li	t1, 4096
	move	t3, zero
FillGridWeight:
	subu	t1, t1, t3
	move	t2, zero
	mtc2	t1, C2_VXY0
	mtc2	t3, C2_VZ0
	subu	a1, a1, t4
	subu	s1, s1, t4
	subu	t7, a2, t6
FillGridPoint:
	RTPS
	addu	a1, a1, t4
	addu	s1, s1, t4
	subu	t1, t1, a3
	addu	t2, t2, a3
	sll	t0, t2, 16
	or	t0, t0, t1
	addiu	s0, t7, -1
	or	s0, s0, t6
	bnez	s0, ClampGridPoint
	nop
	lui	t0, 0x1000		/* last point is exactly at the corner */
ClampGridPoint:
	mfc2	s0, C2_SXY2
	li	t9, 510
	sra	t8, s0, 16
	sll	s0, s0, 16
	sra	s0, s0, 16
	slt	t9, t9, t8
	beqz	t9, ClampGridX
	nop
	li	t8, 510
ClampGridX:
	li	t9, 1022
	slt	t9, t9, s0
	beqz	t9, ClampGridLeft
	nop
	li	s0, 1022
ClampGridLeft:
	li	t9, -510
	slt	t9, s0, t9
	beqz	t9, StoreGridPoint
	nop
	li	s0, -510
StoreGridPoint:
	andi	s0, s0, 0xffff
	sll	t8, t8, 16
	or	s0, s0, t8
	mfc2	t9, C2_MAC3
	nop
	sw	t9, 0(s1)
	cfc2	t8, C2_FLAG
	MVMVA(1, 1, 0, 3, 1)
	subu	t9, s0, s4		/* outcode bits as in the fast vertices */
	nor	t9, t9, s5
	and	s0, s0, s5
	or	s0, s0, t9
	lui	t9, 0xffff
	ori	t9, t9, 0x7fff
	and	s0, s0, t9
	GPF(1)
	srl	t8, t8, 2		/* not transformed */
	andi	t8, t8, 0x8000
	or	s0, s0, t8
	sw	s0, GXY(a1)
	mfc2	t9, C2_RGB2
	bgez	s6, NextGridPoint
	sw	t9, GUV(a1)
	MVMVA(1, 2, 0, 3, 1)
	GPF(1)
	swc2	C2_RGB2, GRGB(a1)
NextGridPoint:
	mtc2	t0, C2_VXY0
	bnez	t7, FillGridPoint
	addiu	t7, t7, -1
	subu	t3, t3, a3
	addu	a1, a0, t5
	addu	s1, s2, t5
	bnez	t6, FillGridRow
	addiu	t6, t6, -1
	lw	s1, 0(sp)
	lw	s2, 4(sp)
	jr	ra
	addiu	sp, sp, 8

/*
 * Fill the grid for the first triangle of a face.
 */
GetUpper:
	move	s7, ra
	sll	t1, s6, 1
	bltzal	t1, SetupUVs
	nop
	bltzal	s6, SetupRGBs
	nop
	addu	t1, s0, v1
	addu	t2, s2, v1
	jal	SetupXYs
	addu	t3, s1, v1
	li	t3, 4096
	li	t4, 16
	li	t5, 128
	move	t6, a2
	mflo	a3
	lui	a1, 0x1f80
	j	Interpolate
	move	ra, s7

/*
 * Fill the other half of the grid for the second triangle of a quad.
 */
GetLower:
	move	s7, ra
	sll	t1, s6, 1
	bltzal	t1, SetupUVs
	nop
	bltzal	s6, SetupRGBs
	nop
	addu	t1, s3, v1
	addu	t2, s2, v1
	jal	SetupXYs
	addu	t3, s1, v1
	li	t3, 4096
	subu	t3, t3, a3
	li	t4, 128
	li	t5, 16
	addiu	t6, a2, -1
	lui	a1, 0x1f80
	addiu	a1, a1, 16
	j	Interpolate
	move	ra, s7

/*
 * Move the points along one edge by a pixel, away from the face. The faces next
 * to it are not cut at the same places and gaps would show.
 *
 *     a0  corner       t6  offset to the next point     t8, t9  ends of the edge
 */
ExpandEdge:
	subu	t9, t9, t8
	andi	t8, t9, 0x2000
	addiu	t8, t8, -4096
	sll	t8, t8, 4
	sra	t9, t9, 28
	andi	t9, t9, 0x2
	addiu	t9, t9, -1
	subu	t9, t8, t9
	addu	a0, a0, t6
	addiu	t8, a2, -1
WidenEdgePoint:
	lw	t7, GXY(a0)
	addiu	t8, t8, -1
	addu	t7, t7, t9
	sw	t7, GXY(a0)
	bgtz	t8, WidenEdgePoint
	addu	a0, a0, t6
	jr	ra
	nop

/*
 * Widen the three edges of the grid of a triangle with the corners t0 to t2.
 */
ExpandTri:
	move	s7, ra
	lui	a0, 0x1f80
	lui	s6, 0x6000
	ori	s6, s6, 0xe000
	move	t8, t1
	move	t9, t2
	jal	ExpandEdge
	li	t6, 144
	move	t8, t2
	move	t9, t0
	jal	ExpandEdge
	li	t6, -16
	move	t8, t0
	move	t9, t1
	li	t6, -128
	j	ExpandEdge
	move	ra, s7

/*
 * Widen the four edges of the grid of a quad with the corners t0 to t3.
 */
ExpandQuad:
	move	s7, ra
	lui	a0, 0x1f80
	lui	s6, 0x6000
	ori	s6, s6, 0xe000
	move	t8, t1
	move	t9, t3
	jal	ExpandEdge
	li	t6, 16
	move	t8, t3
	move	t9, t2
	jal	ExpandEdge
	li	t6, 128
	move	t8, t2
	move	t9, t0
	jal	ExpandEdge
	li	t6, -16
	move	t8, t0
	move	t9, t1
	li	t6, -128
	j	ExpandEdge
	move	ra, s7

/*
 * Emit one row of the grid. There is a loop like this for each kind of face. t9
 * is the number of parts less one and s5 the outcode of the last two points;
 * parts that are outside of the screen are left out.
 */
Finner:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	sw	t3, rgb0_f4(v0)
	sw	t1, xy0_f4(v0)
	sw	t4, xy1_f4(v0)
	lw	t4, 16(a0)
	lw	t1, 144(a0)
	addiu	a0, a0, 16
	and	s0, t1, t4
	and	s5, s5, s0
	bnez	s5, EmitFlatNext
	and	s5, s0, s6
	addiu	v0, v0, size_f4
	lui	s4, len_f4<<8
	addu	s4, s4, v0
	sw	s4, tag_f4-size_f4(v0)
	sw	t1, xy2_f4-size_f4(v0)
	sw	t4, xy3_f4-size_f4(v0)
	li	s4, size_f4
EmitFlatNext:
	bnez	t9, Finner
	addiu	t9, t9, -1
	jr	ra
	nop

/*
 * An untextured face that is large enough to be cut is not drawn at all. Without
 * the first jump these four would cut it.
 */
SubdivideF3:
	j	Reject
	nop
	jal	SubdivSetup
	lui	t0, 0x1f80
	jal	GetUpper
	move	s6, zero
	lw	t0, xy0_f3(v0)
	lw	t1, xy1_f3(v0)
	jal	ExpandTri
	lw	t2, xy2_f3(v0)
	mfc2	t3, C2_RGB
	lui	a0, 0x1f80
	addiu	t8, a2, -1
CutTriangleFlatRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t4, GXY(a0)
	lw	t1, GROWSIZE+GXY(a0)
	subu	t9, a2, t8
	addiu	t9, t9, -2
	and	s5, t1, t4
	and	s5, s5, s6
	bgezal	t9, Finner
	nop
	sw	t1, xy0_f3(v0)
	sw	t4, xy1_f3(v0)
	lw	t4, GROWSIZE+GSIZE+GXY(a0)
	lui	t9, code_quad<<8	/* the last part is a triangle */
	xor	t9, t9, t3
	sw	t9, rgb0_f3(v0)
	and	s5, s5, t4
	bnez	s5, CutTriangleFlatNext
	nop
	addiu	v0, v0, size_f3
	lui	s4, len_f3<<8
	addu	s4, s4, v0
	sw	s4, tag_f3-size_f3(v0)
	sw	t4, xy2_f3-size_f3(v0)
	li	s4, size_f3
CutTriangleFlatNext:
	ori	a0, a0, 0x7f
	addiu	a0, a0, 1
	bnez	t8, CutTriangleFlatRow
	addiu	t8, t8, -1
	j	SubdivisionDone
	nop
SubdivideF4:
	j	Reject
	nop
	jal	SubdivSetup
	lui	t0, 0x1f80
	jal	GetUpper
	move	s6, zero
	jal	GetLower
	nop
	lw	t0, xy0_f4(v0)
	lw	t1, xy1_f4(v0)
	lw	t2, xy2_f4(v0)
	jal	ExpandQuad
	lw	t3, xy3_f4(v0)
	mfc2	t3, C2_RGB
	lui	a0, 0x1f80
	addiu	t8, a2, -1
CutQuadFlatRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t4, GXY(a0)
	lw	t1, GROWSIZE+GXY(a0)
	addiu	t9, a2, -1
	and	s5, t1, t4
	and	s5, s5, s6
	jal	Finner
	nop
	ori	a0, a0, 0x7f
	addiu	a0, a0, 1
	bnez	t8, CutQuadFlatRow
	addiu	t8, t8, -1
	j	SubdivisionDone
	nop

/*
 * Emit a row of untextured parts with a color for each corner.
 */
Ginner:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	sw	t0, rgb0_g4(v0)
	sw	t1, xy0_g4(v0)
	sw	t3, rgb1_g4(v0)
	sw	t4, xy1_g4(v0)
	lw	t3, GSIZE+GRGB(a0)
	lw	t4, GSIZE+GXY(a0)
	lw	t0, GROWSIZE+GSIZE+GRGB(a0)
	lw	t1, GROWSIZE+GSIZE+GXY(a0)
	addiu	a0, a0, 16
	and	s0, t1, t4
	and	s5, s5, s0
	bnez	s5, EmitGouraudNext
	and	s5, s0, s6
	addiu	v0, v0, size_g4
	lui	s4, len_g4<<8
	addu	s4, s4, v0
	sw	s4, tag_g4-size_g4(v0)
	sw	t0, rgb2_g4-size_g4(v0)
	sw	t1, xy2_g4-size_g4(v0)
	sw	t3, rgb3_g4-size_g4(v0)
	sw	t4, xy3_g4-size_g4(v0)
	li	s4, size_g4
EmitGouraudNext:
	bnez	t9, Ginner
	addiu	t9, t9, -1
	jr	ra
	nop
SubdivideG3:
	j	Reject
	nop
	jal	SubdivSetup
	lui	t0, 0x1f80
	lui	s6, 0x8000
	addiu	t7, v0, 0
	addiu	t8, v0, 2*PolyG_Corner
	addiu	t9, v0, PolyG_Corner
	jal	GetUpper
	nop
	lw	t0, xy0_g3(v0)
	lw	t1, xy1_g3(v0)
	jal	ExpandTri
	lw	t2, xy2_g3(v0)
	lui	a0, 0x1f80
	addiu	t8, a2, -1
CutTriangleGouraudRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t3, GRGB(a0)
	lw	t4, GXY(a0)
	lw	t0, GROWSIZE+GRGB(a0)
	lw	t1, GROWSIZE+GXY(a0)
	subu	t9, a2, t8
	addiu	t9, t9, -2
	and	s5, t1, t4
	and	s5, s5, s6
	bgezal	t9, Ginner
	nop
	lui	t9, code_quad<<8	/* the last part is a triangle */
	xor	t0, t0, t9
	sw	t0, rgb0_g3(v0)
	sw	t1, xy0_g3(v0)
	sw	t3, rgb1_g3(v0)
	sw	t4, xy1_g3(v0)
	lw	t4, GROWSIZE+GSIZE+GRGB(a0)
	lw	t3, GROWSIZE+GSIZE+GXY(a0)
	and	s5, s5, t4
	bnez	s5, CutTriangleGouraudNext
	nop
	addiu	v0, v0, size_g3
	lui	s4, len_g3<<8
	addu	s4, s4, v0
	sw	s4, tag_g3-size_g3(v0)
	sw	t3, rgb2_g3-size_g3(v0)
	sw	t4, xy2_g3-size_g3(v0)
	li	s4, size_g3
CutTriangleGouraudNext:
	ori	a0, a0, 0x7f
	addiu	a0, a0, 1
	bnez	t8, CutTriangleGouraudRow
	addiu	t8, t8, -1
	j	SubdivisionDone
	nop
SubdivideG4:
	j	Reject
	nop
	jal	SubdivSetup
	lui	t0, 0x1f80
	lui	s6, 0x8000
	addiu	t7, v0, 0
	addiu	t8, v0, 2*PolyG_Corner
	addiu	t9, v0, PolyG_Corner
	jal	GetUpper
	nop
	addiu	t7, v0, 3*PolyG_Corner
	addiu	t8, v0, 2*PolyG_Corner
	addiu	t9, v0, PolyG_Corner
	jal	GetLower
	nop
	lw	t0, xy0_g4(v0)
	lw	t1, xy1_g4(v0)
	lw	t2, xy2_g4(v0)
	jal	ExpandQuad
	lw	t3, xy3_g4(v0)
	lui	a0, 0x1f80
	addiu	t8, a2, -1
CutQuadGouraudRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t3, GRGB(a0)
	lw	t4, GXY(a0)
	lw	t0, GROWSIZE+GRGB(a0)
	lw	t1, GROWSIZE+GXY(a0)
	addiu	t9, a2, -1
	and	s5, t1, t4
	and	s5, s5, s6
	jal	Ginner
	nop
	ori	a0, a0, 0x7f
	addiu	a0, a0, 1
	bnez	t8, CutQuadGouraudRow
	addiu	t8, t8, -1
	j	SubdivisionDone
	nop

/*
 * Emit a row of textured parts with one color.
 *
 * Textured parts are linked by the depth of the face, or with FACEFLAGS_STRIPDEPTH
 * by the largest depth of their own four points.
 */
	.globl	FTinner
FTinner:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	or	t2, t2, t6
	or	t5, t5, t7
	sw	t3, rgb0_ft4(v0)
	sw	t1, xy0_ft4(v0)
	sw	t2, uv0_ft4(v0)
	sw	t4, xy1_ft4(v0)
	sw	t5, uv1_ft4(v0)
	lw	t4, GSIZE+GXY(a0)
	lhu	t5, GSIZE+GUV(a0)
	lw	t1, GROWSIZE+GSIZE+GXY(a0)
	lhu	t2, GROWSIZE+GSIZE+GUV(a0)
	addiu	a0, a0, 16
	and	s0, t1, t4
	and	s5, s5, s0
	bnez	s5, FlatPartNext
	and	s5, s0, s6
	sw	t1, xy2_ft4(v0)
	sw	t2, uv2_ft4(v0)
	sw	t4, xy3_ft4(v0)
	sw	t5, uv3_ft4(v0)
	lui	s7, 0x1f80
	lw	s1, SCRATCH_FACEFLAGS(s7)
	lw	s4, SCRATCH_DEPTH(s7)
	andi	s3, s1, FACEFLAGS_STRIPDEPTH
	beqz	s3, FlatPartDepth
	sub	s3, a0, s7
	lui	s4, %hi(ZScratch)	/* depth of this part */
	addiu	s4, s4, %lo(ZScratch)
	addu	s3, s3, s4
	lw	s4, -GSIZE(s3)
	lw	s2, 0(s3)
	nop
	subu	a1, s4, s2
	bgez	a1, FlatPartMax3
	lw	a1, GROWSIZE(s3)
	move	s4, s2
FlatPartMax3:
	nop
	subu	s2, s4, a1
	bgez	s2, FlatPartMax4
	lw	s2, GROWSIZE-GSIZE(s3)
	move	s4, a1
FlatPartMax4:
	nop
	subu	a1, s4, s2
	bgez	a1, FlatPartDepth
	nop
	move	s4, s2
FlatPartDepth:
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH|FACEFLAGS_PRIORITYPUSH2
	beqz	s3, FlatPartClamp
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH
	bnez	s3, FlatPartPushback
	lh	s0, SCRATCH_OTPUSHBACK(s7)
	lh	s0, SCRATCH_OTPUSHBACK2(s7)
FlatPartPushback:
	nop
	addu	s4, s4, s0
	bgez	s4, FlatPartClamp
	nop
	move	s4, zero
FlatPartClamp:
	sltiu	s0, s4, 16384
	bnez	s0, FlatPartLink
	andi	s0, s4, 0xfffc
	li	s0, 16380
FlatPartLink:
	lw	a1, SCRATCH_ORDERINGTABLE(s7)
	lui	s2, len_ft4<<8
	add	s4, s0, a1
	andi	s3, s1, FACEFLAGS_TILED
	beqz	s3, FlatPartPlain
	lw	s3, 0(s4)
	lui	s1, 0x300		/* texture window, as in Linktwin */
	addu	s2, s2, s1
	lw	s1, SCRATCH_FACE(s7)
	or	s3, s3, s2
	lw	s1, FACE_TEXWIN(s1)
	sw	s3, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	s2, v0, s2
	sw	s2, 0(s4)
	lui	s4, 0x200
	or	v0, v0, s4
	lui	s3, 0xe200
	sw	zero, -12(s2)
	sw	s3, -8(s2)
	sw	zero, -4(s2)
	sw	v0, 0(s2)
	sw	s1, 4(s2)
	sw	zero, 8(s2)
	j	FlatPartLinked
	addiu	v0, s2, 12
FlatPartPlain:
	lw	s0, 0(s4)
	sw	v0, 0(s4)
	or	s0, s0, s2
	sw	s0, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	v0, v0, s2
FlatPartLinked:
	li	s4, size_ft4
FlatPartNext:
	bnez	t9, FTinner
	addiu	t9, t9, -1
	jr	ra
	nop

/*
 * Cut a textured triangle with one color. Each row has parts with four corners
 * and ends with one that has three.
 */
SubdivideFT3:
	jal	SubdivSetup
	lui	t0, 0x1f80
	lui	s6, 0x4000
	addiu	t7, v0, 0
	addiu	t8, v0, 2*PolyFT_Corner
	addiu	t9, v0, PolyFT_Corner
	jal	GetUpper
	nop
	lw	t0, xy0_ft3(v0)
	lw	t1, xy1_ft3(v0)
	jal	ExpandTri
	lw	t2, xy2_ft3(v0)
	lh	t6, PolyFT_Clut(v0)
	lh	t7, PolyFT_TPage(v0)
	mfc2	t3, C2_RGB
	lui	a0, 0x1f80
	addiu	t8, a2, -1
	sll	t6, t6, 16
	sll	t7, t7, 16
CutTriangleFlatTextureRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t4, GXY(a0)
	lhu	t5, GUV(a0)
	lw	t1, GROWSIZE+GXY(a0)
	lhu	t2, GROWSIZE+GUV(a0)
	subu	t9, a2, t8
	addiu	t9, t9, -2
	and	s5, t1, t4
	and	s5, s5, s6
	bgezal	t9, FTinner
	nop
	lui	t9, code_quad<<8	/* the last part is a triangle */
	xor	t9, t9, t3
	or	t2, t2, t6
	or	t5, t5, t7
	sw	t9, rgb0_ft3(v0)
	sw	t1, xy0_ft3(v0)
	sw	t2, uv0_ft3(v0)
	sw	t4, xy1_ft3(v0)
	sw	t5, uv1_ft3(v0)
	lw	t4, GROWSIZE+GSIZE+GXY(a0)
	lhu	t5, GROWSIZE+GSIZE+GUV(a0)
	and	s5, s5, t4
	bnez	s5, CutTriangleFlatTextureNext
	nop
	sw	s4, 0(v0)
	sw	t4, xy2_ft3(v0)
	sw	t5, uv2_ft3(v0)
	lui	s7, 0x1f80
	lw	s1, SCRATCH_FACEFLAGS(s7)
	lw	s4, SCRATCH_DEPTH(s7)
	andi	s3, s1, FACEFLAGS_STRIPDEPTH
	beqz	s3, FlatEndDepth
	sub	s3, a0, s7
	lui	s4, %hi(ZScratch)
	addiu	s4, s4, %lo(ZScratch)
	addu	s3, s3, s4
	lw	s4, 0(s3)
	lw	s2, GROWSIZE(s3)
	nop
	subu	a1, s4, s2
	bgez	a1, FlatEndMax3
	lw	a1, GROWSIZE+GSIZE(s3)
	move	s4, s2
FlatEndMax3:
	nop
	subu	s2, s4, a1
	bgez	s2, FlatEndMax4
	lw	s2, GROWSIZE-GSIZE(s3)
	move	s4, a1
FlatEndMax4:
	nop
FlatEndDepth:
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH|FACEFLAGS_PRIORITYPUSH2
	beqz	s3, FlatEndClamp
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH
	bnez	s3, FlatEndPushback
	lh	s0, SCRATCH_OTPUSHBACK(s7)
	lh	s0, SCRATCH_OTPUSHBACK2(s7)
FlatEndPushback:
	nop
	addu	s4, s4, s0
	bgez	s4, FlatEndClamp
	nop
	move	s4, zero
FlatEndClamp:
	sltiu	s0, s4, 16384
	bnez	s0, FlatEndLink
	andi	s0, s4, 0xfffc
	li	s0, 16380
FlatEndLink:
	lw	a1, SCRATCH_ORDERINGTABLE(s7)
	lui	s2, len_ft3<<8
	add	s4, s0, a1
	andi	s3, s1, FACEFLAGS_TILED
	beqz	s3, FlatEndPlain
	lw	s3, 0(s4)
	lui	s1, 0x300
	addu	s2, s2, s1
	lw	s1, SCRATCH_FACE(s7)
	or	s3, s3, s2
	lw	s1, FACE_TEXWIN(s1)
	sw	s3, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	s2, v0, s2
	sw	s2, 0(s4)
	lui	s4, 0x200
	or	v0, v0, s4
	lui	s3, 0xe200
	sw	zero, -12(s2)
	sw	s3, -8(s2)
	sw	zero, -4(s2)
	sw	v0, 0(s2)
	sw	s1, 4(s2)
	sw	zero, 8(s2)
	j	FlatEndLinked
	addiu	v0, s2, 12
FlatEndPlain:
	lw	s0, 0(s4)
	sw	v0, 0(s4)
	or	s0, s0, s2
	sw	s0, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	v0, v0, s2
FlatEndLinked:
	li	s4, size_ft3
CutTriangleFlatTextureNext:
	ori	a0, a0, 0x7f		/* next row of the grid */
	addiu	a0, a0, 1
	bnez	t8, CutTriangleFlatTextureRow
	addiu	t8, t8, -1
	j	SubdivisionDone
	nop

/*
 * Cut a textured quad with one color.
 */
SubdivideFT4:
	jal	SubdivSetup
	lui	t0, 0x1f80
	lui	s6, 0x4000
	addiu	t7, v0, 0
	addiu	t8, v0, 2*PolyFT_Corner
	addiu	t9, v0, PolyFT_Corner
	jal	GetUpper
	nop
	addiu	t7, v0, 3*PolyFT_Corner
	addiu	t8, v0, 2*PolyFT_Corner
	addiu	t9, v0, PolyFT_Corner
	jal	GetLower
	nop
	lw	t0, xy0_ft4(v0)
	lw	t1, xy1_ft4(v0)
	lw	t2, xy2_ft4(v0)
	jal	ExpandQuad
	lw	t3, xy3_ft4(v0)
	lh	t6, PolyFT_Clut(v0)
	lh	t7, PolyFT_TPage(v0)
	mfc2	t3, C2_RGB
	lui	a0, 0x1f80
	addiu	t8, a2, -1
	sll	t6, t6, 16
	sll	t7, t7, 16
CutQuadFlatTextureRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t4, GXY(a0)
	lhu	t5, GUV(a0)
	lw	t1, GROWSIZE+GXY(a0)
	lhu	t2, GROWSIZE+GUV(a0)
	addiu	t9, a2, -1
	and	s5, t1, t4
	and	s5, s5, s6
	jal	FTinner
	nop
	ori	a0, a0, 0x7f
	addiu	a0, a0, 1
	bnez	t8, CutQuadFlatTextureRow
	addiu	t8, t8, -1
	j	SubdivisionDone
	nop

/*
 * Emit a row of textured parts with a color for each corner.
 */
GTinner:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	or	t2, t2, t6
	or	t5, t5, t7
	sw	t0, rgb0_gt4(v0)
	sw	t1, xy0_gt4(v0)
	sw	t2, uv0_gt4(v0)
	sw	t3, rgb1_gt4(v0)
	sw	t4, xy1_gt4(v0)
	sw	t5, uv1_gt4(v0)
	lw	t3, GSIZE+GRGB(a0)
	lw	t4, GSIZE+GXY(a0)
	lhu	t5, GSIZE+GUV(a0)
	lw	t0, GROWSIZE+GSIZE+GRGB(a0)
	lw	t1, GROWSIZE+GSIZE+GXY(a0)
	lhu	t2, GROWSIZE+GSIZE+GUV(a0)
	addiu	a0, a0, 16
	and	s0, t1, t4
	and	s5, s5, s0
	bnez	s5, GouraudPartNext
	and	s5, s0, s6
	sw	t0, rgb2_gt4(v0)
	sw	t1, xy2_gt4(v0)
	sw	t2, uv2_gt4(v0)
	sw	t3, rgb3_gt4(v0)
	sw	t4, xy3_gt4(v0)
	sw	t5, uv3_gt4(v0)
	lui	s7, 0x1f80
	lw	s1, SCRATCH_FACEFLAGS(s7)
	lw	s4, SCRATCH_DEPTH(s7)
	andi	s3, s1, FACEFLAGS_STRIPDEPTH
	beqz	s3, GouraudPartDepth
	sub	s3, a0, s7
	lui	s4, %hi(ZScratch)
	addiu	s4, s4, %lo(ZScratch)
	addu	s3, s3, s4
	lw	s4, -GSIZE(s3)
	lw	s2, 0(s3)
	nop
	subu	a1, s4, s2
	bgez	a1, GouraudPartMax3
	lw	a1, GROWSIZE(s3)
	move	s4, s2
GouraudPartMax3:
	nop
	subu	s2, s4, a1
	bgez	s2, GouraudPartMax4
	lw	s2, GROWSIZE-GSIZE(s3)
	move	s4, a1
GouraudPartMax4:
	nop
	subu	a1, s4, s2
	bgez	a1, GouraudPartDepth
	nop
	move	s4, s2
GouraudPartDepth:
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH|FACEFLAGS_PRIORITYPUSH2
	beqz	s3, GouraudPartClamp
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH
	bnez	s3, GouraudPartPushback
	lh	s0, SCRATCH_OTPUSHBACK(s7)
	lh	s0, SCRATCH_OTPUSHBACK2(s7)
GouraudPartPushback:
	nop
	addu	s4, s4, s0
	bgez	s4, GouraudPartClamp
	nop
	move	s4, zero
GouraudPartClamp:
	sltiu	s0, s4, 16384
	bnez	s0, GouraudPartLink
	andi	s0, s4, 0xfffc
	li	s0, 16380
GouraudPartLink:
	lw	a1, SCRATCH_ORDERINGTABLE(s7)
	lui	s2, len_gt4<<8
	add	s4, s0, a1
	andi	s3, s1, FACEFLAGS_TILED
	beqz	s3, GouraudPartPlain
	lw	s3, 0(s4)
	lui	s1, 0x300
	addu	s2, s2, s1
	lw	s1, SCRATCH_FACE(s7)
	or	s3, s3, s2
	lw	s1, FACE_TEXWIN(s1)
	sw	s3, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	s2, v0, s2
	sw	s2, 0(s4)
	lui	s4, 0x200
	or	v0, v0, s4
	lui	s3, 0xe200
	sw	zero, -12(s2)
	sw	s3, -8(s2)
	sw	zero, -4(s2)
	sw	v0, 0(s2)
	sw	s1, 4(s2)
	sw	zero, 8(s2)
	j	GouraudPartLinked
	addiu	v0, s2, 12
GouraudPartPlain:
	lw	s0, 0(s4)
	sw	v0, 0(s4)
	or	s0, s0, s2
	sw	s0, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	v0, v0, s2
GouraudPartLinked:
	li	s4, size_gt4
GouraudPartNext:
	bnez	t9, GTinner
	addiu	t9, t9, -1
	jr	ra
	nop

/*
 * Cut a textured triangle with a color for each corner.
 */
SubdivideGT3:
	jal	SubdivSetup
	lui	t0, 0x1f80
	lui	s6, 0xc000
	addiu	t7, v0, 0
	addiu	t8, v0, 2*PolyGT_Corner
	addiu	t9, v0, PolyGT_Corner
	jal	GetUpper
	nop
	lw	t0, xy0_gt3(v0)
	lw	t1, xy1_gt3(v0)
	jal	ExpandTri
	lw	t2, xy2_gt3(v0)
	lh	t6, PolyGT_Clut(v0)
	lh	t7, PolyGT_TPage(v0)
	lui	a0, 0x1f80
	addiu	t8, a2, -1
	sll	t6, t6, 16
	sll	t7, t7, 16
CutTriangleGouraudTextureRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t3, GRGB(a0)
	lw	t4, GXY(a0)
	lhu	t5, GUV(a0)
	lw	t0, GROWSIZE+GRGB(a0)
	lw	t1, GROWSIZE+GXY(a0)
	lhu	t2, GROWSIZE+GUV(a0)
	subu	t9, a2, t8
	addiu	t9, t9, -2
	and	s5, t1, t4
	and	s5, s5, s6
	bgezal	t9, GTinner
	nop
	lui	t9, code_quad<<8	/* the last part is a triangle */
	xor	t0, t0, t9
	or	t2, t2, t6
	or	t5, t5, t7
	sw	t0, rgb0_gt3(v0)
	sw	t1, xy0_gt3(v0)
	sw	t2, uv0_gt3(v0)
	sw	t3, rgb1_gt3(v0)
	sw	t4, xy1_gt3(v0)
	sw	t5, uv1_gt3(v0)
	lw	t3, GROWSIZE+GSIZE+GRGB(a0)
	lw	t4, GROWSIZE+GSIZE+GXY(a0)
	lhu	t5, GROWSIZE+GSIZE+GUV(a0)
	and	s5, s5, t4
	bnez	s5, CutTriangleGouraudTextureNext
	nop
	sw	t3, rgb2_gt3(v0)
	sw	t4, xy2_gt3(v0)
	sw	t5, uv2_gt3(v0)
	lui	s7, 0x1f80
	lw	s1, SCRATCH_FACEFLAGS(s7)
	lw	s4, SCRATCH_DEPTH(s7)
	andi	s3, s1, FACEFLAGS_STRIPDEPTH
	beqz	s3, GouraudEndDepth
	sub	s3, a0, s7
	lui	s4, %hi(ZScratch)
	addiu	s4, s4, %lo(ZScratch)
	addu	s3, s3, s4
	lw	s4, 0(s3)
	lw	s2, GROWSIZE(s3)
	nop
	subu	a1, s4, s2
	bgez	a1, GouraudEndMax3
	lw	a1, GROWSIZE+GSIZE(s3)
	move	s4, s2
GouraudEndMax3:
	nop
	subu	s2, s4, a1
	bgez	s2, GouraudEndMax4
	lw	s2, GROWSIZE-GSIZE(s3)
	move	s4, a1
GouraudEndMax4:
	nop
GouraudEndDepth:
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH|FACEFLAGS_PRIORITYPUSH2
	beqz	s3, GouraudEndClamp
	andi	s3, s1, FACEFLAGS_PRIORITYPUSH
	bnez	s3, GouraudEndPushback
	lh	s0, SCRATCH_OTPUSHBACK(s7)
	lh	s0, SCRATCH_OTPUSHBACK2(s7)
GouraudEndPushback:
	nop
	addu	s4, s4, s0
	bgez	s4, GouraudEndClamp
	nop
	move	s4, zero
GouraudEndClamp:
	sltiu	s0, s4, 16384
	bnez	s0, GouraudEndLink
	andi	s0, s4, 0xfffc
	li	s0, 16380
GouraudEndLink:
	lw	a1, SCRATCH_ORDERINGTABLE(s7)
	lui	s2, len_gt3<<8
	add	s4, s0, a1
	andi	s3, s1, FACEFLAGS_TILED
	beqz	s3, GouraudEndPlain
	lw	s3, 0(s4)
	lui	s1, 0x300
	addu	s2, s2, s1
	lw	s1, SCRATCH_FACE(s7)
	or	s3, s3, s2
	lw	s1, FACE_TEXWIN(s1)
	sw	s3, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	s2, v0, s2
	sw	s2, 0(s4)
	lui	s4, 0x200
	or	v0, v0, s4
	lui	s3, 0xe200
	sw	zero, -12(s2)
	sw	s3, -8(s2)
	sw	zero, -4(s2)
	sw	v0, 0(s2)
	sw	s1, 4(s2)
	sw	zero, 8(s2)
	j	GouraudEndLinked
	addiu	v0, s2, 12
GouraudEndPlain:
	lw	s0, 0(s4)
	sw	v0, 0(s4)
	or	s0, s0, s2
	sw	s0, 0(v0)
	srl	s2, s2, 22
	addiu	s2, s2, 4
	addu	v0, v0, s2
GouraudEndLinked:
	li	s4, size_gt3
CutTriangleGouraudTextureNext:
	ori	a0, a0, 0x7f
	addiu	a0, a0, 1
	bnez	t8, CutTriangleGouraudTextureRow
	addiu	t8, t8, -1
	j	SubdivisionDone
	nop

/*
 * Cut a textured quad with a color for each corner.
 */
SubdivideGT4:
	jal	SubdivSetup
	lui	t0, 0x1f80
	lui	s6, 0xc000
	addiu	t7, v0, 0
	addiu	t8, v0, 2*PolyGT_Corner
	addiu	t9, v0, PolyGT_Corner
	jal	GetUpper
	nop
	addiu	t7, v0, 3*PolyGT_Corner
	addiu	t8, v0, 2*PolyGT_Corner
	addiu	t9, v0, PolyGT_Corner
	jal	GetLower
	nop
	lw	t0, xy0_gt4(v0)
	lw	t1, xy1_gt4(v0)
	lw	t2, xy2_gt4(v0)
	jal	ExpandQuad
	lw	t3, xy3_gt4(v0)
	lh	t6, PolyGT_Clut(v0)
	lh	t7, PolyGT_TPage(v0)
	lui	a0, 0x1f80
	addiu	t8, a2, -1
	sll	t6, t6, 16
	sll	t7, t7, 16
CutQuadGouraudTextureRow:
	sltu	s0, v0, AT
	beqz	s0, SubdivisionDone
	lw	t3, GRGB(a0)
	lw	t4, GXY(a0)
	lhu	t5, GUV(a0)
	lw	t0, GROWSIZE+GRGB(a0)
	lw	t1, GROWSIZE+GXY(a0)
	lhu	t2, GROWSIZE+GUV(a0)
	addiu	t9, a2, -1
	and	s5, t1, t4
	and	s5, s5, s6
	jal	GTinner
	nop
	ori	a0, a0, 0x7f
	addiu	a0, a0, 1
	bnez	t8, CutQuadGouraudTextureRow
	addiu	t8, t8, -1

/*
 * The face is cut. Restore the registers and go on.
 */
SubdivisionDone:
	mtc2	zero, C2_RGB
	move	t2, s4
	lui	t0, 0x1f80
	lw	a0, SCRATCH_FACE(t0)
	lw	a1, SCRATCH_ORDERINGTABLE(t0)
	lw	a2, SCRATCH_SAVEDA2(t0)
	lw	a3, SCRATCH_FACECOUNT(t0)
	lw	t3, SCRATCH_PACKET(t0)
	lw	s7, SCRATCH_SAVEDS7(t0)
	lw	t6, SCRATCH_DEPTH(t0)
	lw	t8, SCRATCH_FACEFLAGS(t0)
	lw	s6, SCRATCH_SAVEDS6(t0)
	lw	s5, SCRATCH_SAVEDS5(t0)
	beq	v0, t3, FaceFinished
	lw	s4, SCRATCH_SAVEDS4(t0)
	j	FaceFinished
	nop

/*
 * Faces cut at the surface of the water, waiting to be processed.
 */
ClippedFaceBuffer:
	.space	2048

/*
 * Cut a face at the surface of the water. Corners with bit 7 set in their
 * outcodes are in the water, or above it while the reflection of a model is
 * drawn. The part that is left has three to five corners and is written to
 * ClippedFaceBuffer as triangles and quads.
 *
 *     a2  new face       s6  next free vertex       t4-t7  corner is in the water
 */
WaterClip:
	lw	s6, SCRATCH_FREEVERTEX(s7)
	lw	a2, SCRATCH_CLIPPEDFACE(s7)
	lui	t7, 0x80
	and	t4, t0, t7
	and	t5, t1, t7
	and	t6, t2, t7
	andi	t9, t8, FACEFLAGS_TRIANGLE
	beqz	t9, CutQuadAtWater
	nop
	bnez	t4, CutTriangleCorner0
	nop
	bnez	t5, CutTriangleCorner1
	nop
	jal	ClipEdge20	/* only the third corner is in the water */
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge12
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s0
	j	MakeClippedQuad
	move	t1, s1
CutTriangleCorner1:
	bnez	t6, CutKeepCorner0
	nop
	jal	ClipEdge12	/* only the second */
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge01
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s2
	j	MakeClippedQuad
	move	t1, s0
CutTriangleCorner0:
	bnez	t5, CutTriangleKeep2
	nop
	bnez	t6, CutTriangleKeep1
	nop
	jal	ClipEdge01	/* only the first */
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge20
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s1
	j	MakeClippedQuad
	move	t1, s2
CutTriangleKeep1:
	jal	ClipEdge12
	nop
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge01
	nop
	j	MakeClippedTri
	move	t0, s1
CutTriangleKeep2:
	jal	ClipEdge20
	nop
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge12
	nop
	j	MakeClippedTri
	move	t0, s2
CutQuadAtWater:
	and	t7, t3, t7
	bnez	t4, CutQuadCorner0
	nop
	bnez	t5, CutQuadCorner1
	nop
	bnez	t6, CutQuadCorner2
	nop
	addu	t0, s0, v1		/* only the last corner: a triangle and a quad remain */
	lhu	t1, Vertex_Outcode(t0)
	nop
	andi	t1, t1, 0xff7f		/* it is out of the water already, so nothing changes */
	ori	t1, t1, 0x8000
	sh	t1, Vertex_Outcode(t0)
	jal	CopyTri
	nop
	srl	s0, s0, 3
	srl	s1, s1, 3
	srl	s2, s2, 3
	sb	s2, FACE_VERTEXNUMS(a2)
	sb	s0, FACE_VERTEXNUMS+1(a2)
	sb	s1, FACE_VERTEXNUMS+2(a2)
	sb	s1, FACE_VERTEXNUMS+3(a2)
	sll	s0, s0, 3
	sll	s1, s1, 3
	sll	s2, s2, 3
	lhu	t0, FACE_UV23(a0)
	lhu	t1, FACE_TEXTURE(a0)
	lhu	t2, FACE_UV01(a0)
	sh	t0, FACE_TEXTURE(a2)
	sh	t1, FACE_UV01(a2)
	sh	t2, FACE_UV23(a2)
	srl	t0, t8, 16
	addu	a2, a2, t0
	jal	ClipEdge32
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge13
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s2
	j	MakeClippedQuad
	move	t1, s1
CutQuadCorner2:
	bnez	t7, CutQuadCorners23
	nop
	addu	t0, s1, v1		/* only the third */
	lhu	t1, Vertex_Outcode(t0)
	nop
	andi	t1, t1, 0xff7f
	ori	t1, t1, 0x8000
	sh	t1, Vertex_Outcode(t0)
	jal	CopyTri
	nop
	srl	s0, s0, 3
	srl	s1, s1, 3
	srl	s3, s3, 3
	sb	s0, FACE_VERTEXNUMS(a2)
	sb	s1, FACE_VERTEXNUMS+1(a2)
	sb	s3, FACE_VERTEXNUMS+2(a2)
	sb	s3, FACE_VERTEXNUMS+3(a2)
	sll	s0, s0, 3
	sll	s1, s1, 3
	sll	s3, s3, 3
	lhu	t0, FACE_TEXTURE(a0)
	lhu	t1, FACE_UV01(a0)
	lhu	t2, Face_UV3(a0)
	sh	t0, FACE_TEXTURE(a2)
	sh	t1, FACE_UV01(a2)
	sh	t2, FACE_UV23(a2)
	srl	t0, t8, 16
	addu	a2, a2, t0
	jal	ClipEdge20
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge32
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s0
	j	MakeClippedQuad
	move	t1, s3
CutQuadCorners23:
	jal	ClipEdge20
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge13
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s0
	j	MakeClippedQuad
	move	t1, s1
CutQuadCorner1:
	bnez	t6, CutKeepCorner0
	nop
	bnez	t7, CutQuadCorners13
	nop
	addu	t0, s2, v1		/* only the second */
	lhu	t1, Vertex_Outcode(t0)
	nop
	andi	t1, t1, 0xff7f
	ori	t1, t1, 0x8000
	sh	t1, Vertex_Outcode(t0)
	jal	CopyTri
	nop
	srl	s0, s0, 3
	srl	s2, s2, 3
	srl	s3, s3, 3
	sb	s3, FACE_VERTEXNUMS(a2)
	sb	s2, FACE_VERTEXNUMS+1(a2)
	sb	s0, FACE_VERTEXNUMS+2(a2)
	sb	s0, FACE_VERTEXNUMS+3(a2)
	sll	s0, s0, 3
	sll	s2, s2, 3
	sll	s3, s3, 3
	lhu	t0, Face_UV3(a0)
	lhu	t1, FACE_UV23(a0)
	lhu	t2, FACE_TEXTURE(a0)
	sh	t0, FACE_TEXTURE(a2)
	sh	t1, FACE_UV01(a2)
	sh	t2, FACE_UV23(a2)
	srl	t0, t8, 16
	addu	a2, a2, t0
	jal	ClipEdge13
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge01
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s3
	j	MakeClippedQuad
	move	t1, s0
CutQuadCorners13:
	jal	ClipEdge32
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge01
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s2
	j	MakeClippedQuad
	move	t1, s0
CutKeepCorner0:
	jal	ClipEdge01
	nop
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge20
	nop
	j	MakeClippedTri
	move	t0, s0
CutQuadCorner0:
	bnez	t5, CutQuadCorners01
	nop
	bnez	t6, CutQuadCorner02
	nop
	addu	t0, s3, v1		/* only the first */
	lhu	t1, Vertex_Outcode(t0)
	nop
	andi	t1, t1, 0xff7f
	ori	t1, t1, 0x8000
	sh	t1, Vertex_Outcode(t0)
	jal	CopyTri
	nop
	srl	s1, s1, 3
	srl	s2, s2, 3
	srl	s3, s3, 3
	sb	s1, FACE_VERTEXNUMS(a2)
	sb	s3, FACE_VERTEXNUMS+1(a2)
	sb	s2, FACE_VERTEXNUMS+2(a2)
	sb	s2, FACE_VERTEXNUMS+3(a2)
	sll	s1, s1, 3
	sll	s2, s2, 3
	sll	s3, s3, 3
	lhu	t0, FACE_UV01(a0)
	lhu	t1, Face_UV3(a0)
	lhu	t2, FACE_UV23(a0)
	sh	t0, FACE_TEXTURE(a2)
	sh	t1, FACE_UV01(a2)
	sh	t2, FACE_UV23(a2)
	srl	t0, t8, 16
	addu	a2, a2, t0
	jal	ClipEdge01
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge20
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s1
	j	MakeClippedQuad
	move	t1, s2
CutQuadCorner02:
	bnez	t7, CutQuadKeep1
	nop
	jal	ClipEdge01
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge32
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s1
	j	MakeClippedQuad
	move	t1, s3
CutQuadKeep1:
	jal	ClipEdge13
	nop
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge01
	nop
	j	MakeClippedTri
	move	t0, s1
CutQuadCorners01:
	bnez	t6, CutQuadKeep3
	nop
	bnez	t7, CutQuadKeep2
	nop
	jal	ClipEdge13
	nop
	srl	t7, t7, 16
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge20
	nop
	sh	t7, FACE_UV01(a2)
	move	t0, s3
	j	MakeClippedQuad
	move	t1, s2
CutQuadKeep2:
	jal	ClipEdge20
	nop
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge32
	nop
	j	MakeClippedTri
	move	t0, s2
CutQuadKeep3:
	jal	ClipEdge32
	nop
	sh	t7, FACE_TEXTURE(a2)
	jal	ClipEdge13
	nop
	j	MakeClippedTri
	move	t0, s3

/*
 * The next five routines find where an edge of the face goes through the
 * surface. The result is a new vertex at s6 and its texture coordinates in the
 * GTE's color queue.
 */

/** Cut the edge between corners 0 and 1. */
ClipEdge01:
	move	t0, s0
	move	t1, s1
	lhu	t2, FACE_TEXTURE(a0)
	lhu	t3, FACE_UV01(a0)
	j	ClipEdge
	nop

/** Cut the edge between corners 1 and 2. */
ClipEdge12:
	move	t0, s1
	move	t1, s2
	lhu	t2, FACE_UV01(a0)
	lhu	t3, FACE_UV23(a0)
	j	ClipEdge
	nop

/** Cut the edge between corners 2 and 0. */
ClipEdge20:
	move	t0, s2
	move	t1, s0
	lhu	t2, FACE_UV23(a0)
	lhu	t3, FACE_TEXTURE(a0)
	j	ClipEdge
	nop

/** Cut the edge between corners 1 and 3. */
ClipEdge13:
	move	t0, s1
	move	t1, s3
	lhu	t2, FACE_UV01(a0)
	lhu	t3, Face_UV3(a0)
	j	ClipEdge
	nop

/** Cut the edge between corners 3 and 2. */
ClipEdge32:
	move	t0, s3
	move	t1, s2
	lhu	t2, Face_UV3(a0)
	lhu	t3, FACE_UV23(a0)
	j	ClipEdge
	nop

/*
 * Cut the edge from vertex t0 with the coordinates t2 to vertex t1 with t3.
 */
ClipEdge:
	sll	t7, t3, 16
	or	t7, t7, t2
	addu	t2, t0, v1
	lw	t0, Vertex_RotatedXY(t2)
	lh	t2, Vertex_Z(t2)
	ctc2	t0, C2_R11R12
	ctc2	t2, C2_R13R21
	addu	t3, t1, v1
	lw	t1, Vertex_RotatedXY(t3)
	lh	t3, Vertex_Z(t3)
	ctc2	t1, C2_R31R32
	ctc2	t3, C2_R33
	lui	t9, %hi(WaterNormal)	/* heights of both ends */
	addiu	t9, t9, %lo(WaterNormal)
	lwc2	C2_VXY0, 0(t9)
	lwc2	C2_VZ0, 4(t9)
	nop
	nop
	MVMVA(1, 0, 0, 3, 0)
	lh	t6, 6(t9)
	mfc2	t4, C2_MAC1
	mfc2	t5, C2_MAC3
	negu	t6, t6
	subu	t6, t6, t4
	subu	t5, t5, t4
	sll	t6, t6, 12		/* fraction from the first corner to the surface */
	div	t6, t5
	sra	t4, t0, 16
	sll	t0, t0, 16
	sra	t0, t0, 16
	mtc2	t0, C2_MAC1
	mtc2	t4, C2_MAC2
	mtc2	t2, C2_MAC3
	sra	t5, t1, 16
	sll	t1, t1, 16
	sra	t1, t1, 16
	subu	t1, t1, t0
	subu	t5, t5, t4
	subu	t3, t3, t2
	mtc2	t1, C2_IR1
	mtc2	t5, C2_IR2
	mtc2	t3, C2_IR3
	li	t9, 4096		/* the point is in camera space already */
	ctc2	t9, C2_R11R12
	ctc2	zero, C2_R13R21
	ctc2	t9, C2_R22R23
	ctc2	zero, C2_R31R32
	ctc2	t9, C2_R33
	ctc2	zero, C2_TRX
	ctc2	zero, C2_TRY
	ctc2	zero, C2_TRZ
	mflo	t9
	mtc2	t9, C2_IR0
	nop
	nop
	GPL(1)				/* point on the edge */
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	mfc2	t3, C2_MAC3
	andi	t1, t1, 0xffff
	sll	t2, t2, 16
	or	t1, t1, t2
	mtc2	t1, C2_VXY0
	mtc2	t3, C2_VZ0
	nop
	nop
	RTPS
	sw	t1, Vertex_RotatedXY(s6)
	lui	t0, 0xff00		/* outcode: inside of everything */
	andi	t3, t3, 0xffff
	or	t3, t3, t0
	sw	t3, Vertex_Z(s6)
	swc2	C2_SXY2, Vertex_XY(s6)
	addiu	s6, s6, 8

/*
 * Mix the texture coordinates of the ends in the same way.
 */
	sll	t0, t7, 4
	andi	t0, t0, 0xff0
	srl	t1, t7, 4
	andi	t1, t1, 0xff0
	mtc2	t0, C2_MAC1
	mtc2	t1, C2_MAC2
	srl	t2, t7, 12
	andi	t2, t2, 0xff0
	srl	t3, t7, 20
	andi	t3, t3, 0xff0
	subu	t2, t2, t0
	subu	t3, t3, t1
	mtc2	t2, C2_IR1
	mtc2	t3, C2_IR2
	mtc2	t9, C2_IR0
	nop
	nop
	GPL(1)
	jr	ra
	nop

/**
 * Finish a triangle with the old corner t0 and the last two new vertices.
 */
MakeClippedTri:
	lui	t9, %hi(ProjectedVertices)
	lw	t9, %lo(ProjectedVertices)(t9)
	srl	t0, t0, 3
	sb	t0, FACE_VERTEXNUMS(a2)
	subu	t9, s6, t9
	addiu	t9, t9, -16
	srl	t9, t9, 3
	sb	t9, FACE_VERTEXNUMS+1(a2)
	addiu	t9, t9, 1
	sb	t9, FACE_VERTEXNUMS+2(a2)
	sb	t9, FACE_VERTEXNUMS+3(a2)
	mfc2	t1, C2_RGB0
	mfc2	t2, C2_RGB2
	sh	t1, FACE_UV01(a2)
	sh	t2, FACE_UV23(a2)
	lw	t0, FACE_FLAGS(a0)
	lw	t1, FACE_COLOUR(a0)
	lw	t2, FACE_NORMAL(a0)
	lh	t3, Face_Clut(a0)
	lh	t4, Face_TPage(a0)
	lw	t5, FACE_TEXWIN(a0)
	ori	t0, t0, FACEFLAGS_TRIANGLE
	sw	t0, FACE_FLAGS(a2)
	sw	t1, FACE_COLOUR(a2)
	sw	t2, FACE_NORMAL(a2)
	sh	t3, Face_Clut(a2)
	sh	t4, Face_TPage(a2)
	sw	t5, FACE_TEXWIN(a2)
	j	Countit
	nop

/**
 * Start an extra triangle: copy all of the face but its corners.
 */
CopyTri:
	lw	t0, FACE_FLAGS(a0)
	lw	t1, FACE_COLOUR(a0)
	lw	t2, FACE_NORMAL(a0)
	lh	t3, Face_Clut(a0)
	lh	t4, Face_TPage(a0)
	lw	t5, FACE_TEXWIN(a0)
	ori	t0, t0, FACEFLAGS_TRIANGLE
	sw	t0, FACE_FLAGS(a2)
	sw	t1, FACE_COLOUR(a2)
	sw	t2, FACE_NORMAL(a2)
	sh	t3, Face_Clut(a2)
	sh	t4, Face_TPage(a2)
	sw	t5, FACE_TEXWIN(a2)
	lhu	t9, SCRATCH_CLIPCOUNT(s7)
	nop
	addiu	t9, t9, 1
	sh	t9, SCRATCH_CLIPCOUNT(s7)
	jr	ra
	nop

/**
 * Finish a quad with the old corners t0 and t1 and the last two new vertices.
 */
MakeClippedQuad:
	lui	t9, %hi(ProjectedVertices)
	lw	t9, %lo(ProjectedVertices)(t9)
	srl	t0, t0, 3
	srl	t1, t1, 3
	sb	t0, FACE_VERTEXNUMS(a2)
	sb	t1, FACE_VERTEXNUMS+1(a2)
	subu	t9, s6, t9
	addiu	t9, t9, -16
	srl	t9, t9, 3
	sb	t9, FACE_VERTEXNUMS+2(a2)
	addiu	t9, t9, 1
	sb	t9, FACE_VERTEXNUMS+3(a2)
	mfc2	t1, C2_RGB0
	mfc2	t2, C2_RGB2
	sh	t1, FACE_UV23(a2)
	sh	t2, Face_UV3(a2)
	lw	t0, FACE_FLAGS(a0)
	lw	t1, FACE_COLOUR(a0)
	lw	t2, FACE_NORMAL(a0)
	lh	t3, Face_Clut(a0)
	lh	t4, Face_TPage(a0)
	lw	t5, FACE_TEXWIN(a0)
	li	t9, FACEFLAGS_TRIANGLE
	nor	t9, t9, zero
	and	t0, t0, t9
	sw	t0, FACE_FLAGS(a2)
	sw	t1, FACE_COLOUR(a2)
	sw	t2, FACE_NORMAL(a2)
	sh	t3, Face_Clut(a2)
	sh	t4, Face_TPage(a2)
	sw	t5, FACE_TEXWIN(a2)
Countit:
	lhu	t9, SCRATCH_CLIPCOUNT(s7)
	nop
	addiu	t9, t9, 1
	sh	t9, SCRATCH_CLIPCOUNT(s7)
Clipped:
	srl	t0, t8, 16
	addu	a2, a2, t0
	sw	s6, SCRATCH_FREEVERTEX(s7)
	sw	a2, SCRATCH_CLIPPEDFACE(s7)
	j	FaceFinished
	nop

/**
 * Uint32 M3dAsm_TransformAndOutcodeVerticesFast(
 *     SVECTOR *pIn, Sint32 NumVerts, VECTOR *pPosnRelCam)
 *
 * Transform the vertices of an item that is far away and not turned. The
 * results are those of M3dAsm_TransformAndOutcodeSuperVerticesFast. X and Y are
 * added in one register each, and the half that belongs to the sum is kept.
 */
	.globl	M3dAsm_TransformAndOutcodeVerticesFast__FP7SVECTORiP6VECTOR
M3dAsm_TransformAndOutcodeVerticesFast__FP7SVECTORiP6VECTOR:
	lw	t6, 0(a2)
	lw	t7, 4(a2)
	andi	t6, t6, 0xffff
	sll	t7, t7, 16
	lw	t8, 8(a2)
	ctc2	zero, C2_TRX
	ctc2	zero, C2_TRY
	ctc2	zero, C2_TRZ
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	addu	t2, t0, t6
	addu	t3, t0, t7		/* t2 has the X of the sum, t3 the Y */
	xor	t0, t2, t3
	andi	t0, t0, 0xffff
	xor	t0, t0, t3
	addu	t1, t1, t8
	mtc2	t0, C2_VXY0
	mtc2	t1, C2_VZ0
	beqz	a1, FastVerticesReturn
	li	v0, -1
	RTPS
	lui	t4, %hi(pCurrentViewport)
	lw	t4, %lo(pCurrentViewport)(t4)
	addiu	a0, a0, 8
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	addu	t2, t0, t6
	addu	t3, t0, t7
	xor	t0, t2, t3
	andi	t0, t0, 0xffff
	xor	t0, t0, t3
	addu	t1, t1, t8
	lui	v1, 0x1f80
	lh	a2, Viewport_Yon(t4)
	lw	t4, Viewport_RightBottom(t4)
	lui	t5, 0xbfff
	ori	t5, t5, 0xbfff		/* all but the bits for right and below */
	lui	a3, 0x7fff
	ori	a3, a3, 0x7fff
	lui	t2, 0x8000
	addu	a2, a2, t2
FastVertex:
	mfc2	t2, C2_SXY2
	mfc2	t3, C2_IR3
	mtc2	t0, C2_VXY0
	mtc2	t1, C2_VZ0
	addiu	a0, a0, 8
	addiu	a1, a1, -1
	RTPS
	lw	t0, 0(a0)
	subu	t9, t2, t4
	nor	t9, t9, t5
	and	t2, t2, t5
	or	t2, t2, t9
	subu	t9, t3, a2
	nor	t9, t9, a3
	and	t2, t2, a3
	or	t2, t2, t9
	sw	t2, Vertex_XY(v1)
	sh	t3, FastVertex_Z(v1)
	lw	t1, 4(a0)
	and	v0, v0, t2
	addu	t2, t0, t6
	addu	t3, t0, t7
	xor	t0, t2, t3
	andi	t0, t0, 0xffff
	xor	t0, t0, t3
	addu	t1, t1, t8
	bnez	a1, FastVertex
	addiu	v1, v1, 8
FastVerticesReturn:
	jr	ra
	nop

/**
 * void M3dAsm_ProcessPolysFast(Uint32 *pFace, SVECTOR *Normals, Sint32 NumFaces)
 *
 * As M3dAsm_ProcessPolys, for a model that is far away and whose vertices are
 * in the scratchpad. Faces are not lit and never cut, neither at the water nor
 * because of their size.
 *
 *     a0  face                         t8  its flags and size
 *     a1  ordering table               s0-s3  its corners
 *     a2  color table of the model     t6  depth
 *     a3  faces left                   t5  finished packet
 *     v0  next packet                  s7  scratchpad
 *     AT  end of the packet buffer
 */
	.globl	M3dAsm_ProcessPolysFast__FPUiP7SVECTORi
M3dAsm_ProcessPolysFast__FPUiP7SVECTORi:
	beqz	a2, DoneFast
	addiu	a3, a2, -1
	lui	a1, %hi(CurrentOrderingTable)
	addiu	a1, a1, %lo(CurrentOrderingTable)
	lw	a1, 0(a1)
	addiu	sp, sp, -28
	sw	ra, 0(sp)
	sw	s0, 4(sp)
	sw	s1, 8(sp)
	sw	s2, 12(sp)
	sw	s3, 16(sp)
	sw	s7, 20(sp)
	sw	AT, 24(sp)
	lui	v0, %hi(pPoly)
	lw	v0, %lo(pPoly)(v0)
	lui	a2, %hi(pColourTable)
	lw	a2, %lo(pColourTable)(a2)
	lui	AT, %hi(PolyBufferEnd)	/* room for the largest packet */
	lw	AT, %lo(PolyBufferEnd)(AT)
	lui	s7, 0x1f80
	sll	v0, v0, 8
	srl	v0, v0, 8
	addiu	AT, AT, -100
	lui	t4, 0x6000		/* bits of all sides and of Yon */
	ori	t4, t4, 0xe000
PolyLoopFast:
	lw	s1, FACE_VERTEXNUMS(a0)
	nop
	andi	t0, s1, 0xff
	sll	t0, t0, 3
	addu	t0, t0, s7
	lw	s0, Vertex_XY(t0)
	srl	s1, s1, 8
	andi	t1, s1, 0xff
	sll	t1, t1, 3
	addu	t1, t1, s7
	srl	s1, s1, 8
	andi	t2, s1, 0xff
	sll	t2, t2, 3
	addu	t2, t2, s7
	lw	s2, Vertex_XY(t2)
	srl	s1, s1, 8
	andi	t3, s1, 0xff
	lw	s1, Vertex_XY(t1)
	sll	t3, t3, 3
	addu	t3, t3, s7
	sll	t7, s0, 2		/* push the outcode bits out of the coordinates */
	sll	t8, s1, 2
	mtc2	t7, C2_SXY0
	mtc2	t8, C2_SXY1
	sll	t9, s2, 2
	mtc2	t9, C2_SXY2
	lw	s3, Vertex_XY(t3)
	and	t7, s0, s1		/* outcode bits that all corners have */
	and	t7, t7, s2
	NCLIP
	lw	t8, FACE_FLAGS(a0)
	and	t7, t7, s3
	bgez	t7, RejectFast	/* a corner is beyond Yon */
	and	t7, t7, t4
	bnez	t7, RejectFast	/* all are outside of one side */
	nop
	mfc2	t6, C2_MAC0
	sll	t9, s3, 2
	mtc2	t9, C2_SXYP
	andi	t9, t8, FACEFLAGS_TRANSPARENT|FACEFLAGS_TRANSRATELO
	nop
	NCLIP
	beqz	t9, RejectFast
	nop
	lhu	t9, SCRATCH_REFLECTED(s7)	/* a mirrored view turns the faces around */
	mfc2	t7, C2_MAC0		/* t6, t7: areas of the two triangles */
	bnez	t9, FastMirrored
	nop
	bgtz	t6, FastVisible
	nop
	bgez	t7, RejectFast
	nop
	j	FastVisible
	nop
FastMirrored:
	bltz	t6, FastVisible
	nop
	blez	t7, RejectFast
	nop
FastVisible:
	sltu	t9, v0, AT		/* stop when the packet buffer is full */
	beqz	t9, FullFast
	sw	s0, xy0_f4(v0)		/* first corner goes to the packet */
	lh	t0, FastVertex_Z(t0)	/* largest depth of the corners */
	lh	t1, FastVertex_Z(t1)
	lh	t2, FastVertex_Z(t2)
	lh	t3, FastVertex_Z(t3)
	move	t6, t0
	subu	t9, t6, t1
	bgez	t9, FastMaxDepth2
	nop
	move	t6, t1
FastMaxDepth2:
	subu	t9, t6, t2
	bgez	t9, FastMaxDepth3
	nop
	move	t6, t2
FastMaxDepth3:
	subu	t9, t6, t3
	bgez	t9, FastFade
	nop
	move	t6, t3

/*
 * Fade faces beyond DpqMin, as in FadeFace.
 */
FastFade:
	lw	t1, SCRATCH_FADECOLOUR(s7)
	lh	t7, SCRATCH_DPQMIN(s7)
	lh	t9, SCRATCH_DPQSHIFT(s7)
	subu	t7, t6, t7
	blez	t7, FastSetFadeLevel
	move	t0, zero
	bltz	t1, FastFadeLevel
	nop
	ori	t8, t8, FACEFLAGS_TRANSRATE|FACEFLAGS_TRANSPARENT
	xori	t8, t8, FACEFLAGS_TRANSRATEHI
FastFadeLevel:
	bltz	t9, FastFadeLevelRight
	negu	t0, t9
	j	FastSetFadeLevel
	sllv	t0, t7, t9
FastFadeLevelRight:
	srav	t0, t7, t0
FastSetFadeLevel:
	mtc2	t0, C2_IR0
	sh	t0, SCRATCH_DPQ(s7)

/*
 * Faces with one color. t9 becomes the GPU command and t2 the length of the
 * packet: untextured triangle and quad, then textured triangle and quad.
 */
	andi	t9, t8, FACEFLAGS_VERTEXCOLOURS
	bnez	t9, FastGouraud
	nop
	lwc2	C2_RGB, FACE_COLOUR(a0)
	andi	t9, t8, FACEFLAGS_TEXTURED
	nop
	DPCS
	bnez	t9, FastFlatTexture
	nop
	sw	s1, xy1_f4(v0)
	sw	s2, xy2_f4(v0)
	mfc2	t0, C2_RGB2
	andi	t9, t8, FACEFLAGS_TRIANGLE
	beqz	t9, FastQuadFlat
	nop
	lui	t9, code_f3<<8
	j	LinkFast
	lui	t2, len_f3<<8
FastQuadFlat:
	sw	s3, xy3_f4(v0)
	lui	t9, code_f4<<8
	j	LinkFast
	lui	t2, len_f4<<8
FastFlatTexture:
	lw	t1, FACE_TEXTURE(a0)
	lw	t2, FACE_UV01(a0)
	lw	t3, FACE_UV23(a0)
	sw	s1, xy1_ft4(v0)
	sw	s2, xy2_ft4(v0)
	andi	t9, t8, FACEFLAGS_TRANSRATE	/* blend mode of the texture page */
	sll	t9, t9, 14
	or	t2, t2, t9
	sw	t1, uv0_ft4(v0)
	sw	t2, uv1_ft4(v0)
	sw	t3, uv2_ft4(v0)
	mfc2	t0, C2_RGB2
	andi	t9, t8, FACEFLAGS_TRIANGLE
	beqz	t9, FastQuadFlatTexture
	nop
	lui	t9, code_ft3<<8
	j	LinkFast
	lui	t2, len_ft3<<8
FastQuadFlatTexture:
	sw	s3, xy3_ft4(v0)
	srl	t3, t3, 16
	sw	t3, uv3_ft4(v0)
	lui	t9, code_ft4<<8
	j	LinkFast
	lui	t2, len_ft4<<8

/*
 * Faces with a color for each corner, which are entries of the color table. The
 * first three are faded together and the fourth after them.
 */
FastGouraud:
	lw	t7, FACE_COLOUR(a0)
	nop
	sll	t0, t7, 2
	andi	t0, t0, 0x3fc
	addu	t0, t0, a2
	lw	t1, 0(t0)
	srl	t0, t7, 6
	andi	t0, t0, 0x3fc
	addu	t0, t0, a2
	lw	t2, 0(t0)
	srl	t0, t7, 14
	andi	t0, t0, 0x3fc
	addu	t0, t0, a2
	mtc2	t1, C2_RGB0
	mtc2	t2, C2_RGB1
	lwc2	C2_RGB2, 0(t0)
	andi	t9, t8, FACEFLAGS_TEXTURED
	nop
	DPCT
	bnez	t9, FastGouraudTexture
	nop
	sw	s1, xy1_g4(v0)
	sw	s2, xy2_g4(v0)
	srl	t0, t7, 22
	andi	t0, t0, 0x3fc
	addu	t0, t0, a2
	lwc2	C2_RGB, 0(t0)
	mfc2	t0, C2_RGB0
	swc2	C2_RGB1, rgb1_g4(v0)
	swc2	C2_RGB2, rgb2_g4(v0)
	DPCS
	andi	t9, t8, FACEFLAGS_TRIANGLE
	beqz	t9, FastQuadGouraud
	nop
	lui	t9, code_g3<<8
	j	LinkFast
	lui	t2, len_g3<<8
FastQuadGouraud:
	sw	s3, xy3_g4(v0)
	lui	t9, code_g4<<8
	swc2	C2_RGB2, rgb3_g4(v0)
	j	LinkFast
	lui	t2, len_g4<<8
FastGouraudTexture:
	lw	t1, FACE_TEXTURE(a0)
	lw	t2, FACE_UV01(a0)
	lw	t3, FACE_UV23(a0)
	andi	t9, t8, FACEFLAGS_TRANSRATE
	sll	t9, t9, 14
	or	t2, t2, t9
	sw	s1, xy1_gt4(v0)
	sw	s2, xy2_gt4(v0)
	sw	t1, uv0_gt4(v0)
	sw	t2, uv1_gt4(v0)
	sw	t3, uv2_gt4(v0)
	srl	t0, t7, 22
	andi	t0, t0, 0x3fc
	addu	t0, t0, a2
	lwc2	C2_RGB, 0(t0)
	mfc2	t0, C2_RGB0
	swc2	C2_RGB1, rgb1_gt4(v0)
	swc2	C2_RGB2, rgb2_gt4(v0)
	sll	t0, t0, 8
	srl	t0, t0, 8
	DPCS
	andi	t9, t8, FACEFLAGS_TRIANGLE
	beqz	t9, FastQuadGouraudTexture
	nop
	lui	t9, code_gt3<<8
	j	LinkFast
	lui	t2, len_gt3<<8
FastQuadGouraudTexture:
	sw	s3, xy3_gt4(v0)
	srl	t3, t3, 16
	sw	t3, uv3_gt4(v0)
	lui	t9, code_gt4<<8
	swc2	C2_RGB2, rgb3_gt4(v0)
	j	LinkFast
	lui	t2, len_gt4<<8

/*
 * Finish the packet's first color word: color t0, command t9 and the semi
 * transparent bit. Then find the entry of the ordering table as in Link.
 */
LinkFast:
	or	t0, t0, t9
	andi	t9, t8, FACEFLAGS_TRANSPARENT
	sll	t9, t9, 19
	or	t0, t0, t9
	sw	t0, rgb0_f4(v0)
	andi	t9, t8, FACEFLAGS_PRIORITYPUSH|FACEFLAGS_PRIORITYPUSH2
	beqz	t9, FastClampDepth
	andi	t9, t8, FACEFLAGS_PRIORITYPUSH
	bnez	t9, FastAddPushback
	lh	t1, SCRATCH_OTPUSHBACK(s7)
	lh	t1, SCRATCH_OTPUSHBACK2(s7)
FastAddPushback:
	nop
	addu	t6, t6, t1
	bgez	t6, FastClampDepth
	nop
	move	t6, zero
FastClampDepth:
	move	t5, v0
	sltiu	t1, t6, 16384
	bnez	t1, FastLinkPacket
	andi	t1, t6, 0xfffc
	li	t1, 16380
FastLinkPacket:
	add	t0, t1, a1
	andi	t9, t8, FACEFLAGS_TILED
	bnez	t9, LinktwinFast
	lw	t1, 0(t0)
	sw	v0, 0(t0)
	or	t1, t1, t2
	sw	t1, 0(v0)
	srl	t2, t2, 22
	andi	t9, t8, FACEFLAGS_TRANSPARENT|FACEFLAGS_TEXTURED
	xori	t9, t9, FACEFLAGS_TRANSPARENT
	beqz	t9, LinktpageFast
	addiu	t2, t2, 4
	addu	v0, v0, t2
FadeFast:
	lh	t1, SCRATCH_DPQ(s7)
	lw	t2, SCRATCH_FADECOLOUR(s7)
	beqz	t1, FaceFinishedFast
	nop
	bgezal	t2, AddFadePoly
	nop
RejectFast:
FaceFinishedFast:
	srl	t8, t8, 16		/* size of the face */
	addu	a0, a0, t8
	bnez	a3, PolyLoopFast
	addiu	a3, a3, -1
FullFast:
	lui	t0, %hi(pPoly)
	addiu	t0, t0, %lo(pPoly)
	sw	v0, 0(t0)
	lw	ra, 0(sp)
	lw	s0, 4(sp)
	lw	s1, 8(sp)
	lw	s2, 12(sp)
	lw	s3, 16(sp)
	lw	s7, 20(sp)
	lw	AT, 24(sp)
	addiu	sp, sp, 28
DoneFast:
	jr	ra
	nop

/*
 * Link a face with a texture window, as in Linktwin.
 */
LinktwinFast:
	move	t3, v0
	lui	t9, 0x300
	addu	t2, t2, t9
	lw	t9, FACE_TEXWIN(a0)
	or	t1, t1, t2
	sw	t1, 0(v0)
	srl	t2, t2, 22
	addiu	t2, t2, 4
	addu	v0, v0, t2
	sw	v0, 0(t0)
	lui	t1, 0x200
	or	t3, t3, t1
	lui	t1, 0xe200
	sw	zero, -12(v0)
	sw	t1, -8(v0)
	sw	zero, -4(v0)
	sw	t3, 0(v0)
	sw	t9, 4(v0)
	sw	zero, 8(v0)
	j	FadeFast
	addiu	v0, v0, 12

/*
 * Link an untextured transparent face, as in Linktpage.
 */
LinktpageFast:
	andi	t9, t8, FACEFLAGS_TRANSRATE
	srl	t9, t9, 2
	lui	t1, 0xe100
	or	t9, t9, t1
	ori	t9, t9, 0x200
	addu	t1, v0, t2
	sw	t9, 4(t1)
	lui	t9, 0x100
	or	t9, t9, v0
	sw	t9, 0(t1)
	sw	t1, 0(t0)
	j	FadeFast
	addiu	v0, t1, 8

/**
 * void CompactOTagR(Uint32 *pOT, Sint32 iNumEntries)
 *
 * Take the empty entries out of an ordering table, so that the GPU does not
 * have to read them. t0, t1 and t2 are the three entries read last; the loop is
 * unrolled three times to keep them in place. a2 is the last entry in use.
 */
	.globl	CompactOTagR
CompactOTagR:
	sll	a1, a1, 2
	addu	a0, a0, a1
	lw	t0, -4(a0)
	lw	t1, -8(a0)
	lui	t2, 0xff
	ori	t2, t2, 0xffff
	and	a0, a0, t2
	addiu	a0, a0, -4
	move	a2, a0
	subu	a1, a0, a1
	addiu	a0, a0, -4
CompactEntry0:
	beq	a0, a1, CompactEnd0
	lw	t2, -4(a0)
CompactTest0:
	beq	t0, a0, CompactEntry1
	addiu	a0, a0, -4
	sw	t0, 0(a2)
CompactKeep0:
	beq	a0, a1, CompactReturn
	lw	t0, -4(a0)
	bne	t1, a0, CompactKeep1
	addiu	a0, a0, -4
	addiu	a2, a0, 8
CompactEntry2:
	beq	a0, a1, CompactEnd2
	lw	t1, -4(a0)
	beq	t2, a0, CompactEntry0
	addiu	a0, a0, -4
	sw	t2, 0(a2)
CompactKeep2:
	beq	a0, a1, CompactReturn
	lw	t2, -4(a0)
	bne	t0, a0, CompactKeep0
	addiu	a0, a0, -4
	addiu	a2, a0, 8
CompactEntry1:
	beq	a0, a1, CompactEnd1
	lw	t0, -4(a0)
	beq	t1, a0, CompactEntry2
	addiu	a0, a0, -4
	sw	t1, 0(a2)
CompactKeep1:
	beq	a0, a1, CompactReturn
	lw	t1, -4(a0)
	bne	t2, a0, CompactKeep2
	addiu	a0, a0, -4
	addiu	a2, a0, 8
	bne	a0, a1, CompactTest0
	lw	t2, -4(a0)
CompactEnd0:
	sw	t0, 0(a2)
	jr	ra
	nop
CompactEnd2:
	sw	t2, 0(a2)
	jr	ra
	nop
CompactEnd1:
	sw	t1, 0(a2)
CompactReturn:
	jr	ra
	nop

/**
 * void M3dAsm_TransformTwice(SVector *pV, SMatrix *pM1, MATRIX *pM2)
 *
 * Transform a vector by the matrix of an animation frame and then by that of
 * the model. The result stays in the GTE.
 */
	.globl	M3dAsm_TransformTwice__FP7SVectorP7SMatrixP6MATRIX
M3dAsm_TransformTwice__FP7SVectorP7SMatrixP6MATRIX:
	lwc2	C2_VXY0, 0(a0)
	lwc2	C2_VZ0, 4(a0)
	lw	t0, 0(a1)
	lw	t1, 4(a1)
	lw	t2, 8(a1)
	lw	t3, 12(a1)
	lw	t4, 16(a1)
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	lh	t0, SMatrix_X(a1)
	lh	t1, SMatrix_Y(a1)
	lh	t2, SMatrix_Z(a1)
	ctc2	t0, C2_TRX
	ctc2	t1, C2_TRY
	ctc2	t2, C2_TRZ
	lw	t0, Matrix_X(a2)
	lw	t1, Matrix_Y(a2)
	lw	t2, Matrix_Z(a2)
	ctc2	t0, C2_RBK
	ctc2	t1, C2_GBK
	ctc2	t2, C2_BBK
	nop
	nop
	MVMVA(1, 0, 0, 0, 0)
	lw	t0, 0(a2)
	lw	t1, 4(a2)
	lw	t2, 8(a2)
	lw	t3, 12(a2)
	lw	t4, 16(a2)
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	ctc2	t2, C2_L22L23
	ctc2	t3, C2_L31L32
	ctc2	t4, C2_L33
	nop
	nop
	MVMVA(1, 1, 3, 1, 0)
	jr	ra
	nop

/**
 * void M3dAsm_SetTransVector(Vector *pV)
 *
 * Load a translation with 12 fraction bits into the GTE.
 */
	.globl	M3dAsm_SetTransVector__FP6Vector
M3dAsm_SetTransVector__FP6Vector:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	sra	t0, t0, 12
	sra	t1, t1, 12
	sra	t2, t2, 12
	ctc2	t0, C2_TRX
	ctc2	t1, C2_TRY
	ctc2	t2, C2_TRZ
	jr	ra
	nop

/**
 * void M3dAsm_NewSetRotTransMatrix(SMatrix *pTransform)
 *
 * Load the matrix of an animation frame into the GTE.
 */
	.globl	M3dAsm_NewSetRotTransMatrix__FP7SMatrix
M3dAsm_NewSetRotTransMatrix__FP7SMatrix:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lw	t4, 16(a0)
	lh	t5, SMatrix_X(a0)
	lh	t6, SMatrix_Y(a0)
	lh	t7, SMatrix_Z(a0)
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	ctc2	t5, C2_TRX
	ctc2	t6, C2_TRY
	ctc2	t7, C2_TRZ
	jr	ra
	nop

/**
 * void M3dAsm_SetSuperTransformsDewibbled(
 *     MATRIX *CinvM, MATRIX *LM, SMatrix *A)
 *
 * Combine the transformation of an articulated model with that of one of its
 * parts, and load the results for the part's vertices and its light.
 */
	.globl	M3dAsm_SetSuperTransformsDewibbled__FP6MATRIXT0P7SMatrix
M3dAsm_SetSuperTransformsDewibbled__FP6MATRIXT0P7SMatrix:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lw	t4, 16(a0)
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	lw	t0, Matrix_X(a0)
	lw	t1, Matrix_Y(a0)
	lw	t2, Matrix_Z(a0)
	ctc2	t0, C2_TRX
	ctc2	t1, C2_TRY
	ctc2	t2, C2_TRZ
	lw	t0, 0(a1)
	lw	t1, 4(a1)
	lw	t2, 8(a1)
	lw	t3, 12(a1)
	lw	t4, 16(a1)
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	ctc2	t2, C2_L22L23
	ctc2	t3, C2_L31L32
	ctc2	t4, C2_L33
	lw	t0, 0(a2)
	lw	t1, 4(a2)
	lw	t2, 8(a2)
	lw	t3, 12(a2)
	lw	t4, 16(a2)
	xor	t5, t0, t1		/* columns of the part's matrix */
	andi	t5, t5, 0xffff
	xor	t5, t5, t1
	mtc2	t5, C2_VXY0
	mtc2	t3, C2_VZ0
	srl	t5, t0, 16
	sll	t6, t2, 16
	or	t5, t5, t6
	srl	t3, t3, 16
	mtc2	t5, C2_VXY1
	mtc2	t3, C2_VZ1
	xor	t5, t1, t2
	andi	t5, t5, 0xffff
	xor	t5, t5, t2
	mtc2	t5, C2_VXY2
	mtc2	t4, C2_VZ2
	nop
	nop
	MVMVA(1, 1, 0, 3, 0)		/* light: model times part */
	mfc2	t0, C2_IR1
	mfc2	t1, C2_IR2
	mfc2	t3, C2_IR3
	MVMVA(1, 1, 1, 3, 0)
	mfc2	t2, C2_IR1
	andi	t0, t0, 0xffff
	sll	t2, t2, 16
	or	t0, t0, t2
	mfc2	t2, C2_IR2
	mfc2	t4, C2_IR3
	andi	t3, t3, 0xffff
	sll	t4, t4, 16
	or	t3, t3, t4
	MVMVA(1, 1, 2, 3, 0)
	mfc2	t4, C2_IR1
	sll	t1, t1, 16
	andi	t4, t4, 0xffff
	or	t1, t1, t4
	mfc2	t4, C2_IR2
	andi	t2, t2, 0xffff
	sll	t4, t4, 16
	or	t2, t2, t4
	mfc2	t4, C2_IR3
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	ctc2	t2, C2_L22L23
	ctc2	t3, C2_L31L32
	ctc2	t4, C2_L33
	nop
	nop
	MVMVA(1, 0, 0, 3, 0)		/* rotation: model times part */
	mfc2	t0, C2_IR1
	mfc2	t1, C2_IR2
	mfc2	t3, C2_IR3
	MVMVA(1, 0, 1, 3, 0)
	andi	t0, t0, 0xffff
	sll	t1, t1, 16
	andi	t3, t3, 0xffff
	mfc2	t4, C2_IR1
	mfc2	t2, C2_IR2
	mfc2	t5, C2_IR3
	MVMVA(1, 0, 2, 3, 0)
	sll	t4, t4, 16
	andi	t2, t2, 0xffff
	sll	t5, t5, 16
	or	t0, t0, t4
	or	t3, t3, t5
	mfc2	t5, C2_IR1
	mfc2	t6, C2_IR2
	mfc2	t4, C2_IR3
	andi	t5, t5, 0xffff
	sll	t6, t6, 16
	or	t1, t1, t5
	or	t2, t2, t6
	lh	t5, SMatrix_X(a2)	/* position of the part */
	lh	t6, SMatrix_Y(a2)
	lh	t7, SMatrix_Z(a2)
	andi	t5, t5, 0xffff
	sll	t6, t6, 16
	or	t5, t5, t6
	mtc2	t5, C2_VXY0
	mtc2	t7, C2_VZ0
	nop
	nop
	MVMVA(1, 0, 0, 0, 0)
	mfc2	t5, C2_IR1
	mfc2	t6, C2_IR2
	mfc2	t7, C2_IR3
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	ctc2	t5, C2_TRX
	ctc2	t6, C2_TRY
	ctc2	t7, C2_TRZ
	jr	ra
	nop

/**
 * void M3dAsm_SetSuperTransforms(
 *     MATRIX *CinvM, MATRIX *LM, SMatrix *A)
 *
 * As M3dAsm_SetSuperTransformsDewibbled, with the four fraction bits of the
 * part's position dropped.
 */
	.globl	M3dAsm_SetSuperTransforms__FP6MATRIXT0P7SMatrix
M3dAsm_SetSuperTransforms__FP6MATRIXT0P7SMatrix:
	lw	t0, 0(a0)
	lw	t1, 4(a0)
	lw	t2, 8(a0)
	lw	t3, 12(a0)
	lw	t4, 16(a0)
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	lw	t0, Matrix_X(a0)
	lw	t1, Matrix_Y(a0)
	lw	t2, Matrix_Z(a0)
	ctc2	t0, C2_TRX
	ctc2	t1, C2_TRY
	ctc2	t2, C2_TRZ
	lw	t0, 0(a1)
	lw	t1, 4(a1)
	lw	t2, 8(a1)
	lw	t3, 12(a1)
	lw	t4, 16(a1)
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	ctc2	t2, C2_L22L23
	ctc2	t3, C2_L31L32
	ctc2	t4, C2_L33
	lw	t0, 0(a2)
	lw	t1, 4(a2)
	lw	t2, 8(a2)
	lw	t3, 12(a2)
	lw	t4, 16(a2)
	xor	t5, t0, t1		/* columns of the part's matrix */
	andi	t5, t5, 0xffff
	xor	t5, t5, t1
	mtc2	t5, C2_VXY0
	mtc2	t3, C2_VZ0
	srl	t5, t0, 16
	sll	t6, t2, 16
	or	t5, t5, t6
	srl	t3, t3, 16
	mtc2	t5, C2_VXY1
	mtc2	t3, C2_VZ1
	xor	t5, t1, t2
	andi	t5, t5, 0xffff
	xor	t5, t5, t2
	mtc2	t5, C2_VXY2
	mtc2	t4, C2_VZ2
	nop
	nop
	MVMVA(1, 1, 0, 3, 0)		/* light: model times part */
	mfc2	t0, C2_IR1
	mfc2	t1, C2_IR2
	mfc2	t3, C2_IR3
	MVMVA(1, 1, 1, 3, 0)
	mfc2	t2, C2_IR1
	andi	t0, t0, 0xffff
	sll	t2, t2, 16
	or	t0, t0, t2
	mfc2	t2, C2_IR2
	mfc2	t4, C2_IR3
	andi	t3, t3, 0xffff
	sll	t4, t4, 16
	or	t3, t3, t4
	MVMVA(1, 1, 2, 3, 0)
	mfc2	t4, C2_IR1
	sll	t1, t1, 16
	andi	t4, t4, 0xffff
	or	t1, t1, t4
	mfc2	t4, C2_IR2
	andi	t2, t2, 0xffff
	sll	t4, t4, 16
	or	t2, t2, t4
	mfc2	t4, C2_IR3
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	ctc2	t2, C2_L22L23
	ctc2	t3, C2_L31L32
	ctc2	t4, C2_L33
	nop
	nop
	MVMVA(1, 0, 0, 3, 0)		/* rotation: model times part */
	mfc2	t0, C2_IR1
	mfc2	t1, C2_IR2
	mfc2	t3, C2_IR3
	MVMVA(1, 0, 1, 3, 0)
	andi	t0, t0, 0xffff
	sll	t1, t1, 16
	andi	t3, t3, 0xffff
	mfc2	t4, C2_IR1
	mfc2	t2, C2_IR2
	mfc2	t5, C2_IR3
	MVMVA(1, 0, 2, 3, 0)
	sll	t4, t4, 16
	andi	t2, t2, 0xffff
	sll	t5, t5, 16
	or	t0, t0, t4
	or	t3, t3, t5
	mfc2	t5, C2_IR1
	mfc2	t6, C2_IR2
	mfc2	t4, C2_IR3
	andi	t5, t5, 0xffff
	sll	t6, t6, 16
	or	t1, t1, t5
	or	t2, t2, t6
	lh	t5, SMatrix_X(a2)	/* position of the part */
	lh	t6, SMatrix_Y(a2)
	lh	t7, SMatrix_Z(a2)
	sra	t5, t5, 4
	sra	t6, t6, 4
	sra	t7, t7, 4
	andi	t5, t5, 0xffff
	sll	t6, t6, 16
	or	t5, t5, t6
	mtc2	t5, C2_VXY0
	mtc2	t7, C2_VZ0
	nop
	nop
	MVMVA(1, 0, 0, 0, 0)
	mfc2	t5, C2_IR1
	mfc2	t6, C2_IR2
	mfc2	t7, C2_IR3
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	ctc2	t5, C2_TRX
	ctc2	t6, C2_TRY
	ctc2	t7, C2_TRZ
	jr	ra
	nop

/**
 * Load the ends of a line into s0-s5 without their fraction bits, and put them
 * in order.
 */
GetLineSegment:
	lw	s0, LINEINFO_START_X(a2)
	lw	s1, LINEINFO_START_Y(a2)
	lw	s2, LINEINFO_START_Z(a2)
	sra	s0, s0, 12
	sra	s1, s1, 12
	sra	s2, s2, 12
	lw	s3, LINEINFO_END_X(a2)
	lw	s4, LINEINFO_END_Y(a2)
	lw	s5, LINEINFO_END_Z(a2)
	sra	s3, s3, 12
	sra	s4, s4, 12
	sra	s5, s5, 12
	move	v1, zero

/**
 * Exchange the coordinates of the ends s0-s2 and s3-s5 so that the line runs
 * upward along each axis. Bits 0 to 2 of v1 tell which axes were turned, and
 * the diagonal of the rotation matrix receives the lengths.
 */
SortLineSegmentCoords:
	subu	t0, s3, s0
	bgez	t0, SortEndsY
	nop
	move	s3, s0
	addu	s0, t0, s0
	subu	t0, s3, s0
	xori	v1, v1, 0x1
SortEndsY:
	ctc2	t0, C2_R11R12
	subu	t1, s4, s1
	bgez	t1, SortEndsZ
	nop
	move	s4, s1
	addu	s1, t1, s1
	subu	t1, s4, s1
	xori	v1, v1, 0x2
SortEndsZ:
	ctc2	t1, C2_R22R23
	subu	t2, s5, s2
	bgez	t2, SortEndsDone
	nop
	move	s5, s2
	addu	s2, t2, s2
	subu	t2, s5, s2
	xori	v1, v1, 0x4
SortEndsDone:
	ctc2	t2, C2_R33
	jr	ra
	nop

/**
 * Find the box of model t8 at t3-t5, two units larger on each side and turned
 * as the line has been. t0-t2 return its minima and t3-t5 its maxima.
 */
GetBoundingBox:
	lw	t0, MODEL_BOX_X(t8)
	lw	t1, MODEL_BOX_Y(t8)
	lw	t2, MODEL_BOX_Z(t8)
	sll	t6, t0, 16
	sra	t6, t6, 16
	addu	t6, t6, t3
	sra	t7, t0, 16
	addu	t0, t7, t3
	move	t3, t6
	sll	t6, t1, 16
	sra	t6, t6, 16
	addu	t6, t6, t4
	sra	t7, t1, 16
	addu	t1, t7, t4
	move	t4, t6
	sll	t6, t2, 16
	sra	t6, t6, 16
	addu	t6, t6, t5
	sra	t7, t2, 16
	addu	t2, t7, t5
	move	t5, t6
	addiu	t0, t0, -2
	addiu	t1, t1, -2
	addiu	t2, t2, -2
	addiu	t3, t3, 2
	addiu	t4, t4, 2
	addiu	t5, t5, 2
	andi	t6, v1, 0x1
	beqz	t6, ModelBoxTurnY
	addu	t6, s0, s3
	subu	t7, t6, t0
	subu	t0, t6, t3
	move	t3, t7
ModelBoxTurnY:
	andi	t6, v1, 0x2
	beqz	t6, ModelBoxTurnZ
	addu	t6, s1, s4
	subu	t7, t6, t1
	subu	t1, t6, t4
	move	t4, t7
ModelBoxTurnZ:
	andi	t6, v1, 0x4
	beqz	t6, ModelBoxDone
	addu	t6, s2, s5
	subu	t7, t6, t2
	subu	t2, t6, t5
	move	t5, t7
ModelBoxDone:
	jr	ra
	nop

/**
 * Return in t0 whether the line goes through the box. The box has to overlap
 * that of the line. Then cross products with the line's direction find which
 * of the three near faces the line enters through, and if it hits that face.
 */
LineToBoxTest:
	subu	t6, s3, t0
	bltz	t6, TestBoxMissed
	subu	t6, s4, t1
	bltz	t6, TestBoxMissed
	subu	t6, s5, t2
	bltz	t6, TestBoxMissed
	subu	t3, t3, s0
	bltz	t3, TestBoxMissed
	subu	t4, t4, s1
	bltz	t4, TestBoxMissed
	subu	t5, t5, s2
	bltz	t5, TestBoxMissed
	nop
	mtc2	t3, C2_IR1
	mtc2	t4, C2_IR2
	mtc2	t5, C2_IR3
	nop
	nop
	OP(0)
	subu	t0, t0, s0
	subu	t1, t1, s1
	subu	t2, t2, s2
	mfc2	t6, C2_MAC1
	mfc2	t7, C2_MAC2
	mfc2	t8, C2_MAC3
	bltz	t6, TestBoxFaceZ
	nop
	bltz	t8, TestBoxFaceY
	nop
TestBoxFaceX:
	mtc2	t3, C2_IR1
	mtc2	t1, C2_IR2
	mtc2	t2, C2_IR3
	nop
	nop
	OP(0)
	mfc2	t7, C2_IR2
	mfc2	t8, C2_IR3
	bltz	t7, TestBoxMissed
	nop
	bgtz	t8, TestBoxMissed
	nop
	jr	ra
	li	t0, 1
TestBoxFaceY:
	mtc2	t0, C2_IR1
	mtc2	t4, C2_IR2
	mtc2	t2, C2_IR3
	nop
	nop
	OP(0)
	mfc2	t6, C2_IR1
	mfc2	t8, C2_IR3
	bgtz	t6, TestBoxMissed
	nop
	bltz	t8, TestBoxMissed
	nop
	jr	ra
	li	t0, 1
TestBoxFaceZ:
	bltz	t7, TestBoxFaceX
	nop
	mtc2	t0, C2_IR1
	mtc2	t1, C2_IR2
	mtc2	t5, C2_IR3
	nop
	nop
	OP(0)
	mfc2	t6, C2_IR1
	mfc2	t7, C2_IR2
	bltz	t6, TestBoxMissed
	nop
	bgtz	t7, TestBoxMissed
	nop
	jr	ra
	li	t0, 1
TestBoxMissed:
	jr	ra
	move	t0, zero

/**
 * void M3dAsm_LineColijPreprocessItems(
 *     Item *pItem, Sint32 foo, SLineInfo *pInfo, Uint16 Inquiry)
 *
 * Mark each item of a list that the line cannot hit, by writing the number of
 * the inquiry to it. Items hidden from both players and those with
 * ITEMFLAGS_NONCOLLIDABLE are marked too.
 */
	.globl	M3dAsm_LineColijPreprocessItems__FP4ItemiP9SLineInfoUs
M3dAsm_LineColijPreprocessItems__FP4ItemiP9SLineInfoUs:
	lui	a1, %hi(PSXRegion)
	addiu	a1, a1, %lo(PSXRegion)
	beqz	a0, PreprocessItemsReturn
	lui	t0, 0x1f80
	sw	s0, Bounds_SavedS0(t0)
	sw	s1, Bounds_SavedS1(t0)
	sw	s2, Bounds_SavedS2(t0)
	sw	s3, Bounds_SavedS3(t0)
	sw	s4, Bounds_SavedS4(t0)
	sw	s5, Bounds_SavedS5(t0)
	move	t9, ra
	jal	GetLineSegment
	nop
	move	ra, t9
	lui	t0, 0x1f80
	sw	s0, Bounds_LineMinX(t0)
	sw	s1, Bounds_LineMinY(t0)
	sw	s2, Bounds_LineMinZ(t0)
	sw	s3, Bounds_LineMaxX(t0)
	sw	s4, Bounds_LineMaxY(t0)
	sw	s5, Bounds_LineMaxZ(t0)
TestItem:
	lw	t0, ITEM_FLAGS(a0)
	lhu	t8, ITEM_MODEL(a0)
	andi	t9, t0, ITEMFLAGS_INACTIVE|ITEMFLAGS_INACTIVE2
	xori	t9, t9, ITEMFLAGS_INACTIVE|ITEMFLAGS_INACTIVE2
	beqz	t9, MarkItem
	andi	t9, t0, ITEMFLAGS_NONCOLLIDABLE
	bnez	t9, MarkItem
	nop
	srl	t1, t0, 16
	beq	t1, a3, NextItem
	nop
	lbu	t0, ITEM_REGION(a0)
	nop
	sll	t0, t0, 6
	addu	t0, t0, a1
	lw	t1, PSXREGION_LOCALMODELTABLE(t0)
	sll	t8, t8, 2
	addu	t8, t8, t1
	lw	t8, 0(t8)
	lui	t9, 0x1f80
	lw	s0, Bounds_LineMinX(t9)
	lw	s1, Bounds_LineMinY(t9)
	lw	s2, Bounds_LineMinZ(t9)
	lw	s3, Bounds_LineMaxX(t9)
	lw	s4, Bounds_LineMaxY(t9)
	lw	s5, Bounds_LineMaxZ(t9)
	lw	t0, ITEM_X(a0)	/* line relative to the item */
	lw	t1, ITEM_Y(a0)
	lw	t2, ITEM_Z(a0)
	sra	t0, t0, 12
	subu	s0, s0, t0
	subu	s3, s3, t0
	sra	t1, t1, 12
	subu	s1, s1, t1
	subu	s4, s4, t1
	sra	t2, t2, 12
	subu	s2, s2, t2
	subu	s5, s5, t2
	lw	t0, ITEM_RX(a0)
	lhu	t1, ITEM_RZ(a0)
	nop
	or	t0, t0, t1
	beqz	t0, TestItemBox
	nop

/*
 * A turned item: test its bounding cube, then turn the line into the item's own
 * space. By mistake the ends are turned in the order that they have been put in,
 * and v1 keeps the marks of both orders, for this item and for those after it.
 */
	lw	t0, MODEL_RADIUS(t8)
	nop
	sra	t0, t0, 12
	subu	t1, s0, t0
	bgtz	t1, MarkItem
	subu	t2, s1, t0
	bgtz	t2, MarkItem
	subu	t1, s2, t0
	bgtz	t1, MarkItem
	addu	t2, s3, t0
	bltz	t2, MarkItem
	addu	t1, s4, t0
	bltz	t1, MarkItem
	addu	t2, s5, t0
	bltz	t2, MarkItem
	lui	t0, 0x1f80
	sw	t8, Bounds_Model(t0)
	sw	a0, Bounds_Item(t0)
	sw	a1, Bounds_Regions(t0)
	sw	ra, Bounds_ReturnAddress(t0)
	addiu	a0, a0, ITEM_RX
	jal	M3dMaths_RotMatrixYXZ__FP7SVECTORP6MATRIX
	addiu	a1, t0, Bounds_Matrix
	jal	M3dMaths_TransposeMatrix__FP6MATRIX
	move	a0, a1
	lui	t5, 0x1f80
	lw	t0, Bounds_Matrix(t5)
	lw	t1, Bounds_Matrix+4(t5)
	lw	t2, Bounds_Matrix+8(t5)
	lw	t3, Bounds_Matrix+12(t5)
	lw	t4, Bounds_Matrix+16(t5)
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R13R21
	ctc2	t2, C2_R22R23
	ctc2	t3, C2_R31R32
	ctc2	t4, C2_R33
	mtc2	s0, C2_IR1
	mtc2	s1, C2_IR2
	mtc2	s2, C2_IR3
	nop
	nop
	MVMVA(1, 0, 3, 3, 0)
	mfc2	s0, C2_IR1
	mfc2	s1, C2_IR2
	mfc2	s2, C2_IR3
	mtc2	s3, C2_IR1
	mtc2	s4, C2_IR2
	mtc2	s5, C2_IR3
	nop
	nop
	MVMVA(1, 0, 3, 3, 0)
	mfc2	s3, C2_IR1
	mfc2	s4, C2_IR2
	mfc2	s5, C2_IR3
	jal	SortLineSegmentCoords
	nop
	lw	t8, Bounds_Model(t5)
	lw	a0, Bounds_Item(t5)
	lw	ra, Bounds_ReturnAddress(t5)
	lw	a1, Bounds_Regions(t5)
TestItemBox:
	subu	t0, s3, s0
	subu	t1, s4, s1
	subu	t2, s5, s2
	ctc2	t0, C2_R11R12
	ctc2	t1, C2_R22R23
	ctc2	t2, C2_R33
	move	t3, zero
	move	t4, zero
	move	t5, zero
	move	t9, ra
	jal	GetBoundingBox
	nop
	move	ra, t9
	lw	t9, ITEM_FLAGS(a0)
	nop
	andi	t9, t9, ITEMFLAGS_SCALED
/*
 * Scale the box. By mistake this comes after it was turned with the line, which
 * puts it in the wrong place when the line runs down along an axis.
 */
	beqz	t9, TestItemLine
	nop
	lh	t9, ITEM_XSCALE(a0)
	nop
	mult	t9, t0
	mflo	t0
	sra	t0, t0, 12
	nop
	mult	t9, t3
	mflo	t3
	lh	t9, ITEM_YSCALE(a0)
	sra	t3, t3, 12
	mult	t9, t1
	mflo	t1
	sra	t1, t1, 12
	nop
	mult	t9, t4
	mflo	t4
	lh	t9, ITEM_ZSCALE(a0)
	sra	t4, t4, 12
	mult	t9, t2
	mflo	t2
	sra	t2, t2, 12
	nop
	mult	t9, t5
	mflo	t5
	sra	t5, t5, 12
TestItemLine:
	move	t9, ra
	jal	LineToBoxTest
	nop
	move	ra, t9
	bnez	t0, NextItem
	nop
MarkItem:
	sh	a3, ITEM_INQUIRY(a0)
NextItem:
	lw	a0, ITEM_NEXTITEM(a0)
	nop
	bnez	a0, TestItem
	nop
	lui	t0, 0x1f80
	lw	s0, Bounds_SavedS0(t0)
	lw	s1, Bounds_SavedS1(t0)
	lw	s2, Bounds_SavedS2(t0)
	lw	s3, Bounds_SavedS3(t0)
	lw	s4, Bounds_SavedS4(t0)
	lw	s5, Bounds_SavedS5(t0)
PreprocessItemsReturn:
	jr	ra
	nop

/**
 * void M3dAsm_LineColijPreprocessItemsZoned(
 *     Item **ppItem, Sint32 foo, SLineInfo *pInfo, Uint16 Inquiry)
 *
 * As M3dAsm_LineColijPreprocessItems, for a list of pointers that ends with 0.
 * The items have the models of one region and are not turned or scaled.
 */
	.globl	M3dAsm_LineColijPreprocessItemsZoned__FPP4ItemiP9SLineInfoUs
M3dAsm_LineColijPreprocessItemsZoned__FPP4ItemiP9SLineInfoUs:
	lw	v0, 0(a0)
	nop
	beqz	v0, PreprocessZonedReturn
	lui	t0, 0x1f80
	sw	s0, Bounds_SavedS0(t0)
	sw	s1, Bounds_SavedS1(t0)
	sw	s2, Bounds_SavedS2(t0)
	sw	s3, Bounds_SavedS3(t0)
	sw	s4, Bounds_SavedS4(t0)
	sw	s5, Bounds_SavedS5(t0)
	sw	s6, Bounds_SavedS6(t0)
	move	t9, ra
	jal	GetLineSegment
	nop
	move	ra, t9
	lbu	t0, ITEM_REGION(v0)
	nop
	lui	t9, %hi(PSXRegion)
	addiu	t9, t9, %lo(PSXRegion)
	sll	t0, t0, 6
	addu	t0, t0, t9
	lw	s6, PSXREGION_LOCALMODELTABLE(t0)
TestZonedItem:
	lw	t0, ITEM_FLAGS(v0)
	lhu	t8, ITEM_MODEL(v0)
	andi	t9, t0, ITEMFLAGS_INACTIVE|ITEMFLAGS_INACTIVE2
	xori	t9, t9, ITEMFLAGS_INACTIVE|ITEMFLAGS_INACTIVE2
	beqz	t9, MarkZonedItem
	andi	t9, t0, ITEMFLAGS_NONCOLLIDABLE
	bnez	t9, MarkZonedItem
	srl	t0, t0, 16
	beq	t0, a3, NextZonedItem
	sll	t8, t8, 2
	addu	t8, t8, s6
	lw	t8, 0(t8)
	nop
	lw	t3, ITEM_X(v0)
	lw	t4, ITEM_Y(v0)
	lw	t5, ITEM_Z(v0)
	sra	t3, t3, 12
	sra	t4, t4, 12
	sra	t5, t5, 12
	move	t9, ra
	jal	GetBoundingBox
	nop
	move	ra, t9
	move	t9, ra
	jal	LineToBoxTest
	nop
	move	ra, t9
	bnez	t0, NextZonedItem
	nop
MarkZonedItem:
	sh	a3, ITEM_INQUIRY(v0)
NextZonedItem:
	lw	v0, 4(a0)
	addiu	a0, a0, 4
	bnez	v0, TestZonedItem
	nop
	lui	t0, 0x1f80
	lw	s0, Bounds_SavedS0(t0)
	lw	s1, Bounds_SavedS1(t0)
	lw	s2, Bounds_SavedS2(t0)
	lw	s3, Bounds_SavedS3(t0)
	lw	s4, Bounds_SavedS4(t0)
	lw	s5, Bounds_SavedS5(t0)
	lw	s6, Bounds_SavedS6(t0)
PreprocessZonedReturn:
	jr	ra
	nop

/**
 * Uint16 M3dAsm_LineColijProcessVertices(
 *     SModel *pModel, SProjectedVertex *pTfmdVertices, Sint32 Length,
 *     VECTOR *pPosnRelStart)
 *
 * Transform the vertices of a model into the space of the line, which runs
 * along the Z axis from the origin. The outcodes tell on which sides of the
 * line and beyond which of its ends each vertex is. Return them ANDed together.
 */
	.globl	M3dAsm_LineColijProcessVertices__FP6SModelP16SProjectedVertexiP6VECTOR
M3dAsm_LineColijProcessVertices__FP6SModelP16SProjectedVertexiP6VECTOR:
	lw	t7, 0(a3)
	lw	t8, 4(a3)
	lw	t9, 8(a3)
	lh	a3, MODEL_NUMVERTS(a0)
	addiu	a0, a0, MODEL_VERTS
	li	v0, 0x60f		/* all outcode bits set */
	lw	t4, 0(a0)
	lw	t6, 4(a0)
	sra	t5, t4, 16
	addu	t4, t4, t7
	addu	t5, t5, t8
	addu	t6, t6, t9
LineVertex:
	mtc2	t4, C2_IR1
	mtc2	t5, C2_IR2
	mtc2	t6, C2_IR3
	addiu	a0, a0, 8
	addiu	a3, a3, -1
	MVMVA(1, 2, 3, 0, 0)
	lw	t4, 0(a0)
	lw	t6, 4(a0)
	sra	t5, t4, 16
	addu	t4, t4, t7
	addu	t5, t5, t8
	addu	t6, t6, t9
	mfc2	t1, C2_MAC1
	mfc2	t2, C2_MAC2
	mfc2	t3, C2_MAC3
	slt	v1, t1, zero		/* left, above, before the start */
	sll	v1, v1, 2
	slt	t0, t2, zero
	sll	t0, t0, 1
	or	v1, v1, t0
	slt	t0, t3, zero
	or	v1, v1, t0
	slt	t0, a2, t3		/* beyond the end */
	sll	t0, t0, 3
	or	v1, v1, t0
	slt	t0, zero, t1		/* right, below */
	sll	t0, t0, 10
	or	v1, v1, t0
	slt	t0, zero, t2
	sll	t0, t0, 9
	or	v1, v1, t0
	andi	t1, t1, 0xffff
	sll	t2, t2, 16
	or	t1, t1, t2
	sw	t1, Vertex_XY(a1)
	sw	t3, Vertex_Z(a1)
	addiu	a1, a1, 8
	and	v0, v0, v1
	bnez	a3, LineVertex
	sh	v1, Vertex_Outcode-8(a1)
	jr	ra
	nop

/**
 * void M3dAsm_LineColijProcessFaces(
 *     SModel *pModel, SProjectedVertex *pVertices, SLineInfo *pInfo, Item *pItem)
 *
 * Find the nearest face of a model that the line hits, if it is nearer than the
 * hit the line has already, and the position of the hit.
 */
	.globl	M3dAsm_LineColijProcessFaces__FP6SModelP16SProjectedVertexP9SLineInfoP4Item
M3dAsm_LineColijProcessFaces__FP6SModelP16SProjectedVertexP9SLineInfoP4Item:
	addiu	sp, sp, -8
	sw	s0, 0(sp)
	sw	s1, 4(sp)
	lw	t0, LINEINFO_LENGTH(a2)
	ctc2	zero, C2_L31L32
	addiu	t0, t0, 2
	ctc2	t0, C2_L33
/* flags of OneMask have to be clear, those outside ZeroMask have to be set */
	lui	s0, %hi(M3dColij_ZeroMask)
	lw	s0, %lo(M3dColij_ZeroMask)(s0)
	lui	s1, %hi(M3dColij_OneMask)
	lw	s1, %lo(M3dColij_OneMask)(s1)
	lh	t0, MODEL_NUMVERTS(a0)
	lh	t1, MODEL_NUMNORMS(a0)
	lh	t8, MODEL_NUMFACES(a0)
	addiu	t9, a0, MODEL_VERTS
	sll	t0, t0, 3
	addu	t9, t9, t0
	sll	t1, t1, 3
	addu	a0, t9, t1
TestLineFace:
	lw	v1, FACE_NORMAL(a0)
	lw	v0, FACE_FLAGS(a0)
	and	t0, v1, s1
	bnez	t0, NextLineFace
	nor	t0, v1, s0
	bnez	t0, NextLineFace
	srl	t0, v1, 16		/* a face that is not solid is skipped unless it is a trigger */
	andi	t0, t0, 0x3
	xori	t0, t0, 0x1
	beqz	t0, NextLineFace
	nop
	lw	t0, FACE_VERTEXNUMS(a0)
	nop
	srl	t3, t0, 24
	srl	t2, t0, 16
	andi	t2, t2, 0xff
	srl	t1, t0, 8
	andi	t1, t1, 0xff
	andi	t0, t0, 0xff
	sll	t0, t0, 3
	sll	t1, t1, 3
	sll	t2, t2, 3
	sll	t3, t3, 3
	addu	t0, t0, a1
	addu	t1, t1, a1
	addu	t2, t2, a1
	addu	t3, t3, a1
	lhu	t4, Vertex_Outcode(t0)
	lhu	t5, Vertex_Outcode(t1)
	lhu	t6, Vertex_Outcode(t2)
	lhu	t7, Vertex_Outcode(t3)
	and	t4, t4, t5		/* all corners on one side of the line */
	and	t4, t4, t6
	and	t4, t4, t7
	andi	t4, t4, 0x60f
	bnez	t4, NextLineFace
	nop
	lw	t4, Vertex_XY(t0)
	lw	t5, Vertex_XY(t1)
	lw	t6, Vertex_XY(t2)
	sra	t0, t4, 16
	sra	t1, t5, 16
	sra	t2, t6, 16
	ctc2	t4, C2_R11R12
	ctc2	t5, C2_R22R23
	ctc2	t6, C2_R33
	mtc2	t0, C2_IR1
	mtc2	t1, C2_IR2
	mtc2	t2, C2_IR3
	nop
	nop

/*
 * The line, which is the Z axis, goes through a triangle when it passes all of
 * its edges on the same side. The signs of the cross product tell the side.
 */
	OP(0)
	mfc2	t4, C2_MAC1
	mfc2	t5, C2_MAC2
	mfc2	t6, C2_MAC3
	bgez	t4, TestLineEdges	/* perhaps through the other half of a quad */
	andi	t0, v0, FACEFLAGS_TRIANGLE
	bnez	t0, NextLineFace
	nop
	lw	t4, Vertex_XY(t3)
	mtc2	t1, C2_IR2
	mtc2	t2, C2_IR3
	ctc2	t4, C2_R11R12
	sra	t0, t4, 16
	mtc2	t0, C2_IR1
	nop
	nop
	OP(0)
	mfc2	t5, C2_MAC2
	mfc2	t6, C2_MAC3
	negu	t5, t5
	negu	t6, t6
TestLineEdges:
	or	t5, t5, t6
	bltz	t5, NextLineFace
	andi	t0, v1, 0xffff
	addu	t0, t0, t9
	lwc2	C2_VXY0, 0(t0)
	lwc2	C2_VZ0, 4(t0)
	lw	t1, FACE_VERTEXNUMS(a0)
	nop
	andi	t1, t1, 0xff
	sll	t1, t1, 3
	addu	t1, t1, a1
	lw	t0, Vertex_XY(t1)
	lhu	t1, Vertex_Z(t1)

/*
 * Distance to the plane of the face: the first corner and the line's direction
 * times the normal.
 */
	MVMVA(1, 2, 0, 3, 0)
	ctc2	t0, C2_L11L12
	ctc2	t1, C2_L13L21
	nop
	mfc2	t3, C2_IR3
	MVMVA(0, 1, 3, 3, 0)
	mfc2	t0, C2_MAC1
	mfc2	t1, C2_MAC3
	bgtz	t0, NextLineFace	/* behind the plane, or not reached */
	slt	t2, t0, t1
	bnez	t2, NextLineFace
	div	t0, t3
	srl	t0, v1, 16
	andi	t0, t0, 0x2
	beqz	t0, CompareDistance
	lbu	t0, LINEINFO_RECORDTRIGGERZONEHITS(a2)
	nop
	beqz	t0, NextLineFace
	lhu	t1, ITEM_MODEL(a3)
	lui	t0, %hi(CollidedTriggerModel)
/* only note which trigger was hit */
	addiu	t0, t0, %lo(CollidedTriggerModel)
	j	NextLineFace
	sw	t1, 0(t0)
CompareDistance:
	lw	t0, LINEINFO_DISTANCE(a2)
	mflo	t2
	subu	t0, t0, t2
	blez	t0, NextLineFace
	nop
	sw	a3, LINEINFO_PITEM(a2)
	sw	t2, LINEINFO_DISTANCE(a2)
	sw	a0, LINEINFO_PFACE(a2)
	sw	t1, LINEINFO_MODEL(a2)
	andi	t0, v1, 0xffff
	addu	t0, t0, t9
	lui	t1, %hi(NearestHit)
	addiu	t1, t1, %lo(NearestHit)
	sw	t0, SHIT_NORMAL(t1)
	sw	a0, SHIT_PFACE(t1)
NextLineFace:
	srl	v0, v0, 16
	addu	a0, a0, v0
	addiu	t8, t8, -1
	bnez	t8, TestLineFace
	nop
	lw	s0, 0(sp)
	lw	s1, 4(sp)
	addiu	sp, sp, 8
	lw	t0, LINEINFO_DISTANCE(a2)	/* fraction of the length up to the hit */
	lw	t1, LINEINFO_LENGTH(a2)
	sll	t0, t0, 12
	div	t0, t1
	lw	t0, LINEINFO_START_X(a2)
	lw	t1, LINEINFO_START_Y(a2)
	lw	t2, LINEINFO_START_Z(a2)
	lw	t3, LINEINFO_END_X(a2)
	lw	t4, LINEINFO_END_Y(a2)
	lw	t5, LINEINFO_END_Z(a2)
	subu	t3, t3, t0
	subu	t4, t4, t1
	subu	t5, t5, t2
	sra	t3, t3, 12
	sra	t4, t4, 12
	sra	t5, t5, 12
	mtc2	t0, C2_MAC1
	mtc2	t1, C2_MAC2
	mtc2	t2, C2_MAC3
	mtc2	t3, C2_IR1
	mtc2	t4, C2_IR2
	mtc2	t5, C2_IR3
	mflo	t0
	nop
	mtc2	t0, C2_IR0
	nop
	nop
	GPL(0)
	swc2	C2_MAC1, LINEINFO_POSITION(a2)
	swc2	C2_MAC2, LINEINFO_POSITION_Y(a2)
	swc2	C2_MAC3, LINEINFO_POSITION_Z(a2)
	jr	ra
	nop

/**
 * Sint32 M3dAsm_ClipLine(SClipLineBuf *pBuf)
 *
 * Project a line onto the screen and clip it to the view. Return the depth for
 * the ordering table, or -1 when nothing of the line can be seen or an end is
 * beyond the far plane.
 */
	.globl	M3dAsm_ClipLine__FP12SClipLineBuf
M3dAsm_ClipLine__FP12SClipLineBuf:
	lui	t5, %hi(pCurrentCamera)
	lw	t5, %lo(pCurrentCamera)(t5)
	nop
	lw	t3, SCAMERA_POSITION_X(t5)
	lw	t4, SCAMERA_POSITION_Y(t5)
	lw	t5, SCAMERA_POSITION_Z(t5)
	lw	t0, SCLIPLINEBUF_WORLDPOSA_X(a0)
	lw	t1, SCLIPLINEBUF_WORLDPOSA_Y(a0)	/* relative to the camera */
	lw	t2, SCLIPLINEBUF_WORLDPOSA_Z(a0)
	sra	t0, t0, 12
	sra	t1, t1, 12
	sra	t2, t2, 12
	subu	t0, t0, t3
	subu	t1, t1, t4
	subu	t2, t2, t5
	andi	t0, t0, 0xffff
	sll	t1, t1, 16
	or	t0, t0, t1
	mtc2	t0, C2_VXY0
	mtc2	t2, C2_VZ0
	nop
	nop
	RTPS
	lw	t0, SCLIPLINEBUF_WORLDPOSB_X(a0)
	lw	t1, SCLIPLINEBUF_WORLDPOSB_Y(a0)
	lw	t2, SCLIPLINEBUF_WORLDPOSB_Z(a0)
	sra	t0, t0, 12
	sra	t1, t1, 12
	sra	t2, t2, 12
	subu	t0, t0, t3
	subu	t1, t1, t4
	subu	t2, t2, t5
	andi	t0, t0, 0xffff
	sll	t1, t1, 16
	or	t0, t0, t1
	cfc2	v0, C2_FLAG
	mfc2	a2, C2_SXY2
	mfc2	t3, C2_MAC1
	mfc2	t4, C2_MAC2
	mfc2	t5, C2_MAC3
	mtc2	t0, C2_VXY0
	mtc2	t2, C2_VZ0
	nop
	nop
	RTPS
	sw	a2, SCLIPLINEBUF_Y0X0A(a0)
	sw	t5, SCLIPLINEBUF_ZA(a0)
	sw	zero, SCLIPLINEBUF_ALPHAA(a0)
	li	t9, 4096		/* not clipped yet */
	sw	t9, SCLIPLINEBUF_ALPHAA+4(a0)
	cfc2	v1, C2_FLAG
	mfc2	a3, C2_SXY2
	mfc2	t6, C2_MAC1
	mfc2	t7, C2_MAC2
	mfc2	t8, C2_MAC3

/*
 * Without errors and with a length that the GPU can draw the line does not need
 * to be clipped.
 */
	or	t0, v0, v1
	bltz	t0, ClipLineTest
	nop
	subu	t0, a3, a2
	sll	t0, t0, 16
	sra	t0, t0, 16
	addiu	t1, t0, -1024
	bgez	t1, ClipLineTest
	addiu	t1, t0, 1023
	bltz	t1, ClipLineTest
	sra	t0, a2, 16
	sra	t1, a3, 16
	subu	t0, t1, t0
	addiu	t1, t0, -512
	bgez	t1, ClipLineTest
	addiu	t1, t0, 511
	bgez	t1, ClipLineWhole
/*
 * A position that did not fit has set flags in t0. For a line that is only too long
 * t0 holds its width or height instead: by mistake it is not drawn when it runs
 * to the left or up.
 */
ClipLineTest:
	srl	t0, t0, 22
	andi	t0, t0, 0x7
	bnez	t0, ClipLineHidden
	and	t0, t5, t8		/* both ends behind the camera */
	bltz	t0, ClipLineHidden

/*
 * Distances of both ends from the six planes of the view.
 */
	andi	t3, t3, 0xffff
	sll	t4, t4, 16
	or	t3, t3, t4
	mtc2	t3, C2_VXY0
	mtc2	t5, C2_VZ0
	andi	t6, t6, 0xffff
	sll	t7, t7, 16
	or	t6, t6, t7
	mtc2	t6, C2_VXY1
	mtc2	t8, C2_VZ1
	lui	t9, %hi(FrustumNormals)	/* normals 0, 1 and 2 */
	addiu	t9, t9, %lo(FrustumNormals)
	lw	t0, 0(t9)
	lw	t1, 4(t9)
	lw	t2, 8(t9)
	lw	t3, 12(t9)
	lw	t4, 16(t9)
	lhu	t5, 20(t9)
	sra	t6, t1, 16
	sra	t7, t3, 16
	ctc2	t0, C2_L11L12
	sll	t0, t2, 16
	andi	t1, t1, 0xffff
	or	t0, t0, t1
	ctc2	t0, C2_L13L21
	srl	t0, t2, 16
	sll	t1, t3, 16
	or	t0, t0, t1
	ctc2	t0, C2_L22L23
	ctc2	t4, C2_L31L32
	ctc2	t5, C2_L33
	ctc2	t6, C2_RBK
	ctc2	t7, C2_GBK
	ctc2	zero, C2_BBK
	lw	t0, 24(t9)		/* normals 3, 6 and 7 */
	lhu	t1, 28(t9)
	lw	t2, 48(t9)
	lhu	t3, 52(t9)
	lw	t4, 56(t9)
	lhu	t5, 60(t9)
	ctc2	t0, C2_LR1LR2
	sll	t0, t2, 16
	or	t0, t0, t1
	ctc2	t0, C2_LR3LG1
	srl	t0, t2, 16
	sll	t1, t3, 16
	or	t0, t0, t1
	ctc2	t0, C2_LG2LG3
	ctc2	t4, C2_LB1LB2
	ctc2	t5, C2_LB3
	nop
	nop
	MVMVA(1, 1, 0, 1, 1)		/* saturation flags tell which are negative */
	cfc2	v0, C2_FLAG
	swc2	C2_MAC1, SCLIPLINEBUF_WORKSPACE(a0)
	swc2	C2_MAC2, SCLIPLINEBUF_WORKSPACE+4(a0)
	swc2	C2_MAC3, SCLIPLINEBUF_WORKSPACE+8(a0)
	srl	v0, v0, 19
	andi	v0, v0, 0x38
	MVMVA(1, 2, 0, 3, 1)
	cfc2	t0, C2_FLAG
	swc2	C2_MAC1, SCLIPLINEBUF_WORKSPACE+12(a0)
	swc2	C2_MAC2, SCLIPLINEBUF_WORKSPACE+16(a0)
	swc2	C2_MAC3, SCLIPLINEBUF_WORKSPACE+20(a0)
	srl	t0, t0, 22
	andi	t0, t0, 0x7
	or	v0, v0, t0
	MVMVA(1, 1, 1, 1, 1)
	cfc2	v1, C2_FLAG
	swc2	C2_MAC1, Clip_EndDistances(a0)
	swc2	C2_MAC2, Clip_EndDistances+4(a0)
	swc2	C2_MAC3, Clip_EndDistances+8(a0)
	srl	v1, v1, 19
	andi	v1, v1, 0x38
	MVMVA(1, 2, 1, 3, 1)
	cfc2	t0, C2_FLAG
	swc2	C2_MAC1, Clip_EndDistances+12(a0)
	swc2	C2_MAC2, Clip_EndDistances+16(a0)
	swc2	C2_MAC3, Clip_EndDistances+20(a0)
	srl	t0, t0, 22
	andi	t0, t0, 0x7
	or	v1, v1, t0
	and	t0, v0, v1		/* both ends behind the same plane */
	bnez	t0, ClipLineHidden
	or	t0, v0, v1
	andi	t0, t0, 0x20		/* an end is beyond the far plane */
	bnez	t0, ClipLineHidden
	nop

/*
 * Find the fractions of the line at which it enters and leaves the view.
 */
	li	a1, 32
	move	a2, zero
	li	a3, 4096
	xor	t8, v0, v1
ClipLinePlane:
	and	t9, t8, a1
	beqz	t9, ClipLineNextPlane
	nop
	lw	t0, SCLIPLINEBUF_WORKSPACE(a0)
	lw	t1, Clip_EndDistances(a0)
	sll	t2, t0, 12
	subu	t0, t0, t1
	div	t2, t0
	and	t9, v0, a1		/* the start is outside: the line enters here */
	beqz	t9, ClipLineLeaves
	mflo	t0
	subu	t9, t0, a2
	blez	t9, ClipLineNextPlane
	nop
	move	a2, t0
	j	ClipLineNextPlane
	nop
ClipLineLeaves:
	subu	t9, t0, a3
	bgez	t9, ClipLineNextPlane
	nop
	move	a3, t0
ClipLineNextPlane:
	srl	a1, a1, 1
	bnez	a1, ClipLinePlane
	addiu	a0, a0, 4
	addiu	a0, a0, -24
	subu	t0, a2, a3		/* it leaves before it enters */
	bgez	t0, ClipLineHidden
	nop
	sw	a2, SCLIPLINEBUF_ALPHAA(a0)
	sw	a3, SCLIPLINEBUF_ALPHAA+4(a0)

/*
 * Project the two points. The ends are loaded as columns of the matrix, with
 * three more bits, and are mixed by the fractions.
 */
	cfc2	t5, C2_R11R12
	cfc2	t6, C2_R13R21
	cfc2	t7, C2_R22R23
	cfc2	t8, C2_R31R32
	cfc2	t9, C2_R33
	mfc2	t0, C2_VXY0
	mfc2	t1, C2_VZ0
	mfc2	t2, C2_VXY1
	mfc2	t3, C2_VZ1
	lui	v0, 0xfff8
	ori	v0, v0, 0xfff8
	sll	t0, t0, 3
	and	t0, t0, v0
	sll	t1, t1, 3
	sll	t2, t2, 3
	and	t2, t2, v0
	sll	t3, t3, 3
	ctc2	t0, C2_R11R12
	ctc2	t2, C2_R22R23
	xor	t2, t0, t2
	andi	t2, t2, 0xffff
	xor	t2, t0, t2
	ctc2	t2, C2_R13R21
	ctc2	t1, C2_R31R32
	ctc2	t3, C2_R33
	li	t1, 4096
	subu	t2, t1, a2
	mtc2	t2, C2_VXY0
	mtc2	a2, C2_VZ0
	subu	t3, t1, a3
	nop
	RTPS
	mfc2	t0, C2_SXY2
	mfc2	v0, C2_IR3
	mtc2	t3, C2_VXY0
	mtc2	a3, C2_VZ0
	srl	v0, v0, 3
	nop
	RTPS
	sw	t0, SCLIPLINEBUF_Y0X0A(a0)
	sw	v0, SCLIPLINEBUF_ZA(a0)
	mfc2	t1, C2_SXY2
	mfc2	v1, C2_IR3
	sw	t1, SCLIPLINEBUF_Y0X0A+4(a0)
	srl	v1, v1, 3
	sw	v1, SCLIPLINEBUF_ZA+4(a0)
	ctc2	t5, C2_R11R12
	ctc2	t6, C2_R13R21
	ctc2	t7, C2_R22R23
	ctc2	t8, C2_R31R32
	ctc2	t9, C2_R33
	slt	t0, v0, v1
	bnez	t0, ClipLineDepth
	srl	v0, v0, 2
	j	ClipLineDepth
	srl	v0, v1, 2
ClipLineWhole:
	sw	a3, SCLIPLINEBUF_Y0X0A+4(a0)
	sw	t8, SCLIPLINEBUF_ZA+4(a0)
	slt	t0, t5, t8
	bnez	t0, ClipLineDepth
	srl	v0, t5, 2
	srl	v0, t8, 2
ClipLineDepth:
	addiu	t0, v0, -4096
	bltz	t0, ClipLineReturn
	nop
	li	v0, 4095
ClipLineReturn:
	jr	ra
	nop
ClipLineHidden:
	jr	ra
	li	v0, -1
