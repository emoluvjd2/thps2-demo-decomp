// Tape pickups: creating one with its model, hiding it, and removing it.

#include "TYPES.h"
#include "MAIN.h"
#include "OB.h"
#include "M3D.h"
#include "POWERUP.h"
#include "PICKUPS.h"
#include "CAREER.h"
#include "SPOOL.h"
#include "TRIG.h"
#include <LIBGTE.H>
#include "globals.h"
#include "CITEM.h"
#include "CBODY.h"
#include "UTILS.h"
#include "CGLOW.h"
#include "CTAPE.h"

/**
 * Constructs a medal, letter or tape pickup and attaches it to the power-up
 * list. Outside the career, and once the skater has its goal, a letter or tape
 * of a level lives for one frame only. A pickup without a model is hidden.
 *
 * @param PowerupType Pickup type to initialize.
 * @param Pos Initial hover position.
 * @param Pos2 Final interpolation position.
 * @param Size1 Initial scale.
 * @param Size2 Final interpolation scale.
 * @param Vel Initial velocity.
 * @param Flags Construction flags; not read.
 * @param Lifetime Initial lifetime counter.
 */
CTape::CTape(Uint16 PowerupType, const CVector &Pos, const CVector &Pos2, Sint32 Size1, Sint32 Size2, const CVector &Vel, Uint32 Flags, Sint32 Lifetime)
{
    mSize = Size1;
    mSize1 = Size1;
    mSize2 = Size2;
    mVec1 = Pos;
    mVec2 = Pos2;
    mScale.Set(Size1, Size1, Size1);
    mTimer = 0;
    mType = PowerupType;
    mLifetime = Lifetime;
    mTapeNum = 0;
    mSessionTapeNum = 0;
    mOrgPos = Pos;
    mPos = Pos;
    mVel = Vel;
    mFric.Set(PickupFriction, PickupFriction, PickupFriction);
    mAngVel.vy = DEFAULT_ROTSPEED;
    mAcc.vy = 8 * ONE;
    mWobbleSpeed = Rnd(PickupWobbleSpeedRange) + PickupLeastWobbleSpeed;
    mMaxWobbleAmplitude = PickupWobbleAmplitude;
    mWobbleAmplitude = PickupWobbleAmplitude;
    mRMinor = PickupRadius;

    InitItem("items");

    switch (mType)
    {
    case GOLDMEDALPICKUP:
        InitItem("skmedals");
        mIs3d = 1;
        mModel = Spool_GetModel(GOLDMEDALCHECKSUM, CurrentMedalsFileRegion);
        break;

    case SILVERMEDALPICKUP:
        InitItem("skmedals");
        mIs3d = 1;
        mModel = Spool_GetModel(SILVERMEDALCHECKSUM, CurrentMedalsFileRegion);
        break;

    case BRONZEMEDALPICKUP:
        InitItem("skmedals");
        mIs3d = 1;
        mModel = Spool_GetModel(BRONZEMEDALCHECKSUM, CurrentMedalsFileRegion);
        break;

    case TAPEPICKUP:
    case GOTATAPETAPE:
        mAngVel.vy = TapeSpinSpeed;
        mIs3d = 1;
        mModel = Spool_GetModel(MONEY100CHECKSUM, CurrentItemsFileRegion);
        break;
    }

    if (GGame != GAME_CAREER)
    {
        switch (mType)
        {
        case KPICKUP:
        case SPICKUP:
        case APICKUP:
        case EPICKUP:
        case TPICKUP:
        case TAPEPICKUP: mLifetime = 1; break;
        }
    }
    else
    {
        switch (mType)
        {
        case KPICKUP:
        case SPICKUP:
        case APICKUP:
        case EPICKUP:
        case TPICKUP:
            if (Career_GotGoalType(GOAL_LETTERS)) mLifetime = 1;
            break;

        case TAPEPICKUP:
            if (Career_GotGoalType(GOAL_TAPE)) mLifetime = 1;
            break;
        }
    }

    AttachTo(&PowerUpList);
    if (mIs3d == 0) DontDisplay();
}

/** Detaches and destroys a tape pickup and its glow. */
CTape::~CTape()
{
    DeleteFrom(&PowerUpList);
    DeleteStuff();
}

/** Hides a tape from both players and deletes its glow. */
void CTape::DontDisplay()
{
    mFlags |= ITEMFLAGS_INACTIVEINBOTH;
    DeleteStuff();
}

/** Destroys the tape's glow effect. */
void CTape::DeleteStuff()
{
    delete mpGlow;
    mpGlow = 0;
}
