// RFRONT.cpp -- Auto-repeat of up and down in the front end, and the replay to
// restart with.

#include "TYPES.h"
#include "FRONT.h"
#include "FRONTTIMERS.h"
#include "RFRONT.h"
#include "PAD.h"
#include "UTILS.h"
#include "CCOMPETITION.h"
#include <STDDEF.H>

/** Nothing uses it. */
static Sint32 MemCardResult = 0;

/** Whether replays go to the disk of the development system. Nothing reads it. */
bool VideoToDisk = false;

/** Whether a career has been loaded. A new career clears it; nothing sets or reads it. */
Sint32 GHasCareerLoaded = 0;

/** Whether the loaded career has already been saved. Nothing uses it. */
Sint32 GLoadedCareerIsSaved = 0;

/** How much larger a letter that was just entered is drawn. */
Sint32 SizeUp = 0;

/** Nothing uses it. */
static Sint32 MCResolution = 0;

/** Replay to restart with, cleared until the header of one is loaded. */
SVideoHead GVideoRestart;

/**
 * Read up and down on both pads. A button that is held counts again after a short
 * wait, then every fourth time.
 *
 * @return -1 for up, 1 for down, or 0 when no step is due.
 */
Sint32 GetUpDown(void)
{
    Sint32 RetVal = 0;

    if (Pad[0].Up.Pressed || Pad[1].Up.Pressed || Pad[0].Down.Pressed || Pad[1].Down.Pressed)
    {
        if (LeftRightAutoRepeatTimer == 0 || (LeftRightAutoRepeatTimer > AUTOREPEATPAUSE && (LeftRightAutoRepeatTimer & (AUTOREPEATRATE - 1)) == 0))
        {
            if (Pad[0].Down.Pressed || Pad[1].Down.Pressed)
            {
                RetVal = 1;
            }
            if (Pad[0].Up.Pressed || Pad[1].Up.Pressed)
            {
                RetVal = -1;
            }
        }
        LeftRightAutoRepeatTimer++;
    }
    else
    {
        LeftRightAutoRepeatTimer = 0;
    }

    return RetVal;
}

/**
 * Forget the replay to restart with.
 */
void Front_ClearGVideoRestartData(void)
{
    GVideoRestart.NumSkaters = 0;
    GVideoRestart.Skaters[0] = -1;
    GVideoRestart.Skaters[1] = -1;
    GVideoRestart.Level = -1;
    GVideoRestart.GGame = -1;
}
