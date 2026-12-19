// Public display-buffer and frame-submission interface.

#ifndef DB_INC_H
#define DB_INC_H

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

/**
 * Owns one display environment, its ordering tables, and polygon buffer.
 */
struct SDoubleBuffer {
    DRAWENV Draw;
    DISPENV Disp;
    int Visible;
    int RenderNow;
    int Rendering;
    int FlipNow;
    int LastVblanks;
    unsigned int *PanelOT;
    unsigned int *OrderingTable;
    unsigned int *ViewportOT;
    int Top;
    RECT Window;
    DR_AREA Clip;
    unsigned char *Polys;
};

/** Each viewport gets its own depth range after the two panel entries. */
enum {
    DbScreenWidth = 512,
    DbScreenHeight = 240,
    DbPanelEntries = 2,
    DbViewportEntries = 4096
};

/** Packed clear colour installed in both display-buffer draw environments. */
extern unsigned int Db_SkyColor; // 0x800DA324

/** Current write cursor in the active polygon command buffer. */
extern unsigned int *pPoly; // 0x800DA344

int Db_OTSize(void);
void Db_UpdateSky(void);
void Db_Vblank(void);
void Db_WaitRender(void);
void Db_Render(void);
void Db_InitAtStart(void);
void Db_Reset(void);
void Db_Init(void);
void Db_FlipClear(void);
void Db_DisplayDraw(void);

#endif // DB_INC_H
