// MECH.cpp -- Skater (CBruce) construction, trick history, glow, lighting,
// shadow, blood, water and per-frame update.

#include "TYPES.h"
#include "MECHLIST.h"
#include "ANGLE.h"
#include "BIT.h"
#include "GPUCODES.h"
#include "PHYSICS.h"
#include "GLEVEL.h"
#include "EXP.h"
#include "SFX.h"
#include "MECH.h"
#include "BAIL.h"
#include "EDITORGLOBAL.h"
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
#include "M3DMATHS.h"
#include "M3DFACE.h"
#include "M3DZONE.h"
#include "globals.h"
#include "OB.h"
#include "CPOWERUP.h"
#include "POWERUP.h"
#include "PICKUPS.h"
#include "SKATERANIMS.h"
#include "PAD.h"
#include "FONTTOOLS.h"
#include "TEXTEFFECTS.h"
#include "PSXREGION.h"
#include "M3DCOLIJ.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "CUSTOMSKATER.h"
#include "SKATERHOOKS.h"
#include "CBIT.h"
#include "CSPARK.h"
#include "SVIDEOINFO.h"
#include "SLIGHT.h"
#include "CCAMERA.h"
#include "UTILS.h"
#include "CFLATRIPPLE.h"
#include "VIDEO.h"
#include <STDIO.H>
#include "VIDEOINFO.h"
#include "HEADBLOODATFRAME.h"
#include "RCOSSIN.h"

/** Skater for whom trigger scripts and collision checks run. */
CBruce *pCurrentPlayer = 0;

/** The skater being updated. While a woman is, a game for two plays her voice sounds. */
CBruce *pVoiceSkater = 0;

/** Number of skaters in MechList. */
Sint32 NumMechs = 0;

/** The skaters, newest first. */
CBody *MechList = 0;

/**
 * Places from which each type of skater bleeds: two words that are skipped, then the
 * hooks of the head and of the pelvis, each with x, y, z and a part. Best guess: the parts
 * follow an older numbering, where 12 was the head. The game reads the table but does not
 * use it: HandleBloodSplat takes ANIMPART_HEAD and ANIMPART_PELVIS.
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
};

/** Bit of a primitive's color word that makes it semi-transparent. */
const Uint32 SemiTransparentPoly = SemiTransparentCode << 24;

/** Light that is as bright as the level's own, and the most that a skater's changes in a frame. */
enum { FULL_BRIGHTNESS = 256, BRIGHTNESS_SPEED = 40 };

/** Sixtieths of a second after a menu in which its buttons do not make the skater jump or grind. */
enum { InhibitFrames = 10 };

/** Speed up to which kicks push a new skater, until his first kick sets it from his stats. */
enum { StartMaxKickSpeed = 0x2E9B6 };

/** How far below a skater his shadow can fall, and how far it would have to fall to be gone. */
enum { ShadowReach = 4000, ShadowFadeDistance = 4300 };

/** Frame of getting on or off the board at which it makes its sound. */
enum { BoardSoundFrame = 16 };

/**
 * Frame of SKATER_ANIM_FALLBACK at which the head of each skater bleeds. With -1 it never
 * does. Best guess: the numbers belong to an older order of the skaters.
 */
Sint16 HeadBloodAtFrame[SkaterStatsCount] = {19, -1, 17, 17, 17, 17, 17, 17, 17, 17, 17};

/**
 * Hide the skateboard: the model parts of the board and of its two pairs of
 * wheels.
 */
void CBruce::BoardOff()
{
    mSubObjectDisplayMask |= (1 << mBoardPart[0]) | (1 << mBoardPart[1]) | (1 << mBoardPart[2]);
}

/**
 * Show the skateboard again.
 */
void CBruce::BoardOn()
{
    mSubObjectDisplayMask &= ~((1 << mBoardPart[0]) | (1 << mBoardPart[1]) | (1 << mBoardPart[2]));
}

/**
 * Stand the skater upright with a turn of half a circle, and make its old
 * orientation, front, right and up vectors and floor normal agree with that.
 */
void CBruce::ResetOrientation()
{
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
}

/**
 * Construct a skater and establish its gameplay, orientation, shadow, and
 * controller defaults before attaching it to the live mech list.
 */
CBruce::CBruce() : mPanelData(this)
{
    mTrickGravity = DefaultTrickGravity;
    mAnimSpeed = CSuper::AnimationFrameUnit;

    if (Levels[GLevel].isCompetition && GGame == GAME_CAREER)
        mPlayTime = PlayTicksPerMinute + PlayTimeOffset;
    else if (GGame == GAME_HORSE)
        mPlayTime = 10 * PlayTicksPerSecond + PlayTimeOffset;
    else
        mPlayTime = 2 * PlayTicksPerMinute + PlayTimeOffset;

    if (GGame == GAME_TRICK || GGame == GAME_GRAFFITI || GGame == GAME_TAG) mPlayTime = G2PTime;

    mFlags |= ITEMFLAGS_SCALED;
    if (Cheat_Kids)
        mScale.Set(KidScale, KidScale, KidScale);
    else
        mScale.Set(ONE, ONE, ONE);

    mMaxKickSpeed = StartMaxKickSpeed;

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

    ResetOrientation();

    AttachTo(&MechList);
    NumMechs++;
    mCBodyFlags &= ~CBODY_RADIALSUSPENSION;
    if (NumMechs == 1)
        mPad = &Pad[0];
    else
        mPad = &Pad[1];
    mAngFric.Set(5, 1, 5);

    mpBaseLight = &Skater_DefaultLight;
    if (!GEditedPark) mpBaseLight = &Skater_LevelLight[GLevel];
    mLight = *mpBaseLight;
    mpLight = &mLight;

    if (GNumberOfPlayers == 1 && !Cheat_30)
    {
        // Only the first of four allocated shadow lights is active.
        enum { ShadowLightCapacity = 4 };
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
 * Search the skater's trick history for an entry with the checksum of the trick
 * name and the low bit of Spins.
 *
 * @param pName Trick name.
 * @param Spins Spin and stance value; only its low bit is hashed.
 * @return Matching history index, or NotInHistory when absent.
 */
Sint32 CBruce::History_Find(char *pName, Sint32 Spins)
{
    Sint32 c = History_Checksum(pName, Spins);
    for (Sint32 i = 0; i < mHistoryPos; i++)
    {
        if (mHistory[i].Checksum == c) return i;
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
 * Count a trick once less, for a trick whose combo ended in a bail.
 *
 * A mistake: when the history no longer has the trick, this changes what lies
 * in front of the entries.
 */
void CBruce::History_Remove(char *pName, Sint32 Spins)
{
    mHistory[History_Find(pName, Spins)].Count--;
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
    if (mGlowR == mTargetGlowR && mGlowG == mTargetGlowG && mGlowB == mTargetGlowB)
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
        mEllipsoidRGB = SemiTransparentPoly | mGlowR | (mGlowG << 8) | (mGlowB << 16);
        mEllipsoidScale = 2 * ONE;
        mEllipsoidOTPushback = 10;
    }
    else
    {
        mEllipsoidRGB = 0;
    }
}

/**
 * Light the skater by the level's light, with each color and the ambient
 * light scaled by the brightness under the skater.
 */
void CBruce::DoLightingSetup()
{
    mLight = *mpBaseLight;

    for (Sint32 i = 0; i < 9; i++)
        mLight.ColorMatrix[0][i] = (mLight.ColorMatrix[0][i] * mDirectionalBrightness[i % 3]) >> 8;

    for (Sint32 i = 0; i < 3; i++)
        mLight.BackColor[i] = (mLight.BackColor[i] * mAmbientBrightness) >> 8;
}

/**
 * Return the distance of a point from the line through two others. The sign
 * tells the side of the line.
 */
static Sint32 DistanceFromLine(Sint32 x, Sint32 z, Sint32 x1, Sint32 z1, Sint32 x2, Sint32 z2)
{
    Sint32 dx = x2 - x1;
    Sint32 dz = z2 - z1;
    Sint32 length = M3dMaths_SquareRoot0(dx * dx + dz * dz);
    return ((z1 - z) * dx - (x1 - x) * dz) / length;
}

/**
 * Find where the line through points 1 and 2 crosses the line through points
 * 3 and 4. The crossing lies the fraction num / den of the way from point 3
 * to point 4. Parallel lines give point 3.
 */
static void IntersectLines(Sint32 x1, Sint32 z1, Sint32 x2, Sint32 z2, Sint32 x3, Sint32 z3, Sint32 x4, Sint32 z4, Sint32 *x, Sint32 *z, Sint32 *num, Sint32 *den)
{
    Sint32 cross = (x2 - x1) * (z4 - z3) - (z2 - z1) * (x4 - x3);
    if (cross == 0)
    {
        *x = x3;
        *z = z3;
        *num = 0;
        *den = 1;
        return;
    }

    Sint32 n = (z1 - z3) * (x2 - x1) - (x1 - x3) * (z2 - z1);
    *x = x3 + n * (x4 - x3) / cross;
    *z = z3 + n * (z4 - z3) / cross;
    *num = n;
    *den = cross;
}

/**
 * Take the skater's brightness from the floor face under it. A Gouraud face is
 * read at the skater's position: the line from its first corner through the
 * skater is followed to the opposite side. The brightness moves toward the
 * new value by at most 40 in each call, and the skater is lit with it. While he
 * rides on something invisible the new value is at least as bright as the
 * level's own light.
 *
 * @param p_face  Face of the floor model.
 * @param p_item  Item the face belongs to.
 * @param x  Skater position in whole units.
 * @param z  Skater position in whole units.
 */
void CBruce::CalculateDynamicLighting(Uint32 *p_face, Item *p_item, Sint32 x, Sint32 z)
{
    Uint16 flags = M3dFace_Header(p_face).Flags;

    if ((flags & FACEFLAGS_VERTEXCOLOURS) != 0)
    {
        /** A corner relative to the skater, and how bright it is. */
        struct SCorner
        {
            Sint32 x;
            Sint32 z;
            Sint32 brightness;
        };

        SCorner corner[4];
        Sint32 vertices = 4;
        SModel *pModel = PSXRegion[p_item->Region].ppModels[p_item->Model];
        Sint32 itemX = p_item->Position.vx >> FRACBITS;
        Sint32 itemZ = p_item->Position.vz >> FRACBITS;
        SVECTOR *pVertices = pModel->Vertices;
        Uint32 *pColourTable = PSXRegion[p_item->Region].pColourTable;
        if ((flags & FACEFLAGS_TRIANGLE) != 0) vertices = 3;
        Uint8 *pIndex = M3dFace_Header(p_face).vertexIndices;

        for (Sint32 i = 0; i < vertices; i++)
        {
            // A Gouraud face has a color-table index for each vertex in place of its color.
            Uint32 rgb = pColourTable[((Uint8 *)&p_face[CFACE_COLOUR])[i]] & RGBMask;
            Sint32 brightness = 0;
            brightness += rgb & 0xff;
            brightness += (rgb >> 8) & 0xff;
            brightness += (rgb >> 16) & 0xff;
            brightness /= 3;

            Sint32 index = pIndex[i];
            Sint32 vx = pVertices[index].vx;
            Sint32 vz = pVertices[index].vz;
            corner[i].x = vx + itemX - x;
            corner[i].z = vz + itemZ - z;
            corner[i].brightness = brightness;
        }

        // Of the two triangles of a quad, keep the one with the skater in it.
        if (vertices == 4 && DistanceFromLine(0, 0, corner[1].x, corner[1].z, corner[2].x, corner[2].z) < 0)
        {
            corner[0] = corner[1];
            corner[1] = corner[3];
        }

        Sint32 num;
        Sint32 den;
        IntersectLines(corner[0].x, corner[0].z, 0, 0, corner[1].x, corner[1].z, corner[2].x, corner[2].z, &corner[3].x, &corner[3].z, &num, &den);
        corner[3].brightness = corner[1].brightness + (corner[2].brightness - corner[1].brightness) * num / den;

        Sint32 dx = Abs(corner[3].x - corner[0].x);
        Sint32 dz = Abs(corner[3].z - corner[0].z);
        if (dz < dx)
        {
            mBrightnessTarget = corner[0].brightness + (corner[3].brightness - corner[0].brightness) * Abs(corner[0].x) / dx;
        }
        else
        {
            mBrightnessTarget = corner[0].brightness + (corner[3].brightness - corner[0].brightness) * Abs(corner[0].z) / dz;
        }
    }
    else
    {
        Uint32 rgb = M3dFace_Header(p_face).color & RGBMask;
        Sint32 sum = (rgb & 0xff) + ((rgb >> 8) & 0xff) + ((rgb >> 16) & 0xff);
        mBrightnessTarget = sum / 3;
    }

    mBrightnessTarget *= 2;
    if (mPhysicsState == PHYSICS_ON_INVISIBLE && mBrightnessTarget < FULL_BRIGHTNESS) mBrightnessTarget = FULL_BRIGHTNESS;

    if (mBrightness < mBrightnessTarget)
    {
        mBrightness += BRIGHTNESS_SPEED;
        if (mBrightness > mBrightnessTarget) mBrightness = mBrightnessTarget;
    }
    else if (mBrightness > mBrightnessTarget)
    {
        mBrightness -= BRIGHTNESS_SPEED;
        if (mBrightness < mBrightnessTarget) mBrightness = mBrightnessTarget;
    }

    if (GEditedPark)
    {
        mDirectionalBrightness[0] = mBrightness;
        mDirectionalBrightness[1] = mBrightness;
        mDirectionalBrightness[2] = mBrightness;
        mAmbientBrightness = (mBrightness - FULL_BRIGHTNESS) / 4 + FULL_BRIGHTNESS;
    }
    else
    {
        for (Sint32 i = 0; i < 3; i++)
            mDirectionalBrightness[i] = (mBrightness - FULL_BRIGHTNESS) * DynamicLightEffect[GLevel][i] / 100 + FULL_BRIGHTNESS;
        mAmbientBrightness = (mBrightness - FULL_BRIGHTNESS) * DynamicLightEffect[GLevel][3] / 100 + FULL_BRIGHTNESS;
    }

    DoLightingSetup();
}

/**
 * Copy the pad's analog movement stick into mAX and mAY, negating the
 * left/right value while the flip-screen cheat is on in a one-player game.
 */
void CBruce::ReadAnalogueInput()
{
    mAY = mPad->AnalogueMoveForwardsBackwards;
    mAX = mPad->AnalogueMoveLeftRight;
    if (Cheat_FlipScreen != 0 && GNumberOfPlayers == 1) mAX = -mAX;
}

/**
 * Mark the skater dead, unless it already is.
 */
void CBruce::Die()
{
    if (IsDead()) return;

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
 * Place the skater's shadow with a line check from the skater 4000 units
 * straight down.  When it hits a surface that is not too steep for what the
 * skater is doing, and he is not grinding, planting a hand or in the air less
 * than 7 sixtieths of a second after a grind, the hit position and normal become
 * the shadow's, and in a one-player game the shadow light darkens with the distance;
 * otherwise the shadow lights are switched off.
 */
void CBruce::DoShadowCheck()
{
    SLineInfo line_info;

    FRUVectorsFromRotMatrix();

    // The line starts at the same place in a game for one and for two players: a best
    // guess at what is left of two different heights.
    if (GNumberOfPlayers == 1)
    {
        line_info.StartCoords.vx = mPos.vx;
        line_info.StartCoords.vy = mPos.vy;
        line_info.StartCoords.vz = mPos.vz;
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

    // The steepest floor that takes a shadow depends on what the skater does;
    // in the air it also has to be close to the slope last seen.
    Sint32 steepest;
    switch (mPhysicsState)
    {
    case PHYSICS_ON_GROUND:
    default: steepest = -1000; break;
    case PHYSICS_IN_AIR:
        if (Abs(line_info.Normal.vy - mShadowNormal.vy) > 1000)
            steepest = -ONE;
        else
            steepest = -1500;
        break;
    case PHYSICS_ON_INVISIBLE: steepest = -500; break;
    }

    if (line_info.pItem && line_info.Normal.vy < steepest && mPhysicsState != PHYSICS_ON_RAIL && mPhysicsState != PHYSICS_IN_HANDPLANT &&
        !(mPhysicsState == PHYSICS_IN_AIR && XFrames - mLastRailTime < 7))
    {
        COPYVEC(mShadowPos, line_info.Position);
        COPYVEC(mShadowNormal, line_info.Normal);

        if (GNumberOfPlayers == 1)
        {
            // The light darkens the ground less the farther it is below.
            mShadowLights = 1;
            mpShadowRGB->r = mpShadowRGB->g = mpShadowRGB->b = ((ShadowFadeDistance - line_info.Distance) << 7) / ShadowReach;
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
 * mirrored. Does nothing in a handplant, or when the model is still to be
 * turned or flipped at the end of its animation.
 *
 * @return 1 when the orientation was flipped, otherwise 0.
 */
Sint32 CBruce::FlipToVelocity()
{
    if (mAnim == SKATER_ANIM_HANDPLANT || mRotateAfter || mFlipAfter) return 0;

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
 * Shed the blood asked for by BloodSplat, unless blood is switched off. The
 * splat is reported to the video recorder, then sparks are thrown from the
 * body part: at most the number asked for and only up to 50 live bits. They
 * fall to the floor found below, and leave with the skater's velocity.
 */
void CBruce::HandleBloodSplat()
{
    if (!mDoBloodThisFrame) return;
    mDoBloodThisFrame = 0;

    if (Cheat_Blood != 0)
    {
        Video_BloodSplat(this, mBloodyBodyPart, mMaxBloodBits);

        if (BitCount < MaxBitsForEffects)
        {
            CSVector v;
            CVector Pos;
            CSVector Cone;
            SHook Hook;
            VECTOR HookPos;
            Sint32 Part;
            Sint32 Bits;
            Sint32 FloorY;
            SLineInfo BloodLine;

            v.vx = -QuarterTurn;
            v.vy = 0;
            v.vz = 0;
            Bit_SetSparkTrajectory(v);

            switch (mBloodyBodyPart)
            {
            case SKATER_PELVIS_BLOOD_HOOK:
                Part = ANIMPART_PELVIS;
                Cone.Set(1600, 1600, 0);
                break;
            case SKATER_HEAD_BLOOD_HOOK:
            default:
                Part = ANIMPART_HEAD;
                Cone.Set(1200, 800, 0);
                break;
            }
            Bit_SetSparkTrajectoryCone(Cone);
            Bit_SetSparkRGB(72, 0, 0);
            Bit_SetSparkFadeRGB(0, 0, 0);

            Hook.Part = Part;
            Hook.Offset.vx = 0;
            Hook.Offset.vy = 0;
            Hook.Offset.vz = 0;
            M3dUtils_GetDynamicHookPosition(&HookPos, this, &Hook);
            Pos.vx = HookPos.vx;
            Pos.vy = HookPos.vy;
            Pos.vz = HookPos.vz;

            SparkSemiTrans = false;
            UseCacheForBits = 0;

            Bits = MaxBitsForEffects - BitCount;
            if (mMaxBloodBits < Bits) Bits = mMaxBloodBits;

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
                if (Mem_GetFree(BIGHEAP) < MinMemoryForEffects) return;
                Bit_SetSparkSize((i & 1) + 1);
                CSpark *pSpark = new CSpark(Pos, (i >> 2) + 14, 5 * ONE / 2 + i * 256, (i & 7) + 50);
                pSpark->mVel += mVel;
                pSpark->mFloorY = FloorY;
            }

            UseCacheForBits = 1;
            SparkSemiTrans = true;
        }
    }
}

/**
 * Ask for blood from a body part; HandleBloodSplat sheds it. Does nothing for
 * a skater that never bleeds.
 *
 * @param BodyPart  SKATER_HEAD_BLOOD_HOOK or SKATER_PELVIS_BLOOD_HOOK.
 * @param MaxBloodBits  Greatest number of sparks.
 */
void CBruce::BloodSplat(Sint32 BodyPart, Sint32 MaxBloodBits)
{
    if (!(Stats[mSkaterType].Flags & SKATER_BLOODLESS))
    {
        mBloodyBodyPart = BodyPart;
        mMaxBloodBits = MaxBloodBits;
        mDoBloodThisFrame = 1;
    }
}

/**
 * Update the skater for one frame: record or play back the replay, read the
 * pad, move, touch other bodies and pickups, and find the shadow.
 */
void CBruce::AI()
{
    if (GamePaused != 0) return;

    if (PSXRegion[mRegion].Build == KidBuild)
        mScale.Set(KidScale, KidScale, KidScale);
    else
        mScale.Set(ONE, ONE, ONE);

    if (CAMERA_FIRST->InCompetitionIntro())
    {
        mPlayTime = XFrames + PlayTicksPerMinute + PlayTimeOffset;
        return;
    }

    pVoiceSkater = this;

    if (mJumpInhibit != 0 && XFrames - mJumpInhibit > InhibitFrames)
    {
        mJumpInhibit = 0;
    }
    if (mRailInhibit != 0 && XFrames - mRailInhibit > InhibitFrames)
    {
        mRailInhibit = 0;
    }

    SVideoInfo *VInfo;
    if (this == GSkater[0])
        VInfo = &GVInfo1;
    else
        VInfo = &GVInfo2;

    switch (VInfo->VideoMode)
    {
    case VIDEO_RECORD:
        // Always true: the intro has left above.
        if (!CAMERA_FIRST->InCompetitionIntro())
        {
            TempTransform();
            Video_Record(this);
            TempRestore();
        }
        break;
    case VIDEO_PLAYBACK:
        Video_Playback(this);
        pVoiceSkater = 0;
        return;
    }

    mRGB = DefaultSkaterRGB;
    ReadAnalogueInput();
    DoPhysics();
    HandleWater();

    // Nothing sets this bit, so the time in the air always counts up.
    if (!((mCollision >> 1) & 1))
        ++mInAirTimer;
    else
        mInAirTimer = 0;

    if (mJumpTimer != 0) --mJumpTimer;

    CVector nearest;
    CBody *pOb = M3dColij_LineToSphere(mOldPos, mPos, nearest, BaddyList, 0, ONE);
    if (pOb != 0) CollideWithObject(pOb);

    pOb = M3dColij_LineToSphere(mOldPos, mPos, nearest, PowerUpList, 0, ONE);
    CPowerUp *pPowerUp = (CPowerUp *)pOb;
    if (pPowerUp != 0 && pPowerUp->mLifetime == PowerUpInfiniteLifetime) pPowerUp->TakeEffect(this);

    if (mPhysicsState != PHYSICS_ON_GROUND || Abs(mPos.vy - mLastShadowCheckHeight) >= ShadowCheckStep)
    {
        mLastShadowCheckHeight = mPos.vy;
        DoShadowCheck();
    }
    else
    {
        mShadowPos.vx = mPos.vx;
        mShadowPos.vz = mPos.vz;
    }

    if (mHealth < 0) mHealth = 0;

    if (!mOllieSoundPlayed && mAnim == SKATER_ANIM_GET_OFF_BOARD && mFrame >= BoardSoundFrame)
    {
        mOllieSoundPlayed = 1;
        Ollie_Sound(mTerrain);
    }
    if (!mLandSoundPlayed && mAnim == SKATER_ANIM_GET_ON_BOARD && mFrame >= BoardSoundFrame)
    {
        mLandSoundPlayed = 1;
        Land_Sound(mTerrain);
    }

    pVoiceSkater = 0;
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
    if (GNumberOfPlayers == 2) return;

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
        if (!(mFlags & ITEMFLAGS_INWATER)) SFX_PlayX(SND_SPLASH1, NormalSoundVolume, 0);
        mFlags |= ITEMFLAGS_INWATER;

        if (!(TTime & 3))
        {
            CVector p = mPos;
            p.vy = WaterLevel;

            Sint32 offset = Rnd(24) + 16;
            Sint32 angle = Rnd(FullTurn);
            p.vx += offset * Sine(angle);
            p.vz += offset * Cosine(angle);

            new CFlatRipple(p, Rnd(24) + 40, 221, 238, 255, 12, Rnd(3) + 4);
        }
    }
    else
    {
        mFlags &= ~ITEMFLAGS_INWATER;
    }
}

/**
 * Play the sounds of a skater bumping off a wall, car or bouncer: the impact,
 * for four kinds of surface, and one of three grunts.
 *
 * @param pSkater  Skater that bumped into something.
 */
void SFX_Grunt(CBruce *pSkater)
{
    switch (Face_Terrain)
    {
    // 10 and 11 have no name, see M3DFACE.h.
    case FenceTerrain: SFX_PlayX(SND_FENCEHIT2, NormalSoundVolume, 0); break;
    case 10: SFX_PlayX(SND_BUMP_TERRAIN10, NormalSoundVolume, 0); break;
    case SmackMetalTerrain: SFX_PlayX(SND_SMACKMETAL, NormalSoundVolume, 0); break;
    case 11: SFX_PlayX(SND_BUMP_TERRAIN11, NormalSoundVolume, 0); break;
    }

    SFX_PlayX(Rnd(3) + SND_GRUNT2, NormalSoundVolume, 0);
}
