// GPU double-buffer layout for code that accesses its fields.

#ifndef DB_INC_H
#define DB_INC_H

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

/**
 * Owns one display environment, its ordering tables, and polygon buffer.
 */
struct SDoubleBuffer {
    DRAWENV Draw;
    DISPENV Disp;
    Sint32 Visible;
    Sint32 RenderNow;
    Sint32 Rendering;
    Sint32 FlipNow;
    Sint32 LastVblanks;
    Uint32 *PanelOT;
    Uint32 *OrderingTable;
    Uint32 *ViewportOT;
    Sint32 Top;
    RECT Window;
    DR_AREA Clip;
    Uint8 *Polys;
};

#include "DBAPI.h"

#endif // DB_INC_H
