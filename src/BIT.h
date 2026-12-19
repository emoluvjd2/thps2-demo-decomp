// Declarations for BIT.cpp's particles and effects.
#ifndef BIT_INC_H
#define BIT_INC_H

#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

struct SAnimFrame;
struct SDoubleBuffer;
struct SViewport;
struct Texture;
struct CBit;
struct CChunkBit;
struct CFT4Bit;
struct CFlatBit;
struct CGLine;
struct CGPolyLine;
struct CGenPoly;
struct CGlassBit;
struct CGlow;
struct CLinked2EndedBit;
struct CNonRenderedBit;
struct CPixel;
struct CPolyLine;
struct CQuadBit;
struct CSVector;
struct CSpecialDisplay;
struct CVector;
struct CWobblyGlow;

/** Empty every effect list and look up the shared effect animations. */
void Bit_Init(void);

/** Move the live bits in every transient-effect list. */
void Bit_Move(void);

/** Delete the dead bits from every transient-effect list. */
void Bit_RemoveDeadBits(void);

/** Draw every transient-effect list into the viewport ordering table. */
void Bit_Display(void);

/** Delete every unprotected bit in all transient-effect lists. */
void Bit_DeleteAll(void);

/** Select whether new transient bits may use the shared effect cache. */
extern int UseCacheForBits;

/** Set the shared spark emitter's base trajectory angles. */
void Bit_SetSparkTrajectory(const CSVector &trajectory);

/** Set the random angular cone applied around the spark trajectory. */
void Bit_SetSparkTrajectoryCone(const CSVector &cone);

/** Convert a magnitude into a randomized velocity using the spark settings. */
void Bit_CalculateSparkVelocity(CVector &velocity, int magnitude);

/** Set the size assigned to subsequently constructed sparks. */
void Bit_SetSparkSize(unsigned int size);

/** Set the initial colour assigned to subsequently constructed sparks. */
void Bit_SetSparkRGB(
    unsigned char r, unsigned char g, unsigned char b);

/** Set the per-frame colour fade assigned to new sparks. */
void Bit_SetSparkFadeRGB(
    unsigned char r, unsigned char g, unsigned char b);

// Effect-list heads and spark state, in BIT.cpp's data order.
/** Number of live transient bit effects. */
extern int BitCount;
/** Head of the non-rendered transient-bit list. */
extern CNonRenderedBit *NonRenderedBitList;
extern CFlatBit *FlatBitList;                   // 0x800D9ABC
extern CLinked2EndedBit *Linked2EndedBitList;   // 0x800D9AC0
extern CPixel *PixelList;                       // 0x800D9AC4
extern CQuadBit *QuadBitList;                   // 0x800D9AC8
extern CGenPoly *GenPolyList;                   // 0x800D9ACC
extern CChunkBit *ChunkBitList;                 // 0x800D9AD0
extern CGlow *GlowList;                         // 0x800D9AD4
extern CGlassBit *GlassList;                    // 0x800D9AD8
extern CSpecialDisplay *SpecialDisplayList;     // 0x800D9ADC
/** Head of the flat polyline-effect list. */
extern CPolyLine *PolyLineList;
/** Head of the Gouraud polyline-effect list. */
extern CGPolyLine *GPolyLineList;
/** Head of the Gouraud line-effect list. */
extern CGLine *GLineList;
extern DR_TPAGE StoredTPagePrim;     // 0x800D9AEC
extern CVECTOR SparkFadeRGB;         // 0x800D996C
extern CVECTOR SparkRGB;             // 0x800D9968
/** Nonzero when newly constructed sparks use semi-transparency. */
extern bool SparkSemiTrans;
extern unsigned int SparkSize;       // 0x800D9960
extern CSVector SparkTrajectory;     // 0x800D9950
extern CSVector SparkTrajectoryCone; // 0x800D9958
/** Heap bytes currently allocated to transient bit effects. */
extern int TotalBitUsage;
/** Texture used by projected blob shadows. */
extern Texture *pShadowTexture;

#endif // BIT_INC_H
