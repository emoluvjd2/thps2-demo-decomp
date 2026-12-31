// INIT.cpp -- Game start-up, level cleanup and restart: object-list teardown,
// heap reset and subsystem initialization.

#include "TYPES.h"
#include "BIT.h"
#include "MESS.h"
#include "INIT.h"
#include "MAIN.h"
#include "BADDY.h"
#include "SUSPENDDISTANCE.h"

#include "CBODY.h"

#include "SVIEWPORT.h"
#include "APOCALYPSEVIEWPORT.h"

#include "FRONTEND2STATE.h"
#include "ENVIROLIST.h"
#include "FRONTTIMERS.h"

#include "MECHLIST.h"
#include "CAMERALIST.h"
#include "BODYLISTS.h"

#include "PACK.h"
#include "POWERUP.h"
#include "MEMCARD.h"
#include "CAREER.h"
#include "PHYSICS.h"
#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBCD.H>
#include <LIBPAD.H>
#include <LIBSPU.H>
#include "DBAPI.h"
#include "SFX.h"
#include "PAD.h"
#include "REDBOOK.h"
#include "TRICKOB.h"
#include "M3DINIT.h"
#include "M3DZONE.h"
#include "GAMEFMV.h"
#include "UTILS.h"
#include "FLASH.h"
#include "FRONT.h"
#include "VIDEO.h"
#include "RAIL.h"
#include "CAMPT.h"

#include "MEM.h"
#include "CREATE.h"
#include "TRIG.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "IMAGE.h"
#include "SCENE.h"
#include "M3D.h"
#include "PAL.h"
#include <LIBETC.H>
#include "CAMERAAPI.h"
#include "FILEIO.h"
#include "SKATERVAB.h"

/** Default trigger file until a level supplies its own name. */
char *TrigFileName = "prsn_t";

/** Name of a trigger file to continue in; nothing reads it. */
char *ContinueTRG = "********blaablaa";

/** The seed that the camera's random numbers start from. */
enum { CameraRandSeed = 0x9F6AD };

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
 * random number generator, and resets the trigger menu, flashes, trick
 * objects, frame counter, pads, suspend distance and water levels. A full
 * cleanup also frees the created skaters, the panel's and pause menu's
 * sprites, all models, animations, trigger data, movies, tricks, sounds,
 * front-end data, palettes and textures.
 *
 * @param type  HARD_CLEANUP unloads the level. SOFT_CLEANUP, for another try,
 *              releases the environment regions. LEVEL_EDITOR_CLEANUP does the
 *              same for an edited park, but keeps those regions and the zones;
 *              the environment items only stop using a color of their own.
 */
void Init_Cleanup(Sint32 type)
{
    pCurrentViewport = &ApocalypseViewport;

    ApocalypseViewport.Zoom = UnitZoom;

    SFX_LevelStart();
    SFX_StopAll();

    FrontEnd2_MusicLoopVoice = NoMusicLoop;

    GameFMV_StopFMV();
    Redbook_XAStop();
    Init_KillAll();
    Trig_DeleteCommandPoints();
    CamPt_Cleanup();

    if (type == HARD_CLEANUP)
    {
        SFX_ReverbOff();

        for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
        {
            if (GCustomSkater[i])
            {
                Create_FreeCustomSkater(GCustomSkater[i]);
                GCustomSkater[i] = 0;
            }
        }

        if (pScoreSprite)
        {
            delete pScoreSprite;
            delete pBarSprite;
            delete pPausedSprite;
            pScoreSprite = 0;
        }

        Spool_ClearAllPSXs();

        SAnimPacket *pAnimPacket = AnimPackets;
        while (pAnimPacket)
        {
            SAnimPacket *pNext = pAnimPacket->pNext;
            Mem_Delete(pAnimPacket);
            pAnimPacket = pNext;
        }
        AnimPackets = 0;

        Trig_DeleteTrigFile();
        Video_Delete();
        UnloadGTricks();
        SFX_ShutDown();
        SFX_SpoolOutLevelSFX();
        Front_Cleanup();
        Pal_Cleanup();
        Pack_CleanUp();
    }
    else if (type == SOFT_CLEANUP)
    {
        Spool_ClearEnvironmentRegions();
    }

    Utils_InitialRand(RANDSEED);
    Trig_ClearTrigMenu();
    Flash_Reset();

    if (type == LEVEL_EDITOR_CLEANUP)
    {
        TrickOb_DeleteAll();
        for (Item *pItem = EnviroList; pItem; pItem = pItem->NextItem)
        {
            pItem->Flags &= ~ITEMFLAGS_RGB;
        }
    }
    TrickOb_Init();
    if (type != LEVEL_EDITOR_CLEANUP)
    {
        M3dZone_Init();
        Rail_Init();
    }

    TTime = 0;
    Pad_ClearAll();

    SuspendDistance = DEFAULT_SUSPEND_DISTANCE;
    CurrentWaterDamage = 0;
    CurrentWaterLevel = INT_MAX;
    CurrentWaterLevel2 = INT_MAX;
}

/** End of the console's 2 MB of memory. */
static const Uint32 MEMTOP = 0x80000000 + 2 * 1024 * 1024;

/** Room at the end of the memory, above the big heap, for the stack. */
static const Uint32 STACKSIZE = 8 * 1024;

/**
 * Set the bounds of both heaps, set up the memory manager and clear the counts
 * of memory each system uses.
 *
 * Nothing is returned; Init_AtStart, the only caller, ignores it.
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
 * Tears the game down completely and sets up what every level needs: runs a
 * full cleanup, resets the display buffers and the spooler, sets the title
 * timeout, and reinitializes the flashes, pack buffers, sound and palettes.
 *
 * @param Mode  VRAM pack layout; not read.
 * @param SmallHeapSize  Size of the small heap; not read.
 */
void Init_Restart(EPackInitType Mode, Sint32 SmallHeapSize)
{
    Init_Cleanup(HARD_CLEANUP);
    Db_Reset();
    Spool_Init();

    TitleTimeout = TITLETIMEOUT_REGULAR;

    Flash_Reset();
    Pack_Init();
    SFX_InitAtStart();
    Pal_Init(Palette16SlotCount, Default256Slots);
}

/**
 * Prepares the systems a game needs before a level loads: selects the full
 * screen viewport and initializes the in-game menus, the replay buffers and the
 * camera points.
 */
void Init_ForGame(void)
{
    pCurrentViewport = &ApocalypseViewport;
    Front_Init();
    Video_InitOnce();
    CamPt_Init();
}

/** Set up debugging aids at the start; the game has none left, so it does nothing. */
void Init_DebugStuff(void)
{
}

/**
 * Set up the hardware and every system that lasts for the whole run: memory
 * cards, heaps, pads, graphics with a black screen, the camera's random numbers,
 * sound, disc files, movies, 3D and music, then an empty career.
 */
void Init_AtStart(void)
{
    ResetCallback();
    MMU_Init();

    pCurrentViewport = &ApocalypseViewport;

    Init_ResetMemory(SMALL_HEAP_SIZE);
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
    Career_Init();
    Front_ClearGVideoRestartData();
}

/**
 * Shuts the hardware down before the game leaves the executable: waits for
 * the spooler and the GPU, stops the SPU, the disc, the callbacks and the
 * pads, and resets the display.
 */
void Init_AtEnd(void)
{
    Spooler::Cleanup();
    Spool_Sync();
    DrawSync(0);
    DoVblankProcessing = 0;
    SpuSetKey(SPU_OFF, AllVoices);
    SpuQuit();
    CdControlB(CdlStop, 0, 0);
    VSyncCallback(0);
    DrawSyncCallback(0);
    PadStopCom();
    StopCallback();
    ResetCallback();
    ResetGraph(3);
}

/** Number of continues; nothing reads it. */
Sint32 NumContinues = 0;
