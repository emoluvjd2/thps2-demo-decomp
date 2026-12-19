// POWERUP.cpp -- Power-ups: the SKATE letters, secret tapes, medals and bonus
// pickups lying about a level, and what they do when a skater collects them.
// Object: POWERUP.CPP, text 0x8002FB00-0x80030F28

#include "POWERUP.h"
#include "M3D.h"

#include "globals.h"

// Globals
#include "BIT.h"

#include "MAIN.h"
#include "globals.h"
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

struct CQuadBit;
struct SLight;
struct CBit;

/** Power-up type values. */
enum PowerUpType {
    PowerUpLetterK = 4,
    PowerUpLetterS = 5,
    PowerUpLetterA = 6,
    PowerUpLetterE = 10,
    PowerUpSpecial14 = 14,
    PowerUpLetterT = 15,
    PowerUpSecretTape = 16,
    PowerUpSpecial18 = 18,
    PowerUpTypeBonus100 = 21,
    PowerUpTypeBonus200 = 22,
    PowerUpTypeBonus500 = 23,
    PowerUpTypeBonus20Spot = 24,
    PowerUpTypeBonusFifty = 25,
    PowerUpTypeBonusRich = 26,
    PowerUpTypeBonusRollAgain = 27,
    PowerUpTypeBonusHead = 28,
    PowerUpTypeBonusShoes = 29,
    PowerUpTypeBonusFly = 30,
    PowerUpTypeBonusPants = 31,
    PowerUpTypeBonusBoard = 32,
    PowerUpMedalA = 0x664,
    PowerUpMedalB = 0x665,
    PowerUpMedalC = 0x666
};

enum PowerUpConstant {
    PowerUpPickupVolume = 0x2000,
    PowerUpLetterSound = 0x14,
    PowerUpBonusSound = 0x12,
    PowerUpInfiniteLifetime = 0xFFFF,
    PowerUpDisplayDistance = 8000
};

// Externals

// Globals
CBody *PowerUpList = 0;

// Functions

/**
 * Initialize a world power-up, select its model, and add it to the active
 * power-up list.
 *
 * Address:   0x8002FB00
 *
 * @param PowerupType Power-up type; selects the model and item region.
 * @param Pos World position the power-up starts at.
 * @param Vel Initial velocity, unless Flags requests the drop velocity.
 * @param Flags PowerUp* behaviour flags (drop velocity, drop forever, drop to
 *              ground).
 * @param Lifetime Frames the power-up stays alive.
 */
CPowerUp::CPowerUp(unsigned short PowerupType, const CVector &Pos, const CVector &Vel,
                   unsigned int Flags, int Lifetime)
{
    mTimer = 0;
    mType = PowerupType;
    mHoverHeight = 0;
    mLifetime = Lifetime;
    mOrgPos = Pos;
    mPos = Pos;

    if (Flags & PowerUpUseDropVelocity)
        mVel.vy = -(60 << 12);
    else
        mVel = Vel;

    mFric.Set(5, 5, 5);
    mAngVel.vy = 100;
    mAcc.vy = 8 << 12;

    mWobbleSpeed = Rnd(20) + 90;
    mMaxWobbleAmplitude = 50;
    mWobbleAmplitude = 50;

    if (Flags & PowerUpDropForever)
    {
        mDropping = 1;
        mDropForever = 1;
    }
    else if (Flags & PowerUpDropToGround)
    {
        mDropping = 1;
        mGroundY = Utils_GetGroundHeight(mOrgPos, 0, PowerUpDisplayDistance);
    }

    mRMinor = 300;
    ShadowOn();
    mShadowThreshold = 300;
    InitItem("items");

    switch (mType)
    {
    case PowerUpMedalA:
        InitItem("skmedals");
        mIs3d = 1;
        mModel = Spool_GetModel(0x54636518, CurrentMedalsFileRegion);
        break;
    case PowerUpMedalB:
        InitItem("skmedals");
        mIs3d = 1;
        mModel = Spool_GetModel(0xBA6D0434, CurrentMedalsFileRegion);
        break;
    case PowerUpMedalC:
        InitItem("skmedals");
        mIs3d = 1;
        mModel = Spool_GetModel(0x2364558E, CurrentMedalsFileRegion);
        break;
    case PowerUpLetterS:
        mIs3d = 1;
        mModel = Spool_GetModel(0x311D55D4, CurrentItemsFileRegion);
        break;
    case PowerUpLetterK:
        mIs3d = 1;
        mModel = Spool_GetModel(0x2328A71C, CurrentItemsFileRegion);
        break;
    case PowerUpLetterA:
        mIs3d = 1;
        mModel = Spool_GetModel(0x2EBF22CA, CurrentItemsFileRegion);
        break;
    case PowerUpLetterT:
        mIs3d = 1;
        mModel = Spool_GetModel(0x34524351, CurrentItemsFileRegion);
        break;
    case PowerUpLetterE:
        mIs3d = 1;
        mModel = Spool_GetModel(0x29B68A16, CurrentItemsFileRegion);
        break;
    case PowerUpSecretTape:
    case PowerUpSpecial18:
        mAngVel.vy = 150;
        mIs3d = 1;
        mModel = Spool_GetModel(0x7C1B2C4A, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonus100:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x6F0F6B9F, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonus200:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0xF6063A25, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonus500:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x81010AB3, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonus20Spot:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x694ED947, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusFifty:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x260F4F80, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusRich:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0xCC4E141F, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusRollAgain:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x483701E6, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusHead:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x608E06C7, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusShoes:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x10122D2A, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusFly:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0xC12ED64B, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusPants:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x22908B06, CurrentItemsFileRegion);
        break;
    case PowerUpTypeBonusBoard:
        mAngVel.vy = 200;
        mIs3d = 1;
        mModel = Spool_GetModel(0x56891A69, CurrentItemsFileRegion);
        break;
    }

    if (GGame != 1)
    {
        switch (mType)
        {
        case PowerUpLetterK:
        case PowerUpLetterS:
        case PowerUpLetterA:
        case PowerUpLetterE:
        case PowerUpLetterT:
        case PowerUpSecretTape:
            mLifetime = 1;
            break;
        }
    }
    else
    {
        switch (mType)
        {
        case PowerUpLetterS:     GPowS = this; break;
        case PowerUpLetterK:     GPowK = this; break;
        case PowerUpLetterA:     GPowA = this; break;
        case PowerUpLetterT:     GPowT = this; break;
        case PowerUpLetterE:     GPowE = this; break;
        case PowerUpSecretTape:  GPowTape = this; break;
        }
    }

    AttachTo(&PowerUpList);
    if (mIs3d == 0)
        DontDisplay();

}

/**
 * Remove this power-up from the active list and release its display
 * resources.
 *
 * Address:   0x8003018C
 * CPowerUp::~CPowerUp()
 */
CPowerUp::~CPowerUp()
{
    DeleteFrom(&PowerUpList);
    DeleteStuff();
}

/**
 * Mark this power-up unavailable and release its display resources.
 *
 * Address:   0x800301F4
 * CPowerUp::DontDisplay(void)
 */
void CPowerUp::DontDisplay()
{
    Uint16 flags = mFlags;
    flags |= M3dItem_HiddenInBothViews;
    mFlags = flags;
    DeleteStuff();
}

/**
 * Set the vertical acceleration and damping shift.
 *
 * Address:   0x8003022C
 * CPowerUp::SetGravity(int, int)
 *
 * @param g  Vertical acceleration in world fixed-point units.
 * @param fric  Vertical velocity damping shift.
 */
void CPowerUp::SetGravity(int g, int fric)
{
    this->mAcc.vy = g;
    this->mFric.vy = fric;
}

/**
 * Request deferred creation of power-up particle effects.
 *
 * Address:   0x80030238
 * CPowerUp::CreateBit(void)
 */
void CPowerUp::CreateBit()
{
    UseCacheForBits = 1;
}

/**
 * Release the shadow and glow owned by this power-up.
 *
 * Address:   0x8003024C
 * CPowerUp::DeleteStuff(void)
 */
void CPowerUp::DeleteStuff()
{
    KillShadow();
    CGlow *glow = mpGlow;
    if (glow != 0)
    {
        delete glow;
    }
    mpGlow = 0;
}

/**
 * Associate the power-up with a trigger node.
 *
 * Address:   0x8003029C
 * CPowerUp::SetNode(int)
 *
 * @param NodeIndex  Index of the trigger node in OffsetList.
 */
void CPowerUp::SetNode(int NodeIndex)
{
    mNodeIndex = NodeIndex;
    mHasNode = 1;
}

/**
 * Mark the body dead and hide its display resources once.
 *
 * Address:   0x800302AC
 * CPowerUp::Die(void)
 */
void CPowerUp::Die()
{
    if (IsDead() == 0)
    {
        mCBodyFlags |= MarkedDead;
        this->DontDisplay();
    }
}

/**
 * Advances rotation, falling and hover motion, then updates the power-up's
 * shadow position, distance, and scale.
 *
 * Address:   0x800302EC
 * CPowerUp::DoPhysics(void)
 */
void CPowerUp::DoPhysics()
{
    mAngles += mAngVel;
    mAngles.Mask();

    if (mDropping != 0)
    {
        if (mDropForever == 0 && mGroundY < 0 && mGroundY > -5)
        {
            if (TTime & 1)
            {
                int ground = Utils_GetGroundHeight(mOrgPos, 0, PowerUpDisplayDistance);
                if (ground == -1)
                {
                    mGroundY--;
                    if (mGroundY < -4)
                        mDropForever = 1;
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
            if (!mDropForever && mGroundY - (mHoverHeight << 12) < mOrgPos.vy && mVel.vy > 0)
            {
                mOrgPos.vy = mGroundY - (mHoverHeight << 12);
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
        mPos.vy += (mWobbleAmplitude * SinCosTable[mT & SinCosAngleMask].Sin / ONE) * ONE;
        mT += mWobbleSpeed;
    }

    mShadowPos = mOrgPos;
    mShadowPos.vy = mGroundY;
    mShadowDist = (mGroundY - mPos.vy) >> 12;
    if (mShadowDist != 0)
    {
        mShadowScale = 140 - mShadowDist * 60 / 128;
    }
    else
    {
        mShadowScale = 0;
    }
}

/**
 * Age the pickup, animate its expiry blink, and destroy it at zero lifetime.
 *
 * Address:   0x80030530
 * CPowerUp::CheckAge(void)
 */
void CPowerUp::CheckAge()
{
    mTimer++;

    if (mLifetime == PowerUpInfiniteLifetime)
        return;

    if (mLifetime != 0)
        mLifetime--;

    if (mLifetime < 60)
        mWobbleAmplitude = mMaxWobbleAmplitude * mLifetime / 60;

    if (mLifetime > 30 && mLifetime < 60)
    {
        if (TTime & 2)
            mFlags &= ~M3dItem_HiddenInView1;
        else
            DontDisplay();
    }

    if (mLifetime < 31)
    {
        if (TTime & 1)
            mFlags &= ~M3dItem_HiddenInView1;
        else
            DontDisplay();
    }

    if (mLifetime == 0)
    {
        Die();
    }
}

/**
 * Applies a letter, tape or bonus pickup to a skater, then pulses any linked
 * trigger and consumes the pickup if it had an effect.
 *
 * Address:   0x8003068C
 * CPowerUp::TakeEffect(CBruce *)
 *
 * @param pMech  Skater collecting the pickup.
 */
void CPowerUp::TakeEffect(CBruce *pMech)
{
    unsigned short unavailable;
    if (GNumberOfPlayers != 1 && pMech == MechList)
        unavailable = mFlags & M3dItem_HiddenInView2;
    else
        unavailable = mFlags & M3dItem_HiddenInView1;

    int HadEffect = 0;
    if (unavailable)
        return;

    int sound = 0;
    switch (mType)
    {
    case PowerUpLetterK:
    case PowerUpLetterS:
    case PowerUpLetterA:
    case PowerUpLetterE:
    case PowerUpSpecial14:
    case PowerUpLetterT:
    case PowerUpSecretTape:
    {
        HadEffect = 1;
        Mess_DeleteAll();

        char *pMess = 0;
        switch (mType)
        {
        case PowerUpLetterS:
            SFX_PlayX(PowerUpLetterSound, PowerUpPickupVolume, 0);
            if (!Panel_Letter(0))
                pMess = GameText.pSPickup;
            break;
        case PowerUpLetterK:
            SFX_PlayX(PowerUpLetterSound, PowerUpPickupVolume, 0);
            if (!Panel_Letter(1))
                pMess = GameText.pKPickup;
            break;
        case PowerUpLetterA:
            SFX_PlayX(PowerUpLetterSound, PowerUpPickupVolume, 0);
            if (!Panel_Letter(2))
                pMess = GameText.pAPickup;
            break;
        case PowerUpLetterT:
            SFX_PlayX(PowerUpLetterSound, PowerUpPickupVolume, 0);
            if (!Panel_Letter(3))
                pMess = GameText.pTPickup;
            break;
        case PowerUpLetterE:
            SFX_PlayX(PowerUpLetterSound, PowerUpPickupVolume, 0);
            if (!Panel_Letter(4))
                pMess = GameText.pEPickup;
            break;
        case PowerUpSecretTape:
            Panel_Tape(3);
            pMess = 0;
            break;
        }

        if (pMess)
            Mess_Message(pMess, Messprog_Zoom, 1, 0, 0);
        break;
    }

    case PowerUpTypeBonus100:
    case PowerUpTypeBonus200:
    case PowerUpTypeBonus500:
    case PowerUpTypeBonus20Spot:
    case PowerUpTypeBonusFifty:
    case PowerUpTypeBonusRich:
    case PowerUpTypeBonusRollAgain:
    case PowerUpTypeBonusHead:
    case PowerUpTypeBonusShoes:
    case PowerUpTypeBonusFly:
    case PowerUpTypeBonusPants:
    case PowerUpTypeBonusBoard:
    {
        if (pMech->mInBail)
            break;

        HadEffect = 1;
        if (pMech->mPhysicsState == 0)
            pMech->Trick_TakeOff();

        int Pong = SFX_PlayX(PowerUpBonusSound, PowerUpPickupVolume, 0);
        switch (mType)
        {
        case PowerUpTypeBonus100:
            pMech->Trick_Trick("Bonus 100", -100, 2);
            SFX_SetVoicePitch(Pong, 900);
            break;
        case PowerUpTypeBonus200:
            pMech->Trick_Trick("Bonus 200", -200, 2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        case PowerUpTypeBonus500:
            pMech->Trick_Trick("Bonus 500", -500, 2);
            SFX_SetVoicePitch(Pong, 1500);
            break;
        case PowerUpTypeBonus20Spot:
            pMech->Trick_Trick("20 Spot", -100, 2);
            SFX_SetVoicePitch(Pong, 900);
            break;
        case PowerUpTypeBonusFifty:
            pMech->Trick_Trick("Fitty Bucks", -200, 2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        case PowerUpTypeBonusRich:
            pMech->Trick_Trick("100 Bucks! You're rich!", -500, 2);
            SFX_SetVoicePitch(Pong, 1500);
            break;
        case PowerUpTypeBonusRollAgain:
            pMech->Trick_Trick("Roll Another", -200, -2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        case PowerUpTypeBonusHead:
            pMech->Trick_Trick("You got head - excellent", -200, 2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        case PowerUpTypeBonusShoes:
            pMech->Trick_Trick("Gotta be the shoes", -200, 2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        case PowerUpTypeBonusFly:
            pMech->Trick_Trick("You'll look fly in this", -200, 2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        case PowerUpTypeBonusPants:
            pMech->Trick_Trick("Change yo pants!", -200, 2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        case PowerUpTypeBonusBoard:
            pMech->Trick_Trick("I'm Board", -200, 2);
            SFX_SetVoicePitch(Pong, 1114);
            break;
        }

        if (pMech->mPhysicsState == 0)
            pMech->Trick_Land();
        break;
    }
    }

    if (mHasNode)
        Trig_SendPulse(Trig_GetLinksPointer(mNodeIndex));

    if (HadEffect)
    {
        Die();

        if (sound)
            SFX_PlayX(0, PowerUpPickupVolume, 0);
    }
}

/**
 * Ages the pickup and, while it is available and within range of a skater,
 * runs its physics, creates its glow on demand, and animates the glow's
 * fringe width; out of range it releases its shadow and glow instead.
 *
 * Address:   0x80030AAC
 * CPowerUp::AI(void)
 */
void CPowerUp::AI()
{
    CheckAge();

    if (GNumberOfPlayers == 1)
    {
        if (mFlags & M3dItem_HiddenInView1)
            return;
        if (mPlayerDist > PowerUpDisplayDistance)
        {
            DeleteStuff();
            return;
        }
    }
    else
    {
        if ((mFlags & M3dItem_HiddenInBothViews) ==
            M3dItem_HiddenInBothViews)
            return;

        if (mPlayerDist > PowerUpDisplayDistance &&
            Utils_CrapDist(
                MechList->mNextItem->mPos,
                mPos) > PowerUpDisplayDistance)
        {
            DeleteStuff();
            return;
        }
    }

    DoPhysics();
    if (!mIs3d)
        CreateBit();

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
        case PowerUpSpecial18:
            for (int i = 0; i < mpGlow->mNumSections; i++)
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

        case PowerUpLetterK:
        case PowerUpLetterS:
        case PowerUpLetterA:
        case PowerUpLetterE:
        case PowerUpLetterT:
            for (int i = 0; i < mpGlow->mNumSections; i++)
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

        case PowerUpSecretTape:
            for (int i = 0; i < mpGlow->mNumSections; i++)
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

        case PowerUpTypeBonus100:
            mpGlow->SetFringeRGB(0, 48, 48, 0);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;

        case PowerUpTypeBonusFifty:
            mpGlow->SetFringeRGB(0, 48, 48, 0);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;

        case PowerUpTypeBonus200:
        case PowerUpTypeBonusRich:
            mpGlow->SetFringeRGB(0, 64, 32, 8);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;

        case PowerUpTypeBonus500:
        case PowerUpTypeBonus20Spot:
            mpGlow->SetFringeRGB(0, 48, 0, 0);
            mGlowRadiusOrg = 60;
            mGlowRadiusAmp = 10;
            break;
        }
    }

    mpGlow->SetPos(mPos);
    int m = TTime * 150;
    int width = mGlowRadiusOrg +
                mGlowRadiusAmp * SinCosTable[m & SinCosAngleMask].Sin / ONE;
    mpGlow->SetFringeWidth(0, width);
    mpGlow->SetFringeWidth(1, width);
}

/**
 * Allocate and construct one world power-up.
 *
 * Address:   0x80030F28
 * PowerUp_Create(unsigned short, const CVector &, unsigned int, int, CVector &)
 *
 * @param Type  Power-up type.
 * @param Pos  World position the power-up starts at.
 * @param Flags  PowerUp* behaviour flags.
 * @param LifeTime  Number of frames to keep the pickup alive.
 * @param Vel  Initial velocity for a moving pickup.
 * @return The constructed power-up, or null when allocation fails.
 */
CPowerUp *PowerUp_Create(unsigned short Type, const CVector &Pos,
                         unsigned int Flags, int LifeTime, CVector &Vel)
{
    return new CPowerUp(Type, Pos, Vel, Flags, LifeTime);
}
