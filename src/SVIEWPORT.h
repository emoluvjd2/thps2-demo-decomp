#ifndef SVIEWPORT_INC_H
#define SVIEWPORT_INC_H

#include "TYPES.h"

/** Render viewport bounds and projection parameters. */
struct SViewport {
    u16 xR;
    u16 yB;
    u16 xL;
    u16 yT;
    u16 Hither;
    u16 Yon;
    u16 TanHalf;
    u16 Zoom;
    u16 xC;
    u16 yC;
};

/** Viewport selected for the active render pass. */
extern SViewport *pCurrentViewport;

#endif // SVIEWPORT_INC_H
