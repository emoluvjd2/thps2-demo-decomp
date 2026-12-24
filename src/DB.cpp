// Double-buffered display setup and GPU frame submission.

#include "TYPES.h"
#include "PDOUBLEBUFFER.h"
#include "POLYBUFFERSIZE.h"
#include "DOUBLEBUFFER.h"
#include "GLEVEL.h"
#include "BMR.h"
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

/** Nonzero while a background image replaces the clear colour. */
Sint32 Db_Background = 0;
Uint32 Db_SkyColor = 0;
Sint32 POLYBUFFERSIZE = 0;
/** Number of entries in the current ordering table. */
Sint32 CurrentOTSize = 0;
SDoubleBuffer *pDoubleBuffer;
/** The display buffer not being built. */
SDoubleBuffer *pOtherBuffer;
/** Global ordering-table pointer. */
Uint32 *OrderingTable;
Uint32 *pPoly;
/** The display buffer Db_WaitRender waits on. */
SDoubleBuffer *pVB;

#include "DB.h"
#include "ORDERINGTABLE.h"

enum {
    DbBufferCount = 2,
    DbFrameBufferHeight = 256,
    DbFullVramHeight = 511,
    DbBasePolyBufferSize = 97280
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
 * A value of -1 disables background clearing; any other value enables it and
 * clears to that 0xRRGGBB colour.
 */
void Db_UpdateSky(void)
{
    if (Db_SkyColor == -1)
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
 */
void Db_Vblank(void)
{
    for (Sint32 i = 0; i < DbBufferCount; i++)
    {
        if (DoubleBuffer[i].FlipNow)
        {
            Sint32 &lastVblanks = DoubleBuffer[i].LastVblanks;
            // The demo reads the interrupt clock on either side of the flip.
            // Only the second read timestamps the completed display change.
            (void)Vblanks;
            PutDispEnv(&DoubleBuffer[1 - i].Disp);
            DoubleBuffer[i].FlipNow = 0;
            DoubleBuffer[i].Visible = 1;
            DoubleBuffer[1 - i].Visible = 0;
            lastVblanks = Vblanks;
        }
    }

    for (Sint32 i = 0; i < DbBufferCount; i++)
    {
        if (DoubleBuffer[i].RenderNow &&
            !DoubleBuffer[i].Rendering &&
            !DoubleBuffer[1 - i].Rendering &&
            !DoubleBuffer[i].Visible)
        {
            DoubleBuffer[i].RenderNow = 0;
            DoubleBuffer[i].Rendering = 1;
            PutDrawEnv(&DoubleBuffer[i].Draw);
            DrawOTag((unsigned long *)(DoubleBuffer[i].PanelOT +
                                       Db_OTSize() - 1));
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
    pDoubleBuffer = pDoubleBuffer == DoubleBuffer
        ? DoubleBuffer + 1 : DoubleBuffer;
    pOtherBuffer = pDoubleBuffer == DoubleBuffer
        ? DoubleBuffer + 1 : DoubleBuffer;
}

/**
 * Register the display-buffer completion callback with the GPU library.
 */
void Db_InitAtStart(void)
{
    DrawSyncCallback(Db_CallBack);
}

/**
 * Forget both allocated polygon-buffer addresses.
 */
void Db_Reset(void)
{
    DoubleBuffer[0].Polys = 0;
    DoubleBuffer[1].Polys = 0;
}

/**
 * Allocate and initialize both display buffers and their GPU environments.
 */
void Db_Init(void)
{
    EnterCriticalSection();
    SetDispMask(0);
    DrawSync(0);

    Db_SkyColor = 0;
    CurrentOTSize = GNumberOfPlayers * DbViewportEntries + DbPanelEntries;
    POLYBUFFERSIZE =
        Levels[GLevel].ExtraPolyBuffer[GNumberOfPlayers - 1] +
        DbBasePolyBufferSize;

    if (DoubleBuffer[0].Polys == 0)
    {
        DoubleBuffer[0].Polys =
            (Uint8 *)Mem_New(POLYBUFFERSIZE * 2, 1, 1);
        DoubleBuffer[1].Polys = DoubleBuffer[0].Polys + POLYBUFFERSIZE;

        DoubleBuffer[0].PanelOT =
            (Uint32 *)Mem_New((Db_OTSize() << 2) | 2, 1, 1);
        DoubleBuffer[0].OrderingTable = DoubleBuffer[0].PanelOT + DbPanelEntries;

        DoubleBuffer[1].PanelOT =
            (Uint32 *)Mem_New((Db_OTSize() << 2) | 2, 1, 1);
        DoubleBuffer[1].OrderingTable = DoubleBuffer[1].PanelOT + DbPanelEntries;
    }

    DoubleBuffer[0].Top = 0;
    DoubleBuffer[1].Top = DbFrameBufferHeight;
    SetDefDrawEnv(&DoubleBuffer[0].Draw, 0, 0,
        DbScreenWidth, DbScreenHeight);
    SetDefDrawEnv(&DoubleBuffer[1].Draw, 0, DbFrameBufferHeight,
        DbScreenWidth, DbScreenHeight);
    SetDefDispEnv(&DoubleBuffer[0].Disp, 0, DbFrameBufferHeight,
        DbScreenWidth, DbScreenHeight);
    SetDefDispEnv(&DoubleBuffer[1].Disp, 0, 0,
        DbScreenWidth, DbScreenHeight);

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
        DoubleBuffer[i].Window.w = DbScreenWidth;
        DoubleBuffer[i].Window.h = DbScreenHeight;
        ClearOTagR((unsigned long *)DoubleBuffer[i].PanelOT,
                   Db_OTSize());
    }

    pDoubleBuffer = &DoubleBuffer[1];
    pOtherBuffer = &DoubleBuffer[0];
    RECT screen = {0, 0, DbScreenWidth, DbFullVramHeight};
    ClearImage2(&screen, 0, 0, 0);
    DrawSync(0);

    screen.y = DbFullVramHeight;
    screen.h = 1;
    ClearImage2(&screen, 0, 0, 0);
    DrawSync(0);

    SetDispMask(1);
    M3dInit_SetResolution(DbScreenWidth, DbScreenHeight);
    ExitCriticalSection();
}

/**
 * Exchange display buffers without submitting a frame, then clear the new OT.
 */
void Db_FlipClear(void)
{
    pOtherBuffer = pDoubleBuffer;
    pDoubleBuffer = pDoubleBuffer == DoubleBuffer
        ? DoubleBuffer + 1 : DoubleBuffer;
    ClearOTagR((unsigned long *)pDoubleBuffer->PanelOT, Db_OTSize());
    pPoly = Db_GetDmaPolyAddress(pDoubleBuffer);
    CalcPolyBufferEnd();
}

/**
 * Submit the current display frame and optionally upload its background image.
 */
void Db_DisplayDraw(void)
{
    ResetGraph(1);

    PutDispEnv(&pDoubleBuffer->Disp);
    PutDrawEnv(&pDoubleBuffer->Draw);

    if (Db_Background != 0 && pBMR != 0)
    {
        RECT r;
        r.x = 0;
        r.y = pDoubleBuffer->Top;
        r.w = DbScreenWidth;
        r.h = DbScreenHeight;
        LoadImage(&r, (unsigned long *)pBMR);
        DrawSync(0);
    }
    else
    {
        Db_Background = 0;
    }

    CompactOTagR(pDoubleBuffer->PanelOT, Db_OTSize());

    if (Db_Background != 0)
    {
        DrawSync(0);
    }

    DrawOTag((unsigned long *)(pDoubleBuffer->PanelOT + Db_OTSize() - 1));
}
