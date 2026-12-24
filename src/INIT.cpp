// INIT.cpp -- Game start-up, level cleanup and restart: object-list teardown,
// heap reset and subsystem initialization.

#include "TYPES.h"
#include "BIT.h"
#include "MESS.h"
#include "BMR.h"
#include "INIT.h"
#include "MAIN.h"
#include "BADDY.h"
#include "SAVEGAME.h"
#include "RFRONT.h"
#include "SUSPENDDISTANCE.h"

#include "globals.h"
#include "CBODY.h"

#include "SVIEWPORT.h"
#include "APOCALYPSEVIEWPORT.h"

// Globals defined elsewhere that start-up and cleanup read or reset.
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

// Used by Init_Cleanup
#include "CREATE.h"
#include "TRIG.h"
#include "SPOOL.h"

// Used by Init_Restart
#include "PAL.h"

// Used by Init_AtStart
#include <LIBETC.H>
#include "CAMERAAPI.h"
#include "FILEIO.h"

/** Default trigger file until a level supplies its own name. */
char *TrigFileName = "prsn_t";

/** Optional trigger continuation name used by the debug continuation path. */
char *ContinueTRG = "********blaablaa";

/** Bodies with this flag survive list cleanup. */
static const Sint32 KeepOnCleanup = 1 << 5;

/**
 * Delete bodies unless they are marked to survive cleanup. Save the next
 * link before the destructor can unlink the current body.
 *
 * @param pList  First body in the list; may be null.
 */
static void DeleteList(CBody *pList) {
    if (!pList) {
        return;
    }

    CBody *pNext = (CBody *)pList->mNextItem;
    while (true) {
        if (!(pList->mCBodyFlags & KeepOnCleanup)) {
            delete pList;
        }
        if (!pNext) {
            break;
        }
        pList = pNext;
        pNext = (CBody *)pList->mNextItem;
    }
}

/**
 * Delete all active gameplay object lists, then clear trick, rail, bit, and message systems.
 */
void Init_KillAll(void) {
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
 * @param type  A full restart unloads the level. A trick retry releases
 *              environment regions unless the level was generated. Generated
 *              levels also keep their zones, trick objects and rails.
 */
void Init_Cleanup(Sint32 type) {
    pCurrentViewport = &ApocalypseViewport;

    SFX_ResetMIDIPausedPriorToPause();
    SFX_LevelStart();
    SFX_StopAll();

    FrontEnd2_MusicLoopVoice = 0;
    ApocalypseViewport.Zoom = 256;

    GameFMV_StopFMV();
    Redbook_XAStop();
    Init_KillAll();
    Trig_DeleteCommandPoints();
    CamPt_Cleanup();

    if (type == CleanupFull) {
        SFX_MIDIStop();
        SFX_SpoolOutMIDI();
        SFX_ReverbOff();

        if (Create_UseSkater(SelectedSkater)) {
            Create_FreeSkater();
        }

        if (GNumberOfPlayers >= 2 && Create_UseSkater(SelectedSkater2)) {
            Create_FreeSkater();
        }

        Spool_ClearAllPSXs();
        Trig_RemoveDualBuffer();
        Trig_DeleteTrigFile();
        Pack_DefragmentFully();
        LastGameState.State.RestartName[0] = 0;
    } else if (type == CleanupRetry) {
        Spool_ClearEnvironmentRegions();
    }

    Utils_InitialRand(0x12a6cc58);
    Trig_ClearTrigMenu();
    Flash_Reset();

    if (type != CleanupGeneratedRetry) {
        M3dZone_Init();
        TrickOb_Init();
        Rail_Init();
    }

    TTime = 0;
    Pad_ClearAll();

    SuspendDistance = 13000;
    CurrentWaterDamage = 0;
    CurrentWaterLevel = INT_MAX;
    CurrentWaterLevel2 = INT_MAX;
}

/**
 * Reset heap boundaries, reinitialize memory, and clear tracked subsystem memory usage.
 *
 * Declared to return int but has no return statement. Init_Restart, the
 * only caller, ignores the result.
 *
 * @param Heap0Size  Number of bytes reserved for the small heap.
 */
Sint32 Init_ResetMemory(Sint32 Heap0Size) {
    // Leave the last 8 KiB of main RAM above the big heap. The demo's
    // initial stack pointer is 16 bytes below the end of RAM.
    const unsigned long ramEnd = 0x80000000 + 2 * 1024 * 1024;
    const unsigned long reservedBytes = 8 * 1024;
    HeapDefs[SmallHeap][HeapStart] = TopOfCode;
    HeapDefs[SmallHeap][HeapEnd] = TopOfCode + Heap0Size;
    HeapDefs[BigHeap][HeapStart] = TopOfCode + Heap0Size;
    HeapDefs[BigHeap][HeapEnd] = ramEnd - reservedBytes;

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
 *              512x240 layout for any other value.
 * @param SmallHeapSize  Number of bytes reserved for the primary heap.
 */
void Init_Restart(EPackInitType Mode, Sint32 SmallHeapSize) {
    pBMR = 0;
    pCompressedBMR = 0;

    Init_Cleanup(CleanupFull);
    Init_ResetMemory(SmallHeapSize);
    Db_Reset();
    Spool_Init();

    TitleTimeout = 20;

    Flash_Reset();

    if (Mode == PACK640x480) {
        Pack_Init640x480();
    } else {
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
void Init_ForGame(void) {
    pCurrentViewport = &ApocalypseViewport;
    Db_Init();
    Front_Init();
    Video_InitOnce();
    CamPt_Init();
    Video_Init();
}

/**
 * Hook for debug-only setup during startup; the body is empty.
 */
void Init_DebugStuff(void) {
}

/**
 * Initialize callbacks, graphics, input, boot clearing, RNG, audio, file, FMV, 3D, and XA systems.
 */
void Init_AtStart(void) {
    ResetCallback();
    Card_Init(1);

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
    Camera_InitialRand(0x9F6AD);
    SFX_InitAtStart();
    FileIO_Init();
    GameFMV_Init();
    M3dInit_InitAtStart();
    Redbook_XAInit();
}

/** Number of trigger continuation requests pending at startup. */
Sint32 NumContinues = 0;
