// BIT2.cpp -- Polyline and Gouraud line effects, smoke generators and grind sparks
// Object: BIT2.CPP, text 0x80036848-0x80036FD8

#include "BIT2.h"
#include "BIT.h"
#include "MEM.h"
#include "UTILS.h"
#include "globals.h"
#include <MEMORY.H>

#include "PLACEMENT.h"

#include "CBIT.h"

#include "CNONRENDEREDBIT.h"

#include "CFT4BIT.h"

#include "CFLATBIT.h"

#include "CMOTIONBLUR.h"

#include "SLINESEG.h"

#include "CPOLYLINE.h"

#include "CGPOLYLINE.h"
#include "CBODY.h"

// Line and polyline list heads, and the shared zero vector.
#include "ZEROVECTOR.h"

// Fixed-point vector arithmetic operators.
#include "CVECTOROPS.h"

/** Emits a configurable group of short-lived motion-blur particles. */
struct CSmokeGenerator : CNonRenderedBit {
    int mPuffs;
    unsigned char mR;
    unsigned char mG;
    unsigned char mB;
    int mVBase;
    int mVRandom;
    int mScaleBase;
    int mScaleRandom;

    /** Destroy the non-rendered smoke emitter. */
    virtual ~CSmokeGenerator();
    /** Spawn motion-blur particles and advance the emitter lifetime. */
    virtual void Move();
};

#include "CGLINE.h"

#include "CGRINDSPARK.h"

/** PSX two-point line commands, as used by setLineF2 and setLineG2. */
enum LineCommand { FlatLine = 0x40, GouraudLine = 0x50 };
enum { LineSemiTransparent = 2, LineEndPad = 0x55 };

/** A GPU line vertex carries a command or pad byte above its RGB channels. */
static inline Uint32 Bit2_LineColor(
    Uint32 code, Uint32 red, Uint32 green, Uint32 blue)
{
    return red | (green << 8) | (blue << 16) | (code << 24);
}

/** Reserve space for a polyline's segment array. */
static inline SLineSeg *Bit2_AllocSegments(int count)
{
    return static_cast<SLineSeg *>(Mem_New(count * sizeof(SLineSeg), 0, 1));
}

/** Each segment ends with a white RGB triplet and the GPU command byte. */
static inline void Bit2_InitSegment(SLineSeg *segment, LineCommand command)
{
    const Uint32 color = Bit2_LineColor(command, 255, 255, 255);
    new (segment) SLineSeg;
    memcpy(reinterpret_cast<Uint8 *>(segment) + sizeof(segment->End),
           &color, sizeof(color));
}

/** Sets the semitransparency bit on one packed line-segment command. */
static inline void Bit2_SetSegmentSemiTransparent(
    int index, SLineSeg *segments)
{
    segments[index].code |= LineSemiTransparent;
}

// Functions

/**
 * Allocate the segment buffer, initialize each segment, and attach the line
 * to PolyLineList.
 *
 * Address:   0x80036848
 * CPolyLine::CPolyLine(int)
 *
 * @param numsegs  Number of line segments to allocate and initialize.
 */
CPolyLine::CPolyLine(int numsegs) {
    int blockSize;
    int i;
    mSegs = Bit2_AllocSegments(numsegs);
    blockSize = Mem_GetBlockSize(mSegs);
    TotalBitUsage += 4 + blockSize;
    for (i = 0; i < numsegs; i++) {
        Bit2_InitSegment(&mSegs[i], FlatLine);
        mSegs[i].End = ZeroVector;
    }
    mNumSegs = numsegs;
    AttachTo(&PolyLineList);
}

/**
 * Release the segment buffer and detach the line from PolyLineList.
 *
 * Address:   0x80036928
 * CPolyLine::~CPolyLine()
 */
CPolyLine::~CPolyLine() {
    SLineSeg *segments;
    CPolyLine **listHead;
    int blockSize;
    int remainingUsage;
    SLineSeg *segmentsToFree;
    segments = mSegs;
    blockSize = Mem_GetBlockSize(segments);
    remainingUsage = TotalBitUsage;
    segmentsToFree = mSegs;
    remainingUsage = remainingUsage - 4;
    remainingUsage = remainingUsage - blockSize;
    TotalBitUsage = remainingUsage;
    Mem_Delete(segmentsToFree);
    listHead = &PolyLineList;
    DeleteFrom(listHead);
}

/**
 * Mark every packed segment command as semitransparent.
 *
 * Address:   0x800369B4
 * CPolyLine::SetSemiTransparent(void)
 */
void CPolyLine::SetSemiTransparent() {
    for (int i = 0; i < mNumSegs; i++) {
        Bit2_SetSegmentSemiTransparent(i, mSegs);
    }
}

/**
 * Allocate the segment buffer, initialize each segment, attach the line to
 * GPolyLineList, and set a white start colour.
 *
 * Address:   0x80036A00
 * CGPolyLine::CGPolyLine(int)
 *
 * @param numsegs  Number of line segments to allocate and initialize.
 */
CGPolyLine::CGPolyLine(int numsegs) {
    int blockSize;
    int i;
    mSegs = Bit2_AllocSegments(numsegs);
    blockSize = Mem_GetBlockSize(mSegs);
    TotalBitUsage += 4 + blockSize;
    for (i = 0; i < numsegs; i++) {
        Bit2_InitSegment(&mSegs[i], GouraudLine);
        mSegs[i].End = ZeroVector;
    }
    mNumSegs = numsegs;
    AttachTo(&GPolyLineList);
    mStartR = 255;
    mStartG = 255;
    mStartB = 255;
    mCode = GouraudLine;
}

/**
 * Release the segment buffer and detach the line from GPolyLineList.
 *
 * Address:   0x80036AF8
 * CGPolyLine::~CGPolyLine()
 */
CGPolyLine::~CGPolyLine() {
    SLineSeg *segments;
    CGPolyLine **listHead;
    int blockSize;
    int remainingUsage;
    SLineSeg *segmentsToFree;
    segments = mSegs;
    blockSize = Mem_GetBlockSize(segments);
    remainingUsage = TotalBitUsage;
    segmentsToFree = mSegs;
    remainingUsage = remainingUsage - 4;
    remainingUsage = remainingUsage - blockSize;
    TotalBitUsage = remainingUsage;
    Mem_Delete(segmentsToFree);
    listHead = &GPolyLineList;
    DeleteFrom(listHead);
}

/**
 * Mark every segment and the line's own draw command as semitransparent.
 *
 * Address:   0x80036B84
 * CGPolyLine::SetSemiTransparent(void)
 */
void CGPolyLine::SetSemiTransparent() {
    for (int i = 0; i < mNumSegs; i++) {
        Bit2_SetSegmentSemiTransparent(i, mSegs);
    }
    mCode |= LineSemiTransparent;
}

/**
 * Destroy the smoke emitter.
 *
 * Address:   0x80036BDC
 * CSmokeGenerator::~CSmokeGenerator()
 */
CSmokeGenerator::~CSmokeGenerator()
{
}

/**
 * Spawn this frame's tinted smoke motion-blur particles with randomized upward
 * speed, size, and rotation, then age the emitter and kill it when its
 * lifetime expires.
 *
 * Address:   0x80036C2C
 * CSmokeGenerator::Move(void)
 */
void CSmokeGenerator::Move()
{
    enum { FullTurn = 4096, InfiniteLifetime = 65535 };

    CVector upvel(0, 0, 0);
    int i = 0;
    if (mPuffs > 0) {
        int depthBias = 100;
        do {
            const unsigned int speedOffset = Rnd(mVRandom);
            upvel.vy = -(mVBase + speedOffset) * ONE;
            CMotionBlur *foo = new CMotionBlur(
                mPos, upvel, "Smoke", mScaleBase + Rnd(mScaleRandom), 0, 10);
            foo->mFrigDeltaZ = depthBias;
            foo->mAngle = Rnd(FullTurn);
            foo->SetTint(mR, mG, mB);
        } while (++i < mPuffs);
    }
    if (++mAge == mLifetime && mLifetime != InfiniteLifetime) {
        Die();
    }
}

/**
 * Set the default grey Gouraud line commands and attach the line to GLineList.
 *
 * Address:   0x80036D6C
 * CGLine::CGLine(void)
 */
CGLine::CGLine() {
    mCodeBGR0 = Bit2_LineColor(GouraudLine, 128, 128, 128);
    mPadBGR1 = Bit2_LineColor(LineEndPad, 128, 128, 128);
    AttachTo(&GLineList);
}

/**
 * Detach the line from GLineList.
 *
 * Address:   0x80036DC4
 * CGLine::~CGLine()
 */
CGLine::~CGLine() {
    DeleteFrom(&GLineList);
}

/**
 * Build a grind spark line in body-relative coordinates with a random
 * velocity, lifetime, and colour.
 *
 * Address:   0x80036E24
 * CGrindSpark::CGrindSpark(CBody *, CVector &, int, int, int)
 *
 * @param pParent  Body whose position offsets the generated line.
 * @param pos  Spark position relative to the parent body.
 * @param vel  Signed random velocity range.
 * @param gravity  Vertical acceleration applied to the spark.
 * @param life  Exclusive upper bound used to randomize the lifetime.
 */
CGrindSpark::CGrindSpark(CBody *pParent, CVector &pos, int vel, int gravity, int life)
{
    int vel2;
    if (vel < 0) {
        int magnitude = -vel;
        vel2 = -((magnitude >> 1) + Rnd(magnitude));
    } else {
        vel2 = (vel >> 1) + Rnd(vel);
    }
    Bit_CalculateSparkVelocity(mVel, vel2);

    mAcc.vy = gravity;
    mFric.Set(3, 3, 3);
    mLifetime = Rnd(life) + 1;
    mpParent = pParent;
    mOldPos = pos;
    mPos = pos;

    CVector end = pos + mpParent->mPos;
    mEnd = end;
    mStart = mEnd;
    mCodeBGR0 = Bit2_LineColor(
        GouraudLine | LineSemiTransparent, 128, 0, 0);
    int color = Rnd(159);
    mPadBGR1 = Bit2_LineColor(LineEndPad, 0, 0, 0);
    // The green channel ranges from 32 to 96 in steps of 16.
    mCodeBGR0 |= ((color >> 5) + 2) << 12;
}

/**
 * Destroy the grind spark.
 *
 * Address:   0x80036F88
 * CGrindSpark::~CGrindSpark()
 */
CGrindSpark::~CGrindSpark()
{
}

/**
 * Advance the spark by its velocity and rebuild the line from its previous to
 * its new position relative to the parent body. Then apply acceleration,
 * damp the velocity by 1/8, and kill the spark when its lifetime expires.
 *
 * Address:   0x80036FD8
 * CGrindSpark::Move(void)
 */
void CGrindSpark::Move()
{
    int px, py, pz;
    int nx, ny, nz;
    int sx, sy, sz;

    px = mPos.vx;
    py = mPos.vy;
    pz = mPos.vz;

    nx = px + mVel.vx;
    ny = py + mVel.vy;
    nz = pz + mVel.vz;

    sx = mpParent->mPos.vx;
    sy = mpParent->mPos.vy;
    sz = mpParent->mPos.vz;

    mOldPos.vx = px;
    mOldPos.vy = py;
    mOldPos.vz = pz;

    mEnd.vx = px + sx;
    mEnd.vy = py + sy;
    mEnd.vz = pz + sz;

    mPos.vx = nx;
    mPos.vy = ny;
    mPos.vz = nz;

    mStart.vx = nx + sx;
    mStart.vy = ny + sy;
    mStart.vz = nz + sz;

    nx = mVel.vx + mAcc.vx;
    ny = mVel.vy + mAcc.vy;
    nz = mVel.vz + mAcc.vz;

    nx -= nx >> 3;
    ny -= ny >> 3;
    nz -= nz >> 3;

    mVel.vx = nx;
    mVel.vy = ny;
    mVel.vz = nz;

    if (++mAge >= mLifetime) {
        Die();
    }
}
