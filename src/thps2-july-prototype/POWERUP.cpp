// POWERUP.cpp -- Power-ups: the SKATE letters, secret tapes, medals and bonus
// pickups lying about a level, and what they do when a skater collects them.

#include "TYPES.h"
#include "POWERUP.h"
#include "PICKUPS.h"
#include "M3D.h"

#include "globals.h"
#include "BIT.h"
#include "MAIN.h"
#include "CITEM.h"
#include "CBIT.h"
#include "CGLOW.h"
#include "LOCALTXT.h"
#include "CPOWERUP.h"
#include "CBRUCE.h"
#include "SFX.h"
#include "OB.h"
#include "MESS.h"
#include "PANEL.h"
#include "SPOOL.h"
#include "TRIG.h"
#include "UTILS.h"
#include "MECHLIST.h"
#include "RCOSSIN.h"
#include "CAREER.h"
#include "STATS.h"
#include "DPQGLOBALS.h"
#include "SCAMERA.h"
#include "CURRENTCAMERA.h"
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"

enum {
    /** How deep the ground below a pickup is looked for, and how often after the first time. */
    GROUND_SEARCH_DEPTH = 8000,
    GROUND_SEARCH_TRIES = 4,
    /** What pulls a pickup down again that was thrown out. */
    POWERUP_GRAVITY = 8 * ONE,
    /** Last frames of a pickup's life, in which it blinks, and those in which it blinks faster. */
    BLINK_TIME = 60,
    FAST_BLINK_TIME = 30,
    /** Turning speed of the cash icons, and of the letters that stand in for goal items. */
    CASH_SPIN_SPEED = 200,
    STAND_IN_SPIN_SPEED = 400,
    /** How near the skater has to come to a tape. */
    TAPE_RADIUS = 500,
    /** Height above the ground at which the shadow of a pickup is gone. */
    SHADOW_REACH = 300,
    /** Size of the shadow on the ground, and what it loses over a height of 128 units. */
    SHADOW_SCALE = 140,
    SHADOW_SHRINK = 60,
    /** Turning speed of the bonus icons. */
    BONUS_SPIN_SPEED = 200,
    /** Pitch of the sound that a bonus makes, by the points it brings. */
    BONUS_100_PITCH = 900,
    BONUS_200_PITCH = 1114,
    BONUS_500_PITCH = 1500
};

/** Upward speed of a pickup that is thrown out. */
enum { HOPUPSPEED = -60 * ONE };

/** All the power-ups in the level. */
CBody *PowerUpList = 0;

/**
 * Initialize a world power-up, select its model, and add it to the active
 * power-up list.
 *
 * @param PowerupType Power-up type; selects the model and item region.
 * @param Pos World position the power-up starts at.
 * @param Vel Initial velocity, unless Flags has the power-up thrown up.
 * @param Flags PFLAG_ bits: thrown up, falling for good, or falling to the
 *              ground.
 * @param Lifetime Frames the power-up stays alive.
 * @param Node Trigger node the power-up was placed by, or PowerUpNoNode.
 */
CPowerUp::CPowerUp(Uint16 PowerupType, const CVector &Pos, const CVector &Vel, Uint32 Flags, Sint32 Lifetime, Sint32 Node)
{
    mTimer = 0;
    mType = PowerupType;
    mHoverHeight = 0;
    mNode = Node;
    mLifetime = Lifetime;
    mOrgPos = Pos;
    mPos = Pos;

    if (Flags & PFLAG_HOPUP)
        mVel.vy = HOPUPSPEED;
    else
        mVel = Vel;

    mFric.Set(PickupFriction, PickupFriction, PickupFriction);
    mAngVel.vy = DEFAULT_ROTSPEED;
    mAcc.vy = POWERUP_GRAVITY;

    mWobbleSpeed = Rnd(PickupWobbleSpeedRange) + PickupLeastWobbleSpeed;
    mMaxWobbleAmplitude = PickupWobbleAmplitude;
    mWobbleAmplitude = PickupWobbleAmplitude;

    if (Flags & PFLAG_DROPFOREVER)
    {
        mDropping = 1;
        mDropForever = 1;
    }
    else if (Flags & PFLAG_DROPONCREATION)
    {
        mDropping = 1;
        mGroundY = Utils_GetGroundHeight(mOrgPos, 0, GROUND_SEARCH_DEPTH);
    }

    mRMinor = PickupRadius;
    ShadowOn();
    mShadowThreshold = SHADOW_REACH;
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
    case SPICKUP:
        mIs3d = 1;
        mModel = Spool_GetModel(SCHECKSUM, CurrentItemsFileRegion);
        break;
    case KPICKUP:
        mIs3d = 1;
        mModel = Spool_GetModel(KCHECKSUM, CurrentItemsFileRegion);
        break;
    case APICKUP:
        mIs3d = 1;
        mModel = Spool_GetModel(ACHECKSUM, CurrentItemsFileRegion);
        break;
    case TPICKUP:
        mIs3d = 1;
        mModel = Spool_GetModel(TCHECKSUM, CurrentItemsFileRegion);
        break;
    case EPICKUP:
        mIs3d = 1;
        mModel = Spool_GetModel(ECHECKSUM, CurrentItemsFileRegion);
        break;
    case LEVELPICKUP:
        // The goal names the model of its items. Without one a letter K stands in.
        {
            mIs3d = 1;
            Uint32 model = Levels[GLevel].Goal[Career_GoalIndex(GOAL_ITEMS)].Number;
            if (model != 0)
            {
                mModel = Spool_GetModel(model, CurrentObjFileRegion);
                mRegion = CurrentObjFileRegion;
            }
            else
            {
                mModel = Spool_GetModel(KCHECKSUM, CurrentItemsFileRegion);
                mAngVel.vy = STAND_IN_SPIN_SPEED;
            }
            break;
        }
    case TAPEPICKUP:
    case GOTATAPETAPE:
        mAngVel.vy = TapeSpinSpeed;
        mIs3d = 1;
        mModel = Spool_GetModel(TAPECHECKSUM, CurrentItemsFileRegion);
        break;
    case BONUSPICKUP100:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(BONUS0CHECKSUM, CurrentItemsFileRegion);
        break;
    case BONUSPICKUP200:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(BONUS1CHECKSUM, CurrentItemsFileRegion);
        break;
    case BONUSPICKUP500:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(BONUS2CHECKSUM, CurrentItemsFileRegion);
        break;
    case MONEYPICKUP20:
        mAngVel.vy = CASH_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(MONEY20CHECKSUM, CurrentItemsFileRegion);
        if (Career_GotMoney(mNode)) mLifetime = 1;
        break;
    case MONEYPICKUP50:
        mAngVel.vy = CASH_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(MONEY50CHECKSUM, CurrentItemsFileRegion);
        if (Career_GotMoney(mNode)) mLifetime = 1;
        break;
    case MONEYPICKUP100:
        mAngVel.vy = CASH_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(MONEY100CHECKSUM, CurrentItemsFileRegion);
        if (Career_GotMoney(mNode)) mLifetime = 1;
        break;
    case WHEELSPICKUP:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(WHEELSCHECKSUM, CurrentItemsFileRegion);
        break;
    case HEADPICKUP:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(HEADCHECKSUM, CurrentItemsFileRegion);
        break;
    case SHOESPICKUP:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(SHOESCHECKSUM, CurrentItemsFileRegion);
        break;
    case TORSOPICKUP:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(TORSOCHECKSUM, CurrentItemsFileRegion);
        break;
    case PANTSPICKUP:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(PANTSCHECKSUM, CurrentItemsFileRegion);
        break;
    case BOARDPICKUP:
        mAngVel.vy = BONUS_SPIN_SPEED;
        mIs3d = 1;
        mModel = Spool_GetModel(BOARDCHECKSUM, CurrentItemsFileRegion);
        break;
    }

    // A pickup of the career is gone in another game, and once its goal is
    // reached. GVideoFlags holds the goals that were reached before the run.
    if (GGame != GAME_CAREER)
    {
        switch (mType)
        {
        case KPICKUP:
        case SPICKUP:
        case APICKUP:
        case EPICKUP:
        case TPICKUP:
        case TAPEPICKUP:
        case MONEYPICKUP20:
        case MONEYPICKUP50:
        case MONEYPICKUP100:
        case LEVELPICKUP: mLifetime = 1; break;
        }
    }
    else
    {
        switch (mType)
        {
        case TAPEPICKUP:
            if (GVideoFlags & VideoTapeTaken) mLifetime = 1;
            break;
        case KPICKUP:
        case SPICKUP:
        case APICKUP:
        case EPICKUP:
        case TPICKUP:
            if (GVideoFlags & VideoLettersTaken) mLifetime = 1;
            break;
        case LEVELPICKUP:
            if (GVideoFlags & VideoItemsTaken) mLifetime = 1;
            break;
        }
    }

    AttachTo(&PowerUpList);
    if (mIs3d == 0) DontDisplay();
}

/**
 * Remove this power-up from the active list and release its display
 * resources.
 */
CPowerUp::~CPowerUp()
{
    DeleteFrom(&PowerUpList);
    DeleteStuff();
}

/**
 * Hide this power-up from both players and release its shadow and glow. A
 * hidden power-up cannot be collected.
 */
void CPowerUp::DontDisplay()
{
    mFlags |= ITEMFLAGS_INACTIVEINBOTH;
    DeleteStuff();
}

/**
 * Set the vertical acceleration and damping shift.
 *
 * @param g  Vertical acceleration in world fixed-point units.
 * @param fric  Vertical velocity damping shift.
 */
void CPowerUp::SetGravity(Sint32 g, Sint32 fric)
{
    mAcc.vy = g;
    mFric.vy = fric;
}

/**
 * Create the effects of a power-up without a model. There are none; this only
 * lets new effects use their cache.
 */
void CPowerUp::CreateBit()
{
    UseCacheForBits = 1;
}

/**
 * Release the shadow and glow owned by this power-up.
 */
void CPowerUp::DeleteStuff()
{
    KillShadow();
    delete mpGlow;
    mpGlow = 0;
}

/**
 * Associate the power-up with a trigger node.
 *
 * @param NodeIndex  Index of the trigger node in OffsetList.
 */
void CPowerUp::SetNode(Sint32 NodeIndex)
{
    mNodeIndex = NodeIndex;
    mHasNode = 1;
}

/** Mark the power-up dead and hide it, once. */
void CPowerUp::Die()
{
    if (!IsDead())
    {
        mCBodyFlags |= CBODY_ZOMBIE;
        DontDisplay();
    }
}

/**
 * Advances rotation, falling and hover motion, then updates the power-up's
 * shadow position, distance, and scale.
 */
void CPowerUp::DoPhysics()
{
    mAngles += mAngVel;
    mAngles.Mask();

    if (mDropping != 0)
    {
        // From NoGroundHeight on, mGroundY counts down the searches that found no ground.
        // After the last one the pickup falls for good.
        if (mDropForever == 0 && mGroundY < 0 && mGroundY >= -GROUND_SEARCH_TRIES)
        {
            if (TTime & 1)
            {
                Sint32 ground = Utils_GetGroundHeight(mOrgPos, 0, GROUND_SEARCH_DEPTH);
                if (ground == NoGroundHeight)
                {
                    mGroundY--;
                    if (mGroundY < -GROUND_SEARCH_TRIES) mDropForever = 1;
                }
                else
                {
                    mGroundY = ground;
                }
            }
        }
        else
        {
            mOrgPos += mVel;
            mVel.vy += mAcc.vy;
            mVel.vy -= mVel.vy >> mFric.vy;
            if (!mDropForever && mGroundY - (mHoverHeight << FRACBITS) < mOrgPos.vy && mVel.vy > 0)
            {
                mOrgPos.vy = mGroundY - (mHoverHeight << FRACBITS);
                mVel.Set(0, 0, 0);
                mDropping = 0;
            }
            mPos = mOrgPos;
        }
    }
    else
    {
        mPos = mOrgPos;
        // Truncate the wobble to whole units before adding it in fixed point.
        mPos.vy += (mWobbleAmplitude * Sine(mT) / ONE) << FRACBITS;
        mT += mWobbleSpeed;
    }

    // Keep to a place in front of the camera.
    if (mCameraPos.vz != 0)
    {
        VECTOR turned;
        SVECTOR offset;

        copyVector(&offset, &mCameraPos);

        gte_ldrot0(PACKED_WORD(pCurrentCamera->Transform, 0));
        gte_ldrot1(PACKED_WORD(pCurrentCamera->Transform, 1));
        gte_ldrot2(PACKED_WORD(pCurrentCamera->Transform, 2));
        gte_ldrot3(PACKED_WORD(pCurrentCamera->Transform, 3));
        gte_ldrot4(PACKED_WORD(pCurrentCamera->Transform, 4));
        gte_ldvxy0(PACKED_WORD(offset, 0));
        gte_ldvz0(PACKED_WORD(offset, 1));
        gte_mvmva(0, 0, 0, 3, 0);
        gte_stlvnl(&turned);

        mOrgPos.vx = mPos.vx = turned.vx + (pCurrentCamera->Position.vx << FRACBITS);
        mOrgPos.vy = mPos.vy = turned.vy + (pCurrentCamera->Position.vy << FRACBITS);
        mOrgPos.vz = mPos.vz = turned.vz + (pCurrentCamera->Position.vz << FRACBITS);
    }

    mShadowPos = mOrgPos;
    mShadowPos.vy = mGroundY;
    mShadowDist = (mGroundY - mPos.vy) >> FRACBITS;
    if (mShadowDist != 0)
    {
        mShadowScale = SHADOW_SCALE - mShadowDist * SHADOW_SHRINK / 128;
    }
    else
    {
        mShadowScale = 0;
    }
}

/**
 * Age the pickup. In the last frames of its life it blinks and bobs less and less; at the
 * end it dies.
 */
void CPowerUp::CheckAge()
{
    mTimer++;

    if (mLifetime == PowerUpInfiniteLifetime) return;

    if (mLifetime != 0) mLifetime--;

    if (mLifetime < BLINK_TIME) mWobbleAmplitude = mMaxWobbleAmplitude * mLifetime / BLINK_TIME;

    if (mLifetime > FAST_BLINK_TIME && mLifetime < BLINK_TIME)
    {
        if (TTime & 2)
            Show();
        else
            DontDisplay();
    }

    if (mLifetime <= FAST_BLINK_TIME)
    {
        if (TTime & 1)
            Show();
        else
            DontDisplay();
    }

    if (mLifetime == 0)
    {
        Die();
    }
}

/**
 * Give a skater what the pickup is worth, and take the pickup away. A letter or a tape is
 * taken in a bail too, any other pickup is not. The links of its node get their pulse in
 * any case.
 *
 * @param pMech  Skater collecting the pickup.
 */
void CPowerUp::TakeEffect(CBruce *pMech)
{
    if (GNumberOfPlayers != 1 && pMech == MechList)
    {
        if (mFlags & ITEMFLAGS_INACTIVE2) return;
    }
    else if (mFlags & ITEMFLAGS_INACTIVE)
    {
        return;
    }

    Sint32 HadEffect = 0;
    Sint32 sound = 0;
    switch (mType)
    {
    case KPICKUP:
    case SPICKUP:
    case APICKUP:
    case EPICKUP:
    case SMALLHEALTH:
    case TPICKUP:
    case TAPEPICKUP:
    {
        HadEffect = 1;
        Mess_DeleteAll();

        char *pMess = 0;
        switch (mType)
        {
        case SPICKUP:
            SFX_PlayX(SND_COLLECT79, NormalSoundVolume, 0);
            if (!Panel_Letter(SKATE_LETTER_S)) pMess = GameText.pSPickup;
            break;
        case KPICKUP:
            SFX_PlayX(SND_COLLECT79, NormalSoundVolume, 0);
            if (!Panel_Letter(SKATE_LETTER_K)) pMess = GameText.pKPickup;
            break;
        case APICKUP:
            SFX_PlayX(SND_COLLECT79, NormalSoundVolume, 0);
            if (!Panel_Letter(SKATE_LETTER_A)) pMess = GameText.pAPickup;
            break;
        case TPICKUP:
            SFX_PlayX(SND_COLLECT79, NormalSoundVolume, 0);
            if (!Panel_Letter(SKATE_LETTER_T)) pMess = GameText.pTPickup;
            break;
        case EPICKUP:
            SFX_PlayX(SND_COLLECT79, NormalSoundVolume, 0);
            if (!Panel_Letter(SKATE_LETTER_E)) pMess = GameText.pEPickup;
            break;
        case TAPEPICKUP:
            Career_GiveGoalType(GOAL_TAPE);
            pMess = 0;
            break;
        }

        if (pMess) Mess_Message(pMess, Messprog_Zoom, 1, 0, 0);
        break;
    }

    case BONUSPICKUP100:
    case BONUSPICKUP200:
    case BONUSPICKUP500:
    case MONEYPICKUP20:
    case MONEYPICKUP50:
    case MONEYPICKUP100:
    case WHEELSPICKUP:
    case HEADPICKUP:
    case SHOESPICKUP:
    case TORSOPICKUP:
    case PANTSPICKUP:
    case BOARDPICKUP:
    case LEVELPICKUP:
        if (!pMech->mInBail)
        {
            HadEffect = 1;
            if (pMech->mPhysicsState == PHYSICS_ON_GROUND) pMech->Trick_TakeOff();

            Sint32 Pong;
            if (mType == LEVELPICKUP)
                Pong = SFX_PlayX(SND_LEVELPICKUP, NormalSoundVolume, 0);
            else
                Pong = SFX_PlayX(SND_COLLECT56, NormalSoundVolume, 0);
            switch (mType)
            {
            case BONUSPICKUP100:
                pMech->Trick_Trick(GameText.pBonus100, -100, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_100_PITCH);
                break;
            case BONUSPICKUP200:
                pMech->Trick_Trick(GameText.pBonus200, -200, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            case BONUSPICKUP500:
                pMech->Trick_Trick(GameText.pBonus500, -500, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_500_PITCH);
                break;
            case MONEYPICKUP20:
                pMech->Trick_Trick(GameText.pCash20, -100, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_100_PITCH);
                Career_GiveMoney(mNode, 20);
                break;
            case MONEYPICKUP50:
                pMech->Trick_Trick(GameText.pCash50, -200, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                Career_GiveMoney(mNode, 50);
                break;
            case MONEYPICKUP100:
                pMech->Trick_Trick(GameText.pCash100, -500, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_500_PITCH);
                Career_GiveMoney(mNode, 100);
                break;
            case WHEELSPICKUP:
                // A mistake of the original: -2 instead of SpinNone, so this one can show half turns.
                pMech->Trick_Trick("Roll Another", -200, -2);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            case HEADPICKUP:
                pMech->Trick_Trick("You got head - excellent", -200, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            case SHOESPICKUP:
                pMech->Trick_Trick("Gotta be the shoes", -200, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            case TORSOPICKUP:
                pMech->Trick_Trick("You'll look fly in this", -200, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            case PANTSPICKUP:
                pMech->Trick_Trick("Change yo pants!", -200, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            case BOARDPICKUP:
                pMech->Trick_Trick("I'm Board", -200, SpinNone);
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            case LEVELPICKUP:
                Career_GetLevelPickup();
                SFX_SetVoicePitch(Pong, BONUS_200_PITCH);
                break;
            }

            if (pMech->mPhysicsState == PHYSICS_ON_GROUND) pMech->Trick_Land();
        }
        break;
    }

    if (mHasNode) Trig_SendPulse(Trig_GetLinksPointer(mNodeIndex));

    if (HadEffect)
    {
        Die();

        // No pickup sets a sound to play here.
        if (sound) SFX_PlayX(sound, NormalSoundVolume, 0);
    }
}

/**
 * Ages the pickup and, while it is shown and no farther from a skater than one can see,
 * runs its physics, creates its glow on demand, and lets the glow swell and shrink; farther
 * away it releases its shadow and glow instead.
 */
void CPowerUp::AI()
{
    CheckAge();

    if (GNumberOfPlayers == 1)
    {
        if (mFlags & ITEMFLAGS_INACTIVE) return;
        if (mPlayerDist > DpqMax)
        {
            DeleteStuff();
            return;
        }
    }
    else
    {
        Sint32 m = ITEMFLAGS_INACTIVEINBOTH;
        if ((mFlags & m) == m) return;

        if (mPlayerDist > DpqMax)
        {
            Uint32 Dist = Utils_CrapDist(MechList->mNextItem->mPos, mPos);
            if (Dist > DpqMax)
            {
                DeleteStuff();
                return;
            }
        }
    }

    DoPhysics();
    if (!mIs3d) CreateBit();

    if (!mpGlow)
    {
        mpGlow = new CGlow(4, 2);
        mpGlow->mSkipTriangles = 1;
        mpGlow->SetCentreRGB(0, 0, 0);
        mpGlow->SetRGB(0, 0, 0);
        mpGlow->SetFringeRGB(1, 0, 0, 0);
        mpGlow->SetRadius(0);
        mpGlow->mProtected = 1;

        switch (mType)
        {
        case GOTATAPETAPE:
            for (Sint32 i = 0; i < mpGlow->mNumSections; i++)
            {
                if (i & 1)
                    mpGlow->SetRadialRGB(i, 96, 96, 0);
                else
                    mpGlow->SetRadialRGB(i, 64, 64, 64);
            }
            mpGlow->SetRGB(32, 0, 0);
            mpGlow->SetFringeRGB(1, 0, 0, 0);
            mGlowRadiusOrg = 10;
            mGlowRadiusAmp = 3;
            break;

        case KPICKUP:
        case SPICKUP:
        case APICKUP:
        case EPICKUP:
        case TPICKUP:
            for (Sint32 i = 0; i < mpGlow->mNumSections; i++)
            {
                if (i & 1)
                    mpGlow->SetRadialRGB(i, 0, 0, 96);
                else
                    mpGlow->SetRadialRGB(i, 0, 0, 0);
            }
            mpGlow->SetRGB(0, 0, 0);
            mpGlow->SetFringeRGB(1, 0, 0, 0);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;

        case TAPEPICKUP:
            for (Sint32 i = 0; i < mpGlow->mNumSections; i++)
            {
                if (i & 1)
                    mpGlow->SetRadialRGB(i, 96, 96, 0);
                else
                    mpGlow->SetRadialRGB(i, 64, 64, 64);
            }
            mpGlow->SetRGB(0, 0, 0);
            mpGlow->SetFringeRGB(1, 0, 0, 0);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;

        case BONUSPICKUP100:
            mpGlow->SetFringeRGB(0, 48, 48, 0);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;

        case BONUSPICKUP200:
            mpGlow->SetFringeRGB(0, 64, 32, 8);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;

        case BONUSPICKUP500:
            mpGlow->SetFringeRGB(0, 48, 0, 0);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;
        }
    }

    mpGlow->SetPos(mPos);
    Sint32 m = TTime * 150;
    Sint32 width = mGlowRadiusOrg + mGlowRadiusAmp * Sine(m) / ONE;
    mpGlow->SetFringeWidth(0, width);
    mpGlow->SetFringeWidth(1, width);
}

/**
 * Allocate and construct one world power-up.
 *
 * @param Type  Power-up type.
 * @param Pos  World position the power-up starts at.
 * @param Flags  Bits of PowerUpCreationFlag.
 * @param LifeTime  Number of frames to keep the pickup alive.
 * @param Node  Trigger node the power-up was placed by, or PowerUpNoNode.
 * @return The new power-up.
 */
CPowerUp *PowerUp_Create(Uint16 Type, const CVector &Pos, Uint32 Flags, Sint32 LifeTime, Sint32 Node)
{
    CVector Vel;
    setVector(&Vel, 0, 0, 0);

    return new CPowerUp(Type, Pos, Vel, Flags, LifeTime, Node);
}
