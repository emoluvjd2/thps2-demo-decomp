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
struct SDoubleBuffer
{
    DRAWENV Draw;
    DISPENV Disp;
    /** Nonzero while the buffer is on the screen. */
    Sint32 Visible;
    /** The frame is built and waits for the GPU. */
    Sint32 RenderNow;
    /** The GPU is drawing the frame. */
    Sint32 Rendering;
    /** The frame is drawn and waits for a vertical blank. */
    Sint32 FlipNow;
    /** Vertical blank the buffer was last shown at. */
    Sint32 LastVblanks;
    /** The whole ordering table. It starts with the entries of the panels. */
    Uint32 *PanelOT;
    /** The part of the ordering table for the views. */
    Uint32 *OrderingTable;
    Uint32 *ViewportOT;
    /** First line of the buffer in video memory. */
    Sint32 Top;
    RECT Window;
    DR_AREA Clip;
    Uint8 *Polys;
};

#include "DBAPI.h"

#endif // DB_INC_H
