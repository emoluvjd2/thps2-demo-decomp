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

/** Icons of the skater selection, defined by MAIN.cpp. */
extern ICON_INFO mIconInfo[7];

#endif // PLAYERSELECT_DATA_H
