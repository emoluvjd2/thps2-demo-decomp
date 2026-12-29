// Scripted and physics-driven environmental platforms.

#include "TYPES.h"
#include "PLATFORM.h"
#include "CPLATFORM.h"
#include "MAIN.h"
#include "MECH.h"
#include "PHYSICS.h"
#include "SFX.h"
#include "SPOOL.h"
#include "globals.h"
#include "CITEM.h"
#include "CBODY.h"
#include "M3D.h"
#include "M3DZONE.h"
#include "MIPS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "MODELBOUNDS.h"
#include "PSXREGION.h"
#include "M3DCOLIJ.h"
#include "CBRUCE.h"
#include "SHATTER.h"
#include "TRIG.h"
#include "TRIGOBJECT.h"
#include "UTILS.h"
#include "BODYLISTS.h"
#include "GLEVEL.h"
#include "CURRENTOBJFILE.h"
#include "M3DMATHS.h"
#include "M3DSUPER.h"
#include "CVECTOROPS.h"
#include "ANGLE.h"

/** Never used: CPlatform::AI writes the platform's own field of this name. */
static Uint16 mInputFlagsCopy;

/** Script commands that only a platform knows. */
enum PlatformCommand {
    C_MOVE_TO_ABSOLUTE = 0x4220,
    C_MOVE_TO_NODE = 0x4221,
    C_MOVE_TO_RELATIVE = 0x4222,
    C_WAIT_UNTIL_STOOD_ON = 0x4300,
    C_SHATTER = 0x4301,
    C_BOUNDING_BOX_CHECK_ON = 0x4302,
    C_DAMAGE_BRUCE = 0x4303,
    C_SCALE = 0x4304,
    C_WATER_CLIP = 0x4305,
    C_SCALE_X = 0x4306,
    C_SCALE_Y = 0x4307,
    C_SCALE_Z = 0x4308,
    C_IS_BOUNCY = 0x4309,
};

/** Script variables owned by CPlatform rather than its CBaddy base. */
enum PlatformVariable {
    V_ANGULAR_VELOCITY = 0x2127,
    V_ANGULAR_ACCELERATION = 0x2128,
    V_APPLY_GRAVITY = 0x2123,
    V_MODEL = 0x2124,
    V_VELOCITY = 0x2134,
    V_ANGLES = 0x2137,
    V_NOT_TROD_UPON_TIMER = 0x2200,
};

/**
 * Values of PlatformMovement: straight to the target, or turning toward it,
 * with or without leaning into the turn.
 */
enum PlatformMovementKind {
    PlatformMoveStraight = 0,
    PlatformMoveLeaning = 1,
    PlatformMoveTurning = 2
};

/** How things that a skater can knock over bounce. Speeds are in whole units a frame. */
enum PlatformBounceConstant {
    /** Below the first, some kinds are thrown less high; below the second, they also land level. */
    PlatformSoftSpeed = 40,
    PlatformLevelSpeed = 18,
    /** Least turn a frame while the thing is far from its target angle. */
    PlatformMinimumTurn = 40,
    /** Only the first bounces make a sound. */
    PlatformLoudBounces = 5,
    PlatformMaximumBounces = 18,
    /** Frames from the last bounce until the thing is gone. */
    PlatformDeathDelay = 10
};

/** Collisions that a bouncing thing can have in one frame before its move is given up. */
enum { MAX_NUM_CHECKS = 3 };

/** Fixed platform dimensions and initial gameplay values. */
enum PlatformConstant {
    PlatformOrthogonalAngleMask = 3 * QuarterTurn,
    PlatformGravityPerFrame = 8 * ONE,
    /** Speeds up to this one count as standing still. */
    PlatformVelocityRounding = ONE / 2,
    /**
     * Divided by the distance to the target, this is the part of the missing turn that
     * becomes angular acceleration, in 256ths. The limits are all of it and 4.
     */
    PlatformTurnNumerator = 8160,
    PlatformMaxTurnShare = 256,
    PlatformMinTurnShare = 4,
    PlatformLowVerticalSpeed = 12 * ONE,
    PlatformSoftBounceVelocity = -32 * ONE,
    PlatformStandardBounceVelocity = -64 * ONE,
    PlatformStrongBounceVelocity = -80 * ONE,
    /** What the bit 0x10 stands for is not known. */
    PlatformInitialItemFlags = ITEMFLAGS_ISPLATFORM | 0x10 | ITEMFLAGS_INACTIVE,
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
    mType = PLATFORM;
    mFlags |= PlatformInitialItemFlags;
    mFlags &= ~ITEMFLAGS_ISSUPER;
    mpScript = (Uint16 *)SquirtAngles(SquirtPos(p_info));
    mNode = node_index;
    mLoopingSoundUpdate = NoLoopingSoundUpdate;
    SetMoveSpeed(PlatformDefaultMoveSpeed);
    StartScript();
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
 * Knock a thing over that can be: throw it off in the direction of the skater, up
 * and tumbling, with the sound of its type. The skater may grunt, and the pad
 * shakes. Nothing happens while it still bounces from an earlier hit.
 *
 * @param pSkater Skater who gets the grunt and the vibration.
 * @param Direction Velocity of the skater; its vertical part is not used.
 */
void CPlatform::Bounce(CBruce *pSkater, const CVector &Direction)
{
    if (!(mSpecificFlags & PLATFORM_FLAG_IS_BOUNCY))
        return;
    if (mSpecificFlags & PLATFORM_FLAG_IS_BOUNCING)
        return;

    Sint32 Height;
    Sint32 Speed;
    CVector Dir;

    Dir = Direction;
    Dir.vy = 0;
    Speed = Dir.Length();

    mNumBounces = 0;
    mSpecificFlags |= PLATFORM_FLAG_IS_BOUNCING;
    mFlags |= ITEMFLAGS_NONCOLLIDABLE;
    mTargetAngles.vy = Rnd(FullTurn);
    mTargetAngles.vx = mAngles.vx + (Rnd(2) * 2 - 1) * QuarterTurn;
    mTargetAngles.vz = mAngles.vz + (Rnd(2) * 2 - 1) * QuarterTurn;

    switch (mType)
    {
    case BounceWoodHorse:
        SFX_PlayX(SND_WOODHORSE3, NormalSoundVolume, 0);
        goto standard_bounce;
    case BounceTrashCan:
        SFX_PlayX(SND_TRASHHIT1, NormalSoundVolume, 0);
    standard_bounce:
        SFX_Grunt(pSkater);
        pSkater->Vibrate(6, LargeMotor, 120);

        Height = Speed < PlatformSoftSpeed
            ? PlatformSoftBounceVelocity
            : PlatformStandardBounceVelocity;
        if (Speed < PlatformLevelSpeed)
        {
            mTargetAngles.vy =
                mAngles.vy + Rnd(QuarterTurn) - EighthTurn;
            mTargetAngles.vx =
                (mAngles.vx + EighthTurn) & PlatformOrthogonalAngleMask;
            mTargetAngles.vz =
                (mAngles.vz + EighthTurn) & PlatformOrthogonalAngleMask;
        }

        mVel.Set(Direction.vx, Height, Direction.vz);
        return;

    case BounceCone:
    case BounceChair:
    case BounceBox:
        if (mType == BounceCone)
        {
            // In the first level the cones sound like boxes.
            if (GLevel != 0)
                SFX_PlayX(SND_CONEBOUNCE1, NormalSoundVolume, 0);
            else
                SFX_PlayX(Rnd(2) + SND_BOXHIT1, NormalSoundVolume, 0);
        }
        else if (mType == BounceChair)
        {
            SFX_Grunt(pSkater);
            SFX_PlayX(SND_CHAIRHIT1, NormalSoundVolume, 0);
        }

        pSkater->Vibrate(2, LargeMotor, 180);
        mVel.Set(Direction.vx + (Direction.vx >> 1),
                 PlatformStrongBounceVelocity,
                 Direction.vz + (Direction.vz >> 1));

        // These do not land on their heads.
        if (Abs(mTargetAngles.vx) == HalfTurn && mTargetAngles.vz == 0)
        {
            mTargetAngles.vz = mAngles.vz;
        }
        if (mTargetAngles.vx == 0)
        {
            if (Abs(mTargetAngles.vz) == HalfTurn)
            {
                mTargetAngles.vx = mAngles.vx;
            }
        }
        return;

    default:
        mVel.Set(Direction.vx, PlatformStandardBounceVelocity, Direction.vz);
        return;
    }
}

/**
 * Advance a bouncing platform: count down its death timer, turn it toward its
 * target angles, apply gravity and friction, and resolve up to three collision
 * bounces per frame. It comes to rest at the 19th bounce and is gone ten frames later.
 */
void CPlatform::BouncyAI()
{
    MATRIX m;
    SLineInfo LInfo;
    CVector NewPos;
    CVector NewVel;
    CFriction Fric;
    Sint32 ObjectExtent;

    if (mDeathTimer != 0)
    {
        mDeathTimer--;
        if (mDeathTimer == 0)
        {
            Die();
            return;
        }
    }

    if ((mSpecificFlags & PLATFORM_FLAG_IS_BOUNCING) == 0)
        return;

    mTargetAngles.Mask();

    mAngVel.vx = (mTargetAngles.vx - mAngles.vx) >> 5;
    mAngVel.vy = (mTargetAngles.vy - mAngles.vy) >> 5;
    mAngVel.vz = (mTargetAngles.vz - mAngles.vz) >> 5;
    mAngVel.KillSmall();

    if (Abs(mAngVel.vx) < PlatformMinimumTurn &&
        Abs(mTargetAngles.vx - mAngles.vx) > PlatformMinimumTurn)
    {
        mAngVel.vx = mAngVel.vx < 0 ? -PlatformMinimumTurn : PlatformMinimumTurn;
    }
    if (Abs(mAngVel.vy) < PlatformMinimumTurn &&
        Abs(mTargetAngles.vy - mAngles.vy) > PlatformMinimumTurn)
    {
        mAngVel.vy = mAngVel.vy < 0 ? -PlatformMinimumTurn : PlatformMinimumTurn;
    }
    if (Abs(mAngVel.vz) < PlatformMinimumTurn &&
        Abs(mTargetAngles.vz - mAngles.vz) > PlatformMinimumTurn)
    {
        mAngVel.vz = mAngVel.vz < 0 ? -PlatformMinimumTurn : PlatformMinimumTurn;
    }

    mAngles += mAngVel;
    mAngles.Mask();
    M3dMaths_RotMatrixYXZ(M3dMaths_GteAngles(mAngles), &m);

    ObjectExtent =
        (mWidth * Abs(m.m[1][0]) +
         mHeight * Abs(m.m[1][1]) +
         mDepth * Abs(m.m[1][2])) >> 1;

    NewVel = mVel;
    NewVel.vy += PlatformGravityPerFrame;
    Fric = CFriction(6, 6, 6);

    NewVel %= Fric;
    NewVel.KillSmall();
    NewPos = mPos + NewVel;

    CVector Dir;
    Dir = NewVel;
    Dir.vy = 0;
    Sint32 Speed = Dir.Length();

    for (Sint32 NumChecks = 0; NumChecks < MAX_NUM_CHECKS; NumChecks++)
    {
        COPYVEC(LInfo.StartCoords, mPos);
        COPYVEC(LInfo.EndCoords, NewPos);
        M3dColij_InitLineInfo(&LInfo);
        M3dZone_LineToItem(&LInfo, 1);

        if (LInfo.pItem == 0)
        {
            if (NewVel.vy > 0)
            {
                COPYVEC(LInfo.StartCoords, NewPos);
                LInfo.EndCoords = LInfo.StartCoords;
                LInfo.StartCoords.vy -= ObjectExtent;
                LInfo.EndCoords.vy += ObjectExtent;
                M3dColij_InitLineInfo(&LInfo);
                M3dZone_LineToItem(&LInfo, 1);
            }

            if (LInfo.pItem == 0)
            {
                mPos = NewPos;
                mVel = NewVel;
                break;
            }
        }

        if (mNumBounces < PlatformLoudBounces)
        {
            switch (mType)
            {
            case BounceWoodHorse:
                if (Rnd(2) != 0)
                    SFX_PlayX(SND_WOODFALL1, NormalSoundVolume, 0);
                else
                    SFX_PlayX(SND_WOODFALL2, NormalSoundVolume, 0);
                break;
            case BounceTrashCan:
                SFX_PlayX(SND_TRASHBOUNC1, NormalSoundVolume, 0);
                break;
            case BounceCone:
                // In the first level the cones sound like boxes.
                if (GLevel != 0)
                {
                    if (Rnd(2) != 0)
                        SFX_PlayX(SND_CONEBOUNCE1, NormalSoundVolume, 0);
                    else
                        SFX_PlayX(SND_CONEBOUNCE2, NormalSoundVolume, 0);
                }
                else
                {
                    SFX_PlayX(Rnd(2) + SND_BOXHIT1, NormalSoundVolume, 0);
                }
                break;
            case BounceChair:
                if (Rnd(2) != 0)
                    SFX_PlayX(SND_CHAIRBOUNCE1, NormalSoundVolume, 0);
                else
                    SFX_PlayX(SND_CHAIRBOUNCE2, NormalSoundVolume, 0);
                break;
            case BounceBox:
                SFX_PlayX(Rnd(2) + SND_BOXHIT1, NormalSoundVolume, 0);
                break;
            }
        }

        mNumBounces++;

        CVector Normal;
        COPYVEC(Normal, LInfo.Normal);

        Sint32 dot = Mips_CVecDotProd(&NewVel, &Normal);
        NewVel.vx -= Mips_FixMul(Normal.vx, dot) << 1;
        NewVel.vy -= Mips_FixMul(Normal.vy, dot) << 1;
        NewVel.vz -= Mips_FixMul(Normal.vz, dot) << 1;

        Fric = CFriction(3, 2, 3);
        if (Abs(NewVel.vy) < PlatformLowVerticalSpeed)
        {
            Fric.vy = 0;
            Fric.vx = Fric.vz = 2;
        }
        else
        {
            mTargetAngles.vy = Rnd(FullTurn);

            if (mNumBounces == 1)
            {
                mTargetAngles.vx += (Rnd(2) * 2 - 1) * QuarterTurn;
                if ((mType == BounceCone || mType == BounceChair) &&
                    ((mTargetAngles.vx == HalfTurn &&
                      mTargetAngles.vz == 0) ||
                     (mTargetAngles.vx == 0 &&
                      mTargetAngles.vz == HalfTurn)))
                {
                    mTargetAngles.vx = Rnd(2) * HalfTurn - QuarterTurn;
                }
            }

            if (mNumBounces == 1)
            {
                mTargetAngles.vz += (Rnd(3) - 1) * QuarterTurn;
                if ((mType == BounceCone || mType == BounceChair) &&
                    ((mTargetAngles.vx == HalfTurn &&
                      mTargetAngles.vz == 0) ||
                     (mTargetAngles.vx == 0 &&
                      mTargetAngles.vz == HalfTurn)))
                {
                    mTargetAngles.vz = Rnd(2) * HalfTurn - QuarterTurn;
                }
            }

            if (mNumBounces == 1 && Speed < PlatformLevelSpeed)
            {
                mTargetAngles.vy =
                    mAngles.vy + Rnd(QuarterTurn) - EighthTurn;
                mTargetAngles.vx =
                    (mAngles.vx + EighthTurn) & PlatformOrthogonalAngleMask;
                mTargetAngles.vz =
                    (mAngles.vz + EighthTurn) & PlatformOrthogonalAngleMask;
            }
        }

        NewVel %= Fric;
        NewVel.KillSmall();

        if (mNumBounces > PlatformMaximumBounces)
        {
            mAngles.vx = mTargetAngles.vx;
            mAngles.vz = mTargetAngles.vz;
            M3dMaths_RotMatrixYXZ(M3dMaths_GteAngles(mAngles), &m);
            NewVel.vx = NewVel.vy = NewVel.vz = 0;
            mDeathTimer = PlatformDeathDelay;
            mSpecificFlags &= ~PLATFORM_FLAG_IS_BOUNCING;
            return;
        }

        NewPos.vx = LInfo.Position.vx +
            Mips_FixMul(LInfo.Normal.vx, ObjectExtent);
        NewPos.vy = LInfo.Position.vy +
            Mips_FixMul(LInfo.Normal.vy, ObjectExtent);
        NewPos.vz = LInfo.Position.vz +
            Mips_FixMul(LInfo.Normal.vz, ObjectExtent);
    }

    // Never true here: the loop returns at the last bounce.
    if (mNumBounces > PlatformMaximumBounces)
    {
        NewVel.vx = NewVel.vy = NewVel.vz = 0;
        mAngles.vx = mTargetAngles.vx;
        mAngles.vz = mTargetAngles.vz;
        mDeathTimer = PlatformDeathDelay;
        mSpecificFlags &= ~PLATFORM_FLAG_IS_BOUNCING;
    }
}

/**
 * Update a platform for one frame. One that can be knocked over only changes its
 * size and bounces; any other runs its script, steers to its target and moves.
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

    mInputFlagsCopy = mInputFlags;
    if (mInputFlags & INPUT_SIGNAL)
    {
        mInputFlags &= ~INPUT_SIGNAL;
        mInputSignal++;
    }

    if ((mSpecificFlags & PLATFORM_FLAG_IS_BOUNCY) != 0)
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

    if ((mSpecificFlags & PLATFORM_FLAG_HAS_TARGET_POSITION) != 0)
    {
        if ((mPos - mTargetPos).Length() <= mBaddyAttributes[PlatformSpeed])
        {
            mPos = mTargetPos;
            if (mBaddyAttributes[PlatformMovement] < PlatformMoveTurning)
            {
                mVel.Clear();
            }
            mSpecificFlags &= ~PLATFORM_FLAG_HAS_TARGET_POSITION;
        }
        else
        {
            if (mBaddyAttributes[PlatformMovement] == PlatformMoveStraight)
            {
                CSVector ideal_angles;
                Utils_CalcAim(ideal_angles, mPos, mTargetPos);
                Utils_GetVecFromMagDir(mVel, mBaddyAttributes[PlatformSpeed], ideal_angles);
            }
            else if (mBaddyAttributes[PlatformMovement] == PlatformMoveLeaning)
            {
                CSVector ideal_angles;
                Utils_CalcAim(ideal_angles, mPos, mTargetPos);
                Sint32 ang_acc = PlatformTurnNumerator / (mTargetPos - mPos).Length();
                if (ang_acc < -PlatformMaxTurnShare)
                    ang_acc = -PlatformMaxTurnShare;
                else if (ang_acc > PlatformMaxTurnShare)
                    ang_acc = PlatformMaxTurnShare;
                else if (ang_acc > 0 && ang_acc < PlatformMinTurnShare)
                    ang_acc = PlatformMinTurnShare;
                else if (ang_acc < 0 && ang_acc > -PlatformMinTurnShare)
                    ang_acc = -PlatformMinTurnShare;

                Utils_TurnTowards(mAngles, mAngVel, mAngAcc, ideal_angles,
                    ang_acc);
                mAngles.vx = 0;
                Utils_GetVecFromMagDir(mAcc, mBaddyAttributes[PlatformSpeed], ideal_angles);

                // The roll stays zero: only a thing that was knocked over would lean into
                // the turn, and that one never gets here.
                Sint16 roll = 0;
                if ((mSpecificFlags & PLATFORM_FLAG_IS_BOUNCING) != 0)
                {
                    roll = (ideal_angles.vy - mAngles.vy) & AngleMask;
                }
                if (roll > HalfTurn)
                    roll -= FullTurn;
                if (roll > QuarterTurn)
                    roll = QuarterTurn;
                else if (roll < -QuarterTurn)
                    roll = -QuarterTurn;

                roll = (-roll >> 1) & AngleMask;
                Sint16 rolldiff = roll - mAngles.vz;
                if (rolldiff < -HalfTurn)
                    rolldiff += FullTurn;
                if (rolldiff > HalfTurn)
                    rolldiff -= FullTurn;
                if (rolldiff != 0)
                    mAngAcc.vz = rolldiff >> 3;
                else
                    mAngVel.vz = 0;
            }
            else if (mBaddyAttributes[PlatformMovement] == PlatformMoveTurning)
            {
                CSVector ideal_angles;
                Utils_CalcAim(ideal_angles, mPos, mTargetPos);
                Sint32 ang_acc = PlatformTurnNumerator / (mTargetPos - mPos).Length();
                if (ang_acc < -PlatformMaxTurnShare)
                    ang_acc = -PlatformMaxTurnShare;
                else if (ang_acc > PlatformMaxTurnShare)
                    ang_acc = PlatformMaxTurnShare;
                else if (ang_acc > 0 && ang_acc < PlatformMinTurnShare)
                    ang_acc = PlatformMinTurnShare;
                else if (ang_acc < 0 && ang_acc > -PlatformMinTurnShare)
                    ang_acc = -PlatformMinTurnShare;

                Utils_TurnTowards(mAngles, mAngVel, mAngAcc, ideal_angles,
                    ang_acc);
                mAngles.vx = 0;
                Utils_GetVecFromMagDir(mAcc, mBaddyAttributes[PlatformSpeed], ideal_angles);
            }
        }
    }
    else if (mBaddyAttributes[PlatformMovement] == PlatformMoveLeaning)
    {
        Sint16 rolldiff = -mAngles.vz;
        if (rolldiff < -HalfTurn)
            rolldiff += FullTurn;
        if (rolldiff > HalfTurn)
            rolldiff -= FullTurn;
        if (rolldiff == 0)
            mAngVel.vz = 0;
        else
            mAngAcc.vz = rolldiff >> 3;
    }

    if (mApplyGravity != 0)
    {
        mAcc += WorldGravity;
    }

    DoPhysics();
    if (mLoopingSoundUpdate != NoLoopingSoundUpdate && TTime % mLoopingSoundUpdate == 0)
    {
        SFX_ModifyPos(mLoopingSound, mPos, 0);
    }
    mTrodUpon = 0;

}

/**
 * Hit a platform. One that can break loses health; it flashes, or shatters when
 * none is left.
 *
 * @param damage Health removed by the hit.
 * @param knock Knockback vector; platforms ignore it.
 * @param whathit Hit-category value; platforms ignore it.
 * @return Always one.
 */
Sint32 CPlatform::Hit(Sint32 damage, const CVector &knock, Sint32 whathit)
{
    mHit++;
    if (mBaddyAttributes[PlatformBreakable] != 0)
    {
        if (mHealth > 0)
        {
            mHealth -= damage;
            if (mHealth <= 0)
            {
                Die();
                Shatter_Item(M3d_GetItem(this), 0, 1);
            }
            else
            {
                Flash(3, 255, 255, 255);
            }
        }
    }
    return 1;
}

/**
 * Move and turn the platform by its speeds, and change these by the accelerations.
 * Friction slows only a platform that turns toward its target.
 */
void CPlatform::DoPhysics()
{
    mNormal.vx = mNormal.vy = mNormal.vz = 0;

    if (mBaddyAttributes[PlatformMovement] == PlatformMoveStraight)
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
        mAngles.vx = (mAngles.vx + sx) & AngleMask;
        mAngles.vy = (mAngles.vy + sy) & AngleMask;
        mAngles.vz = (mAngles.vz + sz) & AngleMask;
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
    else if (mBaddyAttributes[PlatformMovement] == PlatformMoveLeaning ||
        mBaddyAttributes[PlatformMovement] == PlatformMoveTurning)
    {
        mVel += mAcc;
        mVel %= mFric;
        mVel.KillSmall();
        mPos += mVel;

        mAngles += mAngVel;
        mAngles.Mask();
        mAngVel += mAngAcc;
        mAngVel %= mAngFric;
        mAngVel.KillSmall();
    }
}

/**
 * Set the target the platform moves to. A target it already had is not started again.
 *
 * @param pos New target position.
 */
void CPlatform::MoveTo(CVector &pos)
{
    if (mTargetPos != pos)
    {
        mTargetPos = pos;
        mSpecificFlags |= PLATFORM_FLAG_HAS_TARGET_POSITION;
    }
}

/** Called while the script is switched off. A platform does nothing then. */
void CPlatform::ProcessPattern()
{
}

/**
 * Execute one command of the platform's script. The ones that are not a platform's
 * own go to CBaddy.
 *
 * @param command  Script command; its arguments are read from the script.
 * @return One while script execution may continue, or zero after a blocking
 *         wait or destructive command.
 */
Sint32 CPlatform::ExecuteCommand(Uint16 command)
{
    switch (command)
    {
    case C_IS_BOUNCY:
    {
        Uint16 type = *mpScript++;
        mType = type;
        if (type != 0)
            mSpecificFlags |= PLATFORM_FLAG_IS_BOUNCY;
        else
            mSpecificFlags &= ~PLATFORM_FLAG_IS_BOUNCY;
        SModel *m = PSXRegion[mRegion].ppModels[mModel];
        ModelBounds *pBox = Model_Bounds(m);
        mWidth = pBox->xmax - pBox->xmin;
        mHeight = pBox->ymax - pBox->ymin;
        mDepth = pBox->zmax - pBox->zmin;
        break;
    }

    case C_WATER_CLIP:
    {
        Uint16 test_water = *mpScript++;
        if (test_water)
            mFlags |= ITEMFLAGS_INWATER;
        else
            mFlags &= ~ITEMFLAGS_INWATER;
        break;
    }

    case C_PLAY_LOOPING_SFX:
    {
        if (mLoopingSound != 0)
            SFX_Stop(mLoopingSound);
        Uint16 sound = *mpScript++;
        mLoopingSound = SFX_PlayX(sound, NormalSoundVolume, 0);
        mLoopingSoundUpdate = NoLoopingSoundUpdate;
        break;
    }

    case C_PLAY_LOOPING_POSITIONAL_SFX:
    {
        if (mLoopingSound != 0)
            SFX_Stop(mLoopingSound);
        Uint16 sound = *mpScript++;
        mLoopingSoundUpdate = *mpScript++;
        mLoopingSound = SFX_PlayPos(sound, mPos, 0);
        break;
    }

    case C_STOP_LOOPING_SFX:
        if (mLoopingSound != 0)
            SFX_Stop(mLoopingSound);
        mLoopingSound = 0;
        break;

    // The first argument is what the size gains, in percent of the model's own, the second
    // the number of frames, or zero for at once. The first step is taken here and one more
    // in each of the frames, so a gradual change goes one step too far: a mistake of the
    // original.
    case C_SCALE:
    {
        if ((mFlags & ITEMFLAGS_SCALED) == 0)
        {
            mFlags |= ITEMFLAGS_SCALED;
            mScale.vx = mScale.vy = mScale.vz = ONE;
        }
        Sint16 p = *mpScript++;
        mScaleXTimer = mScaleYTimer = mScaleZTimer = *mpScript++;
        if (mScaleXTimer != 0)
        {
            mScaleYAdjust = mScaleZAdjust = mScaleXAdjust =
                p * ONE / (mScaleXTimer * 100);
        }
        else
        {
            mScaleYAdjust = mScaleZAdjust = mScaleXAdjust =
                p * ONE / 100;
        }
        mScale.vx += mScaleXAdjust;
        mScale.vy += mScaleYAdjust;
        mScale.vz += mScaleZAdjust;
        break;
    }

    case C_SCALE_X:
    {
        if ((mFlags & ITEMFLAGS_SCALED) == 0)
        {
            mFlags |= ITEMFLAGS_SCALED;
            mScale.vx = mScale.vy = mScale.vz = ONE;
        }
        Sint16 p = *mpScript++;
        mScaleXTimer = *mpScript++;
        if (mScaleXTimer != 0)
            mScaleXAdjust = p * ONE / (mScaleXTimer * 100);
        else
            mScaleXAdjust = p * ONE / 100;
        mScale.vx += mScaleXAdjust;
        break;
    }

    case C_SCALE_Y:
    {
        if ((mFlags & ITEMFLAGS_SCALED) == 0)
        {
            mFlags |= ITEMFLAGS_SCALED;
            mScale.vx = mScale.vy = mScale.vz = ONE;
        }
        Sint16 p = *mpScript++;
        mScaleYTimer = *mpScript++;
        if (mScaleYTimer != 0)
            mScaleYAdjust = p * ONE / (mScaleYTimer * 100);
        else
            mScaleYAdjust = p * ONE / 100;
        mScale.vy += mScaleYAdjust;
        break;
    }

    case C_SCALE_Z:
    {
        if ((mFlags & ITEMFLAGS_SCALED) == 0)
        {
            mFlags |= ITEMFLAGS_SCALED;
            mScale.vx = mScale.vy = mScale.vz = ONE;
        }
        Sint16 p = *mpScript++;
        mScaleZTimer = *mpScript++;
        if (mScaleZTimer != 0)
            mScaleZAdjust = p * ONE / (mScaleZTimer * 100);
        else
            mScaleZAdjust = p * ONE / 100;
        mScale.vz += mScaleZAdjust;
        break;
    }

    case C_DAMAGE_BRUCE:
        mBruceHealthAdjust = *mpScript++;
        break;

    case C_BOUNDING_BOX_CHECK_ON:
    {
        Uint16 x = *mpScript++;
        Uint16 y = *mpScript++;
        Uint16 z = *mpScript++;
        mBoundingBox.vx = x << (FRACBITS - 1);
        mBoundingBox.vy = y << (FRACBITS - 1);
        mBoundingBox.vz = z << (FRACBITS - 1);
        mSpecificFlags |= PLATFORM_FLAG_BOUNDING_BOX_CHECK;
        break;
    }

    // Nothing sets mTrodUpon, so this waits forever.
    case C_WAIT_UNTIL_STOOD_ON:
        if (mTrodUpon == 0)
        {
            mpScript--;
            return 0;
        }
        break;

    case C_MOVE_TO_ABSOLUTE:
    {
        Sint32 *p_pos = WHOLE_WORDS(Sint32, mpScript);
        CVector pos;
        pos.vx = *p_pos++;
        pos.vy = *p_pos++;
        pos.vz = *p_pos++;
        pos <<= FRACBITS;
        mpScript = (Uint16 *)p_pos;
        MoveTo(pos);
        break;
    }

    case C_MOVE_TO_NODE:
    {
        Uint16 node = *mpScript++;
        if (node & BASE_VARIABLE)
            node = GetVariable(node);
        CVector pos;
        Trig_GetPosition(pos, node);
        MoveTo(pos);
        break;
    }

    case C_MOVE_TO_RELATIVE:
    {
        Sint32 *p_pos = WHOLE_WORDS(Sint32, mpScript);
        CVector pos;
        pos.vx = *p_pos++;
        pos.vy = *p_pos++;
        pos.vz = *p_pos++;
        pos <<= FRACBITS;
        pos += mPos;
        mpScript = (Uint16 *)p_pos;
        MoveTo(pos);
        break;
    }

    case C_DIE_QUIETLY:
        Die();
        return 0;

    case C_SHATTER:
        mFlags |= ITEMFLAGS_INACTIVE;
        Die();
        Shatter_Item(M3d_GetItem(this), 0, 0);
        return 0;

    default:
        return CBaddy::ExecuteCommand(command);
    }
    return 1;
}

/**
 * Set a variable of the platform from its script: its gravity, model, movement
 * and angles here, and every other one in CBaddy.
 *
 * @param variable Script variable identifier to consume.
 */
void CPlatform::SetVariable(Uint16 variable)
{
    switch (variable)
    {
    case V_APPLY_GRAVITY:
        mApplyGravity = *mpScript++;
        break;
    case V_MODEL:
        mModel = *mpScript++;
        break;
    case V_MODEL_CHECKSUM:
    {
        Uint32 *p_checksum = WHOLE_WORDS(Uint32, mpScript);
        mModel = Spool_GetModel(*p_checksum, mRegion);
        mpScript = (Uint16 *)(p_checksum + 1);
        mFlags &= ~ITEMFLAGS_INACTIVE;
        break;
    }
    case V_VELOCITY:
    {
        Sint16 x = CBaddy::GetScriptValue();
        Sint16 y = CBaddy::GetScriptValue();
        Sint16 z = CBaddy::GetScriptValue();
        mVel.Set(x << FRACBITS, y << FRACBITS,
                 z << FRACBITS);
        break;
    }
    case V_ANGLES:
    {
        Sint16 x = CBaddy::GetScriptValue();
        Sint16 y = CBaddy::GetScriptValue();
        Sint16 z = CBaddy::GetScriptValue();
        mAngles.Set(x, y, z);
        break;
    }
    case V_ANGULAR_VELOCITY:
    {
        Sint16 x = CBaddy::GetScriptValue();
        Sint16 y = CBaddy::GetScriptValue();
        Sint16 z = CBaddy::GetScriptValue();
        mAngVel.Set(x, y, z);
        break;
    }
    case V_ANGULAR_ACCELERATION:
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
 * Read a script variable. The timer of the frames since somebody stood on the platform is
 * its own, though it counts every frame; the rest are those of every baddy.
 *
 * @param variable Script variable identifier.
 * @return The signed script value.
 */
Sint16 CPlatform::GetVariable(Uint16 variable)
{
    if (variable == V_NOT_TROD_UPON_TIMER)
    {
        return mNotTrodUponTimer;
    }
    return CBaddy::GetVariable(variable);
}

/**
 * Knock over the things that the skater touched on the way from the last position
 * to this one. The first skater grunts even when the second one hit it: a mistake of the
 * original.
 *
 * @param pSkater Skater whose movement is tested.
 */
void Platform_HandleBounce(CBruce *pSkater)
{
    CItem *pItem;
    Sint32 tmp;
    Sint32 LP1, RP1;
    Sint32 FP1, BP1;
    Sint32 UP1, DP1;

    LP1 = pSkater->mOldPos.vx;
    RP1 = pSkater->mPos.vx;
    if (RP1 < LP1)
    {
        tmp = LP1;
        LP1 = RP1;
        RP1 = tmp;
    }
    LP1 -= BOX_EXTENSION;
    RP1 += BOX_EXTENSION;

    UP1 = pSkater->mOldPos.vy;
    DP1 = pSkater->mPos.vy;
    if (DP1 < UP1)
    {
        tmp = UP1;
        UP1 = DP1;
        DP1 = tmp;
    }
    UP1 -= BOX_EXTENSION;
    DP1 += BOX_EXTENSION;

    FP1 = pSkater->mOldPos.vz;
    BP1 = pSkater->mPos.vz;
    if (BP1 < FP1)
    {
        tmp = FP1;
        FP1 = BP1;
        BP1 = tmp;
    }
    FP1 -= BOX_EXTENSION;
    BP1 += BOX_EXTENSION;

    for (pItem = EnvironmentalObjectList; pItem != 0; pItem = pItem->mNextItem)
    {
        if (pItem->mFlags & ITEMFLAGS_ISPLATFORM)
        {
            CPlatform *platform = (CPlatform *)pItem;
            if (platform->mSpecificFlags & PLATFORM_FLAG_IS_BOUNCY)
            {
                pItem->mFlags |= ITEMFLAGS_NONCOLLIDABLE;
                if (!(platform->mSpecificFlags & PLATFORM_FLAG_IS_BOUNCING))
                {
                    SModel *m = PSXRegion[pItem->mRegion].ppModels[pItem->mModel];
                    ModelBounds *pBox = Model_Bounds(m);
                    if (RP1 >= pItem->mPos.vx + pBox->xmin * ONE &&
                        LP1 <= pItem->mPos.vx + pBox->xmax * ONE &&
                        BP1 >= pItem->mPos.vz + pBox->zmin * ONE &&
                        FP1 <= pItem->mPos.vz + pBox->zmax * ONE &&
                        DP1 >= pItem->mPos.vy + pBox->ymin * ONE &&
                        UP1 <= pItem->mPos.vy + pBox->ymax * ONE)
                    {
                        platform->Bounce(SKATER_FIRST, pSkater->mVel);
                    }
                }
            }
        }
    }
}
