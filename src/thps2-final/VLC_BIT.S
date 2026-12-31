/*
 * VLC_BIT.S -- Hand-written decoder of the movies' compressed pictures. It turns
 * the bits of a version 2 or 3 frame into the pairs that the MDEC takes. The
 * routines are declared in VLC_BIT.h.
 *
 * A pair is a number of zeros (6 bits) and the level after them (10 bits).
 */
#include <ASM.H>
#include <GTEREG_S.H>

/* What DecDCTvlc3 keeps when it stops before the end of a frame */
#define State_Window		0
#define State_NextWindow	4
#define State_Code		8
#define State_Input		12
#define State_Output		16
#define State_PendingWord	20
#define State_BitsUsed		24
#define State_QuantScale	28
#define State_OutputEnd		32
#define State_LastCr		36
#define State_LastCb		40
#define State_LastY		44
#define State_Resume		48

	.data
	.align	2

/** Zeros and level of each code, in the order of the codes. */
VlcRunLevelTable:
/* Codes that begin with 0001 */
	.byte	7, 1, 6, 1, 1, 2, 5, 1
/* Codes that begin with 00001 */
	.byte	2, 2, 9, 1, 0, 4, 8, 1
/* Codes that begin with 0000001 */
	.byte	16, 1, 5, 2, 0, 7, 2, 3
	.byte	1, 4, 15, 1, 14, 1, 4, 2
/* Codes that begin with 00000001 */
	.byte	0, 11, 8, 2, 4, 3, 0, 10
	.byte	2, 4, 7, 2, 21, 1, 20, 1
	.byte	0, 9, 19, 1, 18, 1, 1, 5
	.byte	3, 3, 0, 8, 6, 2, 17, 1
/* Codes that begin with 000000001 */
	.byte	10, 2, 9, 2, 5, 3, 3, 4
	.byte	2, 5, 1, 7, 1, 6, 0, 15
	.byte	0, 14, 0, 13, 0, 12, 26, 1
	.byte	25, 1, 24, 1, 23, 1, 22, 1
/* Codes that begin with 0000000001 */
	.byte	0, 31, 0, 30, 0, 29, 0, 28
	.byte	0, 27, 0, 26, 0, 25, 0, 24
	.byte	0, 23, 0, 22, 0, 21, 0, 20
	.byte	0, 19, 0, 18, 0, 17, 0, 16
/* Codes that begin with 00000000001 */
	.byte	0, 40, 0, 39, 0, 38, 0, 37
	.byte	0, 36, 0, 35, 0, 34, 0, 33
	.byte	0, 32, 1, 14, 1, 13, 1, 12
	.byte	1, 11, 1, 10, 1, 9, 1, 8
/* Codes that begin with 000000000001 */
	.byte	1, 18, 1, 17, 1, 16, 1, 15
	.byte	6, 3, 16, 2, 15, 2, 14, 2
	.byte	13, 2, 12, 2, 11, 2, 31, 1
	.byte	30, 1, 29, 1, 28, 1, 27, 1
/* Codes that begin with 00100, nine bits long */
	.byte	13, 1, 0, 6, 12, 1, 11, 1
	.byte	3, 2, 1, 3, 0, 5, 10, 1
/* Codes that begin with 001, six bits long; the last pair is not used */
	.byte	0, 3, 4, 1, 3, 1, 0, 0

/** Halfwords after which a call stops, at the end of a block or macroblock. */
VlcMaxOutputHalfwords:
	.word	0x00ffffff

/** What a call keeps for the next one that goes on with the same frame. */
VlcContinuationState:
	.word	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0

	.text
	.align	2
	.set	noreorder
	.set	noat

/**
 * void DecDCTvlcBuild3(void)
 *
 * Write the pairs of the table to the scratchpad, each with its positive and then
 * its negative level.
 */
	.globl	DecDCTvlcBuild3
DecDCTvlcBuild3:
	lui	a0, 0x1f80
	lui	a1, %hi(VlcRunLevelTable)
	addiu	a1, a1, %lo(VlcRunLevelTable)
	ori	t0, zero, 0xd6
BuildEntry:
	lbu	t1, 0(a1)
	lbu	t2, 1(a1)
	sll	t1, t1, 0xa
	neg	t3, t2
	andi	t3, t3, 0x3ff
	or	t2, t1, t2
	sh	t2, 0(a0)
	or	t3, t1, t3
	sh	t3, 2(a0)
	addi	a1, a1, 2
	addi	a0, a0, 4
	bgez	t0, BuildEntry
	addi	t0, t0, -2
	jr	ra
	nop

/**
 * Sint32 DecDCTvlc3(const unsigned long *bs, Uint32 *buf)
 *
 * Decode a frame, or go on with the last one when there is no bitstream. Returns 0
 * at the end of the frame and 1 when another call is needed.
 */
	.globl	DecDCTvlc3
DecDCTvlc3:
	addi	sp, sp, -4
	sw	ra, 0(sp)
	lui	t6, %hi(VlcMaxOutputHalfwords)
	addiu	t6, t6, %lo(VlcMaxOutputHalfwords)
	lw	t4, 0(t6)
	lui	a3, 0x1f80
	bnez	a0, StartFrame
	sll	t4, t4, 1
	lui	t6, %hi(VlcContinuationState)
	addiu	t6, t6, %lo(VlcContinuationState)
	lw	v0, State_Window(t6)
	lw	v1, State_NextWindow(t6)
	lw	t0, State_Code(t6)
	lw	a0, State_Input(t6)
	lw	a1, State_Output(t6)
	lw	a2, State_PendingWord(t6)
	lw	t2, State_BitsUsed(t6)
	lw	t3, State_QuantScale(t6)
	lw	t5, State_OutputEnd(t6)
	lw	t7, State_LastCr(t6)
	lw	t8, State_LastCb(t6)
	lw	t9, State_LastY(t6)
	lw	ra, State_Resume(t6)
	add	t4, t4, a1
	bnez	ra, FirstCode
	nop
	bgez	zero, NextFrameCode
	nop

/* Take the header: the size and quantizer scale of the frame, and the first codes. */
StartFrame:
	add	t4, t4, a1
	lw	t0, 0(a0)
	lw	t3, 4(a0)
	lw	v0, 8(a0)
	lw	v1, 0xc(a0)
	lw	a2, 0x10(a0)
	or	t2, zero, zero
	or	t7, zero, zero
	or	t8, zero, zero
	or	t9, zero, zero
	sll	AT, v0, 0x10
	srl	v0, v0, 0x10
	or	v0, v0, AT
	sll	AT, v1, 0x10
	srl	v1, v1, 0x10
	or	v1, v1, AT
	sw	t0, 0(a1)
	addi	a1, a1, 4
	addi	a0, a0, 0x14
	andi	t0, t0, 0xffff
	sll	t0, t0, 2
	add	t5, a1, t0
	srl	AT, t3, 0x10
	xori	AT, AT, 3
	andi	t3, t3, 0x3f
	beqz	AT, NextMacroblock
	sll	t3, t3, 0xa
	srl	t0, v0, 0x16
	or	t0, t0, t3
	jal	PutCode
	ori	t1, zero, 0xa
	srl	t0, t0, 0x16
/* In a frame of version 2, a zero and nine ones end the frame. */
	xori	AT, t0, 0x1ff
	beqz	AT, EndFrame
	subu	AT, a1, t4
	bgez	AT, SuspendBlock
	or	t0, t0, t3
FirstCode:
	bgez	zero, PutCode
	ori	t1, zero, 0xc

/* Tell the codes apart by their first bits. A block ends with 10. */
DecodeCode:
	bgez	v0, CodeStartsWith0
	sll	AT, v0, 1
	bltz	AT, Run0Level1
	sll	AT, v0, 2
	ori	t0, zero, 0xfe00
	sh	t0, 0(a1)
	addi	a1, a1, 2
	jr	ra
	sll	t0, v0, 2
Run0Level1:
	ori	t1, zero, 3
	bgez	AT, PutCode
	ori	t0, zero, 1
	ori	t0, zero, 0x3ff

/*
 * Write a pair, drop the t1 bits of its code and go on with the next code. Called
 * as a subroutine this writes one block: it returns at the end of the block.
 */
PutCode:
	sh	t0, 0(a1)
	addi	a1, a1, 2
	sllv	v0, v0, t1
	neg	AT, t1
	srlv	AT, v1, AT
	or	v0, v0, AT
	add	t2, t2, t1
	addi	AT, t2, -0x20
	bltz	AT, DecodeCode
	sllv	v1, v1, t1
	addi	t2, t2, -0x20
	neg	AT, t2
	sll	t0, a2, 0x10
	srl	a2, a2, 0x10
	or	a2, a2, t0
	bnez	AT, RefillWindow
	srlv	AT, a2, AT
	or	AT, zero, zero
RefillWindow:
	sllv	v1, a2, t2
	lw	a2, 0(a0)
	or	v0, v0, AT
	bgez	zero, DecodeCode
	addi	a0, a0, 4

/* Codes for the common pairs. The bit after a code is the sign of the level. */
CodeStartsWith0:
	bgez	AT, CodeStartsWith00
	sll	AT, v0, 2
	bgez	AT, CodeStartsWith010
	sll	AT, v0, 3
	ori	t1, zero, 4
	bgez	AT, PutCode
	ori	t0, zero, 0x401
	bgez	zero, PutCode
	ori	t0, zero, 0x7ff
CodeStartsWith010:
	ori	t1, zero, 5
	bltz	AT, Run2Level1
	sll	AT, v0, 4
	bgez	AT, PutCode
	ori	t0, zero, 2
	bgez	zero, PutCode
	ori	t0, zero, 0x3fe
Run2Level1:
	bgez	AT, PutCode
	ori	t0, zero, 0x801
	bgez	zero, PutCode
	ori	t0, zero, 0xbff
CodeStartsWith00:
	bgez	AT, CodeStartsWith000
	sll	AT, v0, 3
	srl	AT, AT, 0x1e
	beqz	AT, NineBitCode
	srl	AT, v0, 0x19
	andi	AT, AT, 0xe
	add	AT, AT, a3
	lh	t0, 0x19c(AT)
	bgez	zero, PutCode
	ori	t1, zero, 6
NineBitCode:
	srl	AT, v0, 0x16
	andi	AT, AT, 0x1e
	add	AT, AT, a3
	lh	t0, 0x180(AT)
	bgez	zero, PutCode
	ori	t1, zero, 9

/* The number of zeros selects a part of the table that DecDCTvlcBuild3 made. */
CodeStartsWith000:
	mtc2	v0, C2_LZCS
	srl	AT, v0, 0x1a
	addi	AT, AT, -1
	beqz	AT, EscapeCode
	mfc2	t1, C2_LZCR
	bltz	AT, LongCode
	sllv	AT, v0, t1
	srl	AT, AT, 0x1b
	andi	AT, AT, 0xe
	addi	t0, t1, -3
	sll	t0, t0, 4
	add	AT, AT, t0
	add	AT, AT, a3
	lh	t0, 0(AT)
	bgez	zero, PutCode
	addi	t1, t1, 4
LongCode:
	addi	t0, t1, -6
	blez	t0, LongerCode
	sll	t0, t0, 6
	srl	AT, AT, 0x19
	andi	AT, AT, 0x3e
	add	AT, AT, t0
	add	AT, AT, a3
	lh	t0, 0(AT)
	bgez	zero, PutCode
	addi	t1, t1, 6
LongerCode:
	srl	AT, AT, 0x1a
	andi	AT, AT, 0x1e
	add	AT, AT, a3
	lh	t0, 0x20(AT)
	bgez	zero, PutCode
	addi	t1, zero, 0xb

/* The pair is written out after the code. */
EscapeCode:
	srl	t0, v0, 0xa
	andi	t0, t0, 0xffff
	bgez	zero, PutCode
	addi	t1, zero, 0x16

/* A luminance block of version 3: its first value is a difference from the last one. */
LumaBlock:
	bltz	t0, LumaLongSize
	sll	AT, t0, 1
	bgez	AT, LumaOneBit
	sll	AT, AT, 1
	ori	t1, zero, 6
	srl	t0, AT, 0x1e
	bltz	AT, PutLuma
	add	t9, t9, t0
	bgez	zero, PutLuma
	addi	t9, t9, -3
LumaOneBit:
	ori	t1, zero, 5
	bltz	AT, PutLuma
	addi	t9, t9, 1
	bgez	zero, PutLuma
	addi	t9, t9, -2
LumaLongSize:
	mtc2	t0, C2_LZCS
	bltz	AT, LumaManyBits
	sll	t6, AT, 1
	bgez	t6, PutLuma
	ori	t1, zero, 5
	ori	t1, zero, 8
	sll	AT, t0, 3
	srl	t0, AT, 0x1d
	bltz	AT, PutLuma
	add	t9, t9, t0
	bgez	zero, PutLuma
	addi	t9, t9, -7
LumaManyBits:
	mfc2	t1, C2_LZCR
	addi	t6, zero, -2
	sllv	AT, AT, t1
	sub	t1, t6, t1
	bltz	AT, LumaLength
	srlv	t0, AT, t1
	srlv	AT, t6, t1
	sub	t0, t0, AT
LumaLength:
	neg	t1, t1
	add	t1, t1, t1
	addi	t1, t1, 1
	add	t9, t9, t0
PutLuma:
	sll	t0, t9, 2
	andi	t0, t0, 0x3ff
	j	PutCode
	or	t0, t0, t3

/* A macroblock of version 3: Cr, Cb and four luminance blocks. */
NextMacroblock:
	mtc2	v0, C2_LZCS
	bltz	v0, CrManyBits
	sll	AT, v0, 1
	bgez	AT, PutCr
	ori	t1, zero, 2
	sll	AT, AT, 1
	ori	t1, zero, 3
	bltz	AT, PutCr
	addi	t7, t7, 1
	bgez	zero, PutCr
	addi	t7, t7, -2
CrManyBits:
	mfc2	t1, C2_LZCR
	addi	t6, zero, -1
	sllv	AT, AT, t1
	sub	t1, t6, t1
	bltz	AT, CrLength
	srlv	t0, AT, t1
	srlv	AT, t6, t1
	sub	t0, t0, AT
CrLength:
	neg	t1, t1
	add	t1, t1, t1
	add	t7, t7, t0
PutCr:
	sll	t0, t7, 2
	andi	t0, t0, 0x3ff
	jal	PutCode
	or	t0, t0, t3
	mtc2	t0, C2_LZCS
	bltz	t0, CbManyBits
	sll	AT, t0, 1
	bgez	AT, PutCb
	ori	t1, zero, 4
	sll	AT, AT, 1
	ori	t1, zero, 5
	bltz	AT, PutCb
	addi	t8, t8, 1
	bgez	zero, PutCb
	addi	t8, t8, -2
CbManyBits:
	mfc2	t1, C2_LZCR
	addi	t6, zero, -1
	sllv	AT, AT, t1
	sub	t1, t6, t1
	bltz	AT, CbLength
	srlv	t0, AT, t1
	srlv	AT, t6, t1
	sub	t0, t0, AT
CbLength:
	neg	t1, t1
	add	t1, t1, t1
	addi	t1, t1, 2
	add	t8, t8, t0
PutCb:
	sll	t0, t8, 2
	andi	t0, t0, 0x3ff
	jal	PutCode
	or	t0, t0, t3
	jal	LumaBlock
	nop
	jal	LumaBlock
	nop
	jal	LumaBlock
	nop
	jal	LumaBlock
	nop
	subu	AT, a1, t4
	bgez	AT, SuspendMacroblock
	srl	t0, t0, 0x16

/* In a frame of version 3, ten ones end the frame. */
NextFrameCode:
	xori	t0, t0, 0x3ff
	sll	v0, v0, 2
	srl	AT, v1, 0x1e
	or	v0, v0, AT
	sll	v1, v1, 2
	bnez	t0, NextMacroblock
	addi	t2, t2, 2

/* Fill the rest of the output with ends of blocks. */
EndFrame:
	ori	t0, zero, 0xfe00
	lw	ra, 0(sp)
	addi	sp, sp, 4
PadFrame:
	subu	AT, a1, t5
	bgez	AT, FrameDone
	nop
	sh	t0, 0(a1)
	bgez	zero, PadFrame
	addi	a1, a1, 2
FrameDone:
	jr	ra
	or	v0, zero, zero

/* The output for this call is full. Keep everything that is needed to go on. */
SuspendBlock:
	bgez	zero, SaveState
	or	AT, zero, ra
SuspendMacroblock:
	or	AT, zero, zero
SaveState:
	lw	ra, 0(sp)
	addi	sp, sp, 4
	lui	t6, %hi(VlcContinuationState)
	addiu	t6, t6, %lo(VlcContinuationState)
	sw	v0, State_Window(t6)
	sw	v1, State_NextWindow(t6)
	sw	t0, State_Code(t6)
	sw	a0, State_Input(t6)
	sw	a1, State_Output(t6)
	sw	a2, State_PendingWord(t6)
	sw	t2, State_BitsUsed(t6)
	sw	t3, State_QuantScale(t6)
	sw	t5, State_OutputEnd(t6)
	sw	t7, State_LastCr(t6)
	sw	t8, State_LastCb(t6)
	sw	t9, State_LastY(t6)
	sw	AT, State_Resume(t6)
	jr	ra
	ori	v0, zero, 1
