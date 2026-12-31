// BIT2.cpp -- Polyline and Gouraud line effects, smoke generators and grind sparks.

#include "TYPES.h"
#include "BIT.h"
#include "GPUCODES.h"
#include "MEM.h"
#include "UTILS.h"
#include "globals.h"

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

#include "ZEROVECTOR.h"

// Fixed-point vector arithmetic operators.
#include "CVECTOROPS.h"

/** Emits a configurable group of short-lived motion-blur particles. */
struct CSmokeGenerator : CNonRenderedBit
{
    Sint32 mPuffs;
    Uint8 mR;
    Uint8 mG;
    Uint8 mB;
    Sint32 mVBase;
    Sint32 mVRandom;
    Sint32 mScaleBase;
    Sint32 mScaleRandom;

    /** Destroy the non-rendered smoke emitter. */
    virtual ~CSmokeGenerator();
    /** Spawn motion-blur particles and advance the emitter lifetime. */
    virtual void Move();
};

#include "CGLINE.h"

#include "CGRINDSPARK.h"

/**
 * The byte above a line's second color, which nothing reads. LIBGPU.H fills the pads of longer
 * lines with the same.
 */
enum { LineEndPad = 0x55 };

/** A GPU line vertex carries a command or pad byte above its RGB channels. */
#define LINE_COLOR(code, red, green, blue) ((red) | ((green) << 8) | ((blue) << 16) | ((code) << 24))

/**
 * Allocate the segment buffer, initialize each segment, and attach the line
 * to PolyLineList.
 *
 * @param numsegs  Number of line segments to allocate and initialize.
 */
CPolyLine::CPolyLine(Sint32 numsegs)
{
    mSegs = (SLineSeg *)Mem_New(numsegs * sizeof(SLineSeg), SMALLHEAP, 1);
    TotalBitUsage += Mem_GetBlockSize(mSegs) + MemAllocationOverhead;
    for (Sint32 i = 0; i < numsegs; i++)
    {
        // Make the segment white and give it its GPU command, all four bytes at once.
        *(Uint32 *)&mSegs[i].r = LINE_COLOR(LineF2Code, 255, 255, 255);
        mSegs[i].End = ZeroVector;
    }
    mNumSegs = numsegs;
    AttachTo(&PolyLineList);
}

/**
 * Release the segment buffer and detach the line from PolyLineList.
 */
CPolyLine::~CPolyLine()
{
    TotalBitUsage -= Mem_GetBlockSize(mSegs) + MemAllocationOverhead;
    Mem_Delete(mSegs);
    DeleteFrom(&PolyLineList);
}

/**
 * Mark every packed segment command as semitransparent.
 */
void CPolyLine::SetSemiTransparent()
{
    for (Sint32 i = 0; i < mNumSegs; i++)
    {
        mSegs[i].SetSemiTransparent();
    }
}

/**
 * Allocate the segment buffer, initialize each segment, attach the line to
 * GPolyLineList, and set a white start color.
 *
 * @param numsegs  Number of line segments to allocate and initialize.
 */
CGPolyLine::CGPolyLine(Sint32 numsegs)
{
    mSegs = (SLineSeg *)Mem_New(numsegs * sizeof(SLineSeg), SMALLHEAP, 1);
    TotalBitUsage += Mem_GetBlockSize(mSegs) + MemAllocationOverhead;
    for (Sint32 i = 0; i < numsegs; i++)
    {
        *(Uint32 *)&mSegs[i].r = LINE_COLOR(LineG2Code, 255, 255, 255);
        mSegs[i].End = ZeroVector;
    }
    mNumSegs = numsegs;
    AttachTo(&GPolyLineList);
    mStartR = 255;
    mStartG = 255;
    mStartB = 255;
    mCode = LineG2Code;
}

/**
 * Release the segment buffer and detach the line from GPolyLineList.
 */
CGPolyLine::~CGPolyLine()
{
    TotalBitUsage -= Mem_GetBlockSize(mSegs) + MemAllocationOverhead;
    Mem_Delete(mSegs);
    DeleteFrom(&GPolyLineList);
}

/**
 * Mark every segment and the line's own draw command as semitransparent.
 */
void CGPolyLine::SetSemiTransparent()
{
    for (Sint32 i = 0; i < mNumSegs; i++)
    {
        mSegs[i].SetSemiTransparent();
    }
    mCode |= SemiTransparentCode;
}

/**
 * Destroy the smoke emitter.
 */
CSmokeGenerator::~CSmokeGenerator()
{
}

/**
 * Spawn this frame's tinted smoke motion-blur particles with randomized upward
 * speed, size, and rotation, then age the emitter and kill it when its
 * lifetime expires.
 */
void CSmokeGenerator::Move()
{
    enum { InfiniteLifetime = 65535 };

    CVector upvel(0, 0, 0);
    for (Sint32 i = 0; i < mPuffs; i++)
    {
        upvel.vy = -(mVBase + Rnd(mVRandom)) * ONE;
        CMotionBlur *foo = new CMotionBlur(mPos, upvel, "Smoke", mScaleBase + Rnd(mScaleRandom), 0, 10);
        foo->SetFrigDeltaZ(100);
        foo->mAngle = Rnd(FullTurn);
        foo->SetTint(mR, mG, mB);
    }
    if (++mAge == mLifetime && mLifetime != InfiniteLifetime)
    {
        Die();
    }
}

/**
 * Set the default gray Gouraud line commands and attach the line to GLineList.
 */
CGLine::CGLine()
{
    mCodeBGR0 = LINE_COLOR(LineG2Code, 128, 128, 128);
    mPadBGR1 = LINE_COLOR(LineEndPad, 128, 128, 128);
    AttachTo(&GLineList);
}

/**
 * Detach the line from GLineList.
 */
CGLine::~CGLine()
{
    DeleteFrom(&GLineList);
}

/**
 * Build a grind spark line in body-relative coordinates with a random
 * velocity, lifetime, and color.
 *
 * @param pParent  Body whose position offsets the generated line.
 * @param pos  Spark position relative to the parent body.
 * @param vel  Middle of the range of speeds, from half to one and a half times it; a
 *             negative one turns the direction around.
 * @param gravity  Vertical acceleration applied to the spark.
 * @param life  Longest lifetime in frames; the spark gets 1 to this many.
 */
CGrindSpark::CGrindSpark(CBody *pParent, CVector &pos, Sint32 vel, Sint32 gravity, Sint32 life)
{
    Sint32 vel2;
    if (vel < 0)
    {
        vel2 = -((-vel >> 1) + Rnd(-vel));
    }
    else
    {
        vel2 = (vel >> 1) + Rnd(vel);
    }
    Bit_CalculateSparkVelocity(mVel, vel2);

    mAcc.vy = gravity;
    mFric.Set(SparkFriction, SparkFriction, SparkFriction);
    mLifetime = Rnd(life) + 1;
    mpParent = pParent;
    mOldPos = pos;
    mPos = pos;

    mEnd = pos + mpParent->mPos;
    mStart = mEnd;
    mCodeBGR0 = LINE_COLOR(LineG2Code | SemiTransparentCode, 128, 0, 0);
    // From 32 to 96 in steps of 16: the spark is red to orange.
    mCodeBGR0 |= (((Rnd(159) >> 5) + 2) * 16) << 8;
    mPadBGR1 = LINE_COLOR(LineEndPad, 0, 0, 0);
}

/**
 * Destroy the grind spark.
 */
CGrindSpark::~CGrindSpark()
{
}

/**
 * Advance the spark by its velocity and rebuild the line from its previous to
 * its new position relative to the parent body. Then apply acceleration,
 * damp the velocity by 1/8, and kill the spark when its lifetime expires.
 */
void CGrindSpark::Move()
{
    Sint32 px, py, pz;
    Sint32 nx, ny, nz;
    Sint32 sx, sy, sz;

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

    nx -= nx >> SparkFriction;
    ny -= ny >> SparkFriction;
    nz -= nz >> SparkFriction;

    mVel.vx = nx;
    mVel.vy = ny;
    mVel.vz = nz;

    if (++mAge >= mLifetime)
    {
        Die();
    }
}
