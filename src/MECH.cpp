// MECH.cpp -- Skater (CBruce) construction, trick history, glow, lighting,
// shadow, blood, water and per-frame update.

#include "TYPES.h"
#include "MECHLIST.h"
#include "M3DMATHS.h"
#include "BIT.h"
#include "CAMERALIST.h"
#include "PHYSICS.h"
#include "SKATERANIMS.h"
#include "GLEVEL.h"
#include "GENERATELEVEL.h"
#include "EXP.h"
#include "SFX.h"
#include "MECH.h"
#include "BOARDSTATSSTATE.h"
#include "MAIN.h"
#include "CAREER.h"
#include "STATS.h"
#include "BADDY.h"
#include "FRONT.h"
#include "MEM.h"
#include "MIPS.h"
#include "M3D.h"
#include "M3DUTILS.h"
#include "M3DFACE.h"
#include "M3DZONE.h"
#include "globals.h"
#include "OB.h"
#include "CPOWERUP.h"
#include "POWERUP.h"
#include "PAD.h"
#include "TEXTEFFECTS.h"
#include "PSXREGION.h"
#include "M3DCOLIJ.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "SKATERHOOKS.h"
#include "CBIT.h"
#include "CSPARK.h"
#include "SVIDEOINFO.h"
#include "SLIGHT.h"
#include "CCAMERA.h"
#include "FONT.h"
#include "UTILS.h"
#include "CFLATRIPPLE.h"
#include "VIDEO.h"
#include <STDIO.H>
#include "GSKATER_STATE.h"
#include "VIDEOINFO.h"
#include "HEADBLOODATFRAME.h"
#include "RCOSSIN.h"
#include "GPUCODES.h"

/** Skater for whom trigger scripts and collision checks run. */
CBruce *pCurrentPlayer = 0;

/** Number of skaters in MechList. */
Sint32 NumMechs = 0;

/** The skaters, newest first. */
CBody *MechList = 0;

/** Light of the skater in a park made with the editor. */
SLight Skater_DefaultLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {-3857, 0, 1380},
    },
    0,
    {
        {640, 2944, 320},
        {640, 2944, 320},
        {640, 2944, 320},
    },
    0,
    {2176, 2176, 2176},
};

/** Light of the skater on every other level. */
SLight Skater_MarsLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {-3857, 0, 1380},
    },
    0,
    {
        {192, 786, 3072},
        {192, 705, 2628},
        {192, 1088, 1992},
    },
    0,
    {1664, 1664, 1664},
};

/**
 * Hook packets indexed by skater type. Two header shorts precede the head
 * and vehicle-impact hooks. Each hook holds three offsets and a part index.
 */
Sint16 SkaterHooks[SkaterStatsCount][10] = {
    {0, 1, 0, 0, 0, 18, 0, 0, 0, 3},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 12, 0, 0, 0, 0},
    {},
    {},
    {},
};

/** Animation frame that emits head blood for each skater model. */
Sint16 HeadBloodAtFrame[SkaterStatsCount] = {
    19, -1, 17, 17, 17, 17, 17, 17, 17, 17, 17, 0, 0, 0,
};

/**
 * Hide the skateboard: the model parts of the board and of its two pairs of
 * wheels.
 */
void CBruce::BoardOff()
{
    mSubObjectDisplayMask |=
        (1 << Stats[mSkaterType].Board) |
        (1 << Stats[mSkaterType].Wheel1) |
        (1 << Stats[mSkaterType].Wheel2);
}

/**
 * Show the skateboard again.
 */
void CBruce::BoardOn()
{
    mSubObjectDisplayMask &=
        ~((1 << Stats[mSkaterType].Board) |
          (1 << Stats[mSkaterType].Wheel1) |
          (1 << Stats[mSkaterType].Wheel2));
}

/**
 * Fill a GBoardStats entry with the ollie, speed, air and balance bonuses of
 * this skater's best unlocked board: the one before the first board that needs
 * more tapes than the skater has in the career.  In a two-player game the four
 * bonuses are cleared instead.
 *
 * @param Skater  Index of the GBoardStats entry to fill.
 */
void CBruce::GetStats(Sint32 Skater)
{
    if (GNumberOfPlayers == 1)
    {
        Sint32 highest_board = 0;
        while (highest_board < SkaterBoardCount - 1)
        {
            if (GCareer.CharacterProgress[mSkaterType].NumTapes <
                Stats[mSkaterType].Boards[highest_board + 1].TapesToUnlock)
                break;
            highest_board++;
        }

        GBoardStats[Skater].ollie = Stats[mSkaterType].Boards[highest_board].ollie;
        GBoardStats[Skater].speed = Stats[mSkaterType].Boards[highest_board].speed;
        GBoardStats[Skater].air = Stats[mSkaterType].Boards[highest_board].air;
        GBoardStats[Skater].balance =
            Stats[mSkaterType].Boards[highest_board].balance;
    }
    else
    {
        GBoardStats[Skater].ollie = 0;
        GBoardStats[Skater].speed = 0;
        GBoardStats[Skater].air = 0;
        GBoardStats[Skater].balance = 0;
    }
}

/** Sixtieths of a second after a menu in which its buttons do not make the skater jump or grind. */
enum { InhibitFrames = 10 };

/** How far below the skater its shadow can fall, and how far it would have to fall to be gone. */
enum { ShadowReach = 4000, ShadowFadeDistance = 4300 };

/** Height above the skater from which the ground for his shadow is looked for, and how level it has to be. */
enum { ShadowProbeHeight = 50, ShadowGroundNormal = -1900 };

/** Lights that a skater's shadow has room for. */
enum { ShadowLightCapacity = 4 };

/**
 * Construct a skater and establish its gameplay, orientation, shadow, and
 * controller defaults before attaching it to the live mech list.
 */
CBruce::CBruce() : mPanelData(this)
{
    mTrickGravity = DefaultTrickGravity;
    mAnimSpeed = CSuper::AnimationFrameUnit;
    mpBoardStats = (BoardStats *)-1;

    if (Levels[GLevel].isCompetition && GGame == GAME_CAREER)
        mPlayTime = PlayTicksPerMinute + PlayTimeOffset;
    else if (GGame == GAME_HORSE)
        mPlayTime = 10 * PlayTicksPerSecond + PlayTimeOffset;
    else
        mPlayTime = 2 * PlayTicksPerMinute + PlayTimeOffset;

    mFlags |= ITEMFLAGS_SCALED;
    mScale.Set(ONE, ONE, ONE);

    // A mistake: CreateSkatersAndCameras has not given the skater a board yet,
    // so this reads the bonus of the board from the start of the memory.
    mMaxKickSpeed = SKATER_SPEED_LIMIT(this, KickSpeedPoints);

    mOnRail = 0;
    mStickToRail = 0;
    mSameRailTimer = 0;
    mDontStickTimer = 0;
    mDontStickRail = -1;
    mSFXGrind = 0;
    mSFXGround = 0;
    mTruckSqueak = 0;
    mPhysicsState = PHYSICS_ON_GROUND;
    mOldPhysicsState = PHYSICS_ON_GROUND;
    mManIsCrouched = 0;
    mManIsJumping = 0;
    mJumpPending = 0;
    mDoingATrick = 0;
    mApplyJumpForce = 0;
    mComboCounter = 0;
    mExtraFlags |= CSuper::EXTRAFLAGS_USEMATRIX;

    History_Reset();

    mStickToInvisible = 0;
    mIsOnTaggedPoly = 0;
    mLastFallLine.Set(0, 0, 0);
    mFallLineAdjustment = 0;
    mLastPolyNormal.vx = 0;
    mLastPolyNormal.vy = -ONE;
    mLastPolyNormal.vz = 0;
    mPitchAngle = 0;
    mLeanAngle = 0;
    mAnimLeanAngle = 0;
    mKickLockout = 0;

    mRotationMatrix.m[0][0] = -ONE;
    mRotationMatrix.m[1][0] = 0;
    mRotationMatrix.m[2][0] = 0;
    mRotationMatrix.m[0][1] = 0;
    mRotationMatrix.m[1][1] = -ONE;
    mRotationMatrix.m[2][1] = 0;
    mRotationMatrix.m[0][2] = 0;
    mRotationMatrix.m[1][2] = 0;
    mRotationMatrix.m[2][2] = -ONE;

    FRUVectorsFromRotMatrix();
    mOldRotationMatrix = mRotationMatrix;

    mOldNormal.vx = mRotationMatrix.m[0][1];
    mOldNormal.vy = mRotationMatrix.m[1][1];
    mOldNormal.vz = mRotationMatrix.m[2][1];
    COPYVEC(mNormal, mOldNormal);
    mSameNormal = 0;

    AttachTo(&MechList);
    NumMechs++;
    mCBodyFlags &= ~CBODY_RADIALSUSPENSION;
    if (NumMechs == 1)
        mPad = &Pad[0];
    else
        mPad = &Pad[1];
    mAngFric.Set(5, 1, 5);

    if (GNumberOfPlayers == 1)
    {
        // Only the first of four allocated shadow lights is active.
        mShadowLights = 1;
        mpShadowSource = (SVECTOR *)Mem_New(ShadowLightCapacity * sizeof(*mpShadowSource), SMALLHEAP, 1);
        mpShadowRGB = (CVECTOR *)Mem_New(ShadowLightCapacity * sizeof(*mpShadowRGB), SMALLHEAP, 1);

        mpShadowSource->vx = 0;
        mpShadowSource->vy = -ONE;
        mpShadowSource->vz = 0;
        mpShadowRGB->r = 128;
        mpShadowRGB->g = 128;
        mpShadowRGB->b = 128;
    }
    else
    {
        ShadowOn();
        UpdateShadow();
    }

    CAMERA_FIRST->SetMode(CAMERAMODE_NORMAL);
    mpLight = &Skater_DefaultLight;
    if (!GenerateLevel)
        mpLight = &Skater_MarsLight;
}

/**
 * Stop the skater's looping sounds, release its shadow buffers and remove it
 * from the live mech list.
 */
CBruce::~CBruce()
{
    if (mSFXGrind != 0)
    {
        SFX_Stop(mSFXGrind);
        mSFXGrind = 0;
    }

    if (mSFXGround != 0)
    {
        SFX_Stop(mSFXGround);
        mSFXGround = 0;
    }

    if (mpShadowSource != 0)
    {
        Mem_Delete(mpShadowSource);
    }

    if (mpShadowRGB != 0)
    {
        Mem_Delete(mpShadowRGB);
    }

    DeleteFrom(&MechList);
    NumMechs--;
    DeleteStuff();
}

/**
 * Hash a trick for the trick history.  The low bit of Spins seeds the
 * checksum; for each character of the name the checksum is rotated left one
 * bit and the character is XORed in.
 *
 * @param pName  Trick name.
 * @param Spins  Spin and stance value; only its low bit is hashed.
 * @return The checksum.
 */
Sint32 History_Checksum(char *pName, Sint32 Spins)
{
    Sint32 c = Spins & 1;
    while (*pName != '\0')
    {
        Sint32 top_bit = (c & 0x80000000) >> 31;
        c = (c << 1) + top_bit;
        c ^= *pName++;
    }
    return c;
}

/**
 * Search the skater's trick history for an entry with the checksum of the
 * trick name and the low bit of Spins.
 *
 * @param pName  Trick name.
 * @param Spins  Spin and stance value; only its low bit is hashed.
 * @return Matching history index, or NotInHistory when absent.
 */
Sint32 CBruce::History_Find(char *pName, Sint32 Spins)
{
    Sint32 c = History_Checksum(pName, Spins);
    for (Sint32 i = 0; i < mHistoryPos; i++)
    {
        if (mHistory[i].Checksum == c)
            return i;
    }
    return NotInHistory;
}

/**
 * Empty the skater's trick history.
 */
void CBruce::History_Reset()
{
    mHistoryPos = 0;
}

/**
 * Count one more performance of a trick in the skater's history.  Entries are
 * keyed by the checksum of the trick name and the low bit of Spins.  A trick
 * not yet in the history gets a new entry (overwriting entry 0 once all 100
 * are in use); the entry's count is then incremented and returned, so the
 * trick panel can depreciate repeated tricks.
 *
 * @param pName  Trick name.
 * @param Spins  Spin and stance value (spins * 2 + switch stance, from the
 *               trick panel); only its low bit is hashed.
 * @return Updated occurrence count for the history entry.
 */
Sint32 CBruce::History_Add(char *pName, Sint32 Spins)
{
    Sint32 i = History_Find(pName, Spins);
    if (i == NotInHistory)
    {
        if (mHistoryPos < MAX_HISTORY)
        {
            i = mHistoryPos++;
        }
        else
        {
            i = 0;
        }
        mHistory[i].Checksum = History_Checksum(pName, Spins);
        mHistory[i].Count = 0;
    }
    mHistory[i].Count++;
    return mHistory[i].Count;
}

/**
 * Move a color component of the glow toward its target by at most Speed.
 *
 * @param A  Current glow component.
 * @param B  Target glow component.
 * @param Speed  Maximum change for this update.
 * @return Component value moved toward the target.
 */
Sint32 GlowTowards(Sint32 A, Sint32 B, Sint32 Speed)
{
    if (A < B)
    {
        if (A + Speed > B)
        {
            return B;
        }
        return A + Speed;
    }
    else
    {
        if (A - Speed < B)
        {
            return B;
        }
        return A - Speed;
    }
}

/**
 * Move each channel of the skater's glow toward its target at mGlowSpeed.
 * When the target is reached and a fade-down speed is set, the target becomes
 * black and the glow fades at that speed.  While any channel is lit the
 * skater's ellipsoid takes the glow's color; otherwise its color is cleared.
 */
void CBruce::GlowUpdate()
{
    mGlowR = GlowTowards(mGlowR, mTargetGlowR, mGlowSpeed);
    mGlowG = GlowTowards(mGlowG, mTargetGlowG, mGlowSpeed);
    mGlowB = GlowTowards(mGlowB, mTargetGlowB, mGlowSpeed);
    if (mGlowR == mTargetGlowR &&
        mGlowG == mTargetGlowG &&
        mGlowB == mTargetGlowB)
    {
        if (mGlowDownSpeed != 0)
        {
            mTargetGlowR = 0;
            mTargetGlowG = 0;
            mTargetGlowB = 0;
            mGlowSpeed = mGlowDownSpeed;
            mGlowDownSpeed = 0;
        }
    }
    if ((mGlowR | mGlowG | mGlowB) != 0)
    {
        mEllipsoidRGB = (SemiTransparentCode << 24) | mGlowR | (mGlowG << 8) | (mGlowB << 16);
        mEllipsoidScale = 2 * ONE;
        mEllipsoidOTPushback = 10;
    }
    else
    {
        mEllipsoidRGB = 0;
    }
}

/**
 * Set up the lighting of the skater; does nothing.
 */
void CBruce::DoLightingSetup()
{
}

/**
 * Set the skater's brightness from the color of a face, then call
 * DoLightingSetup.  The three components of the color are averaged, for a
 * Gouraud face those of all its corners, and the average is multiplied by three.
 *
 * @param p_face  Face whose color lights the skater.
 * @param p_item  Item the face belongs to; its region holds the color table.
 */
void CBruce::CalculateDynamicLighting(
    Uint32 *p_face, Item *p_item)
{
    Uint16 flags = M3dFace_Header(p_face).Flags;

    if ((flags & FACEFLAGS_VERTEXCOLOURS) != 0)
    {
        Uint32 *pColourTable = PSXRegion[p_item->Region].pColourTable;
        Sint32 vertices = 4;
        mBrightness = 0;
        if ((flags & FACEFLAGS_TRIANGLE) != 0)
            vertices = 3;

        for (Sint32 i = 0; i < vertices; i++)
        {
            // A Gouraud face has a color-table index for each vertex in place of its color.
            Uint32 rgb = pColourTable[((Uint8 *)&p_face[CFACE_COLOUR])[i]] & RGBMask;
            mBrightness += rgb & 0xff;
            mBrightness += (rgb >> 8) & 0xff;
            mBrightness += (rgb >> 16) & 0xff;
        }
        mBrightness /= vertices * 3;
    }
    else
    {
        Uint32 rgb = M3dFace_Header(p_face).color & RGBMask;
        mBrightness = (rgb & 0xff) + ((rgb >> 8) & 0xff) + ((rgb >> 16) & 0xff);
        mBrightness /= 3;
    }
    mBrightness *= 3;
    DoLightingSetup();
}

/**
 * Copy the pad's analog movement stick into mAX and mAY, negating the
 * left/right value while the flip-screen cheat is on.
 */
void CBruce::ReadAnalogueInput()
{
    mAY = mPad->AnalogueMoveForwardsBackwards;
    mAX = mPad->AnalogueMoveLeftRight;
    if (Cheat_FlipScreen != 0)
        mAX = -mAX;
}

/**
 * Get the world position of one of the skater's model hooks.
 *
 * @param pos  Receives the hook's world position.
 * @param hook  Model hook index.
 */
void CBruce::GetHookPosition(CVector &pos, Uint8 hook)
{
    M3dUtils_GetHookPosition((VECTOR *)&pos, this, hook);
}

/**
 * Mark the skater dead, unless it already is.
 */
void CBruce::Die()
{
    if (IsDead())
        return;

    mCBodyFlags |= CBODY_ZOMBIE;
    Hide();
}

/**
 * Delete the skater's extra resources; does nothing.
 */
void CBruce::DeleteStuff()
{
}

/**
 * Accept a hit without reacting to it.
 *
 * @param Damage  Damage the hit would apply.
 * @param knock  Knockback vector supplied by the caller.
 * @param whathit  Kind of hit.
 * @return Always 1.
 */
Sint32 CBruce::Hit(Sint32 Damage, const CVector &knock, Sint32 whathit)
{
    return 1;
}

/**
 * Respond to touching another body; does nothing.
 *
 * @param pOb  Body with which the skater collided.
 */
void CBruce::CollideWithObject(CBody *pOb)
{
}

/**
 * Place the skater's shadow with a line check ShadowReach units straight down,
 * starting 50 units along the skater's up axis in a one-player game.  When it
 * hits a surface no steeper than about 62 degrees and the skater is neither
 * grinding nor planting a hand, the hit position and normal become the
 * shadow's, and in a one-player game the shadow light darkens with the
 * distance; otherwise the shadow lights are switched off.
 */
void CBruce::DoShadowCheck()
{
    SLineInfo line_info;

    FRUVectorsFromRotMatrix();

    if (GNumberOfPlayers == 1)
    {
        line_info.StartCoords.vx = mPos.vx + mUp.vx * ShadowProbeHeight;
        line_info.StartCoords.vy = mPos.vy + mUp.vy * ShadowProbeHeight;
        line_info.StartCoords.vz = mPos.vz + mUp.vz * ShadowProbeHeight;
    }
    else
    {
        line_info.StartCoords.vx = mPos.vx;
        line_info.StartCoords.vy = mPos.vy;
        line_info.StartCoords.vz = mPos.vz;
    }

    line_info.EndCoords.vx = line_info.StartCoords.vx;
    line_info.EndCoords.vy = line_info.StartCoords.vy + ShadowReach * ONE;
    line_info.EndCoords.vz = line_info.StartCoords.vz;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);

    if (line_info.pItem &&
        line_info.Normal.vy < ShadowGroundNormal &&
        mPhysicsState != PHYSICS_ON_RAIL &&
        mPhysicsState != PHYSICS_IN_HANDPLANT)
    {
        COPYVEC(mShadowPos, line_info.Position);
        COPYVEC(mShadowNormal, line_info.Normal);

        if (GNumberOfPlayers == 1)
        {
            // The light darkens the ground less the farther it is below.
            mShadowLights = 1;
            mpShadowRGB->r = mpShadowRGB->g = mpShadowRGB->b =
                ((ShadowFadeDistance - line_info.Distance) << 7) / ShadowReach;
        }
    }
    else
    {
        mShadowLights = 0;
    }
}

/**
 * Initialize the item from its model name, then attach the hook table for
 * this skater type.
 *
 * @param pName  Name of the skater model.
 */
void CBruce::InitItem(char *pName)
{
    CItem::InitItem(pName);
    M3dUtils_ReadHooksPacket(this, SkaterHooks[mSkaterType]);
}

/**
 * Turn the skater around when its front axis points along its velocity: the
 * front and right axes of the rotation matrix are negated and the model is
 * mirrored. Does nothing during a handplant.
 *
 * @return 1 when the orientation was flipped, otherwise 0.
 */
Sint32 CBruce::FlipToVelocity()
{
    if (mAnim == SKATER_ANIM_HANDPLANT)
        return 0;

    if (Mips_CVecDotProd(&mFront, &mVel) > 5 * ONE)
    {
        mFront.vx = mRotationMatrix.m[0][2] = -mFront.vx;
        mFront.vy = mRotationMatrix.m[1][2] = -mFront.vy;
        mFront.vz = mRotationMatrix.m[2][2] = -mFront.vz;
        mRight.vx = mRotationMatrix.m[0][0] = -mRight.vx;
        mRight.vy = mRotationMatrix.m[1][0] = -mRight.vy;
        mRight.vz = mRotationMatrix.m[2][0] = -mRight.vz;
        mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM;
        return 1;
    }

    return 0;
}

/**
 * Spray blood from one of the skater's hook points, unless blood is switched
 * off (Cheat_Blood zero).  The splat is reported to the video recorder, then
 * up to MaxBloodBits dark-red sparks (capped at MaxBitsForEffects live bits in total) are
 * launched through a trajectory cone chosen by body part, carrying the
 * skater's velocity and stopping at the floor found by a vertical collision
 * line through the hook.  Spawning stops early when free memory runs low.
 *
 * @param BodyPart  Hook index used as the emission point.
 * @param MaxBloodBits  Maximum number of spark particles to create.
 */
void CBruce::BloodSplat(Sint32 BodyPart, Sint32 MaxBloodBits)
{
    if (Cheat_Blood != 0)
    {
        Video_BloodSplat(this, BodyPart, MaxBloodBits);

        if (BitCount < MaxBitsForEffects)
        {
            CSVector v;
            CVector Pos;
            CSVector Cone;
            Sint32 Bits;
            Sint32 FloorY;
            SLineInfo BloodLine;

            v.vx = -QuarterTurn;
            v.vy = 0;
            v.vz = 0;
            Bit_SetSparkTrajectory(v);

            switch (BodyPart)
            {
            case SKATER_HEAD_BLOOD_HOOK:
                Cone.Set(1200, 800, 0);
                break;
            case SKATER_PELVIS_BLOOD_HOOK:
                Cone.Set(1600, 1600, 0);
                break;
            default:
                Cone.Set(1200, 800, 0);
                break;
            }
            Bit_SetSparkTrajectoryCone(Cone);
            Bit_SetSparkRGB(72, 0, 0);
            Bit_SetSparkFadeRGB(0, 0, 0);
            GetHookPosition(Pos, BodyPart);

            SparkSemiTrans = false;
            UseCacheForBits = 0;

            Bits = MaxBitsForEffects - BitCount;
            if (MaxBloodBits < Bits)
                Bits = MaxBloodBits;

            BloodLine.StartCoords.vx = Pos.vx;
            BloodLine.StartCoords.vy = Pos.vy - 40 * ONE;
            BloodLine.StartCoords.vz = Pos.vz;
            BloodLine.EndCoords.vx = Pos.vx;
            BloodLine.EndCoords.vy = Pos.vy + 800 * ONE;
            BloodLine.EndCoords.vz = Pos.vz;
            M3dColij_InitLineInfo(&BloodLine);
            M3dZone_LineToItem(&BloodLine, 1);

            if (BloodLine.pItem != 0)
                FloorY = BloodLine.Position.vy - 4 * ONE;
            else
                FloorY = Pos.vy - 4 * ONE;

            Pos.vy -= 30 * ONE;

            for (Sint32 i = 0; i < Bits; i++)
            {
                // A mistake: this leaves without setting the two back as below.
                if (Mem_GetFree(BIGHEAP) < MinMemoryForEffects)
                    return;
                Bit_SetSparkSize((i & 1) + 1);
                CSpark *pSpark = new CSpark(
                    Pos, (i >> 2) + 14, 5 * ONE / 2 + i * 256, (i & 7) + 50);
                pSpark->mVel += mVel;
                pSpark->mFloorY = FloorY;
            }

            UseCacheForBits = 1;
            SparkSemiTrans = true;
        }
    }
}

/**
 * Update the skater for one frame: record or play back the replay, read the
 * pad, move, touch other bodies and pickups, and find the shadow. The skill
 * numbers of the first skater are shown while the frame rate cheat or the
 * override of the skills is on.
 */
void CBruce::AI()
{
    if (GamePaused != 0)
        return;

    if (CAMERA_FIRST->InCompetitionIntro())
    {
        mPlayTime = XFrames + PlayTicksPerMinute + PlayTimeOffset;
        return;
    }

    if (mJumpInhibit != 0 &&
        XFrames - mJumpInhibit > InhibitFrames)
    {
        mJumpInhibit = 0;
    }
    if (mRailInhibit != 0 &&
        XFrames - mRailInhibit > InhibitFrames)
    {
        mRailInhibit = 0;
    }

    SVideoInfo *VInfo;
    if (this == MechList)
        VInfo = &GVInfo1;
    else
        VInfo = &GVInfo2;

    switch (VInfo->VideoMode)
    {
    case VIDEO_RECORD:
        Video_Record(this);
        break;
    case VIDEO_PLAYBACK:
        Video_Playback(this);
        return;
    }

    mDistToCurrentRail = 100;
    mRGB = DefaultSkaterRGB;
    ReadAnalogueInput();
    DoPhysics();
    HandleWater();

    // Nothing sets this bit, so the time in the air always counts up.
    if (!((mCollision >> 1) & 1))
        ++mInAirTimer;
    else
        mInAirTimer = 0;

    if (mJumpTimer != 0)
        --mJumpTimer;

    CVector nearest;
    CBody *pOb = M3dColij_LineToSphere(
        mOldPos, mPos, nearest, BaddyList, 0, ONE);
    if (pOb != 0)
        CollideWithObject(pOb);

    pOb = M3dColij_LineToSphere(
        mOldPos, mPos, nearest, PowerUpList, 0, ONE);
    if (pOb != 0)
        ((CPowerUp *)pOb)->TakeEffect(this);

    if (mPhysicsState != PHYSICS_ON_GROUND ||
        Abs(mPos.vy - mLastShadowCheckHeight) >= ShadowCheckStep)
    {
        mLastShadowCheckHeight = mPos.vy;
        DoShadowCheck();
    }
    else
    {
        mShadowPos.vx = mPos.vx;
        mShadowPos.vz = mPos.vz;
    }

    if (mHealth < 0)
        mHealth = 0;

    if ((Cheat_FPS != 0 || Cheat_StatsOverride != 0) &&
        this == GSkater[0])
    {
        static char lm[30];

        sprintf(
            lm,
            "%d %d %d %d",
            SKATER_STAT(this, Toughness, ollie),
            SKATER_STAT(this, Speed, speed),
            SKATER_STAT(this, Air, air),
            SKATER_STAT(this, Balance, balance));
        Font_String(
            420, 200, lm, 90, 90, 100, 0);
    }
}

/**
 * Track whether a one-player skater is in water.  Once the water level is
 * above a point 25 units below the skater's origin the skater is drawn as in
 * water, with a splash sound on entry, and every fourth frame a ripple is
 * spawned on the surface at a random point 16 to 39 units from the skater.
 * Out of the water the skater is drawn normally.
 */
void CBruce::HandleWater()
{
    if (GNumberOfPlayers == 2)
        return;

    Sint32 WaterLevel;
    if (this == MechList)
    {
        WaterLevel = CurrentWaterLevel;
    }
    else
    {
        // Never used: only a game for two has a second skater.
        WaterLevel = CurrentWaterLevel2;
    }

    Sint32 bottom = mPos.vy + 25 * ONE;
    if (WaterLevel < bottom)
    {
        if (!(mFlags & ITEMFLAGS_INWATER))
            SFX_PlayX(SND_SPLASH1, NormalSoundVolume, 0);
        mFlags |= ITEMFLAGS_INWATER;

        if (!(TTime & 3))
        {
            CVector p = mPos;
            p.vy = WaterLevel;

            Sint32 offset = Rnd(24) + 16;
            Sint32 angle = Rnd(FullTurn);
            p.vx += offset * Sine(angle);
            p.vz += offset * Cosine(angle);

            new CFlatRipple(
                p, Rnd(24) + 40, 221, 238, 255, 12, Rnd(3) + 4);
        }
    }
    else
    {
        mFlags &= ~ITEMFLAGS_INWATER;
    }
}

/**
 * Play the sounds for a skater bumping off a wall, car or bouncer.  Terrain
 * types 7 and 9 of the last collision face add an impact sound (type 9 uses
 * a different sample at Roswell), then the skater grunts: a fixed sample for Elissa Steamer and
 * one unassigned combo ID, otherwise one of three random grunts.
 *
 * @param pSkater  Skater that bumped into something.
 */
void SFX_Grunt(CBruce *pSkater)
{
    switch (Face_Terrain)
    {
    case 7:
        SFX_PlayX(SND_FENCEHIT2, NormalSoundVolume, 0);
        break;
    case 9:
        if (GLevel == RoswellLevel)
            SFX_PlayX(SND_BUMP_TERRAIN9_ROSWELL, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_SMACKMETAL, NormalSoundVolume, 0);
        break;
    }

    if (Stats[pSkater->mSkaterType].ComboID == COMBO_STEAMER ||
        Stats[pSkater->mSkaterType].ComboID == COMBO_SKATER)
        SFX_PlayX(SND_WOMAN_GRUNT, NormalSoundVolume, 0);
    else
        SFX_PlayX(Rnd(3) + SND_GRUNT2, NormalSoundVolume, 0);
}

/** Board-stat bonuses for each player, filled by CBruce::GetStats. */
BoardStats GBoardStats[2] = {};
