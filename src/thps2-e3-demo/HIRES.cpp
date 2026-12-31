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

#include "ORDERINGTABLE.h"
#include "STATS.h"
#include "DOUBLEBUFFER.h"
#include "PDOUBLEBUFFER.h"
#include "GLEVEL.h"
#include "FRONT.h"
#include "SFX.h"
#include "FRONTEND2.h"
#include "MAIN.h"
#include "RFRONT.h"

/**
 * Meant to prepare the high-resolution screens before the title screen starts;
 * does nothing.
 *
 * @param clear_screen  Whether to clear the screen first (unused).
 */
void HiRes_Init(bool clear_screen)
{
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
 */
void HiRes_DrawOTag(void)
{
    ResetGraph(1);
    DrawOTag((unsigned long *)(pDoubleBuffer->OrderingTable + OTSIZE));

    pDoubleBuffer = pDoubleBuffer == DoubleBuffer ? DoubleBuffer + 1 : DoubleBuffer;
    pPoly = Db_GetDmaPolyAddress(pDoubleBuffer);
    PollHost();
}
