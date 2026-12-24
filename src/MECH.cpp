// MECH.cpp -- Skater (CBruce) construction, trick history, glow, lighting,
// shadow, blood, water and per-frame update

// File-local declarations.

#include "TYPES.h"
#include "MECHLIST.h"
#include "BIT.h"
#include "CAMERALIST.h"
#include "PHYSICS.h"
#include "GLEVEL.h"
#include "GENERATELEVEL.h"
#include "EXP.h"
#include "SFX.h"
#include "MECH.h"
#include "BAIL.h"
#include "BOARDSTATSSTATE.h"
#include "MAIN.h"
#include "CAREER.h"
#include "STATS.h"
#include "SKATERRATINGS.h"
#include "BADDY.h"
#include "FRONT.h"
#include "MEM.h"
#include "MIPS.h"
#include "M3D.h"
#include "M3DUTILS.h"
#include "M3DZONE.h"
#include "globals.h"
#include "OB.h"
#include "CPOWERUP.h"
#include "POWERUP.h"
#include "PAD.h"
#include "FONTTOOLS.h"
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

struct CBody;
struct CSuper;
struct CBruce;
struct EditorOutModel;
struct EditorInModel;
struct LevelGenerator;
struct CBaddy;

// Externals

/** Active skater used by script and collision systems. */
CBruce *pCurrentPlayer = 0;
Sint32 NumMechs = 0;
CBody *MechList = 0;

/** Skater light used on levels built in the level editor (GenerateLevel set). */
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

/** Skater light used on every level not built in the level editor. */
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
Sint16 SkaterHooks[14][10] = {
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
Sint16 HeadBloodAtFrame[14] = {
    19, -1, 17, 17, 17, 17, 17, 17, 17, 17, 17, 0, 0, 0,
};

/** Branch-free signed magnitude used by the fixed-point helpers. */
static inline Sint32 MechAbs(Sint32 value)
{
    Sint32 sign = value >> 31;
    return (value ^ sign) - sign;
}

// Functions

/**
 * Hide the skateboard by setting the display-mask bits of the board and
 * both wheel sub-objects named in this skater's Stats entry.
 */
void CBruce::BoardOff()
{
    this->mSubObjectDisplayMask |=
        (1 << Stats[this->mSkaterType].Board) |
        (1 << Stats[this->mSkaterType].Wheel1) |
        (1 << Stats[this->mSkaterType].Wheel2);
}

/**
 * Show the skateboard again by clearing the display-mask bits of the board
 * and both wheel sub-objects.
 */
void CBruce::BoardOn()
{
    this->mSubObjectDisplayMask &=
        ~((1 << Stats[this->mSkaterType].Board) |
          (1 << Stats[this->mSkaterType].Wheel1) |
          (1 << Stats[this->mSkaterType].Wheel2));
}

/**
 * Fill a GBoardStats entry with the ollie, speed, air and balance bonuses of
 * this skater's best unlocked board.  In a one-player game that is the last
 * board, in order, whose tape requirement the skater's career tape count
 * meets; in a two-player game the four bonuses are cleared instead.
 *
 * @param Skater  Index of the GBoardStats entry to fill.
 */
void CBruce::GetStats(Sint32 Skater)
{
    if (GNumberOfPlayers == 1)
    {
        Sint32 highest_board = 0;
        while (highest_board < 7)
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

/**
 * Construct a skater and establish its gameplay, orientation, shadow, and
 * controller defaults before attaching it to the live mech list.
 */
CBruce::CBruce() : mPanelData(this)
{
    mTrickGravity = 100;
    mAnimSpeed = CSuper::AnimationFrameUnit;
    mpBoardStats = (BoardStats *)-1;

    if (Levels[GLevel].isCompetition && GGame == 1)
        mPlayTime = PlayTicksPerMinute + PlayTimeOffset;
    else if (GGame == GAME_HORSE)
        mPlayTime = 10 * PlayTicksPerSecond + PlayTimeOffset;
    else
        mPlayTime = 2 * PlayTicksPerMinute + PlayTimeOffset;

    mFlags |= M3dItem_Scaled;
    mScale.Set(ONE, ONE, ONE);

    // Until CreateSkatersAndCameras assigns the board, reading the speed
    // bonus at offset 1 from the -1 sentinel accesses address 0 on PSX.
    mMaxKickSpeed = PHYSICS_SPEED_LIMIT(this, KickSpeedRating);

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
    mExtraFlags |= CSuper::UseSkaterRotation;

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

    {
        Sint32 normX = mRotationMatrix.m[0][1];
        Sint32 normY = mRotationMatrix.m[1][1];
        Sint32 normZ = mRotationMatrix.m[2][1];

        mSameNormal = 0;
        mOldNormal.vx = normX;
        mOldNormal.vy = normY;
        mOldNormal.vz = normZ;
        mNormal.vx = normX;
        mNormal.vy = normY;
        mNormal.vz = normZ;
    }

    AttachTo(&MechList);
    Uint16 bodyFlags = mCBodyFlags & ~SuspendByDistance;
    Sint32 numMechs = ++NumMechs;
    mCBodyFlags = bodyFlags;
    if (numMechs == 1)
        mPad = &Pad[0];
    else
        mPad = &Pad[1];
    mAngFric.Set(5, 1, 5);

    if (GNumberOfPlayers == 1)
    {
        // Only the first of four allocated shadow lights is active.
        enum { ShadowLightCapacity = 4 };
        mShadowLights = 1;
        mpShadowSource = (SVECTOR *)Mem_New(ShadowLightCapacity * sizeof(*mpShadowSource), 0, 1);
        mpShadowRGB = (CVECTOR *)Mem_New(ShadowLightCapacity * sizeof(*mpShadowRGB), 0, 1);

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

    SLight *defaultLight = &Skater_DefaultLight;
    bool generateLevel = GenerateLevel;
    ((CCamera *)CameraList)->SetMode(CAMERAMODE_NORMAL);
    mpLight = defaultLight;
    if (!generateLevel)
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
    NumMechs = NumMechs - 1;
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
    if (*pName != '\0')
    {
        do
        {
            Sint32 top_bit = (c & 0x80000000) >> 31;
            c = (c << 1) + top_bit;
            c ^= *pName++;
        } while (*pName != '\0');
    }
    return c;
}

/**
 * Search the skater's trick history for an entry with the checksum of the
 * trick name and the low bit of Spins.
 *
 * @param pName  Trick name.
 * @param Spins  Spin and stance value; only its low bit is hashed.
 * @return Matching history index, or -1 when absent.
 */
Sint32 CBruce::History_Find(char *pName, Sint32 Spins)
{
    Sint32 c = History_Checksum(pName, Spins);
    Sint32 i = 0;
    while (i < mHistoryPos)
    {
        if (mHistory[i].Checksum == c)
        {
            return i;
        }
        i++;
    }
    return -1;
}

/**
 * Empty the skater's trick history.
 */
void CBruce::History_Reset()
{
    this->mHistoryPos = 0;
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
    if (i == -1)
    {
        if (mHistoryPos < 100)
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
 * Move a glow colour component toward its target by at most Speed.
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
        A -= Speed;
        if (A < B)
        {
            return B;
        }
        return A;
    }
}

/**
 * Move each channel of the skater's glow toward its target at mGlowSpeed.
 * When the target is reached and a fade-down speed is set, the target becomes
 * black and the glow fades at that speed.  While any channel is lit the
 * skater's ellipsoid takes the glow colour; otherwise its colour is cleared.
 */
void CBruce::GlowUpdate()
{
    Sint32 glow = GlowTowards(mGlowR, mTargetGlowR, mGlowSpeed);
    mGlowR = glow;
    glow = GlowTowards(mGlowG, mTargetGlowG, mGlowSpeed);
    mGlowG = glow;
    glow = GlowTowards(mGlowB, mTargetGlowB, mGlowSpeed);
    mGlowB = glow;
    if (mGlowR == mTargetGlowR &&
        mGlowG == mTargetGlowG &&
        mGlowB == mTargetGlowB)
    {
        Uint8 cycle = mGlowDownSpeed;
        if (cycle != 0)
        {
            mTargetGlowR = 0;
            mTargetGlowG = 0;
            mTargetGlowB = 0;
            mGlowSpeed = cycle;
            mGlowDownSpeed = 0;
        }
    }
    if ((mGlowR | mGlowG | mGlowB) != 0)
    {
        mEllipsoidScale = 2 * ONE;
        Uint32 green = mGlowG;
        mEllipsoidOTPushback = 10;
        Uint32 red = mGlowR;
        Uint8 blue = mGlowB;
        const Uint32 semiTransparent = 2 << 24;
        Uint32 color = (green << 8) | semiTransparent;
        Uint32 packed = red | color;
        packed |= blue << 16;
        mEllipsoidRGB = packed;
    }
    else
    {
        mEllipsoidRGB = 0;
    }
}

/**
 * Set up lighting for the skater; does nothing.
 */
void CBruce::DoLightingSetup()
{
}

/**
 * Set the skater's brightness from the colour of a face, then call
 * DoLightingSetup.  For an indexed-colour face the region colour-table entries
 * of its three or four vertices are averaged over all their RGB components;
 * otherwise the face's packed RGB is averaged.  The average is multiplied by
 * three.
 *
 * @param p_face  Face whose colour lights the skater.
 * @param p_item  Item the face belongs to; its region holds the colour table.
 */
void CBruce::CalculateDynamicLighting(
    Uint32 *p_face, Item *p_item)
{
    // The face's 16-bit flags lead it; word 2 holds its packed RGB or, for
    // indexed faces, one colour-table index per vertex.
    Uint32 flags = *(Uint16 *)p_face;

    if ((flags & 0x800) != 0)
    {
        Uint32 *pColourTable = PSXRegion[p_item->Region].pColourTable;
        Sint32 vertices = 4;
        mBrightness = 0;
        if ((flags & 0x10) != 0)
        {
            vertices = 3;
        }
        if (vertices != 0)
        {
            Sint32 i = 0;
            Uint32 mask = 0xffffff;
            Uint8 *bytePtr = (Uint8 *)(p_face + 2);
            do
            {
                Uint32 idx = *bytePtr++;
                Uint32 colour = pColourTable[idx];
                Uint32 rgb = colour & mask;
                i++;
                mBrightness += colour & 0xff;
                mBrightness += (rgb >> 8) & 0xff;
                mBrightness += rgb >> 16;
            } while (i < vertices);
        }
        mBrightness = mBrightness / (vertices * 3);
    }
    else
    {
        Uint32 rgb = p_face[2] & 0xffffff;
        Sint32 sum = (rgb & 0xff) + ((rgb >> 8) & 0xff) + (rgb >> 16);
        mBrightness = sum / 3;
    }
    Sint32 b = mBrightness;
    mBrightness = b * 3;
    DoLightingSetup();
}

/**
 * Copy the pad's analogue movement stick into mAX and mAY, negating the
 * left/right value while the flip-screen cheat is on.
 */
void CBruce::ReadAnalogueInput()
{
    mAY =
        mPad->AnalogueMoveForwardsBackwards;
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
    if (!this->IsDead())
    {
        mCBodyFlags |= MarkedDead;
        mFlags |= M3dItem_HiddenInBothViews;
    }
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
 * Place the skater's shadow with a line check 4000 units straight down,
 * starting 50 units along the skater's up axis in a one-player game.  When it
 * hits ground whose normal points mostly up and the skater is neither
 * grinding nor hand-planting, the hit position and normal become the
 * shadow's, and in a one-player game the shadow light darkens with the
 * distance; otherwise the shadow lights are switched off.
 */
void CBruce::DoShadowCheck()
{
    SLineInfo line_info;

    FRUVectorsFromRotMatrix();

    if (GNumberOfPlayers == 1)
    {
        line_info.StartCoords.vx =
            mPos.vx + mUp.vx * 50;
        line_info.StartCoords.vy =
            mPos.vy + mUp.vy * 50;
        line_info.StartCoords.vz =
            mPos.vz + mUp.vz * 50;
    }
    else
    {
        line_info.StartCoords.vx = mPos.vx;
        line_info.StartCoords.vy = mPos.vy;
        line_info.StartCoords.vz = mPos.vz;
    }

    line_info.EndCoords.vx = line_info.StartCoords.vx;
    line_info.EndCoords.vy = line_info.StartCoords.vy + 4000 * ONE;
    line_info.EndCoords.vz = line_info.StartCoords.vz;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);

    if (line_info.pItem &&
        line_info.Normal.vy < -1900 &&
        mPhysicsState != PHYSICS_ON_RAIL &&
        mPhysicsState != PHYSICS_IN_HANDPLANT)
    {
        {
            Sint32 _x = line_info.Position.vx;
            Sint32 _y = line_info.Position.vy;
            Sint32 _z = line_info.Position.vz;
            mShadowPos.vx = _x;
            mShadowPos.vy = _y;
            mShadowPos.vz = _z;
        }
        {
            Sint32 _x = line_info.Normal.vx;
            Sint32 _y = line_info.Normal.vy;
            Sint32 _z = line_info.Normal.vz;
            mShadowNormal.vx = _x;
            mShadowNormal.vy = _y;
            mShadowNormal.vz = _z;
        }

        if (GNumberOfPlayers == 1)
        {
            Sint32 shade = ((4300 - line_info.Distance) << 7) / 4000;
            CVECTOR *rgb = mpShadowRGB;
            mShadowLights = 1;
            rgb->b = shade;
            rgb->g = shade;
            rgb->r = shade;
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
    Sint32 idx = mSkaterType;
    M3dUtils_ReadHooksPacket(this, SkaterHooks[idx]);
}

/**
 * Turn the skater around when its front axis points along its velocity
 * (dot product above five fixed-point units), the front and right axes of the rotation
 * matrix are negated and the model mirror flag is toggled.
 * Does nothing while animation 34 is playing.
 *
 * @return 1 when the orientation was flipped, otherwise 0.
 */
Sint32 CBruce::FlipToVelocity()
{
    if (mAnim == 34)
        return 0;

    if (Mips_CVecDotProd(&mFront, &mVel) > 5 * ONE)
    {
        mRotationMatrix.m[0][2] = -mFront.vx;
        mFront.vx = mRotationMatrix.m[0][2];
        mRotationMatrix.m[1][2] = -mFront.vy;
        mFront.vy = mRotationMatrix.m[1][2];
        mRotationMatrix.m[2][2] = -mFront.vz;
        mFront.vz = mRotationMatrix.m[2][2];
        mRotationMatrix.m[0][0] = -mRight.vx;
        mRight.vx = mRotationMatrix.m[0][0];
        mRotationMatrix.m[1][0] = -mRight.vy;
        mRight.vy = mRotationMatrix.m[1][0];
        mRotationMatrix.m[2][0] = -mRight.vz;
        mRight.vz = mRotationMatrix.m[2][0];
        mExtraFlags ^= CSuper::Mirrored;
        return 1;
    }

    return 0;
}

/**
 * Spray blood from one of the skater's hook points, unless blood is switched
 * off (Cheat_Blood zero).  The splat is reported to the video recorder, then
 * up to MaxBloodBits dark-red sparks (capped at 200 live bits in total) are
 * launched through a trajectory cone chosen by body part, carrying the
 * skater's velocity and stopping at the floor found by a vertical collision
 * line through the hook.  Spawning stops early when free memory runs low.
 *
 * @param BodyPart  Hook index used as the emission point.
 * @param MaxBloodBits  Maximum number of spark particles to create.
 */
void CBruce::BloodSplat(Sint32 BodyPart, Sint32 MaxBloodBits)
{
    const Sint32 liveBitLimit = 200;
    CSVector v;
    CVector Pos;
    CSVector Cone;
    SLineInfo BloodLine;

    if (Cheat_Blood == 0)
        return;

    Video_BloodSplat(this, BodyPart, MaxBloodBits);

    if (BitCount >= liveBitLimit)
        return;

    v.vx = -1024;
    v.vy = 0;
    v.vz = 0;
    Bit_SetSparkTrajectory(v);

    switch (BodyPart)
    {
    case SkaterCarHitHook:
        Cone.vx = 1600;
        Cone.vy = 1600;
        Cone.vz = 0;
        break;
    case SkaterHeadHook:
    default:
        Cone.vx = 1200;
        Cone.vy = 800;
        Cone.vz = 0;
        break;
    }
    Bit_SetSparkTrajectoryCone(Cone);
    Bit_SetSparkRGB(72, 0, 0);
    Bit_SetSparkFadeRGB(0, 0, 0);
    GetHookPosition(Pos, BodyPart);

    SparkSemiTrans = false;
    UseCacheForBits = 0;

    Sint32 Bits = liveBitLimit - BitCount;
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

    Sint32 FloorY;
    if (BloodLine.pItem != 0)
        FloorY = BloodLine.Position.vy - 4 * ONE;
    else
        FloorY = Pos.vy - 4 * ONE;

    Sint32 i;
    Pos.vy = Pos.vy - 30 * ONE;
    i = 0;

    if (Bits > 0)
    {
        Sint32 gravity = 5 * ONE / 2;
        do
        {
            if (Mem_GetFree(1) < 10000)
                return;
            Bit_SetSparkSize((i & 1) + 1);
            CSpark *pSpark = new CSpark(
                Pos, (i >> 2) + 14, gravity, (i & 7) + 50);
            pSpark->mVel += mVel;
            pSpark->mFloorY = FloorY;
            i++;
            gravity += 256;
        } while (i < Bits);
    }

    UseCacheForBits = 1;
    SparkSemiTrans = true;
}

/**
 * Run the skater's per-frame control, physics, collision, shadow, and debug
 * display updates.
 */
void CBruce::AI()
{
    if (GamePaused != 0)
        return;

    if (((CCamera *)CameraList)->InCompetitionIntro())
    {
        mPlayTime = XFrames + PlayTicksPerMinute + PlayTimeOffset;
        return;
    }

    if (mJumpInhibit != 0 &&
        XFrames - mJumpInhibit > 10)
    {
        mJumpInhibit = 0;
    }
    if (mRailInhibit != 0 &&
        XFrames - mRailInhibit > 10)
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
    this->ReadAnalogueInput();
    this->DoPhysics();
    this->HandleWater();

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
        this->CollideWithObject(pOb);

    pOb = M3dColij_LineToSphere(
        mOldPos, mPos, nearest, PowerUpList, 0, ONE);
    if (pOb != 0)
        ((CPowerUp *)pOb)->TakeEffect(this);

    if (mPhysicsState != PHYSICS_ON_GROUND ||
        MechAbs(mPos.vy - mLastShadowCheckHeight) >= 65)
    {
        mLastShadowCheckHeight = mPos.vy;
        this->DoShadowCheck();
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
            PHYSICS_EFFECTIVE_STAT(this, Cheat_StatsOverride, Toughness, ollie),
            PHYSICS_EFFECTIVE_STAT(this, Cheat_StatsOverride, Speed, speed),
            PHYSICS_EFFECTIVE_STAT(this, Cheat_StatsOverride, Air, air),
            PHYSICS_EFFECTIVE_STAT(this, Cheat_StatsOverride, Balance, balance));
        Font_String(
            420, 200, lm, 90, 90, 100, 0);
    }
}

/**
 * Track whether a one-player skater is in water.  Once the water level is
 * above a point 25 units below the skater's origin the in-water item flag is
 * set, with a splash sound on entry, and every fourth frame a ripple is
 * spawned on the surface at a random point 16 to 39 units from the skater.
 * Out of the water the flag is cleared.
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
        WaterLevel = CurrentWaterLevel2;
    }

    Sint32 bottom = mPos.vy + 25 * ONE;
    if (WaterLevel < bottom)
    {
        Sint32 flags = mFlags;
        const Sint32 splashSfx = 43;
        if ((flags & 8) == 0)
        {
            SFX_PlayX(splashSfx, 8192, 0);
            flags = mFlags;
        }

        flags |= 8;

        Sint32 timer = TTime;
        timer &= 3;
        mFlags = flags;
        if (timer != 0)
            return;

        CVector p;
        p = mPos;
        p.vy = WaterLevel;

        Sint32 offset = Rnd(24) + 16;
        Sint32 angle = Rnd(SinCosAngleMask + 1) & SinCosAngleMask;
        p.vx += offset * SinCosTable[angle].Sin;
        p.vz += offset * SinCosTable[angle].Cos;

        // The radius is rolled before the number of segments.
        new CFlatRipple(
            p, Rnd(24) + 40, 221, 238, 255, 12, Rnd(3) + 4);
    }
    else
    {
        mFlags &= ~8;
    }
}

/**
 * Play the sounds for a skater bumping off a wall, car or bouncer.  Terrain
 * types 7 and 9 of the last collision face add an impact sound (type 9 uses
 * a different sample on level 8), then the skater grunts: a fixed sample
 * for Elissa Steamer and one unassigned combo ID, otherwise one of three
 * random grunts.
 *
 * @param pSkater  Skater that bumped into something.
 */
void SFX_Grunt(CBruce *pSkater)
{
    const Sint32 terrain = Face_Terrain;
    const Sint32 volume = 8192;
    Sint32 sfxId;

    switch (terrain)
    {
    case 7:
        SFX_PlayX(53, volume, 0);
        break;
    case 9:
        sfxId = 40;
        if (GLevel == 8)
            sfxId = 137;
        SFX_PlayX(sfxId, volume, 0);
        break;
    }

    const Sint32 combo = Stats[pSkater->mSkaterType].ComboID;
    if (combo == SteamerComboID || combo == UnassignedComboID)
        sfxId = 31;
    else
        sfxId = Rnd(3) + 28;
    SFX_PlayX(sfxId, volume, 0);
}

/** Board-stat bonuses for each player, filled by CBruce::GetStats. */
BoardStats GBoardStats[2] = {};
