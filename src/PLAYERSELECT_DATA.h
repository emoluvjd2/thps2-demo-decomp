#ifndef PLAYERSELECT_DATA_H
#define PLAYERSELECT_DATA_H

/** One skater-select icon's resource name, placement and spool state. */
struct ICON_INFO {
    char *Name;
    int x;
    int y;
    int fullOffsetX;
    int fullOffsetY;
    int mHide;
    int mSpoolID;
};

/** Selected skaters for the current multiplayer setup. */
extern int MultiPlayerList[8];

#endif // PLAYERSELECT_DATA_H
