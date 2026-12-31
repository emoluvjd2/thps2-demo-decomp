// PHYSICS.cpp -- Skater physics: ground, air, rail, wall-ride, manual and plant
// movement, collisions and bails, button input and trick scripts, trick
// scoring, and the skater's rolling, grind and wind sounds.
//
// The calls to Debug_RunAnim and its siblings pass __LINE__, and the game holds
// the numbers, so each call stands on the line it had in the original file. The
// blank runs stand where that file had lines that left no code. An edit here
// has to leave every call on its line.

#include "TYPES.h"
#include "globals.h"
#include "PHYSICS.h"

// Particle classes
#include "CCAMERA.h"
#include "CBIT.h"
#include "CGRINDSPARK.h"
#include "CSPARK.h"

#include "SBUTTONEVENT.h"
#include "STRICKQUEUE.h"

#include "M3D.h"
#include "M3DFACE.h"
#include "PANEL.h"
#include "MECH.h"
#include "EDITORGLOBAL.h"
#include "MAIN.h"
#include "RFRONT.h"
#include "STATS.h"
#include "SKATERRATINGS.h"
// Current level, replay descriptors and the bit-cache switch.
#include "GLEVEL.h"
#include "VIDEOINFO.h"
#include "BIT.h"

#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include <LIBGPU.H>
#include "MIPS.h"
#include "M3DUTILS.h"
#include "M3DZONE.h"
#include "PAD.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
#include "VIDEO.h"
#include "M3DCOLIJ.h"

#include "CTRICK.h"
#include "CPANELDATA.h"
#include "CAREER.h"
#include "EPHYSICSSTATE.h"
#include "BAIL.h"
#include "CROWD.h"
#include "FILEIO.h"
#include "RAIL.h"
#include "TRIG.h"
#include "TRIGNODE.h"
#include "TRIGSTATE.h"
#include "SPOOL.h"
#include "CSUPER.h"
#include "M3DMATHS.h"
#include "FIXEDVECTORLENGTH.h"
#include "CVECTOROPS.h"
#include "SFX.h"
#include "MEM.h"
#include "PLATFORM.h"
#include "TRICKOB.h"
#include "UTILS.h"
#include "DEFAULTANIMATIONS.h"
#include "ZEROVECTOR.h"
#include "CBRUCE.h"
#include "SKATERANIMS.h"
#include "TRICKSCRIPT.h"
#include "TAG.h"
#include "TRICKDATABASE.h"
#include "SKATERHOOKS.h"
#include "CUSTOMSKATER.h"
// The frame of the head bail on which each skater bleeds.
#include "HEADBLOODATFRAME.h"

// Called before they are defined.
void GetFaceFlags(SLineInfo *line_info);
Sint32 PingPong(Sint32 a, Sint32 b, Sint32 fps);
void ProjectCVectorToPlane(CVector *V, SVECTOR Normal);
void CVectorRotateToPlane(CVector *InVector, SVECTOR *Normal, CVector *OutVector);
void UberFrig(CBruce *pSkater, CVector Pos, char *text);
void ExtraAnims_AddTrick(Uint8 *pTrick);
void ExtraAnims_AddTrickTable(Sint16 *pKeys);
Sint32 InterpolateFrame(Sint32 Current, Sint32 Dest);

/** Animation phases used by mBrakeMode. */
static const Sint32 BRAKE_NOT = 0;
static const Sint32 BRAKE_START = 1;
static const Sint32 BRAKE_RETURN = 3;
static const Sint32 BRAKE_END = 4;
static const Sint32 BRAKE_FOOTDOWN = 5;
static const Sint32 BRAKE_FOOTBACK = 6;

/** Default animation IDs followed by the writable extra-animation workspace. */
Sint16 DefaultAnimations[364] = {
    SKATER_ANIM_IDLE,
    SKATER_ANIM_KICK_OFF,
    SKATER_ANIM_KICK_LOOP,
    SKATER_ANIM_KICK_TO_IDLE,
    SKATER_ANIM_OLLIE,
    SKATER_ANIM_LAND,
    SKATER_ANIM_TURN_LEFT,
    SKATER_ANIM_TURN_RIGHT,
    SKATER_ANIM_CROUCH,
    SKATER_ANIM_CROUCH_TURN_LEFT,
    SKATER_ANIM_CROUCH_TURN_RIGHT,
    11,
    SKATER_ANIM_FLAIL_HIT_BACK,
    SKATER_ANIM_NOLLIE,
    SKATER_ANIM_IN_AIR_IDLE,
    16,
    17,
    SKATER_ANIM_LAND_TO_CROUCHED,
    SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE,
    SKATER_ANIM_IDLE_TO_IN_AIR_IDLE,
    SKATER_ANIM_WALLRIDE_LEFT,
    SKATER_ANIM_WALLRIDE_RIGHT,
    37,
    38,
    39,
    ANIM_MANUAL,
    ANIM_NOSEBALANCE,
    42,
    44,
    SKATER_ANIM_FALLBACK,
    47,
    SKATER_ANIM_BRAKE_OLD,
    SKATER_ANIM_FACESMASH,
    SKATER_ANIM_GETUP,
    56,
    57,
    58,
    65,
    66,
    67,
    68,
    69,
    70,
    71,
    72,
    SKATER_ANIM_GET_OFF_BOARD,
    SKATER_ANIM_GET_ON_BOARD,
    SKATER_ANIM_OFF_BOARD,
    99,
    100,
    101,
    102,
    103,
    104,
    128,
    129,
    132,
    133,
    SKATER_ANIM_CESS_SLIDE,
    SKATER_ANIM_BRAKE_SLIDE,
    138,
    137,
    69,
    SKATER_ANIM_BONELESS,
    SKATER_ANIM_NOLLIE_STANCE,
    SKATER_ANIM_CROUCHED_NOLLIE_STANCE,
    203,
    204,
    206,
    207,
    SKATER_ANIM_NO_COMPLY,
    EndOfAnimations,
    EndOfAnimations,
};

/** Gravity with the simulation cheat, in percent. */
enum { SimGravity = 150 };

/** Frames on one normal after which he stands by it. */
enum { SettledNormalFrames = 25 };

/** Ground steering and the lean animation use the same base angle. */
enum { GroundLeanLimit = 45 * ONE };

/**
 * The skater's vertical acceleration depends on the riding state. In the air it
 * is 130 times the trick gravity.
 */
enum { GROUND_GRAVITY = 6500, WALL_GRAVITY = 9000, RAIL_GRAVITY = 13000 };

/** Frames for the looping wall-ride stance on either side. */
static const Sint32 WallRideLoopStart = 7;
static const Sint32 WallRideLoopEnd = 9;
static const Sint32 WallRideLoopFPS = 15;

/** Heading deflections are in 1/4096 turns. Push speed uses 20.12 units. */
static const Sint32 ANGLE_FROM_WALL = 25;
static const Sint32 WALLRIDE_REFLECTION_ANGLE = 200;
static const Sint32 REFLECTION_PUSH_SPEED = 205;

Sint32 Cheat_DoubleMoon = 0;
Sint32 Cheat_JetPack = 0;
Sint32 Cheat_StatsOverride = 0;
/** The direction up in the world, set every frame. */
CVector WorldUp;
Sint32 SelectedControlScheme = 1; // Nothing uses it.

/** Downward acceleration applied to gravity-driven gameplay objects. */
CVector WorldGravity(0, 8 * ONE, 0);

/** Nothing uses this. */
CVector UpNormal;

/** Player-one multiplayer wins, losses, streak, and high-tag record. */
Sint32 GWins1;
Sint32 GLosses1;
Sint32 GStreak1;
Sint32 GHighTags1;

/** Player-two multiplayer wins, losses, streak, and high-tag record. */
Sint32 GWins2;
Sint32 GLosses2;
Sint32 GStreak2;
Sint32 GHighTags2;

/** Flags of the last face GetFaceFlags looked at, and its kind of ground. */
Sint32 Face_Air;
Sint32 Face_Skateable;
Sint32 Face_WallRide;
Sint32 Face_Visible;
Sint32 Face_Terrain;
/** The face itself. */
Uint32 *Face_pFace;

/** Set to 10 for each stat that is used. Nothing reads it. */
Uint8 LastStatsUsed[NUMSTATS];

/** How much of the loss from riding switch each stat takes, in percent. */
static Sint32 SwitchStatEffect[NUMSTATS] = {50, 50, 100, 20, 50, 100, 100, 80, 100, 100};
/** What a full special meter adds to each stat, before a factor of 0.3. */
static Sint32 SpecialStatEffect[NUMSTATS] = {30, 10, 100, 50, 20, 100, 100, 100, 100, 100};
/** The most each stat can reach. */
static Sint32 SpecialStatCap[NUMSTATS] = {100, 100, 130, 110, 100, 130, 100, 130, 130, 130};
/** What the kid cheat adds to each stat, and the most they reach with it. */
static Sint32 Kid_Boost[NUMSTATS] = {100, 30, 0, 0, 0, 60, 100, 120, 100, 150};
static Sint32 Kid_Stats[NUMSTATS] = {100, 100, 130, 110, 100, 160, 100, 200, 130, 200};

/** How much of a change of build each body part takes, in percent. */
static Sint16 FatTable[CREATE_PARTS] = {100, 100, 20, 100, 100, 20, 100, 100, 100, 20, 100, 100, 20, 100, 100, 10};
static Sint16 KidTable[CREATE_PARTS] = {80, 100, 100, 100, 100, 100, 100, 80, 80, 100, 100, 100, 100, 100, 100, 250, 190, 190, 190};
static Sint16 HeadTable[CREATE_PARTS] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100};

/** Number of extra animations appended to the default table. */
Sint32 NumExtraAnims;

/** Measure ground and wall contacts from 70 units above the skater. */
enum { SurfaceProbeHeight = 70, ShortProbeDepth = 128, GroundProbeDepth = 256, SurfaceContactDistance = 116 };

/** How far to the side a leaning skater looks for a wall. */
enum { MAX_LEAN_DIST = 90 };

/** A wall whose normal points down at least this much throws the skater off. */
enum { DownwardNormalLimit = 3278 };

/** How long he turns to the fall line after a takeoff. Each frame of steering takes three off, or one with square or circle held. */
enum { AutoTurnTime = 15, AutoTurnStep = 3 };

/** Frames without a rail after he leaves one, and without that same rail, also when he jumps off it. */
enum { NoRailFrames = 5, NoSameRailFrames = 15, JumpNoSameRailFrames = 5 };

/** Frames without a rail, and without a trick, after something in the air turned him off. */
enum { DeflectedNoRailFrames = 10, DeflectedNoTrickFrames = 15 };

/** Strength with which he is steered toward the fall line on the ground and in a wall ride. */
enum { GroundFallLinePull = 40, WallRideFallLinePull = 4 };

/** How much farther he reaches for the ground after an invisible face, and what that loses in each frame. */
enum { AirReach = 20, AirReachStep = 5 };

/** Sixtieths of a second without a turn after which he can be turned to the other side, and the fall line for each step of the turn. */
enum { TurnMemoryFrames = 10, FallLinePerStep = 260 };

/** How far he reaches for the ground on an invisible face. */
enum { InvisibleContactDistance = 160 };

/** Dot of the normals of two faces below which the edge between them is sharp: he reaches farther, or skates off. */
enum { SharpEdgeDot = 3800, SkateOffDot = 3000 };

/** Distance on a rail for which the grind scores again. */
enum { GrindScoreDistance = 30 };

/** Share of the forward velocity, in 4096ths, that is taken from the acceleration. */
enum { RollingDrag = 8, TooFastDrag = 0, GrassDrag = 120, WaterDrag = 120, DirtDrag = 180, ManualDrag = 20 };

/** Points of a landing's score for one step more speed. */
enum { LandingBoostScore = 100 };

/** A crouch stands him straight when he leans less than this. */
enum { CrouchLeanLimit = 10 * ONE };

/** Sixtieths of a second after leaving the ground in which he can still jump. */
enum { LateJumpFrames = 20 };

/** Upward speed that a jump off a wall ride and a boneless add. */
enum { WallRideJumpSpeed = 15 * ONE, BonelessSpeed = 5 * ONE };

/** Two skaters this near run into each other. */
enum { PlayerContactDistance = 60 };

/** Sixtieths of a second that a jump off a tagged face stays in the state that sticks to invisible faces. */
enum { StickToStateFrames = 25 };

/**
 * Copies the flags of the face a line check hit into the Face_* globals: air,
 * skateable, wallride, terrain type and visibility.  Does nothing when the
 * check hit no item.
 *
 * @param line_info  Collision result whose face data supplies the flags.
 */
void GetFaceFlags(SLineInfo *line_info)
{
    if (line_info->pItem != 0)
    {
        Uint32 *face = line_info->pFace;
        Uint32 flags = M3dFace_SurfaceFlags(face);
        Face_Air = flags & FU_BULLETSMISS;
        Face_Skateable = (flags & FU_NONSKATEABLE) == 0;
        Face_WallRide = (flags & FU_NONWALLRIDE) == 0;
        Face_Visible = face[CFACE_FLAGS] & FACEFLAGS_TRANSRATELO;
        Face_Terrain = (flags & FU_TERRAIN) >> FU_TERRAINSHIFT;
        Face_pFace = face;
    }
}

/**
 * Ping-pong a frame counter across a range at the requested rate
 *
 * @param a  First frame in the range.
 * @param b  Last frame in the range.
 * @param fps  Playback rate used to advance the range.
 * @return The current frame in the ping-pong cycle.
 */
Sint32 PingPong(Sint32 a, Sint32 b, Sint32 fps)
{
    Sint32 dif = b - a;
    Sint32 x = XFrames / (FramesPerSecond / fps) % (dif * 2);
    if (x > dif) x = dif * 2 - x;
    return a + x;
}

/** Height of the skater's rotation pivot in 20.12 coordinates. */
enum { SpinPivotHeight = 70 * ONE };

/**
 * Saves the current position and rotation matrix for TempRestore, applies the
 * flip and X/Z spin angles about a point 70 units up the skater and any manual
 * lean, then rebuilds the world transform.
 */
void CBruce::TempTransform()
{
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;

    mTempRotationMatrix = mRotationMatrix;
    mTempPos = mPos;

    if (mFlipNum || mRotateTotal[0] || mRotateTotal[2])
    {
        VECTOR zero;
        VECTOR v;
        VECTOR v2;
        VECTOR v3;

        zero.vx = zero.vy = zero.vz = 0;

        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);

        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vx = RotAngle.vy = RotAngle.vz = 0;

        RotAngle.vx = mRotateTotal[0] & AngleMask;
        RotAngle.vz = mRotateTotal[2] & AngleMask;
        if (mFlipNum) RotAngle.vx = mFlipAngle & AngleMask;

        RotMatrixZYX(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);

        mPos.vx = mPos.vx + v2.vx - v3.vx;
        mPos.vy = mPos.vy + v2.vy - v3.vy;
        mPos.vz = mPos.vz + v2.vz - v3.vz;
    }

    if (mManualLean)
    {
        MATRIX Rail_RotMatrix;
        SVECTOR RotAngle;

        RotAngle.vy = 0;
        RotAngle.vz = 0;
        RotAngle.vx = (mManualLean / 10 * 80 / 100) & AngleMask;
        RotMatrixYXZ(&RotAngle, &Rail_RotMatrix);
        MulMatrix(&mRotationMatrix, &Rail_RotMatrix);
        FRUVectorsFromRotMatrix();
    }

    // Rebuild the skater's world transform.
    M3d_BuildTransform(this);
}

/**
 * Return one of a skater's boards.
 *
 * @param skater  Skater number.
 * @param board  Board number; a created skater's boards after the first eight
 *               are the custom ones.
 */
SBoard *GetBoardInfoPointer2(Sint32 skater, Sint32 board)
{
    if (!(Stats[skater].Flags & SKATER_CUSTOM)) return &Stats[skater].Boards[board];
    if (board < SkaterBoardCount) return &Stats[skater].Boards[board];
    return &ExtraDecks[board - SkaterBoardCount];
}

/** What a point of a board's rating adds to a stat. */
enum { BoardStatBonus = 10 };

/**
 * Work out the ratings of the player's best board and what they add to the
 * skater's stats.  Every board bought raises the ratings.
 *
 * The original looks the boards up by the number of the player, 0 or 1, where
 * the career records and the boards go by the number of the skater. Whoever
 * plays alone gets the ratings of the first skater's boards. In HORSE the one
 * skater on the screen always has number 0, so that both players ride with the
 * trucks of the first.
 */
void CBruce::GetBoardStats()
{
    Sint32 boards = 0;
    Sint32 i;

    mBoardBalance = 1;
    mBoardSpeed = 1;
    mBoardOllie = 1;
    mBoardTurning = GCareer.LastTrucks[mIndex];
    for (i = 0; i < SkaterBoardCount + CustomBoardCount; i++)
    {
        Sint32 bit = 1 << i;
        if (Career_GetCharacterProgress(mIndex)->PurchasedDecks & bit) boards++;
    }

    SBoard *board = GetBoardInfoPointer2(mIndex, boards - 1);
    if (board->ollie > mBoardOllie) mBoardOllie = board->ollie;
    if (board->speed > mBoardSpeed) mBoardSpeed = board->speed;
    if (board->balance > mBoardBalance) mBoardBalance = board->balance;

    for (Sint32 i = 0; i < NUMSTATS; i++)
        mBoardBonus[i] = 0;

    Sint32 rating = mBoardSpeed - 1;
    if (rating-- > 0) mBoardBonus[STATS_SPEED] += BoardStatBonus;
    if (rating-- > 0) mBoardBonus[STATS_AIR] += BoardStatBonus;
    if (rating-- > 0) mBoardBonus[STATS_SPEED] += BoardStatBonus;
    if (rating > 0) mBoardBonus[STATS_AIR] += BoardStatBonus;
    Sint32 pop = mBoardOllie - 1;
    if (pop-- > 0) mBoardBonus[STATS_OLLIE] += BoardStatBonus;
    if (pop-- > 0) mBoardBonus[STATS_HANGTIME] += BoardStatBonus;
    if (pop-- > 0) mBoardBonus[STATS_OLLIE] += BoardStatBonus;
    if (pop > 0) mBoardBonus[STATS_HANGTIME] += BoardStatBonus;
    if (mBoardBalance) mBoardBonus[STATS_LANDING] = (mBoardBalance - 1) * 5;
}

/** The lowest stat with two players, the highest for riding switch, and that of spins in the simulation. */
enum { LowestVersusStat = 30, HighestSwitchStat = 100, SimSpinStat = 250 };

/**
 * Return one of the skater's stats with every bonus: the board's, the special
 * meter's, the player's handicap, the stance's and the cheats'.
 *
 * In HORSE the handicap of the first player counts in the turns of both, since
 * the one skater on the screen always has number 0.
 *
 * @param Stat Stat to return.
 * @return The stat in tenths of a point.
 */
Sint32 CBruce::GetStat(Sint32 Stat)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(mSkaterType);
    Sint32 value;

    if (GNumberOfPlayers == 1)
    {
        value = progress->Stats[Stat] * 10;
        value += mBoardBonus[Stat];
    }
    else
    {
        value = Stats[mSkaterType].Ability[Stat] * 10 + 20;
        value += GCareer.Options.Handicap[mIndex] * 10;
        if (value < LowestVersusStat) value = LowestVersusStat;
    }

    if (Cheat_StatsOverride) value = Cheat_StatsOverride * 10;

    if (mMagicTime || Career_GetCheat(CHEAT_ALWAYS_SPECIAL)) value += SpecialStatEffect[Stat] * 30 / 100;

    if (value > SpecialStatCap[Stat]) value = SpecialStatCap[Stat];

    if (Stat != STATS_SWITCH)
    {
        // Riding switch costs part of the stat, less with a better switch stat.
        if (((mExtraFlags >> 1) & 1) != mNaturalStance)
        {
            Sint32 share = GetStat(STATS_SWITCH) * 50 + 5000;
            Sint32 riding = value * share / 10000;
            Sint32 change = riding - value;
            change = change * SwitchStatEffect[Stat] / 100;
            value += change;
        }
        if (Cheat_Kids)
        {
            value += Kid_Boost[Stat];
            if (value >= Kid_Stats[Stat]) value = Kid_Stats[Stat];
        }
    }
    else if (value > HighestSwitchStat || Cheat_Kids)
    {
        value = HighestSwitchStat;
    }

    LastStatsUsed[Stat] = 10;

    if (GGame == GAME_TAG) value = Tag_StatMod(this, Stat, value);

    if (Career_GetCheat(CHEAT_SIM) && Stat == STATS_SPIN) value = SimSpinStat;
    return value;
}

/**
 * Restores the rotation matrix and position saved by TempTransform.
 */
void CBruce::TempRestore()
{
    mRotationMatrix = mTempRotationMatrix;
    mPos = mTempPos;
}

/**
 * Assigns this skater a score-panel slot through Panel_PlayerInit: slot 0 for
 * the skater at the head of MechList, slot 1 otherwise.
 *
 * @param player_num  Player number; Panel_PlayerInit ignores it.
 */
void CBruce::Trick_PlayerInit(Uint16 player_num)
{
    Panel_PlayerInit(player_num, this);
}

/**
 * Begin a new trick sequence as the skater leaves the ground.  Clears the
 * landing and no-trick flags, marks the take-off, starts the turn to the fall line, resets the
 * tap-turn buffer (unless on an invisible face) and the spin locks, and tells the panel; in
 * free skate and its two-player form the trick history is also cleared.  Does
 * nothing while wall riding or when the skater has no play time.
 */
void CBruce::Trick_TakeOff()
{
    if (mPhysicsState == PHYSICS_IN_WALLRIDE || mPlayTime == 0) return;
    mPerfectInhibit = 0;

    mPerfectLanding = 0;
    mSloppyLanding = 0;
    mTrickTookOff = 1;
    mNoTrick = 0;
    mAutoTurn = AutoTurnTime;
    if (mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        ResetTrickBuffers();
    }

    mNoSpin = 0;
    mNoSpinScore = 0;
    Panel_TakeOff(this);
    if (GGame == GAME_PRACTICE || GGame == GAME_MULTI_FREE_SKATE)
    {
        History_Reset();
    }
}

/** Extra lean of a manual begun soon after the last one, and what it loses in each frame. */
enum { MANUAL_CHEESE = 4000, MANUAL_CHEESE_STEP = 200 };

/**
 * Records a trick with the panel.  A negative score is recorded as positive
 * with repeat-score depreciation turned off.  Ignored unless the skater has
 * taken off; in HORSE it also ends the skater's play time.
 * A trick done in a manual empties the button history and tops up the
 * manual's difficulty.
 *
 * @param pName  Trick name.
 * @param Points  Trick score; a negative value exempts the trick from
 *                repeat-score depreciation.
 * @param Lock  Panel spin lock: SpinOpen counts the spins made until the next trick, SpinLocked
 *              takes the skater's spins now, SpinNone records the trick with no spins.
 * @param GapNum  Place of the gap in GapTricks, or -1 for a trick that is no gap.
 */
void CBruce::Trick_Trick(char *pName, Sint32 Points, Sint32 Lock, Sint32 GapNum)
{
    if (mTrickTookOff == 0) return;

    if (GGame == GAME_HORSE) mPlayTime = 0;

    Sint32 Dep = 1;
    if (Points < 0)
    {
        Points = -Points;
        Dep = 0;
    }

    if (mManual)
    {
        mManualCheese = MANUAL_CHEESE;
        mpManualTrickQueued = 0;
        for (Sint32 i = 0; i < MAX_EVENT; i++)
            mEventQueue[i].Button = 0;
    }
    mPanelData.Trick(pName, Points, Lock, Dep, GapNum);
}

/**
 * Adds points to the trick being held and refreshes its panel message.  A
 * trick with a time limit ends in a bail when it is held for longer than the
 * skater's balance allows.
 *
 * @param Points  Points to add to the held trick.
 */
void CBruce::Trick_HoldTrick(Sint32 Points)
{
    mHandPlantTweaked++;
    if (mMaxHandPlant && mHandPlantTweaked > mMaxHandPlant * (GetStat(STATS_LIPBALANCE) * 113 + 2000) / 10000)
    {
        mVel.vy = 0;
        Bail(mBailNumber, DO_LIMIT);
        return;
    }
    Panel_HoldTrick(this, Points);
}

/**
 * Ends a manual in progress, empties the button history and lands the
 * manual's trick sequence.
 */
void CBruce::EndManual()
{
    if (mManual != 0)
    {
        mpManualTrickQueued = 0;
        for (Sint32 i = 0; i < MAX_EVENT; i++)
            mEventQueue[i].Button = 0;
        mManual = 0;
        Trick_Land();
    }
}

/**
 * Remember an item that part of the current combo was done on, so that it is
 * tagged when the combo is landed.  An item is kept once.
 *
 * @param pItem  Item tricked on.
 */
void CBruce::AddTrickItem(Item *pItem)
{
    Sint32 count = mTrickItems;
    if (count > MAX_TRICK_ITEM) count = MAX_TRICK_ITEM;
    for (Sint32 i = 0; i < count; i++)
    {
        if (mTrickItem[i] == pItem) return;
    }
    mTrickItem[mTrickItems++ % MAX_TRICK_ITEM] = pItem;
}

/** A turn beyond this counts as half a turn. */
enum { NEAR180 = 1500 };

/**
 * Counts the half turns spun this trick.  Outside a manual, with spin scoring
 * allowed, more than 1500 units of rotation (about 132 degrees) count as
 * one more half turn and clear the tally.
 *
 * @return mNum180Spins plus any half turn completed from the tally.
 */
Sint32 CBruce::Get180s()
{
    Sint32 spins = mNum180Spins;
    if (!mManual && !mNoSpinScore && Abs(mTallyAngles) > NEAR180)
    {
        spins++;
        mTallyAngles = 0;
    }
    return spins;
}

/**
 * Finalize spin and landing bonuses, refresh the panel's trick queue, tag the
 * items the combo was done on, award crowd/special-meter feedback, and reset
 * the per-air trick state.
 */
void CBruce::Trick_Land()
{
    mFlipNum = 0;
    mTricks++;
    mNum180Spins = Get180s();
    mPanelData.TrickMessageRefresh();

    // A lone half turn off an invisible face does not count.
    if (mPanelData.TotalSpins() == 0 || (mOldPhysicsState == PHYSICS_ON_INVISIBLE && mPanelData.TotalSpins() == 1))
    {
        mPerfectLanding = 0;
        mSloppyLanding = 0;
        mPanelData.TrickMessageRefresh();
    }

    if (mPerfectLanding) SFX_PlayX(SND_PERFECT, NormalSoundVolume, 0);

    if (mSloppyLanding) SFX_PlayX(SND_SLOPPY, NormalSoundVolume, 0);

    Sint32 trick_count = mPanelData.mTQStack;
    if ((trick_count == 0 || (trick_count > 0 && mPanelData.mTQ[trick_count - 1].locked != 0)) && mNum180Spins != 0 &&
        (mOldPhysicsState != PHYSICS_ON_INVISIBLE || mNum180Spins > 1))
    {
        Trick_Trick("OLLIE", mNum180Spins * 50, SpinOpen);
        mTrickAwarded = 1;
        mFakieOllie = 0;
    }

    Panel_Land(this);
    mNoSpinScore = 0;
    mNoSpin = 0;

    if (mTrickAwarded && mTrickItems)
    {
        Sint32 count = mTrickItems;
        if (count > MAX_TRICK_ITEM) count = MAX_TRICK_ITEM;
        MarkupSound = 1;
        StealSound = 1;
        for (Sint32 i = 0; i < count; i++)
            TrickOb_TrickedOnItem(mTrickItem[i], this, mPanelData.mLandedScore);
        mTrickItems = 0;
    }

    if (mTrickAwarded && GGame == GAME_HORSE) mPlayTime = 0;

    Crowd_Cheer(mPanelData.mLandedTotal);

    if (mTrickAwarded)
    {
        if (mMagicTime == 0)
        {
            mMagicPoints += mPanelData.mLandedTotal;
            if (mMagicPoints >= MAGIC_POINTS)
            {
                mMagicPoints = 0;
                mMagicTime = MAGIC_TIME;
            }
        }
        else
        {
            mMagicTime += mPanelData.mLandedTotal / 5;
            if (mMagicTime > MAGIC_TIME) mMagicTime = MAGIC_TIME;
        }
    }

    mTrickAwarded = 0;
    mDoingWhatTrick = 0;
    mNum180Spins = 0;
    mTallyAngles = 0;
    mTrickTookOff = 0;
}

/**
 * Ends the trick sequence with a bail: clears the take-off, spin, gap and
 * special-meter state, has the crowd react (to the lost score, or to the bail
 * speed when there was none), tells the panel and vibrates the pad.  In HORSE it
 * also ends the play time.
 */
void CBruce::Trick_Bail()
{
    if (GGame == GAME_HORSE)
    {
        mPlayTime = 0;
    }
    mTrickItems = 0;
    mTrickTookOff = 0;
    mNum180Spins = 0;
    mTallyAngles = 0;
    mpGrindGapTrick = 0;
    mpManualGapTrick = 0;
    mFlipNum = 0;
    mNoSpinScore = 0;
    mNoSpin = 0;
    mMagicPoints = 0;
    mMagicTime = 0;
    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    Sint32 Score = mPanelData.TotalScore();
    if (Score != 0)
        Crowd_Ahh(Score);
    else
        Crowd_Oww(Speed >> FRACBITS);

    Panel_Bail(this);
    mTrickAwarded = 0;
    mDoingWhatTrick = 0;
    Vibrate(8, LargeMotor, 150);
}

/**
 * Find the model that holds one of the body parts of the animation.
 *
 * @param n  Part of the animation's hierarchy.
 * @return Number of the model, or 0 if no model holds the part.
 */
Sint32 CBruce::TranslatedPartNumber(Sint32 n)
{
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        if (mAnimOrder[i] == n) return i;
    }
    return 0;
}

/**
 * Move the board and its wheels up or down in the skater's models.  The
 * height is kept with the region, so that a repeated call changes nothing.
 *
 * @param Shift  Offset to give the parts.
 */
void CBruce::ShiftBoard(Sint32 Shift)
{
    SPSXRegion *region = &PSXRegion[mRegion];
    Sint32 old = region->Shift;

    if (Shift == old) return;
    region->Shift = Shift;

    Sint32 board = mBoardPart[0];
    Sint32 truck = mBoardPart[1];
    Sint32 otherTruck = mBoardPart[2];
    Sint32 count = PSXFile_ModelCount(PSXRegion[mRegion].ppModels);
    Sint32 change = Shift - old;
    for (Sint32 i = 0; i < count; i++)
    {
        SModel *model = PSXRegion[mRegion].ppModels[i];
        Sint32 vertices = model->NumVertices;
        if (i == board || i == truck || i == otherTruck)
        {
            SVECTOR *vertex = model->Vertices;
            for (Sint32 j = 0; j < vertices; j++, vertex++)
            {
                if (!(vertex->pad & (VERTEXFLAGS_GHOST | VERTEXFLAGS_ALWAYSFACING))) vertex->vz += change;
            }
        }
    }
}

/** Thickness of a small skater's body and of a big head. */
enum { KidWeight = 120, BigHeadWeight = 250 };
/** Place of the head in the tables of the parts. */
enum { HeadPart = 15 };

/**
 * Change how thick each part of a skater's body is, for the cheats that make
 * the skater thin, fat or small.  The build is kept with the region; a build
 * already there is taken back first.  Spider-Man is left as he is.
 *
 * @param weight  Thickness of the parts in percent.
 * @param undo    Take the build back instead of setting it.
 * @param build   ESkaterBuild: small skaters and big heads have thicknesses of their own.
 */
void CSuper::Fatten(Sint32 weight, Sint32 undo, Sint32 build)
{
    if (this == GSkater[0] && (Stats[GSkater[0]->mSkaterType].Flags & SKATER_BLOODLESS)) return;
    if (this == GSkater[1] && (Stats[GSkater[1]->mSkaterType].Flags & SKATER_BLOODLESS)) return;

    if (undo)
    {
        PSXRegion[mRegion].Build = OrdinaryBuild;
    }
    else
    {
        if (PSXRegion[mRegion].Build)
        {
            if (PSXRegion[mRegion].Build == KidBuild) Fatten(KidWeight, 1, KidBuild);
            if (PSXRegion[mRegion].Build == BigHeadBuild) Fatten(BigHeadWeight, 1, KidBuild); // This undoes a kid instead: a mistake of the original.
        }
        PSXRegion[mRegion].Build = build;
    }

    Sint16 *shares = FatTable;
    if (build == KidBuild)
    {
        shares = KidTable;
        weight = KidWeight;
    }
    if (build == BigHeadBuild)
    {
        shares = HeadTable;
        weight = BigHeadWeight;
    }

    Sint32 size = Abs(weight);
    Sint32 count = PSXFile_ModelCount(PSXRegion[mRegion].ppModels);
    for (Sint32 i = 0; i < count; i++)
    {
        SModel *model = PSXRegion[mRegion].ppModels[i];
        Sint32 part = mAnimOrder[i];
        Sint32 vertices = model->NumVertices;
        SVECTOR *vertex = model->Vertices;
        for (Sint32 j = 0; j < vertices; j++, vertex++)
        {
            if (!(vertex->pad & (VERTEXFLAGS_GHOST | VERTEXFLAGS_ALWAYSFACING)))
            {
                Sint32 scale = (size * 10 - 1000) * shares[part] / 100 + 1000;
                if (undo) scale = 1000000 / scale;
                vertex->vx = vertex->vx * scale / 1000;
                vertex->vz = vertex->vz * scale / 1000;
                if (part == HeadPart) vertex->vy = vertex->vy * scale / 1000;
            }
        }
    }
}

/**
 * Switch on a vibration motor in this skater's controller.  Nothing happens
 * when vibration is disabled for the player in the options or while a replay
 * is playing back; in HORSE the pad index follows GHorsePlayer.
 *
 * @param time  Vibration duration.
 * @param motor  Controller actuator index.
 * @param value  Vibration intensity.
 */
void CBruce::Vibrate(Sint32 time, Sint32 motor, Sint32 value)
{
    Sint32 index = mIndex;
    if (GGame == GAME_HORSE)
    {
        index ^= GHorsePlayer;
    }
    if (GCareer.Options.VibrationEnabled[index] && !Video_Playing())
    {
        Pad_ActuatorOn(index, time, motor, value);
    }
}

/** Length of the fall line that counts as full tilt. An invisible face gets one this long. */
enum { FullFallLine = 13000 };

/**
 * Moves the skater into a new physics state.  Entering the air or an
 * invisible face from anything but the other counts one more air; entering an
 * invisible face records the fall line from the front vector; leaving a
 * wallride for the air swaps the right and up axes back.
 * The rotation matrix is then rebuilt from the axes.
 *
 * @param NewState  Destination physics state.
 * @param line  Source line of the caller. Not used.
 */
void CBruce::StateTransition(EPhysicsState NewState, Sint32 line)
{
    if (mPhysicsState != NewState)
    {
        if (NewState == PHYSICS_IN_AIR && mPhysicsState != PHYSICS_ON_INVISIBLE)
        {
            mAirs++;
        }
        if (NewState == PHYSICS_ON_INVISIBLE && mPhysicsState != PHYSICS_IN_AIR)
        {
            mAirs++;
        }
    }

    if (mPhysicsState != PHYSICS_ON_INVISIBLE && NewState == PHYSICS_ON_INVISIBLE)
    {
        mLastFallLine = mFront;
        mLastFallLine.vx = -Mips_FixMul(mLastFallLine.vx, FullFallLine);
        mLastFallLine.vy = Mips_FixMul(mLastFallLine.vy, FullFallLine);
        mLastFallLine.vz = -Mips_FixMul(mLastFallLine.vz, FullFallLine);
    }

    if (mPhysicsState == PHYSICS_IN_WALLRIDE && NewState == PHYSICS_IN_AIR)
    {
        if (mAnim == SKATER_ANIM_WALLRIDE_LEFT)
        {
            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                CVector Temp = mRight;
                mRight = -mUp;
                mUp = Temp;
            }
            else
            {
                CVector Temp = mRight;
                mRight = mUp;
                mUp = -Temp;
            }
        }
        else
        {
            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                CVector Temp = mRight;
                mRight = mUp;
                mUp = -Temp;
            }
            else
            {
                CVector Temp = mRight;
                mRight = -mUp;
                mUp = Temp;
            }
        }
    }

    RotMatrixFromFRUVectors();
    mOldPhysicsState = mPhysicsState;
    mPhysicsState = NewState;
}

/**
 * Applies the stance change or turn-around left pending by the previous
 * animation.  A powerslide played to frame 16 (which also clears mCess) or a
 * pending mFlipAfter toggles the model mirror flag. A pending mRotateAfter
 * turns the skater around by negating his front and right axes.
 */
void CBruce::MaybeFlipAnimationTransition()
{
    if (mAnim == SKATER_ANIM_CESS_SLIDE && mFrame >= 16)
    {
        mCess = 0;
        mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM;
    }
    if (mFlipAfter != 0)
    {
        mFlipAfter = 0;
        mFlipBackwardsFlag = 0;
        mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM;
    }
    if (mRotateAfter != 0)
    {
        mRotateAfter = 0;
        mFlipBackwardsFlag = 0;
        mFront.vx = mRotationMatrix.m[0][2] = -mFront.vx;
        mFront.vy = mRotationMatrix.m[1][2] = -mFront.vy;
        mFront.vz = mRotationMatrix.m[2][2] = -mFront.vz;
        mRight.vx = mRotationMatrix.m[0][0] = -mRight.vx;
        mRight.vy = mRotationMatrix.m[1][0] = -mRight.vy;
        mRight.vz = mRotationMatrix.m[2][0] = -mRight.vz;
    }
}

/**
 * Play an animation from its first frame to its last at normal speed, after
 * applying any pending flip or turn-around from the previous animation.
 *
 * @param x  Animation index.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim(Sint32 x, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, 0, END, NO_TURN_BACK);
}

/**
 * Play an animation from a chosen frame to its last frame at normal speed,
 * after applying any pending flip or turn-around from the previous animation.
 *
 * @param x  Animation index.
 * @param y  Starting animation frame.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim1(Sint32 x, Sint32 y, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, y, END, NO_TURN_BACK);
}

/**
 * Play an animation over a chosen frame range at normal speed, after applying
 * any pending flip or turn-around from the previous animation.
 *
 * @param x  Animation index.
 * @param y  Starting animation frame.
 * @param z  Ending animation frame.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim2(Sint32 x, Sint32 y, Sint32 z, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, y, z, NO_TURN_BACK);
}

/**
 * Play an animation over a chosen frame range at normal speed with an explicit
 * secondary target frame, after applying any pending flip or turn-around from
 * the previous animation.
 *
 * @param x  Animation index.
 * @param y  Starting animation frame.
 * @param z  Ending animation frame.
 * @param zz  Frame to turn back toward on reaching the ending frame, or 0 or
 *            less to finish there.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim3(Sint32 x, Sint32 y, Sint32 z, Sint32 zz, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, y, z, zz);
}

/**
 * Clears the buffered tap-turn state.
 */
void CBruce::ResetTrickBuffers()
{
    mTapTurn = 0;
}

/** Speed below which a bail is the slow one. */
enum { SlowBailSpeed = 45 * ONE };


























































































































































































































































































































































































































































































/**
 * Reset trick/physics state for a bail, pick the bail script, and trigger it.
 *
 * @param BailNumber  Index in GBailsList. At low speed the default script
 *                    is replaced with the slow bail.
 * @param LimitBailVel  Whether the bail path limits the skater's velocity.
 */
void CBruce::Bail(Sint32 BailNumber, ELimitBailVel LimitBailVel)
{
    mLimitBailVel = LimitBailVel;
    mFlipAngle = 0;
    ++mBails;
    mpRailTrickQueued = 0;
    mpManualTrickQueued = 0;
    mTricksQueued = 0;
    mDontStickRail = 0;
    mOnRail = 0;

    mpJumpTrick = 0;
    mpOffTrick = 0;
    mBailNumber = DefaultBailScript;
    mTrickGravity = DefaultTrickGravity;

    mCess = 0;
    mManual = 0;
    mDoingAScript = 0;

    Trick_Bail();
    mHeadHit = 0;
    mInBail = 1;
    mJumpPending = 0;
    mJumpStrength = 0;
    ResetTrickBuffers();
    mDoingATrick = 0;
    mStickToRail = 0;
    StateTransition(PHYSICS_IN_AIR, __LINE__);

    if (BailNumber == DefaultBailScript)
    {
        Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

        if (Speed < SlowBailSpeed)
        {
            BailNumber = SlowBailScript;
        }
    }

    Sint32 Offset = GBailsList[BailNumber];

    TriggerTrick(GTricks + Offset);
    UpdateScript();
    mDoingATrick = 0;
    return;

    // This never runs: the script of the bail chooses the animation. A best
    // guess at what is left of an older way to bail.
    Debug_RunAnim2(SKATER_ANIM_FACESMASH, 0, 29, __LINE__);
}

/**
 * Flatten a vector onto a plane by subtracting its component along the plane's
 * unit normal.  The result is not rescaled, so the vector loses length.
 *
 * @param V  Vector projected in place.
 * @param Normal  Plane normal.
 */
void ProjectCVectorToPlane(CVector *V, SVECTOR Normal)
{
    Sint32 dot;
    CVector N;

    COPYVEC(N, Normal);
    dot = Mips_CVecDotProd(V, &N);
    V->vx -= Mips_FixMul(dot, Normal.vx);
    V->vy -= Mips_FixMul(dot, Normal.vy);
    V->vz -= Mips_FixMul(dot, Normal.vz);
}

/**
 * Projects a vector onto a plane while preserving its original magnitude.
 *
 * @param InVector Source vector.
 * @param Normal Plane normal.
 * @param OutVector Receives the projected, rescaled vector.
 */
void CVectorRotateToPlane(CVector *InVector, SVECTOR *Normal, CVector *OutVector)
{
    Sint32 OldMag = FIXED_SQRT(Mips_CVecDotProd(InVector, InVector));

    *OutVector = *InVector;
    ProjectCVectorToPlane(OutVector, *Normal);

    Sint32 NewMag = FIXED_SQRT(Mips_CVecDotProd(OutVector, OutVector));
    OldMag >>= 8;
    NewMag >>= 8;
    if (NewMag > 0) *OutVector = (*OutVector * OldMag) / NewMag;
}

/** Where UberFrig looks for ground, how near height zero the floor around a park is, and the turn back. */
enum { GroundSearchDepth = 8000 * ONE, ParkFloorRange = 6000, ParkSearchHeight = 2000 * ONE, BackIntoParkTurn = 1200, RecoverySearchHeight = 300 * ONE };

/**
 * Keep a skater over the ground unless the skater is on a rail.
 *
 * With ground below `Pos`, light the skater from that face. In an edited
 * park, ground near height zero is the floor around the park: a probe from far
 * above then tells whether the skater is under a piece of the park, looking
 * once through a face that is not solid. If so, the skater goes back to the
 * last safe position and turns around.
 *
 * With no ground, look from above `Pos` and put the skater on what is found.
 * Then try the safe X and the safe Z coordinate; if there is no ground there
 * either, the skater returns to the safe position and its X and Z velocity
 * are recomputed from the Z velocity.
 *
 * @param pSkater  Skater to reposition.
 * @param Pos  Position to probe from.
 * @param text  Where the check was made. Not used.
 */
void UberFrig(CBruce *pSkater, CVector Pos, char *text)
{
    if (pSkater->mOnRail != 0) return;

    SLineInfo LInfo;

    // First look for ground below the proposed position.
    COPYVEC(LInfo.StartCoords, Pos);
    LInfo.EndCoords = LInfo.StartCoords;
    LInfo.EndCoords.vy += GroundSearchDepth;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0)
    {
        pSkater->mHeightAboveGround = LInfo.Position.vy - pSkater->mPos.vy - GROUND_OFFSET * ONE;

        if (GEditedPark && Abs(LInfo.Position.vy) < ParkFloorRange)
        {
            SLineInfo Above;

            COPYVEC(Above.StartCoords, Pos);
            COPYVEC(Above.EndCoords, Pos);
            Above.StartCoords.vy -= ParkSearchHeight;
            M3dColij_InitLineInfo(&Above);
            M3dZone_LineToItem(&Above, 1);
            if (Above.pItem != 0)
            {
                // Look on through a face that is not solid.
                Sint32 Through = M3dFace_SurfaceFlags(Above.pFace) & FU_NOCEILING;
                if (Through)
                {
                    Above.StartCoords.vy = Above.Position.vy + 6 * ONE;
                    M3dColij_InitLineInfo(&Above);
                    M3dZone_LineToItem(&Above, 1);
                }
                if (!Through || (Above.pItem != 0 && !(M3dFace_SurfaceFlags(Above.pFace) & FU_NOCEILING)))
                {
                    pSkater->mPos = pSkater->mSafePos;
                    pSkater->mOldPos = pSkater->mPos;
                    pSkater->RotateHeadingAndVelocity(BackIntoParkTurn, 1, 0);
                    return;
                }
            }
        }
        pSkater->CalculateDynamicLighting(LInfo.pFace, LInfo.pItem, LInfo.Position.vx >> FRACBITS, LInfo.Position.vz >> FRACBITS);
        return;
    }

    // Retry from above the position, leaving clearance over a hit.
    enum { RecoveryProbeLength = 400 * ONE };
    COPYVEC(LInfo.StartCoords, Pos);
    LInfo.StartCoords.vy -= RecoverySearchHeight;
    LInfo.EndCoords = LInfo.StartCoords;
    LInfo.EndCoords.vy += RecoveryProbeLength;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0)
    {
        COPYVEC(pSkater->mPos, LInfo.Position);
        pSkater->mPos.vy -= GROUND_OFFSET * ONE;
        pSkater->mOldPos = pSkater->mPos;
        return;
    }

    // Try the safe X coordinate while keeping the current Z.
    Sint32 OldX = pSkater->mPos.vx;
    Sint32 OldOldX = pSkater->mOldPos.vx;

    pSkater->mPos.vx = pSkater->mSafePos.vx;
    pSkater->mOldPos.vx = pSkater->mSafePos.vx;

    COPYVEC(LInfo.StartCoords, pSkater->mPos);
    LInfo.EndCoords = LInfo.StartCoords;
    LInfo.EndCoords.vy += RecoveryProbeLength;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0) return;

    // Try the safe Z coordinate with the original X coordinate.
    pSkater->mPos.vx = OldX;
    pSkater->mOldPos.vx = OldOldX;
    pSkater->mPos.vz = pSkater->mSafePos.vz;
    pSkater->mOldPos.vz = pSkater->mSafePos.vz;

    COPYVEC(LInfo.StartCoords, pSkater->mPos);
    LInfo.EndCoords = LInfo.StartCoords;
    LInfo.EndCoords.vy += RecoveryProbeLength;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0) return;

    // With no ground under either axis, restore the entire safe position.
    pSkater->mPos = pSkater->mSafePos;
    pSkater->mOldPos = pSkater->mPos;

    pSkater->mVel.vx = -pSkater->mVel.vz / 2;
    pSkater->mVel.vz = pSkater->mVel.vx / 2; // The new vx, not the old one: a mistake of the original.
}

/**
 * Counts the trick object attached to a rail node as tricked on: its item joins
 * the ones of the current combo, and in career mode it is reported at once. In
 * graffiti the nodes before this one on the rail are searched as well.
 *
 * @param Node  Rail node the skater is on.
 */
void CBruce::TrickObRailNode(Sint16 Node)
{
    Sint16 Start = Node;
    Uint16 *pTrickOb;
    while (1)
    {
        // Either of the first two links can lead to the trick object.
        Uint16 *pLinks = Trig_GetLinksPointer(Node);
        if (pLinks[0] > 0)
        {
            Sint16 *pNode = OffsetList[pLinks[1]];
            if (*pNode == GOALOB || *pNode == TRICKOB)
            {
                pTrickOb = (Uint16 *)pNode;
                break;
            }
        }
        if (pLinks[0] > 1)
        {
            Sint16 *pNode = OffsetList[pLinks[2]];
            if (*pNode == GOALOB || *pNode == TRICKOB)
            {
                pTrickOb = (Uint16 *)pNode;
                break;
            }
        }
        if (GGame != GAME_GRAFFITI) return;
        Node = Rail_PrevNodeQuick(Node, mCurrentRailStart);
        if (Node == 0 || Node == Start) return;
    }

    // The word-aligned model checksum follows the links.
    pTrickOb += pTrickOb[1] + NodeHeaderWords;
    if ((Uint32)pTrickOb & (sizeof(Uint32) - 1)) pTrickOb++;
    Item *pItem = Spool_FindEnviroItem(*(Uint32 *)pTrickOb);
    AddTrickItem(pItem);
    if (GGame == GAME_CAREER) TrickOb_TrickedOnItem(pItem, this, NoTrickScore);
}

/**
 * Awards the gap of the lip the skater is doing a lip trick on. The rail is
 * searched backward for a trick object; a command point whose gap command names
 * the same model gives the gap. Finding it scores the gap, plays the sound and
 * sends a pulse to the links of the rail node.
 */
void CBruce::CheckForLipGaps()
{
    Sint32 Node = mCurrentRailSegment;
    Sint32 Start = Node;
    Uint16 *pTrickOb;
    while (1)
    {
        // Either of the first two links can lead to the trick object.
        Uint16 *pLinks = Trig_GetLinksPointer(Node);
        if (pLinks[0] > 0)
        {
            Sint16 *pNode = OffsetList[pLinks[1]];
            if (*pNode == GOALOB || *pNode == TRICKOB)
            {
                pTrickOb = (Uint16 *)pNode;
                break;
            }
        }
        if (pLinks[0] > 1)
        {
            Sint16 *pNode = OffsetList[pLinks[2]];
            if (*pNode == GOALOB || *pNode == TRICKOB)
            {
                pTrickOb = (Uint16 *)pNode;
                break;
            }
        }
        Node = Rail_PrevNodeQuick(Node, mCurrentRailStart);
        if (Node == 0 || Node == Start) return;
    }

    // The word-aligned model checksum follows the links.
    pTrickOb += pTrickOb[1] + NodeHeaderWords;
    if ((Uint32)pTrickOb & (sizeof(Uint32) - 1)) pTrickOb++;
    Uint32 Checksum = *(Uint32 *)pTrickOb;

    for (SCommandPoint *pPoint = CommandPoints; pPoint; pPoint = pPoint->pNext)
    {
        Uint16 *pCommands = pPoint->pCommands;
        if (*pCommands++ != GAPPOLYHIT) continue;
        Uint32 *pChecksum = WHOLE_WORDS(Uint32, pCommands);
        if (*pChecksum++ != Checksum) continue;

        Sint32 GapType = *(Uint16 *)pChecksum;
        SGapTrick *pGap = GapTricks;
        Sint32 Gap = 0;
        while (pGap->Type != SGapTrick::EndOfGaps && pGap->Type != GapType)
        {
            pGap++;
            Gap++;
        }
        if (pGap->Type != SGapTrick::EndOfGaps)
        {
            Trick_Trick(pGap->Name, -pGap->Score, SpinOpen, Gap);
            mTrickAwarded = 1;
            Career_AwardGap(pGap);
            SFX_PlayX(SND_GAP, NormalSoundVolume, 0);
            Trig_SendPulse(Trig_GetLinksPointer(Node));
        }
        return;
    }
}

/** Change of the lean in a grind or a manual while the player steers. */
enum { BalanceStep = 20 };

/** Minimum dot product of adjacent unit directions for a continuous grind. */
static const Sint32 RAIL_CORNER_COSINE = 2633;

/** Sixtieths of a second in which a queued rail trick can still start. */
enum { RAIL_SPECIAL_TIME = 30 };

/** Time that a rail adds to the grind timer or takes off it. */
enum { GrindTimerStep = 40 * ONE };

/** The skater goes along a rail while the dot of its direction with his side is less than this, or 0.7. */
enum { RAIL_TOLERANCE = 2867 };

























































































































































































































































































































































































/**
 * Put the skater onto the pending rail contact and start a grind or lip trick.
 * Snaps him just above the rail, updates the grind timer and balance lean, and
 * works out his side of the rail, stance and approach angle. A rail trick queued
 * in the last half second is started if it suits the contact, otherwise the grind
 * for the stance and the held direction. If the trick keeps him on the rail, it
 * plays the rail material's sound, enters PHYSICS_ON_RAIL, turns his velocity
 * along the rail and adds a speed boost.
 *
 * @param Lipping  Set when he comes up to the rail along a vertical surface.
 */
void CBruce::StartGrind(Sint32 Lipping)
{
    // The approach is judged against the reversed rail direction.
    mRailDir = -mRailDir;
    Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
    // A best guess. The game holds this name, but nothing uses it.
    const char *lipTrickName = "Handplant";
    if (Lipping)
    {
        mFlipAfter = 0;
        mRotateAfter = 0;
        for (Sint32 i = 0; i < 3; i++)
        {
            mRotateTotal[i] = 0;
            mRotateCount[i] = 0;
            mRotateSpeed[i] = 0;
        }
        mJumpPending = 0;
    }
    mGrindReleasedLR = 0;
    mPos = mRailPos;
    mPos.vy -= RAIL_OFFSET;
    mStickToRail = 0;
    mOnRail = 1;
    mGrindPos = mPos;
    mGrindStartPos = mPos;
    /* Another rail clears the pull to one side and takes 40 frames off the
       timer, down to zero. The same rail again adds 40 frames. */
    if (mCurrentRailStart != mLastRailStart)
    {
        mGrindTime -= GrindTimerStep;
        if (mGrindTime < 0) mGrindTime = 0;
        mLastRailStart = mCurrentRailStart;
        mGrindLeanDir = 0;
    }
    else
    {
        mGrindTime += GrindTimerStep;
    }
    mGrindLeanDir = mGrindLeanDir * ((GetStat(STATS_RAILBALANCE) * -30 + 5000) * 60 / 10000) / 100 * ((mGrindTime >> FRACBITS) + 60) / ((GetStat(STATS_RAILBALANCE) + 350) / 5);
    mNumGrinds++;
    mDoingATrick = 1;
    mComboCounter++;
    mRails++;
    /* The approach from the last ground position to the rail, flattened and
       turned a quarter turn; its dot with the rail direction tells which side
       of the rail the skater came from. */
    CVector mSideVel = mRailPos - mLastGroundPos;
    mSideVel.vy = 0;
    Sint32 temp = mSideVel.vx;
    mSideVel.vx = mSideVel.vz;
    mSideVel.vz = -temp;
    Sint32 FrontDot = Mips_CVecDotProd(&mRailDir, &mFront);
    Sint32 RightDot = Mips_CVecDotProd(&mRailDir, &mRight);
    Sint32 VelDot = Mips_CVecDotProd(&mRailDir, &mSideVel);
    if (mDontStickRail != mCurrentRailStart)
    {
        mRail_RightOfRail = 0;
        mRail_FrontSide = 0;
        if (VelDot > 0) mRail_RightOfRail = 1;
        mRail_SkaterFlipped = 0;
        if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) mRail_SkaterFlipped = 1;
        if (mRail_RightOfRail != mRail_SkaterFlipped) mRail_FrontSide = 1;
    }
    mRail_Backwards = 0;
    mRail_Parallel = 0;
    if (Abs(RightDot) < RAIL_TOLERANCE)
    {
        mRail_Parallel = 1;
        if (FrontDot > 0) mRail_Backwards = 1;
    }
    else
    {
        if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) RightDot = -RightDot;
        if (RightDot < 0) mRail_Backwards = 1;
    }
    mDontStickRail = mCurrentRailStart;
    Sint32 Direction = GetDirection();
    mRail_BadLedge = 0;
    if (mRail_LedgeType != RAIL_LEDGE_NONE)
    {
        mRail_BadLedge = (mRail_LedgeType >> 1) ^ mRail_RightOfRail ^ ((-mRail_Direction + 1) >> 1);
    }
    mRailFlip = 1;
    mRailSparks = 0;
    if (mpRailTrickQueued && XFrames - mRailTrickTime < RAIL_SPECIAL_TIME && (Lipping || !mLipTrickQueued))
    {
        mActionButton = PAD_GRIND;
        mActionButtonEventTime = mRailTrickTime;
        TriggerTrick(mpRailTrickQueued);
        mpRailTrickQueued = 0;
    }
    else
    {
        if (mFlipBackwardsFlag)
        {
            mRail_Backwards ^= 1;
            mRail_SkaterFlipped ^= 1;
        }
        TriggerTrick(mRail_RightOfRail + mRail_Parallel * 2 + mRail_Backwards * 4 + mRail_SkaterFlipped * 8 + Direction * 16);
    }
    UpdateScript();
    if (mOnRail)
    {
        switch (mRailType)
        {
        case 0:
            if (mRailSparks != 0)
                SFX_PlayX(SND_LAND, NormalSoundVolume, 0);
            else
                SFX_PlayX(SND_LAND, NormalSoundVolume, 0);
            break;
        case 1:
            if (mRailSparks != 0)
                SFX_PlayX(SND_GRINDON_METAL, NormalSoundVolume, 0);
            else
                SFX_PlayX(SND_SLIDEON_METAL, NormalSoundVolume, 0);
            break;
        case 2:
            if (mRailSparks != 0)
                SFX_PlayX(SND_GRINDON_WOOD, NormalSoundVolume, 0);
            else
                SFX_PlayX(SND_GRINDON_WOOD, NormalSoundVolume, 0);
            break;
        case 3:
            if (mRailSparks != 0)
                SFX_PlayX(SND_GRINDON_COPING, NormalSoundVolume, 0);
            else
                SFX_PlayX(SND_SLIDEON_COPING, NormalSoundVolume, 0);
            break;
        }






























































































































































































































































        StateTransition(PHYSICS_ON_RAIL, __LINE__);
        // Keep only the speed along the rail, then push him forward.
        CVector Vel = mRailDir;
        Sint32 Speed = Mips_CVecDotProd(&mRailDir, &mVel);
        mVel.vx = Mips_FixMul(mRailDir.vx, Speed);
        mVel.vy = Mips_FixMul(mRailDir.vy, Speed);
        mVel.vz = Mips_FixMul(mRailDir.vz, Speed);
        Vel *= (GetStat(STATS_SPEED) + 100) / 2;
        Vel /= 10;
        mVel += Vel;
    }
    mRailDir = -mRailDir;
}

/** Allow the same unfinished rotation on a rail or on the ground. */
enum { BACKFLIP_SLACK = 300 };

/** A lip trick needs a skater who points up this much, on a surface this steep, and level enough. */
enum { LipTrickUpLimit = 3000, LipTrickRise = 2048, LipTrickNormalLimit = 1500, LipTrickTiltLimit = 2048 };

/**
 * Decides whether the skater takes the rail he has reached.  Counts down the
 * same-rail and don't-stick timers, and lets go of the rail unless Triangle is
 * held and he is not bailing, falling on an invisible face, rail-inhibited or
 * already on a rail.  A trick that cannot yet end, or an unfinished flip,
 * bails him unless the animation is within the rail slack of its target frame.
 * Otherwise the recent input is searched for a trick and, once he has taken off,
 * a grind starts; it is a lip trick when he rises straight up a near-vertical
 * surface.
 */
void CBruce::HandleStickToRail()
{
    Rail_Update(this);
    if (mPad->Triangle.Pressed == 0 && mOnRail != 0) mJumpInhibit = 0;

    if (mSameRailTimer != 0) --mSameRailTimer;

    if (mDontStickTimer > 0)
    {
        --mDontStickTimer;
        mOnRail = 0;
        mStickToRail = 0;
        return;
    }

    if (!mPad->Triangle.Pressed || mInBail || (mPhysicsState == PHYSICS_ON_INVISIBLE && mVel.vy > 0) || mRailInhibit)
    {
        mStickToRail = 0;
        return;
    }
    if (mStickToRail == 0) return;
    if (mOnRail != 0)
    {
        mStickToRail = 0;
        return;
    }
    mDontStickTimer = 0;
    if (mPhysicsState == PHYSICS_ON_GROUND)
    {
        mNum180Spins = 0;
        mTallyAngles = 0;
    }

    Sint32 Bailing = 0;
    if (mFlipNum != 0)
    {
        if (mFlipSpeed > 0)
        {
            if ((mFlipAngle & AngleMask) < FullTurn - BACKFLIP_SLACK) Bailing = 1;
        }
        else if ((mFlipAngle & AngleMask) > BACKFLIP_SLACK)
        {
            Bailing = 1;
        }
    }

    if ((mDoingATrick != 0 && mCanStartNextTrick == 0) || Bailing)
    {
        Sint32 bail = 1;

        if (mRailSlack != 0)
        {
            if (mAnimDir == 1)
            {
                if (mFrame >= mTargetFrame - mRailSlack) bail = 0;
            }
            else if (mFrame <= mTargetFrame + mRailSlack)
            {
                bail = 0;
            }
        }
        if (bail)
        {
            Bail(mRailBailNumber, DO_LIMIT);
            ++mTrickBails;
            mRailBailNumber = DefaultBailScript;
            return;
        }
    }

    if (mDoingATrick != 0) mTrickAwarded = 1;

    /* Rising to the rail along a near-vertical surface, without leaning to the
       side, makes it a lip trick. */
    Sint32 LipTrick = 0;
    if (mVel.vy < 0 && Abs(mUp.vy) < LipTrickUpLimit && mFront.vy > LipTrickRise && Abs(mNormal.vy) < LipTrickNormalLimit && Abs(mRight.vy) < LipTrickTiltLimit) LipTrick = 1;

    MaybeTriggerTrick();
    if (mTrickTookOff == 0)
    {
        mStickToRail = 0;
        return;
    }
    StartGrind(LipTrick);
}

/**
 * Bails the skater on landing during a trick script that cannot yet end, or
 * with a flip more than 300 angle units short of complete. Uses the trick's bail
 * number and counts the bail. The kid cheat prevents it.
 *
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::HandleBailOnLanding(Sint32 line)
{
    if (mInBail || Cheat_Kids) return;

    if (mDoingATrick || mFlipNum)
    {
        Sint32 Bailing = mCanStartNextTrick == 0;
        if (mFlipNum != 0)
        {
            if (mFlipSpeed > 0)
            {
                if ((mFlipAngle & AngleMask) < FullTurn - BACKFLIP_SLACK) Bailing = 1;
            }
            else if ((mFlipAngle & AngleMask) > BACKFLIP_SLACK)
            {
                Bailing = 1;
            }
        }

        if (Bailing)
        {
            Bail(mBailNumber, DO_LIMIT);
            mBailNumber = DefaultBailScript;
            mTrickBails++;
        }
    }
}

/**
 * Projects the skater's velocity and heading into the landing plane, records
 * landing quality, and chooses the lateral bail direction when nearly sideways.
 * Nothing is rated when the in-plane speed is low. A landing from too high bails
 * him or, when he ollies at the right moment, scores a big drop.
 *
 * @param Normal  Surface normal used to resolve the perpendicular bail.
 */
void CBruce::HandleBailPerpendicular(SVECTOR Normal)
{
    enum { PERFECT_COSINE = 4034, SLOPPY_COSINE = 2896, PERPENDICULAR_BAIL_COSINE = 1638 };
    CVector InplaneVel;
    Sint32 Speed;
    Sint32 Dot;

    mPerfectLanding = 0;
    mSloppyLanding = 0;

    InplaneVel = mVel;
    ProjectCVectorToPlane(&InplaneVel, Normal);

    Speed = FIXED_SQRT(Mips_CVecDotProd(&InplaneVel, &InplaneVel));
    if (Speed > 30 * ONE)
    {
        CVector PlaneUnitVector;

        PlaneUnitVector = InplaneVel;
        M3dUtils_NormaliseVector(&PlaneUnitVector);

        CVector InplaneFront = mFront;
        ProjectCVectorToPlane(&InplaneFront, Normal);
        M3dUtils_NormaliseVector(&InplaneFront);

        Dot = Mips_CVecDotProd(&PlaneUnitVector, &InplaneFront);
        if (mPerfectInhibit == 0)
        {
            // A backwards landing counts as aligned, too.
            if (Abs(Dot) >= PERFECT_COSINE) mPerfectLanding = 1;
            if (Abs(Dot) < SLOPPY_COSINE) mSloppyLanding = 1;
        }

        // Children never bail by landing sideways or from a height.
        if (Cheat_Kids) return;
        if (Abs(Dot) < PERPENDICULAR_BAIL_COSINE)
        {
            Sint32 RightDot;
            VECTOR v;
            CVector vv;

            FlipToVelocity();

            RightDot = Mips_CVecDotProd(&InplaneVel, &mRight);

            vv = mOldPos - mOldPos2;
            COPYVEC(v, vv);

            if (Abs(vv.vx) + Abs(vv.vy) + Abs(vv.vz) > 8 * ONE) setVector(&v, vv.vx >> 4, vv.vy >> 4, vv.vz >> 4);

            VectorNormal(&v, &v);

            setVector(&mFront, -v.vx, -v.vy, -v.vz);

            COPYVEC(mUp, Normal);

            gte_ldopv1(&mFront);
            gte_ldopv2(&mUp);
            gte_op12();
            gte_stlvnl(&mRight);
            gte_ldopv1(&mUp);
            gte_ldopv2(&mRight);
            gte_op12();
            gte_stlvnl(&mFront);

            RotMatrixFromFRUVectors();

            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) RightDot = -RightDot;

            if (RightDot <= 0)
                Bail(HeadBailScript, DO_LIMIT);
            else
                Bail(DefaultBailScript, DO_LIMIT);

            mPerpendicularBails++;
        }
    }

    if (!mInBail && mFramePhysicsState == PHYSICS_ON_GROUND && !Career_GetCheat(CHEAT_MOON_PHYSICS) && !Cheat_DoubleMoon && !Cheat_JetPack)
    {
        // An ollie on landing saves him from a somewhat higher drop.
        Sint32 Limit = mMaxDrop;
        if (mJumpStrength) Limit += (11 - mJumpStrength) * 60;
        Sint32 Drop = (mFallenDist + mHeightAboveGround) >> FRACBITS;
        if (Drop > Limit)
        {
            mPerfectLanding = 0;
            mSloppyLanding = 0;
            Bail(DefaultBailScript, DO_LIMIT);
        }
        else if (Drop > mMaxDrop)
        {
            Trick_Trick("BIG DROP", -((11 - mJumpStrength) * 100), SpinOpen);
        }
    }
}

/**
 * Start a trick script: mark a trick and script as running at normal animation
 * speed, clear the script's return, off and jump cursors, bail numbers and rail
 * slack, and set the default trick points and name.
 *
 * @param pTrick  Trick script to run.
 */
void CBruce::TriggerTrick(Uint8 *pTrick)
{
    mDoingATrick = 1;
    mCanStartNextTrick = 0;
    mDoingAScript = 1;
    mMaxHandPlant = 0;
    mHandPlantTweaked = 0;
    mpReturn = 0;
    mpOffTrick = 0;
    mpJumpTrick = 0;
    mpTrick = pTrick;
    mRailBailNumber = DefaultBailScript;
    mBailNumber = DefaultBailScript;
    mRailSlack = 0;
    SetAnimSpeed(AnimationFrameUnit);

    mTrickPoints = 123;
    mpTrickName = "Trick";
    mpManualTrickQueued = 0;
    mKeepManual = 0;
}

/**
 * Starts a grind trick. GGrindTricksList holds the place of its script in the
 * trick file.
 *
 * @param Trick  Index into the grind-trick table.
 */
void CBruce::TriggerTrick(Sint32 Trick)
{
    Sint32 Offset = GGrindTricksList[Trick];
    TriggerTrick(GTricks + Offset);
}

/**
 * Log a change in one button's state.  When the state differs from the one
 * last recorded, it is stored and an event (button, state, frame time) is
 * appended to the 32-entry circular button-event queue.
 *
 * @param Button  Event button number: 1-8 for the directions, 9 Circle,
 *                10 Square, 11 X, 12 Triangle, 14 L2, 16 R2.
 * @param Pressed  1 while the button is held, 0 when released.
 */
void CBruce::ButtonRecord(Uint8 Button, Uint8 Pressed)
{
    if (mCurrentButtonState[Button] == Pressed) return;

    mCurrentButtonState[Button] = Pressed;

    mEventQueue[mEventQueuePos].Button = Button;
    mEventQueue[mEventQueuePos].Pressed = Pressed;
    mEventQueue[mEventQueuePos].Time = XFrames;

    if (++mEventQueuePos == MAX_EVENT) mEventQueuePos = 0;
}

/**
 * Walk backward through button history and clear the most recent matching event.
 *
 * @param Button  Event button number to find.
 * @param Pressed  Recorded state to match: 1 for a press, 0 for a release.
 */
void CBruce::ButtonRemoveLast(Uint8 Button, Uint8 Pressed)
{
    Sint32 Event = mEventQueuePos - 1;
    if (Event < 0) Event = MAX_EVENT - 1;
    while (Event != mEventQueuePos)
    {
        if (mEventQueue[Event].Button == Button && mEventQueue[Event].Pressed == Pressed)
        {
            mEventQueue[Event].Button = 0;
            return;
        }
        Event--;
        if (Event < 0) Event = MAX_EVENT - 1;
    }
}

/**
 * Read the direction the player is pushing, combining the D-pad with the
 * analog stick (dead zone of 40).  Returns 0 for none, 1-4 for up, down, left
 * and right, and 5-8 for up-left, up-right, down-left and down-right.
 *
 * @return The direction number, 0-8 as above.
 */
Sint32 CBruce::GetDirection()
{
    // The four low bits represent up, down, left and right respectively.
    static Sint32 DirectionMap[16] = {
        0, PAD_U, PAD_D, PAD_D, PAD_L, PAD_UL, PAD_DL, PAD_DL, PAD_R, PAD_UR, PAD_DR, PAD_DR, PAD_R, PAD_UR, PAD_DR, PAD_DR,
    };

    Sint32 Direction = mPad->Up.Pressed + mPad->Down.Pressed * 2 + mPad->Left.Pressed * 4 + mPad->Right.Pressed * 8;
    if (mAY < -ANALOGTRICKZONE) Direction |= 1;
    if (mAY > ANALOGTRICKZONE) Direction |= 2;
    if (mAX < -ANALOGTRICKZONE) Direction |= 4;
    if (mAX > ANALOGTRICKZONE) Direction |= 8;
    return DirectionMap[Direction];
}

/**
 * Record this frame's input in the button-event queue.  The current direction
 * is logged as one of eight exclusive direction buttons (1-8), followed by
 * Circle (9), Square (10), X (11), Triangle (12), L2 (14) and R2 (16).
 */
void CBruce::UpdateButtons()
{
    Sint32 Direction = GetDirection();
    ButtonRecord(PAD_U, Direction == PAD_U);
    ButtonRecord(PAD_D, Direction == PAD_D);
    ButtonRecord(PAD_L, Direction == PAD_L);
    ButtonRecord(PAD_R, Direction == PAD_R);
    ButtonRecord(PAD_UL, Direction == PAD_UL);
    ButtonRecord(PAD_UR, Direction == PAD_UR);
    ButtonRecord(PAD_DL, Direction == PAD_DL);
    ButtonRecord(PAD_DR, Direction == PAD_DR);

    ButtonRecord(PAD_GRAB, mPad->Circle.Pressed);
    ButtonRecord(PAD_KICK, mPad->Square.Pressed);
    ButtonRecord(PAD_JUMP, mPad->X.Pressed);
    ButtonRecord(PAD_GRIND, mPad->Triangle.Pressed);
    ButtonRecord(PAD_L2, mPad->LeftTwo.Pressed);
    ButtonRecord(PAD_R2, mPad->RightTwo.Pressed);
}

/**
 * Adds a trick request to the skater's ten-entry pending trick queue, ignoring
 * it when the queue is full. A Triangle trick is instead kept as the pending
 * grind; a lip trick stays valid for a second longer. A manual is kept as the
 * pending manual and started if he is on the ground; a special one cancels the
 * manual he is doing and clears the recorded input.
 *
 * @param pTrick     Trick script to queue.
 * @param Button     Event button number that completed the trick (an ETrickButton).
 * @param EventTime  Time of the triggering button event.
 * @param LipTrick   Set for a lip trick.
 * @param Manual     Set for a manual.
 * @param Special    Set for a special trick.
 */
void CBruce::QueueTrick(Uint8 *pTrick, Sint32 Button, Sint32 EventTime, Sint32 LipTrick, Sint32 Manual, Sint32 Special)
{
    if (mTricksQueued == MAX_TRICKS_QUEUED) return;

    if (Button == PAD_GRIND)
    {
        mpRailTrickQueued = pTrick;
        mRailTrickTime = EventTime;
        mLipTrickQueued = LipTrick;
        if (LipTrick)
        {
            mRailTrickTime = EventTime + 60;
            if (mRailTrickTime >= XFrames) mRailTrickTime = XFrames - 1;
        }
    }
    else if (Manual)
    {
        if (mManual && Special && !mKeepManual)
        {
            mManualCheese = 0;
            mManual = 0;
            mDoingATrick = 0;
            mpManualTrickQueued = 0;
            for (Sint32 i = 0; i < MAX_EVENT; i++)
                mEventQueue[i].Button = 0;
        }
        if (mPhysicsState != PHYSICS_ON_INVISIBLE && !mManual)
        {
            mpManualTrickQueued = pTrick;
            mManualTrickTime = EventTime;
            if ((mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED) && GState != 1) MaybeManual(0, 1);
            if (Special)
            {
                for (Sint32 i = 0; i < MAX_EVENT; i++)
                    mEventQueue[i].Button = 0;
            }
        }
    }
    else
    {
        mpManualTrickQueued = 0;
        Sint32 Head = (mTrickQueueTail + mTricksQueued) % MAX_TRICKS_QUEUED;
        mTrickQueue[Head].pTrick = pTrick;
        mTrickQueue[Head].Time = XFrames;
        mTrickQueue[Head].EventTime = EventTime;
        mTrickQueue[Head].Button = Button;
        mTricksQueued++;
    }
}

/** Sixtieths of a second that a trick stays in the queue. */
enum { MAX_TRICK_QUEUE_TIME = 180 };

/**
 * Takes the oldest trick off the queue once the skater is free to start one.
 * Nothing happens during a trick or bail; unless he is in the air or on an
 * invisible face the queue is emptied. The oldest entry is started only if it
 * was queued less than MAX_TRICK_QUEUE_TIME ago, and the presses before the one
 * that completed it are forgotten.
 */
void CBruce::UpdateQueue()
{
    if (mDoingATrick || mInBail || mTricksQueued == 0) return;

    if (mPhysicsState < PHYSICS_IN_AIR || mPhysicsState > PHYSICS_IN_AIR_STICK_TO)
    {
        mTricksQueued = 0;
        return;
    }

    if (XFrames - mTrickQueue[mTrickQueueTail].Time < MAX_TRICK_QUEUE_TIME)
    {
        mActionButton = mTrickQueue[mTrickQueueTail].Button;
        mActionButtonEventTime = mTrickQueue[mTrickQueueTail].EventTime;
        for (Sint32 i = 0; i < MAX_EVENT; i++)
        {
            if (mEventQueue[i].Pressed && mEventQueue[i].Time < mActionButtonEventTime) mEventQueue[i].Button = 0;
        }
        TriggerTrick(mTrickQueue[mTrickQueueTail].pTrick);
    }
    mTrickQueueTail = (mTrickQueueTail + 1) % MAX_TRICKS_QUEUED;
    mTricksQueued--;
}

/**
 * Reports whether the button that started the current trick is still held,
 * that is, whether the event queue has no release of it after the triggering
 * press.
 *
 * @return 0 if the action event was released after its trigger time; otherwise 1.
 */
Sint32 CBruce::ActionButtonHeld()
{
    Sint32 Event = mEventQueuePos - 1;
    if (Event < 0) Event = MAX_EVENT - 1;
    while (Event != mEventQueuePos)
    {
        if (mEventQueue[Event].Button == mActionButton && !mEventQueue[Event].Pressed && mEventQueue[Event].Time > mActionButtonEventTime)
        {
            return 0;
        }
        Event--;
        if (Event < 0) Event = MAX_EVENT - 1;
    }
    return 1;
}

/** No event of the queue fits. */
enum { NoEvent = -1 };

/** Most buttons of a combination besides its last two. */
enum { MAXOTHERBUTTONS = 10 };

/** Whether an event is one of a diagonal direction. */
#define EVENT_IS_DIAGONAL(button) ((button) >= PAD_UL && (button) <= PAD_DR)

/**
 * Finds the previous pressed event within a requested time window.
 *
 * @param Event            Event queue position from which to start searching.
 * @param Skip             Number of recent events to skip.
 * @param Time             Maximum age of a matching event.
 * @param Top              Queue position at which to stop searching.
 * @param IgnoreDiagonals  Set to pass over the four diagonal directions.
 * @return The matching queue position, or NoEvent if none is found.
 */
Sint32 CBruce::GetPreviousPressedEvent(Sint32 Event, Sint32 Skip, Sint32 Time, Sint32 Top, Sint32 IgnoreDiagonals)
{
    Event -= Skip;
    if (Event < 0) Event += MAX_EVENT;
    for (;;)
    {
        if (mEventQueue[Event].Button != 0 && !(IgnoreDiagonals && EVENT_IS_DIAGONAL(mEventQueue[Event].Button)))
        {
            if (Time < XFrames - mEventQueue[Event].Time) return NoEvent;
            if (mEventQueue[Event].Pressed) return Event;
        }
        Event--;
        if (Event < 0) Event = MAX_EVENT - 1;
        if (Event == Top) return NoEvent;
    }
}

/** The timing word of a trick packs four flags above a 10-bit input window. */
static const Sint32 TrickNeedsMagic = 1 << 15;
static const Sint32 TrickIsLipTrick = 1 << 14;
static const Sint32 TrickIsManual = 1 << 13;
static const Sint32 TrickIgnoresDiagonals = 1 << 10;
static const Sint32 TrickTimeMask = (1 << 10) - 1;

/** Whether an event is one of a direction. */
#define ISDIR(button) ((button) >= PAD_U && (button) <= PAD_DR)

/**
 * Match the recent button-event history against the current skater's trick
 * key table and queue the tricks whose button sequences are complete. Tricks
 * other than manuals only count in the air, on an invisible face or in stick-to
 * air. Nothing is matched while bailing; special tricks also need magic time.
 */
void CBruce::MaybeTriggerTrick()
{
    Sint16 *pKeys;

    if (mInBail) return;
    if (this == GSkater[0])
        pKeys = GTrickTable1;
    else
        pKeys = GTrickTable2;

    while (*pKeys != 0)
    {
        Sint16 NumButtons = *pKeys++;
        pKeys += NumButtons;
        Uint8 *pTrick = GTricks + *pKeys++;
        Sint16 Time = *pKeys++;
        Sint32 Special = Time & TrickNeedsMagic;
        Sint32 LipTrick = Time & TrickIsLipTrick;
        Sint32 Manual = Time & TrickIsManual;
        Sint32 IgnoreDiagonals = Time & TrickIgnoresDiagonals;
        Time &= TrickTimeMask;

        if (!Manual && (mPhysicsState < PHYSICS_IN_AIR || mPhysicsState > PHYSICS_IN_AIR_STICK_TO)) continue;

        Sint16 *pKey = pKeys - 5;
        Sint16 ActionButton = pKeys[-3];
        Sint16 Button1 = pKeys[-4];
        Sint32 LastEvent = mEventQueuePos - 1;
        if (LastEvent < 0) LastEvent = MAX_EVENT - 1;
        if (Special && !mMagicTime) continue;

        Uint32 ActionButtonEventTime;

        if (NumButtons == 2 && ISDIR(Button1) && !ISDIR(ActionButton))
        {
            Sint32 Event1 = GetPreviousPressedEvent(LastEvent, 0, Time, LastEvent, IgnoreDiagonals);
            if (Event1 == NoEvent) continue;

            Sint32 Event2 = GetPreviousPressedEvent(Event1, 1, Time, LastEvent, IgnoreDiagonals);
            Sint32 Direction = GetDirection();
            if (Direction == 0 && Event2 == NoEvent) continue;

            if (Event2 != NoEvent)
            {
                if (mEventQueue[Event1].Button == Button1 && mEventQueue[Event2].Button == ActionButton)
                {
                    ActionButtonEventTime = mEventQueue[Event2].Time;
                    if (!Manual) ButtonRemoveLast(Button1, 1);
                }
                else if (mEventQueue[Event2].Button == Button1 && mEventQueue[Event1].Button == ActionButton)
                {
                    if (!Manual) ButtonRemoveLast(Button1, 1);
                    ActionButtonEventTime = mEventQueue[Event1].Time;
                }
                else if (Direction == Button1)
                {
                    if (mEventQueue[Event1].Button == ActionButton)
                        ActionButtonEventTime = mEventQueue[Event1].Time;
                    else if (mEventQueue[Event2].Button == ActionButton)
                        ActionButtonEventTime = mEventQueue[Event2].Time;
                    else
                        continue;
                }
                else
                {
                    continue;
                }
            }
            else
            {
                if (Direction != Button1 || mEventQueue[Event1].Button != ActionButton) continue;
                ActionButtonEventTime = mEventQueue[Event1].Time;
            }

            if (!Manual) ButtonRemoveLast(ActionButton, 1);
            QueueTrick(pTrick, ActionButton, ActionButtonEventTime, LipTrick, Manual, Special);
            continue;
        }

        // Two directions or two buttons have to come in the order of the table.
        Sint32 Ordered = (ISDIR(ActionButton) && ISDIR(Button1)) || (!ISDIR(ActionButton) && !ISDIR(Button1));

        Sint32 Event1 = GetPreviousPressedEvent(LastEvent, 0, Time, LastEvent, IgnoreDiagonals);
        if (Event1 == NoEvent) return;
        Sint32 Event2 = GetPreviousPressedEvent(Event1, 1, Time, LastEvent, IgnoreDiagonals);
        if (Event2 == NoEvent) continue;

        Sint32 OtherButton[MAXOTHERBUTTONS];
        Sint32 OtherButtonIndex = 0;
        if ((mEventQueue[Event2].Button == Button1 && mEventQueue[Event1].Button == ActionButton) ||
            (!Ordered && mEventQueue[Event1].Button == Button1 && mEventQueue[Event2].Button == ActionButton))
        {
            if (mEventQueue[Event1].Button == ActionButton)
                ActionButtonEventTime = mEventQueue[Event1].Time;
            else
                ActionButtonEventTime = mEventQueue[Event2].Time;

            Sint32 ButtonsLeft = NumButtons - 2;
            Sint32 EventX = Event2;
            while (ButtonsLeft != 0)
            {
                Sint16 WantButton = *pKey--;
                EventX = GetPreviousPressedEvent(EventX, 1, Time, LastEvent, IgnoreDiagonals);
                if (EventX == NoEvent || mEventQueue[EventX].Button != WantButton) break;
                if (OtherButtonIndex < MAXOTHERBUTTONS) OtherButton[OtherButtonIndex++] = mEventQueue[EventX].Button;
                --ButtonsLeft;
            }

            if (ButtonsLeft == 0)
            {
                if (!Manual)
                {
                    ButtonRemoveLast(Button1, 1);
                    ButtonRemoveLast(ActionButton, 1);
                    for (Sint32 i = 0; i < OtherButtonIndex; ++i)
                        ButtonRemoveLast(OtherButton[i], 1);
                }
                QueueTrick(pTrick, ActionButton, ActionButtonEventTime, LipTrick, Manual, Special);
                return;
            }
        }
    }
}

/**
 * Loads the trick file if it is not already in memory, and points
 * GTricksKeys and the other six tables at the places its header gives.
 *
 * @return 1 when the tables were loaded, or 0 when already resident.
 */
Sint32 EnsureGTricksLoaded(void)
{
    if (!GTricks)
    {
        GTricks = (Uint8 *)FileIO_OpenLoad("tricks.bin", BIGHEAP);
        Sint16 *header = TrickTable(0);
        GTricksKeys = TrickTable(header[0]);
        GGrindTricksList = TrickTable(header[1]);
        GBailsList = TrickTable(header[2]);
        GTrickTable1 = TrickTable(header[3]);
        GTrickTable2 = TrickTable(header[4]);
        GAllTricks = TrickTable(header[5]);
        GMcSqueebTricks = TrickTable(header[6]);
        return 1;
    }
    return 0;
}

/**
 * Release the trick file.
 */
void UnloadGTricks(void)
{
    if (GTricks)
    {
        Mem_Delete(GTricks);
        GTricks = 0;
        GAllTricks = 0;
    }
}

/** End of the extra-animation list. */
Sint16 *pExtraAnim = 0;
/**
 * Empties the extra-animation list, which starts just after the -1 that ends
 * the default animations in DefaultAnimations.
 */
void ExtraAnims_Reset(void)
{
    pExtraAnim = DefaultAnimations;
    while (*pExtraAnim != EndOfAnimations)
    {
        pExtraAnim++;
    }
    pExtraAnim++;
    *pExtraAnim = EndOfAnimations;
    NumExtraAnims = 0;
}

/**
 * Appends an animation to the extra-animation list and ends the list with -1.
 *
 * @param Anim  Animation index.
 */
void ExtraAnims_Add(Sint16 Anim)
{
    NumExtraAnims++;
    *pExtraAnim++ = Anim;
    *pExtraAnim = EndOfAnimations;
}

/**
 * Test whether an animation is in the default or the extra list.
 *
 * @param Anim  Animation index.
 */
Sint32 ExtraAnims_There(Sint16 Anim)
{
    Sint16 *p = DefaultAnimations;
    for (Sint32 i = 0; i < 2; i++)
    {
        while (*p != EndOfAnimations)
        {
            if (*p++ == Anim) return 1;
        }
        p++;
    }
    return 0;
}

/**
 * Adds every animation a trick script plays to the extra-animation list.
 *
 * @param pTrick  Trick script, read up to its end command.
 */
void ExtraAnims_AddTrick(Uint8 *pTrick)
{
    while (*pTrick != TRICK_EXIT)
    {
        if (*pTrick == TRICK_ANIM)
        {
            Uint8 *p = pTrick + 1;
            ExtraAnims_Add(GetWord(p));
        }
        pTrick = Trick_Skip(pTrick);
    }
}

/**
 * Walk the trick key table and add each trick's animation entries
 *
 * @param pKeys  Trick key table, terminated by a zero word; each entry's trick
 *               offset is relative to GTricks.
 */
void ExtraAnims_AddTrickTable(Sint16 *pKeys)
{
    while (*pKeys != 0)
    {
        Sint32 NumButtons = *pKeys++;
        pKeys += NumButtons;
        ExtraAnims_AddTrick(GTricks + *pKeys++);
        ++pKeys; // Skip the time window.
    }
}

/**
 * Rebuild the extra-animation list from every animation used by the selected
 * skater's trick table, and the second player's in a two-player game.  The
 * trick file is loaded for the scan and unloaded again if it was not already
 * in memory.
 */
void ExtraAnims_AddSkatersAnims(void)
{
    Sint32 Loaded = EnsureGTricksLoaded();
    ExtraAnims_Reset();
    UpdateTrickTables();

    ExtraAnims_AddTrickTable(GTrickTable1);
    if (GNumberOfPlayers == 2) ExtraAnims_AddTrickTable(GTrickTable2);

    if (Loaded) UnloadGTricks();
}

/**
 * Runs one frame of trick input: records the buttons, matches trick sequences,
 * starts a queued trick and advances any running trick script.
 */
void CBruce::HandleTricksNew()
{
    UpdateButtons();
    MaybeTriggerTrick();
    UpdateQueue();
    if (mDoingAScript) UpdateScript();
}

/**
 * Steps an animation frame toward a destination frame: by 5 when 13 or more
 * frames away, by 3 when 4 to 12 away, and by 1 when closer.
 *
 * @param Current  Current animation frame.
 * @param Dest  Destination animation frame.
 * @return The next frame after stepping toward Dest.
 */
Sint32 InterpolateFrame(Sint32 Current, Sint32 Dest)
{
    Sint32 Diff = Dest - Current;
    Sint32 Sign;

    if (Current == Dest)
    {
        return Current;
    }

    if (Diff < 0)
    {
        Sign = -1;
    }
    else
    {
        Sign = 1;
    }

    Diff = Abs(Diff);

    if (Diff >= 13)
    {
        return Current + Sign * 5;
    }

    if (Diff >= 4) return Current + Sign * 3;

    return Current + Sign;
}

/** Pulling the stick back this far makes a turn sharp. */
enum { SharpTurnStick = 31 };

/** Last frames of the lean animations: upright, and crouched to either side. */
enum { StandingLeanFrames = 22, CrouchedPositiveLeanFrames = 12, CrouchedNegativeLeanFrames = 15 };

/** Smallest step in which the lean of the animation wears off. */
enum { LeanReturnStep = 1024 };





























































































































































































































































































































































































































































































































































/**
 * Selects and interpolates the regular and crouched lean animation frames,
 * including truck-squeak triggers at the animation limits. With no lean, a lean
 * animation goes back to rolling or to the crouch.
 */
void CBruce::CalcAnimLeanFrame()
{
    Sint32 MaxLeanAngle = GroundLeanLimit;
    if (mAY >= SharpTurnStick || mPad->Down.Pressed != 0) MaxLeanAngle = 2 * GroundLeanLimit;

    // Standing: lean into the turn.
    if (mAnimLeanAngle != 0 && mManIsCrouched == 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_IDLE:
        case SKATER_ANIM_TURN_LEFT:
        case SKATER_ANIM_TURN_RIGHT:
        case SKATER_ANIM_CROUCH:
        case SKATER_ANIM_CROUCH_TURN_LEFT:
        case SKATER_ANIM_CROUCH_TURN_RIGHT:
            Sint32 Frame;

            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_RIGHT) mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);

                    Debug_RunAnim2(SKATER_ANIM_TURN_RIGHT, mFrame, mFrame, __LINE__);
                }
                else
                {
                    Frame = StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_LEFT) mFrame = 0;
                    if (mFrame < Frame) mFrame++;

                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_TURN_LEFT, mFrame, mFrame, __LINE__);
                }
            }
            else
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_LEFT) mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);


                    Debug_RunAnim2(SKATER_ANIM_TURN_LEFT, mFrame, mFrame, __LINE__);
                }
                else
                {
                    Frame = StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_RIGHT) mFrame = 0;

                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_TURN_RIGHT, mFrame, mFrame, __LINE__);
                }
            }
        }
    }

    // Crouched: lean into the turn.
    if (mAnimLeanAngle != 0 && mManIsCrouched != 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_IDLE:
        case SKATER_ANIM_TURN_LEFT:
        case SKATER_ANIM_TURN_RIGHT:
        case SKATER_ANIM_CROUCH:
        case SKATER_ANIM_CROUCH_TURN_LEFT:
        case SKATER_ANIM_CROUCH_TURN_RIGHT:
            Sint32 Frame;





            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -CrouchedPositiveLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedPositiveLeanFrames) Frame = CrouchedPositiveLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_RIGHT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_RIGHT;
                        mFrame = Frame;
                    }
                    if (mAnim != SKATER_ANIM_CROUCH_TURN_RIGHT) mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_RIGHT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedPositiveLeanFrames) HandleTruckSqueakSound();
                }
                else
                {
                    Frame = CrouchedNegativeLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedNegativeLeanFrames) Frame = CrouchedNegativeLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_LEFT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_LEFT;
                        mFrame = Frame;
                    }
                    if (mAnim != SKATER_ANIM_CROUCH_TURN_LEFT) mFrame = 0;


                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_LEFT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedNegativeLeanFrames) HandleTruckSqueakSound();
                }
            }
            else
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -CrouchedNegativeLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedNegativeLeanFrames) Frame = CrouchedNegativeLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_LEFT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_LEFT;
                        mFrame = Frame;
                    }
                    if (mAnim != SKATER_ANIM_CROUCH_TURN_LEFT) mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);




                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_LEFT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedNegativeLeanFrames) HandleTruckSqueakSound();
                }
                else
                {
                    Frame = CrouchedPositiveLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedPositiveLeanFrames) Frame = CrouchedPositiveLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_RIGHT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_RIGHT;
                        mFrame = Frame;
                    }
                    if (mAnim != SKATER_ANIM_CROUCH_TURN_RIGHT) mFrame = 0;


                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_RIGHT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedPositiveLeanFrames) HandleTruckSqueakSound();
                }
            }
        }
    }



    // Upright again: back to rolling or to the crouch.
    if (mAnimLeanAngle == 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_TURN_LEFT:
        case SKATER_ANIM_TURN_RIGHT: Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__); break;




        case SKATER_ANIM_CROUCH_TURN_LEFT:
        case SKATER_ANIM_CROUCH_TURN_RIGHT: Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__); break;
        }
    }
}

/**
 * Update rotation and steering for this frame.  Advances script-driven timed
 * rotations about the board pivot and, in the air or on an invisible face,
 * queued 180-degree tap turns; while a tap turn is under way the lean is
 * cleared and nothing more is done.  Otherwise steers the lean angle from the
 * D-pad, stick and L1/R1 with separate on-ground and off-ground turn rates
 * (holding down on the ground turns sharply and scrubs speed).  Finally
 * refreshes the lean animation frame and, in the air, sets the pitch from
 * up/down while Square and Circle are not held.
 * L2 and R2 queue the tap turns.
 */
void CBruce::HandleSpin()
{
    enum { TAP_TURN_STEP = 150, AIR_PITCH_STEP = 20 };
    // Lean angles are kept in 20.12 fixed point until the turn is applied.
    enum { AirLeanLimit = 160 * ONE, AirLeanRate = 10 * ONE, FastAirLeanRate = 100 * ONE };
    Sint32 DeltaAngle;
    Sint32 MaxLeanAngle;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    Sint32 LeftPressed;
    Sint32 RightPressed;
    /* Advance the three timed rotation channels; the Y channel turns the
       skater about a point 70 units up, and TempTransform applies the X and Z
       totals. */
    if (mRotateCount[0] != 0 || mRotateCount[1] != 0 || mRotateCount[2] != 0)
    {
        Sint32 ActualRot[3];
        VECTOR zero;
        VECTOR v;
        VECTOR v2;
        VECTOR v3;
        for (Sint32 i = 0; i < 3; i++)
        {
            ActualRot[i] = 0;
            if (mRotateCount[i] != 0)
            {
                Sint32 Speed = (Abs(mRotateSpeed[i]) * TimeScale) >> TimeScaleShift;
                Sint32 Sign = 1;
                if (mRotateSpeed[i] < 0) Sign = -1;
                if (mRotateCount[i] >= Speed)
                {
                    mRotateCount[i] -= Speed;
                    ActualRot[i] = (mRotateSpeed[i] * TimeScale) >> TimeScaleShift;
                    mRotateTotal[i] += ActualRot[i];
                }
                else
                {
                    ActualRot[i] = Sign * mRotateCount[i];
                    mRotateCount[i] = 0;
                }
            }
        }
        zero.vx = zero.vy = zero.vz = 0;
        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);
        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);
        RotAngle.vx = 0;
        RotAngle.vz = 0;
        RotAngle.vy = ActualRot[1] & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);
        mPos.vx = mPos.vx + v2.vx - v3.vx;
        mPos.vy = mPos.vy + v2.vy - v3.vy;
        mPos.vz = mPos.vz + v2.vz - v3.vz;
    }
    /* Queued 180-degree tap turns while airborne or on an invisible face. */
    if (mPhysicsState == PHYSICS_IN_AIR || mPhysicsState == PHYSICS_ON_INVISIBLE)
    {
        // L2 and R2 ask for the turns. They trade places on a mirrored screen.
        if (mNoSpin == 0)
        {
            if (Cheat_FlipScreen)
            {
                Uint8 Triggered = mPad->LeftTwo.Triggered;
                mPad->LeftTwo.Triggered = mPad->RightTwo.Triggered;
                mPad->RightTwo.Triggered = Triggered;
            }
            if (mPad->LeftTwo.Triggered)
            {
                mPad->LeftTwo.Triggered = 0;
                if (mTapTurn > 0) mTapTurn = 0;
                mTapTurn--;
                mPerfectInhibit = 1;
            }
            if (mPad->RightTwo.Triggered)
            {
                mPad->RightTwo.Triggered = 0;
                if (mTapTurn < 0) mTapTurn = 0;
                mTapTurn++;
                mPerfectInhibit = 1;
            }
            if (Cheat_FlipScreen)
            {
                Uint8 Triggered = mPad->LeftTwo.Triggered;
                mPad->LeftTwo.Triggered = mPad->RightTwo.Triggered;
                mPad->RightTwo.Triggered = Triggered;
            }
        }
        if (mTapTurn > 0)
        {
            RotateHeadingAndVelocity((TimeScale * TAP_TURN_STEP) >> TimeScaleShift, 0, 0);
            mTallyAngles += (TimeScale * TAP_TURN_STEP) >> TimeScaleShift;
            if (mTallyAngles >= HalfTurn)
            {
                mTallyAngles -= HalfTurn;
                mTapTurn--;
                if (mNoSpinScore == 0)
                {
                    mNum180Spins++;
                    mPanelData.TrickMessageRefresh();
                }
            }
        }
        if (mTapTurn < 0)
        {
            RotateHeadingAndVelocity(-((TimeScale * TAP_TURN_STEP) >> TimeScaleShift), 0, 0);
            mTallyAngles -= (TimeScale * TAP_TURN_STEP) >> TimeScaleShift;
            if (mTallyAngles <= -HalfTurn)
            {
                mTallyAngles += HalfTurn;
                mTapTurn++;
                if (mNoSpinScore == 0)
                {
                    mNum180Spins++;
                    mPanelData.TrickMessageRefresh();
                }
            }
        }
    }
    else
    {
        mTapTurn = 0;
    }

    if (mTapTurn != 0)
    {
        mLeanAngle = 0;
        return;
    }

    mTurning = 0;

    if (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED)
    {
        if (mBoardTurning != 0)
        {
            if (mBoardTurning == 1)
                DeltaAngle = TimeScale * (15 * ONE / 2) >> TimeScaleShift;
            else
                DeltaAngle = TimeScale * (45 * ONE / 4) >> TimeScaleShift;
        }
        else
        {
            DeltaAngle = TimeScale * (15 * ONE / 4) >> TimeScaleShift;
        }

        MaxLeanAngle = GroundLeanLimit;
        LeftPressed = mPad->Left.Pressed;
        RightPressed = mPad->Right.Pressed;

        mFirstLeftRightPressed = 0;

        if (mAY >= SharpTurnStick || mPad->Down.Pressed != 0)
        {
            mDoingSharpTurn = 1;
            DeltaAngle *= 2;
            MaxLeanAngle *= 2;
            Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel)) >> FRACBITS;
            if (Speed > 0)
            {
                mAcc.vx -= mVel.vx / Speed;
                mAcc.vy -= mVel.vy / Speed;
                mAcc.vz -= mVel.vz / Speed;
            }
        }
        else
        {
            mDoingSharpTurn = 0;
        }
        if (LeftPressed == 0 && RightPressed == 0) mTruckSqueak = 0;
    }
    else
    {
        if (Cheat_JetPack)
        {
            LeftPressed = mPad->Left.Pressed;
            RightPressed = mPad->Right.Pressed;
        }
        else
        {
            LeftPressed = 0;
            if (mPad->Left.Pressed != 0 || mPad->LeftOne.Pressed != 0) LeftPressed = 1;
            RightPressed = 0;
            if (mPad->Right.Pressed != 0 || mPad->RightOne.Pressed != 0) RightPressed = 1;
        }
        // The first pad counts for both skaters, a mistake of the original.
        if (Pad[0].LeftOne.Pressed != 0 || Pad[0].RightOne.Pressed != 0)
            DeltaAngle = TimeScale * FastAirLeanRate >> TimeScaleShift;
        else
            DeltaAngle = TimeScale * AirLeanRate >> TimeScaleShift;

        MaxLeanAngle = AirLeanLimit;
        // A direction turns him only when it is held for 8 sixtieths of a second.
        if (LeftPressed != 0 || RightPressed != 0)
        {
            if (mFirstLeftRightPressed > 0 && XFrames - mFirstLeftRightPressed < 8)
            {
                LeftPressed = 0;
                RightPressed = 0;
            }
        }
        else
        {
            mFirstLeftRightPressed = XFrames;
        }

        if (!Cheat_JetPack)
        {
            LeftPressed |= mPad->LeftOne.Pressed;
            RightPressed |= mPad->RightOne.Pressed;
        }
        else
        {
            mNoSpin = 0;
        }
        if (mNoSpin != 0)
        {
            RightPressed = 0;
            LeftPressed = 0;
        }
        if (LeftPressed == 0 && RightPressed == 0 && Abs(mAX) < 20) mLeanAngle = 0;
        mDoingSharpTurn = 0;
    }

    if (Abs(mAX) > 25 && LeftPressed == 0 && RightPressed == 0)
    {
        Sint32 TargetAngle = (mAX * MaxLeanAngle) / 128;
        if (TargetAngle < -MaxLeanAngle) TargetAngle = -MaxLeanAngle;
        if (TargetAngle > MaxLeanAngle) TargetAngle = MaxLeanAngle;

        if (mLeanAngle < TargetAngle)
        {
            mTurning = 1;
            Sint32 Diff = DeltaAngle + (DeltaAngle * ((TargetAngle - mLeanAngle) >> FRACBITS)) / ((MaxLeanAngle >> FRACBITS) / 2);

            mLeanAngle += Diff;
            if (mLeanAngle > TargetAngle) mLeanAngle = TargetAngle;
            mAnimLeanAngle += DeltaAngle;
            if (mAnimLeanAngle > TargetAngle) mAnimLeanAngle = TargetAngle;
        }

        if (mLeanAngle > TargetAngle)
        {
            mTurning = 1;
            Sint32 Diff = DeltaAngle + (DeltaAngle * ((mLeanAngle - TargetAngle) >> FRACBITS)) / ((MaxLeanAngle >> FRACBITS) / 2);

            mLeanAngle -= Diff;
            if (mLeanAngle < TargetAngle) mLeanAngle = TargetAngle;
            mAnimLeanAngle -= DeltaAngle;
            if (mAnimLeanAngle < TargetAngle) mAnimLeanAngle = TargetAngle;
        }
    }
    else if (LeftPressed != 0)
    {
        mTurning = 1;
        mLeanAngle -= DeltaAngle;
        if (mLeanAngle < -MaxLeanAngle) mLeanAngle = -MaxLeanAngle;
        if (mAnimLeanAngle - DeltaAngle >= -MaxLeanAngle) mAnimLeanAngle -= DeltaAngle;
    }
    else if (RightPressed != 0)
    {
        mTurning = 1;
        mLeanAngle += DeltaAngle;
        if (mLeanAngle > MaxLeanAngle) mLeanAngle = MaxLeanAngle;
        if (mAnimLeanAngle + DeltaAngle <= MaxLeanAngle) mAnimLeanAngle += DeltaAngle;
    }
    else
    {
        if (mDoingSharpTurn != 0)
            mLeanAngle -= mLeanAngle >> 1;
        else
            mLeanAngle -= mLeanAngle >> 2;
        if ((mLeanAngle + ONE / 2) >> FRACBITS == 0) mLeanAngle = 0;

        Sint32 LeanBack = mAnimLeanAngle >> 4;
        if (LeanBack < 0 && LeanBack > -LeanReturnStep) LeanBack = -LeanReturnStep;

        if (LeanBack > 0 && LeanBack < LeanReturnStep) LeanBack = LeanReturnStep;
        mAnimLeanAngle -= LeanBack;
        if ((mAnimLeanAngle + ONE / 2) >> FRACBITS == 0) mAnimLeanAngle = 0;
    }

    mAnimLeanAngle = mLeanAngle;
    CalcAnimLeanFrame();

    /* While airborne, pitch the board with up/down or the stick unless Square or Circle is held. */
    mPitchAngle = 0;
    if (mPhysicsState == PHYSICS_IN_AIR)
    {
        if (mPad->Square.Pressed == 0 && mPad->Circle.Pressed == 0)
        {
            if (mPad->Up.Pressed != 0 || mAY < -ANALOGTRICKZONE) mPitchAngle = -((TimeScale * AIR_PITCH_STEP) >> TimeScaleShift);
            if (mPad->Down.Pressed != 0 || mAY > ANALOGTRICKZONE) mPitchAngle = (TimeScale * AIR_PITCH_STEP) >> TimeScaleShift;
            // Up and down follow the view when he comes toward the camera.
            if (!Cheat_JetPack)
            {
                CVector FromCamera = mPos - mpCamera->mPos;
                if (Mips_CVecDotProd(&mFront, &FromCamera) > 0) mPitchAngle = -mPitchAngle;
            }
        }
    }
}

/**
 * Stands the skater upright along his heading on a rail: with world up as the
 * reference, rebuilds the right axis as the normalized cross product of front
 * and up, then the up axis from right and front, and the rotation matrix.
 */
void CBruce::AlignHeadingOnRail()
{
    mUp.Set(0, -ONE, 0);

    gte_ldopv1(&mFront);
    gte_ldopv2(&mUp);
    gte_op12();
    gte_stlvnl(&mRight);

    M3dUtils_NormaliseVector(&mRight);
    gte_ldopv1(&mRight);
    gte_ldopv2(&mFront);
    gte_op12();
    gte_stlvnl(&mUp);

    RotMatrixFromFRUVectors();
}

/**
 * Throw a burst of nine grind sparks off the skater while he grinds a sparking
 * rail.  The spark trajectory is aimed along his heading; nothing is spawned
 * once 50 or more bits are active.
 */
void CBruce::CreateRailSparks()
{
    if (BitCount < MaxBitsForEffects)
    {
        SetAnglesFromHeading();
        Bit_SetSparkTrajectory(mAngles);
        CSVector cone(GrindSparkPitchCone, GrindSparkYawCone, 0);
        Bit_SetSparkTrajectoryCone(cone);
        UseCacheForBits = 0;
        CVector SparkPos;
        SparkPos.vx = SparkPos.vz = 0;
        SparkPos.vy = RAIL_OFFSET;
        for (Sint32 i = 0; i < GrindSparkCount; ++i)
        {
            new CGrindSpark(this, SparkPos, GrindSparkSpeed, GrindSparkGravity, GrindSparkLife);
        }
        UseCacheForBits = 1;
    }
}

/**
 * Award grind points as the skater travels along a rail. Each time he has moved
 * more than 30 units since the last award, the script-set grind tweak value is
 * added to the held trick and the award position is reset.
 */
void CBruce::TweakRailScore()
{
    CVector RailMove = mPos - mGrindPos;
    if (RailMove.Length() > GrindScoreDistance)
    {
        Trick_HoldTrick(mGrindTweak);

        mGrindPos = mPos;
    }
}

/**
 * Play the grind-off sound that matches the current rail type and whether it
 * was sparking.
 */
void CBruce::HandleGrindOffSound()
{
    switch (mRailType)
    {
    case 0:
        if (mRailSparks != 0)
            SFX_PlayX(SND_OLLIE, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_OLLIE, NormalSoundVolume, 0);
        break;
    case 1:
        if (mRailSparks != 0)
            SFX_PlayX(SND_GRINDOFF_METAL, NormalSoundVolume, 0);
        else
            SFX_PlayX(SFX_UNKNOWN, NormalSoundVolume, 0);
        break;
    case 2:
        if (mRailSparks != 0)
            SFX_PlayX(SND_GRINDOFF_WOOD, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_GRINDOFF_WOOD, NormalSoundVolume, 0);
        break;
    case 3: SFX_PlayX(SND_GRINDOFF_COPING, NormalSoundVolume, 0); break;
    }
}
























































































/**
 * Drop the skater off the rail he is grinding and put him in the air.  Starts
 * the timers that stop him re-sticking straight away, clears the rail and spin
 * state, plays the grind-off sound, then starts the queued off-rail trick or,
 * if none is queued, the default airborne animation.
 */
void CBruce::LeaveRail()
{
    StateTransition(PHYSICS_IN_AIR, __LINE__);
    mDontStickTimer = NoRailFrames;

    mSameRailTimer = NoSameRailFrames;
    mOnRail = 0;
    mStickToRail = 0;

    mManIsJumping = 1;
    mDoingATrick = 0;
    mNum180Spins = 0;
    mTallyAngles = 0;

    HandleGrindOffSound();
    mpJumpTrick = 0;
    if (mpOffTrick != 0)
    {
        TriggerTrick(mpOffTrick);

        mpOffTrick = 0;
    }
    else
    {
        Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
        mDoingAScript = 0;
    }
}

/**
 * Short movements still sweep 30 units, or 100 during a bail. Speed is
 * in 20.12 units. Use at least half a unit when dividing by it.
 */
enum { ProbeReach = 30, BailProbeReach = 100, MinProbeSpeed = ONE / 2, ProbeDistance = ProbeReach * ONE, BailProbeDistance = BailProbeReach * ONE };

/** Lengthen a movement from its start to the reach of the probe. */

#define PHYSICS_PROBE_END(origin, delta, speed, inBail) ((origin) + (delta) * ((inBail) ? BailProbeReach : ProbeReach) / (speed) * ONE)

/** Speed that a standing skater gets on a rail, the speed up to which he is pushed, and the push. */
enum { GrindStartSpeed = 1000, GrindPushLimit = 60000, GrindSlopePush = 2000 };

/** Height above and below the rail at which a ledge is looked for, and what blocks a grind: how far
    ahead of the skater and how high it is looked for. */
enum { LedgeProbeHeight = 40 * ONE, GrindProbeReach = 120, GrindProbeHeight = 50 * ONE, ParkGrindProbeHeight = 100 * ONE };



























































































































































/**
 * Advance the skater along the rail he is grinding. Each pass round the loop
 * rebuilds the current segment's unit direction, re-projects velocity and
 * acceleration onto it and works out where along the segment the requested
 * movement lands. Running off either end walks to the neighboring node when
 * the joint is close enough to parallel. A sharper bend ends the grind, and so
 * do more than five nodes in one frame. A nonzero remainder starts another pass,
 * which projects the velocity onto the new segment to determine the next speed.
 *
 * Once the position has settled the grind direction, the balance meter and the
 * rail-lean rotation are updated. Losing balance toward the ground beside a
 * ledge puts him back on it; otherwise he bails. The segment just traveled is
 * probed for geometry that should knock the skater off.
 */
void CBruce::DoOnRailPhysics()
{
    CVector SegStart;
    CVector SegEnd;
    CVector SegDir;
    CVector Gravity;
    Sint32 Speed;
    Sint32 LastSpeed;
    Sint32 RemainingSpeed;
    Sint32 NextSegment;
    Sint32 Length;
    Sint32 t;
    Sint32 MajorAxis;

    Sint32 FirstTimeThroughLoop = 1;
    mManualLean = 0;
    mLastRailTime = XFrames;
    Vibrate(2, SmallMotor, 1);
    Sint32 ChangedSegment = 0;
    if (mRailSparks != 0) CreateRailSparks();

    mAcc.Set(0, 0, 0);

    Gravity.vx = 0;
    Gravity.vy = RAIL_GRAVITY;
    Gravity.vz = 0;
    if (Career_GetCheat(CHEAT_SIM)) Gravity.vy = Gravity.vy * SimGravity / 100;
    if (Career_GetCheat(CHEAT_MOON_PHYSICS)) Gravity.vy /= 2;
    if (Cheat_DoubleMoon) Gravity.vy /= 4;

    TweakRailScore();

    // Follow the rail itself, not the point the skater rides at.
    mPos.vy += RAIL_OFFSET;
    Sint32 Passes = 0;
    do
    {
        if (++Passes > 5)
        {
            LeaveRail();
            break;
        }

        TrickObRailNode(mCurrentRailSegment);
        NextSegment = Rail_NextNode(mCurrentRailSegment);
        Trig_GetPosition(SegStart, mCurrentRailSegment);
        Trig_GetPosition(SegEnd, NextSegment);

        SegDir = SegEnd - SegStart;
        M3dUtils_NormaliseVector(&SegDir);

        MajorAxis = 0;
        if (Abs(SegDir.vy) > Abs(SegDir.vx))
        {
            MajorAxis = 1;
            if (Abs(SegDir.vy) < Abs(SegDir.vz)) MajorAxis = 2;
        }
        else if (Abs(SegDir.vx) < Abs(SegDir.vz))
        {
            MajorAxis = 2;
        }

        Speed = Mips_CVecDotProd(&SegDir, &mVel);

        if (FirstTimeThroughLoop)
        {
            FirstTimeThroughLoop = 0;
            mAcc += Gravity;

            if (Speed == 0) Speed = GrindStartSpeed;

            /* A slow grind is pushed along: toward the lower end of a sloped
               segment, or by a quarter more speed on a level one. */
            if (Abs(Speed) < GrindPushLimit)
            {
                if (SegDir.vy != 0)
                {
                    if (SegDir.vy < 0)
                        Speed -= GrindSlopePush;
                    else
                        Speed += GrindSlopePush;
                }
                else
                {
                    Speed = (Speed * 5) / 4;
                }
            }
        }

        /* Keep only the component of the motion that runs along the rail. */
        Sint32 AccMagnitude = Mips_CVecDotProd(&SegDir, &mAcc);
        mAcc.vx = Mips_FixMul(SegDir.vx, AccMagnitude);
        mAcc.vy = Mips_FixMul(SegDir.vy, AccMagnitude);
        mAcc.vz = Mips_FixMul(SegDir.vz, AccMagnitude);
        mVel.vx = Mips_FixMul(SegDir.vx, Speed);
        mVel.vy = Mips_FixMul(SegDir.vy, Speed);
        mVel.vz = Mips_FixMul(SegDir.vz, Speed);

        switch (MajorAxis)
        {
        case 0:
            Length = ((SegEnd.vx - SegStart.vx) / SegDir.vx) * ONE;
            t = ((mPos.vx - SegStart.vx) / SegDir.vx) * ONE;
            break;
        case 1:
            Length = ((SegEnd.vy - SegStart.vy) / SegDir.vy) * ONE;
            t = ((mPos.vy - SegStart.vy) / SegDir.vy) * ONE;
            break;
        case 2:
        default:
            Length = ((SegEnd.vz - SegStart.vz) / SegDir.vz) * ONE;
            t = ((mPos.vz - SegStart.vz) / SegDir.vz) * ONE;
            break;
        }

        LastSpeed = Speed;
        t += Speed;

        if (t >= 0 && t <= Length)
        {
            CVector Old = mPos; // Nothing uses this.
            mPos += ((mVel * TimeScale) >> TimeScaleShift) + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);
            RemainingSpeed = 0;
        }
        else if (t < 0)
        {
            /* Off the near end: step back a node if the joint is shallow. */
            Uint16 PreviousSegment = Rail_PrevNodeQuick(mCurrentRailSegment, mCurrentRailStart);
            if (PreviousSegment == 0)
            {
                LeaveRail();
                RemainingSpeed = 0;
            }
            else
            {
                CVector SegStart2;
                CVector SegEnd2;
                CVector SegDir2;
                Trig_GetPosition(SegStart2, PreviousSegment);
                Trig_GetPosition(SegEnd2, mCurrentRailSegment);

                SegDir2 = SegEnd2 - SegStart2;
                M3dUtils_NormaliseVector(&SegDir2);

                // Only the bend seen from above counts.
                CVector Flat = SegDir;
                CVector Flat2 = SegDir2;
                Flat.vy = 0;
                Flat2.vy = 0;
                M3dUtils_NormaliseVector(&Flat);
                M3dUtils_NormaliseVector(&Flat2);
                if (Mips_CVecDotProd(&Flat, &Flat2) < RAIL_CORNER_COSINE)
                {
                    LeaveRail();
                    RemainingSpeed = 0;
                }
                else
                {
                    mCurrentRailSegment = PreviousSegment;
                    ChangedSegment = 1;
                    mRailType = Rail_Type(mCurrentRailSegment);
                    RemainingSpeed = t;
                    mPos = SegStart;
                }
            }
        }
        else
        {
            /* Off the far end: step forward a node if the joint is shallow. */
            Sint32 NextSegment2 = Rail_NextNode(NextSegment);
            if (NextSegment2 == 0)
            {
                LeaveRail();
                RemainingSpeed = 0;
            }
            else
            {
                CVector SegStart2;
                CVector SegEnd2;
                CVector SegDir2;
                Trig_GetPosition(SegStart2, NextSegment);
                Trig_GetPosition(SegEnd2, NextSegment2);

                SegDir2 = SegEnd2 - SegStart2;
                M3dUtils_NormaliseVector(&SegDir2);

                // Only the bend seen from above counts.
                CVector Flat = SegDir;
                CVector Flat2 = SegDir2;
                Flat.vy = 0;
                Flat2.vy = 0;
                M3dUtils_NormaliseVector(&Flat);
                M3dUtils_NormaliseVector(&Flat2);
                if (Mips_CVecDotProd(&Flat, &Flat2) < RAIL_CORNER_COSINE)
                {
                    LeaveRail();
                    RemainingSpeed = 0;
                }
                else
                {
                    mCurrentRailSegment = NextSegment;
                    ChangedSegment = 1;
                    mRailType = Rail_Type(mCurrentRailSegment);
                    RemainingSpeed = t - Length;
                    mPos = SegEnd;
                }
            }
        }
    } while (RemainingSpeed != 0);
    mPos.vy -= RAIL_OFFSET;

    /* The grind direction always opposes the signed travel along the rail. */
    if (LastSpeed >= 0)
        mRailDir = -SegDir;
    else
        mRailDir = SegDir;

    // Keep him facing the way he does now, turning the animation instead.
    CVector Front = mRailDir * mRailFlip;
    if (Mips_CVecDotProd(&Front, &mFront) < 0 && mGrindStartPos != mOldPos)
    {
        mRailFlip = -mRailFlip;
        mFlipAfter = !mFlipAfter;
        mRotateAfter = !mRotateAfter;
    }
    mFront = mRailDir * mRailFlip;
    AlignHeadingOnRail();

    /* Apply the drift from the current lean, then the change in direction.
       Both contributions grow with time on the rail. */
    mGrindLean +=
        (mGrindLean / ((GetStat(STATS_RAILBALANCE) * 21 + 4000) / 100) * ((mGrindTime >> FRACBITS) + 60) / ((GetStat(STATS_RAILBALANCE) + 350) / 5) * TimeScale) >> TimeScaleShift;
    mGrindLean += (mGrindLeanDir * ((mGrindTime >> FRACBITS) + 60) / ((GetStat(STATS_RAILBALANCE) + 350) / 5) * TimeScale) >> TimeScaleShift;

    mGrindLeanDir += (Rnd(Abs(mGrindLeanDir)) - Abs(mGrindLeanDir) / 2) / 10;

    if (Career_GetCheat(CHEAT_PERFECT_BALANCE)) mGrindLean = 0;

    if (mPad->Left.Pressed == 0 && mAX >= -ANALOGTRICKZONE && mPad->Right.Pressed == 0 && mAX <= ANALOGTRICKZONE)
    {
        mGrindReleasedLR = 1;
    }
    if ((mPad->Left.Pressed != 0 || mAX < -ANALOGTRICKZONE) && mGrindReleasedLR != 0)
    {
        Sint32 Step = TimeScale * BalanceStep;
        mGrindLeanDir -= (mRailFlip * Step) >> TimeScaleShift;
    }
    else if ((mPad->Right.Pressed != 0 || mAX > ANALOGTRICKZONE) && mGrindReleasedLR != 0)
    {
        Sint32 Step = TimeScale * BalanceStep;
        mGrindLeanDir += (mRailFlip * Step) >> TimeScaleShift;
    }
    else if (Abs(mGrindLeanDir) < (GetStat(STATS_RAILBALANCE) * -10 + 2000) / 100)
    {
        /*
         * Pick a random lean direction centered on zero; its range narrows as
         * the effective balance increases.
         */
        mGrindLeanDir = Rnd((GetStat(STATS_RAILBALANCE) * -33 + 8000) / 100) - (GetStat(STATS_RAILBALANCE) * -33 + 8000) / 200;
    }

    MATRIX Rail_RotMatrix;
    SVECTOR RotAngle;
    if (Abs(mGrindLean) > BalanceLimit)
    {
        Sint32 Bailing = 1; // Nothing clears it.
        if (mRail_LedgeType != RAIL_LEDGE_NONE)
        {
            Uint16 LedgeEndNode = Rail_NextNode(mCurrentRailSegment);
            CVector LedgeStart;
            CVector LedgeEnd;
            Trig_GetPosition(LedgeStart, mCurrentRailSegment);
            Trig_GetPosition(LedgeEnd, LedgeEndNode);
            CVector LedgeDir;
            LedgeDir = LedgeEnd - LedgeStart;
            M3dUtils_NormaliseVector(&LedgeDir);

            // Falling to the side of the ledge puts him back on top of it.
            if ((mGrindLean ^ Mips_CVecDotProd(&LedgeDir, &mVel) ^ (mRail_LedgeType - RAIL_LEDGE_RIGHT)) < 0)
            {
                SLineInfo line_info;
                line_info.StartCoords.Set(mPos.vx, mPos.vy, mPos.vz);
                line_info.EndCoords.Set(mPos.vx, mPos.vy, mPos.vz);
                CVector Across;
                Across = mRight * 20 * (mGrindLean < 0 ? 1 : -1);
                Across.vy = 0;
                line_info.StartCoords.vx += Across.vx;
                line_info.StartCoords.vy += Across.vy;
                line_info.StartCoords.vz += Across.vz;
                line_info.EndCoords.vx -= Across.vx;
                line_info.EndCoords.vy -= Across.vy;
                line_info.EndCoords.vz -= Across.vz;
                line_info.StartCoords.vy -= LedgeProbeHeight;
                line_info.EndCoords.vy -= LedgeProbeHeight;

                Sint32 OldBul = BulletCollisionCheck;
                BulletCollisionCheck = 0;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItem(&line_info, 1);
                if (line_info.pItem != 0)
                {
                    line_info.StartCoords.vy += 2 * LedgeProbeHeight;
                    line_info.EndCoords.vy += 2 * LedgeProbeHeight;
                    M3dColij_InitLineInfo(&line_info);
                    M3dZone_LineToItem(&line_info, 1);

                    Sint32 Turn = mGrindLean < 0 ? -EighthTurn : EighthTurn;

                    MATRIX TurnMatrix;
                    SVECTOR TurnAngle;
                    TurnAngle.vx = TurnAngle.vz = 0;

                    TurnAngle.vy = Turn & AngleMask;
                    RotMatrixYXZ(&TurnAngle, &TurnMatrix);
                    MulMatrix(&mRotationMatrix, &TurnMatrix);
                    FRUVectorsFromRotMatrix();

                    mSameNormal = 0;
                    COPYVEC(mNormal, line_info.Normal);
                    COPYVEC(mOldNormal, line_info.Normal);
                    OrientToNormal();

                    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
                    mVel.vx = -Mips_FixMul(mFront.vx, Speed);
                    mVel.vy = -Mips_FixMul(mFront.vy, Speed);
                    mVel.vz = -Mips_FixMul(mFront.vz, Speed);

                    COPYVEC(mPos, line_info.Position);
                    mPos += mUp * GROUND_OFFSET;
                    mpOffTrick = 0;
                    LeaveRail();
                    StateTransition(PHYSICS_ON_GROUND, __LINE__);
                    return;
                }
                BulletCollisionCheck = OldBul;
            }
        }
        if (Bailing)
        {
            Bail(mRailBailNumber, DO_LIMIT);
            mRailBailNumber = DefaultBailScript;
            mRailBails++;
        }
    }
    RotAngle.vx = RotAngle.vy = 0;

    RotAngle.vz = (mGrindLean / 10) & AngleMask;
    RotMatrixYXZ(&RotAngle, &Rail_RotMatrix);
    MulMatrix(&mRotationMatrix, &Rail_RotMatrix);
    FRUVectorsFromRotMatrix();
    /* Probe the segment just traveled for geometry that blocks the grind. */
    if (mOnRail != 0 && (mGrindTime >> FRACBITS) >= 3 && !ChangedSegment)
    {
        SLineInfo line_info;
        line_info.StartCoords.Set(mOldPos.vx, mOldPos.vy, mOldPos.vz);
        line_info.EndCoords.Set(mPos.vx, mPos.vy, mPos.vz);
        CVector Ahead = -mRailDir * GrindProbeReach;
        line_info.EndCoords.vx += Ahead.vx;
        line_info.EndCoords.vy += Ahead.vy;
        line_info.EndCoords.vz += Ahead.vz;
        if (mPos - mOldPos != ZeroVector)
        {
            if (GEditedPark)
            {
                line_info.StartCoords.vy -= ParkGrindProbeHeight;
                line_info.EndCoords.vy -= ParkGrindProbeHeight;
            }
            else
            {
                line_info.StartCoords.vy -= GrindProbeHeight;
                line_info.EndCoords.vy -= GrindProbeHeight;
            }

            Sint32 OldBul = BulletCollisionCheck;
            BulletCollisionCheck = 1;
            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);
            BulletCollisionCheck = OldBul;

            if (line_info.pItem != 0)
            {
                mPos = mOldPos;
                mWallrideTime = XFrames;
                LeaveRail();
            }
        }
    }
}







































































/**
 * Switch the skater to airborne physics when he rolls off the ground. From an
 * invisible face this is only a state change; otherwise a take-off is started,
 * the spin tally and powerslide are cleared and, unless bailing, the trick queued
 * for leaving a manual or the crouched or standing airborne animation begins.
 */
void CBruce::SkateOffGround()
{
    if (mPhysicsState == PHYSICS_ON_INVISIBLE)
    {
        StateTransition(PHYSICS_IN_AIR, __LINE__);
        return;
    }



    StateTransition(PHYSICS_IN_AIR, __LINE__);

    Trick_TakeOff();
    mTallyAngles = 0;
    mNum180Spins = 0;
    mDoingATrick = 0;
    mManIsJumping = 1;
    mCess = 0;










    if (!mInBail)
    {
        if (mpOffTrick && mManual)
        {
            TriggerTrick(mpOffTrick);
            mpOffTrick = 0;
        }
        else
        {
            mDoingAScript = 0;
            if (mManIsCrouched != 0)
                Debug_RunAnim(SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE, __LINE__);
            else
                Debug_RunAnim(SKATER_ANIM_IDLE_TO_IN_AIR_IDLE, __LINE__);
        }
    }
    mManual = 0;
}

/** Riding into a wall faster and straighter than this turns him away from it. */
enum { WallBounceSpeed = 6, WallBounceDot = 2896, WallBounceTurn = 200 };

/** Turn when he is boxed in between two pieces of a park, and the frames that a wall is remembered for that. */
enum { BoxedInTurn = 2200, WallHitFrames = 2 };

/** Height at which walls are looked for, and how far a wall can lean from standing square to the skater. */
enum { SideProbeHeight = 30, SideWallDot = ONE / 4, FrontWallDot = ONE / 2 };


















/**
 * Probe sideways from the skater for a wall and push him clear of it.  On a
 * wall hit he returns to last frame's position and can be bounced off it (a
 * fast, square-on hit outside a trick also ends any manual and plays a recoil
 * animation with a grunt), then is moved out along the wall normal if that
 * path is clear.
 *
 * @param Side  1 or -1: which side of the skater to probe along his right vector.
 * @param SideCol  Probe distance, also used to push the skater out from the wall.
 * @param BounceOff  Whether a collision reflects the skater away from the wall.
 * @return 1 when a wall was hit and the skater was pushed clear of it; otherwise 0.
 */
Sint32 CBruce::CheckSide(Sint32 Side, Sint32 SideCol, Sint32 BounceOff)
{
    SLineInfo line_info;

    line_info.StartCoords.vx = mPos.vx + mUp.vx * SideProbeHeight;
    line_info.EndCoords.vx = line_info.StartCoords.vx + Side * mRight.vx * SideCol;
    line_info.StartCoords.vy = mPos.vy + mUp.vy * SideProbeHeight;
    line_info.EndCoords.vy = line_info.StartCoords.vy + Side * mRight.vy * SideCol;
    line_info.StartCoords.vz = mPos.vz + mUp.vz * SideProbeHeight;
    line_info.EndCoords.vz = line_info.StartCoords.vz + Side * mRight.vz * SideCol;

    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);

    if (line_info.pItem != 0)
    {
        CVector WallFloorNormal;
        COPYVEC(WallFloorNormal, line_info.Normal);
        Sint32 UpDot = Mips_CVecDotProd(&WallFloorNormal, &mUp);
        if (UpDot > -SideWallDot && UpDot < SideWallDot)
        {
            mPos = mOldPos;

            CVector OldVel = mVel;
            Sint32 TurnAway = 0;

            if (BounceOff != 0)
            {
                if (mAnim != SKATER_ANIM_FLAIL_HIT_BACK && OldVel.Length() > WallBounceSpeed && mInBail == 0 && mDoingWhatTrick == 0)
                {
                    CVector WallFloorNormal;
                    COPYVEC(WallFloorNormal, line_info.Normal);
                    if (Mips_CVecDotProd(&WallFloorNormal, &mFront) > WallBounceDot)
                    {
                        EndManual();
                        CancelLastTrick();
                        Debug_RunAnim(SKATER_ANIM_FLAIL_HIT_BACK, __LINE__);
                        TurnAway = WallBounceTurn;
                        SFX_Grunt(this);
                    }
                }
                ReflectHeadingVelocityInPlane(line_info.Normal, TurnAway);
            }

            line_info.StartCoords.vx = mPos.vx;
            line_info.StartCoords.vy = mPos.vy;
            line_info.StartCoords.vz = mPos.vz;
            line_info.EndCoords.vx = line_info.StartCoords.vx + line_info.Normal.vx * SideCol;
            line_info.EndCoords.vy = line_info.StartCoords.vy + line_info.Normal.vy * SideCol;
            line_info.EndCoords.vz = line_info.StartCoords.vz + line_info.Normal.vz * SideCol;
            line_info.StartCoords.vx += line_info.Normal.vx;
            line_info.StartCoords.vy += line_info.Normal.vy;
            line_info.StartCoords.vz += line_info.Normal.vz;
            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);
            GetFaceFlags(&line_info);
            if (line_info.pItem == 0)
            {
                mMoveEvenIfLaterCollision = 1;
                COPYVEC(mPos, line_info.EndCoords);
                return 1;
            }
            if (GEditedPark)
            {
                // Boxed in between two pieces: back to where he last had room.
                mPos = mSafePos;
                RotateHeadingAndVelocity(BoxedInTurn, 1, 0);
            }
        }
    }
    return 0;
}

/** Speed from which the vibration on rough ground gets no weaker. */
enum { MaxFeedbackSpeed = 64 };

/**
 * Terrain feedback while skating.  On terrain types 3, 5 and 6, moving faster
 * than 16 units throws six terrain-colored sparks off the skater (while fewer
 * than 50 bits are live and memory allows) and vibrates the pad with a
 * strength set by the terrain that falls as speed rises.
 */
void CBruce::DoTerrainEffects()
{
    enum { TerrainFeedbackSpeed = 16 * ONE };
    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    if ((mTerrain == GrassTerrain || mTerrain == WaterTerrain || mTerrain == DirtTerrain) && BitCount < MaxBitsForEffects)
    {
        SetAnglesFromHeading();
        Bit_SetSparkTrajectory(mAngles);
        CSVector cone(EighthTurn, FullTurn, 0);
        Bit_SetSparkTrajectoryCone(cone);
        Bit_SetSparkSize(1);
        if (Speed <= TerrainFeedbackSpeed) return;

        switch (mTerrain)
        {
        case GrassTerrain: Bit_SetSparkRGB(2, 160, 32); break;
        case WaterTerrain: Bit_SetSparkRGB(160, 160, 160); break;
        case DirtTerrain: Bit_SetSparkRGB(128, 64, 32); break;
        }
        Bit_SetSparkFadeRGB(0, 0, 0);

        UseCacheForBits = 0;
        for (Sint32 i = 0; i < 6; i++)
        {
            if (Mem_GetFree(BIGHEAP) > MinMemoryForEffects)
            {
                CSpark *pSpark = new CSpark(mPos, 20, Speed >> 16, 20);
                pSpark->mVel += mVel;
            }
        }
        UseCacheForBits = 1;
    }

    if (Speed > TerrainFeedbackSpeed)
    {
        Speed >>= FRACBITS;
        if (Speed > MaxFeedbackSpeed) Speed = MaxFeedbackSpeed;
        switch (mTerrain)
        {
        case 0:
        case 1:
        case 2:
        case 4: return;
        case GrassTerrain: Vibrate(8, LargeMotor, 9600 / Speed); break;
        case WaterTerrain: Vibrate(8, LargeMotor, 4480 / Speed); break;
        case DirtTerrain: Vibrate(8, LargeMotor, 16320 / Speed); break;
        default: return;
        }
    }
}

/** Kinds of manual in mManual: leaning back on the tail and forward on the nose. */
enum { ManualOnTail = 1, ManualOnNose = 2 };





















































/**
 * Run the balance meter while the skater holds a manual.  Each frame scores
 * the held trick and lets the lean drift further off center, faster for low
 * balance stats and long manuals; up and down push it back and a random wobble
 * is added otherwise.  Past the limit a manual leaning positive or a nose
 * manual leaning negative bails, and any other overbalance just ends the
 * manual, with the trick queued for leaving it if there is one.
 */
void CBruce::DoManualPhysics()
{
    if (mManual == 0)
    {
        return;
    }

    /* The extra starting lean given to a manual begun soon after the last one
       wears off by a step in each frame. */
    if (mManualCheese != 0)
    {
        mManualCheese -= MANUAL_CHEESE_STEP;
        if (mManualCheese < 0)
        {
            mManualCheese = 0;
        }
    }

    Trick_HoldTrick(mGrindTweak);

    mManualTime += FrameTime;

    /* Both drift and steering use the updated timer plus 30 frames.
       The on-rail calculation uses the grind timer plus 60 frames. */
    mManualLean += (mManualLean / ((GetStat(STATS_MANUALS) * 33 + 2800) / 100) * ((mManualTime >> FRACBITS) + 30) / ((GetStat(STATS_MANUALS) * 60 + 2000) / 100) * TimeScale) >>
                   TimeScaleShift;
    mManualLean += (mManualLeanDir * ((mManualTime >> FRACBITS) + 30) / ((GetStat(STATS_MANUALS) * 60 + 2000) / 100) * TimeScale) >> TimeScaleShift;
    if (Career_GetCheat(CHEAT_PERFECT_BALANCE)) mManualLean = 0;

    if (mPad->Up.Pressed == 0)
    {
        if (mAY >= -ANALOGTRICKZONE && mPad->Down.Pressed == 0 && mAY <= ANALOGTRICKZONE)
        {
            mManualReleasedLR = 1;
        }
    }

    if ((mPad->Up.Pressed != 0 || mAY < -ANALOGTRICKZONE) && mManualReleasedLR != 0)
    {
        mManualLeanDir -= (TimeScale * BalanceStep) >> TimeScaleShift;
    }
    else if ((mPad->Down.Pressed != 0 || mAY > ANALOGTRICKZONE) && mManualReleasedLR != 0)
    {
        mManualLeanDir += (TimeScale * BalanceStep) >> TimeScaleShift;
    }
    else if (Abs(mManualLeanDir) < (GetStat(STATS_MANUALS) * -10 + 2000) / 100)
    {
        mManualLeanDir = Rnd((GetStat(STATS_MANUALS) * -33 + 8000) / 100) - (GetStat(STATS_MANUALS) * -33 + 8000) / 200;
    }
    else
    {
        mManualLeanDir += Rnd(4) - 2;
    }

    if (Abs(mManualLean) > BalanceLimit)
    {
        if (mManual == ManualOnTail && mManualLean > 0)
        {
            mManualLean = 0;
            if (mBailNumber)
                Bail(mBailNumber, DO_LIMIT);
            else
                Bail(ManualBailScript, DO_LIMIT);
        }
        else if (mManual == ManualOnNose && mManualLean < 0)
        {
            mManualLean = 0;
            if (mBailNumber)
                Bail(mBailNumber, DO_LIMIT);
            else
                Bail(DefaultBailScript, DO_LIMIT);
        }
        else
        {
            mManualLean = 0;
            EndManual();
            if (mpOffTrick)
            {
                TriggerTrick(mpOffTrick);
                mpOffTrick = 0;
            }
            else
            {
                Debug_RunAnim(SKATER_ANIM_LAND, __LINE__);
            }
        }
    }
}

/**
 * Moves the skater to a position if a line probe from where he stands reaches
 * it unblocked.  Otherwise it tries moving in Y and Z, X and Y, X and Z, then
 * X, Z and Y alone, taking the first unblocked move, and leaves him where he is
 * if every probe is blocked.  Right after a push from a wall nothing is probed.
 *
 * @param x  World X to move to.
 * @param y  World Y to move to.
 * @param z  World Z to move to.
 */
void CBruce::MoveOriginTo(Sint32 x, Sint32 y, Sint32 z)
{
    if (mMoveEvenIfLaterCollision)
    {
        mPos.vx = x;
        mPos.vy = y;
        mPos.vz = z;
        return;
    }

    SLineInfo line_info;
    Sint32 OldBul = BulletCollisionCheck;
    BulletCollisionCheck = 1;

    // First the whole move.
    line_info.StartCoords.vx = mPos.vx;
    line_info.StartCoords.vy = mPos.vy;
    line_info.StartCoords.vz = mPos.vz;
    line_info.EndCoords.vx = x;
    line_info.EndCoords.vy = y;
    line_info.EndCoords.vz = z;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    if (line_info.pItem != 0)
    {
        // Then without X.
        line_info.EndCoords.vx = mPos.vx;
        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        if (line_info.pItem != 0)
        {
            // Without Z.
            line_info.EndCoords.vx = x;
            line_info.EndCoords.vz = mPos.vz;
            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);
            if (line_info.pItem != 0)
            {
                // Without Y.
                line_info.EndCoords.vz = z;
                line_info.EndCoords.vy = mPos.vy;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItem(&line_info, 1);
                if (line_info.pItem != 0)
                {
                    // X alone.
                    line_info.EndCoords.vx = x;
                    line_info.EndCoords.vy = mPos.vy;
                    line_info.EndCoords.vz = mPos.vz;
                    M3dColij_InitLineInfo(&line_info);
                    M3dZone_LineToItem(&line_info, 1);
                    if (line_info.pItem != 0)
                    {
                        // Z alone.
                        line_info.EndCoords.vx = mPos.vx;
                        line_info.EndCoords.vy = mPos.vy;
                        line_info.EndCoords.vz = z;
                        M3dColij_InitLineInfo(&line_info);
                        M3dZone_LineToItem(&line_info, 1);
                        if (line_info.pItem != 0)
                        {
                            // Y alone.
                            line_info.EndCoords.vx = mPos.vx;
                            line_info.EndCoords.vy = y;
                            line_info.EndCoords.vz = mPos.vz;
                            M3dColij_InitLineInfo(&line_info);
                            M3dZone_LineToItem(&line_info, 1);
                            if (line_info.pItem != 0)
                            {
                                // Every way is blocked: stay.
                                line_info.EndCoords.vy = mPos.vy;
                            }
                        }
                    }
                }
            }
        }
    }

    BulletCollisionCheck = OldBul;
    mPos.vx = line_info.EndCoords.vx;
    mPos.vy = line_info.EndCoords.vy;
    mPos.vz = line_info.EndCoords.vz;
}

/**
 * Play the truck squeak when a lean animation reaches its full lean.  It plays
 * once per lean (the latch is cleared when left and right are released) and
 * not at all while the skater is almost stationary.
 */
void CBruce::HandleTruckSqueakSound()
{
    Sint32 stopped = 0;
    if ((mVel.vx >> FRACBITS) >= -1 && (mVel.vx >> FRACBITS) <= 1 && (mVel.vz >> FRACBITS) <= 1 && (mVel.vz >> FRACBITS) >= -1) stopped = 1;

    if (mTruckSqueak || stopped) return;
    SFX_PlayX(SND_TRUCKSQUEAK, NormalSoundVolume, 0);
    mTruckSqueak = 1;
}

/**
 * Called when the skater flies off a transition, from the ground or in the air. Only the
 * room for its variables is left. What they were is a best guess.
 */
void CBruce::LeaveTransition()
{
    SLineInfo line_info;
    CVector Start;
    CVector End;
    CVector Normal;
    CVector Across;
    CVector Down;
}

/**
 * Forget the trick the skater is performing and the ones he has queued. An
 * unfinished trick is not awarded and the panel drops its points as if he bailed.
 */
void CBruce::CancelLastTrick()
{
    mDoingAScript = 0;
    mpRailTrickQueued = 0;
    mTricksQueued = 0;
    mpManualTrickQueued = 0;
    if (mDoingATrick && !mCanStartNextTrick)
    {
        mDoingATrick = 0;
        mTrickAwarded = 0;
        mDoingWhatTrick = 0;
        if (mPanelData.mTQStack)
        {
            mPanelData.Bail();
            mPanelData.mTQStack = 0;
        }
    }
}

/**
 * Turn the skater by his lean and count the spin. In the air a good spin stat makes
 * the turn faster, and each half turn already made makes it slower. After a take-off
 * he is turned to the fall line while he does not steer. Steering uses that time up,
 * and a flip, a tap turn or a trick that forbids spinning ends it.
 */
void CBruce::Handle_AutoTurn()
{
    Sint32 InAir = mPhysicsState == PHYSICS_ON_INVISIBLE || (mPhysicsState == PHYSICS_IN_AIR && mFramePhysicsState != PHYSICS_ON_GROUND);

    if (mFlipNum || mTapTurn || mNoSpin) mAutoTurn = 0;

    Sint32 Turn = mLeanAngle >> FRACBITS;
    if (InAir)
    {
        Sint32 Stat = GetStat(STATS_SPIN);
        Sint32 Spins;
        if (mPanelData.mTQStack)
            Spins = mPanelData.TQ_SpinMultiplier(mPanelData.mTQStack - 1);
        else
            Spins = mNum180Spins;
        Sint32 Percent = 100 - Spins * 9;
        Turn = Turn * (Stat * 25 + 7500) / 10000 * Percent / 100;
    }

    mFallLineAdjustment = 0;
    if (mAutoTurn)
    {
        if (Turn == 0)
        {
            AlignToFallLine(GroundFallLinePull);
        }
        else if (mPad->Square.Pressed || mPad->Circle.Pressed)
        {
            mAutoTurn--;
        }
        else
        {
            mAutoTurn -= AutoTurnStep;
            if (mAutoTurn < 0) mAutoTurn = 0;
        }
        Turn += mFallLineAdjustment;
    }
    else
    {
        mAutoTurn = 0;
    }

    RotateHeadingAndVelocity((Turn * TimeScale) >> TimeScaleShift, !InAir, 0);
    if (!mManual) mTallyAngles += (Turn * TimeScale) >> TimeScaleShift;

    if (mTallyAngles >= HalfTurn)
    {
        mTallyAngles -= HalfTurn;
        if (mNoSpinScore == 0)
        {
            mNum180Spins++;
            mPanelData.TrickMessageRefresh();
        }
    }
    if (mTallyAngles <= -HalfTurn)
    {
        mTallyAngles += HalfTurn;
        if (mNoSpinScore == 0)
        {
            mNum180Spins++;
            mPanelData.TrickMessageRefresh();
        }
    }
}

/** Up counts as held, and lets him leave an invisible face, from this many sixtieths of a second on. */
enum { JustUpFrames = 5 };









































































































































/**
 * Move the skater over the ground or an invisible face: bounce him off walls, put him
 * on the surface or let him off it, and set the gravity along it and the drag.
 */
void CBruce::DoOnGroundPhysics()
{
    Sint32 NewMag;
    CVector vMovement;
    CVector InplaneGravity;
    Sint32 Speed;
    Sint32 dot;
    SLineInfo line_info;
    Sint32 OnInvisible = mPhysicsState == PHYSICS_ON_INVISIBLE;
    Sint32 AutoKickEnabled;
    CVector Gravity;

    mFlipBackwardsFlag = 0;
    if (mWallHitTimer) mWallHitTimer--;

    if (XFrames - mLandedTime > 20 && GState != 1) MaybeManual(15, 1);

    mLastGroundPos = mPos;

    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];

    Gravity.vx = 0;
    Gravity.vy = GROUND_GRAVITY;
    Gravity.vz = 0;
    if (Career_GetCheat(CHEAT_SIM)) Gravity.vy = Gravity.vy * SimGravity / 100;
    if (Career_GetCheat(CHEAT_MOON_PHYSICS)) Gravity.vy /= 2;
    if (Cheat_DoubleMoon) Gravity.vy /= 4;

    if (mPhysicsState == PHYSICS_ON_GROUND)
    {
        mFlipAngle = 0;
        mTotalAirSnap = 0;
    }

    DoTerrainEffects();

    CVector Old = mPos; // Nothing uses this.

    mPos += ((mVel * TimeScale) >> TimeScaleShift) + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    Platform_HandleBounce(this);

    if (!OnInvisible && mInBail == 0 && FlipToVelocity() != 0 && mPhysicsState == PHYSICS_ON_GROUND && XFrames - mLandedTime > 5 && mManual != 0)
    {
        EndManual();
        mDoingAScript = 0;
        Trick_Land();
        Debug_RunAnim(SKATER_ANIM_LAND, __LINE__);
    }

    Handle_AutoTurn();

    line_info.StartCoords.Set(mOldPos.vx, mOldPos.vy, mOldPos.vz);
    line_info.EndCoords.Set(mPos.vx, mPos.vy, mPos.vz);
    vMovement = mPos - mOldPos;
    if (vMovement != ZeroVector)
    {
        Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));

        if (Speed < (mInBail ? BailProbeDistance : ProbeDistance))
        {
            if (Speed < MinProbeSpeed) Speed = MinProbeSpeed;

            line_info.EndCoords.vx = PHYSICS_PROBE_END(mOldPos.vx, vMovement.vx, Speed, mInBail);
            line_info.EndCoords.vy = PHYSICS_PROBE_END(mOldPos.vy, vMovement.vy, Speed, mInBail);
            line_info.EndCoords.vz = PHYSICS_PROBE_END(mOldPos.vz, vMovement.vz, Speed, mInBail);
        }

        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);

        if (line_info.pItem != 0 && Face_Skateable == 0 && Face_WallRide == 0 && Face_Air == 0)
        {
            mPos = mOldPos;






































            Sint32 TurnAway = 0;
            if (mAnim != SKATER_ANIM_FLAIL_HIT_BACK && mInBail == 0 && mDoingWhatTrick == 0)
            {
                CVector WallFloorNormal;
                COPYVEC(WallFloorNormal, line_info.Normal);
                if (Mips_CVecDotProd(&WallFloorNormal, &mFront) > WallBounceDot)
                {
                    EndManual();
                    CancelLastTrick();
                    Debug_RunAnim(SKATER_ANIM_FLAIL_HIT_BACK, __LINE__);
                    TurnAway = WallBounceTurn;
                    SFX_Grunt(this);
                }
            }
            mPerfectInhibit = 1;
            ReflectHeadingVelocityInPlane(line_info.Normal, TurnAway);
            // Hitting walls in quick succession means he is stuck in a corner.
            if (mWallHitTimer)
            {
                if (GEditedPark) RotateHeadingAndVelocity(BoxedInTurn, 1, 0);
            }
            else
            {
                mWallHitTimer = WallHitFrames;
            }
        }
        else if (line_info.pItem != 0 && (Face_Air == 0 || Face_Visible != 0))
        {
            CVector WallFloorNormal;
            COPYVEC(WallFloorNormal, line_info.Normal);
            CVector LastNormal;
            COPYVEC(LastNormal, mNormal);
            Sint32 UpDot = Mips_CVecDotProd(&WallFloorNormal, &LastNormal);

            if (UpDot > -FrontWallDot && UpDot < FrontWallDot)
            {
                if (-line_info.Normal.vy > Abs(line_info.Normal.vx) && -line_info.Normal.vy > Abs(line_info.Normal.vz))
                {
                    MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET, line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                                 line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);

                    mSameNormal = 0;
                    COPYVEC(mNormal, line_info.Normal);

                    OrientToNormal();

                    if (mPhysicsState == PHYSICS_ON_INVISIBLE)
                    {
                        COPYVEC(mNormal, line_info.Normal);
                        COPYVEC(mOldNormal, line_info.Normal);
                        mSameNormal = SettledNormalFrames;

                        ProjectCVectorToPlane(&mFront, line_info.Normal);
                        M3dUtils_NormaliseVector(&mFront);
                        COPYVEC(mUp, line_info.Normal);

                        gte_ldopv1(&mFront);






























                        gte_ldopv2(&mUp);
                        gte_op12();
                        gte_stlvnl(&mRight);
                        RotMatrixFromFRUVectors();
                    }
                    StateTransition(PHYSICS_ON_GROUND, __LINE__);
                }
                else
                {
                    mPos = mOldPos;
                    CVector OldVel = mVel;
                    Sint32 TurnAway = 0;












                    if (mAnim != SKATER_ANIM_FLAIL_HIT_BACK && OldVel.Length() > WallBounceSpeed && mInBail == 0 && mDoingWhatTrick == 0)
                    {
                        CVector WallFloorNormal;
                        COPYVEC(WallFloorNormal, line_info.Normal);
                        if (Mips_CVecDotProd(&WallFloorNormal, &mFront) > WallBounceDot)
                        {
                            EndManual();
                            CancelLastTrick();
                            Debug_RunAnim(SKATER_ANIM_FLAIL_HIT_BACK, __LINE__);
                            SFX_Grunt(this);
                            TurnAway = WallBounceTurn;
                        }
                    }
                    ReflectHeadingVelocityInPlane(line_info.Normal, TurnAway);
                    if (mWallHitTimer)
                    {
                        if (GEditedPark) RotateHeadingAndVelocity(BoxedInTurn, 1, 0);
                    }
                    else
                    {
                        mWallHitTimer = WallHitFrames;
                    }
                }
            }
            else if (line_info.Distance <= (Speed >> FRACBITS))
            {
                MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET, line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                             line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);
                if (line_info.Normal.vx == mNormal.vx && line_info.Normal.vy == mNormal.vy && line_info.Normal.vz == mNormal.vz)
                    mSameNormal++;
                else
                {
                    mSameNormal = 0;
                    COPYVEC(mNormal, line_info.Normal);
                }
                OrientToNormal();
            }
        }
    }
    NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
    if (NewMag > SKATER_SPEED_LIMIT(this, BaseSpeedPoints))
        mTooFast = 1;
    else
        mTooFast = 0;
    FRUVectorsFromRotMatrix();
    line_info.StartCoords.vx = mPos.vx + mUp.vx * SurfaceProbeHeight;
    line_info.StartCoords.vy = mPos.vy + mUp.vy * SurfaceProbeHeight;
    line_info.StartCoords.vz = mPos.vz + mUp.vz * SurfaceProbeHeight;
    line_info.EndCoords.vx = line_info.StartCoords.vx - mUp.vx * GroundProbeDepth;
    line_info.EndCoords.vy = line_info.StartCoords.vy - mUp.vy * GroundProbeDepth;
    line_info.EndCoords.vz = line_info.StartCoords.vz - mUp.vz * GroundProbeDepth;
    // The invisible faces are left out, unless he climbs with his nose up.
    if (mPhysicsState == PHYSICS_ON_GROUND && (mVel.vy > 0 || mFront.vy <= 0)) BulletCollisionCheck = 1;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);
    BulletCollisionCheck = 0;
    if (line_info.pItem != 0) mTerrain = Face_Terrain;
    if (line_info.pItem != 0 && Face_Skateable == 0 && Face_WallRide == 0 && Face_Air == 0)
    {
        SkateOffGround();
    }
    else if (line_info.pItem != 0)
    {
        Sint32 d = line_info.Distance;
        Sint32 CheckDist;
        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
        {
            mWasAir = AirReach;
            CheckDist = InvisibleContactDistance;
        }
        else
            CheckDist = mWasAir + SurfaceContactDistance;
        if (CheckDist < d && mPad->Up.Pressed != 0)
        {
            CVector TmpCV;
            COPYVEC(TmpCV, line_info.Normal);
            CVector LastNormal;
            COPYVEC(LastNormal, mNormal);
            dot = Mips_CVecDotProd(&LastNormal, &TmpCV);
            if (dot > 0 && dot < SharpEdgeDot) CheckDist *= 2;
        }

        if (CheckDist >= d)
        {
            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;

            CVector Orig = mPos;
            MoveOriginTo(line_info.Position.vx + mUp.vx * GROUND_OFFSET, line_info.Position.vy + mUp.vy * GROUND_OFFSET, line_info.Position.vz + mUp.vz * GROUND_OFFSET);

            CVector Move = Orig - mPos;
            if (Mips_CVecDotProd(&Move, &Move) < ONE)
            {
                mPos = Orig;
            }

            if (Face_Air != 0)
            {
                if (mPhysicsState != PHYSICS_ON_INVISIBLE)
                {
                    if (mJustUp != 0 && XFrames - mJustUp >= JustUpFrames && Face_Visible == 0 && mInBail == 0)
                    {
                        SVECTOR Push = line_info.Normal;
                        mVel.vx -= Mips_FixMul(Push.vx, NewMag / 4);
                        mVel.vz -= Mips_FixMul(Push.vz, NewMag / 4);
                        mVel.vy /= 2;

                        if (mPhysicsState == PHYSICS_ON_GROUND)
                        {
                            mNum180Spins = 0;
                            mTallyAngles = 0;
                        }
















































































































                        StateTransition(PHYSICS_IN_AIR, __LINE__);
                        Trick_TakeOff();
                        mIsOnTaggedPoly = 0;
                        Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);

                        mManIsJumping = 1;
                        LeaveTransition();
                    }
                    else
                    {
                        if (mManIsJumping == 0 && mInBail == 0)
                        {
                            Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
                            mManIsJumping = 1;
                        }






                        mDoingAScript = 0;
                        mDoingATrick = 0;
                        Trick_TakeOff();
                        mTallyAngles = 0;
                        mNum180Spins = 0;
                        StateTransition(PHYSICS_ON_INVISIBLE, __LINE__);
                    }
                }
                else
                {
                    CVector NewNormal;

                    COPYVEC(NewNormal, line_info.Normal);
                    CVector VelNormal = mVel;
                    M3dUtils_NormaliseVector(&NewNormal);
                    M3dUtils_NormaliseVector(&VelNormal);







                    // Utils_ArcCos(0) stops one step short of a quarter turn.
                    // Sliding parallel to a face should add no air snap.
                    Sint32 Angle = Utils_ArcCos(Mips_CVecDotProd(&VelNormal, &NewNormal)) - (QuarterTurn - 1);
                    if (Abs(Angle) > 2 && (Angle < 0 ? -1 : 1) != (mTotalAirSnap < 0 ? -1 : 1))
                        mTotalAirSnap = Angle;
                    else
                        mTotalAirSnap += Angle;
                    if (mTotalAirSnap < -QuarterTurn)
                    {
                        StateTransition(PHYSICS_IN_AIR, __LINE__);
                    }
                }
            }
            else if (Face_Skateable != 0)
            {
                Sint32 UpDot;
                if (mPhysicsState == PHYSICS_ON_GROUND)
                {
                    CVector TmpCV;

                    COPYVEC(TmpCV, line_info.Normal);
                    CVector LastNormal;

                    COPYVEC(LastNormal, mNormal);
                    UpDot = Mips_CVecDotProd(&LastNormal, &TmpCV);




























                    dot = Mips_CVecDotProd(&mFront, &TmpCV);
                    if (dot < 0 && mVel.vy <= 0 && UpDot > 0 && UpDot < SkateOffDot)
                    {
                        SkateOffGround();
                    }
                }
                else if (mPhysicsState != PHYSICS_STOPPED)
                {
                    HandleBailPerpendicular(line_info.Normal);
                    StateTransition(PHYSICS_ON_GROUND, __LINE__);
                    mLandedTime = XFrames;
                    mpManualTrickQueued = 0;
                    for (Sint32 i = 0; i < MAX_EVENT; i++)
                        mEventQueue[i].Button = 0;
                }
                else
                {
                    mVel.vx = 0;
                    mVel.vy = 0;
                    mVel.vz = 0;
                }
                if (!OnInvisible)
                {
                    if (!mManual) mTrickItems = 0;
                    AddTrickItem(line_info.pItem);
                }
            }
            else
            {
                SkateOffGround();
            }
            if (mPhysicsState != PHYSICS_IN_AIR)
            {
                if (line_info.Normal.vx == mNormal.vx && line_info.Normal.vy == mNormal.vy && line_info.Normal.vz == mNormal.vz)
                    mSameNormal++;
                else
                {
                    mSameNormal = 0;
                    COPYVEC(mNormal, line_info.Normal);
                }
                OrientToNormal();
            }
        }
        else
        {
            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;
            SkateOffGround();
        }
    }
    else
    {
        SkateOffGround();
    }
    if (mPhysicsState != PHYSICS_IN_AIR && line_info.pItem != 0)
    {
        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
            InplaneGravity = mAirGravity;
        else
            InplaneGravity.Set(0, GROUND_GRAVITY, 0);
        ProjectCVectorToPlane(&InplaneGravity, line_info.Normal);
        mAcc += InplaneGravity;
        if (mPhysicsState != PHYSICS_ON_INVISIBLE) mLastFallLine = InplaneGravity;
        mLastPolyNormal = line_info.Normal;
        CVectorRotateToPlane(&mVel, &line_info.Normal, &mVel);
    }
    else
    {
        mAcc += Gravity;
    }
    if (mPhysicsState != PHYSICS_ON_GROUND || mInBail != 0) return;
    CVector SideVelocity;
    dot = Mips_CVecDotProd(&mVel, &mRight);
    SideVelocity.vx = Mips_FixMul(dot, mRight.vx);
    SideVelocity.vy = Mips_FixMul(dot, mRight.vy);
    SideVelocity.vz = Mips_FixMul(dot, mRight.vz);
    mVel -= SideVelocity;

    CVector ForwardsVelocity;
    dot = Mips_CVecDotProd(&mVel, &mFront);
    ForwardsVelocity.vx = Mips_FixMul(dot, mFront.vx);
    ForwardsVelocity.vy = Mips_FixMul(dot, mFront.vy);
    ForwardsVelocity.vz = Mips_FixMul(dot, mFront.vz);

    if (mTooFast == 0)
    {
        if (AutoKickEnabled != 0)
        {
            mAcc.vx -= Mips_FixMul(RollingDrag, ForwardsVelocity.vx);
            mAcc.vy -= Mips_FixMul(RollingDrag, ForwardsVelocity.vy);
            mAcc.vz -= Mips_FixMul(RollingDrag, ForwardsVelocity.vz);
        }
    }
    else
    {
        mAcc.vx -= Mips_FixMul(TooFastDrag, ForwardsVelocity.vx);
        mAcc.vy -= Mips_FixMul(TooFastDrag, ForwardsVelocity.vy);
        mAcc.vz -= Mips_FixMul(TooFastDrag, ForwardsVelocity.vz);
    }

    if (mTerrain == GrassTerrain)
    {
        mAcc.vx -= Mips_FixMul(GrassDrag, ForwardsVelocity.vx);
        mAcc.vy -= Mips_FixMul(GrassDrag, ForwardsVelocity.vy);
        mAcc.vz -= Mips_FixMul(GrassDrag, ForwardsVelocity.vz);
    }
    if (mTerrain == WaterTerrain)
    {
        mAcc.vx -= Mips_FixMul(WaterDrag, ForwardsVelocity.vx);
        mAcc.vy -= Mips_FixMul(WaterDrag, ForwardsVelocity.vy);
        mAcc.vz -= Mips_FixMul(WaterDrag, ForwardsVelocity.vz);
    }
    if (mTerrain == DirtTerrain)
    {
        mAcc.vx -= Mips_FixMul(DirtDrag, ForwardsVelocity.vx);
        mAcc.vy -= Mips_FixMul(DirtDrag, ForwardsVelocity.vy);
        mAcc.vz -= Mips_FixMul(DirtDrag, ForwardsVelocity.vz);
    }
    if (mManual != 0)
    {
        mAcc.vx -= Mips_FixMul(mManualFriction, ForwardsVelocity.vx);
        mAcc.vy -= Mips_FixMul(mManualFriction, ForwardsVelocity.vy);
        mAcc.vz -= Mips_FixMul(mManualFriction, ForwardsVelocity.vz);
    }
}

/**
 * An arc cosine that was never written. Nothing calls it.
 *
 * @param a  The cosine. Not used.
 * @return Always 0.
 */
Sint32 arccos(Sint32 a)
{
    return 0;
}

/** Dot of his up axis with the surface's normal, and with straight up, below which a skater who falls
    fast bails, that fall, and the first dot below which the fall does not matter. */
enum { LeanBailDot = 2000, FastFallSpeed = 150000, RightAngleDot = 200 };

/**
 * Bail when the skater's up axis leans too far from the supplied surface
 * normal and he is not standing upright. Unless he falls fast, only a lean of
 * about a right angle counts. Then pitch him onto the surface (his
 * front becomes his old down and his up his old front) and give him a small
 * horizontal velocity against the new front.  Not checked while bailing or on
 * an invisible face.
 *
 * @param Normal     Surface normal used for the lean test.
 */
void CBruce::HandleLeaningBail(SVECTOR Normal)
{
    CVector TmpCV;
    if (mInBail == 0 && mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        COPYVEC(TmpCV, Normal);

        Sint32 UpDot = Mips_CVecDotProd(&mUp, &TmpCV);
        if (UpDot < LeanBailDot && mUp.vy > -LeanBailDot && (mVel.vy > FastFallSpeed || UpDot < RightAngleDot))
        {
            Bail(LeanBailScript, DO_LIMIT);

            CVector Temp = mFront;
            mFront = -mUp;
            mUp = Temp;

            RotMatrixFromFRUVectors();

            mVel = -mFront * 10;
            mVel.vy = 0;
        }
    }
}





















































































































































































/**
 * React to the skater hitting a face flagged as air.  If he can stick to
 * invisible faces he enters PHYSICS_ON_INVISIBLE, unless the face is not
 * visible and up has been held for JustUpFrames.  Otherwise he goes
 * airborne, holding up takes a quarter of his speed off his horizontal
 * velocity along the face normal, and a take-off with the default airborne
 * animation starts unless he is already jumping and doing a trick.
 *
 * @param line_info  Collision query containing the face normal.
 */
void CBruce::HitAirPoly(SLineInfo &line_info)
{
    Sint32 NewMag;

    if (mStickToInvisible != 0 && (mJustUp == 0 || (XFrames - mJustUp) < JustUpFrames || Face_Visible != 0))
    {
        StateTransition(PHYSICS_ON_INVISIBLE, __LINE__);
    }



    else
    {
        StateTransition(PHYSICS_IN_AIR, __LINE__);

        if (mPad->Up.Pressed != 0 || mAY < -ANALOGTRICKZONE)
        {
            NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
            SVECTOR Push = line_info.Normal;
            mVel.vx -= Mips_FixMul(Push.vx, NewMag / 4);
            mVel.vz -= Mips_FixMul(Push.vz, NewMag / 4);
            LeaveTransition();
        }








        mIsOnTaggedPoly = 0;
        if (mManIsJumping == 0 || mDoingATrick == 0)
        {
            Trick_TakeOff();
            Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
            mManIsJumping = 1;
        }
    }
}

/**
 * Start the manual the skater has queued, if any: run its trick script, which
 * sets the kind of manual, and seed the balance lean from the balance stat, the
 * time already spent in manuals and the lean left over from the last one.
 * Ignored while bailing, powersliding, already in a manual or on an invisible face.
 *
 * @param Time  Maximum age, in sixtieths of a second, of the button presses that count. Not used:
 *              the time in the trick table limits them.
 * @param FromGround  Nonzero when starting from the ground, which also clears
 *                    the spin tally.
 */
void CBruce::MaybeManual(Sint32 Time, Sint32 FromGround)
{
    if (mInBail != 0 || mAnim == SKATER_ANIM_CESS_SLIDE || mManual != 0 || mPhysicsState == PHYSICS_ON_INVISIBLE) return;

    if (mpManualTrickQueued)
    {
        if (FromGround != 0)
        {
            mNum180Spins = 0;
            mTallyAngles = 0;
        }
        mManualFromGround = FromGround;
        mManualFriction = ManualDrag;
        TriggerTrick(mpManualTrickQueued);
        UpdateScript();
        mpManualTrickQueued = 0;
        mTricksQueued = 0;
    }

    if (mManual == 0) return;

    mManualPos = mPos;
    mManualReleasedLR = 0;

    // Keep any stronger lean in the requested direction before damping.
    if (mManual == ManualOnTail)
    {
        if (mManualLeanDir < GetStat(STATS_MANUALS) * 3000 / 10000) mManualLeanDir = GetStat(STATS_MANUALS) * 3000 / 10000;
    }
    else if (mManualLeanDir > -(GetStat(STATS_MANUALS) * 3000 / 10000))
    {
        mManualLeanDir = -(GetStat(STATS_MANUALS) * 3000 / 10000);
    }

    mManualLeanDir = mManualLeanDir * ((GetStat(STATS_MANUALS) * -50 + 10000) / 100) / 100 * ((mManualTime >> FRACBITS) + 60) / ((GetStat(STATS_MANUALS) * 60 + 2000) / 100);

    mManualLean += mManualCheese * (mManualLean < 0 ? -1 : 1);
    mManualLean = Abs(mManualLean) * (mManualLeanDir < 0 ? -1 : 1);
}

/** How upright the skater has to be to be set straight, and otherwise the step toward it. */
enum { NearlyUpright = 3596, UprightDrift = 500 };

/**
 * Bring the skater a step closer to upright, keeping his front as near as it can.
 */
void CBruce::DriftUpright()
{
    if (mUp.vy < -NearlyUpright)
    {
        mUp.vx = 0;
        mUp.vy = -ONE;
        mUp.vz = 0;
    }
    else
    {
        mUp.vy -= UprightDrift;
    }
    M3dUtils_NormaliseVector(&mUp);
    gte_ldopv1(&mFront);
    gte_ldopv2(&mUp);
    gte_op12();
    gte_stlvnl(&mRight);
    M3dUtils_NormaliseVector(&mRight);
    gte_ldopv1(&mUp);
    gte_ldopv2(&mRight);
    gte_op12();
    gte_stlvnl(&mFront);
    RotMatrixFromFRUVectors();
}

/** Thrust of the jetpack in percent of his gravity: upward, and to each side. */
enum { JetPackLift = 180, JetPackThrust = 150 };























































































































































































/**
 * Move the airborne skater one frame, with the jet pack cheat's thrust
 * from the pad if it is on, turn him by the pitch and lean angles, then check
 * the line he moved along. With Triangle a wall starts a wall ride, or a bail if a
 * trick is not finished, the wall leans over him or he meets it too squarely. A
 * skateable or air face is a landing, or a grind when he can stick to a rail there.
 * Anything else turns him off the surface. In the first half second of a jump that
 * sticks to invisible faces, a second short line below the board catches air faces
 * that the first one missed.
 */
void CBruce::DoInAirPhysics()
{
    enum {
        WALLRIDE_RELEASE_WINDOW = 20,
        WALLRIDE_DELAY = 40,
        WALLRIDE_APPROACH_LIMIT = 3547,
        MANUAL_DOUBLE_TAP_TIME = 40,
        DEFLECTION_ANGLE = FullTurn / 16,
        DEFLECTION_SPEED = 2 * ONE,
        STICK_TO_FRAMES = 30
    };
    CVector vMovement;
    Sint32 Speed;
    Sint32 TurnAngle;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    SLineInfo line_info;

    if (Cheat_JetPack)
    {
        CVector Thrust;
        DriftUpright();
        if (mPad->X.Pressed)
        {
            COPYVEC(Thrust, mUp);
            Thrust *= mAirGravity.vy * JetPackLift / 100;
            Thrust >>= FRACBITS;
            mAcc += Thrust;
        }
        // Triangle makes him hover.
        if (mPad->Triangle.Pressed && mPad->Triangle.PressedTime > 2)
        {
            mAcc.vy = 0;
            mVel.vy = 0;
        }
        if (mPad->Up.Pressed)
        {
            COPYVEC(Thrust, mFront);
            Thrust *= mAirGravity.vy * JetPackThrust / 100;
            Thrust >>= FRACBITS;
            mAcc -= Thrust;
        }
        if (mPad->Down.Pressed)
        {
            COPYVEC(Thrust, mFront);
            Thrust *= mAirGravity.vy * JetPackThrust / 100;
            Thrust >>= FRACBITS;
            mAcc += Thrust;
        }
        if (mPad->LeftOne.Pressed)
        {
            COPYVEC(Thrust, mRight);
            Thrust *= mAirGravity.vy * JetPackThrust / 100;
            Thrust >>= FRACBITS;
            mAcc += Thrust;
        }
        if (mPad->RightOne.Pressed)
        {
            COPYVEC(Thrust, mRight);
            Thrust *= mAirGravity.vy * JetPackThrust / 100;
            Thrust >>= FRACBITS;
            mAcc -= Thrust;
        }

        CVector SideVelocity;
        Sint32 dot = Mips_CVecDotProd(&mVel, &mRight);
        SideVelocity.vx = Mips_FixMul(dot, mRight.vx);
        SideVelocity.vy = Mips_FixMul(dot, mRight.vy);
        SideVelocity.vz = Mips_FixMul(dot, mRight.vz);
        mVel -= SideVelocity / 32;
    }

    if (mDriftUpright && mFramePhysicsState == PHYSICS_ON_GROUND) DriftUpright();

    CVector Old = mPos; // Nothing uses this.

    mPos += ((mVel * TimeScale) >> TimeScaleShift) + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    Platform_HandleBounce(this);

    if (mPitchAngle != 0)
    {
        VECTOR zero;
        VECTOR v;
        VECTOR v2;
        VECTOR v3;
        MATRIX OldMatrix = mRotationMatrix;

        zero.vx = zero.vy = zero.vz = 0;

        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);

        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vy = RotAngle.vz = 0;

        RotAngle.vx = mPitchAngle & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);

        // Never pitch him farther than a right angle from upright.
        if (mRotationMatrix.m[1][1] > 0)
            mRotationMatrix = OldMatrix;
        else
        {
            mPos.vx = mPos.vx + v2.vx - v3.vx;
            mPos.vy = mPos.vy + v2.vy - v3.vy;
            mPos.vz = mPos.vz + v2.vz - v3.vz;
        }
    }

    // The speed is not looked at after this.
    vMovement = mPos - mOldPos;
    Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));

    if (Speed > SKATER_SPEED_LIMIT(this, BaseSpeedPoints)) Speed = SKATER_SPEED_LIMIT(this, BaseSpeedPoints);

    if (mFramePhysicsState != PHYSICS_ON_GROUND)
    {
        Handle_AutoTurn();
    }
    else
    {
        TurnAngle = mLeanAngle >> FRACBITS;
        Sint32 Stat = GetStat(STATS_SPIN);
        Sint32 Spins;
        if (mPanelData.mTQStack)
            Spins = mPanelData.TQ_SpinMultiplier(mPanelData.mTQStack - 1);
        else
            Spins = mNum180Spins;
        Sint32 Percent = 100 - Spins * 9;
        TurnAngle = TurnAngle * (Stat * 25 + 7500) / 10000 * Percent / 100;

        if (TurnAngle != 0)
        {
            RotAngle.vz = 0;
            RotAngle.vx = 0;
            if (Career_GetCheat(CHEAT_SLOW_NIC))
                RotAngle.vy = TurnAngle & AngleMask;
            else
                RotAngle.vy = ((TurnAngle * TimeScale) >> TimeScaleShift) & AngleMask;
            RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
            MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);

            if (Career_GetCheat(CHEAT_SLOW_NIC))
                mTallyAngles += TurnAngle;
            else
                mTallyAngles += (TurnAngle * TimeScale) >> TimeScaleShift;

            if (mTallyAngles >= HalfTurn)
            {
                mTallyAngles -= HalfTurn;
                if (mNoSpinScore == 0)
                {
                    mNum180Spins++;
                    mPanelData.TrickMessageRefresh();
                }
            }
            if (mTallyAngles <= -HalfTurn)
            {
                mTallyAngles += HalfTurn;
                if (mNoSpinScore == 0)
                {
                    mNum180Spins++;
                    mPanelData.TrickMessageRefresh();
                }
            }
        }
    }

    if (mPhysicsState != PHYSICS_ON_INVISIBLE && mFramePhysicsState == PHYSICS_ON_GROUND) UprightSideways();

    COPYVEC(line_info.StartCoords, mOldPos);
    COPYVEC(line_info.EndCoords, mPos);
    vMovement = mPos - mOldPos;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);

    if (line_info.pItem != 0 && Face_Air != 0 && Face_Visible == 0 && mPhysicsState != PHYSICS_IN_AIR_STICK_TO)
    {
        BulletCollisionCheck = 1;
        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);
        BulletCollisionCheck = 0;
    }

    if (line_info.pItem != 0)
    {
        if ((Face_Skateable == 0 || (Face_Air != 0 && Face_Visible != 0)) && Face_WallRide != 0 && mInBail == 0 &&
            (mPad->Triangle.Pressed != 0 || mPad->Triangle.ReleasedTime < WALLRIDE_RELEASE_WINDOW) && XFrames - mWallrideTime > WALLRIDE_DELAY)
        {
            Sint32 TooFlat = line_info.Normal.vy >= DownwardNormalLimit;

            // Both directions along the ground, to see how straight the skater goes at the wall.
            CVector UnitVel = mVel;
            UnitVel.vy = 0;
            M3dUtils_NormaliseVector(&UnitVel);

            CVector FaceNormal;
            FaceNormal.vx = line_info.Normal.vx;
            FaceNormal.vy = 0;
            FaceNormal.vz = line_info.Normal.vz;
            M3dUtils_NormaliseVector(&FaceNormal);

            Sint32 VelNormal = Mips_CVecDotProd(&FaceNormal, &UnitVel);

            if (!TooFlat && Abs(VelNormal) < WALLRIDE_APPROACH_LIMIT && mUp.vy < -1500)
            {
                if (mDoingATrick != 0 && mCanStartNextTrick == 0)
                {
                    Bail(DefaultBailScript, DO_LIMIT);
                    mTrickBails++;
                }
                else
                {
                    mCanStartNextTrick = 1;
                }

                if (mInBail == 0)
                {
                    StateTransition(PHYSICS_IN_WALLRIDE, __LINE__);
                    Trick_Trick("WALL RIDE", 500, SpinLocked);
                    SFX_PlayX(SND_WALLIN, NormalSoundVolume, 0);
                    mWallrideTime = XFrames;
                    MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET, line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                                 line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);
                    FlipToVelocity();
                    ProjectCVectorToPlane(&mFront, line_info.Normal);
                    M3dUtils_NormaliseVector(&mFront);
                    COPYVEC(mUp, line_info.Normal);
                    gte_ldopv1(&mFront);
                    gte_ldopv2(&mUp);
                    gte_op12();
                    gte_stlvnl(&mRight);
                    RotMatrixFromFRUVectors();

                    FlipToVelocity();

                    mSameNormal = 0;
                    COPYVEC(mNormal, line_info.Normal);
                    COPYVEC(mOldNormal, line_info.Normal);

                    ProjectCVectorToPlane(&mVel, line_info.Normal);

                    gte_ldopv1(&WorldUp);
                    gte_ldopv2(&mUp);
                    gte_op12();
                    CVector WallRight;
                    gte_stlvnl(&WallRight);
                    RotMatrixFromFRUVectors();














                    mDoingAScript = 0;
                    // Mirroring exchanges the two wall-ride animations.
                    if ((mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0)
                    {
                        if (Mips_CVecDotProd(&WallRight, &mVel) >= 0)
                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_LEFT, __LINE__);


                        else
                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_RIGHT, __LINE__);
                    }
                    else
                    {


                        if (Mips_CVecDotProd(&WallRight, &mVel) >= 0)
                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_RIGHT, __LINE__);


                        else
                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_LEFT, __LINE__);
                    }
                }
                else
                {
                    mPos = mOldPos;
                }
            }
            else
            {
                mPos = mOldPos;
                Bail(DefaultBailScript, DO_LIMIT);
            }
        }
        else if (Face_Skateable == 0 && (Face_Air == 0 || mPhysicsState != PHYSICS_IN_AIR_STICK_TO))
        {
            switch (Face_Terrain)
            {
            case 7: SFX_PlayX(SND_FENCEHIT2, NormalSoundVolume, 0); break;
            case 9: SFX_PlayX(SND_SMACKMETAL, NormalSoundVolume, 0); break;
            }

            if (mDontStickTimer != 0)
            {
                mDontStickTimer = DeflectedNoRailFrames;
                RotateHeadingAndVelocity(Rnd(2) * (2 * DEFLECTION_ANGLE) - DEFLECTION_ANGLE, 1, 0);
            }

            mNormal.vx = 0;
            mNormal.vy = -ONE;
            mNormal.vz = 0;
            COPYVEC(mOldNormal, mNormal);
            mSameNormal = 0;

            OrientToNormal();

            mNoTrick = DeflectedNoTrickFrames;
            MoveOriginTo(line_info.Position.vx + line_info.Normal.vx, line_info.Position.vy + line_info.Normal.vy, line_info.Position.vz + line_info.Normal.vz);
            mNoTrick = DeflectedNoTrickFrames;


















































































            StateTransition(PHYSICS_IN_AIR, __LINE__);
            mManIsJumping = 1;
            ReflectHeadingVelocityInPlane(line_info.Normal, 0);
            mVel.vx += line_info.Normal.vx / 4;
            mVel.vy += line_info.Normal.vy / 4;
            mVel.vz += line_info.Normal.vz / 4;

            if (Rnd(3) == 0)
            {
                mVel.vx += Rnd(2 * DEFLECTION_SPEED) - DEFLECTION_SPEED;
                mVel.vz += Rnd(2 * DEFLECTION_SPEED) - DEFLECTION_SPEED;
            }
            return;
        }
        else
        {
            MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET, line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                         line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);

            if (mInBail == 0 && Face_Air != 0)
            {
                HitAirPoly(line_info);
            }
            else
            {
                mLeanAngle = 0;
                mpRailTrickQueued = 0;

                if (mPhysicsState != PHYSICS_IN_AIR_STICK_TO || XFrames - mJumpFrame > STICK_TO_FRAMES)
                {
                    mDontStickTimer = 1;
                    HandleStickToRail();
                    if (mOnRail) return;

















































                    mTerrain = Face_Terrain;
                    StateTransition(PHYSICS_ON_GROUND, __LINE__);

                    if (mInBail == 0)
                    {
                        HandleBailPerpendicular(line_info.Normal);
                        HandleLeaningBail(line_info.Normal);
                        HandleBailOnLanding(__LINE__);
                        MaybeManual(MANUAL_DOUBLE_TAP_TIME, 0);
                    }
                    mLandedTime = XFrames;
                }
            }
            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;

            if (mPhysicsState != PHYSICS_IN_AIR)
            {
                ProjectCVectorToPlane(&mVel, line_info.Normal);
                COPYVEC(mNormal, line_info.Normal);
                COPYVEC(mOldNormal, line_info.Normal);
                mSameNormal = 0;

                OrientToNormal();
            }
        }
    }
    else
    {
        mAcc += mAirGravity;
    }

    if (mVel.vy < 0 && mPhysicsState == PHYSICS_IN_AIR_STICK_TO && XFrames - mJumpFrame < STICK_TO_FRAMES && mInBail == 0)
    {
        line_info.StartCoords.vx = mPos.vx;
        line_info.StartCoords.vy = mPos.vy;
        line_info.StartCoords.vz = mPos.vz;
        line_info.EndCoords.vx = line_info.StartCoords.vx - mUp.vx * ShortProbeDepth;
        line_info.EndCoords.vy = line_info.StartCoords.vy - mUp.vy * ShortProbeDepth;
        line_info.EndCoords.vz = line_info.StartCoords.vz - mUp.vz * ShortProbeDepth;

        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);

        if (line_info.pItem != 0 && Face_Air != 0) HitAirPoly(line_info);
    }
}

/** Jump charge time depends on both stats. Launch strength uses one of them. */
#define FRAMES_TO_MAX_JUMP_STRENGTH(skater) (15 - ((skater)->GetStat(STATS_OLLIE) + (skater)->GetStat(STATS_AIR)) / 20)
#define JUMPMIN(stat)                       (((stat) * 33 + 14700) / 100)
#define JUMPMAX(stat)                       (((stat) + 540) / 2)
#define AIRMAX(stat)                        (((stat) * 30 + 27000) / 100)

/** Apply the charged jump using the air or ollie stat for this surface. */
#define PHYSICS_JUMP_BOOST(skater, stat, max) \
    ((((skater)->mJumpStrength * ((max(stat) - JUMPMIN(stat)) << 10)) / 10 / FRAMES_TO_MAX_JUMP_STRENGTH(skater) + (max(stat) << 10) / 10) * 3)































































/**
 * Award FOOTPLANT and launch the skater into the air at full jump strength.
 * His velocity keeps its speed but points against his front axis, is nudged
 * slightly back toward his front in X and Z, and gains the upward speed of an
 * ollie at full strength.
 */
void CBruce::DoFootPlantPhysics()
{
    Trick_Trick("FOOTPLANT", 100, SpinOpen);

    mJumpStrength = FRAMES_TO_MAX_JUMP_STRENGTH(this);
    StateTransition(PHYSICS_IN_AIR, __LINE__);
    mManIsJumping = 1;

    mVel = -mFront * mVel.Length();
    mVel.vx += mFront.vx * 5;
    mVel.vz += mFront.vz * 5;

    mVel.vy -= PHYSICS_JUMP_BOOST(this, GetStat(STATS_OLLIE), JUMPMAX);
}

/** How steeply the skater has to point up in a hand plant to be turned further, and the step. */
enum { HandPlantSteep = 3496, HandPlantStep = 300 };

/**
 * Update the skater during a hand plant: once he points nearly straight up, bring
 * him a step closer to it, keeping his axes square to one another. The trick
 * script does the rest.
 */
void CBruce::DoHandPlantPhysics()
{
    mDontStickTimer = 5;
    if (mFront.vy >= HandPlantSteep) mFront.vy += HandPlantStep;
    M3dUtils_NormaliseVector(&mFront);
    gte_ldopv1(&mRight);
    gte_ldopv2(&mFront);
    gte_op12();
    gte_stlvnl(&mUp);
    M3dUtils_NormaliseVector(&mUp);
    gte_ldopv1(&mFront);
    gte_ldopv2(&mUp);
    gte_op12();
    gte_stlvnl(&mRight);
    RotMatrixFromFRUVectors();
}




























































































/**
 * Advance the skater along the wall he is riding.  Position is integrated from
 * the time-scaled velocity plus half the time-scaled acceleration, the heading
 * is steered toward the last fall line, and the traveled segment is swept for
 * the wall face: on a hit the skater is re-seated on the surface and, when the
 * face is skateable, he goes back to ground physics with his front/right/up
 * axes rebuilt on it.  A second probe down the wall's own up vector then
 * decides whether the ride continues, whether a downward-facing face throws
 * the skater off, or whether he has left the surface entirely and falls.
 */
void CBruce::DoWallRidePhysics()
{
    CVector vMovement;
    CVector InplaneGravity;
    Sint32 Speed;
    Sint32 TurnAngle;
    SLineInfo line_info;

    CVector Gravity(0, WALL_GRAVITY, 0);

    Sint32 OnInvisible = mPhysicsState == PHYSICS_ON_INVISIBLE;
    if (Career_GetCheat(CHEAT_SIM)) Gravity.vy = Gravity.vy * SimGravity / 100;
    if (Career_GetCheat(CHEAT_MOON_PHYSICS)) Gravity.vy /= 2;
    if (Cheat_DoubleMoon) Gravity.vy /= 4;

    Trick_HoldTrick(10);

    if (mAnimFinished != 0)
    {
        if (mAnim == SKATER_ANIM_WALLRIDE_RIGHT)
            mFrame = PingPong(WallRideLoopStart, WallRideLoopEnd, WallRideLoopFPS);
        else if (mAnim == SKATER_ANIM_WALLRIDE_LEFT)
            mFrame = PingPong(WallRideLoopStart, WallRideLoopEnd, WallRideLoopFPS);
    }

    mPos += ((mVel * TimeScale) >> TimeScaleShift) + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    // The wall probe measures speed again after turning.
    vMovement = mPos - mOldPos;
    Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));
    if (Speed > SKATER_SPEED_LIMIT(this, BaseSpeedPoints)) Speed = SKATER_SPEED_LIMIT(this, BaseSpeedPoints);

    TurnAngle = 0;
    if (mFlipNum == 0 && mTapTurn == 0)
    {
        AlignToFallLine(WallRideFallLinePull);
        TurnAngle = mFallLineAdjustment;
    }
    RotateHeadingAndVelocity((TurnAngle * TimeScale) >> TimeScaleShift, !OnInvisible, 0);

    COPYVEC(line_info.StartCoords, mOldPos);
    COPYVEC(line_info.EndCoords, mPos);
    vMovement = mPos - mOldPos;
    if (vMovement != ZeroVector)
    {
        Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));
        if (Speed < (mInBail ? BailProbeDistance : ProbeDistance))
        {
            if (Speed < MinProbeSpeed) Speed = MinProbeSpeed;

            line_info.EndCoords.vx = PHYSICS_PROBE_END(mOldPos.vx, vMovement.vx, Speed, mInBail);
            line_info.EndCoords.vy = PHYSICS_PROBE_END(mOldPos.vy, vMovement.vy, Speed, mInBail);
            line_info.EndCoords.vz = PHYSICS_PROBE_END(mOldPos.vz, vMovement.vz, Speed, mInBail);
        }

        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);

        if (line_info.pItem != 0 && (Face_Visible != 0 || Face_Air == 0))
        {
            MoveOriginTo(line_info.Position.vx + mUp.vx * GROUND_OFFSET, line_info.Position.vy + mUp.vy * GROUND_OFFSET, line_info.Position.vz + mUp.vz * GROUND_OFFSET);
            if (!OnInvisible) AddTrickItem(line_info.pItem);
            if (line_info.Normal.vx == mNormal.vx && line_info.Normal.vy == mNormal.vy && line_info.Normal.vz == mNormal.vz)
                mSameNormal++;
            else
            {
                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
            }
            OrientToNormal();

            if (Face_Skateable != 0)
            {
                Trick_Land();
                StateTransition(PHYSICS_ON_GROUND, __LINE__);
                ProjectCVectorToPlane(&mFront, line_info.Normal);
                M3dUtils_NormaliseVector(&mFront);
                COPYVEC(mUp, line_info.Normal);
                gte_ldopv1(&mFront);
                gte_ldopv2(&mUp);
                gte_op12();
                gte_stlvnl(&mRight);
                RotMatrixFromFRUVectors();
                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
                COPYVEC(mOldNormal, line_info.Normal);
                ProjectCVectorToPlane(&mVel, line_info.Normal);








                Debug_RunAnim(SKATER_ANIM_LAND, __LINE__);
                mManIsJumping = 0;
            }
        }
    }
    FRUVectorsFromRotMatrix();
    line_info.StartCoords.vx = mPos.vx + mUp.vx * SurfaceProbeHeight;
    line_info.StartCoords.vy = mPos.vy + mUp.vy * SurfaceProbeHeight;
    line_info.StartCoords.vz = mPos.vz + mUp.vz * SurfaceProbeHeight;
    line_info.EndCoords.vx = line_info.StartCoords.vx - mUp.vx * ShortProbeDepth;
    line_info.EndCoords.vy = line_info.StartCoords.vy - mUp.vy * ShortProbeDepth;
    line_info.EndCoords.vz = line_info.StartCoords.vz - mUp.vz * ShortProbeDepth;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);
    if (line_info.pItem != 0 && Face_WallRide != 0)
    {
        Sint32 d = line_info.Distance;
        Sint32 CheckDist = SurfaceContactDistance;
        if (CheckDist >= d)
        {
            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;
            MoveOriginTo(line_info.Position.vx + mUp.vx * GROUND_OFFSET, line_info.Position.vy + mUp.vy * GROUND_OFFSET, line_info.Position.vz + mUp.vz * GROUND_OFFSET);
            if (!OnInvisible) AddTrickItem(line_info.pItem);
            if (line_info.Normal.vx == mNormal.vx && line_info.Normal.vy == mNormal.vy && line_info.Normal.vz == mNormal.vz)
                mSameNormal++;
            else
            {
                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
            }
            OrientToNormal();














































            if (Face_Skateable != 0)
            {
                StateTransition(PHYSICS_ON_GROUND, __LINE__);
                ProjectCVectorToPlane(&mFront, line_info.Normal);
                M3dUtils_NormaliseVector(&mFront);
                COPYVEC(mUp, line_info.Normal);
                gte_ldopv1(&mFront);
                gte_ldopv2(&mUp);
                gte_op12();
                gte_stlvnl(&mRight);
                RotMatrixFromFRUVectors();
                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
                COPYVEC(mOldNormal, line_info.Normal);
                ProjectCVectorToPlane(&mVel, line_info.Normal);
            }
            else
            {
                Sint32 TooFlat = line_info.Normal.vy >= DownwardNormalLimit;
                if (TooFlat)
                {
                    mPos = mOldPos;





















                    StateTransition(PHYSICS_IN_AIR, __LINE__);
                    mManIsJumping = 1;
                    mAcc += Gravity;
                    ReflectHeadingVelocityInPlane(line_info.Normal, WALLRIDE_REFLECTION_ANGLE);
                    SFX_Grunt(this);
                }
            }
        }
        InplaneGravity = Gravity;
        ProjectCVectorToPlane(&InplaneGravity, line_info.Normal);

        mAcc += InplaneGravity;

        mLastFallLine = InplaneGravity;























        mLastPolyNormal = line_info.Normal;
        CVectorRotateToPlane(&mVel, &line_info.Normal, &mVel);
    }
    else
    {
        StateTransition(PHYSICS_IN_AIR, __LINE__);

        Trick_TakeOff();
        mTallyAngles = 0;
        mNum180Spins = 0;




















        mDoingATrick = 0;
        mManIsJumping = 1;
        mManual = 0;
        if (mInBail == 0)
        {
            if (mManIsCrouched != 0)
                Debug_RunAnim(SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE, __LINE__);
            else
                Debug_RunAnim(SKATER_ANIM_IDLE_TO_IN_AIR_IDLE, __LINE__);
        }

        mAcc += Gravity;
    }
}

/** Play the sound of the board popping off a kind of ground. */
void Ollie_Sound(Sint32 Terrain)
{
    if (Terrain == 12)
        SFX_PlayX(SND_OLLIEMETAL, NormalSoundVolume, 0);
    else
        SFX_PlayX(SND_OLLIE, NormalSoundVolume, 0);
}

/** Play the sound of the wheels landing on a kind of ground. */
void Land_Sound(Sint32 Terrain)
{
    switch (Terrain)
    {
    case 2:
    case 14: SFX_PlayX(SND_LANDWOOD, NormalSoundVolume, 0); break;
    case 12: SFX_PlayX(SND_LANDMETAL, NormalSoundVolume, 0); break;
    case DirtTerrain:
    case GrassTerrain: SFX_PlayX(SND_LANDDIRT, NormalSoundVolume, 0); break;
    case 1:
    case 8: SFX_PlayX(SND_LANDDIRT, NormalSoundVolume, 0); break;
    case WaterTerrain: break;
    case 4:
    case 7:
    case 9:
    case 10:
    case 11:
    case 13:
    case 15:
    default: SFX_PlayX(SND_LAND, NormalSoundVolume, 0); break;
    }
}

/** Most speed that the score of a landing adds. */
enum { MaxLandingBoost = 20 };
/** Turn when he jumps off a rail to the side. */
enum { TURN_AWAY = 200 };
/** Sixtieths of a second for the tap of up before a jump, and for the second one of a boneless. */
enum { UpTapFrames = 20, SecondTapFrames = 35 };
/** Height of a ramp from which a jump gets no higher. */
enum { MaxJumpClimb = 700 };

/** Slope from which a jump goes up a ramp, and the speed and climb from which that goes higher still. */
enum { RampJumpDot = 2500, HighJumpSpeed = 40 * ONE };




















/**
 * Process jump charging and release, landing recovery, rail exits, and the
 * resulting stat-scaled launch velocity.
 */
void CBruce::HandleJump()
{
    Sint32 Speed;

    if (mInBail != 0)
    {
        return;
    }

    if (mManIsCrouched != 0)
    {
        if (mAnim == SKATER_ANIM_IDLE)
        {
            Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
        }
    }
    else if (mAnim == SKATER_ANIM_CROUCH)
    {

        if (mTargetFrame2 == NO_TURN_BACK)
        {
            if (mFrame == 0) Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
        }
        else
            Debug_RunAnim2(SKATER_ANIM_CROUCH, CrouchLoopStart, 0, __LINE__);
    }






































    if (mAnimFinished != 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_CROUCH:
            if (mFrame == 0)
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);


            else
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            break;



        case SKATER_ANIM_LAND:
        case SKATER_ANIM_LAND_TO_CROUCHED:
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            break;

        case SKATER_ANIM_CESS_SLIDE:
            mCess = 0;
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            break;






        case SKATER_ANIM_OLLIE:
        case SKATER_ANIM_NOLLIE:
            if (mManIsCrouched == 0) Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);

            break;


        case SKATER_ANIM_IN_AIR_IDLE: Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__); break;





        case SKATER_ANIM_HANDPLANT:
        case 48:
        case 123:
        case 124:
        case 125:
        case 126:
        case 147:
        case 148:
        case 149:
        case 151:
        case 152:
        case 168:
        case 181:
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
                Debug_RunAnim2(SKATER_ANIM_CROUCH, CrouchLoopStart, 0, __LINE__);
            break;






        case SKATER_ANIM_NOLLIE_STANCE:
        case SKATER_ANIM_CROUCHED_NOLLIE_STANCE:
            if (mFrame == 0)
                mBoardShift = 0;
            else
                mBoardShift = 250;
            // Then as after rolling.
        case SKATER_ANIM_IDLE:
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            break;


















        default:
            if ((mPhysicsState == PHYSICS_IN_AIR || mPhysicsState == PHYSICS_ON_INVISIBLE) && !mDoingAScript && !mInBail) Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
            break;
        }
    }
    if (mManIsJumping != 0 && mOldPhysicsState != PHYSICS_ON_GROUND && (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED))
    {
        if (!mManual) mDoingAScript = 0;




















        mManIsJumping = 0;
        mStickToInvisible = 0;
        if (mInBail == 0)
        {
            Land_Sound(mTerrain);
            Vibrate(2, LargeMotor, 255);
            if (!mManual)
            {
                if (mManIsCrouched != 0)
                    Debug_RunAnim1(SKATER_ANIM_LAND_TO_CROUCHED, 3, __LINE__);


                else
                    Debug_RunAnim1(SKATER_ANIM_LAND, 0, __LINE__);




                HandleBailOnLanding(__LINE__);
            }

            if (mInBail == 0)
            {
                Sint32 Boost = mPanelData.TotalScore() / LandingBoostScore;
                if (Boost > MaxLandingBoost) Boost = MaxLandingBoost;
                mSpeedBoost += Boost;
                if (mManual == 0)
                {
                    Trick_Land();
                    mDust.Reset(mTerrain, DUST_LAND);
                }
            }
        }
        mDoingATrick = 0;
    }
    if (mPad->X.Pressed != 0 && mInBail == 0)
    {
        mJumpStrength++;
        if (FRAMES_TO_MAX_JUMP_STRENGTH(this) < mJumpStrength || Cheat_Kids) mJumpStrength = FRAMES_TO_MAX_JUMP_STRENGTH(this);





















        if ((mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED) && mJumpInhibit == 0)
        {
            mJumpPending = 1;
            if (mManIsCrouched == 0)
            {
                if (Abs(mLeanAngle) < CrouchLeanLimit)
                {
                    mLeanAngle = 0;
                    if (mManual == 0) Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
                }
            }
        }
        else if (mPhysicsState == PHYSICS_ON_RAIL && mJumpInhibit == 0)
            mJumpPending = 1;
        else if (mPhysicsState == PHYSICS_IN_WALLRIDE && mJumpInhibit == 0)
            mJumpPending = 1;

        if (mJumpInhibit == 0) mManIsCrouched = 1;
        return;
    }

    mJumpInhibit = 0;
    mManIsCrouched = 0;
    if (mAirTime > 0 && XFrames - mAirTime > LateJumpFrames) mJumpPending = 0;



















    if (mJumpPending != 0)
    {
        if (GState == 1 && mPhysicsState != PHYSICS_ON_RAIL && mPhysicsState != PHYSICS_IN_WALLRIDE && mManual == 0)
        {
            mJumpPending = 0;
            Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
        }
        else
        {
            Sint32 JumpBoost;

            mJumpPending = 0;
            mManIsJumping = 1;
            mFlipBackwardsFlag = 0;
            mLastJumpStrength = mJumpStrength;
            mJumpSpeed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

            if (mOnRail != 0)
            {
                mDoingAScript = 0;
                mDontStickTimer = NoRailFrames;
                mSameRailTimer = JumpNoSameRailFrames;
                mOnRail = 0;
                mStickToRail = 0;
                mDoingATrick = 0;
                mFront = mRailDir;
                AlignHeadingOnRail();
                Speed = Mips_CVecDotProd(&mRailDir, &mVel);
                mVel.vx = Mips_FixMul(mRailDir.vx, Speed);
                mVel.vy = Mips_FixMul(mRailDir.vy, Speed);
                mVel.vz = Mips_FixMul(mRailDir.vz, Speed);
                Sint32 Rotate = 0;
                if (mPad->Left.Pressed != 0) Rotate = -TURN_AWAY;

                if (mPad->Right.Pressed != 0) Rotate = TURN_AWAY;
                RotateHeadingAndVelocity(Rotate, 1, 0);
            }

            mStickToInvisible = mIsOnTaggedPoly;

            mJumpsOffWallRide = (mPhysicsState == PHYSICS_IN_WALLRIDE);

            Sint32 LastPhysics = mPhysicsState;

            if (LastPhysics == PHYSICS_IN_WALLRIDE)
            {
                CVector SurfaceNormal;

                Trick_Trick("WALLIE", 200, SpinLocked);
                mJumpStrength = FRAMES_TO_MAX_JUMP_STRENGTH(this);

                COPYVEC(SurfaceNormal, mLastPolyNormal);
                mAcc += SurfaceNormal * 2;
                mVel.vy -= WallRideJumpSpeed;
            }
            Sint32 playedGrindOffSound = 0;

            if (mPhysicsState == PHYSICS_ON_RAIL)
            {
                if (mpJumpTrick)
                {
                    TriggerTrick(mpJumpTrick);
                    mpJumpTrick = 0;
                    HandleGrindOffSound();
                    playedGrindOffSound = 1;
                }
            }
            else if (mPhysicsState == PHYSICS_ON_GROUND && !mManual && mDoingATrick)
            {
                mDoingAScript = 0;
                mDoingATrick = 0;
                Trick_Land();
            }

            if (Abs(mUp.vy) < RampJumpDot)
            {
                JumpBoost = -PHYSICS_JUMP_BOOST(this, GetStat(STATS_AIR), AIRMAX);

                // At speed, a tall ramp above level ground throws him higher. The last
                // height test covers the other two, and the time is not looked at.
                Sint32 Climb = (mLastFlatY - mLastGroundY) >> FRACBITS;
                Sint32 Elapsed = Xblanks - mLastFlatTime;
                if (mJumpSpeed >= HighJumpSpeed && Climb >= 200 && Climb >= 500 && Climb > 500)
                {
                    if (Climb > MaxJumpClimb) Climb = MaxJumpClimb;
                    JumpBoost = JumpBoost * (Climb - 300) / 200;
                    JumpBoost = JumpBoost * 120 / 100;
                }
            }
            else
            {
                JumpBoost = -PHYSICS_JUMP_BOOST(this, GetStat(STATS_OLLIE), JUMPMAX);
            }
            mVel.vy += JumpBoost;
            mJumps++;
            if (mJumpStrength < FRAMES_TO_MAX_JUMP_STRENGTH(this)) mWeakJumps++;

            mTallyAngles = 0;
            mNum180Spins = 0;


































































































            if (mPhysicsState != PHYSICS_ON_INVISIBLE)
            {
                if (mStickToInvisible != 0 && mPhysicsState == PHYSICS_ON_GROUND)
                {
                    StateTransition(PHYSICS_IN_AIR_STICK_TO, __LINE__);
                    mInAirStickToStart = XFrames;
                }
                else
                {
                    StateTransition(PHYSICS_IN_AIR, __LINE__);
                }
            }

            if (mManual)
            {
                mDoingATrick = 0;
                mDoingAScript = 0;
                if (mpJumpTrick)
                {
                    TriggerTrick(mpJumpTrick);
                    mpJumpTrick = 0;
                }
                mpManualTrickQueued = 0;
                mManualCheese = 0;
            }
            mpManualTrickQueued = 0;
            mJustNollied = 0;

            if (mDoingAScript == 0)
            {
                // A best guess. The game holds this name, but awards no such trick.
                const char *fastplantName = "FASTPLANT";
                Sint32 Time = UpTapFrames;

                Sint32 LastEvent = mEventQueuePos - 1;
                if (LastEvent < 0) LastEvent = MAX_EVENT - 1;

                Sint32 FirstEvent = NoEvent;
                Sint32 SecondEvent = NoEvent;
                Sint32 Event = GetPreviousPressedEvent(LastEvent, 0, UpTapFrames, LastEvent, 0);

                while (Event >= 0)
                {
                    if (FirstEvent != NoEvent)
                    {
                        if (mEventQueue[Event].Button == PAD_U)
                        {
                            SecondEvent = Event;
                            break;
                        }
                    }
                    else if (mEventQueue[Event].Button == PAD_U)
                    {
                        FirstEvent = Event;
                        Time = SecondTapFrames;
                    }

                    Event = GetPreviousPressedEvent(Event, 1, Time, LastEvent, 0);
                }





































                if (mNollieState || (!mManual && FirstEvent != NoEvent && LastPhysics != PHYSICS_IN_WALLRIDE))
                {
                    mTallyAngles = 0;
                    mNum180Spins = 0;
                    if (SecondEvent != NoEvent)
                    {
                        Trick_TakeOff();
                        mVel.vy -= BonelessSpeed;
                        Trick_Trick("BONELESS", 250, SpinOpen);
                        Debug_RunAnim1(SKATER_ANIM_BONELESS, 5, __LINE__);
                        SFX_PlayX(SND_BONELESS, NormalSoundVolume, 0);

                        ButtonRemoveLast(PAD_U, 1);

                        ButtonRemoveLast(PAD_U, 1);
                    }
                    else
                    {
                        Trick_TakeOff();





                        if (!mNollieState)
                        {
                            Trick_Trick("NO COMPLY", 200, SpinOpen);
                            Debug_RunAnim1(SKATER_ANIM_NO_COMPLY, 0, __LINE__);
                        }
                        else
                        {
                            // Riding backwards, popping the front of the board is a fakie ollie.
                            if (((mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0) != mNaturalStance) mFakieOllie = 1;

                            if (mFakieOllie)
                                Trick_Trick("FAKIE OLLIE", 200, SpinOpen);
                            else
                                Trick_Trick("NOLLIE", 200, SpinOpen);












                            Debug_RunAnim(SKATER_ANIM_NOLLIE, __LINE__);
                            ButtonRemoveLast(PAD_U, 1);
                            mJustNollied = 1;
                        }
                    }
                    mTrickAwarded = 1;
                }
                else
                {
                    Trick_TakeOff();




















                    Debug_RunAnim(SKATER_ANIM_OLLIE, __LINE__);
                }
            }
            if (!playedGrindOffSound)
            {
                Ollie_Sound(mTerrain);
            }
            mJumpFrame = XFrames;
        }
    }
    mJumpStrength = 0;
}

/** Frames until the next kick, and how steeply up he may ride to kick. */
enum { KickLockoutFrames = 20, KickSlope = -1228 };
/** Push of a kick, and with square held or from the first step; and the frames it works in. */
enum { KickPush = 4, StrongKickPush = 8, KickPushStart = 10, KickPushEnd = 16 };

/** Frames of getting on the board in which he pushes. While he rolls, the speed above which he gains
    more, and how steeply he can point up to gain at any speed. */
enum { GetOnPushStart = 15, GetOnPushEnd = 20, RollPushSpeed = 20000, RollPushSlope = 500 };




/**
 * Kick along the ground with Square or automatic kicking, up to his kick speed.
 */
void CBruce::HandleKick()
{
    enum { KickAnimSpeed = 5 * AnimationFrameUnit / 4 };
    Sint32 Speed;
    Sint32 AutoKickEnabled;

    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];

    if (mManual || mBrakeMode) return;

    if (mAnimFinished != 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_KICK_OFF:
            Debug_RunAnim(SKATER_ANIM_KICK_TO_IDLE, __LINE__);
            SetAnimSpeed(KickAnimSpeed);


            break;
        case SKATER_ANIM_KICK_TO_IDLE:
        case SKATER_ANIM_GET_ON_BOARD: Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__); break;
        }
    }

    if (mPhysicsState != PHYSICS_ON_GROUND) return;

    if (mKickLockout > 0) mKickLockout--;

    Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    CVector mVel2 = mVel;
    ProjectCVectorToPlane(&mVel2, mLastPolyNormal);
    Sint32 x = Mips_CVecDotProd(&mLastFallLine, &mVel2);

    if ((mPad->Square.Pressed != 0 || AutoKickEnabled != 0) && (mDoingSharpTurn == 0 || mTurning == 0))
    {
        if (mKickLockout == 0)
        {
            if ((x >= KickSlope && Speed > mMaxKickSpeed / 2) || mManIsCrouched != 0 || mAnim == SKATER_ANIM_GET_ON_BOARD)
            {
                mKickLockout = KickLockoutFrames;
            }
            else if (mPhysicsState == PHYSICS_ON_GROUND)
            {
                // A kick starts only from the rolling animations.
                switch (mAnim)
                {
                case SKATER_ANIM_IDLE:
                case SKATER_ANIM_LAND:
                case SKATER_ANIM_TURN_LEFT:
                case SKATER_ANIM_TURN_RIGHT:
                    mMaxKickSpeed = SKATER_SPEED_LIMIT(this, KickSpeedPoints);
                    mKickLockout = KickLockoutFrames;
                    mFootSound = 1;























                    Debug_RunAnim1(SKATER_ANIM_KICK_OFF, 0, __LINE__);
                    SetAnimSpeed(KickAnimSpeed);
                    break;
                }
            }
        }
        Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
        if (mAnim == SKATER_ANIM_KICK_LOOP || mAnim == SKATER_ANIM_KICK_TO_IDLE)
        {
            Sint32 KickVal = KickPush;
            if (mFrame > KickPushStart && mFootSound != 0)
            {
                Sint32 s = SND_FOOT1;
                mFootSFX = s;

                SFX_PlayX(s, NormalSoundVolume, 0);

                mFootSound = 0;
            }

            if (mFrame > KickPushStart && mFrame < KickPushEnd)
            {
                if (mPad->Square.Pressed != 0) KickVal = StrongKickPush;
                if (Speed < mMaxKickSpeed && mPhysicsState != PHYSICS_ON_INVISIBLE)
                {
                    mAcc.vx = -mFront.vx * KickVal;
                    mAcc.vy = -mFront.vy * KickVal;
                    mAcc.vz = -mFront.vz * KickVal;
                }
            }
        }
        else if (mAnim == SKATER_ANIM_GET_ON_BOARD)
        {
            if (mFrame > GetOnPushStart && mFrame < GetOnPushEnd && Speed < mMaxKickSpeed && mPhysicsState != PHYSICS_ON_INVISIBLE)
            {
                mAcc.vx = -mFront.vx * StrongKickPush;
                mAcc.vy = -mFront.vy * StrongKickPush;
                mAcc.vz = -mFront.vz * StrongKickPush;
            }
        }
        else if ((Speed > RollPushSpeed || mFront.vy < RollPushSlope) && Speed < mMaxKickSpeed && mPhysicsState != PHYSICS_ON_INVISIBLE)
        {
            mAcc.vx = -mFront.vx;
            mAcc.vy = -mFront.vy;
            mAcc.vz = -mFront.vz;
        }
    }

    if (AutoKickEnabled == 0)
    {
        if (mPad->Square.Pressed != 0 && x >= KickSlope && mManIsCrouched == 0 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            switch (mAnim)
            {
            case SKATER_ANIM_IDLE:
            case SKATER_ANIM_LAND:
            case SKATER_ANIM_TURN_LEFT:
            case SKATER_ANIM_TURN_RIGHT:
                mMaxKickSpeed = SKATER_SPEED_LIMIT(this, FastKickSpeedPoints);
                mKickLockout = KickLockoutFrames;

























































                Debug_RunAnim1(SKATER_ANIM_KICK_OFF, 0, __LINE__);
                SetAnimSpeed(KickAnimSpeed);
                mFootSound = 1;
                break;
            }
        }
        Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
        if (mAnim == SKATER_ANIM_KICK_LOOP || mAnim == SKATER_ANIM_KICK_TO_IDLE)
        {
            Sint32 KickVal = KickPush;
            if (mFrame > KickPushStart && mFrame < KickPushEnd)
            {
                if (mPad->Square.Pressed != 0) KickVal = StrongKickPush;
                if (Speed < mMaxKickSpeed && mPhysicsState != PHYSICS_ON_INVISIBLE)
                {
                    mAcc.vx = -mFront.vx * KickVal;
                    mAcc.vy = -mFront.vy * KickVal;
                    mAcc.vz = -mFront.vz * KickVal;
                }
            }
        }
    }
}

/**
 * Rotate the skater heading and optionally rotate the current velocity, which
 * keeps its speed.  Does nothing while bailing.
 *
 * @param TurnAngle Heading rotation in PSX angle units.
 * @param RotateVelocity Whether the velocity should follow the new heading.
 * @param SlipAngle Part of the turn, in angle units, the velocity does not
 *                  follow.
 */
void CBruce::RotateHeadingAndVelocity(Sint32 TurnAngle, Sint32 RotateVelocity, Sint32 SlipAngle)
{
    Sint32 OldMag;
    Sint32 NewMag;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    if (TurnAngle == 0) return;
    if (mInBail != 0) return;
    RotAngle.vx = RotAngle.vz = 0;
    RotAngle.vy = TurnAngle & AngleMask;
    RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
    MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
    FRUVectorsFromRotMatrix();
    if (RotateVelocity != 0)
    {
        OldMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

        MATRIX m;
        MATRIX m2;
        CVector mv;
        CVector NewVel1;

        TransposeMatrix(&mOldRotationMatrix, &m2);
        RotAngle.vx = RotAngle.vz = 0;

        RotAngle.vy = (TurnAngle - SlipAngle) & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&m2, &SurfaceRotMatrix);

        m = mOldRotationMatrix;
        MulMatrix(&m, &m2);

        mv.vx = m.m[0][0];
        mv.vy = m.m[0][1];
        mv.vz = m.m[0][2];
        NewVel1.vx = Mips_CVecDotProd(&mv, &mVel);

        mv.vx = m.m[1][0];
        mv.vy = m.m[1][1];
        mv.vz = m.m[1][2];
        NewVel1.vy = Mips_CVecDotProd(&mv, &mVel);

        mv.vx = m.m[2][0];
        mv.vy = m.m[2][1];
        mv.vz = m.m[2][2];
        NewVel1.vz = Mips_CVecDotProd(&mv, &mVel);

        mVel = NewVel1;

        NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
        OldMag >>= 8;
        NewMag >>= 8;
        if (NewMag > 0) mVel = (mVel * OldMag) / NewMag;
    }
}

/**
 * Stop the skater moving into a plane, with a small push out of it. When he
 * faces the plane, turn him to run along it, angled a little away from it, and
 * rebuild his front, right and up axes.
 *
 * @param Normal Plane normal used for the reflection.
 * @param Angle How far, in angle units, the new heading turns away from the
 *         plane; 0 means 25.
 */
void CBruce::ReflectHeadingVelocityInPlane(SVECTOR Normal, Sint32 Angle)
{
    CVector TmpCV;
    Sint32 dot;

    MATRIX SurfaceRotMatrix;

    if (Angle == 0) Angle = ANGLE_FROM_WALL;
    COPYVEC(TmpCV, Normal);

    dot = Mips_CVecDotProd(&mVel, &TmpCV);
    if (dot < 0)
    {
        mVel.vx -= Mips_FixMul(Normal.vx, dot);
        mVel.vy -= Mips_FixMul(Normal.vy, dot);
        mVel.vz -= Mips_FixMul(Normal.vz, dot);

        mVel.vx += Mips_FixMul(Normal.vx, REFLECTION_PUSH_SPEED);
        mVel.vy += Mips_FixMul(Normal.vy, REFLECTION_PUSH_SPEED);
        mVel.vz += Mips_FixMul(Normal.vz, REFLECTION_PUSH_SPEED);
    }

    setVector(&TmpCV, -Normal.vx, -Normal.vy, -Normal.vz);
    dot = Mips_CVecDotProd(&mFront, &TmpCV);
    if (dot < 0)
    {
        Sint32 sin = M3dMaths_SquareRoot0(ONE * ONE - dot * dot);
        Sint32 cos = dot;
        Sint16 *pShort = &SurfaceRotMatrix.m[0][0];
        dot = Mips_CVecDotProd(&mRight, &TmpCV);

        if (dot > 0) sin = -sin;

        pShort[0] = cos;
        pShort[1] = 0;
        pShort[2] = -sin;
        pShort[3] = 0;
        pShort[4] = ONE;
        pShort[5] = 0;
        pShort[6] = sin;
        pShort[7] = 0;
        pShort[8] = cos;
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);

        SVECTOR RotAngle;
        RotAngle.vx = RotAngle.vz = 0;

        if (dot > 0)
            RotAngle.vy = (Angle - QuarterTurn) & AngleMask;
        else
            RotAngle.vy = (QuarterTurn - Angle) & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        FRUVectorsFromRotMatrix();

        M3dUtils_NormaliseVector(&mFront);
        M3dUtils_NormaliseVector(&mUp);

        gte_ldopv1(&mFront);
        gte_ldopv2(&mUp);
        gte_op12();
        gte_stlvnl(&mRight);

        M3dUtils_NormaliseVector(&mRight);

        gte_ldopv1(&mUp);
        gte_ldopv2(&mRight);
        gte_op12();
        gte_stlvnl(&mFront);

        RotMatrixFromFRUVectors();
    }
}

/** Dot product of unit vectors, about a hundredth, within which two directions are level. */
enum { LevelDot = 41 };
/** Values of mLastTurnDirection. */
enum { NotTurned, TurnedLeft, TurnedRight };

/**
 * Work out how far to steer the skater toward the fall line of the last
 * surface. The turn grows with the slope and shrinks with speed. It keeps its side
 * until he faces the line or was not turned for TurnMemoryFrames.
 *
 * @param Amount Base steering strength, added to what he lacks to his base speed limit.
 */
void CBruce::AlignToFallLine(Sint32 Amount)
{
    Sint32 Speed;
    Sint32 dot;
    mFallLineAdjustment = 0;

    if (mInBail != 0) return;

    Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    Sint32 PolyTilt = FIXED_SQRT(Mips_CVecDotProd(&mLastFallLine, &mLastFallLine));
    Sint32 angle = PolyTilt / FallLinePerStep;
    angle = (angle * PolyTilt) / FullFallLine;

    if (SKATER_SPEED_LIMIT(this, BaseSpeedPoints) < Speed) Speed = SKATER_SPEED_LIMIT(this, BaseSpeedPoints);
    angle = (angle * ((Amount << FRACBITS) + SKATER_SPEED_LIMIT(this, BaseSpeedPoints) - Speed)) / SKATER_SPEED_LIMIT(this, BaseSpeedPoints);
    CVector FallLinePerp;
    if (angle == 0) return;

    if (mLastXFrames + TurnMemoryFrames < XFrames) mLastTurnDirection = NotTurned;
    mLastXFrames = XFrames;

    CVector FallLineUnit;
    FallLineUnit = mLastFallLine;
    M3dUtils_NormaliseVector(&FallLineUnit);

    VECTOR mLPN;
    COPYVEC(mLPN, mLastPolyNormal);
    gte_ldopv1(&mLPN);
    gte_ldopv2(&FallLineUnit);
    gte_op12();
    gte_stlvnl(&FallLinePerp);

    CVector FrontInPlane;
    FrontInPlane = mFront;
    ProjectCVectorToPlane(&FrontInPlane, mLastPolyNormal);

    dot = Mips_CVecDotProd(&FrontInPlane, &FallLineUnit);
    dot = Mips_CVecDotProd(&mFront, &FallLinePerp);
    if (dot > LevelDot)
    {
        if (mLastTurnDirection != TurnedRight)
        {
            mFallLineAdjustment = -angle;
            mLastTurnDirection = TurnedLeft;
        }
    }
    else if (dot < -LevelDot)
    {
        if (mLastTurnDirection != TurnedLeft)
        {
            mFallLineAdjustment = angle;
            mLastTurnDirection = TurnedRight;
        }
    }
    else
    {
        mLastTurnDirection = NotTurned;
    }
}

/** Angle he is turned upright by in each frame. */
enum { UprightStep = 11 };

/**
 * Roll the skater a little toward upright each frame. The cross product of his
 * front and the world's up, compared with his own up, tells to which side he
 * leans; he is turned back 11 angle units and his axes are rebuilt.
 */
void CBruce::UprightSideways()
{
    CVector TmpCV;
    Sint32 dot;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    VECTOR v;

    gte_ldopv1(&mFront);
    gte_ldopv2(&WorldUp);
    gte_op12();
    gte_stlvnl(&v);

    COPYVEC(TmpCV, v);
    dot = Mips_CVecDotProd(&mUp, &TmpCV);

    if (dot > LevelDot)
    {
        RotAngle.vx = RotAngle.vy = 0;

        RotAngle.vz = UprightStep;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
    }
    else if (dot < -LevelDot)
    {
        RotAngle.vx = RotAngle.vy = 0;

        RotAngle.vz = -UprightStep & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
    }
    else
    {
        Mips_CVecDotProd(&mUp, &WorldUp);
    }

    FRUVectorsFromRotMatrix();
}

/**
 * Take the skater's front, right and up axes from the columns of his rotation
 * matrix.
 */
void CBruce::FRUVectorsFromRotMatrix()
{
    mFront.Set(mRotationMatrix.m[0][2], mRotationMatrix.m[1][2], mRotationMatrix.m[2][2]);
    mRight.Set(mRotationMatrix.m[0][0], mRotationMatrix.m[1][0], mRotationMatrix.m[2][0]);
    mUp.Set(mRotationMatrix.m[0][1], mRotationMatrix.m[1][1], mRotationMatrix.m[2][1]);
}

/**
 * Build the skater's rotation matrix from his right, up and front axes.
 */
void CBruce::RotMatrixFromFRUVectors()
{
    mRotationMatrix.m[0][0] = mRight.vx;
    mRotationMatrix.m[1][0] = mRight.vy;
    mRotationMatrix.m[2][0] = mRight.vz;
    mRotationMatrix.m[0][1] = mUp.vx;
    mRotationMatrix.m[1][1] = mUp.vy;
    mRotationMatrix.m[2][1] = mUp.vz;
    mRotationMatrix.m[0][2] = mFront.vx;
    mRotationMatrix.m[1][2] = mFront.vy;
    mRotationMatrix.m[2][2] = mFront.vz;
}

/**
 * Store the Euler angles of the skater's current orientation in mAngles.  The
 * up column of the rotation matrix is negated for the conversion and restored
 * afterward.
 */
void CBruce::SetAnglesFromHeading()
{
    SVECTOR temp;
    mRotationMatrix.m[0][1] = -mRotationMatrix.m[0][1];
    mRotationMatrix.m[1][1] = -mRotationMatrix.m[1][1];
    mRotationMatrix.m[2][1] = -mRotationMatrix.m[2][1];
    M3dUtils_AnglesFromMatrix(&temp, &mRotationMatrix);
    mRotationMatrix.m[0][1] = -mRotationMatrix.m[0][1];
    mRotationMatrix.m[1][1] = -mRotationMatrix.m[1][1];
    mRotationMatrix.m[2][1] = -mRotationMatrix.m[2][1];

    COPYVEC(mAngles, temp);
}

/** Speed at which the wheels spin in a hand plant, and limits of the sounds' pitch. */
enum { HandplantSoundSpeed = 300000, MinWheelPitch = 400, MinGroundPitch = 700, MaxSoundPitch = 1023 };

/**
 * Keep up the looping sound of a wall ride, a grind, the ground or, in the air, the
 * spinning wheels. The ground sounds like its terrain and gets louder and higher with
 * speed. The wheels start by the speed he takes off with, and fade out.
 */
void CBruce::HandleContinuousSounds()
{
    if (mPhysicsState == PHYSICS_IN_WALLRIDE)
    {
        if (mSFXWallride == 0)
        {
            mSFXWallride = SFX_PlayX(SND_WALLRIDE2, NormalSoundVolume, 0);
        }
    }
    else if (mSFXWallride != 0)
    {
        SFX_Stop(mSFXWallride);
        mSFXWallride = 0;
    }

    if (mPhysicsState == PHYSICS_ON_RAIL)
    {
        if (mSFXGrind == 0)
        {
            switch (mRailType)
            {
            case 0:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_CONCRETE, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_CONCRETE, NormalSoundVolume, 0);
                break;
            case 1:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_METAL, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_METAL, NormalSoundVolume, 0);
                break;
            case 2:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_WOOD, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_WOOD, NormalSoundVolume, 0);
                break;
            case 3:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_COPING, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_COPING, NormalSoundVolume, 0);
                break;
            }
        }
    }
    else if (mSFXGrind != 0)
    {
        SFX_Stop(mSFXGrind);
        mSFXGrind = 0;
    }

    if (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED)
    {
        if (mSFXGround != 0)
        {
            if (mTerrainSFX != mTerrain || mInBail != 0)
            {
                SFX_Stop(mSFXGround);
                mSFXGround = 0;
            }
        }

        if (mSFXGround == 0 && mInBail == 0)
        {
            mGroundVol = 100;
            mGroundPitch = 100;
            mTerrainSFX = mTerrain;

            switch (mTerrain)
            {
            case 2:
                mSFXGround = SFX_PlayX(SND_WOOD, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case GrassTerrain:
                mSFXGround = SFX_PlayX(SND_ROLLGRASS, NormalSoundVolume, 0);
                mGroundVol = 40;
                mGroundPitch = 150;
                break;
            case DirtTerrain: mSFXGround = SFX_PlayX(SND_DIRT, NormalSoundVolume, 0); break;
            case 13:
                mSFXGround = SFX_PlayX(SND_ROLLROUGH1, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case 4:
                mSFXGround = SFX_PlayX(SND_ASPHALT, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case WaterTerrain: mSFXGround = SFX_PlayX(SND_WATERROLL2, NormalSoundVolume, 0); break;
            case 8:
                mSFXGround = SFX_PlayX(SND_BRICKROLL1, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case 1: mSFXGround = SFX_PlayX(SND_TILEROLL1, NormalSoundVolume, 0); break;
            case 12:
                mSFXGround = SFX_PlayX(SND_ROLLMETAL2, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case 14: mSFXGround = SFX_PlayX(SND_GRAVEL2, NormalSoundVolume, 0); break;
            case 15:
                mSFXGround = SFX_PlayX(SND_ROLLSIDEWALK, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            default:
                mSFXGround = SFX_PlayX(SND_CONCRETE, NormalSoundVolume, 0);
                mGroundVol = 100;
                break;
            }
        }
    }
    else if (mSFXGround != 0)
    {
        SFX_Stop(mSFXGround);
        mSFXGround = 0;
    }

    if (mPhysicsState == PHYSICS_IN_AIR || mPhysicsState == PHYSICS_ON_INVISIBLE || mPhysicsState == PHYSICS_IN_HANDPLANT)
    {
        if (mSFXAir == 0)
        {
            Sint32 Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

            if (mPhysicsState == PHYSICS_IN_HANDPLANT) Spd = HandplantSoundSpeed;

            Uint16 NewVol = (Spd * 200) / (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) / 16);
            mSFXAir = SFX_PlayX(SND_WHEELSPIN, (NewVol * 2) / 3, 0);

            Uint16 NewPitch = (Spd * 2048) / SKATER_SPEED_LIMIT(this, FinalSpeedPoints);
            if (NewPitch <= MinWheelPitch) NewPitch = MinWheelPitch;
            if (NewPitch > MaxSoundPitch) NewPitch = MaxSoundPitch;

            mSFXPitch = NewPitch;
            mSFXVol = NewVol;
            SFX_SetVoicePitch(mSFXAir, NewPitch);
        }
        else if (mSFXVol != 0)
        {
            mSFXVol -= mSFXVol >> 5;
            SFX_ModifyVol(mSFXAir, mSFXVol, mSFXVol);
        }
    }
    else if (mSFXAir != 0)
    {
        SFX_Stop(mSFXAir);
        mSFXAir = 0;
    }

    if (mSFXGround != 0)
    {
        Sint32 Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

        Sint32 NewPitch = (Spd * 2048) / SKATER_SPEED_LIMIT(this, FinalSpeedPoints);
        Sint32 NewVol = (Spd * 2024) / (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) / 16);
        NewVol = (NewVol * mGroundVol) / 100;
        SFX_ModifyVol(mSFXGround, NewVol, NewVol);

        if (NewPitch <= MinGroundPitch) NewPitch = MinGroundPitch;
        if (NewPitch > MaxSoundPitch) NewPitch = MaxSoundPitch;

        NewPitch = (NewPitch * mGroundPitch) / 100;
        SFX_SetVoicePitch(mSFXGround, NewPitch);
        mSFXPitch = NewPitch;
        mSFXVol = NewVol;
    }
}

/**
 * Ease the skater's up axis a quarter of the way from the previous normal to
 * the current ground normal (taking it outright once the same normal has been
 * seen 24 times), then rebuild his orthogonal front/right/up basis around it.
 * Nothing changes once the normal has been the same for 25 frames.
 */
void CBruce::OrientToNormal()
{
    VECTOR z1;
    CVector normal;
    CVector x1;

    if (mSameNormal < SettledNormalFrames)
    {
        if (mSameNormal == SettledNormalFrames - 1)
        {
            COPYVEC(normal, mNormal);
        }
        else
        {
            normal.vx = mOldNormal.vx + ((mNormal.vx - mOldNormal.vx) >> 2);
            normal.vy = mOldNormal.vy + ((mNormal.vy - mOldNormal.vy) >> 2);
            normal.vz = mOldNormal.vz + ((mNormal.vz - mOldNormal.vz) >> 2);
        }

        M3dUtils_NormaliseVector(&normal);

        mFront.Set(mRotationMatrix.m[0][2], mRotationMatrix.m[1][2], mRotationMatrix.m[2][2]);

        gte_ldopv1(&mFront);
        gte_ldopv2(&normal);
        gte_op12();
        gte_stlvnl(&x1);
        M3dUtils_NormaliseVector(&x1);

        gte_ldopv1(&normal);
        gte_ldopv2(&x1);
        gte_op12();
        gte_stlvnl(&z1);

        mRight.vx = mRotationMatrix.m[0][0] = x1.vx;
        mRight.vy = mRotationMatrix.m[1][0] = x1.vy;
        mRight.vz = mRotationMatrix.m[2][0] = x1.vz;

        mUp.vx = mRotationMatrix.m[0][1] = normal.vx;
        mUp.vy = mRotationMatrix.m[1][1] = normal.vy;
        mUp.vz = mRotationMatrix.m[2][1] = normal.vz;

        mFront.vx = mRotationMatrix.m[0][2] = z1.vx;
        mFront.vy = mRotationMatrix.m[1][2] = z1.vy;
        mFront.vz = mRotationMatrix.m[2][2] = z1.vz;

        COPYVEC(mOldNormal, normal);
    }
}

/**
 * Two-player collision: when neither skater is bailing and they are within
 * 60 units of each other, compares both velocities with the direction from this
 * skater to the other.  The skater run into from behind bails; in a head-on
 * collision the slower one bails; skaters moving apart are left alone.
 */
void CBruce::HandlePlayerCollisions()
{
    if (GSkater[1] && !mInBail && !mpOtherPlayer->mInBail)
    {
        CVector BetweenPlayers = mpOtherPlayer->mPos - mPos;
        if (BetweenPlayers.Length() < PlayerContactDistance)
        {
            BetweenPlayers = mpOtherPlayer->mPos - mOldPos;
            BetweenPlayers.Normalize();

            Sint32 Direction1 = Mips_CVecDotProd(&mVel, &BetweenPlayers);
            Sint32 Direction2 = Mips_CVecDotProd(&mpOtherPlayer->mVel, &BetweenPlayers);

            if (Direction1 > 0)
            {
                if (Direction2 > 0)
                    mpOtherPlayer->Bail(DefaultBailScript, DO_LIMIT);
                else if (mpOtherPlayer->mVel.Length() > mVel.Length())
                    Bail(DefaultBailScript, DO_LIMIT);
                else
                    mpOtherPlayer->Bail(DefaultBailScript, DO_LIMIT);
            }
            else if (Direction2 <= 0)
            {
                Bail(DefaultBailScript, DO_LIMIT);
            }
        }
    }
}

/** Friction above the base speed. Speeds below which the skater slows down, and stops, and then the
    speed along one axis that is none. */
enum { FastFriction = 100, SlowingSpeed = 16 * ONE, StoppingSpeed = 2 * ONE, StandingSpeed = 16 };

/**
 * Cap the skater's velocity at his top speed, which comes from his speed stat with all its bonuses,
 * and slow him down above his base speed.  When auto-kick is switched off for the player, a slow
 * skater also slows down further and comes to rest.
 */
void CBruce::LimitFinalSpeed()
{
    Sint32 Spd;
    Sint32 AutoKickEnabled;
    Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    if (Spd > SKATER_SPEED_LIMIT(this, FinalSpeedPoints))
    {
        mVel.vx = mVel.vx * (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) >> FRACBITS) / (Spd >> FRACBITS);
        mVel.vy = mVel.vy * (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) >> FRACBITS) / (Spd >> FRACBITS);
        mVel.vz = mVel.vz * (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) >> FRACBITS) / (Spd >> FRACBITS);
        Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
    }

    if (Spd > SKATER_SPEED_LIMIT(this, BaseSpeedPoints))
    {
        mVel.vx -= Mips_FixMul(FastFriction, mVel.vx);
        mVel.vy -= Mips_FixMul(FastFriction, mVel.vy);
        mVel.vz -= Mips_FixMul(FastFriction, mVel.vz);
    }

    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];

    if (AutoKickEnabled == 0)
    {
        /* A slow skater slows down further, and soon stands still. */
        if (Abs(Spd) < SlowingSpeed)
        {
            mVel.vx -= mVel.vx / 32;
            mVel.vy -= mVel.vy / 32;
            mVel.vz -= mVel.vz / 32;
        }

        if (Abs(Spd) < StoppingSpeed)
        {
            mVel.vx -= mVel.vx / 4;
            if (Abs(mVel.vx) < StandingSpeed) mVel.vx = 0;

            mVel.vy -= mVel.vy / 4;
            if (Abs(mVel.vy) < StandingSpeed) mVel.vy = 0;

            mVel.vz -= mVel.vz / 4;
            if (Abs(mVel.vz) < StandingSpeed) mVel.vz = 0;
        }
    }
}

/**
 * Probe the skater's movement segment, from just behind last frame's position,
 * for trigger zones, with this skater as pCurrentPlayer.  His command-point
 * collision flags are reset before the probe and executed flags after it.
 */
void CBruce::CheckForTriggers()
{
    static CVector last_valid;
    static Sint32 unused_count; // Nothing uses it.

    CVector check = mPos - mOldPos;
    if ((check.vx | check.vy | check.vz) != 0)
    {
        SLineInfo LInfo;
        CVector unit;

        last_valid = check;

        Utils_CalcUnit(unit, last_valid);
        CVector old = mOldPos - unit * 16;

        COPYVEC(LInfo.StartCoords, old);
        COPYVEC(LInfo.EndCoords, mPos);
        M3dColij_InitLineInfo(&LInfo);

        LInfo.RecordTriggerZoneHits = 1;

        Trig_ResetCPCollisionFlags(mIndex + 1);
        pCurrentPlayer = this;
        M3dZone_LineToItemNotSCached(&LInfo, 1);
        Trig_ResetCPExecutedFlags(mIndex + 1);
        pCurrentPlayer = 0;
    }
}

/**
 * Constrain the skater's motion while he is bailing.  Horizontal acceleration
 * and jump state are cleared, upward velocity is removed for a limited bail or
 * on an invisible face, and the script-set heavy friction slows him down.
 */
void CBruce::HandleBailStates()
{
    if (!mInBail) return;

    mAcc.vx = 0;
    mAcc.vz = 0;
    mJumpPending = 0;
    mManIsJumping = 0;

    if (mLimitBailVel == DO_LIMIT || mPhysicsState == PHYSICS_ON_INVISIBLE)
    {
        if (mVel.vy < 0) mVel.vy = 0;
    }

    if (mHeavyFriction != 0)
    {
        mVel.vx -= ((mVel.vx / mHeavyFriction) * TimeScale) >> TimeScaleShift;
        mVel.vy -= ((mVel.vy / mHeavyFriction) * TimeScale) >> TimeScaleShift;
        mVel.vz -= ((mVel.vz / mHeavyFriction) * TimeScale) >> TimeScaleShift;
    }

    // The more buttons he presses, the faster the animation gets him up.
    Uint32 LastTime = 0;
    Sint32 Presses = 0;
    Sint32 LastEvent = mEventQueuePos - 1;
    if (LastEvent < 0) LastEvent = MAX_EVENT - 1;
    Sint32 Event = LastEvent;
    while (mEventQueue[Event].Time > XFrames - 20 && Event != mEventQueuePos)
    {
        if (mEventQueue[Event].Time != LastTime && mEventQueue[Event].Button)
        {
            LastTime = mEventQueue[Event].Time;
            Presses++;
        }
        Event--;
        if (Event < 0) Event = MAX_EVENT - 1;
    }
    SetAnimSpeed(AnimationFrameUnit + Presses * (AnimationFrameUnit / 3) / 3);
}

/** How far the walls beside him are looked for, in a bail and otherwise. */
enum { BailSideReach = 70, SideReach = 10 };

/**
 * Probe both sides of the skater (at a wider distance while bailing) and
 * restore the starting position when walls on both sides push him. In a park
 * made in the editor he goes back to the last safe position and turns away.
 */
void CBruce::CheckSideCollisions()
{
    CVector Debounce = mPos;

    Sint32 SideCol = mInBail ? BailSideReach : SideReach;

    if (CheckSide(-1, SideCol, 1))
    {
        if (CheckSide(1, SideCol, 1))
        {
            mPos = Debounce;
            if (GEditedPark)
            {
                mPos = mSafePos;
                RotateHeadingAndVelocity(BoxedInTurn, 1, 0);
            }
        }
    }
    else if (CheckSide(1, SideCol, 1))
    {
        if (CheckSide(-1, SideCol, 1))
        {
            mPos = Debounce;
            if (GEditedPark)
            {
                mPos = mSafePos;
                RotateHeadingAndVelocity(BoxedInTurn, 1, 0);
            }
        }
    }
}





































































































































































































































































































































































































































/** Start a powerslide when the player taps R2 while rolling. */
void CBruce::MaybeCess()
{
    if ((mBrakeMode == BRAKE_NOT || mBrakeMode == BRAKE_END) && !mInBail && !mManual && mAnim != SKATER_ANIM_CESS_SLIDE && mPad->RightTwo.Triggered)
    {
        mPad->RightTwo.Triggered = 0;
        SFX_PlayX(Rnd(128) >= 64 ? SND_180A : SND_180B, NormalSoundVolume, 0);
        Debug_RunAnim(SKATER_ANIM_CESS_SLIDE, __LINE__);
        mCess = 1;
        mManual = 0;
        mBoardShift = 0;
    }
}




































































/**
 * Drop the gaps his physics state breaks, award those made by the rail or
 * manual he is on, and dispatch the state.
 */
void CBruce::HandlePhysicsStates()
{
    Sint32 Cancel = 0;
    if (mInBail) Cancel = -1;

    switch (mPhysicsState)
    {
    case PHYSICS_ON_GROUND:
        if (!mManual)
            Cancel |= SGapTrick::GAP_GROUND_CANCELS;
        else
            Cancel |= SGapTrick::GAP_MANUAL_CANCELS;
        break;
    case PHYSICS_ON_RAIL:
        Cancel |= SGapTrick::GAP_GRIND_CANCELS;
        mGrindTime += FrameTime;
        break;
    case PHYSICS_IN_WALLRIDE: Cancel |= SGapTrick::GAP_WALLRIDE_CANCELS; break;
    case PHYSICS_IN_AIR:
    case PHYSICS_ON_INVISIBLE: Cancel |= SGapTrick::GAP_AIR_CANCELS; break;
    }

    for (Sint32 i = 0; i < MAXGAP; i++)
    {
        if (mGapChecksum[i] && (GapTricks[mGapType[i]].Flags & Cancel)) mGapChecksum[i] = 0;
    }

    if (mPhysicsState == PHYSICS_ON_GROUND)
    {
        if (mManual && mpManualGapTrick)
        {
            if (!mTrickTookOff) Trick_TakeOff();
            Trick_Trick(mpManualGapTrick->Name, -mpManualGapTrick->Score, SpinNone);
            Career_AwardGap(mpManualGapTrick);
            Trig_SendPulse(Trig_GetLinksPointer(mManualGapNode));
            SFX_PlayX(SND_GAP, NormalSoundVolume, 0);
        }
        mpManualGapTrick = 0;
        mpGrindGapTrick = 0;
    }

    if (mPhysicsState == PHYSICS_ON_RAIL && mpGrindGapTrick)
    {
        Trick_Trick(mpGrindGapTrick->Name, -mpGrindGapTrick->Score, SpinNone);
        Career_AwardGap(mpGrindGapTrick);
        SFX_PlayX(SND_GAP, NormalSoundVolume, 0);
        mpGrindGapTrick = 0;
        Trig_SendPulse(Trig_GetLinksPointer(mGrindGapNode));
    }

    if (mAnim != SKATER_ANIM_CESS_SLIDE) mCess = 0;

    switch (mPhysicsState)
    {
    case PHYSICS_ON_GROUND:
        mFramePhysicsState = PHYSICS_ON_GROUND;
        if (!mManual)
        {
            mGrindLean = 0;
            mGrindLeanDir = 0;
            mGrindLeanAcc = 0;
            mGrindTime = 0;
            mNumGrinds = 0;
        }
        mDontStickRail = 0;
        MaybeCess();
        DoOnGroundPhysics();
        DoManualPhysics();
        CheckSideCollisions();

        // Ground that leaves him upside down lets go of him.
        if (mPhysicsState == PHYSICS_ON_GROUND && mUp.vy > 1000 && (mSameNormal >= 5 || XFrames - mLandedTime < 6))
        {
            mpCamera->mCameraMode = CAMERAMODE_INVERTED_AIR;
            StateTransition(PHYSICS_IN_AIR, __LINE__);
            if (mVel.vy < 0) mVel.vy = 0;

            Bail(UpsideDownBailScript, DO_LIMIT);

            mDriftUpright = 40;
        }

        break;

    case PHYSICS_STOPPED:
        MaybeCess();

        DoOnGroundPhysics();

        DoManualPhysics();

        mPos = mOldPos;

        CheckSideCollisions();

        break;

    case PHYSICS_ON_RAIL:
        mFramePhysicsState = PHYSICS_ON_GROUND;

        DoOnRailPhysics();

        break;

    case PHYSICS_IN_HANDPLANT:
        mFramePhysicsState = PHYSICS_ON_GROUND;

        DoHandPlantPhysics();

        break;

    case PHYSICS_IN_FOOTPLANT:
        DoFootPlantPhysics();

        // Fall through to the airborne update in the same frame.
    case PHYSICS_IN_AIR: DoInAirPhysics(); break;

    case PHYSICS_IN_WALLRIDE:
        mFramePhysicsState = PHYSICS_ON_GROUND;

        mDontStickRail = 0;

        DoWallRidePhysics();

        break;

    case PHYSICS_IN_AIR_STICK_TO:
        DoInAirPhysics();

























        if (mPhysicsState == PHYSICS_IN_AIR_STICK_TO)
        {
            if (XFrames - mInAirStickToStart > StickToStateFrames) StateTransition(PHYSICS_IN_AIR, __LINE__);
        }
        break;
    case PHYSICS_ON_INVISIBLE:
        mFramePhysicsState = PHYSICS_IN_AIR;
        DoOnGroundPhysics();
        break;
    }
}
/**
 * Brake while only Down is held on the ground. The skater slows down to a speed that rises with
 * the slope, then stops until Down is let go, unless the ground is steeper than about 48 degrees.
 */
void CBruce::HandleBraking()
{
    enum {
        MinimumBrakeSpeed = 10 * ONE,
        SlowBrakeLimit = 48 * ONE,
        MinimumUpDot = 768,
        BrakeLockoutFrames = 2


    };
    Sint32 DownOnly, BrakeVal, Speed, Angle;
    // A trick script, powerslide, manual or bail releases the skater from the stopped state.
    if (mDoingAScript || mCess != 0 || mManual != 0 || mInBail != 0 || (mPhysicsState != PHYSICS_STOPPED && mPhysicsState != PHYSICS_ON_GROUND))
    {
        if (mPhysicsState == PHYSICS_STOPPED)
        {
            StateTransition(PHYSICS_ON_GROUND, __LINE__);
        }
        mBrakeMode = BRAKE_NOT;
        return;
    }

    DownOnly = 0;
    if ((mPad->Down.Pressed != 0 && mPad->Left.Pressed == 0 && mPad->Right.Pressed == 0) || (mAY > 0 && mAX == 0))
    {
        DownOnly = 1;
    }





    if (mPhysicsState == PHYSICS_STOPPED && !DownOnly)
    {
        StateTransition(PHYSICS_ON_GROUND, __LINE__);
    }

    /* The brake threshold rises with the slope of the surface underfoot. */
    Angle = -(mLastPolyNormal.vy * ONE) >> FRACBITS;
    if (Angle < MinimumUpDot) Angle = MinimumUpDot;

    BrakeVal = ONE - Angle;
    BrakeVal = (BrakeVal * (ONE + ONE / 2)) / 208;
    if (BrakeVal < MinimumBrakeSpeed) BrakeVal = MinimumBrakeSpeed;

    Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));





















    if (mPhysicsState == PHYSICS_ON_GROUND && DownOnly)
    {
        if (BrakeVal < Speed)
        {
            Angle = mAY >> 4;
            if (mAY > 0)
            {
                mVel.vx -= (((mVel.vx * Angle) / 128) * TimeScale) >> TimeScaleShift;
                mVel.vy -= (((mVel.vy * Angle) / 128) * TimeScale) >> TimeScaleShift;
                mVel.vz -= (((mVel.vz * Angle) / 128) * TimeScale) >> TimeScaleShift;
            }
            else
            {
                mVel.vx -= ((mVel.vx >> 4) * TimeScale) >> TimeScaleShift;
                mVel.vy -= ((mVel.vy >> 4) * TimeScale) >> TimeScaleShift;
                mVel.vz -= ((mVel.vz >> 4) * TimeScale) >> TimeScaleShift;
            }
        }
        else if (BrakeVal <= MinimumBrakeSpeed)
        {
            StateTransition(PHYSICS_STOPPED, __LINE__);
            mVel.Set(0, 0, 0);
        }
    }


    // The animation is a slow brake or, from a higher speed or a crouch, a slide. It runs backward
    // when he is slow enough or Down is let go, and then he rolls or crouches. Down has to be let go
    // before the next one starts.
    switch (mBrakeMode)
    {
    case BRAKE_NOT:
        if (!DownOnly)
        {
            return;
        }
        if (BrakeVal < Speed)
        {
            if (mManIsCrouched == 0 && Speed < SlowBrakeLimit)
            {
                if (mAnim != SKATER_ANIM_GET_OFF_BOARD && mAnim != SKATER_ANIM_OFF_BOARD) Debug_RunAnim(SKATER_ANIM_BRAKE_OLD, __LINE__);
                mBrakeMode = BRAKE_FOOTDOWN;
            }

            else
            {
                if (mAnim != SKATER_ANIM_GET_OFF_BOARD && mAnim != SKATER_ANIM_OFF_BOARD) Debug_RunAnim(SKATER_ANIM_BRAKE_SLIDE, __LINE__);
                mBrakeMode = BRAKE_START;
            }
        }
        else
        {
            mBrakeMode = BRAKE_NOT;
        }
        mKickLockout = BrakeLockoutFrames;
        return;
    case BRAKE_START:
        if (!DownOnly || Speed < BrakeVal + mFrame * ONE)
        {
            mAnimFinished = 0;
            mAnimDir = -1;
            Sint32 temp = mStartFrame;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;
            mBrakeMode = BRAKE_RETURN;
            if (DownOnly)
            {
                Sint32 Random = Rnd(128);
                if (Random >= 64)
                    SFX_PlayX(SND_BRAKEA, NormalSoundVolume, 0);
                else
                    SFX_PlayX(SND_BRAKEB, NormalSoundVolume, 0);
                mDust.Reset(mTerrain, DUST_BRAKE);
            }
        }
        mKickLockout = BrakeLockoutFrames;
        return;

    case BRAKE_FOOTDOWN:
        if (!DownOnly || Speed < BrakeVal + mFrame * ONE)
        {
            mAnimFinished = 0;
            mAnimDir = -1;
            Sint32 temp = mStartFrame;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;
            mBrakeMode = BRAKE_FOOTBACK;
            if (DownOnly && mFrame > 4)
            {
                SFX_PlayX(SND_FOOTSLIDE, NormalSoundVolume, 0);
            }
        }
        mKickLockout = BrakeLockoutFrames;

        return;



















    case BRAKE_RETURN:
        if (mAnimFinished != 0)
        {
            if (mManIsCrouched == 0)
                Debug_RunAnim2(SKATER_ANIM_CROUCH, CrouchLoopStart, 0, __LINE__);
            else
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            mBrakeMode = BRAKE_END;
        }
        mKickLockout = BrakeLockoutFrames;
        return;


    case BRAKE_FOOTBACK:
        if (mAnimFinished != 0)
        {
            Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            mBrakeMode = BRAKE_END;
        }
        mKickLockout = BrakeLockoutFrames;
        return;
    case BRAKE_END:
        if (!DownOnly)
        {
            mBrakeMode = BRAKE_NOT;
        }
        return;
    default: return;
    }
}

/** XFrames after which the automatic test leaves a level. */
enum { AutoTestFrames = 100 };

/**
 * Advance the flip angle and consume one requested rotation whenever the
 * angle crosses a full-turn boundary; after the last one the angle and flip
 * speed are cleared.
 */
void CBruce::HandleFlips()
{
    if (mFlipNum != 0)
    {
        Sint32 old = mFlipAngle;
        mFlipAngle += (mFlipSpeed * TimeScale) >> TimeScaleShift;
        if (((mFlipAngle ^ old) & FullTurn) != 0)
        {
            if (--mFlipNum == 0)
            {
                mFlipAngle = 0;
                mFlipSpeed = 0;
            }
        }
    }
}

/**
 * End the game when the skater's play time runs out.  Free skate has no
 * timer; in auto-test the run quits after AutoTestFrames, and a career
 * competition plays its end sound before Game_Over is called.  Only acts while
 * GState is zero.
 */
void CBruce::HandleTimer()
{
    if (GGame != GAME_PRACTICE && GGame != GAME_MULTI_FREE_SKATE)
    {
        Sint32 ticks;

        if (GAutoTest)
            ticks = AutoTestFrames - XFrames;
        else
            ticks = mPlayTime - XFrames;

        if (ticks < 0 && GState == 0)
        {
            if (GAutoTest)
            {
                EndCode = ENDCODE_PLAYERQUIT;
            }
            else
            {
                if (GGame == GAME_CAREER)
                {
                    if (Levels[GLevel].isCompetition != 0) SFX_PlayX(SND_BUZZER, NormalSoundVolume, 0);
                }
                // A game of tag waits for the end of a trick.
                if (GGame != GAME_TAG || (pTag_It->mPhysicsState == PHYSICS_ON_GROUND && !pTag_It->mManual)) Game_Over();
            }
        }
    }
}






































































/**
 * Let L2 switch him to the nose of the board and back while he rolls. Leaving
 * the ground, bailing, a manual or a powerslide ends the stance.
 */
void CBruce::HandleNollie()
{
    if (mOldPhysicsState == mPhysicsState && (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED))
    {
        mJustNollied = 0;
        mFakieOllie = 0;
    }

    if ((mPhysicsState != PHYSICS_ON_GROUND && mPhysicsState != PHYSICS_STOPPED) || mInBail || mManual || mAnim == SKATER_ANIM_CESS_SLIDE)
    {
        mNollieState = 0;
        mBoardShift = 0;
    }
    else if (mPad->LeftTwo.Triggered)
    {
        mNollieState ^= 1;
        if (mManIsCrouched)
            Debug_RunAnim(SKATER_ANIM_CROUCHED_NOLLIE_STANCE, __LINE__);


        else
            Debug_RunAnim(SKATER_ANIM_NOLLIE_STANCE, __LINE__);
        if (!mNollieState)
        {
            Sint32 temp = mFrame;

            mFrame = mTargetFrame;

            mTargetFrame = temp;

            mAnimDir = -mAnimDir;

            mBoardShift = 0;
        }
    }

    mPad->LeftTwo.Triggered = 0;
}

/** Drop he survives with the lowest landing stat. */
enum { NormalMaxDrop = 963 };

/** Lengths and places of the probes for something above the skater and beside him while he leans. */
enum { HeadProbeHeight = 60, LeanProbeHeight = 100, LeanContactDistance = 60 };

/** How upright the skater is where his last upright height is remembered. */
enum { UprightDot = 3800 };




























/**
 * Run one frame of the skater: timers, input, tricks and braking, then the state
 * he is in, collisions, a safe move to his new position, and his next velocity.
 */
void CBruce::DoPhysics()
{
    mDust.Update(this);
    WorldUp.vy = -ONE;
    WorldUp.vx = 0;
    WorldUp.vz = 0;
    // The gravity in the air is 130 times that of the trick.
    Sint32 Scale = mTrickGravity * 64;
    Scale += mTrickGravity;
    Scale *= 2;
    mAirGravity.Set(0, Scale, 0);

    if (mPhysicsState == PHYSICS_ON_INVISIBLE) mAirGravity.vy = mAirGravity.vy * (10000 + GetStat(STATS_HANGTIME) * -20) / 10000;

    if (Career_GetCheat(CHEAT_SIM)) mAirGravity.vy = mAirGravity.vy * SimGravity / 100;

    if (Career_GetCheat(CHEAT_MOON_PHYSICS)) mAirGravity.vy /= 2;
    if (Cheat_DoubleMoon) mAirGravity.vy /= 4;

    mMaxDrop = NormalMaxDrop;
    Scale = 10000 + GetStat(STATS_LANDING) * 70;
    mMaxDrop = mMaxDrop * Scale / 10000;

    // Three countdowns that stop at zero.
    if (mWasAir != 0)
    {
        mWasAir -= AirReachStep;
        if (mWasAir < 0) mWasAir = 0;
    }

    if (mMagicPoints != 0)
    {
        mMagicPoints -= 2;
        if (mMagicPoints <= 0) mMagicPoints = 0;
    }

    if (mMagicTime != 0)
    {
        mMagicTime -= 2;
        if (mMagicTime <= 0) mMagicTime = 0;
    }

    /* mJustUp holds the frame on which Up (or the stick pushed up) started
       being held on its own, and is cleared when it is let go. */
    if ((mPad->Up.Pressed != 0 || mAY < -ANALOGTRICKZONE) && mPad->Left.Pressed == 0 && mPad->Right.Pressed == 0 && Abs(mAX) < 50)
    {
        if (mJustUp == 0) mJustUp = XFrames;
    }
    else
        mJustUp = 0;

    mLastVel = mVel;
    BaddyCollisionCheck = 1;

    BulletCollisionCheck = 0;

    Trick_PlayerInit(0);

    HandleTimer();

    HandleFlips();

    FRUVectorsFromRotMatrix();
    HandleSpin();

    if (mPhysicsState != PHYSICS_IN_AIR)
    {
        mIgnoreCar = 0;

        mDriftUpright = 0;
    }

    mAcc.vx = mAcc.vy = mAcc.vz = 0;

    HandleKick();

    HandleJump();

    if (mPhysicsState != PHYSICS_IN_WALLRIDE)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_WALLRIDE_LEFT:
        case SKATER_ANIM_WALLRIDE_RIGHT:
            if (mPhysicsState == PHYSICS_ON_GROUND)
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            else
                Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
            break;
        }
    }

    HandleTricksNew();

    HandleBraking();






    if (mAnimFinished != 0)
    {
        switch (mAnim)
        {
        case 11:
        case SKATER_ANIM_FLAIL_HIT_BACK:
            if (mManIsCrouched != 0)
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);


            else
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            break;
        }
    }

    /* Remember last frame's state, rotation and positions before this frame
       changes them. */
    mOldPhysicsState = mPhysicsState;
    mOldRotationMatrix = mRotationMatrix;
    mOldPos2 = mOldPos;
    mOldPos = mPos;

    HandleContinuousSounds();

    // Crouching raises the kick speed limit. Upright it falls by only 1/4096 of a unit in each frame.
    if (mManIsCrouched != 0)
    {
        mMaxKickSpeed = SKATER_SPEED_LIMIT(this, FastKickSpeedPoints);
    }
    else if (mMaxKickSpeed > SKATER_SPEED_LIMIT(this, KickSpeedPoints))
    {
        --mMaxKickSpeed;
    }

    if (mSpeedBoost != 0)
    {
        Sint32 NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
        if (NewMag > 0)
        {
            mAcc.vx += mVel.vx / (NewMag >> FRACBITS);
            mAcc.vy += mVel.vy / (NewMag >> FRACBITS);
            mAcc.vz += mVel.vz / (NewMag >> FRACBITS);
        }
        mSpeedBoost--;
    }

    /* Make sure there is ground under the skater's current position, falling
       back to his safe position if there is not. */
    UberFrig(this, mPos, "restart at start of main physics loop");

    mSafePos = mPos;

    if (mInBail == 0) BoardOn();

    if (mInBail != 0 && mAnim == SKATER_ANIM_FALLBACK && mFrame == HeadBloodAtFrame[mSkaterType])
    {
        BloodSplat(SKATER_HEAD_BLOOD_HOOK, DefaultBloodSplatLimit);
        mDust.Reset(mTerrain, DUST_BAIL);
    }

    if (mFrozen == 0)
    {
        HandlePhysicsStates();

        HandleBailStates();
    }

    if (mPhysicsState != PHYSICS_ON_GROUND)
    {
        mManual = 0;
    }
    else if (mManual == 0)
    {
        mManualTime = 0;
        mManualLeanDir = 0;
        mManualLeanAcc = 0;
        mManualLean = 0;
        mManualCheese = 0;
    }

    if (GGame != GAME_TAG || TagMode != TAG_PLAYING)
        HandlePlayerCollisions();
    else
        Tag_CheckCollisions(this);

    if ((mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED) && !Cheat_30)
    {
        Sint32 OldBul = BulletCollisionCheck;
        BulletCollisionCheck = 1;
        if (mUp.vx != 0 || mUp.vz != 0)
        {
            SLineInfo line_info;

            line_info.StartCoords.vx = mPos.vx;
            line_info.StartCoords.vy = mPos.vy;
            line_info.StartCoords.vz = mPos.vz;
            line_info.EndCoords.vx = line_info.StartCoords.vx + mUp.vx * HeadProbeHeight;
            line_info.EndCoords.vy = line_info.StartCoords.vy + mUp.vy * HeadProbeHeight;
            line_info.EndCoords.vz = line_info.StartCoords.vz + mUp.vz * HeadProbeHeight;

            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);

            if (line_info.pItem != 0)
            {
                mUp.vx = 0;
                mUp.vy = -ONE;
                mUp.vz = 0;

                M3dUtils_NormaliseVector(&mFront);
                M3dUtils_NormaliseVector(&mUp);

                gte_ldopv1(&mFront);
                gte_ldopv2(&mUp);
                gte_op12();
                gte_stlvnl(&mRight);

                M3dUtils_NormaliseVector(&mRight);

                gte_ldopv1(&mUp);
                gte_ldopv2(&mRight);
                gte_op12();
                gte_stlvnl(&mFront);

                RotMatrixFromFRUVectors();
                ReflectHeadingVelocityInPlane(line_info.Normal, EighthTurn);

                mSameNormal = 0;
            }
        }

        if (mAnimLeanAngle != 0 && !Cheat_30)
        {
            Sint32 MaxFrame = 0;
            switch (mAnim)
            {
            case SKATER_ANIM_CROUCH_TURN_LEFT:
            case SKATER_ANIM_CROUCH_TURN_RIGHT:
                MaxFrame = CrouchedPositiveLeanFrames;
                if (mAnimLeanAngle < 0) MaxFrame = -CrouchedPositiveLeanFrames;
                break;
            case SKATER_ANIM_TURN_LEFT:
            case SKATER_ANIM_TURN_RIGHT:
                MaxFrame = StandingLeanFrames;
                if (mAnimLeanAngle < 0) MaxFrame = -StandingLeanFrames;
                break;
            }

            if (MaxFrame != 0)
            {
                Sint32 reach = (mFrame * MAX_LEAN_DIST) / MaxFrame;
                SLineInfo line_info;
                line_info.StartCoords.vx = mPos.vx + mUp.vx * LeanProbeHeight;
                line_info.StartCoords.vy = mPos.vy + mUp.vy * LeanProbeHeight;
                line_info.StartCoords.vz = mPos.vz + mUp.vz * LeanProbeHeight;
                line_info.EndCoords = line_info.StartCoords;
                line_info.EndCoords.vx += mRight.vx * -reach;
                line_info.EndCoords.vy += mRight.vy * -reach;
                line_info.EndCoords.vz += mRight.vz * -reach;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItemNotSCached(&line_info, 1);

                if (line_info.pItem != 0)
                {
                    mFrame = Abs((line_info.Distance * MaxFrame) / MAX_LEAN_DIST);

                    if (line_info.Distance < LeanContactDistance)
                    {
                        mPos.vx += line_info.Normal.vx * 2;
                        mPos.vy += line_info.Normal.vy * 2;
                        mPos.vz += line_info.Normal.vz * 2;
                    }
                }
            }
        }
        BulletCollisionCheck = OldBul;
    }

    if (!Cheat_30 && mOnRail == 0 && mPhysicsState != PHYSICS_IN_HANDPLANT)
    {
        Sint32 x = mPos.vx;
        Sint32 y = mPos.vy;
        Sint32 z = mPos.vz;
        mPos = mOldPos;
        MoveOriginTo(x, y, z);
    }

    if (mPhysicsState != PHYSICS_IN_HANDPLANT) HandleStickToRail();

    Sint32 Fall = mPos.vy - mOldPos.vy;
    if (mPhysicsState == PHYSICS_IN_AIR && Fall > 0 && mFramePhysicsState == PHYSICS_ON_GROUND)
    {
        mFallenDist += Fall;
        mHeightAboveGround -= Fall;
    }
    else
    {
        mFallenDist = 0;
    }

    CheckForTriggers();

    switch (mPhysicsState)
    {
    case PHYSICS_IN_AIR:
    case PHYSICS_ON_INVISIBLE:
    case PHYSICS_IN_AIR_STICK_TO:
        if (mAirTime == 0) mAirTime = XFrames;
        break;
    default:
        mAirTime = 0;
        mTrickGravity = DefaultTrickGravity;
        for (Sint32 i = 0; i < 3; i++)
            mRotateTotal[i] = 0;
        break;
    }

    if (mUp.vy < -UprightDot)
    {
        mLastFlatTime = Xblanks;
        mLastFlatY = mPos.vy;
    }
    if (mPhysicsState == PHYSICS_ON_GROUND) mLastGroundY = mPos.vy;

    if (mFrozen == 0)
    {
        mVel += ((mAcc * TimeScale) >> TimeScaleShift);
        LimitFinalSpeed();
    }
    else
    {
        mAcc.vx = mAcc.vy = mAcc.vz = 0;
    }

    HandleNollie();
    mMoveEvenIfLaterCollision = 0;
}
