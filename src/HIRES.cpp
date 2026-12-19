// HIRES.cpp -- 640x480 front-end shell: ordering-table clear and draw, the
// title-screen entry point, and launching a level from the front end.
// Object: HIRES.CPP, text 0x800632BC-0x800633B8

#include "HIRES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "UTILS.h"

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
#define STATS_LEVELS_READ_ONLY
#undef STATS_LEVELS_READ_ONLY

enum {
    HiresOrderingTableDrawOffset = 4096,
};

/** Projection used while rendering the high-resolution front end. */
SViewport HiResViewport = {
    640, 480, 0, 0, 10, 30000, 3413, 0, 0, 0,
};

/** Region value for each of the 14 skaters, all initially zero. */
int SkaterRegion[HiresSkaterRegionCount] = {};

int GLevel;

/**
 * High-resolution rendering initialization hook, called before the title
 * screen starts; does nothing.
 *
 * Address:   0x800632BC
 * HiRes_Init(bool)
 *
 * @param clear_screen  Whether the caller wants the screen cleared first
 *                      (unused).
 */
void HiRes_Init(bool clear_screen)
{
}

/**
 * Clears the current double buffer's panel ordering table.
 *
 * Address:   0x800632C4
 * HiRes_ClearOTag(void)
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
 *
 * Address:   0x800632FC
 * HiRes_DrawOTag(void)
 */
void HiRes_DrawOTag(void)
{
    FlickerSync();
    ResetGraph(1);
    SDoubleBuffer *currentBuffer = pDoubleBuffer;
    DrawOTag((unsigned long *)(currentBuffer->OrderingTable +
                               HiresOrderingTableDrawOffset));

    SDoubleBuffer *newBuffer = DoubleBuffer;
    currentBuffer = pDoubleBuffer;
    if (newBuffer == currentBuffer)
    {
        newBuffer++;
    }
    pPoly = Db_GetDmaPolyAddress(newBuffer);
    pDoubleBuffer = newBuffer;
    PollHost();
}

/**
 * Initializes the front end, resets the demo timer, loads the shell
 * sound bank, and runs the front-end main loop.
 *
 * Address:   0x8006337C
 * HiRes_TitleScreen(void)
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
 * Address:   0x800633B8
 * kickIt(int, int)
 *
 * @param Selected  Index into Levels of the level to launch.
 * @param guy       Index of the selected skater.
 */
void kickIt(int Selected, int guy)
{
    SelectedSkater = guy;

    GLevel = Selected;
    Utils_CopyString(
        Levels[Selected].pTRGName, StartupGameState.State.TrigFileName);
    StartupGameState.State.RestartName[0] = '\0';
    LaunchGame();
}
