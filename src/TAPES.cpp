// Tape pickups: the career-progression messages shown when a tape is
// collected, the tape's hover motion, and creating a tape in front of the
// camera.

#include "TYPES.h"
#include "TAPES.h"
#include "MAIN.h"
#include "M3D.h"
#include "POWERUP.h"
#include "PICKUPS.h"
#include "TRIG.h"
#include "CAREER.h"
#include "SPOOL.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "globals.h"
#include "CBODY.h"
#include "UTILS.h"
#include "SCAMERA.h"
#include "CBIT.h"
#include "CTAPE.h"
#include "CURRENTCAMERA.h"
#include "ZEROVECTOR.h"
#include "CVECTOROPS.h"
#include "MESS.h"
#include "GTAPE.h"
#include "BIT.h"
#include "RCOSSIN.h"
#include "FONTTOOLS.h"

/** Frames a tape takes to move into place, and frames between two messages. */
static const Sint32 TapeMoveFrames = 20;

/** Frames a tape stays where it appears, with the title, and when the first one is in place. */
enum { TapeMoveStart = 60, TapeMoveEnd = TapeMoveStart + TapeMoveFrames };

/** Whether the button that ends the display is shown yet. */
Sint32 CTape::mOkayToDisplayContinueButton;
/** Whether the title is still shown. */
Sint32 CTape::mOkayToDisplayTitle;

/** What to tell a player who has collected as many tapes as the index says. */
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

/**
 * Reports whether the tape title may be drawn this frame.
 *
 * @return True while title display is enabled.
 */
bool CTape::DisplayTitle()
{
    return mOkayToDisplayTitle;
}

/**
 * Reports whether the continue prompt may be drawn this frame.
 *
 * @return True while continue-prompt display is enabled.
 */
bool CTape::DisplayContinueButton()
{
    return mOkayToDisplayContinueButton;
}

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
CTape::CTape(
    Uint16 PowerupType, const CVector &Pos, const CVector &Pos2,
    Sint32 Size1, Sint32 Size2, const CVector &Vel, Uint32 Flags,
    Sint32 Lifetime)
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
        mModel =
            Spool_GetModel(GOLDMEDALCHECKSUM, CurrentMedalsFileRegion);
        break;

    case SILVERMEDALPICKUP:
        InitItem("skmedals");
        mIs3d = 1;
        mModel =
            Spool_GetModel(SILVERMEDALCHECKSUM, CurrentMedalsFileRegion);
        break;

    case BRONZEMEDALPICKUP:
        InitItem("skmedals");
        mIs3d = 1;
        mModel =
            Spool_GetModel(BRONZEMEDALCHECKSUM, CurrentMedalsFileRegion);
        break;

    case TAPEPICKUP:
    case GOTATAPETAPE:
        mMessageTable = TapeMessage;
        mAngVel.vy = TapeSpinSpeed;
        mIs3d = 1;
        mModel =
            Spool_GetModel(TAPECHECKSUM, CurrentItemsFileRegion);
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
        case TAPEPICKUP:
            mLifetime = 1;
            break;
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
            if (Career_Got(GOAL_LETTERS) != 0)
                mLifetime = 1;
            break;

        case TAPEPICKUP:
            if (Career_Got(GOAL_TAPE) != 0)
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
    mFlags |= ITEMFLAGS_INACTIVEINBOTH;
    DeleteStuff();
}

/** Meant to draw a tape without a model; it only turns on the cache for particles. */
void CTape::CreateBit()
{
    UseCacheForBits = 1;
}

/** Destroys the tape's glow effect. */
void CTape::DeleteStuff()
{
    delete mpGlow;
    mpGlow = 0;
}

/** Turns the tape and lets it bob up and down around its place. */
void CTape::DoPhysics()
{
    mAngles += mAngVel;
    mAngles.Mask();
    mPos = mOrgPos;
    // Truncate the wobble to whole units before adding it in fixed point.
    mPos.vy += (mWobbleAmplitude * Sine(mT) / ONE) * ONE;
    mT += mWobbleSpeed;
}

/**
 * Advances the display of a tape that was won in the session. After
 * TapeMoveStart frames the tape moves from its first place and size to its second
 * and stops bobbing.
 * Then its message is shown, if it has one: that of the last tape always, that
 * of an earlier one only when it is essential. The messages of all tapes share
 * the screen and appear one after another.
 *
 * @param tape_no Tape index; unused.
 */
void CTape::AI(Sint32 tape_no)
{
    mTimer++;
    if (mTimer < TapeMoveStart)
        mOkayToDisplayTitle = 1;
    else
        mOkayToDisplayTitle = 0;

    if (mSessionTapeNum * TapeMoveFrames + TapeMoveEnd < mTimer)
        mOkayToDisplayContinueButton = 1;
    else
        mOkayToDisplayContinueButton = 0;

    if (mTimer > TapeMoveStart)
    {
        Sint32 temptime = mTimer - TapeMoveStart;
        CVector pos_offset = (mVec2 - mVec1) * temptime / TapeMoveFrames;
        Sint32 size_offset = (mSize2 - mSize1) * temptime / TapeMoveFrames;

        if (temptime < TapeMoveFrames)
        {
            mOrgPos = pos_offset + mVec1;
            mSize = size_offset + mSize1;
            mWobbleAmplitude =
                mMaxWobbleAmplitude -
                mMaxWobbleAmplitude * temptime / TapeMoveFrames;
        }
        else
        {
            mOrgPos = mVec2;
            mWobbleAmplitude = 0;
            mSize = mSize2;
        }
    }

    Sint32 message_count = 0;
    STapeMessage *messages[CareerOrdinaryGoalCount];
    messages[0] = 0;
    messages[1] = 0;
    messages[2] = 0;
    messages[3] = 0;
    messages[4] = 0;

    mScale.Set(mSize, mSize, mSize);

    for (Sint32 i = 0; i < CareerOrdinaryGoalCount; i++)
    {
        if (GTape[i] != 0)
        {
            // The message of the last tape is shown always, that of an
            // earlier one only if it is essential.
            if (i == CareerOrdinaryGoalCount - 1)
            {
                messages[i] = &mMessageTable[GTape[i]->mTapeNum];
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

    for (Sint32 i = 0; i < CareerOrdinaryGoalCount; i++)
    {
        if (messages[i] != 0)
            message_count++;
    }

    Sint32 message_no = 0;
    for (Sint32 i = 0; i < mSessionTapeNum; i++)
    {
        if (messages[i] != 0)
            message_no++;
    }

    if (message_no * TapeMoveFrames + TapeMoveEnd < mTimer &&
        messages[mSessionTapeNum] != 0)
    {
        // Spread the messages over the height of the screen.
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

        Mess_SetTextJustify(LEFTJUSTIFY);
        Mess_SetScale(224);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);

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
CTape *Tape_Create(Sint32 x, Sint32 y, Sint32 z, Sint32 Size, Sint32 x2, Sint32 y2, Sint32 z2, Sint32 Size2)
{
    CTape *Tape;
    SVECTOR vec;
    VECTOR vec2;
    CVector TapePos;
    CVector TapePos2;

    vec.vx = x;
    vec.vy = y;
    vec.vz = z;

    gte_ldrot0(PACKED_WORD(pCurrentCamera->Transform, 0));
    gte_ldrot1(PACKED_WORD(pCurrentCamera->Transform, 1));
    gte_ldrot2(PACKED_WORD(pCurrentCamera->Transform, 2));
    gte_ldrot3(PACKED_WORD(pCurrentCamera->Transform, 3));
    gte_ldrot4(PACKED_WORD(pCurrentCamera->Transform, 4));
    gte_ldvxy0(PACKED_WORD(vec, 0));
    gte_ldvz0(PACKED_WORD(vec, 1));
    gte_mvmva(0, 0, 0, 3, 0);
    gte_stlvnl(&vec2);

    TapePos.vx = vec2.vx +
        (pCurrentCamera->Position.vx << FRACBITS);
    TapePos.vy = vec2.vy +
        (pCurrentCamera->Position.vy << FRACBITS);
    TapePos.vz = vec2.vz +
        (pCurrentCamera->Position.vz << FRACBITS);

    vec.vx = x2;
    vec.vy = y2;
    vec.vz = z2;
    vec2.vx = 0;
    vec2.vy = 0;
    vec2.vz = 0;

    gte_ldrot0(PACKED_WORD(pCurrentCamera->Transform, 0));
    gte_ldrot1(PACKED_WORD(pCurrentCamera->Transform, 1));
    gte_ldrot2(PACKED_WORD(pCurrentCamera->Transform, 2));
    gte_ldrot3(PACKED_WORD(pCurrentCamera->Transform, 3));
    gte_ldrot4(PACKED_WORD(pCurrentCamera->Transform, 4));
    gte_ldvxy0(PACKED_WORD(vec, 0));
    gte_ldvz0(PACKED_WORD(vec, 1));
    gte_mvmva(0, 0, 0, 3, 0);
    gte_stlvnl(&vec2);

    TapePos2.vx = vec2.vx +
        (pCurrentCamera->Position.vx << FRACBITS);
    TapePos2.vy = vec2.vy +
        (pCurrentCamera->Position.vy << FRACBITS);
    TapePos2.vz = vec2.vz +
        (pCurrentCamera->Position.vz << FRACBITS);

    Tape = new CTape(
        GOTATAPETAPE, TapePos, TapePos2, Size, Size2,
        ZeroVector, 0, PowerUpInfiniteLifetime);

    Tape->mWobbleAmplitude = 10;
    Tape->mMaxWobbleAmplitude = 10;
    Tape->mWobbleSpeed = PickupWobbleSpeed;
    Tape->mFlags |= ITEMFLAGS_SCALED;
    return Tape;
}
