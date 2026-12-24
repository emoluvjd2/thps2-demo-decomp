#ifndef PLAYERSELECT_DATA_H
#define PLAYERSELECT_DATA_H

#include "TYPES.h"

/** One skater-select icon's resource name, placement and spool state. */
struct ICON_INFO {
    char *Name;
    Sint32 x;
    Sint32 y;
    Sint32 fullOffsetX;
    Sint32 fullOffsetY;
    Sint32 mHide;
    Sint32 mSpoolID;
};

/** Selected skaters for the current multiplayer setup. */
extern Sint32 MultiPlayerList[8];

#endif // PLAYERSELECT_DATA_H
