#ifndef PHYSICS_INC_H
#define PHYSICS_INC_H

#include "TYPES.h"
#include "CVECTOR.h"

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

/** Optional stat value applied in place of the active skater statistics. */
extern Sint32 Cheat_StatsOverride;

/** Load the GTricks tables if absent; return 1 when this call loaded them. */
Sint32 EnsureGTricksLoaded(void);

/** Release the GTricks tables. */
void UnloadGTricks(void);

/** Rebuild the extra-animation table from the selected skaters' tricks. */
void ExtraAnims_AddSkatersAnims(void);

/** Meant to return the angle whose cosine is a; always returns 0. */
Sint32 arccos(Sint32 a);

#endif // PHYSICS_INC_H
