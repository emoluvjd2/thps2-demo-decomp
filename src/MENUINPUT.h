#ifndef MENUINPUT_H
#define MENUINPUT_H

#include "TYPES.h"

/** Directions a menu understands. */
enum EMenuPress
{
    PressNone = -1,
    PressLeft = 0,
    PressRight = 1,
    PressUp = 2,
    PressDown = 3
};

/** Read a direction from the first pad and consume it. */
Sint32 Menu_GetPress(void);

#endif // MENUINPUT_H
