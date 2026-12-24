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

/**
 * Default light stored with the medal pickup data.
 */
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

/** Stores the trigger, drop, hover and wobble state of a medal. */
struct CMedal : CBody {
    Uint8 mHasNode;
    Uint8 mIs3d;
    Uint8 mDropping;
    Uint8 mDropForever;
    Uint8 mHoverHeight;
    Uint16 mNodeIndex;
    Sint32 mGroundY;
    CVector mOrgPos;
    Uint16 mT;
    Uint16 mMaxWobbleAmplitude;
    Uint16 mWobbleAmplitude;
    Uint16 mWobbleSpeed;
    Uint16 mLifetime;

    CMedal(EMedalType t, const CVector &Pos, const CVector &Vel);
    virtual ~CMedal();
    virtual void DeleteStuff();
    void DoPhysics();
    virtual void AI();
};

/** Read one packed word for the scalar GTE transfer macros. */
#define MEDAL_PACKED_WORD(value, index) \
    ((const Sint32 *)&(value))[index]

/**
 * Initializes a hovering medal. The signature and body are inferred from
 * the demo symbols and the surviving Dreamcast implementation.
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
    mFric.Set(5, 5, 5);
    mWobbleSpeed = Rnd(20) + 90;
    mMaxWobbleAmplitude = 50;
    mWobbleAmplitude = 50;
    mRMinor = 300;
    mAngVel.vy = 30;

    InitItem("skmedals");
    switch (t)
    {
    case MEDAL_GOLD:
        mModel = Spool_GetModel(GoldMedalModelChecksum, CurrentMedalsFileRegion);
        break;
    case MEDAL_SILVER:
        mModel = Spool_GetModel(SilverMedalModelChecksum, CurrentMedalsFileRegion);
        break;
    case MEDAL_BRONZE:
        mModel = Spool_GetModel(BronzeMedalModelChecksum, CurrentMedalsFileRegion);
        break;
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
    mPos.vy += (mWobbleAmplitude * SinCosTable[mT & SinCosAngleMask].Sin / ONE) * ONE;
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

    vec.vy = y;
    vec.vx = x;
    vec.vz = z;

    gte_ldrot0(MEDAL_PACKED_WORD(pCurrentCamera->Transform, 0));
    gte_ldrot1(MEDAL_PACKED_WORD(pCurrentCamera->Transform, 1));
    gte_ldrot2(MEDAL_PACKED_WORD(pCurrentCamera->Transform, 2));
    gte_ldrot3(MEDAL_PACKED_WORD(pCurrentCamera->Transform, 3));
    gte_ldrot4(MEDAL_PACKED_WORD(pCurrentCamera->Transform, 4));
    gte_ldvxy0(MEDAL_PACKED_WORD(vec, 0));
    gte_ldvz0(MEDAL_PACKED_WORD(vec, 1));
    gte_mvmva(0, 0, 0, 3, 0);
    gte_stlvnl(&vec2);

    MedalPos.vx = vec2.vx + (pCurrentCamera->Position.vx << 12);
    MedalPos.vy = vec2.vy + (pCurrentCamera->Position.vy << 12);
    MedalPos.vz = vec2.vz + (pCurrentCamera->Position.vz << 12);

    // Only awarded medals have pickups. The caller must exclude MEDAL_NONE.
    switch (t)
    {
    case MEDAL_GOLD:
        Medal = new CPowerUp(PowerUpMedalGold, MedalPos, ZeroVector, 0,
                             PowerUpInfiniteLifetime);
        break;
    case MEDAL_SILVER:
        Medal = new CPowerUp(PowerUpMedalSilver, MedalPos, ZeroVector, 0,
                             PowerUpInfiniteLifetime);
        break;
    case MEDAL_BRONZE:
        Medal = new CPowerUp(PowerUpMedalBronze, MedalPos, ZeroVector, 0,
                             PowerUpInfiniteLifetime);
        break;
    }

    Medal->mWobbleSpeed = PickupWobbleSpeed;
    Medal->mFlags |= M3dItem_Scaled;
    Medal->mScale.Set(Size, Size, Size);
    Medal->mWobbleAmplitude = yvel;
    Medal->mMaxWobbleAmplitude = yvel;

    return Medal;
}
