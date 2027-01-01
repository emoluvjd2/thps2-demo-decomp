// Medal pickups: the medal body's hover wobble, and creating a medal at a
// position relative to the camera.

#include "TYPES.h"
#include "globals.h"
#include "OB.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "SCAMERA.h"
#include "CBODY.h"
#include "CPOWERUP.h"
#include "PICKUPS.h"
#include "SPOOL.h"
#include "TRIG.h"
#include "UTILS.h"
#include "M3D.h"
#include "CAREER.h"
#include "SLIGHT.h"
#include "MEDALS.h"
#include "RCOSSIN.h"
#include "CURRENTCAMERA.h"
#include "ZEROVECTOR.h"
#include <STDIO.H>

/** Lights for a medal. Nothing uses them. */
SLight Medal_DefaultLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {0, 0, ONE},
    },
    0,
    {
        {2944, 0, 0},
        {0, 2944, 0},
        {0, 0, 2944},
    },
    0,
    {64, 64, 64},
};

/** Turning speed of a medal. */
enum { MEDAL_SPIN_SPEED = 30 };

/** Nothing uses these. */
static Sint32 UnusedMedalState[2] = {0, 0};

/**
 * A medal that hovers and turns at a place in the level.  The game creates
 * none; its medals are the pickups that Medal_Create makes.
 */
struct CMedal : CBody
{
    /** The members up to the ground's height are as in CPowerUp. Nothing reads them. */
    Uint8 mHasNode;
    Uint8 mIs3d;
    Uint8 mDropping;
    Uint8 mDropForever;
    Uint8 mHoverHeight;
    Uint16 mNodeIndex;
    Sint32 mGroundY;
    /** Center of the bobbing. */
    CVector mOrgPos;
    /** Phase of the bobbing. */
    Uint16 mT;
    Uint16 mMaxWobbleAmplitude;
    Uint16 mWobbleAmplitude;
    Uint16 mWobbleSpeed;
    Uint16 mLifetime;

    /** Make a medal at a place. */
    CMedal(EMedalType t, const CVector &Pos, const CVector &Vel);
    /** Destroy the medal. */
    virtual ~CMedal();
    /** Release what the medal owns, which is nothing. */
    virtual void DeleteStuff();
    /** Turn the medal and let it bob up and down. */
    void DoPhysics();
    /** Move the medal for this frame. */
    virtual void AI();
};

/**
 * Makes a medal that hovers and turns at a place in the level.
 *
 * @param t Career award that selects the medal model.
 * @param Pos Starting position and center of the hover motion.
 * @param Vel Initial velocity.
 */
CMedal::CMedal(EMedalType t, const CVector &Pos, const CVector &Vel)
{
    mHoverHeight = 100;
    mOrgPos = Pos;
    mPos = Pos;
    mVel = Vel;
    mFric.Set(PickupFriction, PickupFriction, PickupFriction);
    mWobbleSpeed = Rnd(PickupWobbleSpeedRange) + PickupLeastWobbleSpeed;
    mMaxWobbleAmplitude = PickupWobbleAmplitude;
    mWobbleAmplitude = PickupWobbleAmplitude;
    mRMinor = PickupRadius;
    mAngVel.vy = MEDAL_SPIN_SPEED;

    InitItem("skmedals");
    switch (t)
    {
    case MEDAL_GOLD: mModel = Spool_GetModel(GOLDMEDALCHECKSUM, CurrentMedalsFileRegion); break;
    case MEDAL_SILVER: mModel = Spool_GetModel(SILVERMEDALCHECKSUM, CurrentMedalsFileRegion); break;
    case MEDAL_BRONZE: mModel = Spool_GetModel(BRONZEMEDALCHECKSUM, CurrentMedalsFileRegion); break;
    }
}

/**
 * Releases medal-owned state before destroying the CBody base.
 */
CMedal::~CMedal()
{
    DeleteStuff();
}

/** A medal has no additional resources to release. */
void CMedal::DeleteStuff()
{
}

/**
 * Spins the medal by its angular velocity, puts it back at its original
 * position raised or lowered by a sine wobble, and advances the wobble phase.
 */
void CMedal::DoPhysics()
{
    mAngles += mAngVel;
    mAngles.Mask();
    mPos = mOrgPos;
    // Truncate the wobble to whole units before adding it in fixed point.
    mPos.vy += (mWobbleAmplitude * Sine(mT) / ONE) * ONE;
    mT += mWobbleSpeed;
}

/**
 * Advances the medal's per-frame hover motion.
 */
void CMedal::AI()
{
    DoPhysics();
}

/**
 * Creates a medal power-up at a camera-relative position.
 *
 * @param t Awarded medal, one of MEDAL_GOLD, MEDAL_SILVER or MEDAL_BRONZE.
 * @param x Camera-relative X coordinate.
 * @param y Camera-relative Y coordinate.
 * @param z Camera-relative Z coordinate.
 * @param Size Uniform pickup scale.
 * @param yvel Initial and maximum wobble amplitude.
 * @return The initialized power-up.
 */
CPowerUp *Medal_Create(EMedalType t, Sint32 x, Sint32 y, Sint32 z, Sint32 Size, Sint32 yvel)
{
    CPowerUp *Medal;
    SVECTOR vec;
    VECTOR vec2;
    CVector MedalPos;

    vec.vx = x;
    vec.vy = y;
    vec.vz = z;

    gte_ldrot0(PACKED_WORD(pCurrentCamera->Transform, 0));
    gte_ldrot1(PACKED_WORD(pCurrentCamera->Transform, 1));
    gte_ldrot2(PACKED_WORD(pCurrentCamera->Transform, 2));
    gte_ldrot3(PACKED_WORD(pCurrentCamera->Transform, 3));
    gte_ldrot4(PACKED_WORD(pCurrentCamera->Transform, 4));
    gte_ldvxy0(PACKED_WORD(vec, 0));
    gte_ldvz0(PACKED_WORD(vec, 1));
    gte_mvmva(0, 0, 0, 3, 0);
    gte_stlvnl(&vec2);

    MedalPos.vx = vec2.vx + (pCurrentCamera->Position.vx << FRACBITS);
    MedalPos.vy = vec2.vy + (pCurrentCamera->Position.vy << FRACBITS);
    MedalPos.vz = vec2.vz + (pCurrentCamera->Position.vz << FRACBITS);

    // Only awarded medals have pickups. The caller must exclude MEDAL_NONE.
    switch (t)
    {
    case MEDAL_GOLD: Medal = new CPowerUp(GOLDMEDALPICKUP, MedalPos, ZeroVector, 0, PowerUpInfiniteLifetime, PowerUpNoNode); break;
    case MEDAL_SILVER: Medal = new CPowerUp(SILVERMEDALPICKUP, MedalPos, ZeroVector, 0, PowerUpInfiniteLifetime, PowerUpNoNode); break;
    case MEDAL_BRONZE: Medal = new CPowerUp(BRONZEMEDALPICKUP, MedalPos, ZeroVector, 0, PowerUpInfiniteLifetime, PowerUpNoNode); break;
    }

    Medal->mCameraPos.vx = x;
    Medal->mCameraPos.vy = y;
    Medal->mCameraPos.vz = z;
    printf("Created medal at %d,%d\n", x, z);
    Medal->mWobbleSpeed = PickupWobbleSpeed;
    Medal->mFlags |= ITEMFLAGS_SCALED;
    Medal->mScale.Set(Size, Size, Size);
    Medal->mWobbleAmplitude = yvel;
    Medal->mMaxWobbleAmplitude = yvel;

    return Medal;
}
