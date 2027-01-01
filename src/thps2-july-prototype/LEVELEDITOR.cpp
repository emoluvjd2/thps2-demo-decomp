// LEVELEDITOR.cpp -- The park editor: its code module, main loop, menus, piece
// selection, camera and cursor.

#include "TYPES.h"
#include "CAREER.h"
#include "DB.h"
#include "EDITORGLOBAL.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "EDITORPIECES.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "GLEVEL.h"
#include "IMAGE.h"
#include "LEVELEDITOR.h"
#include "LEVELGENERATOR.h"
#include "LOCALTXT.h"
#include "M3D.h"
#include "M3DZONE.h"
#include "MAIN.h"
#include "MEM.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "PDOUBLEBUFFER.h"
#include "PROMPTSCREENELEMENT.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "RCOSSIN.h"
#include "RELOC.h"
#include "SCAMERA.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "SKATERVAB.h"
#include "SMODEL.h"
#include "SOUNDLEVELS.h"
#include "MODELBOUNDS.h"
#include "SPOOL.h"
#include "TRIG.h"
#include "UTILS.h"
#include <LIBETC.H>
#include <LIBGPU.H>
#include <LIBGTE.H>
#include <STDIO.H>
#include "COLORMENUITEM.h"

enum {
    /** Bytes for a park that comes with the game. */
    PremadeBufferSize = 0x2000,
    GapTypeCount = 4,
    GapPointsCount = 16,
    /** Quarter turns that a piece or one side of a gap can have. */
    RotationCount = 4,
    /** Squares that an end of a gap can go past the model. */
    MaxGapReach = 3,
    /** Color of the lines of gaps. */
    GapLineColor = 0xFF8080,
    /** Entries of the ordering table between the piece and the park behind or in front of it. */
    CursorDepth = 100,
    /** M3d_OTPushback for the models of the park. */
    ParkPushback = 1024,
    /** A camera closer to the front of a wall than the range is put behind it by the gap. */
    CameraWallRange = 30,
    CameraWallGap = 2
};

/** Frames between two steps of the cursor while a direction is held. */
enum { MAX_PAD_WAIT = 4 };

static void EdMod_CleanUp(void);
static void EdMod_SetupGenerator(LevelGenerator **ppGenerator, bool gameBuild);

/** Angles and distances of the editor's cameras. */
enum {
    DefaultHeading = 3 * QuarterTurn,
    /** Angle >> QuarterTurnShift is the number of quarter turns. */
    QuarterTurnShift = 10,
    IsometricAngle = 340,
    CameraRadius = 2000,
    OverheadHeight = 2000 * ONE,
    SideViewHeight = 1732 * ONE,
    HighViewHeight = 4000 * ONE
};

/** Tell the main program what this code module offers. */
void EdMod_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = EdMod_CleanUp;
    pModule->user_functions[ED_LAUNCH_EDITOR] = EdMod_LaunchEditor;
    pModule->user_functions[ED_GENERATE_PARK] = EdMod_GeneratePark;
    pModule->user_functions[ED_UNLOAD_PARK] = EdMod_UnloadPark;
    pModule->user_functions[ED_GENERATE_SAVE_BUFFER] = EdMod_GenerateSaveBuffer;
}

/** Nothing is left to clean up when the module is thrown away. */
static void EdMod_CleanUp(void)
{
}

/** Run the park editor for the main program. */
void EdMod_LaunchEditor(const Uint32 *p_in, Uint32 *p_out)
{
    LevelEditor_Main();
}

/** Build the level to skate in from the player's park. */
void EdMod_GeneratePark(const Uint32 *p_in, Uint32 *p_out)
{
    LevelGenerator *pGenerator;
    EdMod_SetupGenerator(&pGenerator, true);
    delete pGenerator;
}

/** Throw the level that was made from the park away. */
void EdMod_UnloadPark(const Uint32 *p_in, Uint32 *p_out)
{
    LevelGenerator::UnloadOutPSX(false);
}

/** Make a copy of the park to save, and return where it is and its size. */
void EdMod_GenerateSaveBuffer(const Uint32 *p_in, Uint32 *p_out)
{
    p_out[1] = LevelGenerator::SaveMapToBuffer((Uint32 **)&p_out[0]);
}

/**
 * Create a level generator and let it build the present park.
 *
 * A park that nobody has edited yet starts empty.  One that was read from a
 * memory card is still in the form of the file and is unpacked first.
 *
 * @param ppGenerator Where the generator goes.
 * @param gameBuild   Whether the level is to be skated in; it then gets a
 *                    trigger file as well.
 */
static void EdMod_SetupGenerator(LevelGenerator **ppGenerator, bool gameBuild)
{
    LevelGenerator *pGenerator = new LevelGenerator(gameBuild);
    *ppGenerator = pGenerator;

    if (GenerateMapState == MAP_NEW)
    {
        LevelGenerator::Init(true);
        GenerateMapState = MAP_READY;
    }

    if (GenerateMapState == MAP_PACKED)
    {
        GenerateMapState = MAP_READY;
        Uint32 *pBuffer = (Uint32 *)Mem_New(SAVE_PARK_SIZE, SMALLHEAP, 1, 0);
        Mem_Copy(pBuffer, GenerateMap[0], SAVE_PARK_SIZE);
        LevelGenerator::Init(false);
        MapInfo info;
        LevelGenerator::LoadMapFromBuffer(pBuffer, &info);
        Mem_Delete(pBuffer);
        GenerateThemeNumber = NoTheme;
        GridSizeIndex = NoParkSize;
        pGenerator->NewThemeOrMap(info.theme, info.gridSizeIndex, false);
    }
    else
    {
        Sint32 theme = GenerateThemeNumber;
        Sint32 size = GridSizeIndex;
        GenerateThemeNumber = NoTheme;
        GridSizeIndex = NoParkSize;
        pGenerator->NewThemeOrMap(theme, size, false);
    }

    pGenerator->CreatePSX(&GenerateRegion, true);
    if (gameBuild) pGenerator->FakeTrig();
}

/**
 * Run the park editor: create it, then draw and update it until the player
 * leaves or resets the game, and destroy it.  Each picture stays for at least
 * two vertical blanks.
 */
void LevelEditor_Main(void)
{
    LevelEditor *Ed = new LevelEditor;

    while (1)
    {
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();
        FrontEnd2_UpdateMusicLoop();
        Ed->Draw();
        M3d_RenderCleanup();
        if (Ed->Update()) break;

        ForceWireFrameColor = 0;
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }
        Db_DisplayDraw();
        PollHost();
        if (SoftReboot()) break;
    }

    delete Ed;
}

/**
 * Load the fonts of the editor and build the park as the player left it, with
 * the cursor in the middle and the first piece selected.
 */
LevelEditor::LevelEditor()
{
    NewTheme = NoTheme;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    printf("Welcome to the Level Editor, address %x\n", this);
    CreateMenu();
    Db_Init(0, 0);

    FontManager::LoadFont("ingame1.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    FontManager::LoadFont("s2font2.fnt");
    mNameFont = *FontManager::GetFont("ingame1.fnt");
    mNameFont.JustX = JUST_CENTER;
    mNameFont.JustY = JUST_BASELINE;
    mNameFont.setRGB(128, 128, 128);
    mNameFont.SpaceX = 2;
    mNameFont.SpaceY = 2;
    mNameFont.Scale = NormalTextScale;
    mNameFont.Shadow = true;
    mNameFont.ShadowDx = 2;
    mNameFont.ShadowDy = 2;

    mpGapSprite = new Sprite2("s2gap.bmp", 1, 0, 0);
    mpGapSprite->removeFromMemory();
    mpGapSprite->JustX = JUST_CENTER;
    mpGapSprite->JustY = JUST_CENTER;

    PieceManager = new SelectManager;
    mCamera = new EditorCamera;
    mCursor = new Cursor;

    EdMod_SetupGenerator(&Gen, false);
    mRegion = LevelGenerator::OutRegion;
    PieceManager->ChangeCategory(0);
    PieceManager->SetTheme(GenerateThemeNumber, GridSizeIndex);
    mCursor->Init(Gen);
    PieceManager->SetMaxAvailableMemory();
    pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
    sOutOfResources = false;
    printf("mRegion is %d\n", mRegion);
    mCursor->SetPiece(PieceManager->GetPieceIndex());

    mCursor->SetCameraTargetVector(mCamera->GetCameraTargetVector());

    mViewPort.xR = SCREENWIDTH;
    mViewPort.yB = SCREENHEIGHT;
    mViewPort.xL = 0;
    mViewPort.yT = 0;
    mViewPort.Hither = DefaultHither;
    mViewPort.Yon = DefaultYon;
    mViewPort.TanHalf = FullViewTanHalf;
    mTime = VSync(-1);
    Pad_ClearTriggers(Pad);
    mPadWait = 0;
}

/** Throw away the level, the parts of the editor and its open menus. */
LevelEditor::~LevelEditor()
{
    delete mCamera;
    delete mCursor;
    LevelGenerator::UnloadOutPSX(true);
    delete Gen;
    delete PieceManager;
    delete mpGapSprite;
    FontManager::UnloadFont("ingame1.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    M3d_OTPushback = 0;
    M3d_OTPushback2 = 0;
    pCurrentViewport = (SViewport *)-1;

    delete Wrapper;
    delete mpNameControl;
    delete mpLoader;
}

/**
 * Draw the park, the piece under the cursor, and what is open above them.
 *
 * What stands behind the piece is drawn first and what stands in front of it
 * last.  That needs the models in order; while they are still being sorted,
 * and while a gap is adjusted, the piece simply comes after the park.
 */
void LevelEditor::Draw()
{
    SCamera *C = MikeCamera;
    PieceManager->Draw();

    if (MenuState == SAVE && !mStartSave) MMU_DrawIngameScreen();
    if (mpLoader) mpLoader->draw();
    if (Wrapper) Wrapper->Menu->draw();

    if (MenuState == GAP_POINTS)
    {
        char text[40];

        mNameFont.draw(256, 38, GameText.pChoosePointValueForGap, 0);
        sprintf(text, "%s: %d", GameText.pCurrentValue, EditorGapPoints[LevelGenerator::GapTab[mEditGapIndex].points]);
        mNameFont.draw(256, 53, text, 0);
    }

    if (CursorState == EDITOR_GAP_MENU && (MenuState == GAP_MENU || MenuState == GAP_TYPE)) mpGapSprite->draw(256, 48, 0);

    M3d_RenderSetup(C, &mViewPort, pDoubleBuffer->OrderingTable);
    ForceWireFrameColor = M3dWireGreen;

    if (Gen->CurrentSortModel || CursorState == EDITOR_ADJUSTING_GAP)
    {
        M3d_Render(pItemList);
        M3d_OTPushback = 0;
        M3d_OTPushback2 = 0;
        mCursor->Draw();
        M3d_OTPushback = ParkPushback;
        M3d_OTPushback2 = ParkPushback;
    }
    else
    {
        CurrentOrderingTable += 2 * CursorDepth;
        mCursor->PushbackPieces(true);
        M3d_Render(pItemList);

        M3d_OTPushback = 0;
        M3d_OTPushback2 = 0;
        CurrentOrderingTable -= CursorDepth;
        mCursor->Draw();

        M3d_OTPushback = ParkPushback;
        M3d_OTPushback2 = ParkPushback;
        CurrentOrderingTable -= CursorDepth;
        mCursor->PushbackPieces(false);
        M3d_Render(pItemList);
    }

    ForceWireFrameColor = GapLineColor;
    if (Gen->mpFirstGapItem) M3d_Render(Gen->mpFirstGapItem);
}

/**
 * Do what the player asks for, then move the cursor and the camera.
 *
 * A park that was loaded, a new empty park and a new theme are built here,
 * right after the menu asked for them.
 *
 * @return Whether the player leaves the editor.
 */
bool LevelEditor::Update()
{
    if (mPadWait != 0) mPadWait--;

    UpdateCursor();
    if (MenuState == DONE) return true;

    if (DidLoad)
    {
        DidLoad = false;
        mPendingGapIndex = NoGap;
        mCursor->Move(0, 0, 0);
        Gen->NewThemeOrMap(NewTheme, mNewMapIndex, false);
        PieceManager->SetMaxAvailableMemory();
        Gen->CreatePSX(&mRegion, true);
        CheckResources();
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
        mCursor->Move(GridSizeMap[mNewMapIndex].X >> 1, 0, GridSizeMap[mNewMapIndex].Z >> 1);
        NewTheme = NoTheme;
    }

    if (DidNewPark)
    {
        DidNewPark = false;
        mPendingGapIndex = NoGap;
        PieceManager->SetTheme(NoTheme, mNewMapIndex);
        PieceManager->ChangePiece(0);
        mCursor->SetPiece(PieceManager->GetPieceIndex());
        mCursor->Move(0, 0, 0);
        Gen->NewThemeOrMap(NoTheme, mNewMapIndex, true);
        PieceManager->SetMaxAvailableMemory();
        Gen->CreatePSX(&mRegion, true);
        CheckResources();
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
        SetParkNameOrEmpty("unsaved park", true);
        mCursor->Move(GridSizeMap[mNewMapIndex].X >> 1, 0, GridSizeMap[mNewMapIndex].Z >> 1);
    }

    if (DidSwitchTheme)
    {
        DidSwitchTheme = false;
        Gen->NewThemeOrMap(NewTheme, NoParkSize, false);
        PieceManager->SetMaxAvailableMemory();
        Gen->CreatePSX(&mRegion, true);
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
        mCursor->Move(mCursor->X, mCursor->Y, mCursor->Z);
        NewTheme = NoTheme;
    }

    Gen->UpdateGapDisplay(PieceManager->GetPieceIndex() == GapEditorPiece);
    mCursor->Update();
    mCamera->SetTarget(mCursor->CameraX, 0, mCursor->CameraZ);
    mCamera->Update();
    PieceManager->Update();
    return false;
}

/**
 * Handle the editor controller buttons, piece/category selection, placement,
 * removal, and directional cursor movement.
 */
void LevelEditor::HandleInput()
{
    if (Pad[0].Square.Triggered != 0)
    {
        Pad[0].Square.Triggered = 0;
        mCamera->Rotate();
        mCursor->SetCameraTargetVector(mCamera->GetCameraTargetVector());
        Gen->ResortGrid = true;
    }

    if (Pad[0].Circle.Triggered != 0)
    {
        Pad[0].Circle.Triggered = 0;
        mCursor->Rotate(1);
    }

    if (Pad[0].Select.Triggered != 0)
    {
        Pad[0].Select.Triggered = 0;
        mCamera->SwitchType();
        mCursor->SetCameraTargetVector(mCamera->GetCameraTargetVector());
        Gen->ResortGrid = true;
    }

    if (Pad[0].X.Triggered != 0)
    {
        Pad[0].X.Triggered = 0;
        PlacePiece();
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
    }

    if (Pad[0].Triangle.Triggered != 0)
    {
        Pad[0].Triangle.Triggered = 0;
        RemovePiece();
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
    }

    if (Pad[0].LeftTwo.Triggered != 0)
    {
        Pad[0].LeftTwo.Triggered = 0;
        PieceManager->ChangeCategory(-1);
        mCursor->SetPiece(PieceManager->GetPieceIndex());
    }

    if (Pad[0].LeftOne.Triggered != 0)
    {
        Pad[0].LeftOne.Triggered = 0;
        PieceManager->ChangeCategory(1);
        mCursor->SetPiece(PieceManager->GetPieceIndex());
    }

    if (Pad[0].RightTwo.Triggered != 0)
    {
        Pad[0].RightTwo.Triggered = 0;
        PieceManager->ChangePiece(-1);
        mCursor->SetPiece(PieceManager->GetPieceIndex());
    }

    if (Pad[0].RightOne.Triggered != 0)
    {
        Pad[0].RightOne.Triggered = 0;
        PieceManager->ChangePiece(1);
        mCursor->SetPiece(PieceManager->GetPieceIndex());
    }

    Sint32 press = DIRECTION_NONE;
    if ((Pad[0].Left.Pressed != 0 && mPadWait == 0) || Pad[0].Left.Triggered != 0)
    {
        mPadWait = MAX_PAD_WAIT;
        press = DIRECTION_LEFT;
        if (Pad[0].Left.Triggered != 0)
        {
            Pad[0].Left.Triggered = 0;
        }
    }

    if ((Pad[0].Right.Pressed != 0 && mPadWait == 0) || Pad[0].Right.Triggered != 0)
    {
        mPadWait = MAX_PAD_WAIT;
        press = DIRECTION_RIGHT;
        if (Pad[0].Right.Triggered != 0)
        {
            Pad[0].Right.Triggered = 0;
        }
    }

    if ((Pad[0].Up.Pressed != 0 && mPadWait == 0) || Pad[0].Up.Triggered != 0)
    {
        mPadWait = MAX_PAD_WAIT;
        press = DIRECTION_UP;
        if (Pad[0].Up.Triggered != 0)
        {
            Pad[0].Up.Triggered = 0;
        }
    }

    if ((Pad[0].Down.Pressed != 0 && mPadWait == 0) || Pad[0].Down.Triggered != 0)
    {
        mPadWait = MAX_PAD_WAIT;
        press = DIRECTION_DOWN;
        if (Pad[0].Down.Triggered != 0)
        {
            Pad[0].Down.Triggered = 0;
        }
    }

    if (press != DIRECTION_NONE)
    {
        press = mCamera->TranslatePress(press);
        mCursor->Move(press);
        if (PieceManager->mNextMessage == SelectManager::PIECE_ALREADY_IN_GAP) PieceManager->mNextMessage = SelectManager::SELECT_SECOND_PIECE;
    }
}

/**
 * Handle the buttons while one side of a gap is adjusted: turn the camera, turn
 * that side around the model, and move the ends of the line.
 *
 * An end can go up to three squares past the model, and not out of the park.
 */
void LevelEditor::HandleGapAdjustInput()
{
    bool changed = false;
    Sint32 rot = LevelGenerator::GapTab[mEditGapIndex].side[mEditGapHalf];
    Sint32 left = LevelGenerator::GapTab[mEditGapIndex].extendLeft[mEditGapHalf];
    Sint32 right = LevelGenerator::GapTab[mEditGapIndex].extendRight[mEditGapHalf];
    Sint32 x = LevelGenerator::GapTab[mEditGapIndex].x[mEditGapHalf];
    Sint32 y = LevelGenerator::GapTab[mEditGapIndex].y[mEditGapHalf];
    Sint32 z = LevelGenerator::GapTab[mEditGapIndex].z[mEditGapHalf];
    EditorOutModel *pModel = Gen->OutModelMap[z][x].modelInSlot[y];
    Sint32 width = pModel->WCell;
    Sint32 length = pModel->LCell;

    if (Pad[0].Square.Triggered)
    {
        Pad[0].Square.Triggered = 0;
        mCamera->Rotate();
        mCursor->SetCameraTargetVector(mCamera->GetCameraTargetVector());
        Gen->ResortGrid = true;
    }

    if (Pad[0].Circle.Triggered)
    {
        Pad[0].Circle.Triggered = 0;
        rot++;
        if (rot == RotationCount) rot = 0;
        left = 0;
        right = 0;
        changed = true;
        LevelGenerator::GapTab[mEditGapIndex].side[mEditGapHalf] = rot;
    }

    switch (Menu_GetPress(0))
    {
    case PressLeft:
        left++;
        changed = true;
        break;
    case PressRight:
        left--;
        changed = true;
        break;
    case PressUp:
        right++;
        changed = true;
        break;
    case PressDown:
        right--;
        changed = true;
        break;
    }

    switch (rot)
    {
    case 0:
        if (z + length + left > GridSizeZ) left = -1;
        if (z - right < 0) right = -1;
        break;
    case 1:
        if (x + width + left > GridSizeX) left = -1;
        if (x - right < 0) right = -1;
        break;
    case 2:
        if (z - left < 0) left = -1;
        if (z + length + right > GridSizeZ) right = -1;
        break;
    case 3:
        if (x - left < 0) left = -1;
        if (x + width + right > GridSizeX) right = -1;
        break;
    }

    if (changed)
    {
        if (left >= 0 && left <= MaxGapReach) LevelGenerator::GapTab[mEditGapIndex].extendLeft[mEditGapHalf] = left;
        if (right >= 0 && right <= MaxGapReach) LevelGenerator::GapTab[mEditGapIndex].extendRight[mEditGapHalf] = right;
        Gen->RebuildGapPiece(mEditGapIndex, mEditGapHalf);
    }
}

/** Start with nothing open and nothing to do. */
void LevelEditor::CreateMenu()
{
    MenuState = NOTHING;
    Wrapper = 0;
    mpNameControl = 0;
    DidLoad = false;
    DidNewPark = false;
    DidSwitchTheme = false;
    mStartSave = false;
    CursorState = EDITOR_PLACING;
    mPendingGapIndex = NoGap;
    mpLoader = 0;
}

/** Give a park that is about to be saved an empty table of high scores. */
static inline void ClearParkHighScores()
{
    for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
    {
        for (Sint32 j = 0; j < SHighScore::NameLength; j++)
            GCareer.HighScore[CUSTOMLEVEL][i].Name[j] = 'A';
        GCareer.HighScore[CUSTOMLEVEL][i].Skater = 0;
        GCareer.HighScore[CUSTOMLEVEL][i].Score = 0;
    }
}

/**
 * Run the open menu or memory card screen, and act on the player's choice.
 *
 * Every menu is created in its first frame.  When the controller is taken out
 * the open menu closes, and the card screens count as canceled.
 */
void LevelEditor::UpdateMenu()
{
    switch (MenuState)
    {
    case NOTHING: break;

    case MAIN:
        if (!Wrapper)
        {
            char *names[8] = {GameText.pEditorContinue,
                              GameText.pTestPlay,
                              GameText.pNewPark,
                              GameText.pSetTheme,
                              GameText.pEditorSave,
                              GameText.pEditorLoad,
                              GameText.pPreMadeParks,
                              GameText.pExitEditor};
            Sint32 ids[8] = {SELECT_CONTINUE, SELECT_PLAY, SELECT_NEW_PARK, SELECT_THEME, SELECT_SAVE, SELECT_LOAD, SELECT_PREMADE_PARKS, SELECT_QUIT};
            Wrapper = new TextMenuWrapper(names, ids, 8, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            LastMenuState = MAIN;
            switch (Wrapper->GetHighlightedId())
            {
            case SELECT_QUIT:
                FrontEnd2_PlayFromEditor = 0;
                MenuState = SAVE_BEFORE_QUIT;
                break;
            case SELECT_NEW_PARK: MenuState = NEW_PARK; break;
            case SELECT_SAVE:
                mStartSave = true;
                MenuState = SAVE;
                break;
            case SELECT_LOAD: MenuState = LOAD; break;
            case SELECT_CONTINUE:
            default: MenuState = NOTHING; break;
            case SELECT_PLAY:
                MenuState = DONE;
                FrontEnd2_PlayFromEditor = 1;
                FrontEnd2_TwoPlayer = false;
                break;
            // The menu does not offer this choice.
            case SELECT_PLAY_2P:
                MenuState = DONE;
                FrontEnd2_PlayFromEditor = 1;
                FrontEnd2_TwoPlayer = true;
                break;
            case SELECT_THEME: MenuState = SET_THEME; break;
            case SELECT_PREMADE_PARKS: MenuState = LOAD_PREMADE; break;
            }
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case SET_THEME:
        if (!Wrapper)
        {
            char *names[EditorThemeCount] = {GameText.pPowerPlant, GameText.pIndustrial, GameText.pOutdoor, GameText.pSchool};
            Sint32 ids[EditorThemeCount] = {THEME_POWER_PLANT, THEME_INDUSTRIAL, THEME_OUTDOOR, THEME_SCHOOL};
            Wrapper = new TextMenuWrapper(names, ids, EditorThemeCount, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            NewTheme = Wrapper->GetHighlightedId();
            if (NewTheme == NoTheme)
            {
                MenuState = MAIN;
            }
            else
            {
                MenuState = NOTHING;
                DidSwitchTheme = true;
            }
            LastMenuState = SET_THEME;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case LOAD:
        PieceManager->SetMenuState(SelectManager::MENU_HIDDEN);
        if (!mpLoader)
        {
            mpLoadBuffer = (Uint32 *)Mem_New(SAVE_PARK_SIZE, SMALLHEAP, 1, 0);
            mpLoader = new ParkLoader(ParkLoader::MEMORY_CARD, mpLoadBuffer, 0, 0);
        }
        else
        {
            Sint32 result;
            if (CursorState == EDITOR_NO_CONTROLLER)
                result = ParkLoader::CANCELED;
            else
                result = mpLoader->update();

            if (result != ParkLoader::BUSY)
            {
                switch (result)
                {
                case ParkLoader::DONE:
                    LevelGenerator::LoadMapFromBuffer(mpLoadBuffer, &mMapInfo);
                    DidLoad = true;
                    MenuState = NOTHING;
                    NewTheme = mMapInfo.theme;
                    mNewMapIndex = mMapInfo.gridSizeIndex;
                    break;
                case ParkLoader::CANCELED: MenuState = MAIN; break;
                }
                Mem_Delete(mpLoadBuffer);
                mpLoadBuffer = 0;
                delete mpLoader;
                mpLoader = 0;
            }
        }
        break;

    case SAVE:
    {
        Sint32 result;

        PieceManager->SetMenuState(SelectManager::MENU_HIDDEN);
        if (mStartSave)
        {
            mStartSave = false;
            ClearParkHighScores();
            Sint32 size = LevelGenerator::SaveMapToBuffer(&mpSaveBuffer);
            MMU_InitSaveParkScreen(mpSaveBuffer, size, 1, false);
        }

        if (CursorState == EDITOR_NO_CONTROLLER)
            result = ParkLoader::CANCELED;
        else
            result = MMU_UpdateIngameScreen();

        if (result != ParkLoader::BUSY)
        {
            char name[32];

            switch (result)
            {
            case ParkLoader::DONE:
                MMU_GetUserFileName(name);
                SetParkNameOrEmpty(name, false);
                if (LastMenuState == SAVE_BEFORE_QUIT)
                    MenuState = DONE;
                else
                    MenuState = NOTHING;
                break;
            case ParkLoader::CANCELED: MenuState = MAIN; break;
            }
            Mem_Delete(mpSaveBuffer);
            MMU_FreeIngameScreen(result);
        }
        break;
    }

    case NEW_PARK:
        if (!Wrapper)
        {
            char *names[NUM_PARK_SIZES] = {GameText.pSize16By16, GameText.pSize24By24, GameText.pSize30By30, GameText.pSize30By18, GameText.pSize60By6};
            Sint32 ids[NUM_PARK_SIZES] = {PARK_16_BY_16, PARK_24_BY_24, PARK_30_BY_30, PARK_30_BY_18, PARK_60_BY_6};
            Wrapper = new TextMenuWrapper(names, ids, NUM_PARK_SIZES, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            mNewMapIndex = Wrapper->GetHighlightedId();
            if (mNewMapIndex == NoParkSize)
                MenuState = MAIN;
            else
                MenuState = VERIFY_CHOICE;
            LastMenuState = NEW_PARK;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case SAVE_BEFORE_QUIT:
        if (!Wrapper)
        {
            char *names[3] = {GameText.pSaveParkBeforeQuitting, GameText.pYes, GameText.pNo};
            Sint32 ids[3] = {MenuTitleId, SELECT_YES, SELECT_NO};
            Wrapper = new TextMenuWrapper(names, ids, 3, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            switch (Wrapper->GetHighlightedId())
            {
            case SELECT_YES:
                mStartSave = true;
                MenuState = SAVE;
                break;
            case SELECT_NO: MenuState = DONE; break;
            default: MenuState = MAIN; break;
            }
            LastMenuState = SAVE_BEFORE_QUIT;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    // The programmers' own menu, which nothing opens.
    case SAVE_PC_MENU:
        if (!Wrapper)
        {
            char *names[3] = {"CLEAR SCORES AND SAVE", "SAVE WITH SCORES", "LOAD"};
            Sint32 ids[3] = {PC_CLEAR_AND_SAVE, PC_SAVE, PC_LOAD};
            Wrapper = new TextMenuWrapper(names, ids, 3, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            switch (Wrapper->GetHighlightedId())
            {
            case PC_CLEAR_AND_SAVE:
                ClearParkHighScores();
                MenuState = SAVE_PC;
                break;
            case PC_SAVE: MenuState = SAVE_PC; break;
            case PC_LOAD: MenuState = LOAD_PREMADE; break;
            default: MenuState = MAIN; break;
            }
            LastMenuState = SAVE_PC_MENU;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case SAVE_PC:
        if (!mpLoader)
        {
            Sint32 size = LevelGenerator::SaveMapToBuffer(&mpSaveBuffer);
            mpLoader = new ParkLoader(ParkLoader::SAVE_PC, mpSaveBuffer, size, 0);
        }
        else
        {
            Sint32 result;
            if (CursorState == EDITOR_NO_CONTROLLER)
                result = ParkLoader::CANCELED;
            else
                result = mpLoader->update();

            if (result == ParkLoader::DONE || result == ParkLoader::CANCELED)
            {
                Mem_Delete(mpSaveBuffer);
                mpSaveBuffer = 0;
                delete mpLoader;
                mpLoader = 0;
                LastMenuState = SAVE_PC;
                if (result == ParkLoader::DONE)
                    MenuState = NOTHING;
                else
                    MenuState = MAIN;
            }
        }
        break;

    case LOAD_PREMADE:
        if (!mpLoader)
        {
            mpLoadBuffer = (Uint32 *)Mem_New(PremadeBufferSize, SMALLHEAP, 1, 0);
            mpLoader = new ParkLoader(ParkLoader::LOAD_PC, mpLoadBuffer, 0, 0);
        }
        else
        {
            Sint32 result;
            if (CursorState == EDITOR_NO_CONTROLLER)
                result = ParkLoader::CANCELED;
            else
                result = mpLoader->update();

            if (result == ParkLoader::DONE)
            {
                LevelGenerator::LoadMapFromBuffer(mpLoadBuffer, &mMapInfo);
                DidLoad = true;
                NewTheme = mMapInfo.theme;
                mNewMapIndex = mMapInfo.gridSizeIndex;
            }
            if (result == ParkLoader::DONE || result == ParkLoader::CANCELED)
            {
                Mem_Delete(mpLoadBuffer);
                mpLoadBuffer = 0;
                delete mpLoader;
                mpLoader = 0;
                LastMenuState = LOAD_PREMADE;
                if (result == ParkLoader::DONE)
                    MenuState = NOTHING;
                else
                    MenuState = MAIN;
            }
        }
        break;

    case VERIFY_CHOICE:
        if (!Wrapper)
        {
            char *names[3] = {"", GameText.pYes, GameText.pNo};
            Sint32 ids[3] = {MenuTitleId, SELECT_YES, SELECT_NO};
            switch (LastMenuState)
            {
            // Never used: only the choice of a new park is verified.
            case SAVE_PC: names[0] = GameText.pSaveOverThisFile; break;
            case NEW_PARK: names[0] = GameText.pEraseCurrentPark; break;
            }
            Wrapper = new TextMenuWrapper(names, ids, 3, "ingame1.fnt", false);
            Wrapper->Menu->setHighlighted(SELECT_NO);
            Wrapper->Menu->activate();
        }
        else if (Wrapper->TestComplete())
        {
            Sint32 answer = Wrapper->GetHighlightedId();
            delete Wrapper;
            Wrapper = 0;
            if (answer == NoMenuItem)
            {
                MenuState = LastMenuState;
            }
            else if (answer == SELECT_NO)
            {
                MenuState = NOTHING;
            }
            else
            {
                switch (LastMenuState)
                {
                case SAVE_PC: MenuState = NOTHING; break;
                case NEW_PARK:
                    DidNewPark = true;
                    MenuState = NOTHING;
                    break;
                }
            }
        }
        break;

    case GAP_MENU:
        if (!Wrapper)
        {
            char *names[6] = {"", GameText.pNameGap, GameText.pSetPointValue, GameText.pSetGapType, GameText.pAdjust, GameText.pGapDone};
            Sint32 ids[6] = {MenuTitleId, SELECT_NAME_GAP, SELECT_GAP_POINTS, SELECT_GAP_TYPE, SELECT_ADJUST_GAP, SELECT_GAP_DONE};
            char title[32];
            sprintf(title, "[%s]", LevelGenerator::GapTab[mEditGapIndex].name);
            names[0] = title;
            Wrapper = new TextMenuWrapper(names, ids, 6, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            switch (Wrapper->GetHighlightedId())
            {
            case SELECT_NAME_GAP: MenuState = GAP_NAME; break;
            case SELECT_GAP_POINTS: MenuState = GAP_POINTS; break;
            case SELECT_ADJUST_GAP: MenuState = GAP_ADJUST; break;
            case SELECT_GAP_TYPE: MenuState = GAP_TYPE; break;
            case SELECT_GAP_DONE:
            default: MenuState = NOTHING; break;
            }
            LastMenuState = GAP_MENU;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case GAP_NAME:
        if (!mpNameControl)
        {
            mpNameControl = new NameControl(&mNameFont, 24, 256, 65, 256, 160, 1, true, true);
            mpNameControl->SetHelpText(GameText.pEnterGapName, 256, 35);
            mpNameControl->SetDefaultName(LevelGenerator::GapTab[mEditGapIndex].name);
        }
        else
        {
            mpNameControl->draw();
            Sint32 press = Menu_GetPress(0);
            Sint32 result;
            if (CursorState == EDITOR_NO_CONTROLLER)
                result = NAME_CANCELED;
            else
                result = mpNameControl->processPress(press);

            if (result == NAME_ENTERED || result == NAME_CANCELED)
            {
                if (result == NAME_ENTERED) sprintf(LevelGenerator::GapTab[mEditGapIndex].name, "%s", mpNameControl->GetName());
                MenuState = GAP_MENU;
                delete mpNameControl;
                mpNameControl = 0;
            }
        }
        break;

    case GAP_POINTS:
        if (!Wrapper)
        {
            char *names[GapPointsCount];
            char numbers[GapPointsCount][16];
            Sint32 ids[GapPointsCount];

            for (Sint32 i = 0; i < GapPointsCount; i++)
            {
                ids[i] = i;
                sprintf(numbers[i], "%d", EditorGapPoints[i]);
                names[i] = numbers[i];
            }
            Wrapper = new TextMenuWrapper(names, ids, GapPointsCount, "ingame1.fnt", true);
        }
        else if (Wrapper->TestComplete())
        {
            Sint32 points = Wrapper->GetHighlightedId();
            if (points != NoMenuItem) LevelGenerator::GapTab[mEditGapIndex].points = points;
            MenuState = GAP_MENU;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case GAP_TYPE:
        if (!Wrapper)
        {
            char *names[GapTypeCount] = {GameText.pAirGap, GameText.pRailGap, GameText.pManualGap, GameText.pWallrideGap};
            Sint32 types[GapTypeCount] = {
                SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_WALLRIDE_CANCELS | SGapTrick::GAP_MANUAL_CANCELS,
                SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_WALLRIDE_CANCELS | SGapTrick::GAP_END_ON_RAIL | SGapTrick::GAP_MANUAL_CANCELS,
                SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_WALLRIDE_CANCELS | SGapTrick::GAP_END_IN_MANUAL,
                SGapTrick::GAP_GROUND_CANCELS | SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_MANUAL_CANCELS | SGapTrick::GAP_AIR_CANCELS,
            };
            Wrapper = new TextMenuWrapper(names, types, GapTypeCount, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            Sint32 type = Wrapper->GetHighlightedId();
            if (type != NoMenuItem) LevelGenerator::GapTab[mEditGapIndex].type = type;
            MenuState = GAP_MENU;
            delete Wrapper;
            Wrapper = 0;
        }
        break;
    }

    if (Wrapper) Wrapper->HandleInput();

    if (CursorState == EDITOR_NO_CONTROLLER && MenuState != NOTHING)
    {
        delete Wrapper;
        Wrapper = 0;
        MenuState = NOTHING;
    }
}

/**
 * Give the buttons their meaning in the present mode, and go from one mode to
 * another: place pieces or gaps, run the menus, adjust a gap, or ask for the
 * controller to be put back in.
 */
void LevelEditor::UpdateCursor()
{
    switch (CursorState)
    {
    case EDITOR_PLACING:
    case EDITOR_PLACING_GAP:
        PieceManager->SetMenuState(SelectManager::MENU_PLACING);
        HandleInput();
        if (Pad[0].Start.Triggered)
        {
            Pad[0].Start.Triggered = 0;
            LastMenuState = NOTHING;
            MenuState = MAIN;
            CursorState = EDITOR_MENU;
        }

        if (CursorState == EDITOR_PLACING && PieceManager->GetPieceIndex() == GapEditorPiece)
        {
            CursorState = EDITOR_PLACING_GAP;
        }
        else if (CursorState == EDITOR_PLACING_GAP)
        {
            if (PieceManager->GetPieceIndex() != GapEditorPiece) CursorState = EDITOR_PLACING;

            Sint32 gap = mCursor->GetOverlappedGapIndex(0);
            if (mPendingGapIndex == NoGap && gap != NoGap)
            {
                PieceManager->mNextMessage = SelectManager::PRESS_X_TO_EDIT;
            }
            if (mPendingGapIndex == NoGap && gap == NoGap)
            {
                if (sOutOfResources)
                    PieceManager->mNextMessage = SelectManager::PARK_IS_FULL;
                else
                    PieceManager->mNextMessage = SelectManager::SELECT_FIRST_PIECE;
            }
        }
        PieceManager->mShowMessage = CursorState == EDITOR_PLACING_GAP || sOutOfResources;
        break;

    case EDITOR_MENU:
    case EDITOR_GAP_MENU:
        PieceManager->SetMenuState(SelectManager::MENU_CHOOSING);
        UpdateMenu();
        if (MenuState == NOTHING)
        {
            if (CursorState == EDITOR_MENU)
                CursorState = EDITOR_PLACING;
            else if (CursorState == EDITOR_GAP_MENU)
                CursorState = EDITOR_PLACING_GAP;
        }
        if (MenuState == GAP_ADJUST)
        {
            Gen->ResortGrid = true;
            MenuState = NOTHING;
            CursorState = EDITOR_ADJUSTING_GAP;
        }
        break;

    case EDITOR_ADJUSTING_GAP:
        PieceManager->SetMenuState(SelectManager::MENU_ADJUSTING_GAP);
        HandleGapAdjustInput();
        if (Pad[0].X.Triggered || Pad[0].Triangle.Triggered)
        {
            Pad_ClearTriggers(Pad);
            CursorState = EDITOR_GAP_MENU;
            MenuState = GAP_MENU;
        }
        break;

    case EDITOR_NO_CONTROLLER:
        PieceManager->SetMenuState(SelectManager::MENU_HIDDEN);
        UpdateMenu();
        if (!Wrapper)
        {
            char *names[4] = {"", "", "please reinsert", "controller 1"};
            Sint32 ids[4] = {MenuTitleId, MenuTitleId, MenuTitleId, MenuTitleId};
            Wrapper = new TextMenuWrapper(names, ids, 4, "ingame1.fnt", true);
        }
        else if (Pad[0].Type != CTRL_NONE)
        {
            delete Wrapper;
            Wrapper = 0;
            Gen->ResortGrid = true;
            CursorState = LastCursorState;
        }
        break;
    }

    if (Pad[0].Type == CTRL_NONE && CursorState != EDITOR_NO_CONTROLLER)
    {
        LastCursorState = CursorState;
        CursorState = EDITOR_NO_CONTROLLER;
    }
}

/**
 * Place the piece under the cursor, or one side of a gap.
 *
 * With the gap piece, a model that already has a gap opens the menu of that
 * gap.  The menu also opens once a new gap has both of its sides.
 */
void LevelEditor::PlacePiece()
{
    if (CursorState == EDITOR_PLACING)
    {
        if (mCursor->Stamp())
        {
            if (mPendingGapIndex != NoGap)
            {
                LevelGenerator::GapTab[mPendingGapIndex].type = GapInfo::Unused;
                mPendingGapIndex = NoGap;
                PieceManager->mNextMessage = SelectManager::SELECT_FIRST_PIECE;
            }
            SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
            Gen->CreatePSX(&mRegion, false);
            mCursor->Move(DIRECTION_NONE);
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }
    else if (CursorState == EDITOR_PLACING_GAP)
    {
        Sint32 gap;

        mEditGapIndex = mCursor->GetOverlappedGapIndex(&mEditGapHalf);
        if (mCursor->StampGapPiece(mPendingGapIndex, &gap))
        {
            SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
            Gen->CreatePSX(&mRegion, false);
            mCursor->RefreshGapTool();
            if (mPendingGapIndex == NoGap)
            {
                PieceManager->mNextMessage = SelectManager::SELECT_SECOND_PIECE;
                mPendingGapIndex = gap;
            }
            else
            {
                PieceManager->mNextMessage = SelectManager::SELECT_FIRST_PIECE;
                mEditGapHalf = 1;
                mEditGapIndex = mPendingGapIndex;
                mPendingGapIndex = NoGap;
                CursorState = EDITOR_GAP_MENU;
                MenuState = GAP_MENU;
            }
        }
        else if (mEditGapIndex != NoGap)
        {
            if (mPendingGapIndex == NoGap)
            {
                CursorState = EDITOR_GAP_MENU;
                MenuState = GAP_MENU;
            }
            else
            {
                PieceManager->mNextMessage = SelectManager::PIECE_ALREADY_IN_GAP;
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            }
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }

    CheckResources();
}

/** Remove the piece under the cursor, or its gap when the gap piece is selected. */
void LevelEditor::RemovePiece()
{
    if (CursorState == EDITOR_PLACING)
    {
        if (mCursor->Remove())
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Gen->CreatePSX(&mRegion, false);
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }
    else if (CursorState == EDITOR_PLACING_GAP)
    {
        if (mCursor->RemoveGapPiece())
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Gen->CreatePSX(&mRegion, false);
            mPendingGapIndex = NoGap;
            PieceManager->mNextMessage = SelectManager::SELECT_FIRST_PIECE;
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }

    CheckResources();
}

/** Say that the park is full when it has no memory or no faces left. */
void LevelEditor::CheckResources()
{
    sOutOfResources = false;
    if (GetAvailableMemory() == 0 || EditorOutModel::GetNumAvailableFaces() == 0 || LevelGenerator::GetNumFreeFaces() == 0)
    {
        sOutOfResources = true;
        PieceManager->mNextMessage = SelectManager::PARK_IS_FULL;
    }
}

/**
 * Return how much memory the park can still use, without what the game and
 * the theme need besides.
 */
Sint32 LevelEditor::GetAvailableMemory()
{
    Sint32 padding = PerThemeMemoryPadding[GenerateThemeNumber][GridSizeIndex];
    Sint32 freeBytes = Mem_GetFree(BIGHEAP) - ReservedMemory;
    Sint32 available = freeBytes - padding;
    if (available < 0) available = 0;
    return available;
}

/** Nothing calls this one, and it does nothing. The name is a best guess. */
void LevelEditor::Unused()
{
}

/**
 * Count the pieces and the sets, and lay out the windows for them, the button
 * prompts, the bar and the message.
 */
SelectManager::SelectManager()
{
    Sint32 i = 0;
    while (PieceMap[i].map[0] != DEAD_PIECE)
        i++;
    NumPieces = i;

    i = 0;
    while (CategoryMap[i].firstPiece != DEAD_PIECE)
        i++;
    NumCategories = i;

    TheFont = *FontManager::LoadFont("s2park1.fnt");
    TheFont.JustX = JUST_LEFT;
    TheFont.JustY = JUST_TOP;
    TheFont.ShadowDx = 2;
    TheFont.ShadowDy = 2;
    TheFont.SpaceX = 1;
    PromptFont = TheFont;
    PromptFont.JustY = JUST_BOTTOM;

    WindowHeight = 43;
    WindowMidpoint = 28;
    WindowTop = -WindowHeight;

    LeftButton = new Sprite2("s2l1l2.bmp", 1, 0, 0);
    LeftButton->JustX = JUST_RIGHT;
    LeftButton->JustY = JUST_CENTER;
    LeftX = LeftButton->screenWidth() + 12;

    RightButton = new Sprite2("s2r1r2.bmp", 1, 0, 0);
    RightButton->JustX = JUST_LEFT;
    RightButton->JustY = JUST_CENTER;
    RightX = 498 - RightButton->screenWidth();

    Theme = 0;
    Category = 0;
    Piece = NoSelectedPiece;

    PromptItem[PROMPT_VIEW] = new PromptScreenElement("s2EDsqua.bmp", GameText.pEditorView, &PromptFont, 60, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_PIECE] = new PromptScreenElement("s2EDcirc.bmp", GameText.pEditorPiece, &PromptFont, 144, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_PLACE] = new PromptScreenElement("s2EDcros.bmp", GameText.pEditorPlace, &PromptFont, 264, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_ERASE] = new PromptScreenElement("s2EDtria.bmp", GameText.pEditorErase, &PromptFont, 358, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_LEFT_EDGE] = new PromptScreenElement("s2prmpt4.bmp", GameText.pAdjustLeftEdge, &PromptFont, 44, 30, StartAtHome, -20);
    PromptItem[PROMPT_RIGHT_EDGE] = new PromptScreenElement("s2prmpt5.bmp", GameText.pAdjustRightEdge, &PromptFont, 262, 30, StartAtHome, -20);
    PromptItem[PROMPT_SELECT] = new PromptScreenElement("s2prmpt5.bmp", GameText.pEditorSelect, &PromptFont, 60, PromptY + 1, StartAtHome, HiddenPromptY);

    SetMenuState(MENU_PLACING);
    mBarCurrentX = BAR_HIDDEN_LEFT;
    mBarBlink = 0;
    mMessage = SELECT_FIRST_PIECE;
    mNextMessage = SELECT_FIRST_PIECE;
    mMessageX = MessageHiddenX;
    mMessageTargetX = MessageHiddenX;
    mShowMessage = false;
    mMessageState = MESSAGE_GONE;
}

/** Throw away the font, the pictures of the shoulder buttons and the prompts. */
SelectManager::~SelectManager()
{
    FontManager::UnloadFont("s2park1.fnt");
    delete LeftButton;
    delete RightButton;
    for (Sint32 i = 0; i < PromptCount; i++)
        delete PromptItem[i];
}

/**
 * Draw the selected set and piece, the prompts, the message, and the bar that
 * shows how full the park is.
 *
 * The bar follows whatever runs out first: memory, faces that can be drawn, or
 * faces the park can have.  It is green, yellow from three quarters on and red
 * from nine tenths on, and blinks when nothing more can be placed.  A cheat adds
 * the numbers behind it.
 */
void SelectManager::Draw()
{
    LeftButton->draw(LeftX, WindowTop + WindowMidpoint, 0);
    TheFont.draw(CatStringX[0], WindowTop + CatStringY[0], CatString[0], 0);
    TheFont.draw(CatStringX[1], WindowTop + CatStringY[1], CatString[1], 0);

    RightButton->draw(RightX, WindowTop + WindowMidpoint, 0);
    TheFont.draw(PieceStringX[0], WindowTop + PieceStringY[0], PieceString[0], 0);
    TheFont.draw(PieceStringX[1], WindowTop + PieceStringY[1], PieceString[1], 0);

    if (GShowEditorResources) TheFont.draw(10, 40, EditorResourceText, 0);

    if ((Uint8 *)pPoly > PolyBufferEnd) return;
    // A mistake: this gray box behind the labels is never added to the list of
    // what is drawn.
    POLY_F4 *Poly = (POLY_F4 *)pPoly;
    pPoly += sizeof(*Poly) / sizeof(*pPoly);
    setPolyF4(Poly);
    setRGB0(Poly, 60, 60, 60);
    setXY4(Poly, 0, WindowTop, SCREENWIDTH, WindowTop, 0, WindowTop + WindowHeight, SCREENWIDTH, WindowTop + WindowHeight);
    setSemiTrans(Poly, 1);

    if ((Uint8 *)pPoly > PolyBufferEnd) return;
    // The page has 16 bits per pixel.
    Sint32 tpage = GetTPage(Texture16Bit, TransSubtract, 0, 0);
    DR_MODE *dr = (DR_MODE *)pPoly;
    pPoly += sizeof(*dr) / sizeof(*pPoly);
    SetDrawMode(dr, 0, 1, tpage, 0);
    addPrim(pDoubleBuffer->PanelOT, dr);

    for (Sint32 i = 0; i < PromptCount; i++)
        PromptItem[i]->draw(0, 0);

    Sint32 freeMemory = LevelEditor::GetAvailableMemory();
    TheFont.JustX = JUST_RIGHT;
    TheFont.JustY = JUST_BOTTOM;
    TheFont.draw(mBarCurrentX + BAR_WIDTH, BAR_TOP - 1, "100%", 0);
    TheFont.JustY = JUST_TOP;
    TheFont.draw(mBarCurrentX + BAR_WIDTH, BAR_TOP + BAR_HEIGHT + 1, "0%", 0);
    TheFont.JustX = JUST_LEFT;

    Sint32 memoryHeight = (mMaxAvailableMemory - freeMemory) * BAR_HEIGHT / mMaxAvailableMemory;
    Sint32 poolHeight = (EditorOutModel::NumPoolFaces - EditorOutModel::GetNumAvailableFaces()) * BAR_HEIGHT / EditorOutModel::NumPoolFaces;
    Sint32 faceHeight = (LevelGenerator::MAX_FACES - LevelGenerator::GetNumFreeFaces()) * BAR_HEIGHT / LevelGenerator::MAX_FACES;
    Sint32 height = poolHeight;
    if (height < memoryHeight) height = memoryHeight;
    if (height < faceHeight) height = faceHeight;
    // Show the last bit of room, so that only a full park has a full bar.
    if (height == BAR_HEIGHT - 2 || height == BAR_HEIGHT - 1) height = BAR_HEIGHT - 3;

    Sint32 top = BAR_TOP + BAR_HEIGHT - height;
    Sint32 red;
    Sint32 green;
    if (height >= BAR_RED_HEIGHT)
    {
        red = 255;
        green = 0;
        if (LevelEditor::sOutOfResources)
        {
            if (mBarBlink == 0) mBarBlink = BAR_BLINK_PERIOD;
            mBarBlink--;
            if (mBarBlink < BAR_BLINK_DARK) red = 0;
        }
    }
    else if (height >= BAR_YELLOW_HEIGHT)
    {
        red = 192;
        green = 192;
    }
    else
    {
        red = 0;
        green = 255;
    }
    DrawColoredBox2(mBarCurrentX, BAR_TOP, BAR_WIDTH, BAR_HEIGHT - height, 0, 0, 0);
    DrawColoredBox2(mBarCurrentX, top, BAR_WIDTH, height, red, green, 0);

    TheFont.draw(mMessageX, 194, spGapMessageStr[mMessage], 0);
    DrawTransparentBox2(mMessageX - 2, 192, mMessageWidth + 6, mMessageHeight + 6, 80, 80, 80);
}

/**
 * Slide the windows, the bar and the message toward their places, and change
 * the message once the old one has left the screen.
 */
void SelectManager::Update()
{
    Sint32 diffY = WindowTarget - WindowTop;
    if (diffY >= -1 && diffY <= 1) WindowTop = WindowTarget;
    Sint32 change = diffY >> 2;
    if (change == 0) change = diffY >> 1;
    WindowTop += change;

    Sint32 diff = mBarTargetX - mBarCurrentX;
    if (diff >= -1 && diff <= 1)
        mBarCurrentX = mBarTargetX;
    else
        mBarCurrentX += diff >> 1;

    for (Sint32 i = 0; i < PromptCount; i++)
        PromptItem[i]->update();

    diff = mMessageTargetX - mMessageX;
    mMessageX += diff >> 1;
    if (diff >= -1 && diff <= 1) mMessageX = mMessageTargetX;

    switch (mMessageState)
    {
    case MESSAGE_LEAVING:
        if (mMessageX == mMessageTargetX) mMessageState = MESSAGE_GONE;
        break;

    case MESSAGE_GONE:
        if (mShowMessage)
        {
            mMessage = mNextMessage;
            mMessageWidth = TheFont.width(spGapMessageStr[mMessage]);
            mMessageHeight = TheFont.height(spGapMessageStr[mMessage]);
            mMessageTargetX = SCREENWIDTH / 2 - (mMessageWidth >> 1);
            mMessageState = MESSAGE_SHOWN;
            if (mMessage == PRESS_X_TO_EDIT)
                PromptItem[PROMPT_PLACE]->setString(GameText.pEditorEdit);
            else
                PromptItem[PROMPT_PLACE]->setString(GameText.pEditorPlace);
        }
        break;

    case MESSAGE_SHOWN:
        if (!mShowMessage || mNextMessage != mMessage)
        {
            mMessageState = MESSAGE_LEAVING;
            mMessageTargetX = MessageHiddenX;
        }
        break;
    }
}

/**
 * Select a piece of the present set and write its number and name.
 *
 * @param piece Entry of the table of pieces.  When the park is too narrow for
 *              it, the first piece of the set is taken instead.
 */
void SelectManager::SetPiece(Sint32 piece)
{
    if (!IsPieceUsable(piece)) piece = FirstPieceInCategory;

    Piece = piece;
    CategoryMap[Category].lastUsedPiece = PieceMap[piece].map[Theme];

    sprintf(PieceString[0], "Piece %d of %d:", Piece - FirstPieceInCategory + 1, NumPiecesInCategory);
    sprintf(PieceString[1], "%s", PieceMap[Piece].name);

    PieceStringX[0] = RightX - TheFont.width(PieceString[0]) - 6;
    PieceStringX[1] = RightX - TheFont.width(PieceString[1]) - 6;
    PieceStringY[0] = WindowMidpoint - TheFont.height(PieceString[0]) - 1;
    PieceStringY[1] = WindowMidpoint + 1;
}

/**
 * Step through the pieces of the set, around its ends and over the pieces
 * that do not fit into the park.
 *
 * @param dir 1 or -1; with 0 the piece only changes if it does not fit.
 */
void SelectManager::ChangePiece(Sint32 dir)
{
    Sint32 piece = Piece;
    bool allowed;
    do
    {
        piece += dir;
        Sint32 diff = piece - FirstPieceInCategory;
        if (diff < 0) piece = FirstPieceInCategory + NumPiecesInCategory - 1;
        if (diff >= NumPiecesInCategory) piece = FirstPieceInCategory;
        allowed = IsPieceUsable(piece);
        if (!allowed && dir == 0) dir = -1;
    } while (!allowed);
    SetPiece(piece);
}

/** Return whether a piece fits into the park.  Some are too wide for the narrow one. */
bool SelectManager::IsPieceUsable(Sint32 piece)
{
    if (mGridSizeIndex == PARK_60_BY_6 && (PieceMap[piece].flags & PIECEFLAG_LARGEPIECE)) return false;
    return true;
}

/**
 * Select a set of pieces, with the piece that was used last in it, and write
 * its number and name.
 *
 * @param category Category index to activate.
 */
void SelectManager::SetCategory(Sint32 category)
{
    Sint32 last_used_piece = NoSelectedPiece;
    for (Sint32 i = 0; i < NumPieces + 1; i++)
    {
        if (PieceMap[i].map[Theme] == CategoryMap[category].lastUsedPiece) last_used_piece = i;
        if (PieceMap[i].map[0] == CategoryMap[category].firstPiece) FirstPieceInCategory = i;
        if (PieceMap[i].map[0] == CategoryMap[category + 1].firstPiece)
        {
            NumPiecesInCategory = i - FirstPieceInCategory;
            break;
        }
    }

    Category = category;
    SetPiece(last_used_piece);

    sprintf(CatString[0], "Set %d of %d:", Category + 1, NumCategories);
    sprintf(CatString[1], "%s", CategoryMap[Category].name);

    CatStringX[0] = LeftX + 6;
    CatStringX[1] = LeftX + 6;
    CatStringY[0] = WindowMidpoint - TheFont.height(CatString[0]) - 1;
    CatStringY[1] = WindowMidpoint + 1;
}

/**
 * Step through the sets of pieces, around the ends.
 *
 * @param dir Signed step added to the current category.
 */
void SelectManager::ChangeCategory(Sint32 dir)
{
    Sint32 cat = Category + dir;
    if (cat < 0) cat = NumCategories - 1;
    if (cat >= NumCategories) cat = 0;
    SetCategory(cat);
}

/**
 * Send the windows, the bar and the prompts to the places they have in a
 * state, and give the prompts the words for it.
 */
void SelectManager::SetMenuState(Sint32 new_state)
{
    if (new_state == mMenuState) return;

    mMenuState = new_state;
    switch (new_state)
    {
    case MENU_PLACING:
        WindowTarget = WindowShownTop;
        for (Sint32 i = 0; i < PROMPT_LEFT_EDGE; i++)
            PromptItem[i]->mHomeY = PromptShownY;
        for (Sint32 i = PROMPT_LEFT_EDGE; i < PROMPT_SELECT; i++)
            PromptItem[i]->mHomeY = UpperPromptHiddenY;
        PromptItem[PROMPT_SELECT]->mHomeY = PromptHiddenY;
        mBarTargetX = BAR_LEFT;
        PromptItem[PROMPT_PIECE]->setString(GameText.pEditorPiece);
        PromptItem[PROMPT_PLACE]->setString(GameText.pEditorPlace);
        PromptItem[PROMPT_ERASE]->setString(GameText.pEditorErase);
        break;

    case MENU_CHOOSING:
        WindowTarget = -WindowHeight;
        for (Sint32 i = 0; i < PROMPT_PLACE; i++)
            PromptItem[i]->mHomeY = PromptHiddenY;
        for (Sint32 i = PROMPT_PLACE; i < PROMPT_LEFT_EDGE; i++)
            PromptItem[i]->mHomeY = PromptShownY;
        for (Sint32 i = PROMPT_LEFT_EDGE; i < PROMPT_SELECT; i++)
            PromptItem[i]->mHomeY = UpperPromptHiddenY;
        PromptItem[PROMPT_SELECT]->mHomeY = PromptShownY;
        mBarTargetX = BAR_HIDDEN_LEFT;
        PromptItem[PROMPT_PLACE]->setString(GameText.pEditorAccept);
        PromptItem[PROMPT_ERASE]->setString(GameText.pPromptBack);
        break;

    case MENU_ADJUSTING_GAP:
        WindowTarget = -WindowHeight;
        for (Sint32 i = 0; i < PROMPT_LEFT_EDGE; i++)
            PromptItem[i]->mHomeY = PromptShownY;
        for (Sint32 i = PROMPT_LEFT_EDGE; i < PROMPT_SELECT; i++)
            PromptItem[i]->mHomeY = EdgePromptShownY;
        PromptItem[PROMPT_SELECT]->mHomeY = PromptHiddenY;
        mBarTargetX = BAR_HIDDEN_LEFT;
        PromptItem[PROMPT_PIECE]->setString(GameText.pEditorGap);
        PromptItem[PROMPT_PLACE]->setString(GameText.pEditorOkay);
        PromptItem[PROMPT_ERASE]->setString(GameText.pPromptBack);
        break;

    case MENU_HIDDEN:
        WindowTarget = -WindowHeight;
        for (Sint32 i = 0; i < PROMPT_LEFT_EDGE; i++)
            PromptItem[i]->mHomeY = PromptHiddenY;
        for (Sint32 i = PROMPT_LEFT_EDGE; i < PROMPT_SELECT; i++)
            PromptItem[i]->mHomeY = UpperPromptHiddenY;
        PromptItem[PROMPT_SELECT]->mHomeY = PromptHiddenY;
        mBarTargetX = BAR_HIDDEN_LEFT;
        break;
    }
}

/** Return the number that the selected piece has in the present theme. */
Sint32 SelectManager::GetPieceIndex()
{
    return PieceMap[Piece].map[Theme];
}

/**
 * Tell the selection the theme and the size of the park.
 *
 * @param theme         The theme, or NoTheme to keep it.
 * @param gridSizeIndex The size.
 */
void SelectManager::SetTheme(Sint32 theme, Sint32 gridSizeIndex)
{
    if (theme != NoTheme) Theme = theme;
    // A mistake: this looks at the size from before instead of at the new one.
    if (mGridSizeIndex != NoParkSize) mGridSizeIndex = gridSizeIndex;
}

/** Set how much memory a park can take: the same for every theme and size. */
void SelectManager::SetMaxAvailableMemory()
{
    enum { ParkMemory = 256608 };
    printf("In SetMaxAvailableMemory()\n\n");
    mMaxAvailableMemory = ParkMemory;
}

/**
 * Construct the editor camera and its tripod, camera, and target bodies.
 */
EditorCamera::EditorCamera()
{
    CamTri = new CBody();
    CamTri->mPos.vx = 0;
    CamTri->mPos.vy = 0;
    CamTri->mPos.vz = 0;

    Camera = new CCamera(CamTri, 0);
    Camera->SetMode(CAMERAMODE_NO_BIG_AIR);
    Tripod.vx = 0;
    Tripod.vy = -OverheadHeight;
    Tripod.vz = 0;
    Camera->SetTripodPosition(Tripod);

    Target = new CBody();
    Target->mPos.vx = 0;
    Target->mPos.vy = 0;
    Target->mPos.vz = 0;
    Camera->SetFocus(Target);
    Type = ISOMETRIC;
    Rot = DefaultHeading;
    TargetRot = DefaultHeading;
    Change = 0;
}

/** Delete the tripod, the camera and its target. */
EditorCamera::~EditorCamera()
{
    delete CamTri;
    delete Camera;
    delete Target;
}

/**
 * Set the point the camera looks at.
 *
 * @param x  X coordinate.
 * @param y  Y coordinate.
 * @param z  Z coordinate.
 */
void EditorCamera::SetTarget(Sint32 x, Sint32 y, Sint32 z)
{
    bool moved = false;
    if (x != Target->mPos.vx || y != Target->mPos.vy || z != Target->mPos.vz) moved = true;
    Target->mPos.vx = x;
    Target->mPos.vy = y;
    Target->mPos.vz = z;
    if (moved) Camera->SetFocus(Target);
}

/** Change to the next of the four views. */
void EditorCamera::SwitchType()
{
    Sint32 type = Type + 1;
    if (type > HIGH_ABOVE) type = ABOVE;
    Type = (ViewType)type;
}

/**
 * Begin a quarter turn in eight equal steps, unless the camera still turns.
 */
void EditorCamera::Rotate()
{
    if (Change == 0)
    {
        Change = QuarterTurn / 8;
        TargetRot += QuarterTurn;
    }
}

/**
 * Go on with a turn, put the camera where the view has it, off the walls of the
 * park, and let it look at the target.
 */
void EditorCamera::Update()
{
    if (Change != 0)
    {
        Sint32 start_sector = Rot >> QuarterTurnShift;
        Rot += Change;
        if ((Rot >> QuarterTurnShift) != start_sector)
        {
            Rot &= 3 * QuarterTurn;
            // Never true: Rot is already 0, 90, 180 or 270 degrees.
            if (Rot >= FullTurn)
            {
                Rot -= FullTurn;
            }
            Change = 0;
        }
    }

    switch (Type)
    {
    case ABOVE:
        Tripod.vx = Target->mPos.vx;
        Tripod.vy = Target->mPos.vy - OverheadHeight;
        Tripod.vz = Target->mPos.vz;
        Rot = DefaultHeading;
        break;

    case ISOMETRIC:
        Tripod.vx = Target->mPos.vx + Cosine(Rot + IsometricAngle) * CameraRadius;
        Tripod.vy = Target->mPos.vy - SideViewHeight;
        Tripod.vz = Target->mPos.vz + Sine(Rot + IsometricAngle) * CameraRadius;
        break;

    case PERSPECTIVE:
        Tripod.vx = Target->mPos.vx + Cosine(Rot) * CameraRadius;
        Tripod.vy = Target->mPos.vy - SideViewHeight;
        Tripod.vz = Target->mPos.vz + Sine(Rot) * CameraRadius;
        break;

    case HIGH_ABOVE:
        Tripod.vx = Target->mPos.vx;
        Tripod.vy = Target->mPos.vy - HighViewHeight;
        Tripod.vz = Target->mPos.vz;
        Rot = DefaultHeading;
        break;
    }

    // Snap to the fixed limit when the camera is close to the inside wall.
    Sint32 wallX = (GridSizeX * LevelGenerator::GridCellWidth) >> 1;
    Sint32 diffx = wallX - (Tripod.vx >> FRACBITS);
    if (diffx >= 0 && diffx < CameraWallRange)
    {
        Tripod.vx = (wallX + CameraWallGap) << FRACBITS;
    }
    diffx = wallX + (Tripod.vx >> FRACBITS);
    if (diffx >= 0 && diffx < CameraWallRange)
    {
        Tripod.vx = -(wallX + CameraWallGap) << FRACBITS;
    }

    Sint32 wallZ = (GridSizeZ * LevelGenerator::GridCellWidth) >> 1;
    Sint32 diffz = wallZ - (Tripod.vz >> FRACBITS);
    if (diffz >= 0 && diffz < CameraWallRange)
    {
        Tripod.vz = (wallZ + CameraWallGap) << FRACBITS;
    }
    diffz = wallZ + (Tripod.vz >> FRACBITS);
    if (diffz >= 0 && diffz < CameraWallRange)
    {
        Tripod.vz = -(wallZ + CameraWallGap) << FRACBITS;
    }

    Camera->SetTripodPosition(Tripod);
    Camera->AI();
}

/**
 * Turns the direction that the player presses into a direction in the park, for
 * the side from which the camera looks.
 *
 * @param press  Direction as seen on the screen, one of EDirection.
 * @return Direction in the park.
 */
Sint32 EditorCamera::TranslatePress(Sint32 press)
{
    if (Rot < QuarterTurn / 2 || Rot >= 7 * QuarterTurn / 2)
    {
        return (press + 1) & (RotationCount - 1);
    }
    if (Rot >= QuarterTurn / 2 && Rot < 3 * QuarterTurn / 2)
    {
        return (press + 2) & (RotationCount - 1);
    }
    if (Rot >= 3 * QuarterTurn / 2 && Rot < 5 * QuarterTurn / 2)
    {
        return (press + 3) & (RotationCount - 1);
    }
    return press;
}

/**
 * Return the way from the camera to its target once it has turned, in whole
 * units.  Both views from above give the height of the higher one.
 */
SVector EditorCamera::GetCameraTargetVector()
{
    Vector temp;
    SVector vect;

    switch (Type)
    {
    case ISOMETRIC:
        temp.vx = Target->mPos.vx + Cosine(TargetRot + IsometricAngle) * CameraRadius;
        temp.vy = Target->mPos.vy - SideViewHeight;
        temp.vz = Target->mPos.vz + Sine(TargetRot + IsometricAngle) * CameraRadius;
        break;

    case PERSPECTIVE:
        temp.vx = Target->mPos.vx + Cosine(TargetRot) * CameraRadius;
        temp.vy = Target->mPos.vy - SideViewHeight;
        temp.vz = Target->mPos.vz + Sine(TargetRot) * CameraRadius;
        break;

    default:
        temp.vx = Target->mPos.vx;
        temp.vy = Target->mPos.vy - HighViewHeight;
        temp.vz = Target->mPos.vz;
        break;
    }

    vect.vx = (Target->mPos.vx - temp.vx) >> FRACBITS;
    vect.vy = (Target->mPos.vy - temp.vy) >> FRACBITS;
    vect.vz = (Target->mPos.vz - temp.vz) >> FRACBITS;
    return vect;
}

/** The cursor is set up by Init. */
Cursor::Cursor()
{
}

/** The cursor owns nothing. */
Cursor::~Cursor()
{
}

/** Put the cursor into the middle of a park, without a piece. */
void Cursor::Init(LevelGenerator *pGenerator)
{
    Ed = pGenerator;
    Rot = 0;
    Y = 0;
    XRot = 0;
    ZRot = 0;
    WRot = 1;
    LRot = 1;
    Gradient = MoveFrames;
    NewLocation = true;
    Models[0].index = NoGridModel;
    mLastBlocked = 0;
    X = GridSizeX >> 1;
    Z = GridSizeZ >> 1;
}

/**
 * Select the piece the cursor carries.
 *
 * A piece that raises the floor brings the floor that lies on top of it.
 *
 * @param piece Number of the piece in the theme.
 * @return Always true.
 */
bool Cursor::SetPiece(Sint32 piece)
{
    WireframeCollidingPieces(false);

    for (Sint32 i = 0; i < MODELS_PER_PIECE; i++)
    {
        Models[i].index = NoGridModel;
        Models[i].rot = Rot;
        Models[i].X = 0;
        Models[i].Y = 0;
        Models[i].Z = 0;
        Models[i].item.Flags = 0;
        Models[i].item.Inquiry = 0;
        Models[i].item.Angles.vx = 0;
        Models[i].item.Angles.vy = 0;
        Models[i].item.Angles.vz = 0;
        Models[i].item.Frame = 0;
        Models[i].item.TintIndex = 0;
        Models[i].item.Anim = 0;
        Models[i].item.Region = Ed->SourceRegion;
        Models[i].item.RGB = DefaultItemRGB;
        Models[i].item.NextItem = 0;
    }

    Piece = piece;
    Models[0].index = piece;
    Models[0].W = Ed->SourceModelTab[piece].w;
    Models[0].H = Ed->SourceModelTab[piece].h;
    Models[0].L = Ed->SourceModelTab[piece].l;
    Models[0].RealH = Ed->SourceModelTab[piece].realH;

    if ((Ed->SourceModelTab[piece].flags & PIECEFLAG_RISERPIECE) != 0)
    {
        if (Models[0].W == 1 && Models[0].L == 1)
        {
            Models[1].index = Floor1X1Piece[EditorFloorPieceCount - 1];
        }
        else if (Models[0].W == 2)
        {
            if (Models[0].L == 1)
                Models[1].index = Floor1X2Piece[EditorFloorPieceCount - 1];
            else if (Models[0].L == 2)
                Models[1].index = Floor2X2Piece[EditorFloorPieceCount - 1];
        }

        Models[1].W = Ed->SourceModelTab[Models[1].index].w;
        Models[1].H = Ed->SourceModelTab[Models[1].index].h;
        Models[1].L = Ed->SourceModelTab[Models[1].index].l;
        Models[1].RealH = Ed->SourceModelTab[Models[1].index].realH;
        Models[1].Y = Models[0].H;
    }

    Sint32 min_x = 0;
    Sint32 max_x = -1;
    Sint32 min_y = 0;
    Sint32 max_y = -1;
    Sint32 min_z = 0;
    Sint32 max_z = -1;
    Sint32 maxFaceY = -1;
    SItem *pSourceItem = PSXFile_Items(PSXRegion[Ed->SourceRegion].pPSX);

    for (Sint32 i = 0; i < MODELS_PER_PIECE; i++)
    {
        if (Models[i].index != NoGridModel)
        {
            Models[i].item.Frame = pSourceItem[Models[i].index].Frame;
            Models[i].item.Anim = pSourceItem[Models[i].index].Anim;

            if ((Ed->SourceModelTab[Models[i].index].flags & PIECEFLAG_POOLPIECE) != 0)
            {
                Models[i].item.Frame = PoolDrawOrder;
                Models[i].item.Anim = PoolDrawOrder;
            }

            if (Models[i].X < min_x) min_x = Models[i].X;
            if (max_x < Models[i].X + Models[i].W) max_x = Models[i].X + Models[i].W;
            if (Models[i].Y < min_y) min_y = Models[i].Y;
            if (max_y < Models[i].Y + Models[i].H) max_y = Models[i].Y + Models[i].H;
            if (Models[i].Z < min_z) min_z = Models[i].Z;
            if (max_z < Models[i].Z + Models[i].L) max_z = Models[i].Z + Models[i].L;
            if (maxFaceY < Models[i].Y + Models[i].RealH) maxFaceY = Models[i].Y + Models[i].RealH;
        }
    }

    W = max_x - min_x;
    H = max_y - min_y;
    L = max_z - min_z;
    RealH = maxFaceY - min_y;

    switch (Rot)
    {
    case 0:
    case 2:
        WRot = W;
        LRot = L;
        break;
    case 1:
    case 3:
        WRot = L;
        LRot = W;
        break;
    }

    Gradient = MoveFrames;
    SetPosition();
    NewLocation = true;
    return true;
}

/**
 * Turn the piece by quarters, in four frames.
 *
 * @param dir Quarter turns to add to the rotation.
 */
void Cursor::Rotate(Sint32 dir)
{
    WireframeCollidingPieces(false);

    // Use the unwrapped angle so crossing zero takes the short quarter turn.
    StartAngle = FullTurn + Rot * QuarterTurn;
    Rot += dir;
    TargetAngle = FullTurn + Rot * QuarterTurn;
    Rot = (Rot + RotationCount) & (RotationCount - 1);

    switch (Rot)
    {
    case 0:
    case 2:
        WRot = W;
        LRot = L;
        break;
    case 1:
    case 3:
        WRot = L;
        LRot = W;
        break;
    }

    Gradient = 0;
    SetPosition();
}

/**
 * Move the cursor to a square, in four frames.
 *
 * @param x Column of the square.
 * @param y Slot, counted up from the ground.
 * @param z Row of the square.
 * @return Always true.
 */
bool Cursor::Move(Sint32 x, Sint32 y, Sint32 z)
{
    WireframeCollidingPieces(false);
    X = x;
    Y = y;
    Z = z;
    Gradient = 0;
    StartAngle = TargetAngle = FullTurn + Rot * QuarterTurn;
    SetPosition();
    return true;
}

/**
 * Move the cursor by one square, or by two with a piece of a pool.
 *
 * @param dir  Direction in the park, one of EDirection.
 * @return Always true.
 */
bool Cursor::Move(Sint32 dir)
{
    Sint32 inc = 1;
    if (Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_POOLPIECE)
    {
        inc = 2;
    }

    switch (dir)
    {
    case DIRECTION_RIGHT: X += inc; break;
    case DIRECTION_UP: Z -= inc; break;
    case DIRECTION_LEFT: X -= inc; break;
    case DIRECTION_DOWN: Z += inc; break;
    }

    return Move(X, Y, Z);
}

/**
 * Work out which squares the piece covers and where its models are drawn.
 *
 * The cursor is pushed back until the whole piece is inside the park, and a
 * piece of a pool goes to even squares.  The piece is shown on top of the
 * highest square under it.  The text about what is left of the park is written
 * here as well.
 */
void Cursor::SetPosition()
{
    Sint32 rot_adjust = 0;

    if ((WRot & 1) != (LRot & 1)) rot_adjust = Rot;

    switch (rot_adjust)
    {
    case 0:
        XRot = X - (WRot >> 1);
        ZRot = Z - (LRot >> 1);
        break;
    case 1:
        XRot = X - (WRot >> 1);
        ZRot = Z - ((LRot + 1) >> 1);
        break;
    case 2:
        XRot = X - ((WRot + 1) >> 1);
        ZRot = Z - ((LRot + 1) >> 1);
        break;
    case 3:
        XRot = X - ((WRot + 1) >> 1);
        ZRot = Z - (LRot >> 1);
        break;
    }

    HRot = H;
    YRot = Y;

    while (XRot < 0)
    {
        XRot++;
        X++;
    }
    while (XRot + WRot > GridSizeX)
    {
        XRot--;
        X--;
    }
    while (ZRot < 0)
    {
        ZRot++;
        Z++;
    }
    while (ZRot + LRot > GridSizeZ)
    {
        ZRot--;
        Z--;
    }

    if ((Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_POOLPIECE) != 0)
    {
        if ((XRot & 1) != 0)
        {
            XRot--;
            X--;
        }
        if ((ZRot & 1) != 0)
        {
            ZRot--;
            Z--;
        }
    }

    StartScreenX = ScreenX;
    StartScreenZ = ScreenZ;

    // The piece glides to the middle of the squares that it covers.
    TargetScreenX = ((-GridSizeX >> 1) + XRot) * LevelGenerator::GridCellWidth + ((WRot * LevelGenerator::GridCellWidth) >> 1);
    TargetScreenZ = ((GridSizeZ >> 1) - ZRot) * LevelGenerator::GridCellWidth - ((LRot * LevelGenerator::GridCellWidth) >> 1);

    TargetScreenX <<= FRACBITS;
    TargetScreenZ <<= FRACBITS;

    StartCameraX = CameraX;
    StartCameraZ = CameraZ;

    TargetCameraX = (((-GridSizeX >> 1) + X) * LevelGenerator::GridCellWidth) << FRACBITS;
    TargetCameraZ = (((GridSizeZ >> 1) - Z) * LevelGenerator::GridCellWidth) << FRACBITS;

    ScreenY = (-H * LevelGenerator::GridCellHeight) >> 1;
    ScreenY <<= FRACBITS;

    Sint32 lowest_slot = 0;
    for (Sint32 j = 0; j < LRot; j++)
    {
        for (Sint32 i = 0; i < WRot; i++)
        {
            Sint32 temp = LevelGenerator::GridTab[ZRot + j][XRot + i].numUsedSlots - 1;
            if (lowest_slot < temp) lowest_slot = temp;
        }
    }
    YRot = lowest_slot;

    Sint32 last_model = -1;
    for (Sint32 i = 0; i < MODELS_PER_PIECE; i++)
    {
        if (Models[i].index != NoGridModel)
        {
            Models[i].rot = Rot;

            switch (Rot)
            {
            case 0:
                Models[i].XRot = XRot + Models[i].X;
                Models[i].ZRot = ZRot + Models[i].Z;
                Models[i].WRot = Models[i].W;
                Models[i].LRot = Models[i].L;
                break;

            case 1:
                Models[i].XRot = XRot + Models[i].Z;
                Models[i].ZRot = ZRot + LRot - Models[i].X - Models[i].W;
                Models[i].WRot = Models[i].L;
                Models[i].LRot = Models[i].W;
                break;

            case 2:
                Models[i].XRot = XRot + WRot - Models[i].X - Models[i].W;
                Models[i].ZRot = ZRot + LRot - Models[i].Z - Models[i].L;
                Models[i].WRot = Models[i].W;
                Models[i].LRot = Models[i].L;
                break;

            case 3:
                Models[i].XRot = XRot + WRot - Models[i].Z - Models[i].L;
                Models[i].ZRot = ZRot + Models[i].X;
                Models[i].WRot = Models[i].L;
                Models[i].LRot = Models[i].W;
                break;
            }

            Models[i].YRot = Models[i].Y;
            Models[i].HRot = Models[i].H;
            Models[i].ScreenY = (-lowest_slot - Models[i].YRot) * LevelGenerator::GridCellHeight * ONE;
            Models[i].item.Model = Models[i].index;

            if (last_model >= 0) Models[last_model].item.NextItem = &Models[i].item;
            last_model = i;
        }
    }

    NewLocation = false;
    SetupBaseIndicator();
    RefreshGapTool();

    Sint32 memory = LevelEditor::GetAvailableMemory();
    Sint32 poolFaces = EditorOutModel::GetNumAvailableFaces();
    Sint32 faces = LevelGenerator::GetNumFreeFaces();
    sprintf(EditorResourceText, "mem: %d faces: %d polys: %d", memory, poolFaces, faces);
}

/** Show the gap that is on the model under the cursor, while the gap piece is selected. */
void Cursor::RefreshGapTool()
{
    if (Models[0].index != GapEditorPiece)
        Ed->HideAllGapsExcept(0);
    else
        Ed->HideAllGapsExcept(GetHighestOverlappedModel());
}

/**
 * Find the finished gap that is on the model under the cursor.
 *
 * @param pHalfNumber Gets which side of the gap it is; can be null.
 * @return The gap, or NoGap.
 */
Sint32 Cursor::GetOverlappedGapIndex(Sint32 *pHalfNumber)
{
    EditorOutModel *pModel = GetHighestOverlappedModel();
    if (!pModel) return NoGap;

    Sint32 x = pModel->XCell;
    Sint32 y = pModel->YCell;
    Sint32 z = pModel->ZCell;
    for (Sint32 gap = 0; gap < LevelGenerator::MAX_GAPS; gap++)
    {
        GapInfo *pGap = &LevelGenerator::GapTab[gap];
        for (Sint32 side = 0; side < 2; side++)
        {
            if (pGap->type != GapInfo::Unused && pGap->type != GapInfo::Incomplete && pGap->x[side] == x && pGap->y[side] == y && pGap->z[side] == z)
            {
                if (pHalfNumber) *pHalfNumber = side;
                return gap;
            }
        }
    }
    return NoGap;
}

/**
 * Move the piece and the camera's target a quarter of the way in each of the
 * four frames after a step or a turn, and keep the models that the piece would
 * run into as wireframes.
 */
void Cursor::Update()
{
    Angle = (StartAngle + (((TargetAngle - StartAngle) * Gradient) >> 2)) & AngleMask;
    ScreenX = StartScreenX + (((TargetScreenX - StartScreenX) * Gradient) >> 2);
    ScreenZ = StartScreenZ + (((TargetScreenZ - StartScreenZ) * Gradient) >> 2);
    CameraX = StartCameraX + (((TargetCameraX - StartCameraX) * Gradient) >> 2);
    CameraZ = StartCameraZ + (((TargetCameraZ - StartCameraZ) * Gradient) >> 2);

    if (NewLocation)
    {
        WireframeCollidingPieces(true);
        NewLocation = false;
    }

    if (Gradient < MoveFrames)
    {
        WireframeCollidingPieces(true);
        Gradient++;
        if (Gradient == MoveFrames) NewLocation = true;
    }

    for (Sint32 i = 0; i < MODELS_PER_PIECE; i++)
    {
        if (Models[i].index != NoGridModel)
        {
            Models[i].ScreenX = ScreenX + (Models[i].X * Cosine(Angle) - Models[i].Z * Sine(Angle)) * LevelGenerator::GridCellWidth;
            Models[i].ScreenZ = ScreenZ + (Models[i].X * Sine(Angle) + Models[i].Z * Cosine(Angle)) * LevelGenerator::GridCellWidth;

            Models[i].item.Position.vx = Models[i].ScreenX;
            Models[i].item.Position.vy = Models[i].ScreenY;
            Models[i].item.Position.vz = Models[i].ScreenZ;
            Models[i].item.Angles.vy = FullTurn - Angle;
        }
    }

    SortModels();
}

/** Draw the piece, a pool see-through, and the squares under it. */
void Cursor::Draw()
{
    bool is_pool_piece = (Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_POOLPIECE) != 0;
    if (is_pool_piece) Ed->SourceModelTab[Models[0].index].SetTransparency(true);
    M3d_Render(&Models[0]);
    if (is_pool_piece) Ed->SourceModelTab[Models[0].index].SetTransparency(false);
    DrawBaseIndicator();
}

/**
 * Place the piece into the park.
 *
 * It needs memory and faces, squares of one height without anything in the
 * way, and may not reach above the top slot.  A pool goes into the ground only,
 * and has to fit the pools on its four sides.  There can only be as many starts
 * for horse as the park has room for.
 *
 * @return Whether the piece was placed.
 */
bool Cursor::Stamp()
{
    Sint32 link1;
    EditorOutModel *mod;

    if (LevelEditor::GetAvailableMemory() == 0) return false;
    if (EditorOutModel::GetNumAvailableFaces() == 0) return false;
    if (LevelGenerator::GetNumFreeFaces() == 0) return false;

    if (Models[0].index == HorsePiece && Ed->NumHorseRestarts >= LevelGenerator::MAX_HORSE_RESTARTS) return false;

    Sint32 slot = LevelGenerator::GridTab[ZRot][XRot].numUsedSlots - 1;
    Sint32 top_slot;
    if ((Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_RISERPIECE) != 0)
        top_slot = slot + Models[0].H;
    else
        top_slot = slot;

    if (top_slot >= NUM_CELL_SLOTS) return false;

    for (Sint32 z = ZRot; z < ZRot + LRot; z++)
    {
        for (Sint32 x = XRot; x < XRot + WRot; x++)
        {
            if (LevelGenerator::GridTab[z][x].numUsedSlots - 1 != slot) return false;
            if (Ed->OutModelMap[z][x].modelInSlot[slot] != 0) return false;
        }
    }

    Sint32 this_slot = Models[0].YRot + slot;
    if ((Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_POOLPIECE) != 0 && this_slot > 0) return false;

    if (XRot > 0)
    {
        mod = Ed->OutModelMap[ZRot][XRot - 1].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_LEFT, Rot);
            if (!ComparePoolLinks(link1, GetPoolLink(mod->SourceModel->mIndex, POOL_SIDE_RIGHT, mod->Rot))) return false;
        }
    }

    if (XRot + WRot < GridSizeX)
    {
        mod = Ed->OutModelMap[ZRot][XRot + WRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_RIGHT, Rot);
            if (!ComparePoolLinks(link1, GetPoolLink(mod->SourceModel->mIndex, POOL_SIDE_LEFT, mod->Rot))) return false;
        }
    }

    if (ZRot > 0)
    {
        mod = Ed->OutModelMap[ZRot - 1][XRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_UP, Rot);
            if (!ComparePoolLinks(link1, GetPoolLink(mod->SourceModel->mIndex, POOL_SIDE_DOWN, mod->Rot))) return false;
        }
    }

    if (ZRot + LRot < GridSizeZ)
    {
        mod = Ed->OutModelMap[ZRot + LRot][XRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_DOWN, Rot);
            if (!ComparePoolLinks(link1, GetPoolLink(mod->SourceModel->mIndex, POOL_SIDE_UP, mod->Rot))) return false;
        }
    }

    Ed->AddModel(XRot, ZRot, this_slot, Rot, Models[0].index);

    // Never true: the piece stands in the last slot that is in use.
    if (LevelGenerator::GridTab[ZRot][XRot].numUsedSlots <= this_slot)
    {
        LevelGenerator::GridTab[ZRot][XRot].numUsedSlots = Models[0].H + this_slot;
    }

    if ((Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_RISERPIECE) != 0)
    {
        for (Sint32 z = ZRot; z < ZRot + LRot; z++)
        {
            for (Sint32 x = XRot; x < XRot + WRot; x++)
            {
                LevelGenerator::GridTab[z][x].numUsedSlots = Models[0].H + this_slot + 1;
                for (Sint32 s = 1; s < Models[0].H + 1; s++)
                {
                    LevelGenerator::GridTab[z][x].modelIndex[this_slot + s] = NoGridModel;
                }
            }
        }
    }

    return true;
}

/**
 * Put one side of a gap on the model under the cursor.
 *
 * @param gapIndex     The gap that needs its second side, or NoGap to start a new one.
 * @param pNewGapIndex Gets the gap.
 * @return Whether there was room, and the model has no gap yet.
 */
bool Cursor::StampGapPiece(Sint32 gapIndex, Sint32 *pNewGapIndex)
{
    if (LevelEditor::GetAvailableMemory() == 0 && gapIndex == NoGap) return false;

    EditorOutModel *pModel = GetHighestOverlappedModel();
    if (!pModel) return false;
    if (pModel->mpGapPiece) return false;

    *pNewGapIndex = Ed->AddGapPiece(pModel->XCell, pModel->YCell, pModel->ZCell, gapIndex);
    return *pNewGapIndex != NoGap;
}

/**
 * Remove the highest pieces under the cursor.  Only if there are none, the
 * pieces that raise the floor are removed as well.
 *
 * @return Whether anything was removed.
 */
bool Cursor::Remove()
{
    bool successful_remove = false;
    Sint32 lowest_removal_slot = 0;

    for (Sint32 pass = 0; pass < 2; pass++)
    {
        bool force = pass == 1;
        for (Sint32 cursor_z = ZRot; cursor_z < ZRot + LRot; cursor_z++)
        {
            for (Sint32 cursor_x = XRot; cursor_x < XRot + WRot; cursor_x++)
            {
                if (Ed->RemoveModelFromMap(cursor_x, cursor_z, &lowest_removal_slot, force)) successful_remove = true;
            }
        }
        if (!force && successful_remove) break;
    }

    Move(X, Y, Z);
    return successful_remove;
}

/** Remove the gap that is on the model under the cursor, and return whether there was one. */
bool Cursor::RemoveGapPiece()
{
    EditorOutModel *pModel = GetHighestOverlappedModel();
    if (!pModel || !pModel->mpGapPiece) return false;
    Ed->RemoveGapPiece(pModel->XCell, pModel->YCell, pModel->ZCell);
    return true;
}

/** Return the highest model that stands on the first square of the cursor, or null. */
EditorOutModel *Cursor::GetHighestOverlappedModel()
{
    EditorOutModel *pModel = 0;
    Sint32 slot;
    for (slot = LevelGenerator::GridTab[ZRot][XRot].numUsedSlots - 1; slot >= 0; slot--)
    {
        pModel = Ed->OutModelMap[ZRot][XRot].modelInSlot[slot];
        if (pModel) break;
    }
    if (slot < 0) return 0;
    return pModel;
}

/**
 * Show the pieces that are in the way of the cursor as wireframes, or in full
 * again, together with the faces and the floor they hide.  Pieces that raise the
 * floor stay as they are.
 *
 * @param wireframe_on Whether intersecting models should be wireframed.
 */
void Cursor::WireframeCollidingPieces(bool wireframe_on)
{
    Sint32 ztop = ZRot < 0 ? 0 : ZRot;
    Sint32 zbottom = (ZRot + LRot > GridSizeZ) ? GridSizeZ : ZRot + LRot;
    Sint32 xleft = XRot < 0 ? 0 : XRot;
    Sint32 xright = (XRot + WRot > GridSizeX) ? GridSizeX : XRot + WRot;

    Sint32 highest_slot = 0;
    for (Sint32 z = ztop; z < zbottom; z++)
    {
        for (Sint32 x = xleft; x < xright; x++)
        {
            if (highest_slot < LevelGenerator::GridTab[z][x].numUsedSlots - 1) highest_slot = LevelGenerator::GridTab[z][x].numUsedSlots - 1;
        }
    }

    for (Sint32 slot = 0; slot < highest_slot + 1; slot++)
    {
        for (Sint32 z = ztop; z < zbottom; z++)
        {
            for (Sint32 x = xleft; x < xright; x++)
            {
                EditorOutModel *das_model = Ed->OutModelMap[z][x].modelInSlot[slot];

                if (das_model != 0 && (das_model->SourceModel->flags & PIECEFLAG_RISERPIECE) == 0)
                {
                    Ed->UnhideFaces(das_model, wireframe_on);
                    if (wireframe_on)
                        das_model->TargetModel->Flags |= MODELFLAGS_WIREFRAME;
                    else
                        das_model->TargetModel->Flags &= ~(MODELFLAGS_WIREFRAME | MODELFLAGS_INVISIBLE);
                    Ed->UnhideFloor(das_model, wireframe_on);
                }
            }
        }
    }
}

/**
 * Tell the generator from which side of the park the camera looks, so that it
 * can sort the models.
 */
void Cursor::SortModels()
{
    CameraDirX = 0;
    if (CamVect.vx < 0)
        CameraDirX = -1;
    else if (CamVect.vx > 0)
        CameraDirX = 1;

    CameraDirZ = 0;
    if (CamVect.vz < 0)
        CameraDirZ = 1;
    else if (CamVect.vz > 0)
        CameraDirZ = -1;

    Ed->SortModels(CameraDirX, CameraDirZ);
}

/**
 * Return on which side of the cursor a model stands, as the camera sees it.
 *
 * Where they could cover each other either way, the one with the higher top is
 * in front, and with tops of one height the model, unless it starts lower.
 */
inline Cursor::ESide Cursor::CompareCursorPosition(EditorOutModel *model)
{
    bool canBeBehind = true;
    if (CameraDirX < 0 && model->XCell >= XRot + WRot)
        canBeBehind = false;
    else if (CameraDirX > 0 && model->XCell + model->WCell <= XRot)
        canBeBehind = false;
    if (CameraDirZ < 0 && model->ZCell >= ZRot + LRot)
        canBeBehind = false;
    else if (CameraDirZ > 0 && model->ZCell + model->LCell <= ZRot)
        canBeBehind = false;

    bool canBeInFront = true;
    if (CameraDirX < 0 && model->XCell + model->WCell <= XRot)
        canBeInFront = false;
    else if (CameraDirX > 0 && model->XCell >= XRot + WRot)
        canBeInFront = false;
    if (CameraDirZ < 0 && model->ZCell + model->LCell <= ZRot)
        canBeInFront = false;
    else if (CameraDirZ > 0 && model->ZCell >= ZRot + LRot)
        canBeInFront = false;

    if (!canBeBehind && !canBeInFront) return SIDE_NONE;

    if (canBeBehind && canBeInFront)
    {
        Sint32 top = YRot + RealH;
        Sint32 modelTop = model->YCell + model->RealHCell;
        if (modelTop < top) return SIDE_BEHIND;
        if (modelTop > top) return SIDE_IN_FRONT;
        if (model->YCell < YRot) return SIDE_BEHIND;
        return SIDE_IN_FRONT;
    }

    if (canBeBehind) return SIDE_BEHIND;
    return SIDE_IN_FRONT;
}

/**
 * Show only the models behind the cursor, or only those in front of it.
 *
 * The first call of a frame, for those behind, also moves them to the start of
 * the drawing order.
 */
void Cursor::PushbackPieces(bool draw_back)
{
    Sint32 count = Ed->SortListEnd;
    EditorOutModel **ppModels = Ed->SortList;

    if (draw_back)
    {
        Sint32 first = 0;
        Sint32 last = count - 1;
        bool wrongOrder;
        do
        {
            for (; first < count; first++)
            {
                if (CompareCursorPosition(ppModels[first]) == SIDE_IN_FRONT) break;
            }
            for (; last >= 0; last--)
            {
                if (CompareCursorPosition(ppModels[last]) == SIDE_BEHIND) break;
            }
            wrongOrder = first < last;
            if (wrongOrder)
            {
                EditorOutModel *pModel = ppModels[first];
                ppModels[first] = ppModels[last];
                ppModels[last] = pModel;
            }
        } while (wrongOrder);
        mLastBlocked = first - 1;
    }

    for (Sint32 i = 0; i < count; i++)
    {
        EditorOutModel *model = ppModels[i];
        bool draw_it;
        if (i <= mLastBlocked)
            draw_it = draw_back;
        else
            draw_it = !draw_back;
        if (draw_it)
        {
            if ((model->TargetModel->Flags & MODELFLAGS_KEEPFLOORHIDDEN) == 0) model->TargetModel->Flags &= ~MODELFLAGS_INVISIBLE;
        }
        else
        {
            model->TargetModel->Flags |= MODELFLAGS_INVISIBLE;
        }
    }

    Ed->HideWalls(!draw_back);
}

/**
 * Records the editor camera's viewing vector. SortModels takes the camera's
 * grid direction from it when ordering the placed models.
 *
 * @param camera New camera-target direction vector.
 */
void Cursor::SetCameraTargetVector(SVector camera)
{
    CamVect = camera;
}

/**
 * Lay out the squares that are drawn under a piece which needs them.
 *
 * Those over the highest ground below the piece are left out.
 */
void Cursor::SetupBaseIndicator()
{
    Sint32 piece;

    if (!(Ed->SourceModelTab[Piece].flags & PIECEFLAG_SHOWBASE))
    {
        mShowBase = false;
        return;
    }

    Sint32 x = (XRot - (GridSizeX >> 1)) * LevelGenerator::GridCellWidth;
    Sint32 z = ((GridSizeZ >> 1) - ZRot) * LevelGenerator::GridCellWidth;
    mShowBase = true;
    piece = Floor1X1Piece[0];
    x += Ed->SourceModelTab[piece].xleft;
    z -= Ed->SourceModelTab[piece].ztop;

    for (Sint32 j = 0; j < LRot; j++)
    {
        for (Sint32 i = 0; i < WRot; i++)
        {
            mBaseTile[j][i].Flags = 0;
            mBaseTile[j][i].Inquiry = 0;
            mBaseTile[j][i].TintIndex = 0;
            mBaseTile[j][i].RGB = 0;
            mBaseTile[j][i].Angles.vx = 0;
            mBaseTile[j][i].Angles.vy = 0;
            mBaseTile[j][i].Angles.vz = 0;
            mBaseTile[j][i].Model = piece;
            mBaseTile[j][i].Region = Ed->SourceRegion;
            mBaseTile[j][i].Frame = 0;
            mBaseTile[j][i].Anim = 0;
            mBaseTile[j][i].Position.vx = (x + i * LevelGenerator::GridCellWidth) << FRACBITS;
            mBaseTile[j][i].Position.vz = (z - j * LevelGenerator::GridCellWidth) << FRACBITS;
            mBaseTile[j][i].Position.vy = (-YRot * LevelGenerator::GridCellHeight) << FRACBITS;
            mBaseTile[j][i].NextItem = &mBaseTile[j][i + 1];
        }
        mBaseTile[j][WRot - 1].NextItem = &mBaseTile[j + 1][0];
    }
    mBaseTile[LRot - 1][WRot - 1].NextItem = 0;

    Sint32 highest = 0;
    for (Sint32 zmap = ZRot; zmap < ZRot + LRot; zmap++)
    {
        for (Sint32 xmap = XRot; xmap < XRot + WRot; xmap++)
        {
            Sint32 height = LevelGenerator::GridTab[zmap][xmap].numUsedSlots - 1;
            if (highest < height) highest = height;
        }
    }

    for (Sint32 zmap = ZRot; zmap < ZRot + LRot; zmap++)
    {
        for (Sint32 xmap = XRot; xmap < XRot + WRot; xmap++)
        {
            if (LevelGenerator::GridTab[zmap][xmap].numUsedSlots - 1 == highest) mBaseTile[zmap - ZRot][xmap - XRot].Flags |= ITEMFLAGS_INVISIBLE;
        }
    }
}

/** Draw the outlines of the squares under the piece in red. */
void Cursor::DrawBaseIndicator()
{
    if (mShowBase)
    {
        Sint32 piece = Floor1X1Piece[0];
        Sint32 oldColor = ForceWireFrameColor;
        ForceWireFrameColor = M3dWireRed;
        Ed->SourceModelTab[piece].mModel->Flags |= MODELFLAGS_WIREFRAME;
        M3d_Render(mBaseTile);
        Ed->SourceModelTab[piece].mModel->Flags &= ~MODELFLAGS_WIREFRAME;
        ForceWireFrameColor = oldColor;
    }
}

/**
 * Print the generated park's item links, packed models and trailing packets.
 * It looks at no more than 16 models, and at 16 faces of each.
 *
 * Nothing calls it. Its name is a best guess.
 */
void CheckGeneratedPSX(Uint32 *psx)
{
    enum { DisplayLimit = 16 };
    printf("\nVERIFYING PSX\n\n");
    printf("version: %x\n", psx[CFILE_VERSION]);
    Sint32 itemCount = PSXFile_ItemCount(psx);
    printf("number of items: %d\n", itemCount);
    SItem *items = PSXFile_Items(psx);
    for (Sint32 i = 0; i < itemCount; ++i)
    {
        printf("Item %d at: %x, next at %x, diff is %d\n", i, &items[i], items[i].NextItem, sizeof(SItem));
    }

    // The generated model table starts with its count right after the items.
    const Uint32 *modelCount = (Uint32 *)(items + itemCount);
    Sint32 numModels = *modelCount;
    printf("\nnumber of models: %d\n", numModels);
    const Uint32 *models = modelCount + 1;
    const Uint8 *cursor = (const Uint8 *)(models + numModels);
    for (Sint32 i = 0; i < numModels && i < DisplayLimit; ++i)
    {
        printf("model %d: supposedly at %x, actually at %x\n", i, models[i], cursor);
        const SModel *model = (const SModel *)cursor;
        printf("   NumVertices %d, NumNormals %d, NumFaces %d\n", model->NumVertices, model->NumNormals, model->NumFaces);
        const ModelBounds *box = Model_Bounds(model);
        printf("   Box: [%d,%d],[%d,%d],[%d,%d]\n", box->xmax, box->xmin, box->ymax, box->ymin, box->zmax, box->zmin);

        Sint32 modelSize = ModelFaceOffset(model->NumVertices, model->NumNormals);
        const Uint8 *face = cursor + modelSize;
        for (Sint32 f = 0; f < model->NumFaces && f < DisplayLimit; ++f)
        {
            Uint16 flags = M3dFace_Header(face).Flags;
            printf("      face %d: ", f);
            Sint32 bytes = sizeof(SFace);
            if (flags & FACEFLAGS_TEXTURED)
            {
                bytes = sizeof(M3dTexturedFace);
                printf("textured ");
            }
            if ((flags & FACEFLAGS_GOURAUDLIT) == FACEFLAGS_GOURAUDLIT)
            {
                bytes += 2 * sizeof(Uint32);
                printf("lit ");
            }
            if (flags & FACEFLAGS_TILED)
            {
                bytes += sizeof(Uint32);
                printf("tiled ");
            }
            printf("\n");
            modelSize += bytes;
            face += bytes;
        }
        cursor += modelSize;
    }

    // The packets come right after the last model.
    const Uint32 *packet = (const Uint32 *)cursor;
    if (packet[PSXPacket_Type] == PK_ZONE)
        printf("Zones packet seems OK\n");
    else
        printf("Zones packet incorrect\n");
    packet += PSXPacket_HeaderWords + packet[PSXPacket_NumBytes] / sizeof(Uint32);
    if (packet[PSXPacket_Type] == PK_END)
        printf("Terminator packet seems OK\n");
    else
        printf("Terminator packet incorrect\n");
}

// The rest of the module.
#include "LEVELGEN.cpp"
#include "GENOBJS.cpp"
#include "FACEREMOVAL.cpp"
#include "EDITORPIECES.cpp"
