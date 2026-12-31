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
#include "PLAYERS.h"
#include "PROMPTSCREENELEMENT.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "RAIL.h"
#include "RELOC.h"
#include "STATS.h"
#include "TRIG.h"
#include <LIBSN.H>
#include <STDIO.H>

/** Squares of the largest park, the longest side of any, and bytes of the table of its gaps. */
enum { MAX_GRID_CELLS = 900, MAX_GRID_SIZE = 60, GAP_TABLE_SIZE = LevelGenerator::MAX_GAPS * sizeof(GapInfo) };

/** How far the water of a pool moves in the drawing order. */
enum { POOL_PULL_FORWARD_AMOUNT = 127 };

/** The theme and the squares of the park, and the gaps in it. */
Sint32 GenerateThemeNumber = THEME_POWER_PLANT;
GridCell **GenerateMap = 0;
GapInfo *GenerateGapTable = 0;
Sint32 GridSizeX = 24;
Sint32 GridSizeZ = 24;
Sint32 GridSizeIndex = 1;

/** Sides of a park of each size, in squares. */
ParkSize GridSizeMap[] = {{16, 16}, {24, 24}, {30, 30}, {30, 18}, {60, 6}};

/** Gaps the player can make in the park editor. */
SGapTrick GeneratedGapTricks[] = {
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 0, 250, "[JUST ABOUT 25 CHARS --00]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 1, 250, "[JUST ABOUT 25 CHARS --01]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 2, 250, "[JUST ABOUT 25 CHARS --02]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 3, 250, "[JUST ABOUT 25 CHARS --03]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 4, 250, "[JUST ABOUT 25 CHARS --04]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 5, 250, "[JUST ABOUT 25 CHARS --05]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 6, 250, "[JUST ABOUT 25 CHARS --06]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 7, 250, "[JUST ABOUT 25 CHARS --07]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 8, 250, "[JUST ABOUT 25 CHARS --08]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 9, 250, "[JUST ABOUT 25 CHARS --09]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 10, 250, "[JUST ABOUT 25 CHARS --10]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 11, 250, "[JUST ABOUT 25 CHARS --11]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 12, 250, "[JUST ABOUT 25 CHARS --12]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 13, 250, "[JUST ABOUT 25 CHARS --13]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 14, 250, "[JUST ABOUT 25 CHARS --14]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, FirstParkGap + 15, 250, "[JUST ABOUT 25 CHARS --15]"},
    {0, SGapTrick::NoGoal, SGapTrick::EndOfGaps, 0, 0},
};

/** Points a gap can be worth, and the types it can have. */
Sint32 EditorGapPoints[] = {50, 100, 150, 200, 300, 400, 500, 750, 1000, 1250, 1500, 1750, 2000, 2500, 3000, 5000};
Sint32 EditorGapType[] = {
    SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_WALLRIDE_CANCELS | SGapTrick::GAP_MANUAL_CANCELS,
    SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_WALLRIDE_CANCELS | SGapTrick::GAP_END_ON_RAIL | SGapTrick::GAP_MANUAL_CANCELS,
    SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_WALLRIDE_CANCELS | SGapTrick::GAP_END_IN_MANUAL,
    SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_MANUAL_CANCELS | SGapTrick::GAP_AIR_CANCELS,
};

/** Height below which a skater is in a pool. */
Sint32 SKATER_IN_POOL_Y = 10 * ONE;

GridCell **LevelGenerator::GridTab = 0;
GapInfo *LevelGenerator::GapTab = 0;

Sint32 EditorInModel::sCurrentFaceBlock = -1;
Uint8 *EditorOutModel::IntensityLookup = 0;
Uint8 *EditorOutModel::MixLookup = 0;
Sint32 EditorOutModel::NumUsedFaces = 0;

/** True while the editor's code is loaded. */
static bool ModuleLoaded = false;

/** Whether the level is a park made by the player. */
Sint32 GEditedPark;
/** Region of the level made from the park. */
Sint32 GenerateRegion;
/** What the memory of the park holds, one of EMapState. */
Sint32 GenerateMapState;
/** Whether there is no park to skate in. */
bool EmptyCustomPark;
/** Models of the level made from the park, and how many of them are pieces and floor. */
Sint32 GNumOutModels;
Sint32 GNumEdModels;
/** Whether the skater is below the water of a pool. */
Sint32 SkaterInPool;

// What the editor's own code keeps here while other code takes its place.
FP *FPBuf;
FP *CurrentFP;
Sint32 NumUsedFps;

char SelectManager::spGapMessageStr[GapMessageSize];
bool LevelEditor::sOutOfResources;

/** Floor pieces of the active theme, by size, and the pieces with a meaning of their own. */
Sint32 Floor1X1Piece[EditorFloorPieceCount];
Sint32 Floor1X2Piece[EditorFloorPieceCount];
Sint32 Floor2X2Piece[EditorFloorPieceCount];
Sint32 RiserPiece;
Sint32 NotInDemoPiece;
Sint32 RestartPiece[2];
Sint32 NumEditorPieces;
Sint32 GapEditorPiece;
Sint32 HorsePiece;
Sint32 PungeePiece;
Sint32 WallPiece;
Sint32 PillarPiece;

bool FaceRemovalBailed;

Sint32 LevelGenerator::GridCellWidth;
Sint32 LevelGenerator::GridCellHeight;
Sint32 LevelGenerator::OutRegion;
Sint32 LevelGenerator::sNumFacesInPark;

ModelFaceBlock *EditorInModel::spFaceBlock[MAX_FACE_BLOCKS];
Sint32 EditorInModel::sUnused[2];
Vector EditorOutModel::LightLoc[MaxLights];
Vector EditorOutModel::LightVect[MaxLights];
Sint32 EditorOutModel::DaMix;
Sint32 EditorOutModel::LightIntensity;
Sint32 EditorOutModel::FallOff;
Sint32 EditorOutModel::NumLights;
ModelFace2 *EditorOutModel::FaceBuf;
Sint32 EditorOutModel::CurrentFace;

/** Get memory for the squares and the gaps of a park, and start with an empty one. */
void EditorGlobal_ReserveMapMemory(void)
{
    if (GenerateMap == 0)
    {
        GenerateMap = (GridCell **)Mem_New(MAX_GRID_SIZE * sizeof(GridCell *), BIGHEAP, 1);
        GenerateMap[0] = (GridCell *)Mem_New(MAX_GRID_CELLS * sizeof(GridCell), BIGHEAP, 1);
    }
    if (GenerateGapTable == 0)
    {
        GenerateGapTable = (GapInfo *)Mem_New(GAP_TABLE_SIZE, BIGHEAP, 1);
    }
    GenerateMapState = MAP_NEW;
    SetParkNameOrEmpty(0, true);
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
    if (GenerateGapTable)
    {
        Mem_Delete(GenerateGapTable);
    }
    GenerateGapTable = 0;
    GenerateMapState = MAP_NONE;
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
    delete new FakeRestartNode(0, 0, 0, 0, 0, 0, 0);
    if (!ModuleLoaded)
    {
        new FakeTerminatorNode();
        new FakeTrickobNode(0);
        FakeRailNode *pRail = new FakeRailNode(0);
        pRail->SetLinks(0, 0);
        new FakeGapNode(0, 0, 0);
        new FakeKillNode(0, 0);
        PromptScreenElement *pPrompt = new PromptScreenElement(0, 0, 0, 0, 0, StartAtHome, StartAtHome);
        pPrompt->setString("ggg");
        MMU_InitLoadParkScreen(0, 0);
        MMU_InitSaveParkScreen(0, 0, 0, true);
        EditorGlobal_NewBuffer(0, 0);
        ParkLoader *pLoader = new ParkLoader(0, 0, 0, 0);
        pLoader->draw();
        pLoader->update();
        SlicedImage2 *pImage;
        pImage->GetClut();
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
void EditorGlobal_CallModuleFunction(Sint32 function, Uint32 *pData)
{
    Reloc_Call("EdMod", function, 0, pData);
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

/** Name the park, or call it empty if there is no name. */
void SetParkNameOrEmpty(const char *pName, bool notOnCard)
{
    if (pName)
    {
        EmptyCustomPark = false;
        sprintf(Levels[CUSTOMLEVEL].pLevelName, "%s", pName);
    }
    else
    {
        EmptyCustomPark = true;
        sprintf(Levels[CUSTOMLEVEL].pLevelName, "empty park");
    }
    if (notOnCard)
    {
        MMU_UseQuickParkSave = 0;
    }
}

/** Open the memory card screen, or a menu with the parks on the PC. */
ParkLoader::ParkLoader(Sint32 type, Uint32 *pPark, Sint32 size, Sint32 padNumber)
{
    mpPark = pPark;
    mSize = size;
    mPadNumber = padNumber;
    if (type == LOAD_PC || type == SAVE_PC)
    {
        mSource = FROM_PC;
    }
    else
    {
        mSource = FROM_CARD;
    }
    mSaving = type == SAVE_PC;

    switch (mSource)
    {
    case FROM_CARD: MMU_InitLoadParkScreen(mpPark, SAVE_PARK_SIZE); break;
    case FROM_PC:
    {
        Sint32 ids[ParkFileCount];
        ReadNames();
        for (Sint32 i = 0; i < ParkFileCount; i++)
        {
            ids[i] = i;
        }
        mpMenu = new TextMenuWrapper(mNames, ids, ParkFileCount, "ingame1.fnt", true);
        mpMenu->PadNumber = mPadNumber;
        mpMenu->DelayHeld = true;
        break;
    }
    }
}

/** Close the menu or the memory card screen. */
ParkLoader::~ParkLoader()
{
    switch (mSource)
    {
    case FROM_CARD:
        if (MMU_IngameScreenExists())
        {
            MMU_FreeIngameScreen(MEMRESULT_BACK);
        }
        break;
    case FROM_PC:
        Mem_Delete(mpNameFile);
        delete mpMenu;
        break;
    }
}

/** Draw the menu or the memory card screen. */
void ParkLoader::draw()
{
    switch (mSource)
    {
    case FROM_CARD: MMU_DrawIngameScreen(); break;
    case FROM_PC: mpMenu->Menu->draw(); break;
    }
}

/** Read the pads, and load or save the park that was chosen. Returns BUSY, DONE or CANCELED. */
Sint32 ParkLoader::update()
{
    switch (mSource)
    {
    case FROM_CARD:
    {
        Sint32 player = GActivePlayer;
        GActivePlayer = mPadNumber;
        mResult = MMU_UpdateIngameScreen();
        if (mResult == DONE)
        {
            MMU_GetUserFileName(Levels[CUSTOMLEVEL].pLevelName);
            SetParkNameOrEmpty(Levels[CUSTOMLEVEL].pLevelName, false);
        }
        GActivePlayer = player;
        break;
    }
    case FROM_PC:
        if (mpMenu->TestComplete())
        {
            Uint32 park = mpMenu->GetHighlightedId();
            if (park < ParkFileCount)
            {
                char fileName[16];
                sprintf(fileName, "park%d.prk", park);
                if (!mSaving)
                {
                    FileIO_Open(fileName);
                    FileIO_Load(mpPark);
                    FileIO_Sync();
                }
                else
                {
                    PCinit();
                    Uint16 file = PCcreat(fileName, 0);
                    PClseek(file, 0, 0);
                    PCwrite(file, (char *)mpPark, mSize);
                    PCclose(file);
                }
                SetParkNameOrEmpty(mNames[park], true);
                mResult = DONE;
            }
            else
            {
                mResult = CANCELED;
            }
        }
        else
        {
            mResult = BUSY;
        }
        mpMenu->HandleInput();
        break;
    }
    return mResult;
}

/** Read the names of the parks on the PC.  Each one stands between a "$" and the end of its line. */
void ParkLoader::ReadNames()
{
    mpNameFile = (char *)Mem_New(FileIO_Open("CDParks.txt"), SMALLHEAP, 1);
    FileIO_Load(mpNameFile);
    FileIO_Sync();

    char *pText = mpNameFile;
    for (Sint32 i = 0; i < ParkFileCount; i++)
    {
        while (*pText != '$')
        {
            pText++;
        }
        pText++;
        mNames[i] = pText;
        while (*pText != '\r')
        {
            pText++;
        }
        *pText = 0;
    }
}

/** What the rail materials from FirstSwapMaterial on become: a row for each, a column for each theme in the order of EEditorTheme. */
Uint8 EditorSwapRailMaterial[SwapMaterialCount][EditorThemeCount] = {
    {RAIL_CONCRETE, RAIL_METAL, RAIL_CONCRETE, RAIL_METAL},
    {RAIL_WOOD, RAIL_METAL, RAIL_WOOD, RAIL_METAL},
    {RAIL_CONCRETE, RAIL_WOOD, RAIL_CONCRETE, RAIL_WOOD},
};
