// HIRES.cpp -- 640x480 front-end shell: ordering-table clear and draw, the
// title-screen entry point, and launching a level from the front end.

#include "TYPES.h"
#include "HIRES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "UTILS.h"

#include "SCAMERA.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "SVIEWPORT.h"

#include "DB.h"
#include "ORDERINGTABLE.h"
#include "STATS.h"
#include "STARTUPGAMESTATE.h"
#include "DOUBLEBUFFER.h"
#include "PDOUBLEBUFFER.h"
#include "GLEVEL.h"
#include "FRONT.h"
#include "SFX.h"
#include "FRONTEND2.h"
#include "MAIN.h"
#include "RFRONT.h"

/** Projection used while rendering the high-resolution front end. */
SViewport HiResViewport = {
    640, 480, 0, 0, 10, 30000, 3413, 0, 0, 0,
};

/** One model region per entry in the skater roster. */
Sint32 SkaterRegion[SkaterStatsCount] = {};

Sint32 GLevel;

/** The high-resolution menu's input repeat counter, unused in this demo. */
static Sint32 AutoRepeatTimer = 0;

/**
 * Clear the high-resolution display and the last line of video RAM.
 * Both THPS1 builds call this helper before enabling the display.
 * Its name is inferred. The demo retains the rectangle but drops the call.
 */
void HiRes_ClearScreen(void)
{
    enum { Width = 640, Height = 512 };

    SetDispMask(0);
    RECT r = {0, 0, Width, Height};
    ClearImage2(&r, 0, 0, 0);
    DrawSync(0);

    r.y = Height - 1;
    r.h = 1;
    ClearImage2(&r, 0, 0, 0);
    DrawSync(0);

    DoubleBuffer[0].Draw.dfe = 0;
    DoubleBuffer[0].Draw.isbg = 0;
    PutDrawEnv(&DoubleBuffer[0].Draw);
    SetDispMask(1);
}

/**
 * High-resolution rendering initialization hook, called before the title
 * screen starts; does nothing.
 *
 * @param clear_screen  Whether the caller wants the screen cleared first
 *                      (unused).
 */
void HiRes_Init(bool clear_screen)
{
}

/**
 * Initialize the skater preview camera and return its viewport.
 * The name is inferred from the first game. The caller sets the bounds.
 */
SViewport *HiRes_SetupPreview(void)
{
    HiResViewport.TanHalf = 3413;
    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = 0;
    MikeCamera[0].Position.vz = -200;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(10, M3dDefaultFogMinimum, M3dDefaultFogRange);
    return &HiResViewport;
}

/**
 * Clears the current double buffer's panel ordering table.
 */
void HiRes_ClearOTag(void)
{
    ClearOTagR((unsigned long *)pDoubleBuffer->PanelOT, Db_OTSize());
}

/**
 * Draws the current double buffer's ordering table, then swaps to the other
 * double buffer, points pPoly at its primitive area, and polls the host.
 *
 * The draw follows a flicker sync and a GPU reset.
 */
void HiRes_DrawOTag(void)
{
    FlickerSync();
    ResetGraph(1);
    DrawOTag((unsigned long *)(pDoubleBuffer->OrderingTable + DbViewportEntries));

    pDoubleBuffer = pDoubleBuffer == DoubleBuffer
        ? DoubleBuffer + 1 : DoubleBuffer;
    pPoly = Db_GetDmaPolyAddress(pDoubleBuffer);
    PollHost();
}

/**
 * Initializes the front end, resets the demo timer, loads the shell
 * sound bank, and runs the front-end main loop.
 */
void HiRes_TitleScreen(void)
{
    RECT r; // Unused.

    Front_Init();
    ResetMainDemoTimer();
    SFX_Init("shell.vab");
    FrontEnd2_Main();
}

/**
 * Selects the startup level and skater, copies the level trigger filename,
 * clears the restart name, and launches gameplay.
 *
 * @param Selected  Index into Levels of the level to launch.
 * @param guy       Index of the selected skater.
 */
void kickIt(Sint32 Selected, Sint32 guy)
{
    SelectedSkater = guy;

    GLevel = Selected;
    Utils_CopyString(
        Levels[Selected].pTRGName, StartupGameState.State.TrigFileName);
    StartupGameState.State.RestartName[0] = '\0';
    LaunchGame();
}
