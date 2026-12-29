// BIT.cpp -- Transient effect bits: particles, sparks, glows, ribbons, lines, fragments

#include "TYPES.h"
#include "BIT.h"
#include "BUTTONSANIM.h"
#include "CAMERASELECTION.h"
#include "PDOUBLEBUFFER.h"
#include "MAIN.h"
#include "DB.h"
#include "globals.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBETC.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "TEXTURE.h"
#include "SPOOLANIM.h"
#include "CBIT.h"
#include "CSPECIALDISPLAY.h"
#include "CNONRENDEREDBIT.h"
#include "CFT4BIT.h"
#include "CQUADBIT.h"
#include "SRIBBONPOINT.h"
#include "SLINESEG.h"
#include "CPOLYLINE.h"
#include "CGPOLYLINE.h"
#include "CGLINE.h"
#include "MEM.h"
#include <LIBGPU.H>
#include "RCOSSIN.h"
#include "QUICKANIMLOOKUP.h"
#include "SCAMERA.h"
#include "SVIEWPORT.h"
#include "SPOOL.h"
#include "M3DMATHS.h"
#include "M3DASM.h"
#include "CVECTOROPS.h"
#include "CGENPOLY.h"
#include "CCHUNKBIT.h"
#include "CGLOW.h"
#include "CWOBBLYGLOW.h"
#include "CFLATBIT.h"
#include "CLINKED2ENDEDBIT.h"
#include "CPIXEL.h"
#include "CSPARK.h"
#include "CSIMPLEANIM.h"
#include "CMOTIONBLUR.h"
#include "CMOTIONBLURIMMORTAL.h"
#include "CFRAG.h"
#include "CGOURAUDRIBBON.h"
#include "CTEXTUREDRIBBON.h"
#include "CRIBBON.h"
#include "CSMOKETRAIL.h"
#include "CGLASSBIT.h"
#include "GPUCODES.h"
#include "IMAGEBASE.h"

/**
 * M3dAsm_ClipLine projects the two input endpoints into packed screen coordinates.
 * ClipFraction bounds the visible interval along the line, with 4096 at the end.
 * Only the clipping path computes signed distances to the six frustum planes.
 */
struct SClipLineBuf {
    CVector Input[2];
    Uint32 Output[2];
    Sint32 ClipFraction[2];
    Sint32 Depth[2];
    Sint32 PlaneDistance[2][6];
};

/** Scratchpad projection record used by both ribbon display routines. */
struct SCalcBuffer {
    Sint32 Pos;
    Sint32 NormalX;
    Sint32 NormalY;
    long Zed;
    Sint32 ScrWidth;
    Sint32 ScrWidthB;
    Sint32 Bad;
};

/** Bytes allocated for bit effects and their buffers, plus four per block. */
Sint32 TotalBitUsage = 0;

/** Number of live transient bit effects. */
Sint32 BitCount = 0;

/** Meant to choose cached storage for bits; both choices use the same heap. */
Sint32 UseCacheForBits = 1;

// Animations that Bit_Init looks up into QuickAnimLookup.
static char *AnimNames[] = {
    "SHADOW",
    "SMOKE",
    "orbit",
    "ribbon",
    "smtile",
    "Buttons",
};
static const Sint32 NUMQUICKANIMLOOKUPS = sizeof(AnimNames) / sizeof(AnimNames[0]);
SAnimFrame *QuickAnimLookup[NUMQUICKANIMLOOKUPS] = {};

/** Checksum of the name of the shadow texture. */
enum { ShadowTextureChecksum = 0x2A3B2550 };

/**
 * Shadow texture and the settings applied to newly constructed sparks.
 */
Texture *pShadowTexture = 0;
CSVector SparkTrajectory;
CSVector SparkTrajectoryCone;
Uint32 SparkSize = 1;
bool SparkSemiTrans = true;
CVECTOR SparkRGB = {128, 128, 128, 0};
CVECTOR SparkFadeRGB = {4, 4, 4, 8};

/** Set the semi-transparency bit in the GPU command byte of a packed color. */
static const Uint32 BitSemiTransparent = SemiTransparentCode << 24;

/** Flat textured quads start with neutral modulation on every channel. */
static const Uint32 BitDefaultFT4 = (PolyFT4Code << 24) | NeutralColor;
static const Uint32 BitCommandMask = ~RGBMask;

/** Semi-transparent Gouraud triangles and quads, with RGB in the low bytes. */
static const Uint32 BitTranslucentG3 = (PolyG3Code << 24) | BitSemiTransparent;
static const Uint32 BitTranslucentG4 = (PolyG4Code << 24) | BitSemiTransparent;

/** Spokes of a glow that is made without its own numbers. */
enum { SimpleGlowSpokes = 8 };

/** How pieces of glass fall: the pull, how often they bounce and how far their corners scatter. */
enum { GlassGravity = 10000, GlassBounces = 2, GlassScatter = 50 };

/** A flat picture narrower than this many pixels is drawn 2 pixels wide, one lower than this 1 pixel high. */
enum { SmallFlatSize = 5 };

/** Ribbons never get thinner than this many pixels to either side. */
enum { MinRibbonWidth = 2 };

/** Pixels that a ribbon one unit wide takes up at a distance of one unit. */
enum { RibbonProjection = 400 };

/** Width of the screen for which the directions across a ribbon are worked out. */
enum { RibbonScreenWidth = 320 };

/** Effect-list heads and the draw-tpage primitive Bit_Init builds. */
CNonRenderedBit *NonRenderedBitList;
CFlatBit *FlatBitList;
CLinked2EndedBit *Linked2EndedBitList;
CPixel *PixelList;
CQuadBit *QuadBitList;
CGenPoly *GenPolyList;
CChunkBit *ChunkBitList;
CGlow *GlowList;
CGlassBit *GlassList;
CSpecialDisplay *SpecialDisplayList;
CPolyLine *PolyLineList;
CGPolyLine *GPolyLineList;
CGLine *GLineList;
DR_TPAGE StoredTPagePrim;

/**
 * Project a fixed-point world position, relative to the active Mike camera,
 * through the current GTE transform.
 *
 * @param Pos  Fixed-point world position.
 * @param yx  Receives the packed projected screen coordinates.
 * @return Projected depth.
 */
long Transform(const CVector &Pos, Sint32 &yx)
{
    long Zed;
    CVector Temp;
    Temp.vx = (Pos.vx >> FRACBITS) - MikeCamera[Camera_CurrentMikeCamera].Position.vx;
    Temp.vy = (Pos.vy >> FRACBITS) - MikeCamera[Camera_CurrentMikeCamera].Position.vy;
    Temp.vz = (Pos.vz >> FRACBITS) - MikeCamera[Camera_CurrentMikeCamera].Position.vz;

    gte_ldlv0(&Temp);
    gte_rtps();
    gte_stsxy(&yx);
    gte_stlvnl2(&Zed);
    return Zed;
}

/**
 * Clear the live-bit count and every effect list, build the stored draw-tpage
 * primitive, and look up the shared effect animations and shadow texture.
 */
void Bit_Init(void)
{
    BitCount = 0;
    NonRenderedBitList = 0;
    FlatBitList = 0;
    Linked2EndedBitList = 0;
    PixelList = 0;
    PolyLineList = 0;
    GPolyLineList = 0;
    QuadBitList = 0;
    GenPolyList = 0;
    ChunkBitList = 0;
    GlowList = 0;
    GlassList = 0;
    GLineList = 0;
    SpecialDisplayList = 0;
    SetDrawTPage(&StoredTPagePrim, 1, 1, GetTPage(Texture4Bit, TransAdd, 0, 0));
    for (Sint32 i = 0; i < NUMQUICKANIMLOOKUPS; ++i)
    {
        QuickAnimLookup[i] = Spool_FindAnim(AnimNames[i]);
    }
    ButtonsAnim = Spool_FindAnim("Buttons");
    pShadowTexture = Spool_FindTextureEntry(ShadowTextureChecksum);
}

/**
 * Delete every unprotected bit in a list.
 *
 * @param pBitList  First bit in the list.
 */
void DeleteBitList(CBit *pBitList)
{
    CBit *pList = pBitList;
    if (pList == 0)
        return;

    CBit *pNext = pList->mNext;
    while (pList != 0)
    {
        if (!pList->mProtected)
            delete pList;
        pList = pNext;
        if (pList != 0)
            pNext = pList->mNext;
    }
}

/**
 * Delete every unprotected bit in all transient-effect lists.
 */
void Bit_DeleteAll(void)
{
    DeleteBitList(NonRenderedBitList);
    DeleteBitList(FlatBitList);
    DeleteBitList(Linked2EndedBitList);
    DeleteBitList(PixelList);
    DeleteBitList(PolyLineList);
    DeleteBitList(GPolyLineList);
    DeleteBitList(QuadBitList);
    DeleteBitList(GenPolyList);
    DeleteBitList(ChunkBitList);
    DeleteBitList(GlowList);
    DeleteBitList(GlassList);
    DeleteBitList(GLineList);
    DeleteBitList(SpecialDisplayList);
}

/**
 * Delete every bit in a list that is marked dead.
 *
 * @param pBit  First bit in the list.
 */
static void RemoveDeadBits(CBit *pBit)
{
    if (pBit == 0)
        return;

    CBit *pNext = pBit->mNext;
    while (pBit != 0)
    {
        if (pBit->mDead)
            delete pBit;
        pBit = pNext;
        if (pBit != 0)
            pNext = pBit->mNext;
    }
}

/**
 * Delete the dead bits from every transient-effect list.
 */
void Bit_RemoveDeadBits(void)
{
    RemoveDeadBits(NonRenderedBitList);
    RemoveDeadBits(FlatBitList);
    RemoveDeadBits(Linked2EndedBitList);
    RemoveDeadBits(PixelList);
    RemoveDeadBits(PolyLineList);
    RemoveDeadBits(GPolyLineList);
    RemoveDeadBits(QuadBitList);
    RemoveDeadBits(GenPolyList);
    RemoveDeadBits(ChunkBitList);
    RemoveDeadBits(GlowList);
    RemoveDeadBits(GlassList);
    RemoveDeadBits(GLineList);
    RemoveDeadBits(SpecialDisplayList);
}

/**
 * Allocate zeroed storage for a bit and add its size, rounded up to a
 * whole word, plus the allocation overhead to TotalBitUsage.
 *
 * @param size  Size of the bit object in bytes.
 * @return Zero-initialized storage allocated for the bit object.
 */
void *CBit::operator new(Uint32 size) throw()
{
    void *pnew;
    // The cache flag makes no difference: both cases allocate on the small heap.
    if (UseCacheForBits)
        pnew = Mem_New(size, SMALLHEAP, 1);
    else
        pnew = Mem_New(size, SMALLHEAP, 1);

    size = (size + 3) & ~3;
    TotalBitUsage += size + MemAllocationOverhead;

    Uint32 *p = (Uint32 *)pnew;
    for (Sint32 i = 0; i < size / sizeof(*p); ++i)
        *p++ = 0;
    return pnew;
}

/**
 * Deduct the allocation from TotalBitUsage and release its storage.
 *
 * @param p Allocated bit storage to release.
 */
void CBit::operator delete(void *p)
{
    TotalBitUsage -= Mem_GetBlockSize(p) + MemAllocationOverhead;
    Mem_Delete(p);
}

/**
 * Insert this bit at the head of a doubly linked list.
 *
 * @param p Address of the list head receiving this bit.
 */
void CBit::AttachTo(void *p)
{
    CBit **pList = (CBit **)p;
    mNext = *pList;
    mPrevious = 0;
    *pList = this;
    if (mNext != 0)
        mNext->mPrevious = this;
}

/**
 * Unlink this bit from a doubly linked list, advancing the head when it
 * points at this bit.
 *
 * @param p Address of the list head from which this bit is removed.
 */
void CBit::DeleteFrom(void *p)
{
    CBit **pList = (CBit **)p;
    if (mNext != 0)
        mNext->mPrevious = mPrevious;
    if (mPrevious != 0)
        mPrevious->mNext = mNext;

    if (*pList == this)
        *pList = mNext;
}

/**
 * Mark this bit dead; RemoveDeadBits deletes it later.
 */
void CBit::Die()
{
    mDead = 1;
}

/**
 * Set the bit's world position.
 *
 * @param pos  New fixed-point world position.
 */
void CBit::SetPos(const CVector &pos)
{
    mPos = pos;
}

/**
 * Start with a friction of 1, which takes half of the speed each frame, and count
 * the bit in BitCount.
 */
CBit::CBit()
{
    mFric.Set(1, 1, 1);
    BitCount++;
}

/**
 * Decrement BitCount.
 */
CBit::~CBit()
{
    BitCount--;
}

/**
 * Attach the display to SpecialDisplayList.
 */
CSpecialDisplay::CSpecialDisplay()
{
    AttachTo(&SpecialDisplayList);
}

/**
 * Unlink the display from SpecialDisplayList.
 */
CSpecialDisplay::~CSpecialDisplay()
{
    DeleteFrom(&SpecialDisplayList);
}

/**
 * Attach the bit to NonRenderedBitList.
 */
CNonRenderedBit::CNonRenderedBit()
{
    AttachTo(&NonRenderedBitList);
}

/**
 * Unlink the bit from NonRenderedBitList.
 */
CNonRenderedBit::~CNonRenderedBit()
{
    DeleteFrom(&NonRenderedBitList);
}

/** Texture animations advance in steps of 1/256 of a frame. */
enum { FrameFractionBits = 8 };

/** Speed of an animation that goes on by a whole frame at a time. */
enum { BITS_30FPS = 1 << FrameFractionBits };

/** Scale of a textured bit that is made without its own. */
enum { DefaultBitScale = 400 };

/**
 * Start with an animation of half a frame per tick, the default scale and the color
 * that leaves a texture as it is.
 */
CFT4Bit::CFT4Bit()
{
    mAnimSpeed = BITS_30FPS / 2;
    mScale = DefaultBitScale;
    mCodeBGR = BitDefaultFT4;
}

/**
 * Destroy a textured bit.
 */
CFT4Bit::~CFT4Bit()
{
}

/**
 * Set the bit's display scale.
 *
 * @param s  New fixed-point scale.
 */
void CFT4Bit::SetScale(Uint16 s)
{
    mScale = s;
}

/**
 * Enable semi-transparency in the bit's primitive code.
 */
void CFT4Bit::SetSemiTransparent()
{
    mCodeBGR |= BitSemiTransparent;
}

/**
 * Replace the RGB tint, keeping the primitive code byte.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CFT4Bit::SetTint(Uint8 r, Uint8 g, Uint8 b)
{
    mCodeBGR = (mCodeBGR & BitCommandMask) |
               (b << 16) | (g << 8) | r;
}

/**
 * Set the amount Fade subtracts from each tint channel.
 *
 * @param decay  Amount subtracted from each tint channel per update.
 */
void CFT4Bit::SetTransDecay(Sint32 decay)
{
    mTransDecay = decay;
}

/**
 * Restart a loaded animation at frame zero. The packet stores its frame
 * count in the word immediately before the frames.
 *
 * @param pName  Name of an animation present in the loaded packets.
 */
void CFT4Bit::SetAnim(char *pName)
{
    mpPSXAnim = Spool_FindAnim(pName);
    mNumFrames = Spool_AnimHeader(mpPSXAnim).NumFrames;
    mFrame = 0;
    mFrameFrac = 0;
    mpPSXFrame = mpPSXAnim;
}

/**
 * Jump to an animation frame and clear the fractional frame position.
 *
 * @param frame  Animation frame index.
 */
void CFT4Bit::SetFrame(Sint32 frame)
{
    mFrame = frame;
    mFrameFrac = 0;
    mpPSXFrame = mpPSXAnim + mFrame;
}

/**
 * Advance the animation and point at the new frame without wrapping.
 */
void CFT4Bit::IncFrame()
{
    Sint16 frame = (mFrame << FrameFractionBits) | mFrameFrac;

    frame += (mAnimSpeed * TimeScale) >> FrameFractionBits;
    mFrame = frame >> FrameFractionBits;
    mFrameFrac = frame;
    mpPSXFrame = mpPSXAnim + mFrame;
}

/**
 * Advance the frame position as IncFrame does, returning to frame 0 once
 * the whole frame reaches mNumFrames, and update the current frame pointer.
 */
void CFT4Bit::IncFrameWithWrap()
{
    Sint16 frame = (mFrame << FrameFractionBits) | mFrameFrac;

    frame += (mAnimSpeed * TimeScale) >> FrameFractionBits;
    mFrame = frame >> FrameFractionBits;
    mFrameFrac = frame;
    // Preserve the fractional byte when the whole frame wraps.
    if (mFrame >= mNumFrames)
        mFrame = 0;
    mpPSXFrame = mpPSXAnim + mFrame;
}

/**
 * Jump to a random frame of the current animation.
 */
void CFT4Bit::ChooseRandomFrame()
{
    mFrame = Rnd(mNumFrames);
    mpPSXFrame = mpPSXAnim + mFrame;
}

/**
 * Reduce the scale by mScaleDecay, clamping at zero.  A bit already at
 * zero scale is complete and dies when requested.
 *
 * @param die  Nonzero to destroy a bit whose scale was already zero.
 * @return 1 if the scale was zero on entry, otherwise 0.
 */
Sint32 CFT4Bit::Shrink(Sint32 die)
{
    if (mScale == 0)
    {
        if (die)
            Die();
        return 1;
    }

    mScale -= mScaleDecay;
    if (mScale < 0)
        mScale = 0;
    return 0;
}

/**
 * Reduce each tint channel by mTransDecay, clamping at zero.  A bit whose
 * tint is already black is complete, and dies when requested.
 *
 * @param die  Nonzero to destroy the bit once its tint reaches black.
 * @return 1 when fading is complete; otherwise 0.
 */
Sint32 CFT4Bit::Fade(Sint32 die)
{
    if ((mCodeBGR & RGBMask) == 0)
    {
        if (die) Die();
        return 1;
    }
    else
    {
        // Unpack just the three color bytes, leaving the GPU command intact.
        Uint8 r = mCodeBGR;
        Uint8 g = mCodeBGR >> 8;
        Uint8 b = mCodeBGR >> 16;
        if (r < mTransDecay) r = 0;
        else r -= mTransDecay;
        if (g < mTransDecay) g = 0;
        else g -= mTransDecay;
        if (b < mTransDecay) b = 0;
        else b -= mTransDecay;

        mCodeBGR = (mCodeBGR & BitCommandMask) | (b << 16) | (g << 8) | r;
        return 0;
    }
}

/**
 * Set a mid-gray POLY_FT4 code and color word and attach the quad to
 * QuadBitList.
 */
CQuadBit::CQuadBit()
{
    mCodeBGR = BitDefaultFT4;
    AttachTo(&QuadBitList);
}

/**
 * Unlink the quad from QuadBitList.
 */
CQuadBit::~CQuadBit()
{
    DeleteFrom(&QuadBitList);
}

/**
 * Use the texture of one frame of a named animation.
 *
 * @param pAnimName  Animation name.
 * @param Frame  Animation frame index.
 */
void CQuadBit::SetTexture(char *pAnimName, Sint32 Frame)
{
    mpTexture = Spool_FindAnim(pAnimName)[Frame].pTexture;
}

/**
 * Set bits in the quad's flag byte.
 *
 * @param b  Flag bits to set.
 */
void CQuadBit::FlagOn(Uint8 b)
{
    mFlags |= b;
}

/**
 * Enable semi-transparency in the quad's primitive code.
 */
void CQuadBit::SetSemiTransparent()
{
    mCodeBGR |= BitSemiTransparent;
}

/**
 * Set all three tint channels to one intensity, keeping the primitive code.
 *
 * @param t  Grayscale intensity copied into all three tint channels.
 */
void CQuadBit::SetTransparency(Uint8 t)
{
    mCodeBGR = (mCodeBGR & BitCommandMask) |
               (t << 16) | (t << 8) | t;
}

/**
 * Build this quad's corners around a center from two scaled basis vectors
 * perpendicular to a normal.
 *
 * @param Position  Quad center position.
 * @param Normal  Surface normal used to derive the quad basis.
 * @param dx  Scale along the first derived basis vector.
 * @param dy  Scale along the second derived basis vector.
 * @param Angle  Unused.
 */
void CQuadBit::OrientUsing(const CVector &Position, const SVECTOR &Normal,
                           Sint32 dx, Sint32 dy, Sint32 Angle)
{
    CVector b1;
    CVector b2;
    Sint32 l1;
    Sint32 l2;

    b1.vz = Normal.vy;
    b1.vx = 0;
    b1.vy = -Normal.vz;
    b2.vx = b1.vz * b1.vz + Normal.vz * Normal.vz;
    b2.vy = -Normal.vx * Normal.vy;
    b2.vz = b1.vy * Normal.vx;
    l1 = b1.Length();
    l2 = b2.Length();
    b1 = (b1 * dx) / l1;
    b2 = (b2 * dy) / l2;
    mPos = Position - b1 - b2;
    mPosB = Position + b1 - b2;
    mPosC = Position - b1 + b2;
    mPosD = Position + b1 + b2;
}

/**
 * Unlink the polygon from GenPolyList.
 */
CGenPoly::~CGenPoly()
{
    DeleteFrom(&GenPolyList);
}

/**
 * Copy the three triangle corners, place the fourth corner along the
 * triangle's unit normal at a random distance of 128 to 223 from the chunk's
 * own position, and attach the chunk to ChunkBitList.
 *
 * @param a First triangle corner.
 * @param b Second triangle corner.
 * @param c Third triangle corner.
 */
CChunkBit::CChunkBit(const CSVector &a, const CSVector &b, const CSVector &c)
{
    mType = BITTYPE_QUADFRAGMENT;
    mPosA.vx = a.vx;
    mPosA.vy = a.vy;
    mPosA.vz = a.vz;
    mPosB.vx = b.vx;
    mPosB.vy = b.vy;
    mPosB.vz = b.vz;
    mPosC.vx = c.vx;
    mPosC.vy = c.vy;
    mPosC.vz = c.vz;

    CVector ca(c.vx - a.vx, c.vy - a.vy, c.vz - a.vz);
    CVector ba(b.vx - a.vx, b.vy - a.vy, b.vz - a.vz);
    CVector cprod;
    CVector norm;
    cprod.vx = ca.vy * ba.vz - ca.vz * ba.vy;
    cprod.vy = ca.vz * ba.vx - ca.vx * ba.vz;
    cprod.vz = ca.vx * ba.vy - ca.vy * ba.vx;
    Utils_CalcUnit(norm, cprod);
    Sint32 mul = Rnd(96) + 128;
    mPosD.vx = (norm.vx * mul) >> FRACBITS;
    mPosD.vy = (norm.vy * mul) >> FRACBITS;
    mPosD.vz = (norm.vz * mul) >> FRACBITS;
    AttachTo(&ChunkBitList);
}

/**
 * Unlink the chunk from ChunkBitList.
 */
CChunkBit::~CChunkBit()
{
    DeleteFrom(&ChunkBitList);
}

/** Scale each channel by a 12-bit fraction before packing the GPU color. */
#define ShadeChunk(r, g, b, mul) \
    ((((b) * (mul)) >> FRACBITS) << 16 | (((g) * (mul)) >> FRACBITS) << 8 | \
     ((r) * (mul)) >> FRACBITS)

/**
 * Give the first face the color and the other three faces randomly darkened
 * copies of it.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CChunkBit::SetRGB(Uint8 r, Uint8 g, Uint8 b)
{
    mB0G0R0 = (b << 16) | (g << 8) | r;
    Sint32 mul = Rnd(ONE);
    mB1G1R1 = ShadeChunk(r, g, b, mul);
    mul = Rnd(ONE);
    mB2G2R2 = ShadeChunk(r, g, b, mul);
    mul = Rnd(ONE);
    mB3G3R3 = ShadeChunk(r, g, b, mul);
}

/**
 * Pack the CLUT, texture page, and three UV pairs into the chunk's
 * primitive words.
 *
 * @param Clut  CLUT identifier packed with the first UV coordinate.
 * @param TPage  Texture-page identifier packed with the second UV coordinate.
 * @param u0  First vertex U coordinate.
 * @param v0  First vertex V coordinate.
 * @param u1  Second vertex U coordinate.
 * @param v1  Second vertex V coordinate.
 * @param u2  Third vertex U coordinate.
 * @param v2  Third vertex V coordinate.
 */
void CChunkBit::SetUVs(Uint16 Clut, Uint16 TPage,
                      Uint8 u0, Uint8 v0, Uint8 u1, Uint8 v1,
                      Uint8 u2, Uint8 v2)
{
    mClutV0U0 = (Clut << 16) | (v0 << 8) | u0;
    mTPageV1U1 = (TPage << 16) | (v1 << 8) | u1;
    mV2U2 = (v2 << 8) | u2;
}

/**
 * Rotate the four corners by mAngles and move them to mPos, giving the
 * world positions that Bit_Display draws.
 */
void CChunkBit::CalculateWorldCoords()
{
    MATRIX Transform;
    M3dMaths_RotMatrixYXZ(M3dMaths_GteAngles(mAngles), &Transform);
    SetRotMatrix(&Transform);
    M3dAsm_SetTransVector((Vector *)&mPos);

    gte_ldv0(&mPosA);
    gte_rt();
    gte_stlvnl(&mWorldPosA);

    gte_ldv0(&mPosB);
    gte_rt();
    gte_stlvnl(&mWorldPosB);

    gte_ldv0(&mPosC);
    gte_rt();
    gte_stlvnl(&mWorldPosC);

    gte_ldv0(&mPosD);
    gte_rt();
    gte_stlvnl(&mWorldPosD);
}

/**
 * Allocate glow sections and fringes, set the default center and fringe
 * primitive codes, and enable every section in the display mask.
 *
 * @param NumPoints  Number of points around half of the glow ring.
 * @param NumFringes  Number of outer fringe rings.
 */
CGlow::CGlow(Uint32 NumPoints, Uint32 NumFringes)
{
    mNumSections = NumPoints * 2;
    mNumFringes = NumFringes;
    mStepAngle = FullTurn / mNumSections;
    // One SSection ring plus one SFringeQuad ring per fringe.
    mpSections = (SSection *)Mem_New(
        mNumSections * sizeof(SSection) + mNumSections * NumFringes * sizeof(SFringeQuad), SMALLHEAP, 1);
    TotalBitUsage += Mem_GetBlockSize(mpSections) + MemAllocationOverhead;
    mpFringes = (SFringeQuad *)(mpSections + mNumSections);
    for (Sint32 i = 0; i < mNumSections * mNumFringes; i++)
    {
        mpFringes[i].CodeBGR = BitTranslucentG4;
    }
    mCentreCodeBGR = BitTranslucentG3;
    mMask = ~0;
    AttachTo(&GlowList);
}

/**
 * Build a fixed 8-spoke glow at the given world position, with one inner
 * ring of sections and one outer fringe ring, and attach it to GlowList.
 *
 * @param Pos  Fixed-point world position of the glow center.
 * @param InnerRadius  Radius of every inner section.
 * @param FringeRadius  Width of the fringe ring outside the inner sections.
 * @param r0  Red component of the center color.
 * @param g0  Green component of the center color.
 * @param b0  Blue component of the center color.
 * @param r1  Red component of the section color at the inner ring's edge.
 * @param g1  Green component of the section color at the inner ring's edge.
 * @param b1  Blue component of the section color at the inner ring's edge.
 */
CGlow::CGlow(
    const CVector &Pos, Sint32 InnerRadius, Sint32 FringeRadius,
    Uint8 r0, Uint8 g0, Uint8 b0, Uint8 r1, Uint8 g1, Uint8 b1)
{
    mNumSections = SimpleGlowSpokes;
    mStepAngle = FullTurn / SimpleGlowSpokes;
    mNumFringes = 1;

    // Each spoke has one section and one fringe quad.
    mpSections = (SSection *)Mem_New(
        SimpleGlowSpokes * (sizeof(SSection) + sizeof(SFringeQuad)), SMALLHEAP, 1);
    TotalBitUsage += Mem_GetBlockSize(mpSections) + MemAllocationOverhead;
    mpFringes = (SFringeQuad *)(mpSections + mNumSections);
    AttachTo(&GlowList);

    mPos = Pos;

    for (Sint32 i = 0; i < mNumSections; i++)
    {
        mpSections[i].Radius = InnerRadius;
    }

    mCentreCodeBGR = BitTranslucentG3 | (b0 << 16) | (g0 << 8) | r0;

    Uint32 PadBGR = (b1 << 16) | (g1 << 8) | r1;
    for (Sint32 i = 0; i < mNumSections; i++)
    {
        mpSections[i].PadBGR = PadBGR;
    }

    // The single fringe ring: one quad per spoke.
    for (Sint32 i = 0; i < mNumSections; i++)
    {
        mpFringes[i].Width = FringeRadius;
        mpFringes[i].CodeBGR = BitTranslucentG4;
    }

    mMask = ~0;
}

/**
 * Release the section and fringe storage and unlink the glow from GlowList.
 */
CGlow::~CGlow()
{
    TotalBitUsage -= Mem_GetBlockSize(mpSections) + MemAllocationOverhead;
    Mem_Delete(mpSections);
    DeleteFrom(&GlowList);
}

/**
 * Set the radius of every glow section.
 *
 * @param Radius  Radius assigned to every glow section.
 */
void CGlow::SetRadius(Sint32 Radius)
{
    for (Sint32 i = 0; i < mNumSections; ++i)
        mpSections[i].Radius = Radius;
}

/**
 * Set every segment width in one fringe ring of the glow mesh.
 *
 * @param Fringe  Fringe ring index.
 * @param Width  New width for each segment in the ring.
 */
void CGlow::SetFringeWidth(Uint32 Fringe, Uint32 Width)
{
    SFringeQuad *pFringe = &mpFringes[Fringe * mNumSections];
    for (Sint32 i = 0; i < mNumSections; ++i)
        pFringe[i].Width = Width;
}

/**
 * Set the color of the center.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CGlow::SetCentreRGB(Uint8 r, Uint8 g, Uint8 b)
{
    mCentreCodeBGR = BitTranslucentG3 | (b << 16) | (g << 8) | r;
}

/**
 * Set the color of every glow section.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CGlow::SetRGB(Uint8 r, Uint8 g, Uint8 b)
{
    Uint32 PadBGR = (b << 16) | (g << 8) | r;
    for (Sint32 i = 0; i < mNumSections; ++i)
        mpSections[i].PadBGR = PadBGR;
}

/**
 * Set the color of every segment in one fringe ring.
 *
 * @param Fringe  Fringe-ring index to recolor.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CGlow::SetFringeRGB(Uint32 Fringe, Uint8 r, Uint8 g, Uint8 b)
{
    Uint32 CodeBGR = BitTranslucentG4 | (b << 16) | (g << 8) | r;
    SFringeQuad *pFringe = &mpFringes[Fringe * mNumSections];
    for (Sint32 i = 0; i < mNumSections; i++)
    {
        pFringe[i].CodeBGR = CodeBGR;
    }
}

/**
 * Set the color of one spoke's section and of that spoke in every fringe
 * ring.
 *
 * @param Spoke  Radial section index to recolor.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CGlow::SetRadialRGB(Sint32 Spoke, Uint8 r, Uint8 g, Uint8 b)
{
    Uint32 CodeBGR = BitTranslucentG4 | (b << 16) | (g << 8) | r;
    mpSections[Spoke].PadBGR = CodeBGR;
    SFringeQuad *pFringe = mpFringes + Spoke;
    for (Sint32 i = 0; i < mNumFringes; ++i)
    {
        pFringe->CodeBGR = CodeBGR;
        pFringe += mNumSections;
    }
}

/**
 * Build the glow as the 8-spoke CGlow constructor does, then give every
 * section a random wobble phase and a random phase step of 50 to 99 per
 * update.
 *
 * @param Pos  Fixed-point world position of the glow center.
 * @param InnerRadius  Radius the sections wobble around.
 * @param FringeRadius  Width of the fringe ring outside the inner sections.
 * @param Amp  Wobble amplitude as a fraction of InnerRadius, 256 = 1.0.
 * @param r0  Red component of the center color.
 * @param g0  Green component of the center color.
 * @param b0  Blue component of the center color.
 * @param r1  Red component of the section color at the inner ring's edge.
 * @param g1  Green component of the section color at the inner ring's edge.
 * @param b1  Blue component of the section color at the inner ring's edge.
 */
CWobblyGlow::CWobblyGlow(
    const CVector &Pos,
    Sint32 InnerRadius,
    Sint32 FringeRadius,
    Sint32 Amp,
    Uint8 r0,
    Uint8 g0,
    Uint8 b0,
    Uint8 r1,
    Uint8 g1,
    Uint8 b1)
    : CGlow(Pos, InnerRadius, FringeRadius, r0, g0, b0, r1, g1, b1)
{
    mInnerRadius = InnerRadius;
    mAmplitude = InnerRadius * Amp / 256;
    for (Sint32 i = 0; i < mNumSections; i++)
    {
        mT[i] = Rnd(FullTurn);
        mInc[i] = 50 + Rnd(50);
    }
}

/**
 * Advance each section's wobble phase and set its radius from the sine
 * of that phase.
 */
void CWobblyGlow::Move()
{
    for (Sint32 i = 0; i < mNumSections; i++)
    {
        mT[i] += mInc[i];
        mpSections[i].Radius = mInnerRadius + mAmplitude * Sine(mT[i]) / ONE;
    }
}

/**
 * Attach the bit to FlatBitList and set its default semi-transparency
 * rate, angular friction, and unit post-scale.
 */
CFlatBit::CFlatBit()
{
    AttachTo(&FlatBitList);
    mSemiTransparencyRate = getTPage(Texture4Bit, TransAdd, 0, 0);
    mAngFric = 1;
    mPostScale = ONE | (ONE << 16);
}

/**
 * Unlink the bit from FlatBitList.
 */
CFlatBit::~CFlatBit()
{
    DeleteFrom(&FlatBitList);
}

/**
 * Attach the bit to Linked2EndedBitList.
 */
CLinked2EndedBit::CLinked2EndedBit()
{
    AttachTo(&Linked2EndedBitList);
}

/**
 * Unlink the bit from Linked2EndedBitList.
 */
CLinked2EndedBit::~CLinked2EndedBit()
{
    DeleteFrom(&Linked2EndedBitList);
}

/**
 * Attach the pixel to PixelList.
 */
CPixel::CPixel()
{
    AttachTo(&PixelList);
}

/**
 * Unlink the pixel from PixelList.
 */
CPixel::~CPixel()
{
    DeleteFrom(&PixelList);
}

/**
 * Set the base direction angles for subsequently generated sparks.
 *
 * @param trajectory  Base direction used for subsequently generated sparks.
 */
void Bit_SetSparkTrajectory(const CSVector &trajectory)
{
    SparkTrajectory = trajectory;
}

/**
 * Set the random angular range applied around the spark trajectory.
 *
 * @param cone  Per-axis random angular range around the base trajectory.
 */
void Bit_SetSparkTrajectoryCone(const CSVector &cone)
{
    SparkTrajectoryCone = cone;
}

/**
 * Build a velocity of the given magnitude along SparkTrajectory, offsetting
 * each angle by a random amount centered within SparkTrajectoryCone.
 *
 * @param velocity  Receives the generated spark velocity.
 * @param magnitude  Requested velocity magnitude.
 */
void Bit_CalculateSparkVelocity(CVector &velocity, Sint32 magnitude)
{
    CSVector angles = SparkTrajectory;

    if (SparkTrajectoryCone.vx != 0)
    {
        angles.vx += Rnd(SparkTrajectoryCone.vx) - (SparkTrajectoryCone.vx >> 1);
    }

    if (SparkTrajectoryCone.vy != 0)
    {
        angles.vy += Rnd(SparkTrajectoryCone.vy) - (SparkTrajectoryCone.vy >> 1);
    }

    if (SparkTrajectoryCone.vz != 0)
    {
        angles.vz += Rnd(SparkTrajectoryCone.vz) - (SparkTrajectoryCone.vz >> 1);
    }

    Utils_GetVecFromMagDir(velocity, magnitude, angles);
}

/**
 * Set the size of subsequently constructed sparks; SparkSize holds it in
 * both its low and high halves.
 *
 * @param size  Spark width and height.
 */
void Bit_SetSparkSize(Uint32 size)
{
    SparkSize = (size << 16) | size;
}

/**
 * Set the initial color of subsequently constructed sparks.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void Bit_SetSparkRGB(Uint8 r, Uint8 g, Uint8 b)
{
    SparkRGB.r = r;
    SparkRGB.g = g;
    SparkRGB.b = b;
}

/**
 * Set the amount subtracted from each color channel of subsequently
 * constructed sparks on every update.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void Bit_SetSparkFadeRGB(Uint8 r, Uint8 g, Uint8 b)
{
    SparkFadeRGB.r = r;
    SparkFadeRGB.g = g;
    SparkFadeRGB.b = b;
}

/** Spark construction and drawing test only the low four bits of the width. */
enum { PixelSizeMask = 0xf, SinglePixel = 1 };

/**
 * Create a spark at a position with a randomized velocity and lifetime, using
 * the current spark size, colors, trajectory, and semi-transparency settings.
 *
 * @param pos  Fixed-point world position of the spark.
 * @param vel  Initial speed magnitude.
 * @param gravity  Vertical acceleration applied each update.
 * @param life  Exclusive upper bound for the randomized lifetime.
 */
CSpark::CSpark(CVector &pos, Sint32 vel, Sint32 gravity, Sint32 life)
{
    if ((SparkSize & PixelSizeMask) == SinglePixel)
    {
        code = Tile1Code;
        tag = (sizeof(TILE_1) / sizeof(Uint32) - 1) << 24;
        mWidthHeight = SinglePixel;
    }
    else
    {
        code = TileCode;
        tag = (sizeof(TILE) / sizeof(Uint32) - 1) << 24;
        mWidthHeight = SparkSize;
    }
    r0 = SparkRGB.r;
    g0 = SparkRGB.g;
    b0 = SparkRGB.b;
    mFadeR = SparkFadeRGB.r;
    mFadeG = SparkFadeRGB.g;
    mFadeB = SparkFadeRGB.b;
    mPos = pos;
    Bit_CalculateSparkVelocity(mVel, vel);
    mAcc.vy = gravity;
    mFric.Set(SparkFriction, SparkFriction, SparkFriction);
    mLifetime = Rnd(life);
    if (SparkSemiTrans)
    {
        code |= SemiTransparentCode;
    }
}

/**
 * Destroy a spark.  Nothing is released here; the CPixel base destructor
 * unlinks it from PixelList.
 */
CSpark::~CSpark()
{
}

/**
 * Advance the spark's position and damped velocity (clamping to mFloorY
 * when set), age it, and subtract its fade color.
 */
void CSpark::Move()
{
    Sint32 x = mPos.vx + mVel.vx;
    Sint32 y = mPos.vy + mVel.vy;
    Sint32 z = mPos.vz + mVel.vz;
    if (mFloorY != 0 && mFloorY < y)
    {
        mPos.vy = mFloorY;
    }
    else
    {
        mPos.vx = x;
        mPos.vy = y;
        mPos.vz = z;
        x = mVel.vx + mAcc.vx;
        y = mVel.vy + mAcc.vy;
        z = mVel.vz + mAcc.vz;
        x -= x >> SparkFriction;
        y -= y >> SparkFriction;
        z -= z >> SparkFriction;
        mVel.vx = x;
        mVel.vy = y;
        mVel.vz = z;
    }
    if (++mAge >= mLifetime)
        Die();

    r0 -= mFadeR;
    g0 -= mFadeG;
    b0 -= mFadeB;
}

/**
 * Destroy a simple animation bit.  Nothing is released here; the CFlatBit
 * base destructor unlinks it from FlatBitList.
 */
CSimpleAnim::~CSimpleAnim()
{
}

/**
 * Advance the animation.  With mDie set, the bit dies at mDieFrame;
 * otherwise, once past the last frame, it holds the last frame when
 * mDieFrame is -2 and restarts from frame 0 in all other cases.
 */
void CSimpleAnim::Move()
{
    enum { FREEZEONLASTFRAME = -2 };

    IncFrame();
    if (mDie)
    {
        if (GetFrame() >= mDieFrame)
            Die();
    }
    else if (GetFrame() >= mNumFrames)
    {
        if (mDieFrame == FREEZEONLASTFRAME)
            SetFrame(mNumFrames - 1);
        else
            SetFrame(0);
    }
}

/**
 * Initialize a flat motion-blur bit from position, velocity, animation, and fade parameters.
 *
 * @param pos  Initial fixed-point world position.
 * @param vel  Initial velocity.
 * @param pAnimName  Animation name.
 * @param initialscale  Initial fixed-point sprite scale.
 * @param scaledecay  Scale removed per update.
 * @param transdecay  Tint removed per update.
 */
CMotionBlur::CMotionBlur(
    const CVector &pos, CVector &vel, char *pAnimName,
    Sint32 initialscale, Sint32 scaledecay, Sint32 transdecay)
{
    mPos = pos;
    mVel = vel;
    SetAnim(pAnimName);
    SetSemiTransparent();
    mScale = initialscale;
    mScaleDecay = scaledecay;
    mTransDecay = transdecay;
}

/**
 * Destroy a motion-blur bit.  Nothing is released here; the CFlatBit base
 * destructor unlinks it from FlatBitList.
 */
CMotionBlur::~CMotionBlur()
{
}

/**
 * Move by the velocity, then shrink, fade, and advance the wrapped
 * animation; the bit dies once its scale or tint reaches zero.
 */
void CMotionBlur::Move()
{
    mPos += mVel;
    if (Shrink(1))
        return;
    if (Fade(1))
        return;
    IncFrameWithWrap();
}

/**
 * Destroy an immortal motion-blur bit.  Nothing is released here; the
 * CFlatBit base destructor unlinks it from FlatBitList.
 */
CMotionBlurImmortal::~CMotionBlurImmortal()
{
}

/**
 * Same as CMotionBlur::Move, but the bit does not die when its scale or
 * tint reaches zero.
 */
void CMotionBlurImmortal::Move()
{
    mPos += mVel;
    if (Shrink(0))
        return;
    if (Fade(0))
        return;
    IncFrameWithWrap();
}

/**
 * Destroy a fragment.  Nothing is released here; the CFlatBit base
 * destructor unlinks it from FlatBitList.
 */
CFrag::~CFrag()
{
}

/**
 * Move the fragment, apply its acceleration and friction, count its frame up to
 * the last one, without changing the picture, and retire it after its lifetime.
 * Nothing makes a fragment.
 */
void CFrag::Move()
{
    mPos.vx += mVel.vx;
    mPos.vy += mVel.vy;
    mPos.vz += mVel.vz;
    mVel.vx += mAcc.vx;
    mVel.vy += mAcc.vy;
    mVel.vz += mAcc.vz;
    mVel.vx -= mVel.vx >> mFric.vx;
    mVel.vy -= mVel.vy >> mFric.vy;
    mVel.vz -= mVel.vz >> mFric.vz;

    if (++mFrame >= mNumFrames)
    {
        mFrame = mNumFrames - 1;
    }

    mAge++;
    if (mAge >= mLifetime)
    {
        Die();
    }
}

/**
 * Construct one animated ribbon segment.
 */
CRibbonBit::CRibbonBit()
{
}

/**
 * Destroy one ribbon segment.  Nothing is released here; the
 * CLinked2EndedBit base destructor unlinks it from Linked2EndedBitList.
 */
CRibbonBit::~CRibbonBit()
{
}

/**
 * Advance the segment's wrapped animation.
 */
void CRibbonBit::Move()
{
    IncFrameWithWrap();
}

/**
 * Allocate the position history and segment arrays, fill the history with
 * pos, and create the protected animated segments.  The first segment, at
 * the oldest end of the history, starts the chain and uses the end
 * animation; the rest use the middle animation.
 *
 * @param pos Initial position for the complete ribbon history.
 * @param numbits Number of animated ribbon segments.
 * @param pointsperbit Number of history samples each segment spans, counting
 *                     both ends.
 * @param pMiddleAnimName Animation used by every segment except the first.
 * @param pEndAnimName Animation used by the first segment.
 * @param scale Initial segment scale.
 * @param semitrans Nonzero to enable semi-transparency on every segment.
 */
CRibbon::CRibbon(const CVector &pos, Sint32 numbits, Sint32 pointsperbit,
                 char *pMiddleAnimName, char *pEndAnimName, Sint32 scale,
                 Sint32 semitrans)
{
    mNumBits = numbits;
    mPointsPerBit = pointsperbit - 1;
    mNumPoints = numbits * (pointsperbit - 1) + 1;
    mPoints = (CVector *)Mem_New(mNumPoints * sizeof(CVector), SMALLHEAP, 1);
    TotalBitUsage += Mem_GetBlockSize(mPoints) + MemAllocationOverhead;

    for (Sint32 i = 0; i < mNumPoints; i++)
    {
        mPoints[i] = pos;
    }

    mBits = (CRibbonBit **)Mem_New(numbits * sizeof(CRibbonBit *), SMALLHEAP, 1);
    TotalBitUsage += Mem_GetBlockSize(mBits) + MemAllocationOverhead;

    for (Sint32 i = mNumBits - 1; i >= 0; i--)
    {
        mBits[i] = new CRibbonBit();
        mBits[i]->mProtected = 1;
        mBits[i]->SetAnim(pMiddleAnimName);
        mBits[i]->SetScale(scale);
        if (semitrans != 0)
        {
            mBits[i]->SetSemiTransparent();
        }
    }
    mBits[0]->mBitFlags |= CLinked2EndedBit::STARTSEG;
    mBits[0]->SetAnim(pEndAnimName);
}

/**
 * Delete the segment bits and release the point-history and segment arrays.
 */
CRibbon::~CRibbon()
{
    for (Sint32 i = 0; i < mNumBits; ++i)
        delete mBits[i];

    TotalBitUsage -= Mem_GetBlockSize(mBits) + MemAllocationOverhead;
    TotalBitUsage -= Mem_GetBlockSize(mPoints) + MemAllocationOverhead;
    Mem_Delete(mBits);
    Mem_Delete(mPoints);
}

/**
 * Apply a tint to every ribbon segment.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CRibbon::SetTint(Uint8 r, Uint8 g, Uint8 b)
{
    for (Sint32 i = 0; i < mNumBits; i++)
        mBits[i]->SetTint(r, g, b);
}

/**
 * Apply a scale to every ribbon segment.
 *
 * @param Scale  Scale assigned to each child ribbon bit.
 */
void CRibbon::SetScale(Sint32 Scale)
{
    for (Sint32 i = 0; i < mNumBits; i++)
        mBits[i]->SetScale(Scale);
}

/**
 * Store pos as the newest sample in the circular position history and set
 * every segment's end positions from the history, so the last segment ends
 * at pos.
 *
 * @param pos  New fixed-point position of the ribbon's head.
 */
void CRibbon::SetPos(CVector &pos)
{
    if (++mCurrent == mNumPoints)
        mCurrent = 0;

    mPoints[mCurrent] = pos;
    Sint32 p = mCurrent;
    for (Sint32 i = mNumBits - 1; i >= 0; i--)
    {
        mBits[i]->mEndPosB = mPoints[p];
        p -= mPointsPerBit;
        if (p < 0)
            p += mNumPoints;
        mBits[i]->mEndPosA = mPoints[p];
    }
}

/**
 * Build a semi-transparent "Ribbon" ribbon with two history samples per
 * segment.  The segment tints ramp linearly from the given color at the
 * newest segment down to about 1/numbits of it at the oldest, and each
 * segment gets a fade step of 8 for when the trail fades away.
 *
 * @param pos  Initial fixed-point position of the whole trail.
 * @param numbits  Number of child ribbon segments.
 * @param r  Red component (0-255) of the newest segment.
 * @param g  Green component (0-255) of the newest segment.
 * @param b  Blue component (0-255) of the newest segment.
 */
CSmokeTrail::CSmokeTrail(
    CVector &pos, Sint32 numbits, Sint32 r, Sint32 g, Sint32 b)
    : CRibbon(pos, numbits, 2,
              "Ribbon",
              "Ribbon", DefaultBitScale, 1)
{
    Sint32 decr = r / mNumBits;
    Sint32 decg = g / mNumBits;
    Sint32 decb = b / mNumBits;

    for (Sint32 i = 0; i < mNumBits; i++)
    {
        Sint32 k = mNumBits - 1 - i;
        mBits[i]->SetTint(r - k * decr, g - k * decg, b - k * decb);
        mBits[i]->SetTransDecay(8);
    }
}

/**
 * Destroy a smoke trail.  Nothing is released here; the CRibbon base
 * destructor deletes the segments and frees the point history.
 */
CSmokeTrail::~CSmokeTrail()
{
}

/**
 * Once mFadeAway is set, fade every segment and die when all of them are
 * fully faded.
 */
void CSmokeTrail::Move()
{
    if (mFadeAway)
    {
        Sint32 die = 1;
        for (Sint32 i = 0; i < mNumBits; i++)
        {
            if (!mBits[i]->Fade(0))
                die = 0;
        }
        if (die)
            Die();
    }
}

/**
 * Attach a glass fragment to GlassList with its three corners scattered
 * randomly around Pos, its color at a quarter of the given intensity, and
 * 30 to 59 updates to live before it starts to fade.
 *
 * @param Pos  Fixed-point world position the corners are scattered around.
 * @param Vel  Initial fragment velocity.
 * @param GroundY  Ground height the fragment bounces on and settles at.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 * @param dx  Largest X offset of a corner from Pos, in whole world units.
 * @param dy  Largest Y offset of a corner from Pos, in whole world units.
 * @param dz  Largest Z offset of a corner from Pos, in whole world units.
 */
CGlassBit::CGlassBit(
    const CVector &Pos, const CVector &Vel, Sint32 GroundY,
    Uint8 r, Uint8 g, Uint8 b, Sint32 dx, Sint32 dy, Sint32 dz)
{
    AttachTo(&GlassList);
    Sint32 u = dx * 2 + 1;
    Sint32 v = dy * 2 + 1;
    Sint32 w = dz * 2 + 1;

    mPos = Pos;

    mPosA.vx = Pos.vx + (Rnd(u) - dx) * ONE;
    mPosA.vy = Pos.vy + (Rnd(v) - dy) * ONE;
    mPosA.vz = Pos.vz + (Rnd(w) - dz) * ONE;

    mPosB.vx = Pos.vx + (Rnd(u) - dx) * ONE;
    mPosB.vy = Pos.vy + (Rnd(v) - dy) * ONE;
    mPosB.vz = Pos.vz + (Rnd(w) - dz) * ONE;

    mPosC.vx = Pos.vx + (Rnd(u) - dx) * ONE;
    mPosC.vy = Pos.vy + (Rnd(v) - dy) * ONE;
    mPosC.vz = Pos.vz + (Rnd(w) - dz) * ONE;

    mVel = Vel;
    mGroundY = GroundY;
    mDefaultR = r >> 2;
    mDefaultG = g >> 2;
    mDefaultB = b >> 2;
    mR = r >> 2;
    mG = g >> 2;
    mB = b >> 2;
    mLifetime = Rnd(30) + 30;
    mFadeRate = 4;
}

/**
 * Unlink the fragment from GlassList.
 */
CGlassBit::~CGlassBit()
{
    DeleteFrom(&GlassList);
}

/**
 * Move the fragment under gravity. Its first two landings bounce it with
 * its corners scattered again and later ones stop it. Until it has landed twice
 * it turns dark blue at random for one frame in five. Fade it out once its
 * lifetime is over.
 */
void CGlassBit::Move()
{
    Sint32 vx = mVel.vx;
    Sint32 vy = mVel.vy;
    Sint32 vz = mVel.vz;

    mPosA.vx += vx;
    mPosA.vy += vy;
    mPosA.vz += vz;
    mPosB.vx += vx;
    mPosB.vy += vy;
    mPosB.vz += vz;
    mPosC.vx += vx;
    mPosC.vy += vy;
    mPosC.vz += vz;

    vy += GlassGravity;
    if (mGroundY < mPosA.vy)
    {
        if (mAge < GlassBounces)
        {
            mPosA.vy = mGroundY - Rnd(GlassScatter) * ONE;
            mPosB.vy = mGroundY - Rnd(GlassScatter) * ONE;
            vy = -vy;
            vy >>= 2;
            mPosC.vy = mGroundY - Rnd(GlassScatter) * ONE;
            mAge++;
        }
        else
        {
            vy = 0;
        }
        vx >>= 1;
        vz >>= 1;
    }
    mVel.vx = vx;
    mVel.vy = vy;
    mVel.vz = vz;

    if ((mAge < GlassBounces) && (Rnd(5) == 0))
    {
        mR = 48;
        mG = 48;
        mB = 64;
    }
    else
    {
        mR = mDefaultR;
        mG = mDefaultG;
        mB = mDefaultB;
    }

    if (mLifetime != 0)
        --mLifetime;
    if (mLifetime == 0)
    {
        mDefaultR = mDefaultR > mFadeRate
            ? mDefaultR - mFadeRate
            : 0;
        mDefaultG = mDefaultG > mFadeRate
            ? mDefaultG - mFadeRate
            : 0;
        mDefaultB = mDefaultB > mFadeRate
            ? mDefaultB - mFadeRate
            : 0;
    }
    if ((mDefaultR | mDefaultG | mDefaultB) == 0)
    {
        Die();
    }
}

/**
 * Call Move on every bit in a list that is not dead.
 *
 * @param pBit  First bit in the list.
 */
void MoveList(CBit *pBit)
{
    while (pBit != 0)
    {
        if (pBit->mDead == 0)
        {
            pBit->Move();
        }
        pBit = pBit->mNext;
    }
}

/**
 * Move the live bits in every transient-effect list.
 */
void Bit_Move(void)
{
    MoveList(PixelList);
    MoveList(FlatBitList);
    MoveList(GlassList);
    MoveList(GenPolyList);
    MoveList(ChunkBitList);
    MoveList(QuadBitList);
    MoveList(GlowList);
    MoveList(NonRenderedBitList);
    MoveList(Linked2EndedBitList);
    MoveList(PolyLineList);
    MoveList(GPolyLineList);
    MoveList(GLineList);
    MoveList(SpecialDisplayList);
}

/** Fade a vertex color without disturbing the command or padding byte. */
#define FadeGlowColor(red, green, blue, fade) \
{ \
    red = red * (fade) >> 8; \
    green = green * (fade) >> 8; \
    blue = blue * (fade) >> 8; \
}

/** One pixel down in a packed screen position. */
static const Uint32 PackedYUnit = 1 << 16;

/** Projected scale uses 7 fractional bits. Post-scale and rotation use 12. */
enum {
    SCALESHIFT = 7,
    SCALE_ONE = 1 << SCALESHIFT
};

/**
 * Add both projected offsets to the packed screen origin. Each product
 * carries seven bits from scale and twelve from the rotation table.
 */
#define FlatBitCorner(origin, projectedX, projectedY) \
    ((origin) + (projectedX) / (SCALE_ONE * ONE) + \
        ((projectedY) / (SCALE_ONE * ONE)) * PackedYUnit)

/**
 * Draw every special display, then project the glow, line, flat, glass,
 * quad, chunk, pixel and linked two-ended bits and add their primitives to
 * the viewport ordering table, stopping when the primitive buffer is full.
 */
void Bit_Display(void)
{
    // Glow vertices can extend 100 pixels beyond each edge of the display.
    enum {
        GlowMargin = 100,
        GlowRight = SCREENWIDTH + GlowMargin,
        GlowBottom = SCREENHEIGHT + GlowMargin,
        GlowMaxDepth = 20000,
        GlowProjection = 400
    };
    // A glow nearer than this gets darker.
    enum { GLOWFADEZ = 700 };
    // The GTE saturates projected coordinates to signed 11-bit values.
    enum { GteScreenMin = -1024, GteScreenMax = 1023 };
    // The width of a glow on the screen, as a fraction of its height.
    enum { BITSCALE = 400, BITSCALE_ONE = 256 };
    enum { FLIP = 1, ALLOWHUGE = 8 };

    CVector Temp;
    CVector camera_pos;
    Sint32 GTEZedLimit;
    CSpecialDisplay *pSpecial;
    CGlow *pGlow;
    CGPolyLine *pGPolyLine;
    CPolyLine *pPolyLine;
    CFlatBit *pFlatBit;
    CGlassBit *pGlass;
    CGLine *pGLine;
    CQuadBit *pQuad;
    CChunkBit *p_chunk;
    CPixel *pPixel;

    gte_SetRotMatrix(&MikeCamera[Camera_CurrentMikeCamera].View);
    m3d_ZeroTransVector();

    camera_pos.vx = MikeCamera[Camera_CurrentMikeCamera].Position.vx;
    camera_pos.vy = MikeCamera[Camera_CurrentMikeCamera].Position.vy;
    camera_pos.vz = MikeCamera[Camera_CurrentMikeCamera].Position.vz;
    GTEZedLimit = pCurrentViewport->Zoom >> 1;

    for (pSpecial = SpecialDisplayList;
         pSpecial != 0;
         pSpecial = (CSpecialDisplay *)pSpecial->mNext)
    {
        pSpecial->Display();
    }

    for (pGlow = GlowList;
         pGlow != 0;
         pGlow = (CGlow *)pGlow->mNext)
    {
        Uint32 y0x0;
        VECTOR RotCoords;
        CVector Centre = (pGlow->mPos >> FRACBITS) - camera_pos;
        gte_ldlv0(&Centre);
        gte_rtps();

        DR_TPAGE *ptpage = (DR_TPAGE *)pPoly;
        Uint8 *newppoly = (Uint8 *)(ptpage + 1);
        if (PolyBufferEnd < newppoly)
            return;
        pPoly = (Uint32 *)newppoly;

        // Copy the texture-page command that Bit_Init prepared.
        Uint32 a = StoredTPagePrim.tag;
        Uint32 b = StoredTPagePrim.code[0];
        ptpage->tag = a;
        ptpage->code[0] = b;

        Sint32 n = pGlow->mNumSections;
        Sint32 Step = pGlow->mStepAngle;
        Sint32 Ang = pGlow->mAngle;
        SSection *pSection = pGlow->mpSections;
        Sint16 CentreX;
        Sint16 CentreY;
        gte_stlvnl(&RotCoords);
        // A glow at depth zero passes this test and is divided by zero below.
        // The PlayStation raises no error for that.
        if (RotCoords.vz < 0 || RotCoords.vz > GlowMaxDepth)
            continue;

        Sint32 RGBFade = 0;
        if (RotCoords.vz < GLOWFADEZ)
            RGBFade = (RotCoords.vz * UCHAR_MAX) / GLOWFADEZ + 1;

        if (RotCoords.vz < GTEZedLimit)
        {
            CentreX = pCurrentViewport->xC +
                      pCurrentViewport->Zoom * RotCoords.vx / RotCoords.vz;
            if (CentreX > GteScreenMax)
                CentreX = GteScreenMax;
            else if (CentreX < GteScreenMin)
                CentreX = GteScreenMin;

            CentreY = pCurrentViewport->yC +
                      pCurrentViewport->Zoom * RotCoords.vy / RotCoords.vz;
            if (CentreY > GteScreenMax)
                CentreY = GteScreenMax;
            else if (CentreY < GteScreenMin)
                CentreY = GteScreenMin;
        }
        else
        {
            gte_stsxy(&y0x0);
            CentreX = y0x0;
            CentreY = y0x0 >> 16;
        }

        if (CentreX == GteScreenMin || CentreX == GteScreenMax ||
            CentreY == GteScreenMin || CentreY == GteScreenMax)
            continue;

        Uint32 *OTPos = &pDoubleBuffer->ViewportOT[(RotCoords.vz >> 2) & (OTSIZE - 1)];
        // Each radial buffer holds the inner vertex and one vertex per fringe.
        DVECTOR *pBufA = (DVECTOR *)getScratchAddr(0);
        DVECTOR *pBufB = (DVECTOR *)getScratchAddr(1) + pGlow->mNumFringes;
        // The last section provides the starting edge for section zero.
        Sint32 startRadius = pSection[n - 1].Radius * GlowProjection / RotCoords.vz;
        Sint32 RadA;
        Sint32 MSin = Sine(Ang) * BITSCALE / BITSCALE_ONE;
        Sint32 MCos = Cosine(Ang);
        Sint32 x = CentreX + startRadius * MSin / ONE;
        Sint32 y = CentreY - startRadius * MCos / ONE;
        if (x > GlowRight)
            x = GlowRight;
        if (x < -GlowMargin)
            x = -GlowMargin;
        if (y > GlowBottom)
            y = GlowBottom;
        if (y < -GlowMargin)
            y = -GlowMargin;
        pBufA[0].vx = x;
        pBufA[0].vy = y;

        Sint32 Rad = pSection[n - 1].Radius;
        SFringeQuad *pFringe = pGlow->mpFringes + n - 1;
        for (Sint32 f = 0; f < pGlow->mNumFringes; ++f)
        {
            Rad += pFringe->Width;
            Sint32 fringeRadius = (Rad * GlowProjection) / RotCoords.vz;
            x = CentreX + fringeRadius * MSin / ONE;
            y = CentreY - fringeRadius * MCos / ONE;
            if (x > GlowRight)
                x = GlowRight;
            if (x < -GlowMargin)
                x = -GlowMargin;
            if (y > GlowBottom)
                y = GlowBottom;
            if (y < -GlowMargin)
                y = -GlowMargin;
            pBufA[f + 1].vx = x;
            pBufA[f + 1].vy = y;
            pFringe += n;
        }

        Ang += Step;
        for (Sint32 i = 0; i < n; ++i)
        {
            Sint32 DoDisplay = (pGlow->mMask >> i) & 1;
            if (i == n - 1)
                Ang = pGlow->mAngle;

            RadA = (pSection->Radius * GlowProjection) /
                   RotCoords.vz;
            MSin = Sine(Ang) * BITSCALE / BITSCALE_ONE;
            MCos = Cosine(Ang);
            x = CentreX + RadA * MSin / ONE;
            y = CentreY - RadA * MCos / ONE;
            if (x > GlowRight)
                x = GlowRight;
            if (x < -GlowMargin)
                x = -GlowMargin;
            if (y > GlowBottom)
                y = GlowBottom;
            if (y < -GlowMargin)
                y = -GlowMargin;
            pBufB[0].vx = x;
            pBufB[0].vy = y;

            if (!pGlow->mSkipTriangles)
            {
                if (DoDisplay)
                {
                    POLY_G3 *aGou = (POLY_G3 *)pPoly;
                    Uint8 *newppoly = (Uint8 *)(aGou + 1);
                    if (PolyBufferEnd < newppoly)
                        return;
                    pPoly = (Uint32 *)newppoly;
                    aGou->tag = (sizeof(*aGou) / sizeof(Uint32) - 1) << 24;
                    *(Uint32 *)&aGou->r0 = pGlow->mCentreCodeBGR;
                    *(Uint32 *)&aGou->r1 = pSection->PadBGR;
                    *(Uint32 *)&aGou->r2 = pSection->PadBGR;
                    if (RGBFade != 0)
                    {
                        FadeGlowColor(aGou->r0, aGou->g0, aGou->b0, RGBFade);
                        FadeGlowColor(aGou->r1, aGou->g1, aGou->b1, RGBFade);
                        FadeGlowColor(aGou->r2, aGou->g2, aGou->b2, RGBFade);
                    }
                    setXY0(aGou, CentreX, CentreY);
                    aGou->x1 = pBufA[0].vx;
                    aGou->y1 = pBufA[0].vy;
                    aGou->x2 = pBufB[0].vx;
                    aGou->y2 = pBufB[0].vy;
                    addPrim(OTPos, aGou);
                }
            }

            Rad = pSection->Radius;
            pFringe = pGlow->mpFringes + i;
            for (Sint32 f = 0; f < pGlow->mNumFringes; ++f)
            {
                Rad += pFringe->Width;
                RadA = (Rad * GlowProjection) / RotCoords.vz;
                x = CentreX + RadA * MSin / ONE;
                y = CentreY - RadA * MCos / ONE;
                if (x > GlowRight)
                    x = GlowRight;
                if (x < -GlowMargin)
                    x = -GlowMargin;
                if (y > GlowBottom)
                    y = GlowBottom;
                if (y < -GlowMargin)
                    y = -GlowMargin;
                pBufB[f + 1].vx = x;
                pBufB[f + 1].vy = y;

                if (DoDisplay)
                {
                    POLY_G4 *aGou = (POLY_G4 *)pPoly;
                    Uint8 *newppoly = (Uint8 *)(aGou + 1);
                    if (PolyBufferEnd < newppoly)
                        return;
                    pPoly = (Uint32 *)newppoly;
                    aGou->tag = (sizeof(*aGou) / sizeof(Uint32) - 1) << 24;
                    Uint32 CodeBGR = pFringe->CodeBGR;
                    *(Uint32 *)&aGou->r0 = CodeBGR;
                    *(Uint32 *)&aGou->r1 = CodeBGR;
                    if (f != 0)
                    {
                        Uint32 PadBGR = (pFringe - n)->CodeBGR;
                        *(Uint32 *)&aGou->r2 = PadBGR;
                        *(Uint32 *)&aGou->r3 = PadBGR;
                    }
                    else
                    {
                        *(Uint32 *)&aGou->r2 = pSection->PadBGR;
                        *(Uint32 *)&aGou->r3 = pSection->PadBGR;
                    }
                    if (RGBFade != 0)
                    {
                        FadeGlowColor(aGou->r0, aGou->g0, aGou->b0, RGBFade);
                        FadeGlowColor(aGou->r1, aGou->g1, aGou->b1, RGBFade);
                        FadeGlowColor(aGou->r2, aGou->g2, aGou->b2, RGBFade);
                        FadeGlowColor(aGou->r3, aGou->g3, aGou->b3, RGBFade);
                    }
                    aGou->x2 = pBufA[f].vx;
                    aGou->y2 = pBufA[f].vy;
                    aGou->x3 = pBufB[f].vx;
                    aGou->y3 = pBufB[f].vy;
                    setXY0(aGou, pBufA[f + 1].vx, pBufA[f + 1].vy);
                    aGou->x1 = pBufB[f + 1].vx;
                    aGou->y1 = pBufB[f + 1].vy;
                    addPrim(OTPos, aGou);
                }
                pFringe += n;
            }

            // Exchange the buffers for the next section.
            Uint32 b = (Uint32)pBufA;
            pBufA = pBufB;
            pBufB = (DVECTOR *)b;
            Ang += Step;
            ++pSection;
        }

        addPrim(OTPos, ptpage);
    }

    SClipLineBuf *clip_buffer = (SClipLineBuf *)getScratchAddr(0);
    pGPolyLine = GPolyLineList;
    while (pGPolyLine != 0)
    {
        Uint32 LastBGR;
        SLineSeg *pSeg;

        // Each color word includes the command of the line.
        LastBGR = *(Uint32 *)&pGPolyLine->mStartR;
        clip_buffer->Input[0].vx = pGPolyLine->mStart.vx;
        clip_buffer->Input[0].vy = pGPolyLine->mStart.vy;
        clip_buffer->Input[0].vz = pGPolyLine->mStart.vz;
        pSeg = pGPolyLine->mSegs;

        for (Sint32 i = 0; i < pGPolyLine->mNumSegs; ++pSeg, ++i)
        {
            Uint32 NewBGR = *(Uint32 *)&pSeg->r;
            clip_buffer->Input[1].vx = pSeg->End.vx;
            clip_buffer->Input[1].vy = pSeg->End.vy;
            clip_buffer->Input[1].vz = pSeg->End.vz;
            Sint32 sort = M3dAsm_ClipLine(clip_buffer);
            if (sort >= 0)
            {
                DR_TPAGE *ptpage = (DR_TPAGE *)pPoly;
                LINE_G2 *aline = (LINE_G2 *)(ptpage + 1);
                Uint8 *newppoly = (Uint8 *)(aline + 1);
                if (PolyBufferEnd < newppoly)
                    return;
                pPoly = (Uint32 *)newppoly;

                aline->tag = (sizeof(*aline) / sizeof(Uint32) - 1) << 24;
                *(Uint32 *)&aline->r0 = LastBGR;
                *(Uint32 *)&aline->r1 = NewBGR;

                Uint32 *otpos;
                if (pGPolyLine->mForcedPriority != 0)
                    otpos = pDoubleBuffer->ViewportOT +
                            pGPolyLine->mForcedPriority;
                else
                    otpos = pDoubleBuffer->ViewportOT + sort;
                *(Uint32 *)&aline->x0 = clip_buffer->Output[0];
                *(Uint32 *)&aline->x1 = clip_buffer->Output[1];
                addPrim(otpos, aline);

                if (LastBGR & BitSemiTransparent)
                {
                    // Copy the texture-page command that Bit_Init prepared.
                    Uint32 a = StoredTPagePrim.tag;
                    Uint32 b = StoredTPagePrim.code[0];
                    ptpage->tag = a;
                    ptpage->code[0] = b;
                    addPrim(otpos, ptpage);
                }
            }
            LastBGR = NewBGR;
            clip_buffer->Input[0].vx = clip_buffer->Input[1].vx;
            clip_buffer->Input[0].vy = clip_buffer->Input[1].vy;
            clip_buffer->Input[0].vz = clip_buffer->Input[1].vz;
        }
        pGPolyLine = (CGPolyLine *)pGPolyLine->mNext;
    }

    pPolyLine = PolyLineList;
    while (pPolyLine != 0)
    {
        clip_buffer->Input[0].vx = pPolyLine->mStart.vx;
        clip_buffer->Input[0].vy = pPolyLine->mStart.vy;
        clip_buffer->Input[0].vz = pPolyLine->mStart.vz;
        SLineSeg *pSeg = pPolyLine->mSegs;

        for (Sint32 i = 0; i < pPolyLine->mNumSegs; ++pSeg, ++i)
        {
            Uint32 CodeBGR = *(Uint32 *)&pSeg->r;
            clip_buffer->Input[1].vx = pSeg->End.vx;
            clip_buffer->Input[1].vy = pSeg->End.vy;
            clip_buffer->Input[1].vz = pSeg->End.vz;
            Sint32 sort = M3dAsm_ClipLine(clip_buffer);
            if (sort >= 0)
            {
                DR_TPAGE *ptpage = (DR_TPAGE *)pPoly;
                LINE_F2 *aline = (LINE_F2 *)(ptpage + 1);
                Uint8 *newppoly = (Uint8 *)(aline + 1);
                if (PolyBufferEnd < newppoly)
                    return;
                pPoly = (Uint32 *)newppoly;

                aline->tag = (sizeof(*aline) / sizeof(Uint32) - 1) << 24;
                *(Uint32 *)&aline->r0 = CodeBGR;

                Uint32 *otpos;
                if (pPolyLine->mForcedPriority != 0)
                    otpos = pDoubleBuffer->ViewportOT + pPolyLine->mForcedPriority;
                else
                    otpos = pDoubleBuffer->ViewportOT + sort;
                *(Uint32 *)&aline->x0 = clip_buffer->Output[0];
                *(Uint32 *)&aline->x1 = clip_buffer->Output[1];
                addPrim(otpos, aline);

                if (CodeBGR & BitSemiTransparent)
                {
                    // Copy the texture-page command that Bit_Init prepared.
                    Uint32 a = StoredTPagePrim.tag;
                    Uint32 b = StoredTPagePrim.code[0];
                    ptpage->tag = a;
                    ptpage->code[0] = b;
                    addPrim(otpos, ptpage);
                }
            }
            clip_buffer->Input[0].vx = clip_buffer->Input[1].vx;
            clip_buffer->Input[0].vy = clip_buffer->Input[1].vy;
            clip_buffer->Input[0].vz = clip_buffer->Input[1].vz;
        }
        pPolyLine = (CPolyLine *)pPolyLine->mNext;
    }

    for (pFlatBit = FlatBitList;
         pFlatBit != 0;
         pFlatBit = (CFlatBit *)pFlatBit->mNext)
    {
        long zed;
        Uint32 y0x0;
        POLY_FT4 *apoly;
        Uint8 *newppoly;
        Uint32 Scale;
        const Texture *stored;
        Uint32 foo1;
        Uint32 foo2;
        Uint32 foo3;
        Uint16 foo4;
        Sint16 Angle;
        Uint32 *ptr;
        Uint8 Flipped;
        Sint32 OffX;
        Sint32 OffY;
        Uint32 Width;
        Uint32 Height;
        Uint32 x_post_scale;
        Uint32 y_post_scale;

        Temp.vx = (pFlatBit->mPos.vx >> FRACBITS) - camera_pos.vx;
        Temp.vy = (pFlatBit->mPos.vy >> FRACBITS) - camera_pos.vy;
        Temp.vz = (pFlatBit->mPos.vz >> FRACBITS) - camera_pos.vz;
        gte_ldlv0(&Temp);
        gte_rtps();

        apoly = (POLY_FT4 *)pPoly;
        newppoly = (Uint8 *)(apoly + 1);
        if (PolyBufferEnd < newppoly)
            return;

        pPoly = (Uint32 *)newppoly;
        apoly->tag = (sizeof(*apoly) / sizeof(Uint32) - 1) << 24;
        *(Uint32 *)&apoly->r0 = pFlatBit->mCodeBGR;
        gte_stlvnl2(&zed);
        if (zed < GTEZedLimit || zed > pCurrentViewport->Yon)
        {
            pPoly = (Uint32 *)apoly;
            continue;
        }

        // Leave out a picture that would be over four times its size, unless that is allowed.
        Scale = pFlatBit->mScale;
        Scale = Scale * SCALE_ONE / zed;
        if (Scale > 4 * SCALE_ONE && !(pFlatBit->mBitFlags & ALLOWHUGE))
        {
            pPoly = (Uint32 *)apoly;
            continue;
        }

        gte_stsxy(&y0x0);
        stored = pFlatBit->mpPSXFrame->pTexture;

        // The texture words hold the corners' coordinates, the palette and the page.
        foo1 = *(Uint32 *)&stored->u0;
        foo2 = *(Uint32 *)&stored->u1;
        foo3 = *(Uint32 *)&stored->u2;
        foo4 = *(Uint16 *)&stored->u3;

        // A zero CLUT keeps the palette supplied by the texture.
        if (pFlatBit->mCLUT != 0)
        {
            *(Uint32 *)&apoly->u0 = (foo1 & USHRT_MAX) | (pFlatBit->mCLUT << 16);
        }
        else
        {
            *(Uint32 *)&apoly->u0 = foo1;
        }

        // Replace the texture's blend bits with the bit's own.
        *(Uint32 *)&apoly->u1 = (foo2 & ~(BlendMask << 16)) | (pFlatBit->mSemiTransparencyRate << 16);
        *(Uint32 *)&apoly->u2 = foo3;
        *(Uint16 *)&apoly->u3 = foo4;

        Angle = pFlatBit->mAngle;
        // Pull the right and bottom texture edges in by one texel.
        if (Scale >= 2 * SCALE_ONE || Angle != 0)
        {
            apoly->u1--;
            apoly->v2--;
            apoly->u3--;
            apoly->v3--;
        }

        // Skip the packet header. Each packed XY is followed by a UV word.
        ptr = (Uint32 *)&apoly->x0;
        Flipped = pFlatBit->mBitFlags & FLIP;
        OffX = pFlatBit->mpPSXFrame->OffX;
        OffY = pFlatBit->mpPSXFrame->OffY;
        Width = pFlatBit->mpPSXFrame->Width;
        Height = pFlatBit->mpPSXFrame->Height;

        // Only a turned picture is stretched by the post-scales.
        x_post_scale = pFlatBit->mPostScale & USHRT_MAX;
        y_post_scale = pFlatBit->mPostScale >> 16;
        Uint32 projectedScaleX = Scale * x_post_scale;
        Uint32 projectedScaleY = Scale * y_post_scale;

        // Best guess: nothing uses the negated scale; the corner order below mirrors
        // the picture.
        if (Flipped)
            x_post_scale = -x_post_scale;
        if (Angle == 0)
        {
            Sint16 X1 = Scale * OffX / SCALE_ONE;
            Sint32 Y1 = (Scale * OffY / SCALE_ONE) << 16;
            y0x0 += Y1 + X1;
            Width = Scale * Width / SCALE_ONE;
            Height = (Scale * Height / SCALE_ONE) * PackedYUnit;
            // The width is in pixels, the height already in the upper half of a position.
            if (Width < SmallFlatSize)
                Width = 2;
            if (Height < SmallFlatSize * PackedYUnit)
                Height = PackedYUnit;

            if (!Flipped)
            {
                ptr[0] = y0x0;
                ptr[2] = y0x0 + Width;
                ptr[4] = y0x0 + Height;
                ptr[6] = y0x0 + Width + Height;
            }
            else
            {
                ptr[2] = y0x0;
                ptr[0] = y0x0 + Width;
                ptr[6] = y0x0 + Height;
                ptr[4] = y0x0 + Width + Height;
            }
        }
        else
        {
            Sint32 sin = Sine(Angle);
            Sint32 cos = Cosine(Angle);
            Sint32 xsin = OffX * sin;
            Sint32 ysin = OffY * sin;
            Sint32 xcos = OffX * cos;
            Sint32 ycos = OffY * cos;
            Sint32 xwsin = xsin + pFlatBit->mpPSXFrame->Width * sin;
            Sint32 yhsin = ysin + pFlatBit->mpPSXFrame->Height * sin;
            Sint32 xwcos = xcos + pFlatBit->mpPSXFrame->Width * cos;
            Sint32 yhcos = ycos + pFlatBit->mpPSXFrame->Height * cos;
            Uint32 x_scale = projectedScaleX / ONE;
            Uint32 y_scale = projectedScaleY / ONE;

            if (!Flipped)
            {
                ptr[0] = FlatBitCorner(
                    y0x0, x_scale * (xcos - ysin), y_scale * (xsin + ycos));
                ptr[2] = FlatBitCorner(
                    y0x0, x_scale * (xwcos - ysin), y_scale * (xwsin + ycos));
                ptr[4] = FlatBitCorner(
                    y0x0, x_scale * (xcos - yhsin), y_scale * (xsin + yhcos));
                ptr[6] = FlatBitCorner(
                    y0x0, x_scale * (xwcos - yhsin), y_scale * (xwsin + yhcos));
            }
            else
            {
                ptr[2] = FlatBitCorner(
                    y0x0, x_scale * (xcos - ysin), y_scale * (xsin + ycos));
                ptr[0] = FlatBitCorner(
                    y0x0, x_scale * (xwcos - ysin), y_scale * (xwsin + ycos));
                ptr[6] = FlatBitCorner(
                    y0x0, x_scale * (xcos - yhsin), y_scale * (xsin + yhcos));
                ptr[4] = FlatBitCorner(
                    y0x0, x_scale * (xwcos - yhsin), y_scale * (xwsin + yhcos));
            }
        }

        if (pFlatBit->mForcedPriority != 0)
        {
            addPrim(pDoubleBuffer->ViewportOT + pFlatBit->mForcedPriority,
                    apoly);
        }
        else
        {
            addPrim(&pDoubleBuffer->ViewportOT[((zed - pFlatBit->mFrigDeltaZ) >> 2) & (OTSIZE - 1)],
                    apoly);
        }
    }

    for (pGlass = GlassList;
         pGlass != 0;
         pGlass = (CGlassBit *)pGlass->mNext)
    {
        SVECTOR STemp;
        long zed;
        POLY_F3 *aGou;
        DR_TPAGE *ptpage;
        Uint8 *newppoly;

        STemp.vx = (pGlass->mPosA.vx >> FRACBITS) - camera_pos.vx;
        STemp.vy = (pGlass->mPosA.vy >> FRACBITS) - camera_pos.vy;
        STemp.vz = (pGlass->mPosA.vz >> FRACBITS) - camera_pos.vz;
        gte_ldv0(&STemp);

        STemp.vx = (pGlass->mPosB.vx >> FRACBITS) - camera_pos.vx;
        STemp.vy = (pGlass->mPosB.vy >> FRACBITS) - camera_pos.vy;
        STemp.vz = (pGlass->mPosB.vz >> FRACBITS) - camera_pos.vz;
        gte_ldv1(&STemp);

        STemp.vx = (pGlass->mPosC.vx >> FRACBITS) - camera_pos.vx;
        STemp.vy = (pGlass->mPosC.vy >> FRACBITS) - camera_pos.vy;
        STemp.vz = (pGlass->mPosC.vz >> FRACBITS) - camera_pos.vz;
        gte_ldv2(&STemp);
        gte_rtpt();

        aGou = (POLY_F3 *)pPoly;
        ptpage = (DR_TPAGE *)(aGou + 1);
        newppoly = (Uint8 *)(ptpage + 1);
        if (PolyBufferEnd < newppoly)
            return;
        pPoly = (Uint32 *)newppoly;

        aGou->tag = (sizeof(*aGou) / sizeof(Uint32) - 1) << 24;
        aGou->code = PolyF3Code | SemiTransparentCode;
        aGou->r0 = pGlass->mR;
        aGou->g0 = pGlass->mG;
        aGou->b0 = pGlass->mB;

        // Copy the texture-page command that Bit_Init prepared.
        Uint32 a = StoredTPagePrim.tag;
        Uint32 b = StoredTPagePrim.code[0];
        ptpage->tag = a;
        ptpage->code[0] = b;
        gte_stsxy3(&aGou->x0, &aGou->x1, &aGou->x2);
        gte_stlvnl2(&zed);

        Uint32 *OTPos = &pDoubleBuffer->ViewportOT[(zed >> 2) & (OTSIZE - 1)];
        addPrim(OTPos, aGou);
        addPrim(OTPos, ptpage);
    }

    for (pGLine = GLineList;
         pGLine != 0;
         pGLine = (CGLine *)pGLine->mNext)
    {
        Uint32 y0x01;
        Uint32 y0x02;
        long zed;
        long zed2;

        Temp = (pGLine->mStart >> FRACBITS) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        gte_stlvnl2(&zed);

        if (zed >= pCurrentViewport->Hither && zed <= pCurrentViewport->Yon)
        {
            gte_stsxy(&y0x01);
            Temp = (pGLine->mEnd >> FRACBITS) - camera_pos;
            gte_ldlv0(&Temp);
            gte_rtps();
            gte_stlvnl2(&zed2);

            if (zed2 >= pCurrentViewport->Hither &&
                zed2 <= pCurrentViewport->Yon)
            {
                gte_stsxy(&y0x02);
                LINE_G2 *aline = (LINE_G2 *)pPoly;
                Uint8 *newppoly = (Uint8 *)(aline + 1);
                if (PolyBufferEnd < newppoly)
                    return;
                pPoly = (Uint32 *)newppoly;

                aline->tag = (sizeof(*aline) / sizeof(Uint32) - 1) << 24;
                *(Uint32 *)&aline->r0 = pGLine->mCodeBGR0;
                *(Uint32 *)&aline->r1 = pGLine->mPadBGR1;
                *(Uint32 *)&aline->x0 = y0x01;
                *(Uint32 *)&aline->x1 = y0x02;
                if (zed2 < zed)
                    zed = zed2;
                addPrim(&pDoubleBuffer->ViewportOT[(zed >> 2) & (OTSIZE - 1)], aline);
            }
        }
    }

    for (pQuad = QuadBitList;
         pQuad != 0;
         pQuad = (CQuadBit *)pQuad->mNext)
    {
        long ZedB;
        long ZedC;
        long ZedD;
        long MaxZed;
        const Texture *stored;
        POLY_FT4 *apoly;
        Uint8 *newppoly;
        Uint32 foo1;
        Uint32 foo2;
        Uint32 foo3;
        Uint16 foo4;

        if (pQuad->mpTexture == 0)
            continue;

        Temp = (pQuad->mPos >> FRACBITS) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        stored = pQuad->mpTexture;
        apoly = (POLY_FT4 *)pPoly;
        newppoly = (Uint8 *)(apoly + 1);
        if (PolyBufferEnd < newppoly)
            return;
        pPoly = (Uint32 *)newppoly;
        gte_stlvnl2(&MaxZed);
        if (MaxZed < pCurrentViewport->Hither || MaxZed > pCurrentViewport->Yon)
        {
            pPoly = (Uint32 *)apoly;
            continue;
        }
        gte_stsxy(&apoly->x0);

        Temp = (pQuad->mPosB >> FRACBITS) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        gte_stlvnl2(&ZedB);
        if (ZedB < pCurrentViewport->Hither || ZedB > pCurrentViewport->Yon)
        {
            pPoly = (Uint32 *)apoly;
            continue;
        }
        gte_stsxy(&apoly->x1);

        Temp = (pQuad->mPosC >> FRACBITS) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        apoly->tag = (sizeof(*apoly) / sizeof(Uint32) - 1) << 24;
        *(Uint32 *)&apoly->r0 = pQuad->mCodeBGR;
        if (ZedB > MaxZed)
            MaxZed = ZedB;

        gte_stlvnl2(&ZedC);
        if (ZedC < pCurrentViewport->Hither || ZedC > pCurrentViewport->Yon)
        {
            pPoly = (Uint32 *)apoly;
            continue;
        }
        gte_stsxy(&apoly->x2);

        Temp = (pQuad->mPosD >> FRACBITS) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        // The texture words hold the corners' coordinates, the palette and the page.
        foo1 = *(Uint32 *)&stored->u0;
        foo2 = *(Uint32 *)&stored->u1;
        foo3 = *(Uint32 *)&stored->u2;
        foo4 = *(Uint16 *)&stored->u3;
        *(Uint32 *)&apoly->u0 = foo1;
        *(Uint32 *)&apoly->u1 = foo2;
        *(Uint32 *)&apoly->u2 = foo3;
        *(Uint16 *)&apoly->u3 = foo4;
        if (pQuad->mFlags & SUBTRACTIVETRANS)
        {
            apoly->tpage = (apoly->tpage & ~BlendMask) | getTPage(Texture4Bit, TransSubtract, 0, 0);
        }
        if (ZedC > MaxZed)
            MaxZed = ZedC;

        gte_stlvnl2(&ZedD);
        if (ZedD < pCurrentViewport->Hither || ZedD > pCurrentViewport->Yon)
        {
            pPoly = (Uint32 *)apoly;
            continue;
        }
        gte_stsxy(&apoly->x3);

        if (MaxZed < ZedD)
            MaxZed = ZedD;
        addPrim(&pDoubleBuffer->ViewportOT[((MaxZed - pQuad->mFrigDeltaZ) >> 2) & (OTSIZE - 1)],
                apoly);
    }

    for (p_chunk = ChunkBitList;
         p_chunk != 0;
         p_chunk = (CChunkBit *)p_chunk->mNext)
    {
        DR_TWIN *p_overflow2;
        long opz;
        long ZedA;
        long ZedB;
        long ZedC;
        long ZedD;
        long MaxZed = -1;
        Uint32 y0x0A;
        Uint32 y0x0B;
        Uint32 y0x0C;
        Uint32 y0x0D;
        POLY_FT3 *aft3poly;
        DR_TWIN *pWinOff;
        DR_TWIN *pWinOn;
        Uint8 *newppoly;
        Uint32 *pOTPos;

        // Reserve room for both texture windows and all four triangular faces.
        p_overflow2 = (DR_TWIN *)pPoly;
        newppoly = (Uint8 *)((POLY_FT3 *)(p_overflow2 + 2) + 4);
        if (PolyBufferEnd < newppoly)
            return;

        Temp = p_chunk->mWorldPosA - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        gte_stlvnl2(&ZedA);
        gte_stsxy(&y0x0A);

        Temp = p_chunk->mWorldPosB - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        if (ZedA < pCurrentViewport->Hither ||
            ZedA > pCurrentViewport->Yon)
            continue;
        if (MaxZed < ZedA)
            MaxZed = ZedA;
        gte_stlvnl2(&ZedB);
        gte_stsxy(&y0x0B);

        Temp = p_chunk->mWorldPosC - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        if (ZedB < pCurrentViewport->Hither ||
            ZedB > pCurrentViewport->Yon)
            continue;
        if (MaxZed < ZedB)
            MaxZed = ZedB;
        gte_stlvnl2(&ZedC);
        gte_stsxy(&y0x0C);

        Temp = p_chunk->mWorldPosD - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        if (ZedC < pCurrentViewport->Hither ||
            ZedC > pCurrentViewport->Yon)
            continue;
        if (MaxZed < ZedC)
            MaxZed = ZedC;
        gte_stlvnl2(&ZedD);
        if (ZedD < pCurrentViewport->Hither || ZedD > pCurrentViewport->Yon)
            continue;
        if (MaxZed < ZedD)
            MaxZed = ZedD;
        gte_stsxy(&y0x0D);

        pOTPos = &pDoubleBuffer->ViewportOT[(MaxZed >> 2) & (OTSIZE - 1)];

        if (p_chunk->mTexWin != 0)
        {
            pWinOff = (DR_TWIN *)pPoly;
            pWinOn = pWinOff + 1;
            pPoly = (Uint32 *)(pWinOn + 1);

            RECT win;
            win.x = win.y = win.w = win.h = 0;
            // Reset the window after drawing. The ordering table is built in reverse.
            setTexWindow(pWinOff, &win);
            setTexWindow(pWinOn, &win);
            pWinOn->code[0] = p_chunk->mTexWin;
        }
        if (p_chunk->mTexWin != 0)
        {
            addPrim(pOTPos, pWinOff);
        }

        // Only the faces that are turned to the camera are drawn.
        aft3poly = (POLY_FT3 *)pPoly;
        gte_ldsxy3(y0x0A, y0x0B, y0x0C);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            aft3poly->tag = (sizeof(*aft3poly) / sizeof(Uint32) - 1) << 24;
            *(Uint32 *)&aft3poly->r0 = p_chunk->mB0G0R0 | (PolyFT3Code << 24);
            *(Uint32 *)&aft3poly->u0 = p_chunk->mClutV0U0;
            *(Uint32 *)&aft3poly->u1 = p_chunk->mTPageV1U1;
            *(Uint16 *)&aft3poly->u2 = p_chunk->mV2U2;
            *(Uint32 *)&aft3poly->x0 = y0x0A;
            *(Uint32 *)&aft3poly->x1 = y0x0B;
            *(Uint32 *)&aft3poly->x2 = y0x0C;
            addPrim(pOTPos, aft3poly);
            aft3poly++;
        }

        gte_ldsxy3(y0x0A, y0x0D, y0x0B);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            aft3poly->tag = (sizeof(*aft3poly) / sizeof(Uint32) - 1) << 24;
            *(Uint32 *)&aft3poly->r0 = p_chunk->mB1G1R1 | (PolyFT3Code << 24);
            *(Uint32 *)&aft3poly->u0 = p_chunk->mClutV0U0;
            *(Uint32 *)&aft3poly->u1 = p_chunk->mTPageV1U1;
            *(Uint16 *)&aft3poly->u2 = p_chunk->mV2U2;
            *(Uint32 *)&aft3poly->x0 = y0x0A;
            *(Uint32 *)&aft3poly->x1 = y0x0D;
            *(Uint32 *)&aft3poly->x2 = y0x0B;
            addPrim(pOTPos, aft3poly);
            aft3poly++;
        }

        gte_ldsxy3(y0x0B, y0x0D, y0x0C);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            aft3poly->tag = (sizeof(*aft3poly) / sizeof(Uint32) - 1) << 24;
            *(Uint32 *)&aft3poly->r0 = p_chunk->mB2G2R2 | (PolyFT3Code << 24);
            *(Uint32 *)&aft3poly->u0 = p_chunk->mClutV0U0;
            *(Uint32 *)&aft3poly->u1 = p_chunk->mTPageV1U1;
            *(Uint16 *)&aft3poly->u2 = p_chunk->mV2U2;
            *(Uint32 *)&aft3poly->x0 = y0x0B;
            *(Uint32 *)&aft3poly->x1 = y0x0D;
            *(Uint32 *)&aft3poly->x2 = y0x0C;
            addPrim(pOTPos, aft3poly);
            aft3poly++;
        }

        gte_ldsxy3(y0x0C, y0x0D, y0x0A);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            aft3poly->tag = (sizeof(*aft3poly) / sizeof(Uint32) - 1) << 24;
            *(Uint32 *)&aft3poly->r0 = p_chunk->mB3G3R3 | (PolyFT3Code << 24);
            *(Uint32 *)&aft3poly->u0 = p_chunk->mClutV0U0;
            *(Uint32 *)&aft3poly->u1 = p_chunk->mTPageV1U1;
            *(Uint16 *)&aft3poly->u2 = p_chunk->mV2U2;
            *(Uint32 *)&aft3poly->x0 = y0x0C;
            *(Uint32 *)&aft3poly->x1 = y0x0D;
            *(Uint32 *)&aft3poly->x2 = y0x0A;
            addPrim(pOTPos, aft3poly);
            aft3poly++;
        }
        pPoly = (Uint32 *)aft3poly;

        if (p_chunk->mTexWin != 0)
        {
            addPrim(pOTPos, pWinOn);
        }
    }

    pPixel = PixelList;
    while (pPixel != 0)
    {
        Temp = (pPixel->mPos >> FRACBITS) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        long zed;

        if ((pPixel->mWidthHeight & PixelSizeMask) == SinglePixel)
        {
            TILE_1 *atile = (TILE_1 *)pPoly;
            Uint8 *newppoly = (Uint8 *)(atile + 1);
            if (PolyBufferEnd < newppoly)
                return;
            pPoly = (Uint32 *)newppoly;
            atile->tag = pPixel->tag;
            *(Uint32 *)&atile->r0 = *(Uint32 *)&pPixel->r0;

            gte_stlvnl2(&zed);
            if (zed < pCurrentViewport->Hither ||
                zed > pCurrentViewport->Yon)
            {
                pPoly = (Uint32 *)atile;
                goto SKIPPIXEL;
            }
            gte_stsxy(&atile->x0);
            addPrim(&pDoubleBuffer->ViewportOT[((zed - pPixel->mFrigDeltaZ) >> 2) & (OTSIZE - 1)],
                    atile);
        }
        else
        {
            TILE *atile = (TILE *)pPoly;
            Uint8 *newppoly = (Uint8 *)(atile + 1);
            if (PolyBufferEnd < newppoly)
                return;
            pPoly = (Uint32 *)newppoly;
            atile->tag = pPixel->tag;
            *(Uint32 *)&atile->r0 = *(Uint32 *)&pPixel->r0;
            *(Uint32 *)&atile->w = pPixel->mWidthHeight;

            gte_stlvnl2(&zed);
            if (zed < pCurrentViewport->Hither ||
                zed > pCurrentViewport->Yon)
            {
                pPoly = (Uint32 *)atile;
                goto SKIPPIXEL;
            }
            gte_stsxy(&atile->x0);
            addPrim(&pDoubleBuffer->ViewportOT[((zed - pPixel->mFrigDeltaZ) >> 2) & (OTSIZE - 1)],
                    atile);
        }
SKIPPIXEL:
        pPixel = (CPixel *)pPixel->mNext;
    }

    Sint32 Loop1x = 0;
    Sint32 Loop1y = 0;
    Sint32 Loop2x = 0;
    Sint32 Loop2y = 0;
    Sint32 StoredA1x = 0;
    Sint32 StoredA1y = 0;
    Sint32 StoredA2x = 0;
    Sint32 StoredA2y = 0;
    Sint32 StoredAx = 0;
    Sint32 StoredAy = 0;
    // Set when the segment before was not drawn, so that this one works out its own start.
    Sint32 Broken = 0;
    CLinked2EndedBit *pLinked2EndedBit;
    for (pLinked2EndedBit = Linked2EndedBitList;
         pLinked2EndedBit != 0;
         pLinked2EndedBit = (CLinked2EndedBit *)pLinked2EndedBit->mNext)
    {
        const Texture *stored;
        long zed;
        Uint32 Width;
        Sint32 dA;
        Sint32 Ax;
        Sint32 Ay;
        Sint32 NeedToTransformA;
        POLY_FT4 *apoly;
        Uint8 *newppoly;
        Uint32 foo1;
        Uint32 foo2;
        Uint32 foo3;
        Uint16 foo4;
        Sint32 By0x0;
        Sint32 Bx;
        Sint32 By;
        Sint32 dB;
        Sint32 A1x;
        Sint32 A1y;
        Sint32 A2x;
        Sint32 A2y;
        Sint32 B1x;
        Sint32 B1y;
        Sint32 B2x;
        Sint32 B2y;
        Sint32 dy;
        Sint32 dx;
        Sint32 d;

        NeedToTransformA =
            ((pLinked2EndedBit->mBitFlags & CLinked2EndedBit::STARTSEG) != 0) || Broken;

        if (NeedToTransformA)
        {
            Temp = (pLinked2EndedBit->mEndPosA >> FRACBITS) - camera_pos;
            Sint32 Ay0x0;
            gte_ldlv0(&Temp);
            gte_rtps();
            stored = pLinked2EndedBit->mpPSXFrame->pTexture;
            Width = pLinked2EndedBit->mpPSXFrame->Width;
            gte_stlvnl2(&zed);
            if (zed < pCurrentViewport->Hither || zed > pCurrentViewport->Yon)
            {
                Broken = 1;
                continue;
            }
            gte_stsxy(&Ay0x0);
            Ax = (Sint16)Ay0x0;
            Ay = Ay0x0 >> 16;
            dA = (pLinked2EndedBit->mScale * Width / zed) >> 1;
            if (dA < MinRibbonWidth)
                dA = MinRibbonWidth;
        }
        else
        {
            Ax = StoredAx;
            Ay = StoredAy;
            stored = pLinked2EndedBit->mpPSXFrame->pTexture;
            Width = pLinked2EndedBit->mpPSXFrame->Width;
        }

        Temp = (pLinked2EndedBit->mEndPosB >> FRACBITS) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        apoly = (POLY_FT4 *)pPoly;
        newppoly = (Uint8 *)(apoly + 1);
        if (PolyBufferEnd < newppoly)
            return;
        pPoly = (Uint32 *)newppoly;
        apoly->tag = (sizeof(*apoly) / sizeof(Uint32) - 1) << 24;
        *(Uint32 *)&apoly->r0 = pLinked2EndedBit->mCodeBGR;

        // The texture words hold the corners' coordinates, the palette and the page.
        foo1 = *(Uint32 *)&stored->u0;
        foo2 = *(Uint32 *)&stored->u1;
        foo3 = *(Uint32 *)&stored->u2;
        foo4 = *(Uint16 *)&stored->u3;
        *(Uint32 *)&apoly->u0 = foo1;
        *(Uint32 *)&apoly->u1 = foo2;
        *(Uint32 *)&apoly->u2 = foo3;
        *(Uint16 *)&apoly->u3 = foo4;
        // Pull the right and bottom texture edges in by one texel.
        apoly->u1--;
        apoly->v2--;
        apoly->u3--;
        apoly->v3--;

        gte_stlvnl2(&zed);
        if (zed < pCurrentViewport->Hither || zed > pCurrentViewport->Yon)
        {
            pPoly = (Uint32 *)apoly;
            Broken = 1;
            continue;
        }
        gte_stsxy(&By0x0);
        Bx = (Sint16)By0x0;
        By = By0x0 >> 16;
        StoredAx = Bx;
        StoredAy = By;
        dB = (pLinked2EndedBit->mScale * Width / zed) >> 1;
        if (dB < MinRibbonWidth)
            dB = MinRibbonWidth;

        dx = Bx - Ax;
        dy = By - Ay;
        d = M3dMaths_SquareRoot0(dx * dx + dy * dy);
        if (d == 0)
        {
            pPoly = (Uint32 *)apoly;
            Broken = 1;
            continue;
        }

        if (NeedToTransformA)
        {
            Sint32 dydA = dy * dA;
            Sint32 dxdA = dx * dA;
            dydA /= d;
            dxdA /= d;
            A1x = Ax + dydA;
            A1y = Ay - dxdA;
            A2x = Ax - dydA;
            A2y = Ay + dxdA;
        }
        else
        {
            A1x = StoredA1x;
            A1y = StoredA1y;
            A2x = StoredA2x;
            A2y = StoredA2y;
        }

        if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::STARTSEG)
        {
            Loop1x = A1x;
            Loop1y = A1y;
            Loop2x = A2x;
            Loop2y = A2y;
        }

        if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::LOOPSEG)
        {
            B1x = Loop1x;
            B1y = Loop1y;
            B2x = Loop2x;
            B2y = Loop2y;
        }
        else
        {
            Sint32 dydB = dy * dB;
            Sint32 dxdB = dx * dB;
            dydB /= d;
            dxdB /= d;
            B1x = Bx + dydB;
            B1y = By - dxdB;
            B2x = Bx - dydB;
            B2y = By + dxdB;
        }
        StoredA1x = B1x;
        StoredA1y = B1y;
        StoredA2x = B2x;
        StoredA2y = B2y;

        if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::FLIP90)
        {
            if (!(pLinked2EndedBit->mBitFlags & CLinked2EndedBit::FLIP))
            {
                apoly->x0 = B2x;
                apoly->x1 = B1x;
                apoly->y0 = B2y;
                apoly->y1 = B1y;
                apoly->x2 = A2x;
                apoly->x3 = A1x;
                apoly->y2 = A2y;
                apoly->y3 = A1y;
            }
            else
            {
                apoly->x0 = B1x;
                apoly->x1 = B2x;
                apoly->y0 = B1y;
                apoly->y1 = B2y;
                apoly->x2 = A1x;
                apoly->x3 = A2x;
                apoly->y2 = A1y;
                apoly->y3 = A2y;
            }
        }
        else if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::FLIP)
        {
            apoly->x0 = A2x;
            apoly->x1 = B2x;
            apoly->y0 = A2y;
            apoly->y1 = B2y;
            apoly->x2 = A1x;
            apoly->x3 = B1x;
            apoly->y2 = A1y;
            apoly->y3 = B1y;
        }
        else
        {
            apoly->x0 = A1x;
            apoly->x1 = B1x;
            apoly->y0 = A1y;
            apoly->y1 = B1y;
            apoly->x2 = A2x;
            apoly->x3 = B2x;
            apoly->y2 = A2y;
            apoly->y3 = B2y;
        }

        addPrim(&pDoubleBuffer->ViewportOT[((zed - pLinked2EndedBit->mFrigDeltaZ) >> 2) & (OTSIZE - 1)],
                apoly);
        Broken = 0;
    }
}

/**
 * Release the ribbon's point storage.
 */
CGouraudRibbon::~CGouraudRibbon()
{
    TotalBitUsage -= Mem_GetBlockSize(mpPoints) + MemAllocationOverhead;
    Mem_Delete(mpPoints);
}

/** A unit normal has six fractional bits on both ribbon types. */
static const Sint32 RibbonNormalShift = 6;
static const Sint32 RibbonNormalOne = 1 << RibbonNormalShift;

/**
 * Derive the normalized screen-space normal of the segment between two
 * projected ribbon points.  Both components are zero when either point
 * is marked Bad or the segment is shorter than ClosenessLimit.
 *
 * @param pBuf Pair of projected endpoints used to derive the screen-space normal.
 * @param UnitX Receives the normalized horizontal component.
 * @param UnitY Receives the normalized vertical component.
 * @param ClosenessLimit Minimum approximate segment length required for normalization.
 */
static void CalcScreenNormal(SCalcBuffer *pBuf, Sint32 &UnitX, Sint32 &UnitY, Sint32 ClosenessLimit)
{
    if (pBuf[0].Bad || pBuf[1].Bad)
    {
        UnitX = UnitY = 0;
        return;
    }

    Sint32 xa = (Sint16)pBuf[0].Pos;
    Sint32 ya = pBuf[0].Pos >> 16;
    Sint32 xb = (Sint16)pBuf[1].Pos;
    Sint32 yb = pBuf[1].Pos >> 16;
    // Measure the segment for the narrower screen, then scale the normal back.
    Sint32 dx = xb - xa;
    Sint32 dy = yb - ya;
    dx = dx * RibbonScreenWidth / SCREENWIDTH;
    UnitX = dy;
    UnitY = -dx;
    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    Sint32 l;
    if (dx > dy)
        l = dx + dy / 2;
    else
        l = dy + dx / 2;
    if (l >= ClosenessLimit)
    {
        UnitX = UnitX * RibbonNormalOne / l;
        UnitY = UnitY * RibbonNormalOne / l;
        UnitX = UnitX * SCREENWIDTH / RibbonScreenWidth;
        return;
    }
    UnitX = UnitY = 0;
}

/**
 * Project the ribbon's points and draw each segment as a pair of
 * Gouraud-shaded quads, adding a quad back to earlier screen positions
 * once the trail is established.
 */
void CGouraudRibbon::Display()
{
    SRibbonPoint *pPoint;
    SCalcBuffer *pBuf;
    Sint32 LastNormalX;
    Sint32 LastNormalY;
    SCalcBuffer *pLastBuf;
    SRibbonPoint *pLastPoint;
    Sint32 x;
    Sint32 y;
    Sint32 dx;
    Sint32 dy;
    Sint32 LastTop;
    Sint32 LastBottom;

    pBuf = (SCalcBuffer *)getScratchAddr(0);
    pPoint = mpPoints;
    for (Sint32 i = 0; i < mNumPoints; i++)
    {
        pBuf->Zed = Transform(pPoint->Pos, pBuf->Pos);
        if (pBuf->Zed < pCurrentViewport->Hither ||
            pBuf->Zed > pCurrentViewport->Yon)
        {
            pBuf->Bad = 1;
        }
        else
        {
            pBuf->Bad = 0;
            pBuf->ScrWidth = (pPoint->Width * RibbonProjection) / pBuf->Zed;
        }
        pBuf++;
        pPoint++;
    }

    pBuf = (SCalcBuffer *)getScratchAddr(0);
    CalcScreenNormal(pBuf, LastNormalX, LastNormalY, 2);
    pBuf->NormalX = LastNormalX;
    pBuf->NormalY = LastNormalY;

    pBuf = (SCalcBuffer *)getScratchAddr(0) + 1;
    for (Sint32 i = 1; i < mNumPoints - 1; i++)
    {
        Sint32 TempX;
        Sint32 TempY;
        CalcScreenNormal(pBuf, TempX, TempY, 2);
        pBuf->NormalX = (TempX + LastNormalX) / 2;
        pBuf->NormalY = (TempY + LastNormalY) / 2;
        LastNormalX = TempX;
        LastNormalY = TempY;
        pBuf++;
    }
    pBuf->NormalX = LastNormalX;
    pBuf->NormalY = LastNormalY;

    pBuf = (SCalcBuffer *)getScratchAddr(0);
    pLastBuf = pBuf;
    x = (Sint16)pBuf->Pos;
    y = pBuf->Pos >> 16;
    dx = (pBuf->NormalX * pBuf->ScrWidth) >> RibbonNormalShift;
    dy = (pBuf->NormalY * pBuf->ScrWidth) >> RibbonNormalShift;
    LastTop = ((y + dy) * PackedYUnit) | ((x + dx) & USHRT_MAX);
    LastBottom = ((y - dy) * PackedYUnit) | ((x - dx) & USHRT_MAX);

    pLastPoint = mpPoints;
    pPoint = pLastPoint + 1;
    pBuf++;
    for (Sint32 i = 1; i < mNumPoints; i++)
    {
        Uint32 *pOTPos;
        if ((pBuf->NormalX | pBuf->NormalY) &&
            (pLastBuf->NormalX | pLastBuf->NormalY))
        {
            pOTPos = &pDoubleBuffer->ViewportOT[((pBuf->Zed - mFrigDeltaZ) >> 2) & (OTSIZE - 1)];
            dx = (pBuf->NormalX * pBuf->ScrWidth) >> RibbonNormalShift;
            dy = (pBuf->NormalY * pBuf->ScrWidth) >> RibbonNormalShift;
            x = (Sint16)pBuf->Pos;
            y = pBuf->Pos >> 16;
            Sint32 NewTop = ((y + dy) * PackedYUnit) | ((x + dx) & USHRT_MAX);
            Sint32 NewBottom = ((y - dy) * PackedYUnit) | ((x - dx) & USHRT_MAX);
            POLY_G4 *pTopPoly = (POLY_G4 *)pPoly;
            POLY_G4 *pBottomPoly = pTopPoly + 1;
            DR_TPAGE *ptpage = (DR_TPAGE *)(pBottomPoly + 1);
            Uint8 *newppoly = (Uint8 *)(ptpage + 1);

            if (PolyBufferEnd < newppoly)
                goto SEEYA;

            // Copy the texture-page command that Bit_Init prepared.
            Uint32 a = StoredTPagePrim.tag;
            Uint32 b = StoredTPagePrim.code[0];
            ptpage->tag = a;
            ptpage->code[0] = b;
            pPoly = (Uint32 *)newppoly;

            if (mTrail > 2)
            {
                POLY_G4 *pTrail = (POLY_G4 *)pPoly;
                Uint8 *newppoly = (Uint8 *)(pTrail + 1);
                if (PolyBufferEnd < newppoly)
                    goto SEEYA;
                pPoly = (Uint32 *)newppoly;
                pTrail->tag = (sizeof(*pTrail) / sizeof(Uint32) - 1) << 24;
                *(Uint32 *)&pTrail->r0 = BitTranslucentG4;
                *(Uint32 *)&pTrail->r1 = 0;
                *(Uint32 *)&pTrail->r3 = *(Uint32 *)&pLastPoint->r;
                *(Uint32 *)&pTrail->r2 = *(Uint32 *)&pPoint->r;
                *(Uint32 *)&pTrail->x1 = pLastPoint->Last2Scr;
                *(Uint32 *)&pTrail->x0 = pPoint->Last2Scr;
                *(Uint32 *)&pTrail->x3 = pLastBuf->Pos;
                *(Uint32 *)&pTrail->x2 = pBuf->Pos;
                addPrim(pOTPos, pTrail);
            }

            pBottomPoly->tag = (sizeof(*pBottomPoly) / sizeof(Uint32) - 1) << 24;
            pTopPoly->tag = (sizeof(*pTopPoly) / sizeof(Uint32) - 1) << 24;
            *(Uint32 *)&pBottomPoly->r0 = BitTranslucentG4;
            *(Uint32 *)&pTopPoly->r0 = BitTranslucentG4;
            *(Uint32 *)&pTopPoly->r1 = 0;
            *(Uint32 *)&pTopPoly->r3 = *(Uint32 *)&pLastPoint->r;
            *(Uint32 *)&pTopPoly->r2 = *(Uint32 *)&pPoint->r;
            *(Uint32 *)&pTopPoly->x0 = NewTop;
            *(Uint32 *)&pTopPoly->x1 = LastTop;
            *(Uint32 *)&pTopPoly->x2 = pBuf->Pos;
            *(Uint32 *)&pTopPoly->x3 = pLastBuf->Pos;
            addPrim(pOTPos, pTopPoly);

            *(Uint32 *)&pBottomPoly->r1 = 0;
            *(Uint32 *)&pBottomPoly->r3 = *(Uint32 *)&pLastPoint->r;
            *(Uint32 *)&pBottomPoly->r2 = *(Uint32 *)&pPoint->r;
            *(Uint32 *)&pBottomPoly->x0 = NewBottom;
            *(Uint32 *)&pBottomPoly->x1 = LastBottom;
            *(Uint32 *)&pBottomPoly->x2 = pBuf->Pos;
            *(Uint32 *)&pBottomPoly->x3 = pLastBuf->Pos;
            addPrim(pOTPos, pBottomPoly);
            addPrim(pOTPos, ptpage);
            LastTop = NewTop;
            LastBottom = NewBottom;
        }

        pLastBuf++;
        pBuf++;
        pLastPoint++;
        pPoint++;
    }

SEEYA:
    if (mTrail != 0)
    {
        pBuf = (SCalcBuffer *)getScratchAddr(0);
        pPoint = mpPoints;
        for (Sint32 i = 0; i < mNumPoints; i++)
        {
            if (mTrail == 1)
            {
                pPoint->Last2Scr = pPoint->Last1Scr = pBuf->Pos;
            }
            else
            {
                pPoint->Last2Scr = pPoint->Last1Scr;
                pPoint->Last1Scr = pBuf->Pos;
            }
            pPoint++;
            pBuf++;
        }
        mTrail++;
    }
}

/**
 * Allocate the ribbon's points with zero widths, store its trail setting,
 * and set the texture V step per segment to 8.
 *
 * @param NumPoints  Number of stored ribbon points.
 * @param LeaveTrail  Trail setting kept in mTrail; CTexturedRibbon::Display
 *                    does not read it.
 */
CTexturedRibbon::CTexturedRibbon(Sint32 NumPoints, Sint32 LeaveTrail)
{
    mNumPoints = NumPoints;
    mpPoints = (SRibbonPoint *)Mem_New(NumPoints * sizeof(SRibbonPoint), SMALLHEAP, 1);
    TotalBitUsage += Mem_GetBlockSize(mpPoints) + MemAllocationOverhead;
    for (Sint32 i = 0; i < mNumPoints; i++)
    {
        mpPoints[i].Width = mpPoints[i].WidthB = 0;
    }
    mTrail = LeaveTrail;
    mDv = 8;
}

/**
 * Release the ribbon's point storage.
 */
CTexturedRibbon::~CTexturedRibbon()
{
    TotalBitUsage -= Mem_GetBlockSize(mpPoints) + MemAllocationOverhead;
    Mem_Delete(mpPoints);
}

/**
 * Select the ribbon texture by checksum.
 *
 * @param Checksum  Checksum identifying the texture in the texture checksum
 *                  hash table.
 */
void CTexturedRibbon::SetTexture(Uint32 Checksum)
{
    mpTex = Spool_FindTextureEntry(Checksum);
}

/**
 * Unless mDontDisplay is set, project the ribbon's points and draw each
 * segment as four textured Gouraud quads inside a 64x64 texture window.
 */
void CTexturedRibbon::Display()
{
    enum { WindowSize = 64, WindowMask = WindowSize - 1, BandWidth = WindowSize / 4 };
    SRibbonPoint *pPoint;
    SCalcBuffer *pBuf;
    Sint32 LastNormalX;
    Sint32 LastNormalY;
    SCalcBuffer *pLastBuf;
    SRibbonPoint *pLastPoint;
    Sint32 x;
    Sint32 y;
    Sint32 dx;
    Sint32 dy;
    Sint32 dxB;
    Sint32 dyB;
    Sint32 LastTop;
    Sint32 LastBottom;
    Sint32 LastTopB;
    Sint32 LastBottomB;
    Sint32 voff;

    if (mDontDisplay)
        return;

    pBuf = (SCalcBuffer *)getScratchAddr(0);
    pPoint = mpPoints;
    for (Sint32 i = 0; i < mNumPoints; i++)
    {
        pBuf->Zed = Transform(pPoint->Pos, pBuf->Pos);
        if (pBuf->Zed < pCurrentViewport->Hither ||
            pBuf->Zed > pCurrentViewport->Yon)
        {
            pBuf->Bad = 1;
        }
        else
        {
            pBuf->Bad = 0;
            pBuf->ScrWidth = (pPoint->Width * RibbonProjection) / pBuf->Zed;
            pBuf->ScrWidthB = (pPoint->WidthB * RibbonProjection) / pBuf->Zed;
        }
        pBuf++;
        pPoint++;
    }

    LastNormalX = 0;
    LastNormalY = 0;
    pBuf = (SCalcBuffer *)getScratchAddr(0);
    for (Sint32 i = 0; i < mNumPoints - 1; i++)
    {
        CalcScreenNormal(pBuf, pBuf->NormalX, pBuf->NormalY, 4);
        if (pBuf->NormalX == 0 && pBuf->NormalY == 0)
        {
            pBuf->NormalX = LastNormalX;
            pBuf->NormalY = LastNormalY;
        }
        LastNormalX = pBuf->NormalX;
        LastNormalY = pBuf->NormalY;
        pBuf++;
    }
    pBuf->NormalX = LastNormalX;
    pBuf->NormalY = LastNormalY;

    pBuf = (SCalcBuffer *)getScratchAddr(0);
    pLastBuf = pBuf;
    pLastPoint = mpPoints;
    pPoint = pLastPoint + 1;
    x = (Sint16)pBuf->Pos;
    y = pBuf->Pos >> 16;
    dx = (pBuf->NormalX * pBuf->ScrWidth) >> RibbonNormalShift;
    dy = (pBuf->NormalY * pBuf->ScrWidth) >> RibbonNormalShift;
    dxB = (pBuf->NormalX * pBuf->ScrWidthB) >> RibbonNormalShift;
    dyB = (pBuf->NormalY * pBuf->ScrWidthB) >> RibbonNormalShift;
    LastTop = ((y + dy) * PackedYUnit) | ((x + dx) & USHRT_MAX);
    LastBottom = ((y - dy) * PackedYUnit) | ((x - dx) & USHRT_MAX);
    LastTopB = ((y + dyB) * PackedYUnit) | ((x + dxB) & USHRT_MAX);
    LastBottomB = ((y - dyB) * PackedYUnit) | ((x - dxB) & USHRT_MAX);

    voff = mV;
    pBuf++;
    for (Sint32 i = 1; i < mNumPoints; i++)
    {
        Uint32 *pOTPos;
        if ((pBuf->NormalX | pBuf->NormalY) &&
            (pLastBuf->NormalX | pLastBuf->NormalY))
        {
            Sint32 MinZ = pLastBuf->Zed;
            if (pBuf->Zed < MinZ)
                MinZ = pBuf->Zed;

            x = (Sint16)pBuf->Pos;
            y = pBuf->Pos >> 16;
            dx = (pBuf->NormalX * pBuf->ScrWidth) >> RibbonNormalShift;
            dy = (pBuf->NormalY * pBuf->ScrWidth) >> RibbonNormalShift;
            dxB = (pBuf->NormalX * pBuf->ScrWidthB) >> RibbonNormalShift;
            dyB = (pBuf->NormalY * pBuf->ScrWidthB) >> RibbonNormalShift;

            Sint32 NewTop = ((y + dy) * PackedYUnit) | ((x + dx) & USHRT_MAX);
            Sint32 NewBottom = ((y - dy) * PackedYUnit) | ((x - dx) & USHRT_MAX);
            pOTPos = &pDoubleBuffer->ViewportOT[(MinZ >> 2) & (OTSIZE - 1)];
            Sint32 NewTopB = ((y + dyB) * PackedYUnit) | ((x + dxB) & USHRT_MAX);
            Sint32 NewBottomB = ((y - dyB) * PackedYUnit) | ((x - dxB) & USHRT_MAX);

            // The second half of the ribbon sways up and down.
            if (mWibble != 0 && mNumPoints / 2 <= i)
            {
                NewTop = ((y + dy + Sine(TTime * 200 + 130) / (ONE / 2)) * PackedYUnit) |
                         ((x + dx) & USHRT_MAX);

                y += Sine(TTime * 250) * 3 / ONE;
                pBuf->Pos = (pBuf->Pos & USHRT_MAX) | (y * PackedYUnit);

                NewBottom = ((y - dy + Sine(TTime * 150 + 100) / (ONE / 2)) * PackedYUnit) |
                            ((x - dx) & USHRT_MAX);
            }

            POLY_GT4 *pTopPoly = (POLY_GT4 *)pPoly;
            POLY_GT4 *pBottomPoly = pTopPoly + 1;
            POLY_GT4 *pTopPolyB = pBottomPoly + 1;
            POLY_GT4 *pBottomPolyB = pTopPolyB + 1;
            DR_TWIN *pWinOn = (DR_TWIN *)(pBottomPolyB + 1);
            DR_TWIN *pWinOff = pWinOn + 1;
            DR_TPAGE *ptpage = (DR_TPAGE *)(pWinOff + 1);
            Uint8 *newppoly = (Uint8 *)(ptpage + 1);
            if (PolyBufferEnd < newppoly)
                return;

            pPoly = (Uint32 *)newppoly;

            RECT win;
            win.x = win.y = win.w = win.h = 0;
            setTexWindow(pWinOff, &win);

            win.x = mpTex->u0;
            win.y = mpTex->v0;
            win.h = win.w = WindowSize;
            setTexWindow(pWinOn, &win);
            addPrim(pOTPos, pWinOff);

            pTopPoly->tag = pBottomPoly->tag =
                pTopPolyB->tag = pBottomPolyB->tag =
                    (sizeof(POLY_GT4) / sizeof(Uint32) - 1) << 24;

            pTopPoly->clut = pBottomPoly->clut =
                pTopPolyB->clut = pBottomPolyB->clut =
                    mpTex->clut;
            pTopPoly->tpage = pBottomPoly->tpage =
                pTopPolyB->tpage = pBottomPolyB->tpage =
                    mpTex->tpage;

            Sint32 u;
            Sint32 v;
            u = mpTex->u0 + (mU & WindowMask);
            v = mpTex->v0 + (voff & WindowMask);

            // Vertices 0 and 2 form the current edge, 1 and 3 the previous edge.
            pTopPolyB->u0 = u;
            pTopPolyB->v0 = v;
            pTopPolyB->u2 = u + BandWidth;
            pTopPolyB->v2 = v;
            pTopPolyB->u1 = u;
            pTopPolyB->v1 = v + mDv;
            pTopPolyB->u3 = u + BandWidth;
            pTopPolyB->v3 = v + mDv;

            pTopPoly->u0 = u + BandWidth;
            pTopPoly->v0 = v;
            pTopPoly->u2 = u + 2 * BandWidth;
            pTopPoly->v2 = v;
            pTopPoly->u1 = u + BandWidth;
            pTopPoly->v1 = v + mDv;
            pTopPoly->u3 = u + 2 * BandWidth;
            pTopPoly->v3 = v + mDv;

            pBottomPoly->u0 = u + 3 * BandWidth;
            pBottomPoly->v0 = v;
            pBottomPoly->u2 = u + 2 * BandWidth;
            pBottomPoly->v2 = v;
            pBottomPoly->u1 = u + 3 * BandWidth;
            pBottomPoly->v1 = v + mDv;
            pBottomPoly->u3 = u + 2 * BandWidth;
            pBottomPoly->v3 = v + mDv;

            pBottomPolyB->u0 = u + WindowSize;
            pBottomPolyB->v0 = v;
            pBottomPolyB->u2 = u + 3 * BandWidth;
            pBottomPolyB->v2 = v;
            pBottomPolyB->u1 = u + WindowSize;
            pBottomPolyB->v1 = v + mDv;
            pBottomPolyB->u3 = u + 3 * BandWidth;
            pBottomPolyB->v3 = v + mDv;
            voff -= mDv;

            *(Uint32 *)&pTopPoly->r0 = *(Uint32 *)&pPoint->rB;
            *(Uint32 *)&pTopPoly->r1 = *(Uint32 *)&pLastPoint->rB;
            *(Uint32 *)&pTopPoly->r2 = *(Uint32 *)&pPoint->r;
            *(Uint32 *)&pTopPoly->r3 = *(Uint32 *)&pLastPoint->r;
            *(Uint32 *)&pTopPoly->x0 = NewTop;
            *(Uint32 *)&pTopPoly->x1 = LastTop;
            *(Uint32 *)&pTopPoly->x2 = pBuf->Pos;
            *(Uint32 *)&pTopPoly->x3 = pLastBuf->Pos;

            *(Uint32 *)&pTopPolyB->r0 = 0;
            *(Uint32 *)&pTopPolyB->r1 = 0;
            *(Uint32 *)&pTopPolyB->r2 = *(Uint32 *)&pPoint->rB;
            *(Uint32 *)&pTopPolyB->r3 = *(Uint32 *)&pLastPoint->rB;
            *(Uint32 *)&pTopPolyB->x0 = NewTopB;
            *(Uint32 *)&pTopPolyB->x1 = LastTopB;
            *(Uint32 *)&pTopPolyB->x2 = NewTop;
            *(Uint32 *)&pTopPolyB->x3 = LastTop;

            *(Uint32 *)&pBottomPoly->r0 = *(Uint32 *)&pPoint->rB;
            *(Uint32 *)&pBottomPoly->r1 = *(Uint32 *)&pLastPoint->rB;
            *(Uint32 *)&pBottomPoly->r2 = *(Uint32 *)&pPoint->r;
            *(Uint32 *)&pBottomPoly->r3 = *(Uint32 *)&pLastPoint->r;
            *(Uint32 *)&pBottomPoly->x0 = NewBottom;
            *(Uint32 *)&pBottomPoly->x1 = LastBottom;
            *(Uint32 *)&pBottomPoly->x2 = pBuf->Pos;
            *(Uint32 *)&pBottomPoly->x3 = pLastBuf->Pos;

            *(Uint32 *)&pBottomPolyB->r0 = 0;
            *(Uint32 *)&pBottomPolyB->r1 = 0;
            *(Uint32 *)&pBottomPolyB->r2 = *(Uint32 *)&pPoint->rB;
            *(Uint32 *)&pBottomPolyB->r3 = *(Uint32 *)&pLastPoint->rB;
            *(Uint32 *)&pBottomPolyB->x0 = NewBottomB;
            *(Uint32 *)&pBottomPolyB->x1 = LastBottomB;
            *(Uint32 *)&pBottomPolyB->x2 = NewBottom;
            *(Uint32 *)&pBottomPolyB->x3 = LastBottom;

            pBottomPolyB->code = PolyGT4Code | SemiTransparentCode;
            pTopPolyB->code = PolyGT4Code | SemiTransparentCode;
            pBottomPoly->code = PolyGT4Code | SemiTransparentCode;
            pTopPoly->code = PolyGT4Code | SemiTransparentCode;

            addPrim(pOTPos, pTopPoly);
            addPrim(pOTPos, pTopPolyB);
            addPrim(pOTPos, pBottomPoly);
            addPrim(pOTPos, pBottomPolyB);

            LastTop = NewTop;
            LastBottom = NewBottom;
            LastTopB = NewTopB;
            LastBottomB = NewBottomB;

            addPrim(pOTPos, pWinOn);

            // Copy the texture-page command that Bit_Init prepared.
            Uint32 a = StoredTPagePrim.tag;
            Uint32 b = StoredTPagePrim.code[0];
            ptpage->tag = a;
            ptpage->code[0] = b;
            addPrim(pOTPos, ptpage);
        }

        pLastBuf++;
        pBuf++;
        pLastPoint++;
        pPoint++;
    }
}
