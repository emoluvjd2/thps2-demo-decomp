#ifndef SVIEWPORT_INC_H
#define SVIEWPORT_INC_H

#include "TYPES.h"

/** Nearest and farthest depth that a viewport usually shows. */
enum { DefaultHither = 10, DefaultYon = 30000 };

/**
 * TanHalf, the tangent of half the angle across a view: of the whole screen, of
 * one half of it, and of a model that is shown beside a menu.
 */
enum { FullViewTanHalf = 3413, SplitViewTanHalf = 2275, ModelViewTanHalf = 1706, SmallModelViewTanHalf = 873 };

/** Zoom without magnification. */
enum { UnitZoom = 256 };

/** Render viewport bounds and projection parameters. */
struct SViewport
{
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

/** The first player's part of the screen when it is split across, defined by MAIN.cpp. */
extern SViewport TopViewport;
extern SViewport TopLeftViewport;

#endif // SVIEWPORT_INC_H
