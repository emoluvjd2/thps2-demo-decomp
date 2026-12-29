#ifndef PHYSICS_INC_H
#define PHYSICS_INC_H

#include "TYPES.h"
#include "CVECTOR.h"
#include "MAIN.h"

/** Player-one multiplayer results. */
extern Sint32 GWins1;
extern Sint32 GLosses1;
extern Sint32 GStreak1;
extern Sint32 GHighTags1;

/** Player-two multiplayer results. */
extern Sint32 GWins2;
extern Sint32 GLosses2;
extern Sint32 GStreak2;
extern Sint32 GHighTags2;

/** Flags of the face hit by the last line check, set by GetFaceFlags. */
extern Sint32 Face_Air;
extern Sint32 Face_Skateable;
extern Sint32 Face_WallRide;
extern Sint32 Face_Visible;
extern Sint32 Face_Terrain;

/** Downward acceleration applied to gravity-driven gameplay objects. */
extern CVector WorldGravity;

/** Value that stands in for every stat of the skaters while it is not zero. */
extern int Cheat_StatsOverride;

/** CBruce::mTrickGravity unless a trick changes it. */
enum { DefaultTrickGravity = 100 };

/** Lean in a grind or a manual from which the skater falls. */
enum { BalanceLimit = 4000 };

/**
 * Points of a skater for one stat: his own, those of his board, and three more
 * while his special meter is full or the fire cheat is on.
 */
#define SKATER_POINTS(skater, stat, boardStat) \
    (Stats[(skater)->mSkaterType].stat \
     + (((skater)->mMagicTime != 0 || Cheat_Fire != 0) ? 3 : 0) \
     + (skater)->mpBoardStats->boardStat)

/** The points of a skater for one stat, or the value that stands in for them. */
#define SKATER_STAT(skater, stat, boardStat) \
    (Cheat_StatsOverride != 0 ? Cheat_StatsOverride : SKATER_POINTS(skater, stat, boardStat))

/** Points added to a skater's speed stat for each kind of speed limit. */
enum {
    KickSpeedPoints = 17,
    FastKickSpeedPoints = 22,
    BaseSpeedPoints = 39,
    FinalSpeedPoints = 50
};

/** A speed limit of a skater: the speed stat plus some points, scaled by 45/28. */
#define SKATER_SPEED_LIMIT(skater, base) \
    (((SKATER_STAT(skater, Speed, speed) + (base)) << FRACBITS) * 45 / 28)

/** Load the GTricks tables if absent; return 1 when this call loaded them. */
Sint32 EnsureGTricksLoaded(void);

/** The table that starts a number of bytes into the loaded trick file. */
#define TrickTable(offset) ((Sint16 *)((Uint8 *)GTricks + (offset)))

/** Release the GTricks tables. */
void UnloadGTricks(void);

/** Rebuild the extra-animation table from the selected skaters' tricks. */
void ExtraAnims_AddSkatersAnims(void);

/** Meant to return the angle whose cosine is a; always returns 0. */
Sint32 arccos(Sint32 a);

#endif // PHYSICS_INC_H
