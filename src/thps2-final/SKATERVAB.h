// The sound bank of the skaters in a level.
#ifndef SKATERVAB_INC_H
#define SKATERVAB_INC_H

#include "TYPES.h"
#include "MAIN.h"
#include "STATS.h"
#include "PLAYERS.h"

/** Return the sound bank for the level's skaters: one for two players, one for a woman and one for a man. */
inline char *Skater_GetVab(void)
{
    if (GNumberOfPlayers == 2) return "skate2p.vab";
    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_WOMAN) return "skate2g.vab";
    return "skate2.vab";
}

#endif // SKATERVAB_INC_H
