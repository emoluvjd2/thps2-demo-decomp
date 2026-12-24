// Scripted and physics-driven environmental platforms.

#include "TYPES.h"
#include "PLATFORM.h"
#include "CPLATFORM.h"
#include "MAIN.h"
#include "MECH.h"
#include "PHYSICS.h"
#include "SFX.h"
#include "OB.h"
#include "SPOOL.h"
#include "globals.h"
#include "CITEM.h"
#include "CBODY.h"
#include "M3D.h"
#include "M3DZONE.h"
#include "MIPS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "SMODEL.h"
#include "MODELBOUNDS.h"
#include "PSXREGION.h"
#include "M3DCOLIJ.h"

#include "CBRUCE.h"

#include "SHATTER.h"
#include "TRIG.h"
#include "TRIGOBJECT.h"
#include "UTILS.h"
#include "BODYLISTS.h"
#include "MECHLIST.h"
#include "GLEVEL.h"
#include "CURRENTOBJFILE.h"
#include "M3DMATHS.h"
#include "CVECTOROPS.h"

/** File-local input snapshot, distinct from the inherited CBaddy member. */
static Uint16 mInputFlagsCopy;

/** Return the unsigned magnitude of a signed fixed-angle component. */
static inline Sint32 AngleMagnitude(Sint16 angle)
{
    Sint32 value = angle;
    Sint32 sign = value >> 31;
    return (value ^ sign) - sign;
}

/** Return the unsigned magnitude of a signed fixed-point component. */
static inline Sint32 VectorMagnitude(Sint32 value)
{
    Sint32 sign = value >> 31;
    return (value ^ sign) - sign;
}

/** View the item base through SHATTER's opaque public type. */
static inline Item *PlatformShatterItem(CItem &item)
{
    return (Item *)&item;
}

/** Align serialized script data to its next 32-bit word boundary. */
#define PLATFORM_ALIGNED_SCRIPT(type, script)                                \
    ((type *)(((Sint32)(script) + 3) & ~3))

/** Script opcodes handled directly by CPlatform. */
enum PlatformCommand {
    PlatformCommandDie = 0x4205,
    PlatformCommandMoveTo = 0x4220,
    PlatformCommandMoveToNode = 0x4221,
    PlatformCommandMoveRelative = 0x4222,
    PlatformCommandWaitUntilTrodUpon = 0x4300,
    PlatformCommandShatter = 0x4301,
    PlatformCommandSetBoundingBox = 0x4302,
    PlatformCommandSetBruceHealthAdjust = 0x4303,
    PlatformCommandScale = 0x4304,
    PlatformCommandSetCollision = 0x4305,
    PlatformCommandScaleX = 0x4306,
    PlatformCommandScaleY = 0x4307,
    PlatformCommandScaleZ = 0x4308,
    PlatformCommandSetBounceType = 0x4309,
    PlatformCommandPlayLoopingSound = 0x4507,
    PlatformCommandPlayPositionalLoopingSound = 0x4508,
    PlatformCommandStopLoopingSound = 0x4509,
};

/** Script variables owned by CPlatform rather than its CBaddy base. */
enum PlatformVariable {
    PlatformVariableAngularVelocity = 0x2127,
    PlatformVariableAngularAcceleration = 0x2128,
    PlatformVariableApplyGravity = 0x2123,
    PlatformVariableModelIndex = 0x2124,
    PlatformVariableModelChecksum = 0x212F,
    PlatformVariableVelocity = 0x2134,
    PlatformVariableAngles = 0x2137,
    PlatformVariableNotTrodUponTimer = 0x2200,
};

/** Platform-owned state bits stored in CBaddy::mSpecificFlags. */
enum PlatformStateFlag {
    PlatformMovingToTarget = 1 << 0,
    PlatformHasBoundingBox = 1 << 2,
    PlatformBounceEnabled = 1 << 4,
    PlatformBouncing = 1 << 5,
};

/** CItem flags manipulated by platform construction and script commands. */
enum PlatformItemFlag {
    PlatformItemCollision = 1 << 3,
    PlatformItemEnvironmental = 1 << 8,
};

/** Fixed platform dimensions and initial gameplay values. */
enum PlatformConstant {
    PlatformFractionBits = 12,
    PlatformFixedOne = 1 << PlatformFractionBits,
    PlatformHalfTurn = PlatformFixedOne / 2,
    PlatformQuarterTurn = PlatformFixedOne / 4,
    PlatformEighthTurn = PlatformFixedOne / 8,
    PlatformAngleMask = PlatformFixedOne - 1,
    PlatformOrthogonalAngleMask = 3 * PlatformQuarterTurn,
    PlatformGravityPerFrame = 8 * PlatformFixedOne,
    PlatformSoundVolume = 2 * PlatformFixedOne,
    PlatformVelocityRounding = PlatformFixedOne / 2,
    PlatformTurnNumerator = 2 * PlatformFixedOne - 32,
    PlatformMaxAngularAcceleration = PlatformFixedOne / 16,
    PlatformLowVerticalSpeed = 12 * PlatformFixedOne,
    PlatformSoftBounceVelocity = -32 * PlatformFixedOne,
    PlatformStandardBounceVelocity = -64 * PlatformFixedOne,
    PlatformStrongBounceVelocity = -80 * PlatformFixedOne,
    PlatformCollisionMargin = 20 * PlatformFixedOne,
    PlatformInputSignal = 1 << 0,
    PlatformScriptVariableFlag = 1 << 13,
    PlatformScriptWordMask = (1 << 16) - 1,
    PlatformInitialItemFlags = 0x111,
    PlatformDefaultMoveSpeed = 32,
};

/**
 * Build and initialize a platform from its serialized trigger-node data.
 *
 * @param p_info Cursor into the platform's initialization record.
 * @param node_index Index of the platform's trigger node in OffsetList.
 */
CPlatform::CPlatform(Sint16 *p_info, Sint32 node_index)
{
    mpCreatedByPlayer = pCurrentPlayer;
    InitItem(pCurrentObjFile);
    AttachTo(&EnvironmentalObjectList);
    Uint16 flags = mFlags;
    mType = PlatformObjectType;
    flags |= PlatformInitialItemFlags;
    flags &= ~M3dItem_Super;
    mFlags = flags;
    Sint16 *pos = SquirtPos(p_info);
    Sint16 *angles = SquirtAngles(pos);
    mpScript = (Uint16 *)angles;
    mNode = node_index;
    mLoopingSoundUpdate = -1;
    mBaddyAttributes[0] = PlatformDefaultMoveSpeed;
    mDoScript = 1;
}

/** Detach a platform and stop its looping sound before CBaddy tears it down. */
CPlatform::~CPlatform()
{
    DeleteFrom(&EnvironmentalObjectList);
    if (mLoopingSound)
    {
        SFX_Stop(mLoopingSound);
        mLoopingSound = 0;
    }
}

/**
 * Apply the platform's configured bounce response to a skater.
 *
 * @param pSkater Skater receiving the bounce response.
 * @param Direction Incoming horizontal velocity direction.
 */
void CPlatform::Bounce(CBruce *pSkater, const CVector &Direction)
{
    Sint32 flags = mSpecificFlags;
    if (!(flags & PlatformBounceEnabled))
        return;
    if (flags & PlatformBouncing)
        return;

    CVector Dir = Direction;
    Dir.vy = 0;
    Sint32 Speed = Dir.Length();

    mNumBounces = 0;
    mSpecificFlags |= PlatformBouncing;
    mFlags |= M3dItem_SkipLineCollision;
    mTargetAngles.vy = Rnd(PlatformFixedOne);
    Sint32 randomAngleX = (Rnd(2) << 11) - PlatformQuarterTurn;
    mTargetAngles.vx =
        mAngles.vx + randomAngleX;
    Sint32 randomAngleZ = (Rnd(2) << 11) - PlatformQuarterTurn;
    mTargetAngles.vz =
        mAngles.vz + randomAngleZ;

    switch (mType)
    {
    case 1:
        SFX_PlayX(104, PlatformSoundVolume, 0);
        goto standard_bounce;
    case 3:
        SFX_PlayX(60, PlatformSoundVolume, 0);
    standard_bounce:
        SFX_Grunt(pSkater);
        pSkater->Vibrate(6, 1, 120);

        {
            Sint32 Height = Speed < 40
                ? PlatformSoftBounceVelocity
                : PlatformStandardBounceVelocity;
            if (Speed < 18)
            {
                mTargetAngles.vy =
                    mAngles.vy +
                    Rnd(PlatformQuarterTurn) - PlatformEighthTurn;
                mTargetAngles.vx =
                    (mAngles.vx +
                     PlatformEighthTurn) & PlatformOrthogonalAngleMask;
                mTargetAngles.vz =
                    (mAngles.vz +
                     PlatformEighthTurn) & PlatformOrthogonalAngleMask;
            }

            mVel.Set(Direction.vx, Height, Direction.vz);
        }
        return;

    case 2:
    case 4:
    case 5:
    {
        if (mType == 2)
        {
            Sint32 sound = GLevel == 0 ? Rnd(2) + 83 : 106;
            SFX_PlayX(sound, PlatformSoundVolume, 0);
        }
        else if (mType == 4)
        {
            SFX_Grunt(pSkater);
            SFX_PlayX(82, PlatformSoundVolume, 0);
        }

        pSkater->Vibrate(2, 1, 180);
        mVel.Set(Direction.vx + (Direction.vx >> 1),
                 PlatformStrongBounceVelocity,
                 Direction.vz + (Direction.vz >> 1));

        if (AngleMagnitude(mTargetAngles.vx) == PlatformHalfTurn &&
            mTargetAngles.vz == 0)
        {
            mTargetAngles.vz =
                mAngles.vz;
        }
        if (mTargetAngles.vx == 0)
        {
            if (AngleMagnitude(mTargetAngles.vz) == PlatformHalfTurn)
            {
                mTargetAngles.vx =
                    mAngles.vx;
            }
        }
        return;
    }

    default:
        mVel.Set(Direction.vx, PlatformStandardBounceVelocity, Direction.vz);
        return;
    }
}

/**
 * Advance a bouncing platform: count down its death timer, turn it toward its
 * target angles, apply gravity and friction, and resolve up to three collision
 * bounces per frame.  After 18 bounces it settles and dies ten frames later.
 */
void CPlatform::BouncyAI()
{
    MATRIX m;
    SLineInfo LInfo;
    CVector NewPos;
    CVector NewVel;
    CFriction Fric;
    Sint32 ObjectExtent;

    if (this->mDeathTimer != 0)
    {
        this->mDeathTimer--;
        if (this->mDeathTimer == 0)
        {
            Die();
            return;
        }
    }

    if ((this->mSpecificFlags & PlatformBouncing) == 0)
        return;

    this->mTargetAngles.Mask();

    this->mAngVel.vx =
        (this->mTargetAngles.vx -
        this->mAngles.vx) >> 5;
    this->mAngVel.vy =
        (this->mTargetAngles.vy -
        this->mAngles.vy) >> 5;
    this->mAngVel.vz =
        (this->mTargetAngles.vz -
        this->mAngles.vz) >> 5;
    this->mAngVel.KillSmall();

    if (AngleMagnitude(this->mAngVel.vx) < 40 &&
        VectorMagnitude(this->mTargetAngles.vx -
            this->mAngles.vx) > 40)
    {
        this->mAngVel.vx =
            this->mAngVel.vx < 0 ? -40 : 40;
    }
    if (AngleMagnitude(this->mAngVel.vy) < 40 &&
        VectorMagnitude(this->mTargetAngles.vy -
            this->mAngles.vy) > 40)
    {
        this->mAngVel.vy =
            this->mAngVel.vy < 0 ? -40 : 40;
    }
    if (AngleMagnitude(this->mAngVel.vz) < 40 &&
        VectorMagnitude(this->mTargetAngles.vz -
            this->mAngles.vz) > 40)
    {
        this->mAngVel.vz =
            this->mAngVel.vz < 0 ? -40 : 40;
    }

    this->mAngles += this->mAngVel;
    this->mAngles.Mask();
    M3dMaths_RotMatrixYXZ(
        (SVECTOR *)&this->mAngles,
        &m);

    ObjectExtent =
        (this->mWidth * AngleMagnitude(m.m[1][0]) +
         this->mHeight * AngleMagnitude(m.m[1][1]) +
         this->mDepth * AngleMagnitude(m.m[1][2])) >> 1;

    NewVel = this->mVel;
    NewVel.vy += PlatformGravityPerFrame;
    Fric = CFriction(6, 6, 6);

    NewVel %= Fric;
    NewVel.KillSmall();
    NewPos = operator+(
        this->mPos, NewVel);

    CVector Dir = NewVel;
    Dir.vy = 0;
    Sint32 Speed = Dir.Length();

    for (Sint32 NumChecks = 0; NumChecks < 3; NumChecks++)
    {
        LInfo.StartCoords.vx =
            this->mPos.vx;
        LInfo.StartCoords.vy =
            this->mPos.vy;
        LInfo.StartCoords.vz =
            this->mPos.vz;
        LInfo.EndCoords.vx = NewPos.vx;
        LInfo.EndCoords.vy = NewPos.vy;
        LInfo.EndCoords.vz = NewPos.vz;
        M3dColij_InitLineInfo(&LInfo);
        M3dZone_LineToItem(&LInfo, 1);

        if (LInfo.pItem == 0)
        {
            if (NewVel.vy > 0)
            {
                LInfo.StartCoords.vx = NewPos.vx;
                LInfo.StartCoords.vy = NewPos.vy;
                LInfo.StartCoords.vz = NewPos.vz;
                LInfo.EndCoords = LInfo.StartCoords;
                LInfo.StartCoords.vy -= ObjectExtent;
                LInfo.EndCoords.vy += ObjectExtent;
                M3dColij_InitLineInfo(&LInfo);
                M3dZone_LineToItem(&LInfo, 1);
            }

            if (LInfo.pItem == 0)
            {
                this->mPos =
                    NewPos;
                this->mVel =
                    NewVel;
                break;
            }
        }

        Uint16 NumBounces = this->mNumBounces;
        if (NumBounces < 5)
        {
            switch (this->mType)
            {
            case 1:
                if (Rnd(2) != 0)
                    SFX_PlayX(102, PlatformSoundVolume, 0);
                else
                    SFX_PlayX(103, PlatformSoundVolume, 0);
                break;
            case 3:
                SFX_PlayX(69, PlatformSoundVolume, 0);
                break;
            case 2:
                if (GLevel != 0)
                {
                    if (Rnd(2) != 0)
                        SFX_PlayX(106, PlatformSoundVolume, 0);
                    else
                        SFX_PlayX(107, PlatformSoundVolume, 0);
                }
                else
                {
                    SFX_PlayX(Rnd(2) + 83, PlatformSoundVolume, 0);
                }
                break;
            case 4:
                if (Rnd(2) != 0)
                    SFX_PlayX(80, PlatformSoundVolume, 0);
                else
                    SFX_PlayX(81, PlatformSoundVolume, 0);
                break;
            case 5:
                SFX_PlayX(Rnd(2) + 83, PlatformSoundVolume, 0);
                break;
            default:
                goto no_bounce_sound;
            }
            NumBounces = this->mNumBounces;
        }

    no_bounce_sound:
        CVector Normal;
        Normal.vx = LInfo.Normal.vx;
        Normal.vy = LInfo.Normal.vy;
        Normal.vz = LInfo.Normal.vz;
        this->mNumBounces = NumBounces + 1;

        Sint32 dot = Mips_CVecDotProd(&NewVel, &Normal);
        NewVel.vx -= Mips_FixMul(Normal.vx, dot) << 1;
        NewVel.vy -= Mips_FixMul(Normal.vy, dot) << 1;
        NewVel.vz -= Mips_FixMul(Normal.vz, dot) << 1;

        Fric = CFriction(3, 2, 3);
        if (VectorMagnitude(NewVel.vy) < PlatformLowVerticalSpeed)
        {
            Fric.vy = 0;
            Fric.vx = Fric.vz = 2;
        }
        else
        {
            this->mTargetAngles.vy = Rnd(PlatformFixedOne);

            if (this->mNumBounces == 1)
            {
                this->mTargetAngles.vx +=
                    (Sint16)((Rnd(2) << 11) - PlatformQuarterTurn);
                if ((this->mType == 2 || this->mType == 4) &&
                    ((this->mTargetAngles.vx == PlatformHalfTurn &&
                      this->mTargetAngles.vz == 0) ||
                     (this->mTargetAngles.vx == 0 &&
                      this->mTargetAngles.vz == PlatformHalfTurn)))
                {
                    this->mTargetAngles.vx =
                        (Rnd(2) << 11) - PlatformQuarterTurn;
                }
            }

            if (this->mNumBounces == 1)
            {
                this->mTargetAngles.vz += (Rnd(3) - 1) << 10;
                if ((this->mType == 2 || this->mType == 4) &&
                    ((this->mTargetAngles.vx == PlatformHalfTurn &&
                      this->mTargetAngles.vz == 0) ||
                     (this->mTargetAngles.vx == 0 &&
                      this->mTargetAngles.vz == PlatformHalfTurn)))
                {
                    this->mTargetAngles.vz =
                        (Rnd(2) << 11) - PlatformQuarterTurn;
                }
            }

            if (this->mNumBounces == 1 && Speed < 18)
            {
                this->mTargetAngles.vy =
                    this->mAngles.vy +
                    Rnd(PlatformQuarterTurn) - PlatformEighthTurn;
                this->mTargetAngles.vx =
                    (this->mAngles.vx +
                     PlatformEighthTurn) & PlatformOrthogonalAngleMask;
                this->mTargetAngles.vz =
                    (this->mAngles.vz +
                     PlatformEighthTurn) & PlatformOrthogonalAngleMask;
            }
        }

        NewVel %= Fric;
        NewVel.KillSmall();

        if (this->mNumBounces > 18)
        {
            this->mAngles.vx =
                this->mTargetAngles.vx;
            this->mAngles.vz =
                this->mTargetAngles.vz;
            M3dMaths_RotMatrixYXZ(
                (SVECTOR *)&this->mAngles,
                &m);
            NewVel.vx = NewVel.vy = NewVel.vz = 0;
            this->mDeathTimer = 10;
            this->mSpecificFlags &= ~PlatformBouncing;
            return;
        }

        NewPos.vx = LInfo.Position.vx +
            Mips_FixMul(LInfo.Normal.vx, ObjectExtent);
        NewPos.vy = LInfo.Position.vy +
            Mips_FixMul(LInfo.Normal.vy, ObjectExtent);
        NewPos.vz = LInfo.Position.vz +
            Mips_FixMul(LInfo.Normal.vz, ObjectExtent);
    }

    if (this->mNumBounces > 18)
    {
        NewVel.vx = NewVel.vy = NewVel.vz = 0;
        this->mAngles.vx =
            this->mTargetAngles.vx;
        this->mAngles.vz =
            this->mTargetAngles.vz;
        this->mDeathTimer = 10;
        this->mSpecificFlags &= ~PlatformBouncing;
    }
}

/**
 * Advances scripted platform scale, movement, steering, physics, and sound.
 */
void CPlatform::AI()
{
    if (mScaleXTimer != 0)
    {
        mScaleXTimer--;
        mScale.vx += mScaleXAdjust;
    }
    if (mScaleYTimer != 0)
    {
        mScaleYTimer--;
        mScale.vy += mScaleYAdjust;
    }
    if (mScaleZTimer != 0)
    {
        mScaleZTimer--;
        mScale.vz += mScaleZAdjust;
    }

    mAcc.vx = mAcc.vy = mAcc.vz = 0;
    if (mTrodUpon == 0)
        mNotTrodUponTimer++;

    Uint16 inputFlags = mInputFlags;
    mInputFlagsCopy = inputFlags;
    if (inputFlags & PlatformInputSignal)
    {
        mInputFlags = inputFlags & ~PlatformInputSignal;
        mInputSignal++;
    }

    if ((mSpecificFlags & PlatformBounceEnabled) != 0)
    {
        BouncyAI();
        return;
    }

    if (mDoScript != 0)
    {
        if (mWaitTimer != 0)
            mWaitTimer--;
        else
            CBaddy::ParseScript(mpScript);
    }
    else
    {
        ProcessPattern();
    }

    if ((mSpecificFlags & PlatformMovingToTarget) != 0)
    {
        CVector distance = mPos - mTargetPos;
        Sint32 distanceToTarget = distance.Length();
        Sint32 reachedTarget = !(
            mBaddyAttributes[0] <
            distanceToTarget);
        if (reachedTarget != 0)
        {
            mPos =
                mTargetPos;
            if (mBaddyAttributes[2] < 2)
            {
                mVel.Clear();
            }
            mSpecificFlags &= ~PlatformMovingToTarget;
        }
        else
        {
            Uint16 movementMode =
                mBaddyAttributes[2];
            if (movementMode == 0)
            {
                CSVector ideal_angles;
                Utils_CalcAim(
                    ideal_angles,
                    mPos,
                    mTargetPos);
                Utils_GetVecFromMagDir(
                    mVel,
                    mBaddyAttributes[0],
                    ideal_angles);
            }
            else if (movementMode == 1)
            {
                CSVector ideal_angles;
                Utils_CalcAim(
                    ideal_angles,
                    mPos,
                    mTargetPos);
                Sint32 ang_acc;
                {
                    CVector remaining = mTargetPos - mPos;
                    ang_acc = PlatformTurnNumerator /
                        remaining.Length();
                }
                if (ang_acc < -PlatformMaxAngularAcceleration)
                    ang_acc = -PlatformMaxAngularAcceleration;
                else if (ang_acc > PlatformMaxAngularAcceleration)
                    ang_acc = PlatformMaxAngularAcceleration;
                else if (ang_acc > 0 && ang_acc < 4)
                    ang_acc = 4;
                else if (ang_acc < 0 && ang_acc > -4)
                    ang_acc = -4;

                Utils_TurnTowards(
                    mAngles,
                    mAngVel,
                    mAngAcc,
                    ideal_angles,
                    ang_acc);
                mAngles.vx = 0;
                Utils_GetVecFromMagDir(
                    mAcc,
                    mBaddyAttributes[0],
                    ideal_angles);

                Sint16 roll = 0;
                if ((mSpecificFlags & PlatformBouncing) != 0)
                {
                    roll = (ideal_angles.vy -
                        mAngles.vy) &
                        PlatformAngleMask;
                }
                if (roll > PlatformHalfTurn)
                    roll = roll - PlatformFixedOne;
                if (roll > PlatformQuarterTurn)
                    roll = PlatformQuarterTurn;
                else if (roll < -PlatformQuarterTurn)
                    roll = -PlatformQuarterTurn;

                roll = (-roll >> 1) & PlatformAngleMask;
                Sint16 rolldiff = roll -
                    mAngles.vz;
                if (rolldiff < -PlatformHalfTurn)
                    rolldiff = rolldiff + PlatformFixedOne;
                if (rolldiff > PlatformHalfTurn)
                    rolldiff = rolldiff - PlatformFixedOne;
                if (rolldiff != 0)
                    mAngAcc.vz =
                        rolldiff >> 3;
                else
                    mAngVel.vz = 0;
            }
            else if (movementMode == 2)
            {
                CSVector ideal_angles;
                Utils_CalcAim(
                    ideal_angles,
                    mPos,
                    mTargetPos);
                Sint32 ang_acc;
                {
                    CVector remaining = mTargetPos - mPos;
                    ang_acc = PlatformTurnNumerator /
                        remaining.Length();
                }
                if (ang_acc < -PlatformMaxAngularAcceleration)
                    ang_acc = -PlatformMaxAngularAcceleration;
                else if (ang_acc > PlatformMaxAngularAcceleration)
                    ang_acc = PlatformMaxAngularAcceleration;
                else if (ang_acc > 0 && ang_acc < 4)
                    ang_acc = 4;
                else if (ang_acc < 0 && ang_acc > -4)
                    ang_acc = -4;

                Utils_TurnTowards(
                    mAngles,
                    mAngVel,
                    mAngAcc,
                    ideal_angles,
                    ang_acc);
                mAngles.vx = 0;
                Utils_GetVecFromMagDir(
                    mAcc,
                    mBaddyAttributes[0],
                    ideal_angles);
            }
        }
    }
    else if (mBaddyAttributes[2] == 1)
    {
        Sint16 rolldiff = -mAngles.vz;
        if (rolldiff < -PlatformHalfTurn)
            rolldiff = rolldiff + PlatformFixedOne;
        if (rolldiff > PlatformHalfTurn)
            rolldiff = rolldiff - PlatformFixedOne;
        if (rolldiff == 0)
            mAngVel.vz = 0;
        else
            mAngAcc.vz =
                rolldiff >> 3;
    }

    if (mApplyGravity != 0)
    {
        CVector *gravity = &WorldGravity;
        mAcc += *gravity;
    }

    DoPhysics();
    if (mLoopingSoundUpdate != -1 &&
        TTime % mLoopingSoundUpdate == 0)
    {
        SFX_ModifyPos(
            mLoopingSound,
            mPos,
            0);
    }
    mTrodUpon = 0;

}

/**
 * Damage a platform, flashing it while alive or shattering it on death.
 *
 * @param damage Health removed by the hit.
 * @param knock Knockback vector; platforms ignore it.
 * @param whathit Hit-category value; platforms ignore it.
 * @return One after processing the hit.
 */
Sint32 CPlatform::Hit(Sint32 damage, const CVector &knock, Sint32 whathit)
{
    Uint8 hitCount = mHit;
    Uint16 health = mBaddyAttributes[1];
    hitCount++;
    mHit = hitCount;
    if (health != 0)
    {
        Sint16 hp = mHealth;
        Uint16 hpu = mHealth;
        if (hp > 0)
        {
            mHealth = hpu - damage;
            if (mHealth <= 0)
            {
                Die();
                Shatter_Item(
                    PlatformShatterItem(*this),
                    0, 1);
            }
            else
            {
                Flash(3, 0xFF, 0xFF, 0xFF);
            }
        }
    }
    return 1;
}

/**
 * Advance platform translation and rotation in the current physics mode.
 */
void CPlatform::DoPhysics()
{
    mNormal.vz = 0;
    mNormal.vy = 0;
    mNormal.vx = 0;

    if (mBaddyAttributes[2] == 0)
    {
        Sint32 vx = mVel.vx + mAcc.vx;
        Sint32 vy = mVel.vy + mAcc.vy;
        Sint32 vz = mVel.vz + mAcc.vz;

        if (vx >= -PlatformVelocityRounding && vx <= PlatformVelocityRounding)
        {
            vx = 0;
        }
        if (vy >= -PlatformVelocityRounding && vy <= PlatformVelocityRounding)
        {
            vy = 0;
        }
        if (vz >= -PlatformVelocityRounding && vz <= PlatformVelocityRounding)
        {
            vz = 0;
        }

        mVel.vx = vx;
        mVel.vy = vy;
        mVel.vz = vz;
        mPos.vx += vx;
        mPos.vy += vy;
        mPos.vz += vz;

        Sint16 sx = mAngVel.vx;
        Sint16 sy = mAngVel.vy;
        Sint16 sz = mAngVel.vz;
        mAngles.vx =
            (mAngles.vx + sx) & PlatformAngleMask;
        mAngles.vy =
            (mAngles.vy + sy) & PlatformAngleMask;
        mAngles.vz =
            (mAngles.vz + sz) & PlatformAngleMask;
        sx += mAngAcc.vx;
        sy += mAngAcc.vy;
        sz += mAngAcc.vz;

        if (sx >= -1 && sx <= 1)
        {
            sx = 0;
        }
        if (sy >= -1 && sy <= 1)
        {
            sy = 0;
        }
        if (sz >= -1 && sz <= 1)
        {
            sz = 0;
        }

        mAngVel.vx = sx;
        mAngVel.vy = sy;
        mAngVel.vz = sz;
    }
    else if (mBaddyAttributes[2] == 1 ||
             mBaddyAttributes[2] == 2)
    {
        CVector *velocity = &mVel;
        *velocity += mAcc;
        *velocity %= mFric;
        velocity->KillSmall();
        mPos += *velocity;

        CSVector *angles =
            &mAngles;
        CSVector *angVel = &mAngVel;
        *angles += *angVel;
        angles->Mask();
        *angVel += mAngAcc;
        *angVel %= mAngFric;
        angVel->KillSmall();
    }
}

/**
 * Update the cached target and mark the platform as moving when it changes.
 *
 * @param pos New target position.
 */
void CPlatform::MoveTo(CVector &pos)
{
    if (mTargetPos != pos)
    {
        mTargetPos = pos;
        mSpecificFlags |= PlatformMovingToTarget;
    }
}

/** No-op pattern hook used by platforms whose script processing is disabled. */
void CPlatform::ProcessPattern()
{
}

/**
 * Execute a platform-specific script opcode.
 *
 * @param command  Script opcode to consume.
 * @return One while script execution may continue, or zero after a blocking
 *         wait or destructive command.
 */
Sint32 CPlatform::ExecuteCommand(Uint16 command)
{
    switch (command)
    {
    case PlatformCommandSetBounceType:
    {
        Uint16 *pc = mpScript;
        Uint16 type = pc[0];
        mpScript = pc + 1;
        mType = type;
        if (type != 0)
            mSpecificFlags |= PlatformBounceEnabled;
        else
            mSpecificFlags &= ~PlatformBounceEnabled;
        SModel *m = PSXRegion[mRegion].ppModels[mModel];
        Sint16 *pBox = (Sint16 *)&m->Box;
        mWidth = pBox[ModelXMax] - pBox[ModelXMin];
        mHeight = pBox[ModelYMax] - pBox[ModelYMin];
        mDepth = pBox[ModelZMax] - pBox[ModelZMin];
        break;
    }

    case PlatformCommandSetCollision:
    {
        Uint16 *pc = mpScript;
        Uint16 on = pc[0];
        mpScript = pc + 1;
        if (on != 0)
            mFlags |= PlatformItemCollision;
        else
            mFlags &= ~PlatformItemCollision;
        break;
    }

    case PlatformCommandPlayLoopingSound:
    {
        if (mLoopingSound != 0)
            SFX_Stop(mLoopingSound);
        Uint16 *pc = mpScript;
        Uint16 sound = pc[0];
        mpScript = pc + 1;
        mLoopingSound = SFX_PlayX(sound, PlatformSoundVolume, 0);
        mLoopingSoundUpdate = -1;
        break;
    }

    case PlatformCommandPlayPositionalLoopingSound:
    {
        if (mLoopingSound != 0)
            SFX_Stop(mLoopingSound);
        Uint16 *pc = mpScript;
        Uint16 sound = *pc++;
        mpScript = pc;
        Uint16 update = *pc++;
        mpScript = pc;
        mLoopingSoundUpdate = update;
        mLoopingSound = SFX_PlayPos(
            sound, mPos, 0);
        break;
    }

    case PlatformCommandStopLoopingSound:
        if (mLoopingSound != 0)
            SFX_Stop(mLoopingSound);
        mLoopingSound = 0;
        break;

    // Scale arguments are signed percentages. A zero timer applies the full change.
    case PlatformCommandScale:
    {
        if ((mFlags & M3dItem_Scaled) == 0)
        {
            mFlags |= M3dItem_Scaled;
            mScale.vx = mScale.vy = mScale.vz = PlatformFixedOne;
        }
        Uint16 *pc = mpScript;
        Sint16 p = *pc++;
        mpScript = pc;
        mScaleXTimer = mScaleYTimer = mScaleZTimer = *pc++;
        mpScript = pc;
        if (mScaleXTimer != 0)
        {
            mScaleYAdjust = mScaleZAdjust = mScaleXAdjust =
                p * PlatformFixedOne / (mScaleXTimer * 100);
        }
        else
        {
            mScaleYAdjust = mScaleZAdjust = mScaleXAdjust =
                p * PlatformFixedOne / 100;
        }
        mScale.vx += mScaleXAdjust;
        mScale.vy += mScaleYAdjust;
        mScale.vz += mScaleZAdjust;
        break;
    }

    case PlatformCommandScaleX:
    {
        if ((mFlags & M3dItem_Scaled) == 0)
        {
            mFlags |= M3dItem_Scaled;
            mScale.vx = mScale.vy = mScale.vz = PlatformFixedOne;
        }
        Uint16 *pc = mpScript;
        Sint16 p = *pc++;
        mpScript = pc;
        mScaleXTimer = *pc++;
        mpScript = pc;
        if (mScaleXTimer != 0)
            mScaleXAdjust = p * PlatformFixedOne / (mScaleXTimer * 100);
        else
            mScaleXAdjust = p * PlatformFixedOne / 100;
        mScale.vx += mScaleXAdjust;
        break;
    }

    case PlatformCommandScaleY:
    {
        if ((mFlags & M3dItem_Scaled) == 0)
        {
            mFlags |= M3dItem_Scaled;
            mScale.vx = mScale.vy = mScale.vz = PlatformFixedOne;
        }
        Uint16 *pc = mpScript;
        Sint16 p = *pc++;
        mpScript = pc;
        mScaleYTimer = *pc++;
        mpScript = pc;
        if (mScaleYTimer != 0)
            mScaleYAdjust = p * PlatformFixedOne / (mScaleYTimer * 100);
        else
            mScaleYAdjust = p * PlatformFixedOne / 100;
        mScale.vy += mScaleYAdjust;
        break;
    }

    case PlatformCommandScaleZ:
    {
        if ((mFlags & M3dItem_Scaled) == 0)
        {
            mFlags |= M3dItem_Scaled;
            mScale.vx = mScale.vy = mScale.vz = PlatformFixedOne;
        }
        Uint16 *pc = mpScript;
        Sint16 p = *pc++;
        mpScript = pc;
        mScaleZTimer = *pc++;
        mpScript = pc;
        if (mScaleZTimer != 0)
            mScaleZAdjust = p * PlatformFixedOne / (mScaleZTimer * 100);
        else
            mScaleZAdjust = p * PlatformFixedOne / 100;
        mScale.vz += mScaleZAdjust;
        break;
    }

    case PlatformCommandSetBruceHealthAdjust:
    {
        Uint16 *pc = mpScript;
        mBruceHealthAdjust = pc[0];
        mpScript = pc + 1;
        break;
    }

    case PlatformCommandSetBoundingBox:
    {
        Uint32 flags = mSpecificFlags;
        Uint16 x = *mpScript++;
        Uint16 y = *mpScript++;
        Uint16 z = *mpScript++;
        mSpecificFlags = flags | PlatformHasBoundingBox;
        mBoundingBox.vx = x << 11;
        mBoundingBox.vy = y << 11;
        mBoundingBox.vz = z << 11;
        break;
    }

    case PlatformCommandWaitUntilTrodUpon:
        if (mTrodUpon == 0)
        {
            mpScript = mpScript - 1;
            return 0;
        }
        break;

    case PlatformCommandMoveTo:
    {
        Sint32 *p_pos = PLATFORM_ALIGNED_SCRIPT(
            Sint32, mpScript);
        CVector pos;
        pos.vx = *p_pos++;
        pos.vy = *p_pos++;
        pos.vz = *p_pos++;
        pos <<= PlatformFractionBits;
        mpScript = (Uint16 *)p_pos;
        MoveTo(pos);
        break;
    }

    case PlatformCommandMoveToNode:
    {
        Uint16 *pc = mpScript;
        Uint16 node = pc[0];
        mpScript = pc + 1;
        if ((node & PlatformScriptVariableFlag) != 0)
        {
            node = GetVariable(node) & PlatformScriptWordMask;
        }
        CVector pos;
        Trig_GetPosition(pos, node);
        MoveTo(pos);
        break;
    }

    case PlatformCommandMoveRelative:
    {
        Sint32 *p_pos = PLATFORM_ALIGNED_SCRIPT(
            Sint32, mpScript);
        CVector pos;
        pos.vx = *p_pos++;
        pos.vy = *p_pos++;
        pos.vz = *p_pos++;
        pos <<= PlatformFractionBits;
        pos += mPos;
        mpScript = (Uint16 *)p_pos;
        MoveTo(pos);
        break;
    }

    case PlatformCommandDie:
    {
        Die();
        return 0;
    }

    case PlatformCommandShatter:
    {
        mFlags |= M3dItem_HiddenInView1;
        Die();
        Shatter_Item(PlatformShatterItem(*this), 0, 0);
        return 0;
    }

    default:
        return CBaddy::ExecuteCommand(command);
    }
    return 1;
}

/**
 * Consume platform-specific script variables, updating movement/orientation
 * fields directly and delegating unknown variables to CBaddy.
 *
 * @param variable Script variable identifier to consume.
 */
void CPlatform::SetVariable(Uint16 variable)
{
    variable &= PlatformScriptWordMask;

    switch (variable)
    {
    case PlatformVariableApplyGravity:
    {
        Uint16 *script = mpScript;
        Uint8 value = *script;
        mpScript = script + 1;
        mApplyGravity = value;
        break;
    }
    case PlatformVariableModelIndex:
    {
        Uint16 *script = mpScript;
        Uint16 value = *script;
        mpScript = script + 1;
        mModel = value;
        break;
    }
    case PlatformVariableModelChecksum:
    {
        Uint32 *p_checksum = PLATFORM_ALIGNED_SCRIPT(
            Uint32, mpScript);
        Uint32 model = Spool_GetModel(
            *p_checksum,
            mRegion);
        Uint16 flags = mFlags;
        mModel = model;
        mpScript = (Uint16 *)(p_checksum + 1);
        flags &= ~M3dItem_HiddenInView1;
        mFlags = flags;
        break;
    }
    case PlatformVariableVelocity:
    {
        Sint16 x = CBaddy::GetScriptValue();
        Sint16 y = CBaddy::GetScriptValue();
        Sint16 z = CBaddy::GetScriptValue();
        mVel.Set(x << PlatformFractionBits, y << PlatformFractionBits,
                 z << PlatformFractionBits);
        break;
    }
    case PlatformVariableAngles:
    {
        Sint16 x = CBaddy::GetScriptValue();
        Sint16 y = CBaddy::GetScriptValue();
        Sint16 z = CBaddy::GetScriptValue();
        mAngles.Set(x, y, z);
        break;
    }
    case PlatformVariableAngularVelocity:
    {
        Sint16 x = CBaddy::GetScriptValue();
        Sint16 y = CBaddy::GetScriptValue();
        Sint16 z = CBaddy::GetScriptValue();
        mAngVel.Set(x, y, z);
        break;
    }
    case PlatformVariableAngularAcceleration:
    {
        Sint16 x = CBaddy::GetScriptValue();
        Sint16 y = CBaddy::GetScriptValue();
        Sint16 z = CBaddy::GetScriptValue();
        mAngAcc.Set(x, y, z);
        break;
    }
    default:
        CBaddy::SetVariable(variable);
        break;
    }
}

/**
 * Read a platform-specific script variable or delegate it to CBaddy.
 *
 * @param variable Script variable identifier.
 * @return The signed script value.
 */
Sint16 CPlatform::GetVariable(Uint16 variable)
{
    variable &= PlatformScriptWordMask;
    if (variable == PlatformVariableNotTrodUponTimer)
    {
        return mNotTrodUponTimer;
    }
    return CBaddy::GetVariable(variable);
}

/**
 * Test the skater's swept bounds against each active bouncing platform.
 * Contact triggers a bounce using the first skater and the tested velocity.
 *
 * @param pSkater Skater whose movement is tested.
 */
void Platform_HandleBounce(CBruce *pSkater)
{
    Sint32 LP1 = pSkater->mOldPos.vx;
    Sint32 RP1 = pSkater->mPos.vx;
    if (RP1 < LP1)
    {
        Sint32 tmp = LP1;
        LP1 = RP1;
        RP1 = tmp;
    }
    LP1 -= PlatformCollisionMargin;
    RP1 += PlatformCollisionMargin;

    Sint32 UP1 = pSkater->mOldPos.vy;
    Sint32 DP1 = pSkater->mPos.vy;
    if (DP1 < UP1)
    {
        Sint32 tmp = UP1;
        UP1 = DP1;
        DP1 = tmp;
    }
    UP1 -= PlatformCollisionMargin;
    DP1 += PlatformCollisionMargin;

    Sint32 FP1 = pSkater->mOldPos.vz;
    Sint32 BP1 = pSkater->mPos.vz;
    if (BP1 < FP1)
    {
        Sint32 tmp = FP1;
        FP1 = BP1;
        BP1 = tmp;
    }
    FP1 -= PlatformCollisionMargin;
    BP1 += PlatformCollisionMargin;

    CItem *pItem = EnvironmentalObjectList;
    while (pItem != 0)
    {
        if (pItem->mFlags & PlatformItemEnvironmental)
        {
            CPlatform *platform = (CPlatform *)pItem;
            Sint32 tmp = platform->mSpecificFlags;
            if (tmp & PlatformBounceEnabled)
            {
                pItem->mFlags |= M3dItem_SkipLineCollision;
                if (!(tmp & PlatformBouncing))
                {
                    SModel *m = PSXRegion[pItem->mRegion].ppModels[pItem->mModel];
                    Sint16 *pBox = (Sint16 *)&m->Box;
                    Sint32 x = pItem->mPos.vx;
                    if (RP1 >= x + pBox[ModelXMin] * PlatformFixedOne &&
                        x + pBox[ModelXMax] * PlatformFixedOne >= LP1)
                    {
                        Sint32 z = pItem->mPos.vz;
                        if (BP1 >= z + pBox[ModelZMin] * PlatformFixedOne &&
                            z + pBox[ModelZMax] * PlatformFixedOne >= FP1)
                        {
                            Sint32 y = pItem->mPos.vy;
                            if (DP1 >= y + pBox[ModelYMin] * PlatformFixedOne &&
                                y + pBox[ModelYMax] * PlatformFixedOne >= UP1)
                            {
                                platform->Bounce(
                                    (CBruce *)MechList,
                                    pSkater->mVel);
                            }
                        }
                    }
                }
            }
        }
        pItem = pItem->mNextItem;
    }
}
