#ifndef PLAYERSELECT_DATA_H
#define PLAYERSELECT_DATA_H

#include "TYPES.h"

/** One skater-select icon's resource name, placement and spool state. */
struct ICON_INFO {
    char *Name;
    s32 x;
    s32 y;
    s32 fullOffsetX;
    s32 fullOffsetY;
    s32 mHide;
    s32 mSpoolID;
};

/** Selected skaters for the current multiplayer setup. */
extern s32 MultiPlayerList[8];

#endif // PLAYERSELECT_DATA_H
