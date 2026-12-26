// BIT.cpp -- Transient effect bits: particles, sparks, glows, ribbons, lines, fragments

#include "TYPES.h"
#include "BIT.h"
#include "BUTTONSANIM.h"
#include "CAMERASELECTION.h"
#include "PDOUBLEBUFFER.h"
#include "MAIN.h"
#include "DB.h"
#include "ORDERINGTABLE.h"
#include "globals.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBETC.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include <MEMORY.H>
#include "gte_extensions.h"
#include "PLACEMENT.h"
#include "PAL.h"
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
#include "QUADTEXTURE.h"
#include "RCOSSIN.h"
#include "QUICKANIMLOOKUP.h"
#include "SCAMERA.h"
#include "SVIEWPORT.h"
#include "SPOOL.h"
#include "M3DMATHS.h"
#include "SQUAREDLENGTH.h"
#include "M3DASM.h"
#include "CVECTOROPS.h"

/** General world-space particle polygon. */
struct CGenPoly : CBit {
    Uint16 mGouraud;
    Uint16 mPad;
    SVECTOR mPosA;
    SVECTOR mPosB;
    SVECTOR mPosC;
    SVECTOR mPosD;
    struct CVector mWorldPosA;
    struct CVector mWorldPosB;
    struct CVector mWorldPosC;
    struct CVector mWorldPosD;
    struct CSVector mAngles;
    Uint32 mClutV0U0;
    Uint32 mTPageV1U1;
    Uint16 mV2U2;
    Uint16 mV3U3;
    Uint32 mB0G0R0;
    Uint32 mPadB1G1R1;
    Uint32 mPadB2G2R2;
    Uint32 mPadB3G3R3;
    Uint32 mTexWin;

    ~CGenPoly();
};

#include "CCHUNKBIT.h"

#include "CGLOW.h"

#include "CWOBBLYGLOW.h"

#include "CFLATBIT.h"

#include "CLINKED2ENDEDBIT.h"

#include "CPIXEL.h"

#include "CSPARK.h"

/** Flat particle retired by its animation frame. */
struct CSimpleAnim : CFlatBit {
    Sint32 mDie;
    Sint32 mDieFrame;

    ~CSimpleAnim();
    /** Advance the animation; retire it at mDieFrame, or hold or loop it. */
    void Move();
};

#include "CMOTIONBLUR.h"

/** Motion blur that persists through scale and colour decay. */
struct CMotionBlurImmortal : CMotionBlur {
    ~CMotionBlurImmortal();
    /** Advance the immortal blur without retiring it on shrink or fade. */
    void Move();
};

/** Flat fragment with lifetime-limited motion. */
struct CFrag : CFlatBit {
    ~CFrag();
    /** Advance fragment physics and retire it at the end of its lifetime. */
    void Move();
};

/** Special-display ribbon with interpolated vertex colours. */
struct CGouraudRibbon : CSpecialDisplay {
    Sint32 mTrail;
    Sint32 mNumPoints;
    struct SRibbonPoint *mpPoints;

    ~CGouraudRibbon();
    /** Render the Gouraud-shaded ribbon into the current primitive buffer. */
    void Display();
};

#include "CTEXTUREDRIBBON.h"

#include "CRIBBON.h"

#include "CSMOKETRAIL.h"

#include "CGLASSBIT.h"

/**
 * M3dAsm_ClipLine projects the two input endpoints into packed screen coordinates.
 * ClipFraction bounds the visible interval along the line, with 4096 at the end.
 * Only the clipping path computes signed distances to the six frustum planes.
 */
struct SClipLineBuf {
    struct CVector Input[2];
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

/** Enable the transient bit-effect cache by default. */
Sint32 UseCacheForBits = 1;

/** The PlayStation trigonometry table covers a full turn in 4096 steps. */
static const Uint32 BitFullTurn = SinCosAngleMask + 1;

/** World positions use 20.12 fixed point. Camera positions are integral here. */
enum { PositionFractionBits = 12 };

/** Return the fixed-point sine of an angle in units of 1/4096 turn. */
static inline Sint16 Sine(Uint32 angle)
{
    return SinCosTable[angle & SinCosAngleMask].Sin;
}

// Animations that Bit_Init looks up into QuickAnimLookup.
static char *AnimNames[] = {
    "SHADOW",
    "SMOKE",
    "orbit",
    "ribbon",
    "smtile",
    "Buttons",
};
static const Sint32 QuickAnimationCount = sizeof(AnimNames) / sizeof(AnimNames[0]);
SAnimFrame *QuickAnimLookup[QuickAnimationCount] = {};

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

/** GPU commands and the semi-transparency bit in the command byte. */
enum {
    BitF3Code = 0x20,
    BitFT3Code = 0x24,
    BitFT4Code = 0x2C,
    BitG3Code = 0x30,
    BitG4Code = 0x38,
    BitGT4Code = 0x3C,
    BitTile1Code = 0x68,
    BitTileCode = 0x60,
    BitSemiTransparentFlag = 2
};

/** Set the semi-transparency bit in the GPU command byte of a packed colour. */
static const Uint32 BitSemiTransparent = BitSemiTransparentFlag << 24;

/** Flat textured quads start with neutral modulation on every channel. */
static const Uint32 BitDefaultFT4 = (BitFT4Code << 24) | 0x808080;
static const Uint32 BitRGBMask = 0x00FFFFFF;
static const Uint32 BitCommandMask = ~BitRGBMask;

/** Semi-transparent Gouraud triangles and quads, with RGB in the low bytes. */
static const Uint32 BitTranslucentG3 = (BitG3Code << 24) | BitSemiTransparent;
static const Uint32 BitTranslucentG4 = (BitG4Code << 24) | BitSemiTransparent;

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
    CVector Temp;
    Temp.vx = (Pos.vx >> PositionFractionBits) - MikeCamera[Camera_CurrentMikeCamera].Position.vx;
    Temp.vy = (Pos.vy >> PositionFractionBits) - MikeCamera[Camera_CurrentMikeCamera].Position.vy;
    Temp.vz = (Pos.vz >> PositionFractionBits) - MikeCamera[Camera_CurrentMikeCamera].Position.vz;

    long Zed;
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
    SetDrawTPage(&StoredTPagePrim, 1, 1, GetTPage(0, 1, 0, 0));
    for (Sint32 i = 0; i < QuickAnimationCount; ++i)
    {
        QuickAnimLookup[i] = Spool_FindAnim(AnimNames[i]);
    }
    ButtonsAnim = Spool_FindAnim("Buttons");
    pShadowTexture = Spool_FindTextureEntry(0x2A3B2550);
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
    for (;;)
    {
        if (pList->mProtected == 0)
        {
            delete pList;
        }
        if (pNext == 0)
            return;
        pList = pNext;
        pNext = pNext->mNext;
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
    for (;;)
    {
        if (pBit->mDead != 0)
        {
            delete pBit;
        }
        if (pNext == 0)
            return;
        pBit = pNext;
        pNext = pNext->mNext;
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
    // The demo still tests the cache flag, but both paths allocate on heap 0.
    if (UseCacheForBits)
        pnew = Mem_New(size, 0, 1);
    else
        pnew = Mem_New(size, 0, 1);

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
    // The head may be stored as a pointer to any particle subclass.
    // Copy the pointer bytes without aliasing the caller's pointer type.
    CBit **pList = (CBit **)p;
    CBit *head;
    memcpy(&head, pList, sizeof(head));
    mPrevious = 0;
    mNext = head;
    CBit *current = this;
    memcpy(pList, &current, sizeof(current));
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

    CBit *head;
    memcpy(&head, pList, sizeof(head));
    if (head == this)
        memcpy(pList, &mNext, sizeof(mNext));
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
 * Set unit friction on every axis and increment BitCount.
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
enum { FrameFractionBits = 8, OneFrame = 1 << FrameFractionBits };

/**
 * Advance half a frame per tick at normal speed. Set the initial scale
 * and a mid-grey POLY_FT4 colour.
 */
CFT4Bit::CFT4Bit()
{
    mAnimSpeed = OneFrame / 2;
    mScale = 400;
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
    mpPSXFrame = mpPSXAnim + (Sint8)frame;
}

/** Read the signed whole-frame index from the high byte of the 8.8 position. */
static inline Sint8 CurrentBitFrame(const CFT4Bit &bit)
{
    return bit.mFrame;
}

/** Add the time-scaled increment to the signed 8.8 frame position. */
static inline Sint16 AdvanceBitFrame(const CFT4Bit &bit)
{
    const Sint32 increment = bit.mAnimSpeed * TimeScale;
    Sint16 frame = bit.mFrame * OneFrame;
    frame |= bit.mFrameFrac;
    return frame + (increment >> FrameFractionBits);
}

/**
 * Advance the animation and point at the new frame without wrapping.
 */
void CFT4Bit::IncFrame()
{
    const Sint16 frame = AdvanceBitFrame(*this);
    const Sint32 nextFrame = frame >> FrameFractionBits;
    mFrame = nextFrame;
    mFrameFrac = frame;
    mpPSXFrame = mpPSXAnim + nextFrame;
}

/**
 * Advance the frame position as IncFrame does, returning to frame 0 once
 * the whole frame reaches mNumFrames, and update the current frame pointer.
 */
void CFT4Bit::IncFrameWithWrap()
{
    const Sint16 frame = AdvanceBitFrame(*this);
    const Sint32 nextFrame = frame >> FrameFractionBits;
    mFrame = nextFrame;
    mFrameFrac = frame;
    // Preserve the fractional byte when the whole frame wraps.
    if (nextFrame >= mNumFrames)
        mFrame = 0;
    const Sint8 index = mFrame;
    mpPSXFrame = mpPSXAnim + index;
}

/**
 * Jump to a random frame of the current animation.
 */
void CFT4Bit::ChooseRandomFrame()
{
    Sint32 frame = Rnd(mNumFrames);
    mFrame = frame;
    SAnimFrame *basePtr = mpPSXAnim;
    mpPSXFrame = basePtr + (Sint8)frame;
}

/**
 * Reduce the scale by mScaleDecay, clamping at zero.  A bit already at
 * zero scale is complete and dies when requested. The sign check uses
 * the 16-bit scale after the subtraction.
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
    if ((mCodeBGR & BitRGBMask) == 0)
    {
        if (die) Die();
        return 1;
    }
    else
    {
        // Unpack just the three colour bytes, leaving the GPU command intact.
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
 * Set a mid-grey POLY_FT4 code and colour word and attach the quad to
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
    mFlags = mFlags | b;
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
 * Build this quad's corners around a centre from two scaled basis vectors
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
    Sint32 l1;
    Sint32 l2;
    CVector b1;
    CVector b2;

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
 * triangle's unit normal at a random distance of 128 to 223, and attach
 * the chunk to ChunkBitList.
 *
 * @param a First triangle corner.
 * @param b Second triangle corner.
 * @param c Third triangle corner.
 */
CChunkBit::CChunkBit(const CSVector &a, const CSVector &b, const CSVector &c)
{
    mType = 6;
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
    mPosD.vx = (norm.vx * mul) >> 12;
    mPosD.vy = (norm.vy * mul) >> 12;
    mPosD.vz = (norm.vz * mul) >> 12;
    AttachTo(&ChunkBitList);
}

/**
 * Unlink the chunk from ChunkBitList.
 */
CChunkBit::~CChunkBit()
{
    DeleteFrom(&ChunkBitList);
}

/** Scale each channel by a 12-bit fraction before packing the GPU colour. */
static inline Uint32 ShadeChunk(Uint8 r, Uint8 g, Uint8 b, Sint32 mul)
{
    return (((b * mul) >> 12) << 16) |
           (((g * mul) >> 12) << 8) |
           ((r * mul) >> 12);
}

/**
 * Set the first corner's colour and give the other three corners randomly
 * darkened copies of it.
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

/** Pack the UV bytes with the optional palette or texture page. */
static inline Uint32 ChunkUV(Uint8 u, Uint8 v, Uint32 page = 0)
{
    return (page << 16) | (v << 8) | u;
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
    mClutV0U0 = ChunkUV(u0, v0, Clut);
    mTPageV1U1 = ChunkUV(u1, v1, TPage);
    mV2U2 = ChunkUV(u2, v2);
}

/**
 * Builds the rotation matrix from mAngles, translates by mPos,
 * and transforms mPosA..mPosD into mWorldPosA..mWorldPosD.
 */
void CChunkBit::CalculateWorldCoords()
{
    MATRIX Transform;
    M3dMaths_RotMatrixYXZ((SVECTOR *)&mAngles, &Transform);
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
 * Allocate glow sections and fringes, set the default centre and fringe
 * primitive codes, and enable every section in the display mask.
 *
 * @param NumPoints  Number of points around half of the glow ring.
 * @param NumFringes  Number of outer fringe rings.
 */
CGlow::CGlow(Uint32 NumPoints, Uint32 NumFringes)
    : CBit()
{
    Sint32 numSections = NumPoints * 2;
    mNumSections = numSections;
    mNumFringes = NumFringes;
    mStepAngle = BitFullTurn / numSections;
    // One SSection ring plus one SFringeQuad ring per fringe.
    mpSections = (SSection *)Mem_New(
        numSections * sizeof(SSection) + numSections * NumFringes * sizeof(SFringeQuad), 0, 1);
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
 * @param Pos  Fixed-point world position of the glow centre.
 * @param InnerRadius  Radius of every inner section.
 * @param FringeRadius  Width of the fringe ring outside the inner sections.
 * @param r0  Red component of the centre colour.
 * @param g0  Green component of the centre colour.
 * @param b0  Blue component of the centre colour.
 * @param r1  Red component of the section colour at the inner ring's edge.
 * @param g1  Green component of the section colour at the inner ring's edge.
 * @param b1  Blue component of the section colour at the inner ring's edge.
 */
CGlow::CGlow(
    const CVector &Pos, Sint32 InnerRadius, Sint32 FringeRadius,
    Uint8 r0, Uint8 g0, Uint8 b0, Uint8 r1, Uint8 g1, Uint8 b1)
    : CBit()
{
    const Sint32 spokes = 8;
    mNumSections = spokes;
    mStepAngle = BitFullTurn / spokes;
    mNumFringes = 1;

    // Each spoke has one section and one fringe quad.
    mpSections = (SSection *)Mem_New(
        spokes * (sizeof(SSection) + sizeof(SFringeQuad)), 0, 1);
    TotalBitUsage += Mem_GetBlockSize(mpSections) + MemAllocationOverhead;
    mpFringes = (SFringeQuad *)(mpSections + mNumSections);
    AttachTo(&GlowList);

    mPos = Pos;

    for (Sint32 i = 0; i < mNumSections; i++)
    {
        mpSections[i].Radius = InnerRadius;
    }

    Uint32 bb = b0 << 16;
    Uint32 gg = (g0 << 8) | BitTranslucentG3;
    Uint32 color = bb | gg;
    mCentreCodeBGR = color | r0;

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
 * Set the centre colour word, with primitive code 0x32.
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
 * Set the colour of every glow section.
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
 * Set the colour of every segment in one fringe ring, with primitive
 * code 0x3A.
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
 * Set the colour of one spoke's section and of that spoke in every fringe
 * ring, with primitive code 0x3A.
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
 * @param Pos  Fixed-point world position of the glow centre.
 * @param InnerRadius  Radius the sections wobble around.
 * @param FringeRadius  Width of the fringe ring outside the inner sections.
 * @param Amp  Wobble amplitude as a fraction of InnerRadius, 256 = 1.0.
 * @param r0  Red component of the centre colour.
 * @param g0  Green component of the centre colour.
 * @param b0  Blue component of the centre colour.
 * @param r1  Red component of the section colour at the inner ring's edge.
 * @param g1  Green component of the section colour at the inner ring's edge.
 * @param b1  Blue component of the section colour at the inner ring's edge.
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
        mT[i] = Rnd(BitFullTurn);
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
    mSemiTransparencyRate = getTPage(0, 1, 0, 0);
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
 * each angle by a random amount centred within SparkTrajectoryCone.
 *
 * @param velocity  Receives the generated spark velocity.
 * @param magnitude  Requested velocity magnitude.
 */
void Bit_CalculateSparkVelocity(CVector &velocity, Sint32 magnitude)
{
    CSVector angles = SparkTrajectory;

    if (SparkTrajectoryCone.vx != 0)
    {
        Sint32 r = Rnd(SparkTrajectoryCone.vx);
        Uint16 cur = angles.vx;
        Sint16 half = SparkTrajectoryCone.vx >> 1;
        angles.vx = cur + (r - half);
    }

    if (SparkTrajectoryCone.vy != 0)
    {
        Sint32 r = Rnd(SparkTrajectoryCone.vy);
        Uint16 cur = angles.vy;
        Sint16 half = SparkTrajectoryCone.vy >> 1;
        angles.vy = cur + (r - half);
    }

    if (SparkTrajectoryCone.vz != 0)
    {
        Sint32 r = Rnd(SparkTrajectoryCone.vz);
        Uint16 cur = angles.vz;
        Sint16 half = SparkTrajectoryCone.vz >> 1;
        angles.vz = cur + (r - half);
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
 * Set the initial colour of subsequently constructed sparks.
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
 * Set the amount subtracted from each colour channel of subsequently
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
 * the current spark size, colours, trajectory, and semi-transparency settings.
 *
 * @param pos  Fixed-point world position of the spark.
 * @param vel  Initial speed magnitude.
 * @param gravity  Vertical acceleration applied each update.
 * @param life  Exclusive upper bound for the randomized lifetime.
 */
CSpark::CSpark(CVector &pos, Sint32 vel, Sint32 gravity, Sint32 life)
{
    Sint32 sizeMode = SparkSize & PixelSizeMask;
    if (sizeMode == SinglePixel)
    {
        code = BitTile1Code;
        tag = (sizeof(TILE_1) / sizeof(Uint32) - 1) << 24;
        mWidthHeight = SinglePixel;
    }
    else
    {
        code = BitTileCode;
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
    mFric.Set(3, 3, 3);
    Sint32 rndResult = Rnd(life);
    mLifetime = rndResult;
    if (SparkSemiTrans)
    {
        code |= BitSemiTransparentFlag;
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
 * when set), age it, and subtract its fade colour.
 */
void CSpark::Move()
{
    Sint32 x = mPos.vx + mVel.vx;
    Sint32 y = mPos.vy + mVel.vy;
    Sint32 z = mPos.vz + mVel.vz;
    Sint32 floor = mFloorY;
    if (floor != 0 && floor < y)
    {
        mPos.vy = floor;
    }
    else
    {
        mPos.vx = x;
        mPos.vy = y;
        mPos.vz = z;
        x = mVel.vx + mAcc.vx;
        y = mVel.vy + mAcc.vy;
        z = mVel.vz + mAcc.vz;
        x -= x >> 3;
        y -= y >> 3;
        z -= z >> 3;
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
    enum { HoldLastFrame = -2 };

    IncFrame();
    if (mDie)
    {
        if (CurrentBitFrame(*this) >= mDieFrame)
            Die();
    }
    else if (CurrentBitFrame(*this) >= mNumFrames)
    {
        if (mDieFrame == HoldLastFrame)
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
 * Advance fragment physics, damp velocity, update animation frame, and expire by lifetime.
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

    const Sint8 frame = ++mFrame;
    if (frame >= mNumFrames)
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
    mPoints = (CVector *)Mem_New(mNumPoints * sizeof(CVector), 0, 1);
    TotalBitUsage += Mem_GetBlockSize(mPoints) + MemAllocationOverhead;

    for (Sint32 i = 0; i < mNumPoints; i++)
    {
        mPoints[i] = pos;
    }

    mBits = (CRibbonBit **)Mem_New(numbits * sizeof(CRibbonBit *), 0, 1);
    TotalBitUsage += Mem_GetBlockSize(mBits) + MemAllocationOverhead;

    for (Sint32 i = mNumBits - 1; i >= 0; i--)
    {
        Uint16 childScale = scale;
        mBits[i] = new CRibbonBit();
        mBits[i]->mProtected = 1;
        mBits[i]->SetAnim(pMiddleAnimName);
        mBits[i]->SetScale(childScale);
        if (semitrans != 0)
        {
            mBits[i]->SetSemiTransparent();
        }
    }
    mBits[0]->mBitFlags |= CLinked2EndedBit::StartRibbonLoop;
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
    Sint32 i = 0;
    Sint32 count = mNumBits;
    if (count > 0)
    {
        do
        {
            mBits[i]->SetTint(r, g, b);
            count = mNumBits;
            i++;
        } while (i < count);
    }
}

/**
 * Apply a scale to every ribbon segment.
 *
 * @param Scale  Scale assigned to each child ribbon bit.
 */
void CRibbon::SetScale(Sint32 Scale)
{
    Sint32 i = 0;
    Sint32 count = mNumBits;
    if (count > 0)
    {
        do
        {
            mBits[i]->SetScale(Scale);
            count = mNumBits;
            i++;
        } while (i < count);
    }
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
 * segment.  The segment tints ramp linearly from the given colour at the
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
              "Ribbon", 400, 1)
{
    Sint32 count = mNumBits;
    Sint32 decr = r / count;
    Sint32 decg = g / count;
    Sint32 decb = b / count;

    for (Sint32 i = 0; i < count; ++i)
    {
        Sint32 next = i + 1;
        Sint32 k = count - next;
        mBits[i]->SetTint(r - k * decr, g - k * decg, b - k * decb);
        mBits[i]->SetTransDecay(8);
        count = mNumBits;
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
    Sint32 active = mFadeAway;
    Sint32 die = 1;
    if (active != 0)
    {
        Sint32 count = mNumBits;
        for (Sint32 i = 0; i < count; i++)
        {
            CRibbonBit *child = mBits[i];
            Sint32 result = child->Fade(0);
            if (result == 0)
            {
                die = 0;
            }
            count = mNumBits;
        }
        if (die != 0)
        {
            Die();
        }
    }
}

/**
 * Attach a glass fragment to GlassList with its three corners scattered
 * randomly around Pos, its colour at a quarter of the given intensity, and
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

    Sint32 rnd = Rnd(u);
    mPosA.vx = Pos.vx + (rnd - dx) * ONE;
    rnd = Rnd(v);
    mPosA.vy = Pos.vy + (rnd - dy) * ONE;
    rnd = Rnd(w);
    mPosA.vz = Pos.vz + (rnd - dz) * ONE;

    rnd = Rnd(u);
    mPosB.vx = Pos.vx + (rnd - dx) * ONE;
    rnd = Rnd(v);
    mPosB.vy = Pos.vy + (rnd - dy) * ONE;
    rnd = Rnd(w);
    mPosB.vz = Pos.vz + (rnd - dz) * ONE;

    rnd = Rnd(u);
    mPosC.vx = Pos.vx + (rnd - dx) * ONE;
    rnd = Rnd(v);
    mPosC.vy = Pos.vy + (rnd - dy) * ONE;
    rnd = Rnd(w);
    mPosC.vz = Pos.vz + (rnd - dz) * ONE;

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
 * Steps glass fragment position/velocity, handles ground bounce and fade lifecycle.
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

    vy += 10000;
    if (mGroundY < mPosA.vy)
    {
        if (mAge < 2)
        {
            mPosA.vy = mGroundY - Rnd(50) * ONE;
            mPosB.vy = mGroundY - Rnd(50) * ONE;
            vy = -vy;
            vy = vy >> 2;
            mPosC.vy = mGroundY - Rnd(50) * ONE;
            mAge = mAge + 1;
        }
        else
        {
            vy = 0;
        }
        vx = vx >> 1;
        vz = vz >> 1;
    }
    mVel.vx = vx;
    mVel.vy = vy;
    mVel.vz = vz;

    if ((mAge < 2) && (Rnd(5) == 0))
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
    return;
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

/** Return the polygon cursor in bytes for packet capacity checks. */
static inline Uint8 *PolyBytes()
{
    return (Uint8 *)pPoly;
}

/** Commit or rewind the polygon cursor at a whole-packet boundary. */
template<class Packet>
static inline void SetPrimitiveCursor(Packet *next)
{
    pPoly = (Uint32 *)next;
}

/** View uninitialized packet storage at the current cursor or after a preceding packet. */
template<class Packet>
static inline Packet *NextBitPrimitive(void *cursor = pPoly)
{
    return (Packet *)cursor;
}

/** Each display list uses one effect type, linked through CBit. */
template<class Effect>
static inline Effect *NextBitInList(const Effect *bit)
{
    return (Effect *)bit->mNext;
}

/** Display lists reuse the scratchpad for their working buffers. */
template<class Entry>
static inline Entry *BitScratch(Uint32 wordOffset = 0)
{
    return (Entry *)getScratchAddr(wordOffset);
}

/** Start a primitive with its GPU payload length in words. */
template<class Packet>
static inline void BeginBitPrimitive(Packet *packet)
{
    new (packet) Packet;
    packet->tag = (sizeof(Packet) / sizeof(Uint32) - 1) << 24;
}

/** Write the first vertex's RGB and command as a single GPU colour word. */
template<class Packet>
static inline void WriteBitColor(Packet *packet, Uint32 color)
{
    memcpy(&packet->r0, &color, sizeof(P_CODE));
}

/** Set both colours along the inner edge of a glow quad. */
static inline void WriteInnerGlowEdge(POLY_G4 *poly, Uint32 color)
{
    memcpy(&poly->r2, &color, sizeof(P_CODE));
    memcpy(&poly->r3, &poly->r2, sizeof(P_CODE));
}

/** Fade RGB without disturbing the command or padding byte. */
static inline void FadeGlowColor(Uint8 &red, Uint8 &green, Uint8 &blue, Sint32 fade)
{
    red = red * fade >> 8;
    green = green * fade >> 8;
    blue = blue * fade >> 8;
}

/** The starting colour follows the start position and includes the line command. */
static inline Uint32 ReadStartColor(const CGPolyLine *line)
{
    Uint32 color;
    memcpy(&color, &line->mStartR, sizeof(color));
    return color;
}

/** Keep the command byte when an endpoint becomes the next segment's start. */
static inline Uint32 ReadSegmentColor(const SLineSeg *segment)
{
    Uint32 color;
    memcpy(&color, &segment->r, sizeof(color));
    return color;
}

/** Single-pixel and variable-size tiles share the same tag and colour fields. */
template<class Tile>
static inline void SetPixelHeader(Tile *tile, const CPixel *pixel)
{
    new (tile) Tile;
    tile->tag = pixel->tag;
    memcpy(&tile->r0, &pixel->r0, sizeof(P_CODE));
}

/** Copy the saved texture-page command into a new packet. */
static inline void SetBitTexturePage(DR_TPAGE *packet)
{
    Uint32 a = StoredTPagePrim.tag;
    Uint32 b = StoredTPagePrim.code[0];
    new (packet) DR_TPAGE;
    packet->tag = a;
    packet->code[0] = b;
}

/** Keep both endpoints in packed XY format for flat and Gouraud lines. */
template<class Line>
static inline void WriteLinePositions(Line *line, const Uint32 &a, const Uint32 &b)
{
    memcpy(&line->x0, &a, sizeof(a));
    memcpy(&line->x1, &b, sizeof(b));
}

/** Set the packet length and copy the bit's packed RGB and GPU command. */
template<class Bit>
static inline void SetQuadHeader(POLY_FT4 *packet, const Bit *bit)
{
    packet->tag = (sizeof(POLY_FT4) / sizeof(Uint32) - 1) << 24;
    WriteBitColor(packet, bit->mCodeBGR);
}

/** Fill the three projected vertices of a chunk face. */
static inline void WriteChunkPositions(POLY_FT3 *packet, const Uint32 &a,
                                       const Uint32 &b, const Uint32 &c)
{
    memcpy(&packet->x0, &a, sizeof(a));
    memcpy(&packet->x1, &b, sizeof(b));
    memcpy(&packet->x2, &c, sizeof(c));
}

/** The four chunk faces share a palette, texture page and three UV pairs. */
static inline void SetChunkTexture(POLY_FT3 *packet, const CChunkBit *chunk)
{
    memcpy(&packet->u0, &chunk->mClutV0U0, sizeof(chunk->mClutV0U0));
    memcpy(&packet->u1, &chunk->mTPageV1U1, sizeof(chunk->mTPageV1U1));
    memcpy(&packet->u2, &chunk->mV2U2, sizeof(chunk->mV2U2));
}

/** Pull the right and bottom texture edges in by one texel. */
static inline void InsetQuadUV(POLY_FT4 *packet)
{
    packet->u1--;
    packet->v2--;
    packet->u3--;
    packet->v3--;
}

/** Prepend one visible face to its depth bucket and advance the packet cursor. */
static inline void SubmitChunkFace(
    Uint32 *bucket, POLY_FT3 *&packet, const CChunkBit *chunk, const Uint32 &bgr,
    const Uint32 &a, const Uint32 &b, const Uint32 &c)
{
    const Uint32 texturedTriangle = BitFT3Code << 24;
    BeginBitPrimitive(packet);
    WriteBitColor(packet, bgr | texturedTriangle);
    SetChunkTexture(packet, chunk);
    WriteChunkPositions(packet, a, b, c);

    // BeginBitPrimitive cleared the address bits, leaving only the packet length.
    packet->tag = getaddr(bucket) | packet->tag;
    setaddr(bucket, packet);
    ++packet;
}

/** One vertical pixel in a packed GPU position. Use unsigned arithmetic for negative offsets. */
static const Uint32 PackedYUnit = 1 << 16;

/** Projected scale uses 7 fractional bits. Post-scale and rotation use 12. */
enum {
    FlatScaleShift = 7,
    FlatScaleOne = 1 << FlatScaleShift
};

/**
 * Add both projected offsets to the packed screen origin. Each product
 * carries seven bits from scale and twelve from the rotation table.
 */
static inline Uint32 FlatBitCorner(Uint32 origin, Uint32 projectedX, Uint32 projectedY)
{
    const Uint32 divisor = FlatScaleOne * ONE;
    return origin + projectedX / divisor + (projectedY / divisor) * PackedYUnit;
}

/** Read the signed X coordinate from the low half of a projected position. */
static inline Sint16 ScreenX(Sint32 xy)
{
    return xy;
}

/**
 * Draw every special display, then project the glow, line, flat, glass,
 * quad, chunk, pixel and linked two-ended bits and add their primitives to
 * the viewport ordering table, stopping when the primitive buffer is full.
 */
void Bit_Display(void)
{
    // The SDK packs the semi-transparency mode into texture-page bits 5 and 6.
    enum { BlendMask = getTPage(0, 3, 0, 0) };
    const Uint8 semiTransparentTriangle = BitF3Code | BitSemiTransparentFlag;
    // Glow vertices can extend 100 pixels beyond each edge of the display.
    enum {
        GlowMargin = 100,
        GlowRight = DbScreenWidth + GlowMargin,
        GlowBottom = DbScreenHeight + GlowMargin,
        GlowFadeDepth = 700,
        GlowMaxDepth = 20000,
        GlowProjection = 400
    };
    // The GTE saturates projected coordinates to signed 11-bit values.
    enum { GteScreenMin = -1024, GteScreenMax = 1023 };
    enum { GlowHorizontalScale = 400, GlowScaleOne = 256 };
    enum { FlipHorizontal = 1, AllowLargeScale = 8 };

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
    gte_ZeroTransVector();

    camera_pos.vx = MikeCamera[Camera_CurrentMikeCamera].Position.vx;
    camera_pos.vy = MikeCamera[Camera_CurrentMikeCamera].Position.vy;
    camera_pos.vz = MikeCamera[Camera_CurrentMikeCamera].Position.vz;
    GTEZedLimit = pCurrentViewport->Zoom >> 1;

    for (pSpecial = SpecialDisplayList;
         pSpecial != 0;
         pSpecial = NextBitInList(pSpecial))
    {
        pSpecial->Display();
    }

    for (pGlow = GlowList;
         pGlow != 0;
         pGlow = NextBitInList(pGlow))
    {
        Uint32 y0x0;
        VECTOR RotCoords;
        CVector Centre = (pGlow->mPos >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Centre);
        gte_rtps();

        DR_TPAGE *ptpage = NextBitPrimitive<DR_TPAGE>();
        Uint8 *newppoly = PolyBytes() + sizeof(*ptpage);
        if (PolyBufferEnd < newppoly)
            return;
        SetPrimitiveCursor(newppoly);
        SetBitTexturePage(ptpage);

        Sint32 n = pGlow->mNumSections;
        Sint32 Step = pGlow->mStepAngle;
        Sint32 Ang = pGlow->mAngle;
        SSection *pSection = pGlow->mpSections;
        Sint16 CentreX;
        Sint16 CentreY;
        gte_stlvnl(&RotCoords);
        // Zero depth passes this test. The PS1 returns a quotient on division
        // by zero, although the same operation is undefined in portable C++.
        if (RotCoords.vz < 0 || RotCoords.vz > GlowMaxDepth)
            continue;

        Sint32 RGBFade = 0;
        if (RotCoords.vz < GlowFadeDepth)
            RGBFade = (RotCoords.vz * UCHAR_MAX) / GlowFadeDepth + 1;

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

        Uint32 *OTPos = &pDoubleBuffer->ViewportOT[Db_DepthIndex(RotCoords.vz)];
        // Each radial buffer holds the inner vertex and one vertex per fringe.
        DVECTOR *pBufA = BitScratch<DVECTOR>();
        DVECTOR *pBufB = BitScratch<DVECTOR>(1) + pGlow->mNumFringes;
        // The last section provides the starting edge for section zero.
        const Sint32 startRadius =
            pSection[n - 1].Radius * GlowProjection / RotCoords.vz;
        Sint32 RadA;
        Sint32 MSin = SinCosTable[Ang & SinCosAngleMask].Sin * GlowHorizontalScale / GlowScaleOne;
        Sint32 MCos = SinCosTable[Ang & SinCosAngleMask].Cos;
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
            MSin = SinCosTable[Ang & SinCosAngleMask].Sin * GlowHorizontalScale / GlowScaleOne;
            MCos = SinCosTable[Ang & SinCosAngleMask].Cos;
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

            Uint32 b = pGlow->mSkipTriangles;
            if (!b)
            {
                if (DoDisplay)
                {
                    POLY_G3 *aGou = NextBitPrimitive<POLY_G3>();
                    Uint8 *newppoly = PolyBytes() + sizeof(*aGou);
                    if (PolyBufferEnd < newppoly)
                        return;
                    SetPrimitiveCursor(newppoly);
                    BeginBitPrimitive(aGou);
                    WriteBitColor(aGou, pGlow->mCentreCodeBGR);
                    memcpy(&aGou->r1, &pSection->PadBGR, sizeof(P_CODE));
                    memcpy(&aGou->r2, &pSection->PadBGR, sizeof(P_CODE));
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
                    POLY_G4 *aGou = NextBitPrimitive<POLY_G4>();
                    Uint8 *newppoly = PolyBytes() + sizeof(*aGou);
                    if (PolyBufferEnd < newppoly)
                        return;
                    SetPrimitiveCursor(newppoly);
                    BeginBitPrimitive(aGou);
                    // Both vertices on each edge share the complete colour word.
                    Uint32 CodeBGR = pFringe->CodeBGR;
                    WriteBitColor(aGou, CodeBGR);
                    memcpy(&aGou->r1, &aGou->r0, sizeof(P_CODE));
                    if (f != 0)
                    {
                        Uint32 PadBGR = (pFringe - n)->CodeBGR;
                        WriteInnerGlowEdge(aGou, PadBGR);
                    }
                    else
                    {
                        memcpy(&aGou->r2, &pSection->PadBGR, sizeof(P_CODE));
                        memcpy(&aGou->r3, &pSection->PadBGR, sizeof(P_CODE));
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

            DVECTOR *tempBuf = pBufA;
            pBufA = pBufB;
            pBufB = tempBuf;
            Ang += Step;
            ++pSection;
        }

        addPrim(OTPos, ptpage);
    }

    SClipLineBuf *clip_buffer = BitScratch<SClipLineBuf>();
    for (pGPolyLine = GPolyLineList;
         pGPolyLine != 0;
         pGPolyLine = NextBitInList(pGPolyLine))
    {
        Uint32 LastBGR;
        SLineSeg *pSeg;

        LastBGR = ReadStartColor(pGPolyLine);
        clip_buffer->Input[0].vx = pGPolyLine->mStart.vx;
        clip_buffer->Input[0].vy = pGPolyLine->mStart.vy;
        clip_buffer->Input[0].vz = pGPolyLine->mStart.vz;
        pSeg = pGPolyLine->mSegs;

        for (Sint32 i = 0; i < pGPolyLine->mNumSegs; ++pSeg, ++i)
        {
            Uint32 NewBGR = ReadSegmentColor(pSeg);
            clip_buffer->Input[1].vx = pSeg->End.vx;
            clip_buffer->Input[1].vy = pSeg->End.vy;
            clip_buffer->Input[1].vz = pSeg->End.vz;
            Sint32 sort = M3dAsm_ClipLine(clip_buffer);
            if (sort >= 0)
            {
                DR_TPAGE *ptpage = NextBitPrimitive<DR_TPAGE>();
                Uint8 *newppoly = PolyBytes() + sizeof(*ptpage);
                LINE_G2 *aline = NextBitPrimitive<LINE_G2>(newppoly);
                newppoly += sizeof(*aline);
                if (PolyBufferEnd < newppoly)
                    return;
                SetPrimitiveCursor(newppoly);

                BeginBitPrimitive(aline);
                WriteBitColor(aline, LastBGR);
                memcpy(&aline->r1, &NewBGR, sizeof(P_CODE));

                Uint32 *otpos;
                if (pGPolyLine->mForcedPriority != 0)
                    otpos = pDoubleBuffer->ViewportOT +
                            pGPolyLine->mForcedPriority;
                else
                    otpos = pDoubleBuffer->ViewportOT + sort;
                WriteLinePositions(aline, clip_buffer->Output[0], clip_buffer->Output[1]);
                addPrim(otpos, aline);

                if (LastBGR & BitSemiTransparent)
                {
                    SetBitTexturePage(ptpage);
                    addPrim(otpos, ptpage);
                }
            }
            LastBGR = NewBGR;
            clip_buffer->Input[0].vx = clip_buffer->Input[1].vx;
            clip_buffer->Input[0].vy = clip_buffer->Input[1].vy;
            clip_buffer->Input[0].vz = clip_buffer->Input[1].vz;
        }
    }

    for (pPolyLine = PolyLineList;
         pPolyLine != 0;
         pPolyLine = NextBitInList(pPolyLine))
    {
        clip_buffer->Input[0].vx = pPolyLine->mStart.vx;
        clip_buffer->Input[0].vy = pPolyLine->mStart.vy;
        clip_buffer->Input[0].vz = pPolyLine->mStart.vz;
        SLineSeg *pSeg = pPolyLine->mSegs;

        for (Sint32 i = 0; i < pPolyLine->mNumSegs; ++pSeg, ++i)
        {
            Uint32 CodeBGR = ReadSegmentColor(pSeg);
            clip_buffer->Input[1].vx = pSeg->End.vx;
            clip_buffer->Input[1].vy = pSeg->End.vy;
            clip_buffer->Input[1].vz = pSeg->End.vz;
            Sint32 sort = M3dAsm_ClipLine(clip_buffer);
            if (sort >= 0)
            {
                DR_TPAGE *ptpage = NextBitPrimitive<DR_TPAGE>();
                Uint8 *newppoly = PolyBytes() + sizeof(*ptpage);
                LINE_F2 *aline = NextBitPrimitive<LINE_F2>(newppoly);
                newppoly += sizeof(*aline);
                if (PolyBufferEnd < newppoly)
                    return;
                SetPrimitiveCursor(newppoly);

                BeginBitPrimitive(aline);
                WriteBitColor(aline, CodeBGR);

                Uint32 *otpos;
                if (pPolyLine->mForcedPriority != 0)
                    otpos = pDoubleBuffer->ViewportOT + pPolyLine->mForcedPriority;
                else
                    otpos = pDoubleBuffer->ViewportOT + sort;
                WriteLinePositions(aline, clip_buffer->Output[0], clip_buffer->Output[1]);
                addPrim(otpos, aline);

                if (CodeBGR & BitSemiTransparent)
                {
                    SetBitTexturePage(ptpage);
                    addPrim(otpos, ptpage);
                }
            }
            clip_buffer->Input[0].vx = clip_buffer->Input[1].vx;
            clip_buffer->Input[0].vy = clip_buffer->Input[1].vy;
            clip_buffer->Input[0].vz = clip_buffer->Input[1].vz;
        }
    }

    for (pFlatBit = FlatBitList;
         pFlatBit != 0;
         pFlatBit = NextBitInList(pFlatBit))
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

        Temp.vx = (pFlatBit->mPos.vx >> PositionFractionBits) - camera_pos.vx;
        Temp.vy = (pFlatBit->mPos.vy >> PositionFractionBits) - camera_pos.vy;
        Temp.vz = (pFlatBit->mPos.vz >> PositionFractionBits) - camera_pos.vz;
        gte_ldlv0(&Temp);
        gte_rtps();

        apoly = NextBitPrimitive<POLY_FT4>();
        ptr = pPoly;
        newppoly = PolyBytes() + sizeof(*apoly);
        if (PolyBufferEnd < newppoly)
            return;
        new (apoly) POLY_FT4;

        SetPrimitiveCursor(newppoly);
        SetQuadHeader(apoly, pFlatBit);
        gte_stlvnl2(&zed);
        if (zed < GTEZedLimit || zed > pCurrentViewport->Yon)
        {
            SetPrimitiveCursor(apoly);
            continue;
        }

        // Keep seven fractional bits in the projected scale.
        Scale = pFlatBit->mScale;
        Scale = Scale * FlatScaleOne / zed;
        if (Scale > 4 * FlatScaleOne && !(pFlatBit->mBitFlags & AllowLargeScale))
        {
            SetPrimitiveCursor(apoly);
            continue;
        }

        gte_stsxy(&y0x0);
        stored = pFlatBit->mpPSXFrame->pTexture;
        Uint32 textureUV0;
        ReadQuadTextureWords(stored, textureUV0, foo2, foo3);
        foo4 = ReadLastTextureUV(stored);

        // A zero CLUT keeps the palette supplied by the texture.
        if (const Uint32 clut = pFlatBit->mCLUT)
        {
            foo1 = (textureUV0 & USHRT_MAX) | (clut << 16);
            memcpy(&apoly->u0, &foo1, sizeof(foo1));
        }
        else
        {
            foo1 = textureUV0;
            memcpy(&apoly->u0, &foo1, sizeof(foo1));
        }

        // Clear only the blend bits. The original inserts the full rate byte.
        foo2 = (foo2 & ~(BlendMask << 16)) |
               (pFlatBit->mSemiTransparencyRate << 16);
        memcpy(&apoly->u1, &foo2, sizeof(foo2));
        WriteBottomUV(apoly, foo3, foo4);

        Angle = pFlatBit->mAngle;
        if (Scale >= 2 * FlatScaleOne || Angle != 0)
            InsetQuadUV(apoly);

        // Skip the packet header. Each packed XY is followed by a UV word.
        ptr += sizeof(P_TAG) / sizeof(*ptr);
        Flipped = pFlatBit->mBitFlags & FlipHorizontal;
        const SAnimFrame &frame = *pFlatBit->mpPSXFrame;
        OffX = frame.OffX;
        OffY = frame.OffY;
        Width = frame.Width;
        Height = frame.Height;

        // Both paths calculate the post-scales, but only the rotated quad uses them.
        x_post_scale = pFlatBit->mPostScale & USHRT_MAX;
        y_post_scale = pFlatBit->mPostScale >> 16;
        const Uint32 projectedScaleX = Scale * x_post_scale;
        const Uint32 projectedScaleY = Scale * y_post_scale;

        // The flip flag is tested here to no effect: the scaled values above are
        // already taken, and the corner order below does the mirroring. The guarded
        // statement is inferred; the demo keeps no code for it.
        if (Flipped)
            x_post_scale = -x_post_scale;
        if (Angle == 0)
        {
            // Keep the signed 16-bit X displacement. Y wraps in the high halfword.
            Sint16 X1 = Scale * OffX / FlatScaleOne;
            Sint32 Y1 = (Scale * OffY / FlatScaleOne) * PackedYUnit;
            // Add the packed offset as one word, including any carry out of X.
            y0x0 += Y1 + X1;
            Width = Scale * Width / FlatScaleOne;
            Height = (Scale * Height / FlatScaleOne) * PackedYUnit;
            // Width is measured in pixels. Height occupies the upper halfword.
            if (Width < 5)
                Width = 2;
            if (Height < 5 * PackedYUnit)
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
            Sint32 sin = SinCosTable[Angle & SinCosAngleMask].Sin;
            Sint32 cos = SinCosTable[Angle & SinCosAngleMask].Cos;
            Sint32 xsin = OffX * sin;
            Sint32 ysin = OffY * sin;
            Sint32 xcos = OffX * cos;
            Sint32 ycos = OffY * cos;
            // The unsigned frame bytes promote to int before multiplying by sin or cos.
            Sint32 xwsin = xsin + frame.Width * sin;
            Sint32 yhsin = ysin + frame.Height * sin;
            Sint32 xwcos = xcos + frame.Width * cos;
            Sint32 yhcos = ycos + frame.Height * cos;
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
            addPrim(&pDoubleBuffer->ViewportOT[Db_DepthIndex(zed, pFlatBit->mFrigDeltaZ)],
                    apoly);
        }
    }

    for (pGlass = GlassList;
         pGlass != 0;
         pGlass = NextBitInList(pGlass))
    {
        SVECTOR STemp;
        long zed;
        POLY_F3 *aGou;
        DR_TPAGE *ptpage;
        Uint8 *newppoly;

        STemp.vx = (pGlass->mPosA.vx >> PositionFractionBits) - camera_pos.vx;
        STemp.vy = (pGlass->mPosA.vy >> PositionFractionBits) - camera_pos.vy;
        STemp.vz = (pGlass->mPosA.vz >> PositionFractionBits) - camera_pos.vz;
        gte_ldv0(&STemp);

        STemp.vx = (pGlass->mPosB.vx >> PositionFractionBits) - camera_pos.vx;
        STemp.vy = (pGlass->mPosB.vy >> PositionFractionBits) - camera_pos.vy;
        STemp.vz = (pGlass->mPosB.vz >> PositionFractionBits) - camera_pos.vz;
        gte_ldv1(&STemp);

        STemp.vx = (pGlass->mPosC.vx >> PositionFractionBits) - camera_pos.vx;
        STemp.vy = (pGlass->mPosC.vy >> PositionFractionBits) - camera_pos.vy;
        STemp.vz = (pGlass->mPosC.vz >> PositionFractionBits) - camera_pos.vz;
        gte_ldv2(&STemp);
        gte_rtpt();

        aGou = NextBitPrimitive<POLY_F3>();
        newppoly = PolyBytes() + sizeof(*aGou);
        ptpage = NextBitPrimitive<DR_TPAGE>(newppoly);
        newppoly += sizeof(*ptpage);
        if (PolyBufferEnd < newppoly)
            return;
        SetPrimitiveCursor(newppoly);

        BeginBitPrimitive(aGou);
        aGou->code = semiTransparentTriangle;
        aGou->r0 = pGlass->mR;
        aGou->g0 = pGlass->mG;
        aGou->b0 = pGlass->mB;
        SetBitTexturePage(ptpage);
        gte_stsxy3(&aGou->x0, &aGou->x1, &aGou->x2);
        gte_stlvnl2(&zed);

        Uint32 *OTPos = &pDoubleBuffer->ViewportOT[Db_DepthIndex(zed)];
        addPrim(OTPos, aGou);
        addPrim(OTPos, ptpage);
    }

    for (pGLine = GLineList;
         pGLine != 0;
         pGLine = NextBitInList(pGLine))
    {
        Uint32 y0x01;
        Uint32 y0x02;
        long zed;
        long zed2;

        Temp = (pGLine->mStart >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        gte_stlvnl2(&zed);

        if (zed >= pCurrentViewport->Hither && zed <= pCurrentViewport->Yon)
        {
            gte_stsxy(&y0x01);
            Temp = (pGLine->mEnd >> PositionFractionBits) - camera_pos;
            gte_ldlv0(&Temp);
            gte_rtps();
            gte_stlvnl2(&zed2);

            if (zed2 >= pCurrentViewport->Hither &&
                zed2 <= pCurrentViewport->Yon)
            {
                gte_stsxy(&y0x02);
                LINE_G2 *aline = NextBitPrimitive<LINE_G2>();
                Uint8 *newppoly = PolyBytes() + sizeof(*aline);
                if (PolyBufferEnd < newppoly)
                    return;
                SetPrimitiveCursor(newppoly);

                BeginBitPrimitive(aline);
                WriteBitColor(aline, pGLine->mCodeBGR0);
                memcpy(&aline->r1, &pGLine->mPadBGR1, sizeof(P_CODE));
                WriteLinePositions(aline, y0x01, y0x02);
                if (zed2 < zed)
                    zed = zed2;
                addPrim(&pDoubleBuffer->ViewportOT[Db_DepthIndex(zed)], aline);
            }
        }
    }

    for (pQuad = QuadBitList;
         pQuad != 0;
         pQuad = NextBitInList(pQuad))
    {
        long ZedB;
        long ZedC;
        long ZedD;
        long MaxZed;
        const Texture *stored;
        POLY_FT4 *apoly;
        Uint8 *newppoly;

        if (pQuad->mpTexture == 0)
            continue;

        Temp = (pQuad->mPos >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        stored = pQuad->mpTexture;
        apoly = NextBitPrimitive<POLY_FT4>();
        newppoly = PolyBytes() + sizeof(*apoly);
        if (PolyBufferEnd < newppoly)
            return;
        new (apoly) POLY_FT4;
        SetPrimitiveCursor(newppoly);
        gte_stlvnl2(&MaxZed);
        if (MaxZed < pCurrentViewport->Hither || MaxZed > pCurrentViewport->Yon)
        {
            SetPrimitiveCursor(apoly);
            continue;
        }
        gte_stsxy(&apoly->x0);

        Temp = (pQuad->mPosB >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        gte_stlvnl2(&ZedB);
        if (ZedB < pCurrentViewport->Hither || ZedB > pCurrentViewport->Yon)
        {
            SetPrimitiveCursor(apoly);
            continue;
        }
        gte_stsxy(&apoly->x1);

        Temp = (pQuad->mPosC >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        SetQuadHeader(apoly, pQuad);
        if (ZedB > MaxZed)
            MaxZed = ZedB;

        gte_stlvnl2(&ZedC);
        if (ZedC < pCurrentViewport->Hither || ZedC > pCurrentViewport->Yon)
        {
            SetPrimitiveCursor(apoly);
            continue;
        }
        gte_stsxy(&apoly->x2);

        Temp = (pQuad->mPosD >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        SetQuadTexture(apoly, stored);
        if (pQuad->mFlags & 4)
        {
            apoly->tpage = (apoly->tpage & ~BlendMask) | getTPage(0, 2, 0, 0);
        }
        if (ZedC > MaxZed)
            MaxZed = ZedC;

        gte_stlvnl2(&ZedD);
        if (ZedD < pCurrentViewport->Hither || ZedD > pCurrentViewport->Yon)
        {
            SetPrimitiveCursor(apoly);
            continue;
        }
        gte_stsxy(&apoly->x3);

        if (MaxZed < ZedD)
            MaxZed = ZedD;
        addPrim(&pDoubleBuffer->ViewportOT[Db_DepthIndex(MaxZed, pQuad->mFrigDeltaZ)],
                apoly);
    }

    for (p_chunk = ChunkBitList;
         p_chunk != 0;
         p_chunk = NextBitInList(p_chunk))
    {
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
        newppoly = PolyBytes() + 2 * sizeof(DR_TWIN) + 4 * sizeof(POLY_FT3);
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

        pOTPos = &pDoubleBuffer->ViewportOT[Db_DepthIndex(MaxZed)];

        if (p_chunk->mTexWin != 0)
        {
            pWinOff = NextBitPrimitive<DR_TWIN>();
            pWinOn = pWinOff + 1;
            new (pWinOff) DR_TWIN;
            new (pWinOn) DR_TWIN;
            SetPrimitiveCursor(pWinOn + 1);

            RECT win;
            win.x = win.y = win.w = win.h = 0;
            // Reset the window after drawing. The ordering table is built in reverse.
            setTexWindow(pWinOff, &win);
            setTexWindow(pWinOn, &win);
            pWinOn->code[0] = p_chunk->mTexWin;

            if (p_chunk->mTexWin != 0)
            {
                addPrim(pOTPos, pWinOff);
            }
        }

        aft3poly = NextBitPrimitive<POLY_FT3>();
        gte_ldsxy3(y0x0A, y0x0B, y0x0C);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            SubmitChunkFace(pOTPos, aft3poly, p_chunk, p_chunk->mB0G0R0,
                            y0x0A, y0x0B, y0x0C);
        }

        gte_ldsxy3(y0x0A, y0x0D, y0x0B);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            SubmitChunkFace(pOTPos, aft3poly, p_chunk, p_chunk->mB1G1R1,
                            y0x0A, y0x0D, y0x0B);
        }

        gte_ldsxy3(y0x0B, y0x0D, y0x0C);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            SubmitChunkFace(pOTPos, aft3poly, p_chunk, p_chunk->mB2G2R2,
                            y0x0B, y0x0D, y0x0C);
        }

        gte_ldsxy3(y0x0C, y0x0D, y0x0A);
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
        {
            SubmitChunkFace(pOTPos, aft3poly, p_chunk, p_chunk->mB3G3R3,
                            y0x0C, y0x0D, y0x0A);
        }
        SetPrimitiveCursor(aft3poly);

        if (p_chunk->mTexWin != 0)
        {
            addPrim(pOTPos, pWinOn);
        }
    }

    for (pPixel = PixelList;
         pPixel != 0;
         pPixel = NextBitInList(pPixel))
    {
        Temp = (pPixel->mPos >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();
        long zed;

        if ((pPixel->mWidthHeight & PixelSizeMask) == SinglePixel)
        {
            TILE_1 *atile = NextBitPrimitive<TILE_1>();
            Uint8 *newppoly = PolyBytes() + sizeof(*atile);
            if (PolyBufferEnd < newppoly)
                return;
            SetPrimitiveCursor(newppoly);
            SetPixelHeader(atile, pPixel);

            gte_stlvnl2(&zed);
            if (zed < pCurrentViewport->Hither ||
                zed > pCurrentViewport->Yon)
            {
                SetPrimitiveCursor(atile);
                continue;
            }
            gte_stsxy(&atile->x0);
            addPrim(&pDoubleBuffer->ViewportOT[Db_DepthIndex(zed, pPixel->mFrigDeltaZ)],
                    atile);
        }
        else
        {
            TILE *atile = NextBitPrimitive<TILE>();
            Uint8 *newppoly = PolyBytes() + sizeof(*atile);
            if (PolyBufferEnd < newppoly)
                return;
            SetPrimitiveCursor(newppoly);
            SetPixelHeader(atile, pPixel);
            memcpy(&atile->w, &pPixel->mWidthHeight, sizeof(pPixel->mWidthHeight));

            gte_stlvnl2(&zed);
            if (zed < pCurrentViewport->Hither ||
                zed > pCurrentViewport->Yon)
            {
                SetPrimitiveCursor(atile);
                continue;
            }
            gte_stsxy(&atile->x0);
            addPrim(&pDoubleBuffer->ViewportOT[Db_DepthIndex(zed, pPixel->mFrigDeltaZ)],
                    atile);
        }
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
    Sint32 Broken = 0;
    CLinked2EndedBit *pLinked2EndedBit;
    for (pLinked2EndedBit = Linked2EndedBitList;
         pLinked2EndedBit != 0;
         pLinked2EndedBit = NextBitInList(pLinked2EndedBit))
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
            ((pLinked2EndedBit->mBitFlags & CLinked2EndedBit::StartRibbonLoop) != 0) || Broken;

        if (NeedToTransformA)
        {
            Temp = (pLinked2EndedBit->mEndPosA >> PositionFractionBits) - camera_pos;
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
            Ax = ScreenX(Ay0x0);
            Ay = Ay0x0 >> 16;
            dA = (pLinked2EndedBit->mScale * Width / zed) >> 1;
            if (dA < 2)
                dA = 2;
        }
        else
        {
            Ax = StoredAx;
            Ay = StoredAy;
            stored = pLinked2EndedBit->mpPSXFrame->pTexture;
            Width = pLinked2EndedBit->mpPSXFrame->Width;
        }

        Temp = (pLinked2EndedBit->mEndPosB >> PositionFractionBits) - camera_pos;
        gte_ldlv0(&Temp);
        gte_rtps();

        apoly = NextBitPrimitive<POLY_FT4>();
        newppoly = PolyBytes() + sizeof(*apoly);
        if (PolyBufferEnd < newppoly)
            return;
        new (apoly) POLY_FT4;
        SetPrimitiveCursor(newppoly);
        SetQuadHeader(apoly, pLinked2EndedBit);
        SetQuadTexture(apoly, stored);
        InsetQuadUV(apoly);

        gte_stlvnl2(&zed);
        if (zed < pCurrentViewport->Hither || zed > pCurrentViewport->Yon)
        {
            SetPrimitiveCursor(apoly);
            Broken = 1;
            continue;
        }
        gte_stsxy(&By0x0);
        Bx = ScreenX(By0x0);
        By = By0x0 >> 16;
        StoredAx = Bx;
        StoredAy = By;
        dB = (pLinked2EndedBit->mScale * Width / zed) >> 1;
        if (dB < 2)
            dB = 2;

        dx = Bx - Ax;
        dy = By - Ay;
        d = M3dMaths_SquareRoot0(SquaredLength(dx, dy));
        if (d == 0)
        {
            SetPrimitiveCursor(apoly);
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

        if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::StartRibbonLoop)
        {
            Loop1x = A1x;
            Loop1y = A1y;
            Loop2x = A2x;
            Loop2y = A2y;
        }

        if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::CloseRibbonLoop)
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

        if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::SwapRibbonAxes)
        {
            if (!(pLinked2EndedBit->mBitFlags & CLinked2EndedBit::FlipAcrossRibbon))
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
        else if (pLinked2EndedBit->mBitFlags & CLinked2EndedBit::FlipAcrossRibbon)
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

        addPrim(&pDoubleBuffer->ViewportOT[Db_DepthIndex(zed, pLinked2EndedBit->mFrigDeltaZ)],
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
    if (pBuf->Bad == 0 && pBuf[1].Bad == 0)
    {
        Sint32 xa = ScreenX(pBuf[0].Pos);
        Sint32 ya = pBuf[0].Pos >> 16;
        Sint32 xb = ScreenX(pBuf[1].Pos);
        Sint32 yb = pBuf[1].Pos >> 16;
        // Measure the segment at 320 pixels wide, then scale the normal back.
        const Sint32 referenceWidth = 320;
        Sint32 dx = xb - xa;
        Sint32 dy = yb - ya;
        dx = dx * referenceWidth / DbScreenWidth;
        UnitX = dy;
        UnitY = -dx;
        if (dx < 0)
        {
            dx = -dx;
        }
        if (dy < 0)
        {
            dy = -dy;
        }
        Sint32 l;
        if (dy < dx)
        {
            l = dx + dy / 2;
        }
        else
        {
            l = dy + dx / 2;
        }
        if (ClosenessLimit <= l)
        {
            UnitX = UnitX * RibbonNormalOne / l;
            UnitY = UnitY * RibbonNormalOne / l;
            UnitX = UnitX * DbScreenWidth / referenceWidth;
            return;
        }
    }
    UnitY = 0;
    UnitX = 0;
}

/** Copy a screen coordinate pair into the selected vertex. */
template<Sint32 vertex, class Packet>
static inline void WriteRibbonXY(Packet *packet, Sint32 xy)
{
    switch (vertex)
    {
        case 0: memcpy(&packet->x0, &xy, sizeof(xy)); break;
        case 1: memcpy(&packet->x1, &xy, sizeof(xy)); break;
        case 2: memcpy(&packet->x2, &xy, sizeof(xy)); break;
        case 3: memcpy(&packet->x3, &xy, sizeof(xy)); break;
    }
}

/** Copy a complete RGB word, including the command or padding byte. */
template<Sint32 vertex, class Packet>
static inline void WriteRibbonColor(Packet *packet, Uint32 color)
{
    switch (vertex)
    {
        case 0: memcpy(&packet->r0, &color, sizeof(P_CODE)); break;
        case 1: memcpy(&packet->r1, &color, sizeof(P_CODE)); break;
        case 2: memcpy(&packet->r2, &color, sizeof(P_CODE)); break;
        case 3: memcpy(&packet->r3, &color, sizeof(P_CODE)); break;
    }
}

/** Ribbon points carry separate colours for the main band and outer edge. */
enum ERibbonColor { RibbonMain, RibbonEdge };

/**
 * Preserve the full four bytes read by the GPU code, including the point's
 * padding after blue. The first vertex receives its command separately.
 */
template<ERibbonColor band>
static inline Uint32 RibbonColor(const SRibbonPoint *point)
{
    Uint32 color;
    memcpy(&color, band == RibbonEdge ? &point->rB : &point->r, sizeof(color));
    return color;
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

    pBuf = BitScratch<SCalcBuffer>();
    {
        Sint32 i;
        pPoint = mpPoints;
        for (i = 0; i < mNumPoints; pBuf++, pPoint++, i++)
        {
            pBuf->Zed = Transform(pPoint->Pos, pBuf->Pos);
            if (pBuf->Zed < pCurrentViewport->Hither ||
                pCurrentViewport->Yon < pBuf->Zed)
            {
                pBuf->Bad = 1;
            }
            else
            {
                pBuf->Bad = 0;
                pBuf->ScrWidth = (pPoint->Width * 400) / pBuf->Zed;
            }
        }
    }

    pBuf = BitScratch<SCalcBuffer>();
    CalcScreenNormal(pBuf, LastNormalX, LastNormalY, 2);
    pBuf->NormalX = LastNormalX;
    pBuf->NormalY = LastNormalY;

    {
        Sint32 i = 1;
        pBuf = BitScratch<SCalcBuffer>() + 1;
        while (i < mNumPoints - 1)
        {
            Sint32 TempX;
            Sint32 TempY;
            CalcScreenNormal(pBuf, TempX, TempY, 2);
            pBuf->NormalX = (TempX + LastNormalX) / 2;
            pBuf->NormalY = (TempY + LastNormalY) / 2;
            LastNormalX = TempX;
            LastNormalY = TempY;
            pBuf++;
            i++;
        }
    }
    pBuf->NormalX = LastNormalX;
    pBuf->NormalY = LastNormalY;

    pBuf = BitScratch<SCalcBuffer>();
    pLastBuf = pBuf;
    x = ScreenX(pBuf->Pos);
    y = pBuf->Pos >> 16;
    dx = (pBuf->NormalX * pBuf->ScrWidth) >> RibbonNormalShift;
    dy = (pBuf->NormalY * pBuf->ScrWidth) >> RibbonNormalShift;
    LastTop = ((y + dy) * PackedYUnit) | ((x + dx) & USHRT_MAX);
    LastBottom = ((y - dy) * PackedYUnit) | ((x - dx) & USHRT_MAX);

    pLastPoint = mpPoints;
    pPoint = pLastPoint + 1;
    pBuf++;
    {
        Sint32 i = 1;
        while (i < mNumPoints)
        {
            Uint32 *pOTPos;
            if ((pBuf->NormalX | pBuf->NormalY) &&
                (pLastBuf->NormalX | pLastBuf->NormalY))
            {
                pOTPos = &pDoubleBuffer->ViewportOT[Db_DepthIndex(pBuf->Zed, mFrigDeltaZ)];
                dx = (pBuf->NormalX * pBuf->ScrWidth) >> RibbonNormalShift;
                dy = (pBuf->NormalY * pBuf->ScrWidth) >> RibbonNormalShift;
                x = ScreenX(pBuf->Pos);
                y = pBuf->Pos >> 16;
                Sint32 NewTop = ((y + dy) * PackedYUnit) | ((x + dx) & USHRT_MAX);
                Sint32 NewBottom = ((y - dy) * PackedYUnit) | ((x - dx) & USHRT_MAX);
                POLY_G4 *pTopPoly = NextBitPrimitive<POLY_G4>();
                POLY_G4 *pBottomPoly = pTopPoly + 1;
                DR_TPAGE *ptpage = NextBitPrimitive<DR_TPAGE>(pBottomPoly + 1);
                Uint8 *newppoly = NextBitPrimitive<Uint8>(ptpage) + sizeof(*ptpage);

                if (PolyBufferEnd < newppoly)
                    goto SEEYA;

                SetBitTexturePage(ptpage);
                SetPrimitiveCursor(newppoly);

                const Uint32 black = 0;
                if (mTrail > 2)
                {
                    POLY_G4 *pTrail = NextBitPrimitive<POLY_G4>();
                    Uint8 *newppoly = PolyBytes() + sizeof(*pTrail);
                    if (PolyBufferEnd < newppoly)
                        goto SEEYA;
                    SetPrimitiveCursor(newppoly);
                    BeginBitPrimitive(pTrail);
                    WriteRibbonColor<0>(pTrail, BitTranslucentG4);
                    memcpy(&pTrail->r1, &black, sizeof(P_CODE));
                    WriteRibbonColor<3>(pTrail, RibbonColor<RibbonMain>(pLastPoint));
                    WriteRibbonColor<2>(pTrail, RibbonColor<RibbonMain>(pPoint));
                    WriteRibbonXY<1>(pTrail, pLastPoint->Last2Scr);
                    WriteRibbonXY<0>(pTrail, pPoint->Last2Scr);
                    WriteRibbonXY<3>(pTrail, pLastBuf->Pos);
                    WriteRibbonXY<2>(pTrail, pBuf->Pos);
                    addPrim(pOTPos, pTrail);
                }

                BeginBitPrimitive(pBottomPoly);
                BeginBitPrimitive(pTopPoly);
                WriteRibbonColor<0>(pBottomPoly, BitTranslucentG4);
                WriteRibbonColor<0>(pTopPoly, BitTranslucentG4);
                memcpy(&pTopPoly->r1, &black, sizeof(P_CODE));
                WriteRibbonColor<3>(pTopPoly, RibbonColor<RibbonMain>(pLastPoint));
                WriteRibbonColor<2>(pTopPoly, RibbonColor<RibbonMain>(pPoint));
                WriteRibbonXY<0>(pTopPoly, NewTop);
                WriteRibbonXY<1>(pTopPoly, LastTop);
                WriteRibbonXY<2>(pTopPoly, pBuf->Pos);
                WriteRibbonXY<3>(pTopPoly, pLastBuf->Pos);
                addPrim(pOTPos, pTopPoly);

                memcpy(&pBottomPoly->r1, &black, sizeof(P_CODE));
                WriteRibbonColor<3>(pBottomPoly, RibbonColor<RibbonMain>(pLastPoint));
                WriteRibbonColor<2>(pBottomPoly, RibbonColor<RibbonMain>(pPoint));
                WriteRibbonXY<0>(pBottomPoly, NewBottom);
                WriteRibbonXY<1>(pBottomPoly, LastBottom);
                WriteRibbonXY<2>(pBottomPoly, pBuf->Pos);
                WriteRibbonXY<3>(pBottomPoly, pLastBuf->Pos);
                addPrim(pOTPos, pBottomPoly);
                addPrim(pOTPos, ptpage);
                LastTop = NewTop;
                LastBottom = NewBottom;
            }

            pLastBuf++;
            pBuf++;
            pLastPoint++;
            pPoint++;
            i++;
        }
    }

SEEYA:
    if (mTrail != 0)
    {
        pBuf = BitScratch<SCalcBuffer>();
        pPoint = mpPoints;
        for (Sint32 i = 0; i < mNumPoints; pPoint++, pBuf++, i++)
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
    : CSpecialDisplay()
{
    mNumPoints = NumPoints;
    mpPoints = (SRibbonPoint *)Mem_New(NumPoints * sizeof(SRibbonPoint), 0, 1);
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
    Texture *texEntry = Spool_FindTextureEntry(Checksum);
    mpTex = texEntry;
}

/**
 * Unless mDontDisplay is set, project the ribbon's points and draw each
 * segment as four textured Gouraud quads inside a 64x64 texture window.
 */
void CTexturedRibbon::Display()
{
    const Uint8 semiTransparentTexturedQuad = BitGT4Code | BitSemiTransparentFlag;
    enum { WindowSize = 64, WindowMask = WindowSize - 1, BandWidth = WindowSize / 4 };
    const Uint32 quadTag = (sizeof(POLY_GT4) / sizeof(Uint32) - 1) << 24;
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

    if (mDontDisplay == 0)
    {
        pBuf = BitScratch<SCalcBuffer>();
        {
            Sint32 i;
            pPoint = mpPoints;
            for (i = 0; i < mNumPoints; pBuf++, pPoint++, i++)
            {
                pBuf->Zed = Transform(pPoint->Pos, pBuf->Pos);
                if (pBuf->Zed < pCurrentViewport->Hither ||
                    pCurrentViewport->Yon < pBuf->Zed)
                {
                    pBuf->Bad = 1;
                }
                else
                {
                    pBuf->Bad = 0;
                    pBuf->ScrWidth = (pPoint->Width * 400) / pBuf->Zed;
                    pBuf->ScrWidthB =
                        (pPoint->WidthB * 400) / pBuf->Zed;
                }
            }
        }

        LastNormalX = 0;
        pBuf = BitScratch<SCalcBuffer>();
        {
            Sint32 i;
            LastNormalY = 0;
            for (i = 0; i < mNumPoints - 1; pBuf++, i++)
            {
                CalcScreenNormal(pBuf, pBuf->NormalX, pBuf->NormalY, 4);
                if (pBuf->NormalX == 0 && pBuf->NormalY == 0)
                {
                    pBuf->NormalX = LastNormalX;
                    pBuf->NormalY = LastNormalY;
                }
                LastNormalX = pBuf->NormalX;
                LastNormalY = pBuf->NormalY;
            }
        }
        {
            Sint32 i;

        pBuf->NormalX = LastNormalX;
        pBuf->NormalY = LastNormalY;

        pBuf = BitScratch<SCalcBuffer>();
        pLastBuf = pBuf;
        pLastPoint = mpPoints;
        pPoint = pLastPoint + 1;
        x = ScreenX(pBuf->Pos);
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
            for (i = 1; i < mNumPoints;)
            {
            Uint32 *pOTPos;
            if ((pBuf->NormalX | pBuf->NormalY) != 0)
            {
                if ((pLastBuf->NormalX | pLastBuf->NormalY) != 0)
                {
                Sint32 MinZ = pLastBuf->Zed;
                if (pBuf->Zed < MinZ)
                    MinZ = pBuf->Zed;

                x = ScreenX(pBuf->Pos);
                y = pBuf->Pos >> 16;
                dx = (pBuf->NormalX * pBuf->ScrWidth) >> RibbonNormalShift;
                dy = (pBuf->NormalY * pBuf->ScrWidth) >> RibbonNormalShift;
                dxB = (pBuf->NormalX * pBuf->ScrWidthB) >> RibbonNormalShift;
                dyB = (pBuf->NormalY * pBuf->ScrWidthB) >> RibbonNormalShift;

                Sint32 NewTop = ((y + dy) * PackedYUnit) | ((x + dx) & USHRT_MAX);
                Sint32 NewBottom = ((y - dy) * PackedYUnit) | ((x - dx) & USHRT_MAX);
                pOTPos = &pDoubleBuffer->ViewportOT[Db_DepthIndex(MinZ)];
                Sint32 NewTopB = ((y + dyB) * PackedYUnit) | ((x + dxB) & USHRT_MAX);
                Sint32 NewBottomB = ((y - dyB) * PackedYUnit) | ((x - dxB) & USHRT_MAX);

                if (mWibble != 0 && mNumPoints / 2 <= i)
                {
                    NewTop = ((y + dy + Sine(TTime * 200 + 130) / (ONE / 2)) * PackedYUnit) |
                             ((x + dx) & USHRT_MAX);

                    y += Sine(TTime * 250) * 3 / ONE;
                    pBuf->Pos = (pBuf->Pos & USHRT_MAX) | (y * PackedYUnit);

                    NewBottom = ((y - dy + Sine(TTime * 150 + 100) / (ONE / 2)) * PackedYUnit) |
                                ((x - dx) & USHRT_MAX);
                }

                POLY_GT4 *pTopPoly = NextBitPrimitive<POLY_GT4>();
                POLY_GT4 *pBottomPoly = pTopPoly + 1;
                POLY_GT4 *pTopPolyB = pBottomPoly + 1;
                POLY_GT4 *pBottomPolyB = pTopPolyB + 1;
                DR_TWIN *pWinOn = NextBitPrimitive<DR_TWIN>(pBottomPolyB + 1);
                DR_TWIN *pWinOff = pWinOn + 1;
                DR_TPAGE *ptpage = NextBitPrimitive<DR_TPAGE>(pWinOff + 1);
                Uint8 *newppoly = NextBitPrimitive<Uint8>(ptpage) + sizeof(*ptpage);
                if (PolyBufferEnd < newppoly)
                    return;

                SetPrimitiveCursor(newppoly);

                RECT win;
                win.x = win.y = win.w = win.h = 0;
                setTexWindow(pWinOff, &win);

                win.x = mpTex->u0;
                win.y = mpTex->v0;
                win.h = win.w = WindowSize;
                setTexWindow(pWinOn, &win);
                addPrim(pOTPos, pWinOff);

                pBottomPolyB->tag = quadTag;
                pTopPolyB->tag = quadTag;
                pBottomPoly->tag = quadTag;
                pTopPoly->tag = quadTag;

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

                WriteRibbonColor<0>(pTopPoly, RibbonColor<RibbonEdge>(pPoint));
                WriteRibbonColor<1>(pTopPoly, RibbonColor<RibbonEdge>(pLastPoint));
                WriteRibbonColor<2>(pTopPoly, RibbonColor<RibbonMain>(pPoint));
                WriteRibbonColor<3>(pTopPoly, RibbonColor<RibbonMain>(pLastPoint));
                WriteRibbonXY<0>(pTopPoly, NewTop);
                WriteRibbonXY<1>(pTopPoly, LastTop);
                WriteRibbonXY<2>(pTopPoly, pBuf->Pos);
                WriteRibbonXY<3>(pTopPoly, pLastBuf->Pos);

                WriteRibbonColor<0>(pTopPolyB, 0);
                WriteRibbonColor<1>(pTopPolyB, 0);
                WriteRibbonColor<2>(pTopPolyB, RibbonColor<RibbonEdge>(pPoint));
                WriteRibbonColor<3>(pTopPolyB, RibbonColor<RibbonEdge>(pLastPoint));
                WriteRibbonXY<0>(pTopPolyB, NewTopB);
                WriteRibbonXY<1>(pTopPolyB, LastTopB);
                WriteRibbonXY<2>(pTopPolyB, NewTop);
                WriteRibbonXY<3>(pTopPolyB, LastTop);

                WriteRibbonColor<0>(pBottomPoly, RibbonColor<RibbonEdge>(pPoint));
                WriteRibbonColor<1>(pBottomPoly, RibbonColor<RibbonEdge>(pLastPoint));
                WriteRibbonColor<2>(pBottomPoly, RibbonColor<RibbonMain>(pPoint));
                WriteRibbonColor<3>(pBottomPoly, RibbonColor<RibbonMain>(pLastPoint));
                WriteRibbonXY<0>(pBottomPoly, NewBottom);
                WriteRibbonXY<1>(pBottomPoly, LastBottom);
                WriteRibbonXY<2>(pBottomPoly, pBuf->Pos);
                WriteRibbonXY<3>(pBottomPoly, pLastBuf->Pos);

                WriteRibbonColor<0>(pBottomPolyB, 0);
                WriteRibbonColor<1>(pBottomPolyB, 0);
                WriteRibbonColor<2>(pBottomPolyB, RibbonColor<RibbonEdge>(pPoint));
                WriteRibbonColor<3>(pBottomPolyB, RibbonColor<RibbonEdge>(pLastPoint));
                WriteRibbonXY<0>(pBottomPolyB, NewBottomB);
                WriteRibbonXY<1>(pBottomPolyB, LastBottomB);
                WriteRibbonXY<2>(pBottomPolyB, NewBottom);
                WriteRibbonXY<3>(pBottomPolyB, LastBottom);

                pBottomPolyB->code = semiTransparentTexturedQuad;
                pTopPolyB->code = semiTransparentTexturedQuad;
                pBottomPoly->code = semiTransparentTexturedQuad;
                pTopPoly->code = semiTransparentTexturedQuad;

                addPrim(pOTPos, pTopPoly);
                addPrim(pOTPos, pTopPolyB);
                addPrim(pOTPos, pBottomPoly);
                addPrim(pOTPos, pBottomPolyB);

                LastTop = NewTop;
                LastBottom = NewBottom;
                LastTopB = NewTopB;
                LastBottomB = NewBottomB;

                addPrim(pOTPos, pWinOn);
                SetBitTexturePage(ptpage);
                addPrim(pOTPos, ptpage);
                }
            }

            pLastBuf++;
            pBuf++;
            pLastPoint++;
            pPoint++;
            i++;
            }
}
}
}
