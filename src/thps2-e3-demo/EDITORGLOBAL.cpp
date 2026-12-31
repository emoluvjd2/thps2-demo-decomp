// EDITORGLOBAL.cpp -- The parts of the park editor that stay in memory.

#include "EDITORGLOBAL.h"

#include "FACEREMOVAL.h"
#include "EDITORPIECES.h"
#include "FAKENODE.h"
#include "FILEIO.h"
#include "IMAGE.h"
#include "LEVELEDITOR.h"
#include "LEVELGENERATOR.h"
#include "MAIN.h"
#include "MEM.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "RAIL.h"
#include "RELOC.h"
#include "STATS.h"
#include "TRIG.h"
#include <LIBSN.H>
#include <STDIO.H>

/** Squares of the largest park, and the longest side of any. */
enum { MAX_GRID_CELLS = 900, MAX_GRID_SIZE = 60 };

/** How far the water of a pool moves in the drawing order. */
enum { POOL_PULL_FORWARD_AMOUNT = 127 };

/** The theme and the squares of the park. */
Sint32 GenerateThemeNumber = THEME_POWER_PLANT;
GridCell **GenerateMap = 0;
Sint32 GridSizeX = 24;
Sint32 GridSizeZ = 24;
Sint32 GridSizeIndex = 1;

/** Sides of a park of each size, in squares. */
ParkSize GridSizeMap[] = {{16, 16}, {24, 24}, {30, 30}, {30, 18}, {60, 6}};

/** Bytes that must stay free for a park of each size, in the order of GridSizeMap. The outdoor theme ignores them. */
const Sint32 MemoryPadding[NUM_PARK_SIZES] = {27000, 32000, 37000, 32000, 38000};

/** Height below which a skater is in a pool. */
Sint32 SKATER_IN_POOL_Y = 10 * ONE;

GridCell **LevelGenerator::GridTab = 0;

Sint32 EditorInModel::sCurrentFaceBlock = -1;
Uint8 *EditorOutModel::IntensityLookup = 0;
Uint8 *EditorOutModel::MixLookup = 0;

/** True while the editor's code is loaded. */
static bool ModuleLoaded = false;

/** Whether the level is a park made by the player. */
Sint32 GEditedPark;
/** Region of the level made from the park. */
Sint32 GenerateRegion;
/** Models of the level made from the park, and how many of them are pieces and floor. */
Sint32 GNumOutModels;
Sint32 GNumEdModels;
/** Whether the skater is below the water of a pool. */
Sint32 SkaterInPool;

/** Points of the outlines that the editor compares: their memory, the next free point in it and how many are in use. */
FP *FPBuf;
FP *CurrentFP;
Sint32 NumUsedFps;

/** Floor pieces of the active theme, by size, and the pieces with a meaning of their own. */
Sint32 Floor1X1Piece[EditorFloorPieceCount];
Sint32 Floor1X2Piece[EditorFloorPieceCount];
Sint32 Floor2X2Piece[EditorFloorPieceCount];
Sint32 RiserPiece;
Sint32 UnderConstructionPiece;
Sint32 RestartPiece[2];
Sint32 NumEditorPieces;

Sint32 LevelGenerator::GridCellWidth;
Sint32 LevelGenerator::GridCellHeight;
Sint32 LevelGenerator::OutRegion;

ModelFaceBlock *EditorInModel::spFaceBlock[MAX_FACE_BLOCKS];
Sint32 EditorInModel::sUnused;
Vector EditorOutModel::LightLoc[MaxLights];
Vector EditorOutModel::LightVect[MaxLights];
Sint32 EditorOutModel::DaMix;
Sint32 EditorOutModel::LightIntensity;
Sint32 EditorOutModel::FallOff;
Sint32 EditorOutModel::NumLights;
ModelFace2 *EditorOutModel::FaceBuf;
Sint32 EditorOutModel::CurrentFace;

/** Get memory for the squares of a park. */
void EditorGlobal_ReserveMapMemory(void)
{
    if (GenerateMap == 0)
    {
        GenerateMap = (GridCell **)Mem_New(MAX_GRID_SIZE * sizeof(GridCell *), BIGHEAP, 1);
        GenerateMap[0] = (GridCell *)Mem_New(MAX_GRID_CELLS * sizeof(GridCell), BIGHEAP, 1);
    }
}

/** Give the memory of the park back. */
void EditorGlobal_FreeMapMemory(void)
{
    if (GenerateMap)
    {
        Mem_Delete(GenerateMap[0]);
        Mem_Delete(GenerateMap);
    }
    GenerateMap = 0;
}

/**
 * Load the editor's code.  What follows the first node is never run.  The best
 * guess is that it is there so that the main program contains everything the
 * editor's code calls.
 */
void EditorGlobal_LoadModule(void)
{
    if (!ModuleLoaded)
    {
        Reloc_Load("EdMod", SMALLHEAP);
    }
    ModuleLoaded = true;
    delete new FakeRestartNode(0, 0, 0, 0, 0);
    if (!ModuleLoaded)
    {
        new FakeTerminatorNode();
        new FakeTrickobNode(0);
        FakeRailNode *pRail = new FakeRailNode(0);
        pRail->SetLinks(0, 0);
        MMU_InitLoadParkScreen(0, 0);
        MMU_InitSaveParkScreen(0, 0, 0);
        EditorGlobal_NewBuffer(0, 0);
    }
}

/** Throw the editor's code away. */
void EditorGlobal_UnloadModule(void)
{
    if (ModuleLoaded)
    {
        Reloc_Unload("EdMod");
    }
    ModuleLoaded = false;
}

/** Call one of the editor's functions by number. */
void EditorGlobal_CallModuleFunction(Sint32 function)
{
    Reloc_Call("EdMod", function, 0, 0);
}

/**
 * Move the water of an edited park's pools in the drawing order when the skater
 * goes in or out. The models of the water have no animation: their items keep the
 * place in the drawing order in Frame and Anim.
 */
void ChangePoolPushback(bool in_pool, Sint32 region)
{
    if (GEditedPark && SkaterInPool != in_pool)
    {
        Sint32 frameChange;
        Sint32 animChange;

        SkaterInPool = in_pool;
        if (in_pool)
        {
            frameChange = -POOL_PULL_FORWARD_AMOUNT;
            animChange = -POOL_PULL_FORWARD_AMOUNT;
        }
        else
        {
            frameChange = POOL_PULL_FORWARD_AMOUNT;
            animChange = POOL_PULL_FORWARD_AMOUNT;
        }

        Uint32 *pPSX = PSXRegion[region].pPSX;
        SItem *pItems = PSXFile_Items(pPSX);
        SModel **ppModels = PSXFile_ItemModels(pItems, GNumOutModels);
        for (Sint32 i = 0; i < GNumEdModels; i++)
        {
            if (ppModels[pItems[i].Model]->Flags & MODELFLAGS_VIDEO)
            {
                pItems[i].Frame += frameChange;
                pItems[i].Anim += animChange;
            }
        }
    }
}

/**
 * Get memory for the level made from a park.
 *
 * @param size  Number of bytes.
 * @param which_buffer  What it is for: 0 for the colors, 1 for the models, 2 for
 *                      the trigger file. It makes no difference.
 */
void *EditorGlobal_NewBuffer(Sint32 size, Sint32 which_buffer)
{
    return Mem_New(size, BIGHEAP, 1);
}
