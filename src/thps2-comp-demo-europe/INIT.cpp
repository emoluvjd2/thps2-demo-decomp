// INIT.cpp -- Game start-up, level cleanup and restart: object-list teardown,
// heap reset and subsystem initialization.

#include "TYPES.h"
#include "BIT.h"
#include "MESS.h"
#include "BMR.h"
#include "INIT.h"
#include "MAIN.h"
#include "BADDY.h"
#include "RFRONT.h"
#include "SUSPENDDISTANCE.h"

#include "globals.h"
#include "CBODY.h"

#include "SVIEWPORT.h"
#include "APOCALYPSEVIEWPORT.h"

#include "FRONTEND2STATE.h"
#include "LASTGAMESTATE.h"
#include "FRONTTIMERS.h"

#include "MECHLIST.h"
#include "CAMERALIST.h"
#include "BODYLISTS.h"

#include "PACK.h"
#include "POWERUP.h"
#include "CARD.h"
#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "DBAPI.h"
#include "SFX.h"
#include "PAD.h"
#include "REDBOOK.h"
#include "TRICKOB.h"
#include "M3DINIT.h"
#include "M3DZONE.h"
#include "GAMEFMV.h"
#include "UTILS.h"
#include "FONT.h"
#include "FLASH.h"
#include "FRONT.h"
#include "VIDEO.h"
#include "RAIL.h"
#include "CAMPT.h"

#include "MEM.h"
#include "CREATE.h"
#include "TRIG.h"
#include "SPOOL.h"
#include "PAL.h"
#include <LIBETC.H>
#include "CAMERAAPI.h"
#include "FILEIO.h"

/** Default trigger file until a level supplies its own name. */
char *TrigFileName = "prsn_t";

/** Name of a trigger file to continue in; nothing reads it. */
char *ContinueTRG = "********blaablaa";

/**
 * Delete bodies unless they are marked to survive cleanup. Save the next
 * link before the destructor can unlink the current body.
 *
 * @param pList  First body in the list; may be null.
 */
static void DeleteList(CBody *pList)
{
    if (!pList)
    {
        return;
    }

    CBody *pNext = (CBody *)pList->mNextItem;
    while (true)
    {
        if (!(pList->mCBodyFlags & CBody::CBODY_PROTECTED))
        {
            delete pList;
        }
        if (!pNext)
        {
            break;
        }
        pList = pNext;
        pNext = (CBody *)pList->mNextItem;
    }
}

/**
 * Delete every object of the level: the skaters, cameras, baddies, scenery,
 * power-ups and suspended objects, then the trick objects, rails, bits and messages.
 */
void Init_KillAll(void)
{
    DeleteList(MechList);
    DeleteList(CameraList);
    DeleteList(BaddyList);
    DeleteList(EnvironmentalObjectList);
    DeleteList(BackgroundList);
    DeleteList(PowerUpList);
    DeleteList(SuspendedList);
    TrickOb_DeleteAll();
    Rail_DeleteAll();
    Bit_DeleteAll();
    Mess_DeleteAll();
}

/**
 * Clears the running level so it can be restarted or replaced.  Every type
 * resets the viewport and sound state, stops movies and XA audio, deletes
 * all game objects, trigger command points and camera points, reseeds the
 * random number generator, and resets the trigger menu, flashes, frame
 * counter, pads, suspend distance and water levels. A full cleanup stops and
 * unloads the MIDI music, frees custom skaters, unloads all models, removes
 * the trigger data, defragments the pack memory and clears the last game's
 * restart name.
 *
 * @param type  HARD_CLEANUP unloads the level. SOFT_CLEANUP, for another try,
 *              releases the environment regions. LEVEL_EDITOR_CLEANUP does the
 *              same for a generated level, but keeps those regions and the
 *              zones.
 */
void Init_Cleanup(Sint32 type)
{
    pCurrentViewport = &ApocalypseViewport;

    SFX_ResetMIDIPausedPriorToPause();
    SFX_LevelStart();
    SFX_StopAll();

    FrontEnd2_MusicLoopVoice = 0;
    ApocalypseViewport.Zoom = UnitZoom;

    GameFMV_StopFMV();
    Redbook_XAStop();
    Init_KillAll();
    Trig_DeleteCommandPoints();
    CamPt_Cleanup();

    if (type == HARD_CLEANUP)
    {
        SFX_MIDIStop();
        SFX_SpoolOutMIDI();
        SFX_ReverbOff();

        if (Create_UseSkater(SelectedSkater))
        {
            Create_FreeSkater();
        }

        if (GNumberOfPlayers >= 2 && Create_UseSkater(SelectedSkater2))
        {
            Create_FreeSkater();
        }

        Spool_ClearAllPSXs();
        Trig_RemoveDualBuffer();
        Trig_DeleteTrigFile();
        Pack_DefragmentFully();
        LastGameState.State.RestartName[0] = 0;
    }
    else if (type == SOFT_CLEANUP)
    {
        Spool_ClearEnvironmentRegions();
    }

    Utils_InitialRand(RANDSEED);
    Trig_ClearTrigMenu();
    Flash_Reset();

    if (type != LEVEL_EDITOR_CLEANUP)
    {
        M3dZone_Init();
        TrickOb_Init();
        Rail_Init();
    }

    TTime = 0;
    Pad_ClearAll();

    SuspendDistance = DEFAULT_SUSPEND_DISTANCE;
    CurrentWaterDamage = 0;
    CurrentWaterLevel = INT_MAX;
    CurrentWaterLevel2 = INT_MAX;
}

/** End of the console's memory, and the bytes below it that the stack needs. */
static const Uint32 MEMTOP = 0x80000000 + 2 * 1024 * 1024;
static const Uint32 STACKSIZE = 8 * 1024;

/**
 * Set the bounds of both heaps, set up the memory manager and clear the counts
 * of memory each system uses.
 *
 * Nothing is returned; Init_Restart, the only caller, ignores it.
 *
 * @param Heap0Size  Number of bytes reserved for the small heap.
 */
Sint32 Init_ResetMemory(Sint32 Heap0Size)
{
    HeapDefs[SMALLHEAP][HBOT] = TopOfCode;
    HeapDefs[SMALLHEAP][HTOP] = TopOfCode + Heap0Size;
    HeapDefs[BIGHEAP][HBOT] = TopOfCode + Heap0Size;
    HeapDefs[BIGHEAP][HTOP] = MEMTOP - STACKSIZE;

    Mem_Init();

    TotalCClassUsage = 0;
    TotalCommandPointMemory = 0;
    TotalPaletteUsage = 0;
    TotalPackUsage = 0;
    TotalTextureUsage = 0;
    TotalVabUsage = 0;
    TotalBitUsage = 0;
}

/**
 * Tears the game down completely and rebuilds memory and video: clears the
 * background image pointers, runs a full cleanup, resets the heaps, display
 * buffers and spooler, sets the title timeout, lays out the pack buffers for
 * 640x480 or the default mode, and reinitializes sound, palettes, fonts and
 * analog pad locking.
 *
 * @param Mode  VRAM pack layout to initialize: PACK640x480, or the default
 *              layout, for a screen 512 pixels wide, for any other value.
 * @param SmallHeapSize  Number of bytes reserved for the small heap.
 */
void Init_Restart(EPackInitType Mode, Sint32 SmallHeapSize)
{
    pBMR = 0;
    pCompressedBMR = 0;

    Init_Cleanup(HARD_CLEANUP);
    Init_ResetMemory(SmallHeapSize);
    Db_Reset();
    Spool_Init();

    TitleTimeout = TITLETIMEOUT_REGULAR;

    Flash_Reset();

    if (Mode == PACK640x480)
    {
        Pack_Init640x480();
    }
    else
    {
        Pack_Init();
    }

    SFX_InitAtStart();
    Pal_Init();
    Font_Reset();
    Pad_LockAnalog();
}

/**
 * Prepares the systems a game needs before a level loads: selects the full
 * screen viewport and initializes the display buffers, front end, replay
 * video buffers and camera points.
 */
void Init_ForGame(void)
{
    pCurrentViewport = &ApocalypseViewport;
    Db_Init();
    Front_Init();
    Video_InitOnce();
    CamPt_Init();
    Video_Init();
}

/**
 * Set up debugging aids at the start; the game has none left, so it does
 * nothing.
 */
void Init_DebugStuff(void)
{
}

/** The seed that the camera's random numbers start from. */
enum { CameraRandSeed = 0x9F6AD };

/**
 * Set up the hardware and every system that lasts for the whole run: memory
 * cards, the PAL video mode, pads, graphics with a black screen, the camera's random numbers, sound,
 * disc files, movies, 3D and music.
 */
void Init_AtStart(void)
{
    ResetCallback();
    Card_Init(1);
    SetVideoMode(MODE_PAL);

    pCurrentViewport = &ApocalypseViewport;

    Pad_InitAtStart();
    InitGeom();
    ResetGraph(0);
    SetGraphDebug(0);
    Db_InitAtStart();

    // Clear the whole of VRAM to black.
    RECT screen = {0, 0, 1024, 512};
    ClearImage(&screen, 0, 0, 0);

    VSyncCallback(MyVSync);
    SetDispMask(1);
    Init_DebugStuff();
    Camera_InitialRand(CameraRandSeed);
    SFX_InitAtStart();
    FileIO_Init();
    GameFMV_Init();
    M3dInit_InitAtStart();
    Redbook_XAInit();
}

/** Number of continues; nothing reads it. */
Sint32 NumContinues = 0;
