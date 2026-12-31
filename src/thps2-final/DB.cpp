// Double-buffered display setup and GPU frame submission.

#include "TYPES.h"
#include "PDOUBLEBUFFER.h"
#include "POLYBUFFERSIZE.h"
#include "DOUBLEBUFFER.h"
#include "GLEVEL.h"
#include "M3DINIT.h"
#include "STATS.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBAPI.H>
#include "MAIN.h"
#include "M3DASM_FLAT.h"
#include "MEM.h"

/** Nonzero while a background image replaces the clear color. */
Sint32 Db_Background = 0;
/** Color the screen is cleared to, 0xRRGGBB, or DbNoClear. */
Uint32 Db_SkyColor = 0;
/** Bytes in the polygon buffer of each screen. */
Sint32 POLYBUFFERSIZE = 0;
/** Number of entries in the current ordering table. */
Sint32 CurrentOTSize = 0;
/** The display buffer being built. */
SDoubleBuffer *pDoubleBuffer;
/** The display buffer not being built. */
SDoubleBuffer *pOtherBuffer;
/** Nothing uses this. */
Uint32 *OrderingTable;
/** Where the next polygon of the frame goes. */
Uint32 *pPoly;
/** The display buffer Db_WaitRender waits on. */
SDoubleBuffer *pVB;

#include "DB.h"
#include "ORDERINGTABLE.h"

/** Number of screens, the most lines that ClearImage2 clears at once, and the least size of a polygon buffer. */
enum {
    DbBufferCount = 2,
    DbMaxClearHeight = 511,
    DbBasePolyBufferSize = 95 * 1024,
    /** More panel entries, for screens that sort their panels. */
    DbLongPanelEntries = 202
};

/** The two GPU display buffers, initialized before the first frame is built. */
SDoubleBuffer DoubleBuffer[DbBufferCount] = {{0}};

/**
 * Return the active ordering-table depth.
 *
 * @return Number of entries in each display ordering table.
 */
Sint32 Db_OTSize(void)
{
    return CurrentOTSize;
}

/**
 * Apply Db_SkyColor to both drawing environments.
 *
 * DbNoClear disables background clearing; any other value enables it and
 * clears to that 0xRRGGBB color.
 */
void Db_UpdateSky(void)
{
    if (Db_SkyColor == DbNoClear)
    {
        DoubleBuffer[0].Draw.isbg = 0;
        DoubleBuffer[1].Draw.isbg = 0;
    }
    else
    {
        DoubleBuffer[0].Draw.isbg = 1;
        setRGB0(&DoubleBuffer[0].Draw, Db_SkyColor >> 16, Db_SkyColor >> 8, Db_SkyColor);
        DoubleBuffer[1].Draw.isbg = 1;
        setRGB0(&DoubleBuffer[1].Draw, Db_SkyColor >> 16, Db_SkyColor >> 8, Db_SkyColor);
    }
}

/**
 * Complete any finished GPU submissions and mark their buffers ready to flip.
 */
void Db_CallBack(void)
{
    if (DoubleBuffer[0].Rendering == 0 && DoubleBuffer[1].Rendering == 0)
    {
        return;
    }

    // A non-blocking synchronization check leaves busy submissions untouched.
    if (DrawSync(1) != 0)
    {
        return;
    }

    for (Sint32 i = 0; i < DbBufferCount; i++)
    {
        if (DoubleBuffer[i].Rendering != 0)
        {
            DoubleBuffer[i].Rendering = 0;
            DoubleBuffer[i].FlipNow = 1;
        }
    }
}

/**
 * Flip ready buffers and begin eligible GPU submissions during vertical blank.
 * Nothing is returned, and nothing reads the result.
 */
Sint32 Db_Vblank(void)
{
    for (Sint32 i = 0; i < DbBufferCount; i++)
    {
        if (DoubleBuffer[i].FlipNow)
        {
            // Vertical blanks since this buffer was last shown. Nothing uses the
            // difference, which is a best guess.
            Sint32 FrameVblanks = Vblanks - DoubleBuffer[i].LastVblanks;

            PutDispEnv(&DoubleBuffer[1 - i].Disp);
            DoubleBuffer[i].FlipNow = 0;
            DoubleBuffer[i].Visible = 1;
            DoubleBuffer[1 - i].Visible = 0;
            DoubleBuffer[i].LastVblanks = Vblanks;
        }
    }

    for (Sint32 i = 0; i < DbBufferCount; i++)
    {
        if (DoubleBuffer[i].RenderNow && !DoubleBuffer[i].Rendering && !DoubleBuffer[1 - i].Rendering && !DoubleBuffer[i].Visible)
        {
            DoubleBuffer[i].RenderNow = 0;
            DoubleBuffer[i].Rendering = 1;
            PutDrawEnv(&DoubleBuffer[i].Draw);
            DrawOTag((unsigned long *)(DoubleBuffer[i].PanelOT + Db_OTSize() - 1));
        }
    }
}

/**
 * Wait for the active buffer, clear its ordering table, and reset polygon output.
 */
void Db_WaitRender(void)
{
    pVB = pDoubleBuffer;
    while (pVB->RenderNow != 0)
    {
        Pause(1);
    }

    if (pDoubleBuffer->Rendering != 0)
    {
        DrawSync(0);
        Db_CallBack();
    }

    ClearOTagR((unsigned long *)pDoubleBuffer->PanelOT, Db_OTSize());

    pPoly = Db_GetDmaPolyAddress(pDoubleBuffer);
    CalcPolyBufferEnd();
}

/**
 * Finalize the active ordering table and exchange the build and display buffers.
 */
void Db_Render(void)
{
    if (pOtherBuffer->RenderNow != 0)
    {
        Pause(1);
    }

    SetDrawArea(&pDoubleBuffer->Clip, &pDoubleBuffer->Window);

    addPrim(&pDoubleBuffer->PanelOT[1], &pDoubleBuffer->Clip);

    CompactOTagR(pDoubleBuffer->PanelOT, Db_OTSize());

    pDoubleBuffer->RenderNow = 1;
    pDoubleBuffer = pDoubleBuffer == &DoubleBuffer[0] ? &DoubleBuffer[1] : &DoubleBuffer[0];
    pOtherBuffer = pDoubleBuffer == &DoubleBuffer[0] ? &DoubleBuffer[1] : &DoubleBuffer[0];
}

/**
 * Register the display-buffer completion callback with the GPU library.
 */
void Db_InitAtStart(void)
{
    DrawSyncCallback(Db_CallBack);
}

/**
 * Free the polygon buffers and ordering tables of both screens.
 */
void Db_Reset(void)
{
    DrawSync(0);
    if (DoubleBuffer[0].Polys != 0)
    {
        Mem_Delete(DoubleBuffer[0].Polys);
        Mem_Delete(DoubleBuffer[0].PanelOT);
        Mem_Delete(DoubleBuffer[1].PanelOT);
        DoubleBuffer[0].Polys = 0;
    }
}

/**
 * Give both screens their polygon buffers and ordering tables, unless they
 * have them.
 *
 * @param polySize   Bytes of each polygon buffer, or 0 for the level's size.
 * @param otSize     Not used.
 * @param longPanel  True for 202 panel entries instead of 2.
 */
void Db_AllocateBuffers(Sint32 polySize, Sint32 otSize, bool longPanel)
{
    if (polySize != 0)
        POLYBUFFERSIZE = polySize;
    else
        POLYBUFFERSIZE = Levels[GLevel].ExtraPolyBuffer[GNumberOfPlayers - 1] + DbBasePolyBufferSize;

    CurrentOTSize = GNumberOfPlayers * OTSIZE + DbPanelEntries;
    if (longPanel) CurrentOTSize = GNumberOfPlayers * OTSIZE + DbLongPanelEntries;

    if (DoubleBuffer[0].Polys == 0)
    {
        DoubleBuffer[0].Polys = (Uint8 *)Mem_New(POLYBUFFERSIZE * DbBufferCount, BIGHEAP, 1);
        DoubleBuffer[1].Polys = DoubleBuffer[0].Polys + POLYBUFFERSIZE;

        // The size counts the panel's entries already, so each table is two bytes longer than
        // needed. That the two bytes stand for these entries is a best guess.
        DoubleBuffer[0].PanelOT = (Uint32 *)Mem_New(Db_OTSize() * sizeof(Uint32) + DbPanelEntries, BIGHEAP, 1);
        DoubleBuffer[0].OrderingTable = DoubleBuffer[0].PanelOT + DbPanelEntries;

        DoubleBuffer[1].PanelOT = (Uint32 *)Mem_New(Db_OTSize() * sizeof(Uint32) + DbPanelEntries, BIGHEAP, 1);
        DoubleBuffer[1].OrderingTable = DoubleBuffer[1].PanelOT + DbPanelEntries;
    }
}

/**
 * Allocate and initialize both display buffers and their GPU environments.
 *
 * @param polySize   Bytes of each polygon buffer, or 0 for the level's size.
 * @param otSize     Not used.
 * @param blank      True to turn the picture off and clear video memory meanwhile.
 * @param longPanel  True for 202 panel entries instead of 2.
 */
void Db_Init(Sint32 polySize, Sint32 otSize, bool blank, bool longPanel)
{
    EnterCriticalSection();
    if (blank) SetDispMask(0);
    DrawSync(0);

    Db_SkyColor = 0;
    Db_AllocateBuffers(polySize, otSize, longPanel);
    DoubleBuffer[0].Top = 0;
    DoubleBuffer[1].Top = DbFrameBufferHeight;
    SetDefDrawEnv(&DoubleBuffer[0].Draw, 0, 0, SCREENWIDTH, SCREENHEIGHT);
    SetDefDrawEnv(&DoubleBuffer[1].Draw, 0, DbFrameBufferHeight, SCREENWIDTH, SCREENHEIGHT);
    SetDefDispEnv(&DoubleBuffer[0].Disp, 0, DbFrameBufferHeight, SCREENWIDTH, SCREENHEIGHT);
    SetDefDispEnv(&DoubleBuffer[1].Disp, 0, 0, SCREENWIDTH, SCREENHEIGHT);

    DoubleBuffer[0].Disp.screen.x = DoubleBuffer[1].Disp.screen.x = 0;
    DoubleBuffer[0].Disp.screen.y = DoubleBuffer[1].Disp.screen.y = 0;

    Db_UpdateSky();

    PutDrawEnv(&DoubleBuffer[0].Draw);
    PutDispEnv(&DoubleBuffer[0].Disp);

    for (Sint32 i = 0; i < DbBufferCount; i++)
    {
        DoubleBuffer[i].Visible = 0;
        DoubleBuffer[i].Rendering = 0;
        DoubleBuffer[i].FlipNow = 0;
        DoubleBuffer[i].RenderNow = 0;
        DoubleBuffer[i].Window.x = 0;
        DoubleBuffer[i].Window.y = DoubleBuffer[i].Top;
        DoubleBuffer[i].Window.w = SCREENWIDTH;
        DoubleBuffer[i].Window.h = SCREENHEIGHT;
        ClearOTagR((unsigned long *)DoubleBuffer[i].PanelOT, Db_OTSize());
    }

    pDoubleBuffer = &DoubleBuffer[1];
    pOtherBuffer = &DoubleBuffer[0];
    if (GAutoTest == 0 && blank)
    {
        RECT screen = {0, 0, SCREENWIDTH, DbMaxClearHeight};
        ClearImage2(&screen, 0, 0, 0);
        DrawSync(0);

        screen.y = DbMaxClearHeight;
        screen.h = 1;
        ClearImage2(&screen, 0, 0, 0);
        DrawSync(0);
    }
    if (blank) SetDispMask(1);
    M3dInit_SetResolution(SCREENWIDTH, SCREENHEIGHT);
    ExitCriticalSection();
}

/**
 * Exchange display buffers without submitting a frame, then clear the new OT.
 */
void Db_FlipClear(void)
{
    pOtherBuffer = pDoubleBuffer;
    pDoubleBuffer = pDoubleBuffer == &DoubleBuffer[0] ? &DoubleBuffer[1] : &DoubleBuffer[0];
    ClearOTagR((unsigned long *)pDoubleBuffer->PanelOT, Db_OTSize());
    pPoly = Db_GetDmaPolyAddress(pDoubleBuffer);
    CalcPolyBufferEnd();
}

/**
 * Show the current display buffer and draw its frame at once, without waiting
 * for a vertical blank.
 */
void Db_DisplayDraw(void)
{
    ResetGraph(1);

    PutDispEnv(&pDoubleBuffer->Disp);
    PutDrawEnv(&pDoubleBuffer->Draw);

    CompactOTagR(pDoubleBuffer->PanelOT, Db_OTSize());

    if (Db_Background != 0)
    {
        DrawSync(0);
    }

    DrawOTag((unsigned long *)(pDoubleBuffer->PanelOT + Db_OTSize() - 1));
}

/**
 * Change to the other screen without drawing.
 */
void Db_FlipScreens(void)
{
    pOtherBuffer = pDoubleBuffer;
    pDoubleBuffer = pDoubleBuffer == &DoubleBuffer[0] ? &DoubleBuffer[1] : &DoubleBuffer[0];
    PutDispEnv(&pDoubleBuffer->Disp);
}
