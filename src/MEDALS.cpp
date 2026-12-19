// Medal pickups: the medal body's hover wobble, and creating a medal at a
// position relative to the camera.

#include "globals.h"
#include "OB.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "SCAMERA.h"
#include "CBODY.h"
#include "CPOWERUP.h"
#include "POWERUP.h"
#include "CAREER.h"
#include "SLIGHT.h"
#include "MEDALS.h"
#include "RCOSSIN.h"
#include "CURRENTCAMERA.h"
#include "ZEROVECTOR.h"

struct CMedal;
struct CPowerUp;
struct SLight;

enum MedalPowerUpType {
    MedalPowerUpGold = 0x664,
    MedalPowerUpSilver = 0x665,
    MedalPowerUpBronze = 0x666
};

enum MedalCreationConstant {
    MedalItemVisible = 0x200,
    MedalInfiniteLifetime = 0xFFFF,
    MedalWobbleSpeed = 80
};

/** A medal body: its trigger node, drop and hover state, and its wobble. */
struct CMedal : CBody {
    unsigned char mHasNode;
    unsigned char mIs3d;
    unsigned char mDropping;
    unsigned char mDropForever;
    unsigned char mHoverHeight;
    unsigned short mNodeIndex;
    int mGroundY;
    CVector mOrgPos;
    unsigned short mT;
    unsigned short mMaxWobbleAmplitude;
    unsigned short mWobbleAmplitude;
    unsigned short mWobbleSpeed;
    unsigned short mLifetime;

    virtual ~CMedal();
    virtual void DeleteStuff();
    void DoPhysics();
    virtual void AI();
};

// Externals

/** Read one packed word for the scalar GTE transfer macros. */
#define MEDAL_PACKED_WORD(value, index) \
    ((int *)&(value))[index]

/**
 * Cool white light used by the medal pickup model.
 */
SLight Medal_DefaultLight = {
    {
        {0, 4096, 0},
        {0, -4096, 0},
        {0, 0, 4096},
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

/**
 * Releases medal-owned state before destroying the CBody base.
 */
CMedal::~CMedal()
{
    DeleteStuff();
}

/** Releases a medal's own resources; a medal has none, so this does nothing. */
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
 * @param t Medal color/model to create.
 * @param x Camera-relative X coordinate.
 * @param y Camera-relative Y coordinate.
 * @param z Camera-relative Z coordinate.
 * @param Size Uniform pickup scale.
 * @param yvel Initial and maximum wobble amplitude.
 * @return The initialized power-up.
 */
CPowerUp *Medal_Create(EMedalType t, int x, int y, int z, int Size, int yvel)
{
    SVECTOR vec;
    VECTOR vec2;
    CVector MedalPos;
    CPowerUp *Medal;

    vec.vy = y;
    vec.vx = x;
    vec.vz = z;

    {
        SCamera *camera = pCurrentCamera;
        gte_ldrot0(MEDAL_PACKED_WORD(camera->Transform, 0));
        gte_ldrot1(MEDAL_PACKED_WORD(camera->Transform, 1));
        gte_ldrot2(MEDAL_PACKED_WORD(camera->Transform, 2));
        gte_ldrot3(MEDAL_PACKED_WORD(camera->Transform, 3));
        gte_ldrot4(MEDAL_PACKED_WORD(camera->Transform, 4));
    }
    gte_ldvxy0(MEDAL_PACKED_WORD(vec, 0));
    gte_ldvz0(MEDAL_PACKED_WORD(vec, 1));
    gte_mvmva(0, 0, 0, 3, 0);
    gte_stlvnl(&vec2);

    {
        SCamera *camera = pCurrentCamera;
        MedalPos.vx = vec2.vx + (camera->Position.vx << 12);
        MedalPos.vy = vec2.vy + (camera->Position.vy << 12);
        MedalPos.vz = vec2.vz + (camera->Position.vz << 12);
    }

    if (t == MEDAL_SILVER)
    {
        goto make_silver;
    }
    if (t < 7)
    {
        if (t == MEDAL_GOLD)
        {
            goto make_gold;
        }
        goto init_medal;
    }
    if (t == MEDAL_BRONZE)
    {
        goto make_bronze;
    }
    goto init_medal;

make_gold:
    Medal = new CPowerUp(MedalPowerUpGold, MedalPos, ZeroVector, 0,
                         MedalInfiniteLifetime);
    goto init_medal;

make_silver:
    Medal = new CPowerUp(MedalPowerUpSilver, MedalPos, ZeroVector, 0,
                         MedalInfiniteLifetime);
    goto init_medal;

make_bronze:
    Medal = new CPowerUp(MedalPowerUpBronze, MedalPos, ZeroVector, 0,
                         MedalInfiniteLifetime);

init_medal:
    Medal->mWobbleSpeed = MedalWobbleSpeed;
    short scale = Size;
    Uint16 flags = Medal->mFlags;
    Medal->mScale.vx = scale;
    flags |= MedalItemVisible;
    Medal->mFlags = flags;
    CSVector *MedalScale = &Medal->mScale;
    MedalScale->vy = scale;
    MedalScale->vz = scale;
    Medal->mWobbleAmplitude = yvel;
    Medal->mMaxWobbleAmplitude = yvel;

    return Medal;
}
