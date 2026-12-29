#ifndef PLAYERSELECT_DATA_H
#define PLAYERSELECT_DATA_H

#include "TYPES.h"

/** Bitmap, place and spool state of one icon of the skater selection. */
struct ICON_INFO {
    char *Name;
    Sint32 x;
    Sint32 y;
    /** Added to the place in the large window. */
    Sint32 fullOffsetX;
    Sint32 fullOffsetY;
    Sint32 mHide;
    Sint32 mSpoolID;
};

/** Most players a multiplayer game can have. */
enum { MAX_MULTIPLAYER = 8 };

/** Selected skaters for the current multiplayer setup. */
extern Sint32 MultiPlayerList[MAX_MULTIPLAYER];

#endif // PLAYERSELECT_DATA_H
