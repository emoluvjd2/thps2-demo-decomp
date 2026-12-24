#ifndef M3DZONE_INC_H
#define M3DZONE_INC_H

#include "TYPES.h"

/** Layout shared by the editor's zone writer and the collision grid reader. */
enum M3dZoneLayout
{
    M3dZoneGridDimension = 20,
    M3dZoneReservedWords = 2
};

struct SLineInfo;

/** Clears one environment collision zone and its spatial grid. */
void M3dZone_FreePSX(Sint32 EnvIndex);

/** Initializes the environment collision-zone system. */
void M3dZone_Init(void);

/** Runs M3dZone_LineToItemNotSCached with the stack in scratchpad RAM. */
Sint32 M3dZone_LineToItem(SLineInfo *pInfo, Sint32 CheckEnviroObs);

/** Tests a line against the environment zones on the current stack. */
Sint32 M3dZone_LineToItemNotSCached(SLineInfo *pInfo, Sint32 CheckEnviroObs);

/** Installs a packed spatial collision grid for one environment. */
void M3dZone_SetZone(Sint32 EnvIndex, Uint32 *pPack);

#endif // M3DZONE_INC_H
