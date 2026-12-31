#ifndef PLAYERSELECT_DATA_H
#define PLAYERSELECT_DATA_H

#include "TYPES.h"

/** Bitmap and place of one icon of the skater selection. */
struct ICON_INFO
{
    char *Name;
    Sint32 x;
    Sint32 y;
    /** Added to the place in the large window. */
    Sint32 fullOffsetX;
    Sint32 fullOffsetY;
};

/** Most players a multiplayer game can have. */
enum { MAX_MULTIPLAYER = 8 };

/** Selected skaters for the current multiplayer setup. */
extern Sint32 MultiPlayerList[MAX_MULTIPLAYER];

/** Costumes of the selected skaters. */
extern Sint32 MultiPlayerCostume[MAX_MULTIPLAYER];

/** Return the name of the model of a skater in his first costume. */
char *GetPSXName(Sint32 skater);
/** Return the name of the model of a skater in a costume, and of its smaller form for two players. */
char *GetPSXName(Sint32 skater, Sint32 costume);
char *GetPSXName2(Sint32 skater, Sint32 costume);

/** Icons of the skater selection, defined by PLAYERSELECT.cpp. */
extern ICON_INFO mIconInfo[7];

#endif // PLAYERSELECT_DATA_H
