// Tape pickups: the career-progression messages shown when a tape is
// collected, the tape's hover motion, and creating a tape in front of the
// camera.

#include "TAPES.h"
#include "MAIN.h"
#include "OB.h"
#include "M3D.h"
#include "POWERUP.h"
#include "TRIG.h"
#include "CAREER.h"
#include "SPOOL.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "globals.h"
#include "CITEM.h"
#include "CBODY.h"
#include "UTILS.h"
#include "SCAMERA.h"
#include "CBIT.h"
#include "CGLOW.h"
#include "CTAPE.h"
#include "CURRENTCAMERA.h"
#include "ZEROVECTOR.h"
#include "CVECTOROPS.h"
#include "MESS.h"
#include "GTAPE.h"
#include "BIT.h"
#include "RCOSSIN.h"

/** Read one packed 32-bit word for a scalar GTE transfer macro. */
#define TAPES_PACKED_WORD(value, index) \
    ((const int *)&(value))[index]

/** Power-up type values handled by CTape. */
enum TapePowerUpType
{
    TapePowerUpLetterK = 4,
    TapePowerUpLetterS = 5,
    TapePowerUpLetterA = 6,
    TapePowerUpLetterE = 10,
    TapePowerUpLetterT = 15,
    TapePowerUpSecretTape = 16,
    TapePowerUpSpecial18 = 18,
    TapePowerUpMedalA = 0x664,
    TapePowerUpMedalB = 0x665,
    TapePowerUpMedalC = 0x666
};

enum TapeConstant
{
    TapeInfiniteLifetime = 0xFFFF,
    TapeFixedFractionBits = 12
};

// Externals

// Globals
bool CTape::mOkayToDisplayContinueButton;
bool CTape::mOkayToDisplayTitle;

/** Career-progression messages displayed after collecting level tapes. */
STapeMessage TapeMessage[30] = {
    {0, "Great run! Earn more tapes", "by completing the five",
     "challenges in each level."},
    {1, "New level! You've unlocked", "the SCHOOL. ", 0},
    {1, "NEW DECK now available.", "Stats increased! ", 0},
    {0, "Collect 1 more tape to", "visit the MALL. ", 0},
    {1, "Congratulations! You've", "unlocked the MALL. ", 0},
    {0, "Just two more tapes earns", "an invite to COMPETITION #1. ", 0},
    {1, "NEW DECK now available.", "Stats increased! ", 0},
    {1, "New level! Head to the SKATEPARK",
     "to enter the Windy City Slam. ", 0},
    {0, "4 more tapes for a trip", "to the DOWNHILL JAM.", 0},
    {1, "NEW DECK now available.", "Stats increased! ", 0},
    {0, "Just 2 more tapes to unlock", "the next level... ", 0},
    {0, "One more tape and you're", "off to the DOWNHILL JAM.", 0},
    {1, "New level! You've unlocked", "the DOWNHILL JAM. ", 0},
    {0, "Five more tapes and it's a", "road trip to BURNSIDE.", 0},
    {1, "NEW DECK now available.", "Stats increased! ", 0},
    {0, "2 more tapes and you'll be", "airing it out over BURNSIDE.", 0},
    {0, "Just 1 more tape earns a trip", "to Portland. BURNSIDE awaits.", 0},
    {1, "Congratulations! You've", "unlocked BURNSIDE! ", 0},
    {0, "Rumors of a top secret", "competition abound. 7 to go.", 0},
    {0, "Location of secret ramp unknown.", "6 more tapes should help.", 0},
    {1, "NEW DECK now available. ", "Stats increased! ", 0},
    {0, "The truth is out there", "at 4 more tapes.", 0},
    {0, "Transmissions coming from the", "Southwest. 3 more tapes to go.", 0},
    {1, "The FINAL DECK is now ", "available. Stats at maximum! ", 0},
    {0, "Almost there! Just 1 more tape",
     "earns a secret competition invite!", 0},
    {1, "Congratulations! Prepare", "yourself for ROSWELL.", 0},
    {0, "Only 3 tapes remain", "in the entire game!", 0},
    {0, "The law is on to you and",
     "moving fast. Just 2 tapes left\x85 ", 0},
    {0, "The cops are closing in.", "Stay alert. Only 1 tape to go\x85 ", 0},
    {1, "You're busted!", "OFFICER DICK has arrived!", 0},
};

// Functions

/**
 * Reports whether the tape title may be drawn this frame.
 *
 * @return True while title display is enabled.
 */
bool CTape::DisplayTitle()
{
    return CTape::mOkayToDisplayTitle != 0;
}

/**
 * Reports whether the continue prompt may be drawn this frame.
 *
 * @return True while continue-prompt display is enabled.
 */
bool CTape::DisplayContinueButton()
{
    return CTape::mOkayToDisplayContinueButton != 0;
}

/**
 * Constructs a tape pickup and attaches it to the power-up list.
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
CTape::CTape(
    unsigned short PowerupType, const CVector &Pos, const CVector &Pos2,
    int Size1, int Size2, const CVector &Vel, unsigned int Flags,
    int Lifetime)
{
    mSize = Size1;
    mSize1 = Size1;
    short Scale = Size1;
    mSize2 = Size2;
    mVec1 = Pos;
    mVec2 = Pos2;
    CSVector *scale = &mScale;
    scale->vx = Scale;
    scale->vy = Scale;
    scale->vz = Scale;
    mTimer = 0;
    mType = PowerupType;
    mLifetime = Lifetime;
    mTapeNum = 0;
    mSessionTapeNum = 0;
    mOrgPos = Pos;
    mPos = Pos;
    mVel = Vel;
    mFric.Set(5, 5, 5);
    mAngVel.vy = 100;
    mAcc.vy = 8 << TapeFixedFractionBits;
    mWobbleSpeed = Rnd(20) + 90;
    mMaxWobbleAmplitude = 50;
    mWobbleAmplitude = 50;
    mRMinor = 300;

    InitItem("items");

    switch (mType)
    {
    case TapePowerUpMedalA:
        InitItem("skmedals");
        mIs3d = 1;
        mModel =
            Spool_GetModel(0x54636518, CurrentMedalsFileRegion);
        break;

    case TapePowerUpMedalB:
        InitItem("skmedals");
        mIs3d = 1;
        mModel =
            Spool_GetModel(0xba6d0434, CurrentMedalsFileRegion);
        break;

    case TapePowerUpMedalC:
        InitItem("skmedals");
        mIs3d = 1;
        mModel =
            Spool_GetModel(0x2364558e, CurrentMedalsFileRegion);
        break;

    case TapePowerUpSecretTape:
    case TapePowerUpSpecial18:
        mMessageTable = TapeMessage;
        mAngVel.vy = 150;
        mIs3d = 1;
        mModel =
            Spool_GetModel(0x7c1b2c4a, CurrentItemsFileRegion);
        break;
    }

    if (GGame != 1)
    {
        switch (mType)
        {
        case TapePowerUpLetterK:
        case TapePowerUpLetterS:
        case TapePowerUpLetterA:
        case TapePowerUpLetterE:
        case TapePowerUpLetterT:
        case TapePowerUpSecretTape:
            mLifetime = 1;
            break;
        }
    }
    else
    {
        switch (mType)
        {
        case TapePowerUpLetterK:
        case TapePowerUpLetterS:
        case TapePowerUpLetterA:
        case TapePowerUpLetterE:
        case TapePowerUpLetterT:
            if (Career_Got(2) != 0)
                mLifetime = 1;
            break;

        case TapePowerUpSecretTape:
            if (Career_Got(3) != 0)
                mLifetime = 1;
            break;
        }
    }

    AttachTo(&PowerUpList);
    if (mIs3d == 0)
        DontDisplay();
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
    Uint16 flags = mFlags;
    flags |= M3dItem_HiddenInBothViews;
    mFlags = flags;
    DeleteStuff();
}

/** Requests the shared particle cache used for the tape's 2D effect. */
void CTape::CreateBit()
{
    UseCacheForBits = 1;
}

/** Destroys the tape's glow effect. */
void CTape::DeleteStuff()
{
    if (mpGlow != 0)
    {
        delete mpGlow;
    }
    mpGlow = 0;
}

/** Restores the hover origin, advances rotation, and applies sine wobble. */
void CTape::DoPhysics()
{
    mAngles += mAngVel;
    mAngles.Mask();
    mPos = mOrgPos;
    // Truncate the wobble to whole units before adding it in fixed point.
    mPos.vy += (mWobbleAmplitude * SinCosTable[mT & SinCosAngleMask].Sin / ONE) * ONE;
    mT += mWobbleSpeed;
}

/**
 * Advances tape animation and displays queued career-progression messages.
 *
 * @param tape_no Tape index; unused.
 */
void CTape::AI(int tape_no)
{

    mTimer++;
    if (mTimer < 60)
        CTape::mOkayToDisplayTitle = 1;
    else
        CTape::mOkayToDisplayTitle = 0;

    if (mSessionTapeNum * 20 + 80 < mTimer)
        CTape::mOkayToDisplayContinueButton = 1;
    else
        CTape::mOkayToDisplayContinueButton = 0;

    if (mTimer > 60)
    {
        int temptime = mTimer - 60;
        CVector pos_offset =
            ((mVec2 - mVec1) * temptime) / 20;

        int size_offset = (mSize2 - mSize1) * temptime / 20;
        if (temptime < 20)
        {
            mOrgPos = pos_offset + mVec1;
            mSize = size_offset + mSize1;
            mWobbleAmplitude =
                mMaxWobbleAmplitude -
                (mMaxWobbleAmplitude * temptime / 20);
        }
        else
        {
            mOrgPos = mVec2;
            mWobbleAmplitude = 0;
            mSize = mSize2;
        }
    }

    int message_count = 0;
    STapeMessage *messages[5];
    messages[0] = 0;
    messages[1] = 0;
    messages[2] = 0;
    messages[3] = 0;
    messages[4] = 0;

    short Scale = mSize;
    CSVector &scale = mScale;
    scale.vx = Scale;
    scale.vy = Scale;
    scale.vz = Scale;

    for (int i = 0; i < 5; i++)
    {
        if (GTape[i] != 0)
        {
            if (i == 4)
            {
                messages[4] = &mMessageTable[GTape[4]->mTapeNum];
            }
            else if (mMessageTable[GTape[i]->mTapeNum].essential == 1)
            {
                messages[i] = &mMessageTable[GTape[i]->mTapeNum];
            }
        }
        else
        {
            messages[i - 1] = &mMessageTable[GTape[i - 1]->mTapeNum];
            break;
        }
    }

    for (int i = 0; i < 5; i++)
    {
        if (messages[i] != 0)
            message_count++;
    }

    int message_no = 0;
    for (int i = 0; i < mSessionTapeNum; i++)
    {
        if (messages[i] != 0)
            message_no++;
    }

    if (message_no * 20 + 80 < mTimer &&
        messages[mSessionTapeNum] != 0)
    {
        switch (message_count)
        {
        case 1:
            mTextX = 130;
            mTextY = 120;
            break;

        case 2:
            switch (message_no)
            {
            case 0:
                mTextX = 130;
                mTextY = 85;
                break;
            case 1:
                mTextX = 130;
                mTextY = 155;
                break;
            }
            break;

        case 3:
            switch (message_no)
            {
            case 0:
                mTextX = 130;
                mTextY = 64;
                break;
            case 1:
                mTextX = 130;
                mTextY = 120;
                break;
            case 2:
                mTextX = 130;
                mTextY = 176;
                break;
            }
            break;

        case 4:
            switch (message_no)
            {
            case 0:
                mTextX = 130;
                mTextY = 50;
                break;
            case 1:
                mTextX = 150;
                mTextY = 92;
                break;
            case 2:
                mTextX = 130;
                mTextY = 134;
                break;
            case 3:
                mTextX = 150;
                mTextY = 176;
                break;
            }
            break;

        case 5:
            switch (message_no)
            {
            case 0:
                mTextX = 130;
                mTextY = 50;
                break;
            case 1:
                mTextX = 150;
                mTextY = 85;
                break;
            case 2:
                mTextX = 130;
                mTextY = 120;
                break;
            case 3:
                mTextX = 150;
                mTextY = 155;
                break;
            case 4:
                mTextX = 130;
                mTextY = 190;
                break;
            }
            break;
        }

        Mess_SetTextJustify(1);
        Mess_SetScale(224);
        Mess_SetRGB(122, 122, 122, 0);

        if (messages[mSessionTapeNum]->Line2 == 0)
        {
            Mess_DrawText(
                mTextX, mTextY,
                messages[mSessionTapeNum]->Line1,
                0, 0, 256, 0);
        }
        else if (messages[mSessionTapeNum]->Line3 == 0)
        {
            Mess_DrawText(
                mTextX, mTextY - 8,
                messages[mSessionTapeNum]->Line1,
                0, 0, 256, 0);
            Mess_DrawText(
                mTextX, mTextY + 8,
                messages[mSessionTapeNum]->Line2,
                0, 0, 256, 0);
        }
        else
        {
            Mess_DrawText(
                mTextX, mTextY - 16,
                messages[mSessionTapeNum]->Line1,
                0, 0, 256, 0);
            Mess_DrawText(
                mTextX, mTextY,
                messages[mSessionTapeNum]->Line2,
                0, 0, 256, 0);
            Mess_DrawText(
                mTextX, mTextY + 16,
                messages[mSessionTapeNum]->Line3,
                0, 0, 256, 0);
        }
    }

    DoPhysics();
    if (mIs3d == 0)
        CreateBit();
}

/**
 * Create a tape pickup from two camera-relative endpoints.
 *
 * @param x First camera-relative X coordinate.
 * @param y First camera-relative Y coordinate.
 * @param z First camera-relative Z coordinate.
 * @param Size Initial pickup scale.
 * @param x2 Second camera-relative X coordinate.
 * @param y2 Second camera-relative Y coordinate.
 * @param z2 Second camera-relative Z coordinate.
 * @param Size2 Final interpolation scale.
 * @return Newly created tape pickup.
 */
CTape *Tape_Create(int x, int y, int z, int Size, int x2, int y2, int z2, int Size2)
{
    SVECTOR vec;
    VECTOR vec2;
    CVector TapePos;
    CVector TapePos2;

    vec.vz = z;
    vec.vx = x;
    vec.vy = y;

    gte_ldrot0(TAPES_PACKED_WORD(pCurrentCamera->Transform, 0));
    gte_ldrot1(TAPES_PACKED_WORD(pCurrentCamera->Transform, 1));
    gte_ldrot2(TAPES_PACKED_WORD(pCurrentCamera->Transform, 2));
    gte_ldrot3(TAPES_PACKED_WORD(pCurrentCamera->Transform, 3));
    gte_ldrot4(TAPES_PACKED_WORD(pCurrentCamera->Transform, 4));
    gte_ldvxy0(TAPES_PACKED_WORD(vec, 0));
    gte_ldvz0(TAPES_PACKED_WORD(vec, 1));
    gte_mvmva(0, 0, 0, 3, 0);
    gte_stlvnl(&vec2);

    TapePos.vx = vec2.vx +
        (pCurrentCamera->Position.vx << TapeFixedFractionBits);
    TapePos.vy = vec2.vy +
        (pCurrentCamera->Position.vy << TapeFixedFractionBits);
    TapePos.vz = vec2.vz +
        (pCurrentCamera->Position.vz << TapeFixedFractionBits);

    vec.vx = x2;
    vec.vy = y2;
    vec.vz = z2;
    vec2.vx = 0;
    vec2.vy = 0;
    vec2.vz = 0;

    gte_ldrot0(TAPES_PACKED_WORD(pCurrentCamera->Transform, 0));
    gte_ldrot1(TAPES_PACKED_WORD(pCurrentCamera->Transform, 1));
    gte_ldrot2(TAPES_PACKED_WORD(pCurrentCamera->Transform, 2));
    gte_ldrot3(TAPES_PACKED_WORD(pCurrentCamera->Transform, 3));
    gte_ldrot4(TAPES_PACKED_WORD(pCurrentCamera->Transform, 4));
    gte_ldvxy0(TAPES_PACKED_WORD(vec, 0));
    gte_ldvz0(TAPES_PACKED_WORD(vec, 1));
    gte_mvmva(0, 0, 0, 3, 0);
    gte_stlvnl(&vec2);

    TapePos2.vx = vec2.vx +
        (pCurrentCamera->Position.vx << TapeFixedFractionBits);
    TapePos2.vy = vec2.vy +
        (pCurrentCamera->Position.vy << TapeFixedFractionBits);
    TapePos2.vz = vec2.vz +
        (pCurrentCamera->Position.vz << TapeFixedFractionBits);

    CTape *Tape = new CTape(
        TapePowerUpSpecial18, TapePos, TapePos2, Size, Size2,
        ZeroVector, 0, TapeInfiniteLifetime);

    Tape->mWobbleAmplitude = 10;
    Tape->mMaxWobbleAmplitude = 10;
    Tape->mWobbleSpeed = 80;
    Tape->mFlags |= M3dItem_Scaled;
    return Tape;
}
