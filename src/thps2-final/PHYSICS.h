#ifndef PHYSICS_INC_H
#define PHYSICS_INC_H

#include "TYPES.h"
#include <LIBGTE.H>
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
extern Uint32 *Face_pFace;

/** Downward acceleration applied to gravity-driven gameplay objects. */
extern CVector WorldGravity;

/** Give the skaters the size and the skills of children, who hardly ever bail. */
extern Sint32 Cheat_Kids;

/** Optional stat value applied in place of the active skater statistics. */
extern Sint32 Cheat_StatsOverride;

/** Cheat_StatsOverride with every stat at its best. */
enum { FullStatsOverride = 10 };

/** CBruce::mTrickGravity unless a trick changes it. */
enum { DefaultTrickGravity = 100 };

/** Lean in a grind or a manual from which the skater falls. */
enum { BalanceLimit = 4000 };

/** The skater stays 30 units off the surface. */
enum { GROUND_OFFSET = 30 };

/** The skater rides 25 units above the rail. Sparks start at rail height. */
enum { RAIL_OFFSET = 25 * ONE };

/** Even weaker gravity than with the moon physics cheat. */
extern Sint32 Cheat_DoubleMoon;

/** Leave out shadows and most probes, for speed. */
extern Sint32 Cheat_30;

/** The skater flies with a jet pack. */
extern Sint32 Cheat_JetPack;

/** Load the GTricks tables if absent; return 1 when this call loaded them. */
Sint32 EnsureGTricksLoaded(void);

/** The table that starts a number of bytes into the loaded trick file. */
#define TrickTable(offset) ((Sint16 *)(GTricks + (offset)))

/** Play the sound of the board popping off a kind of ground. */
void Ollie_Sound(Sint32 Terrain);

/** Play the sound of the wheels landing on a kind of ground. */
void Land_Sound(Sint32 Terrain);

/** Release the GTricks tables. */
void UnloadGTricks(void);

/** Fill the list of extra animations with those the selected skaters' tricks need. */
void ExtraAnims_AddSkatersAnims(void);

/** Empty the list of extra animations. */
void ExtraAnims_Reset(void);

/** Add an animation to the list of extra animations. */
void ExtraAnims_Add(Sint16 Anim);

/** Test whether an animation is on the list of extra animations. */
Sint32 ExtraAnims_There(Sint16 Anim);

/** Meant to return the angle whose cosine is a; always returns 0. */
Sint32 arccos(Sint32 a);

#endif // PHYSICS_INC_H
