#ifndef SVIEWPORT_INC_H
#define SVIEWPORT_INC_H

#include "TYPES.h"

/** Render viewport bounds and projection parameters. */
struct SViewport {
    Uint16 xR;
    Uint16 yB;
    Uint16 xL;
    Uint16 yT;
    Uint16 Hither;
    Uint16 Yon;
    Uint16 TanHalf;
    Uint16 Zoom;
    Uint16 xC;
    Uint16 yC;
};

/** Viewport selected for the active render pass. */
extern SViewport *pCurrentViewport;

#endif // SVIEWPORT_INC_H
