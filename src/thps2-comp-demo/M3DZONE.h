#ifndef M3DZONE_INC_H
#define M3DZONE_INC_H

#include "TYPES.h"

/** Layout shared by the editor's zone writer and the collision grid reader. */
enum M3dZoneLayout {
    /** The most cells of a zone along each side. */
    ZONE_MAXZONESIZE = 20,
    /** Words of a cell's record in the file that the game skips. */
    ZONE_RESERVED_WORDS = 2
};

struct SLineInfo;

/** Clears one environment collision zone and its spatial grid. */
void M3dZone_FreePSX(Sint32 EnvIndex);

/** Initializes the environment collision-zone system. */
void M3dZone_Init(void);

/** Find the first item hit by a line, with the stack in the scratchpad meanwhile. */
Sint32 M3dZone_LineToItem(SLineInfo *pInfo, Sint32 CheckEnviroObs);

/** Find the first item hit by a line without moving the stack to the scratchpad. */
Sint32 M3dZone_LineToItemNotSCached(SLineInfo *pInfo, Sint32 CheckEnviroObs);

/** Installs a packed spatial collision grid for one environment. */
void M3dZone_SetZone(Sint32 EnvIndex, Uint32 *pPack);

#endif // M3DZONE_INC_H
