/*
 * Offsets and flags of the game's structures for the assembly sources of the
 * 3D library. The structures themselves are declared in the C++ headers.
 */
#ifndef M3DASM_INC_H
#define M3DASM_INC_H

#include <ASM.H>
#include <GTEREG_S.H>

/*
 * The commands of the GTE. Sony's INLINE_S.H has them as marks for DMPSX, which
 * refuses a command right behind an mfc2, and the library has such places. So
 * they are written here as the coprocessor instructions themselves.
 */
#define RTPS			c2 0x0180001
#define NCLIP			c2 0x1400006
#define DPCS			c2 0x0780010
#define NCCS			c2 0x108041b
#define DCPL			c2 0x0680029
#define DPCT			c2 0x0f8002a
#define MVMVA(sf, mx, v, cv, lm)	c2 (0x0400012 | sf << 19 | mx << 17 | v << 15 | cv << 13 | lm << 10)
#define OP(sf)			c2 (0x170000c | sf << 19)
#define SQR(sf)			c2 (0x0a00428 | sf << 19)
#define GPF(sf)			c2 (0x190003d | sf << 19)
#define GPL(sf)			c2 (0x1a0003e | sf << 19)

/* Item */
#define ITEM_FLAGS		0
#define ITEM_INQUIRY		2
#define ITEM_X			4
#define ITEM_Y			8
#define ITEM_Z			12
#define ITEM_RX			16
#define ITEM_RZ			20
#define ITEM_MODEL		22
#define ITEM_REGION		27
#define ITEM_NEXTITEM		28
#define ITEM_XSCALE		36
#define ITEM_YSCALE		38
#define ITEM_ZSCALE		40

/* Item flags */
#define ITEMFLAGS_INACTIVE	0x0001
#define ITEMFLAGS_ISSUPER	0x0002
#define ITEMFLAGS_NONCOLLIDABLE	0x0020
#define ITEMFLAGS_INACTIVE2	0x0040
#define ITEMFLAGS_SCALED	0x0200
#define ITEMFLAGS_INVISIBLE	0x1000
#define ITEMFLAGS_IGNOREDPQ	0x2000
#define ITEMFLAGS_CULL		0x8000

/* SPSXRegion */
#define PSXREGION_LOCALMODELTABLE	16

/* SModel: the halves of a range are its maximum and its minimum */
#define MODEL_NUMVERTS		2
#define MODEL_NUMNORMS		4
#define MODEL_NUMFACES		6
#define MODEL_RADIUS		8
#define MODEL_BOX_X		12
#define MODEL_BOX_Y		16
#define MODEL_BOX_Z		20

/* Marks in the fourth halfword of a model's vertex */
#define Joint_Save		0x01	/* a later part uses this vertex too */
#define Joint_Reuse		0x02	/* take the vertex of an earlier part */
#define Joint_Sprite		0x10	/* corner of a sprite */

/* Face of a model */
#define FACE_FLAGS		0
#define FACE_VERTEXNUMS		4
#define FACE_COLOUR		8
#define FACE_NORMAL		12
#define FACE_TEXTURE		16
#define Face_Clut		18
#define FACE_UV01		20
#define Face_TPage		22
#define FACE_UV23		24
#define Face_UV3		26
#define FACE_TEXWIN		28

/* Face flags */
#define FACEFLAGS_TEXTURED	0x0001
#define FACEFLAGS_RELATIVEUVS	0x0002
#define FACEFLAGS_LIT		0x0004
#define FACEFLAGS_GOURAUD	0x0008
#define FACEFLAGS_TRIANGLE	0x0010
#define FACEFLAGS_TILED		0x0020
#define FACEFLAGS_TRANSPARENT	0x0040
#define FACEFLAGS_TRANSRATELO	0x0080
#define FACEFLAGS_TRANSRATEHI	0x0100
#define FACEFLAGS_TRANSRATE	(FACEFLAGS_TRANSRATELO|FACEFLAGS_TRANSRATEHI)
#define FACEFLAGS_DOUBLESIDED	0x0200
#define FACEFLAGS_STRIPDEPTH	0x0400	/* each part of a cut face has its own depth */
#define FACEFLAGS_VERTEXCOLOURS	0x0800
#define FACEFLAGS_SUBDIVIDABLE	0x1000
#define FACEFLAGS_PRIORITYPUSH	0x2000
#define FACEFLAGS_PRIORITYPUSH2	0x4000	/* with FACEFLAGS_PRIORITYPUSH: the third value */

/* SProjectedVertex, and the SRotatedVertex that belongs to it */
#define Vertex_XY		0
#define Vertex_Z		4
#define Vertex_Outcode		6
#define Vertex_RotatedXY	(MAXVERTICES*8+Rotated_XY)
#define Vertex_Special		(MAXVERTICES*8+Rotated_Special)
#define MAXVERTICES		400

#define Rotated_XY		0
#define Rotated_Special		4	/* light or reflection map coordinates */

/* Bits of an outcode. The high byte has the complement of each. */
#define Outcode_GteError	0x40

/* SCamera */
#define SCAMERA_POSITION_X	4
#define SCAMERA_POSITION_Y	8
#define SCAMERA_POSITION_Z	12
#define Camera_TransformR13R21	56
#define Camera_TransformR22R23	60

/* SViewport */
#define Viewport_RightBottom	0
#define Viewport_LeftTop	4
#define Viewport_HitherYon	8
#define Viewport_Yon		10
#define Viewport_Center		16

/* MATRIX and SMatrix: position after the rotation */
#define Matrix_X		20
#define Matrix_Y		24
#define Matrix_Z		28
#define SMatrix_X		18
#define SMatrix_Y		20
#define SMatrix_Z		22

/* SLineInfo */
#define LINEINFO_START_X	0
#define LINEINFO_START_Y	4
#define LINEINFO_START_Z	8
#define LINEINFO_END_X		12
#define LINEINFO_END_Y		16
#define LINEINFO_END_Z		20
#define LINEINFO_DISTANCE	64
#define LINEINFO_LENGTH		68
#define LINEINFO_PITEM		104
#define LINEINFO_POSITION	108
#define LINEINFO_POSITION_Y	112
#define LINEINFO_POSITION_Z	116
#define LINEINFO_PFACE		128
#define LINEINFO_MODEL		132
#define LINEINFO_RECORDTRIGGERZONEHITS	136

/* NearestHit */
#define SHIT_PFACE		4
#define SHIT_NORMAL		8

/* SClipLineBuf */
#define SCLIPLINEBUF_WORLDPOSA_X	0
#define SCLIPLINEBUF_WORLDPOSA_Y	4
#define SCLIPLINEBUF_WORLDPOSA_Z	8
#define SCLIPLINEBUF_WORLDPOSB_X	12
#define SCLIPLINEBUF_WORLDPOSB_Y	16
#define SCLIPLINEBUF_WORLDPOSB_Z	20
#define SCLIPLINEBUF_Y0X0A	24
#define SCLIPLINEBUF_ALPHAA	32
#define SCLIPLINEBUF_ZA		40
#define SCLIPLINEBUF_WORKSPACE	48
#define Clip_EndDistances	72

/*
 * The scratchpad while faces are drawn. A large face is cut with a grid of 8 by
 * 8 points of 16 bytes. The second word of a point is not used by the grid, and
 * the variables of the renderer are kept there.
 */
#define GXY			0
#define GUV			8
#define GRGB			12
#define GSIZE			16
#define GROWSIZE		128

#define SCRATCH_FACE		20	/* registers saved while a face is cut */
#define SCRATCH_ORDERINGTABLE	36
#define SCRATCH_SAVEDA2		52
#define SCRATCH_FACECOUNT	68
#define SCRATCH_PACKET		84
#define SCRATCH_SAVEDS7		100
#define SCRATCH_DEPTH		116
#define SCRATCH_FACEFLAGS	132
#define SCRATCH_SAVEDS6		148
#define SCRATCH_SAVEDS5		164
#define SCRATCH_SAVEDS4		180
#define SCRATCH_DPQMIN		644	/* depth at which faces start to fade */
#define SCRATCH_DPQSHIFT	660
#define SCRATCH_CLIPCOUNT	676
#define SCRATCH_OTPUSHBACK	692
#define SCRATCH_OTPUSHBACK2	708
#define SCRATCH_REFLECTED	724
#define SCRATCH_DPQ		740

#define SCRATCH_OTPUSHBACK3	836
#define SCRATCH_FADECOLOUR	852
#define SCRATCH_REFMAPCLUT	868
#define SCRATCH_REFMAPTPAGE	884
#define SCRATCH_SXY0		900	/* corners of a face that fades */
#define SCRATCH_SXY1		916
#define SCRATCH_SXY2		932
#define SCRATCH_SXY3		948
#define SCRATCH_CLIPPEDFACE	964
#define SCRATCH_FREEVERTEX	980
#define SCRATCH_TINT		996
#define SCRATCH_GLOBALFACEFLAGS	1012	/* flags to keep, flags to set */

/* The scratchpad while M3dAsm_GetReflectionMapping uses the GTE */
#define Reflect_SavedTRX	0
#define Reflect_SavedTRY	4
#define Reflect_SavedTRZ	8
#define Reflect_SavedOFX	12
#define Reflect_SavedOFY	16
#define Reflect_SavedH		20
#define Reflect_SavedLight	24	/* both matrices are five words */
#define Reflect_SavedRotation	44

/* The scratchpad while M3dAsm_LineColijPreprocessItems tests items */
#define Bounds_SavedS0		0
#define Bounds_SavedS1		4
#define Bounds_SavedS2		8
#define Bounds_SavedS3		12
#define Bounds_SavedS4		16
#define Bounds_SavedS5		20
#define Bounds_SavedS6		24	/* zoned lists only */
#define Bounds_Model		24
#define Bounds_Item		28
#define Bounds_Regions		32
#define Bounds_ReturnAddress	36
#define Bounds_Matrix		40
#define Bounds_LineMinX		60
#define Bounds_LineMinY		64
#define Bounds_LineMinZ		68
#define Bounds_LineMaxX		72
#define Bounds_LineMaxY		76
#define Bounds_LineMaxZ		80

#define Bounds_Flips		84

#endif /* M3DASM_INC_H */
