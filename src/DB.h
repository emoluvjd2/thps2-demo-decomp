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
    s32 Visible;
    s32 RenderNow;
    s32 Rendering;
    s32 FlipNow;
    s32 LastVblanks;
    u32 *PanelOT;
    u32 *OrderingTable;
    u32 *ViewportOT;
    s32 Top;
    RECT Window;
    DR_AREA Clip;
    u8 *Polys;
};

#include "DBAPI.h"

#endif // DB_INC_H
