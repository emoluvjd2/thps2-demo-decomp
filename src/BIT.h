// Declarations for BIT.cpp's particles and effects.
#ifndef BIT_INC_H
#define BIT_INC_H

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

struct Texture;
struct CChunkBit;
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
struct CSpecialDisplay;

/** Values of CBit::mType; most kinds of bit leave it 0. */
enum BitType {
    BITTYPE_LIGHT = 2,
    BITTYPE_QUADFRAGMENT = 6
};

/** Flag of a CQuadBit that subtracts its color from the picture. */
enum { SUBTRACTIVETRANS = 4 };

/** Shift by which sparks slow down: every frame takes an eighth of the speed. */
enum { SparkFriction = 3 };

/**
 * Sparks and other extras are left out while this many bits are alive, or when the
 * big heap has fewer free bytes than this.
 */
enum { MaxBitsForEffects = 200, MinMemoryForEffects = 10000 };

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

/** Set the shared spark emitter's base trajectory angles. */
void Bit_SetSparkTrajectory(const CSVector &trajectory);

/** Set the random angular cone applied around the spark trajectory. */
void Bit_SetSparkTrajectoryCone(const CSVector &cone);

/** Convert a magnitude into a randomized velocity using the spark settings. */
void Bit_CalculateSparkVelocity(CVector &velocity, Sint32 magnitude);

/** Set the size assigned to subsequently constructed sparks. */
void Bit_SetSparkSize(Uint32 size);

/** Set the initial color assigned to subsequently constructed sparks. */
void Bit_SetSparkRGB(
    Uint8 r, Uint8 g, Uint8 b);

/** Set the per-frame color fade assigned to new sparks. */
void Bit_SetSparkFadeRGB(
    Uint8 r, Uint8 g, Uint8 b);

/** Heads of the transient-effect lists traversed by the bit system. */
extern CNonRenderedBit *NonRenderedBitList;
extern CFlatBit *FlatBitList;
extern CLinked2EndedBit *Linked2EndedBitList;
extern CPixel *PixelList;
extern CQuadBit *QuadBitList;
extern CGenPoly *GenPolyList;
extern CChunkBit *ChunkBitList;
extern CGlow *GlowList;
extern CGlassBit *GlassList;
extern CSpecialDisplay *SpecialDisplayList;
extern CPolyLine *PolyLineList;
extern CGPolyLine *GPolyLineList;
extern CGLine *GLineList;

/** Number of live transient bit effects. */
extern Sint32 BitCount;

/** Texture used by projected blob shadows. */
extern Texture *pShadowTexture;

/** Cache selection and heap use across all transient effects. */
extern Sint32 UseCacheForBits;
extern Sint32 TotalBitUsage;

/** Nonzero when newly constructed sparks use semi-transparency. */
extern bool SparkSemiTrans;

#endif // BIT_INC_H
