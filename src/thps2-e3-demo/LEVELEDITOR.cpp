// LEVELEDITOR.cpp -- The park editor: its code module, main loop, menus, piece
// selection, camera and cursor.

#include "TYPES.h"
#include "CAREER.h"
#include "DB.h"
#include "EDITORGLOBAL.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "EDITORPIECES.h"
#include "FILEIO.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "GLEVEL.h"
#include "IMAGE.h"
#include "LEVELEDITOR.h"
#include "LEVELGENERATOR.h"
#include "LOADINGSCREEN.h"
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
#include "SPOOL.h"
#include "UTILS.h"
#include <LIBETC.H>
#include <LIBGPU.H>
#include <LIBGTE.H>
#include <STDIO.H>
#include "COLORMENUITEM.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIMITS.H>
#include <INLINE_C.H>
#include "CSPECIALDISPLAY.h"
#include "SLINESEG.h"
#include "M3DMATHS.h"
#include "CCHUNKBIT.h"
#include "CWOBBLYGLOW.h"
#include "CFLATBIT.h"
#include "CRIBBON.h"
#include "CBODY.h"
#include "M3DFACE.h"
#include "MODELBOUNDS.h"
#include "CCAMERA.h"

enum {
    /** Quarter turns that a piece can have. */
    RotationCount = 4,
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

/** Free bytes below which the bar is yellow and red. */
enum { YellowMemory = 100000, RedMemory = 25000 };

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
    LevelGenerator *pGenerator = new LevelGenerator(true);
    char theme_name[10];

    sprintf(theme_name, "SkEd%d", GenerateThemeNumber + 1);
    pGenerator->LoadModels(theme_name);
    pGenerator->CreatePSX(&GenerateRegion, true);
    pGenerator->FakeTrig();
    delete pGenerator;
}

/** Throw the level that was made from the park away. */
void EdMod_UnloadPark(const Uint32 *p_in, Uint32 *p_out)
{
    LevelGenerator::UnloadOutPSX(false);
}

/**
 * Runs the park editor from the front end: creates a LevelEditor, then each
 * frame keeps the front-end music loop going and draws and updates the
 * editor until Update reports that the player has left, and destroys it.
 */
void LevelEditor_Main(void)
{
    LevelEditor *Ed = new LevelEditor;
    do
    {
        FrontEnd2_UpdateMusicLoop();
        Ed->Draw();
    } while (Ed->Update() == 0);
    delete Ed;
}

/**
 * Construct a level-editor session and its owned editor subsystems.
 */
LevelEditor::LevelEditor()
{
    char theme_name[10];

    NewTheme = NoTheme;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    printf("Welcome to the Level Editor\n");
    CreateMenu();
    Db_Init(0, 0);
    FontManager::LoadFont("ingame1.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    FontManager::LoadFont("s2font2.fnt");
    if (!GEditedPark) LevelGenerator::Init(true);
    EditorPieces_SetTheme(GenerateThemeNumber);
    GEditedPark = 0;

    PieceManager = new SelectManager;
    PieceManager->SetTheme(GenerateThemeNumber, GridSizeIndex);

    mCamera = new EditorCamera;

    Gen = new LevelGenerator(false);

    mCursor = new Cursor(*Gen);

    sprintf(theme_name, "SkEd%d", GenerateThemeNumber + 1);
    Gen->LoadModels(theme_name);
    PieceManager->SetMaxAvailableMemory();
    Gen->CreatePSX(&mRegion, true);
    pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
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

/** Throw away the level and the parts of the editor. */
LevelEditor::~LevelEditor()
{
    delete mCamera;
    delete mCursor;
    LevelGenerator::UnloadOutPSX(true);
    delete Gen;
    delete PieceManager;

    FontManager::UnloadFont("ingame1.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    M3d_OTPushback = 0;
    M3d_OTPushback2 = 0;
    pCurrentViewport = (SViewport *)-1;
}

/**
 * Draw the park, the piece under the cursor, and what is open above them.
 *
 * What stands behind the piece is drawn first and what stands in front of it
 * last.  That needs the models in order; while they are still being sorted
 * the piece simply comes after the park.
 */
void LevelEditor::Draw()
{
    Db_DisplayDraw();
    Db_FlipClear();
    SCamera *C = MikeCamera;
    PieceManager->Draw();

    if (MenuState == SAVE || MenuState == LOAD) MMU_DrawIngameScreen();
    if (Wrapper) Wrapper->Menu->draw();

    M3d_RenderSetup(C, &mViewPort, pDoubleBuffer->OrderingTable);
    ForceWireFrameColor = M3dWireGreen;

    if (Gen->CurrentSortModel)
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

    M3d_RenderCleanup();
    ForceWireFrameColor = 0;
}

/**
 * Runs one frame of the editor.  The menu is updated first, and the
 * editor finishes once it reaches DONE.  After a park has been loaded its
 * models are built and the cursor goes to the middle.  With no menu open
 * the piece selector slides in, controller input is handled, and a theme
 * chosen from the menu is applied; otherwise
 * the selector slides out.  The cursor, camera and selector are then
 * updated, the frame waits for drawing to finish and for two vblanks since
 * the last frame, and the controllers are read.
 *
 * @return Whether the player leaves the editor.
 */
bool LevelEditor::Update()
{
    UpdateMenu();
    if (MenuState == DONE)
    {
        return true;
    }

    if (DidLoad)
    {
        DidLoad = false;
        mCursor->Move(0, 0, 0);
        Gen->NewThemeOrMap(NewTheme, mNewMapIndex, false);
        PieceManager->SetMaxAvailableMemory();
        Gen->CreatePSX(&mRegion, true);
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
        mCursor->Move(GridSizeMap[mNewMapIndex].X >> 1, 0, GridSizeMap[mNewMapIndex].Z >> 1);
        NewTheme = NoTheme;
    }

    if (MenuState == NOTHING)
    {
        PieceManager->SetMenuState(true);
        HandleInput();

        if (NewTheme != NoTheme)
        {
            Gen->NewThemeOrMap(NewTheme, NoParkSize, false);
            PieceManager->SetMaxAvailableMemory();
            Gen->CreatePSX(&mRegion, true);
            pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
            mCursor->Move(mCursor->X, mCursor->Y, mCursor->Z);
            NewTheme = NoTheme;
        }
    }
    else
    {
        PieceManager->SetMenuState(false);
    }

    mCursor->Update();
    mCamera->SetTarget(mCursor->CameraX, 0, mCursor->CameraZ);
    mCamera->Update();
    PieceManager->Update();

    while (DrawSync(1) != 0)
    {
    }
    VSync(0);
    Sint32 new_time;
    do
    {
        new_time = VSync(-1);
    } while (new_time < mTime + 2);
    mTime = new_time;

    if (mPadWait != 0)
    {
        mPadWait--;
    }

    Pad_Update();
    PollHost();

    return false;
}

/**
 * Give the park another theme and build it again at once.
 *
 * Nothing calls it; a theme chosen from the menu waits in NewTheme instead. Its name is a best guess.
 */
void LevelEditor::ChangeTheme(Sint32 theme)
{
    char theme_name[10];

    if (theme != GenerateThemeNumber)
    {
        GenerateThemeNumber = theme;
        LevelGenerator::SetMapTheme(theme);
        PieceManager->SetTheme(GenerateThemeNumber, NoParkSize);
        sprintf(theme_name, "SkEd%d", GenerateThemeNumber + 1);
        LevelGenerator::UnloadOutPSX(true);
        Gen->LoadModels(theme_name);
    }
    Gen->CreatePSX(&mRegion, true);
    pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
    mCursor->Move(mCursor->X, mCursor->Y, mCursor->Z);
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
        if (mCursor->Stamp() != 0)
        {
            SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
            Gen->CreatePSX(&mRegion, false);
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
    }

    if (Pad[0].Triangle.Triggered != 0)
    {
        Pad[0].Triangle.Triggered = 0;
        if (mCursor->Remove() != 0)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Gen->CreatePSX(&mRegion, false);
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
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
    }
}

/** Start without menus. */
void LevelEditor::CreateMenu()
{
    MenuState = NOTHING;
    Wrapper = 0;
    DidLoad = false;
}

/**
 * Run the open menu or memory card screen, and act on the player's choice.
 *
 * Every menu is created in its first frame.
 */
void LevelEditor::UpdateMenu()
{
    enum { ParkSlots = 10 };
    enum { LoadBufferSize = 0x1B80 };

    switch (MenuState)
    {
    case NOTHING:
        if (Pad[0].Start.Triggered)
        {
            Pad[0].Start.Triggered = 0;
            LastMenuState = NOTHING;
            MenuState = MAIN;
        }
        break;

    case MAIN:
        if (!Wrapper)
        {
            char *names[9] = {"CONTINUE", "PLAY", "PLAY 2P", "NEW PARK", "SET THEME", "SAVE", "LOAD", "ACCESS CD", "QUIT"};
            Sint32 ids[9] = {SELECT_CONTINUE, SELECT_PLAY, SELECT_PLAY_2P, SELECT_NEW_PARK, SELECT_THEME, SELECT_SAVE, SELECT_LOAD, SELECT_ACCESS_CD, SELECT_QUIT};

            Wrapper = new TextMenuWrapper(names, ids, 9, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            LastMenuState = MAIN;
            switch (Wrapper->GetHighlightedId())
            {
            case SELECT_QUIT: MenuState = VERIFY_CHOICE; break;
            case SELECT_NEW_PARK: MenuState = NEW_PARK; break;
            case SELECT_SAVE:
            {
                Sint32 size = LevelGenerator::SaveMapToBuffer(&mpSaveBuffer);
                MMU_InitSaveParkScreen(mpSaveBuffer, size, 1);
                MenuState = SAVE;
                break;
            }
            case SELECT_LOAD:
                mpLoadBuffer = (Uint32 *)Mem_New(LoadBufferSize, SMALLHEAP, 1);
                MMU_InitLoadParkScreen(mpLoadBuffer, LoadBufferSize);
                MenuState = LOAD;
                break;
            case SELECT_CONTINUE:
            default: MenuState = NOTHING; break;
            case SELECT_PLAY:
                MenuState = DONE;
                GEditedPark = 1;
                FrontEnd2_TwoPlayer = false;
                break;
            case SELECT_PLAY_2P:
                MenuState = DONE;
                GEditedPark = 1;
                FrontEnd2_TwoPlayer = true;
                break;
            case SELECT_THEME: MenuState = SET_THEME; break;
            case SELECT_ACCESS_CD: MenuState = LOAD_PC; break;
            }
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case SET_THEME:
        if (!Wrapper)
        {
            char *names[EditorThemeCount] = {"POWER PLANT", "INDUSTRIAL", "OUTDOOR", "BONUS THEME"};
            Sint32 ids[EditorThemeCount] = {THEME_POWER_PLANT, THEME_INDUSTRIAL, THEME_OUTDOOR, THEME_SCHOOL};

            Wrapper = new TextMenuWrapper(names, ids, EditorThemeCount, "ingame1.fnt", false);
            // The bonus theme cannot be chosen yet.
            Wrapper->ItemList[THEME_SCHOOL]->Selectable = 0;
        }
        else if (Wrapper->TestComplete())
        {
            NewTheme = Wrapper->GetHighlightedId();
            if (NewTheme == NoTheme)
                MenuState = MAIN;
            else
                MenuState = NOTHING;
            LastMenuState = SET_THEME;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case LOAD:
    {
        Sint32 result = MMU_UpdateIngameScreen();
        switch (result)
        {
        case MEMRESULT_DONE:
            LevelGenerator::LoadMapFromBuffer(mpLoadBuffer, &mMapInfo);
            DidLoad = true;
            NewTheme = mMapInfo.theme;
            mNewMapIndex = mMapInfo.gridSizeIndex;
        case MEMRESULT_BACK:
            MenuState = NOTHING;
            Mem_Delete(mpLoadBuffer);
            MMU_FreeIngameScreen(result);
            break;
        }
        break;
    }

    case SAVE:
    {
        Sint32 result = MMU_UpdateIngameScreen();
        switch (result)
        {
        case MEMRESULT_DONE:
        case MEMRESULT_BACK:
            MenuState = NOTHING;
            Mem_Delete(mpSaveBuffer);
            MMU_FreeIngameScreen(result);
            break;
        }
        break;
    }

    case NEW_PARK:
        if (!Wrapper)
        {
            char *names[NUM_PARK_SIZES] = {"16 BY 16", "24 BY 24", "30 BY 30", "30 BY 18", "60 BY 6"};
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

    case SAVE_PC_MENU:
        if (!Wrapper)
        {
            char *names[2] = {"SAVE", "LOAD"};
            Sint32 ids[2] = {PC_SAVE, PC_LOAD};

            Wrapper = new TextMenuWrapper(names, ids, 2, "ingame1.fnt", false);
        }
        else if (Wrapper->TestComplete())
        {
            switch (Wrapper->GetHighlightedId())
            {
            case PC_SAVE: MenuState = SAVE_PC; break;
            case PC_LOAD: MenuState = LOAD_PC; break;
            default: MenuState = MAIN; break;
            }
            LastMenuState = SAVE_PC_MENU;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case SAVE_PC:
        if (!Wrapper)
        {
            char names[ParkSlots][2];
            char *name_ptrs[ParkSlots];
            Sint32 ids[ParkSlots];

            for (Sint32 i = 0; i < ParkSlots; i++)
            {
                sprintf(names[i], "%d", i);
                name_ptrs[i] = names[i];
                ids[i] = i;
            }

            Wrapper = new TextMenuWrapper(name_ptrs, ids, ParkSlots, "ingame1.fnt", true);
        }
        else if (Wrapper->TestComplete())
        {
            Sint32 id = Wrapper->GetHighlightedId();
            if (id >= 0 && id < ParkSlots)
            {
                sprintf(SaveName, "park%d.prk", id);
                MenuState = VERIFY_CHOICE;
            }
            else
            {
                MenuState = SAVE_PC_MENU;
            }
            LastMenuState = SAVE_PC;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case LOAD_PC:
        if (!Wrapper)
        {
            char names[ParkSlots][2];
            char *name_ptrs[ParkSlots];
            Sint32 ids[ParkSlots];

            for (Sint32 i = 0; i < ParkSlots; i++)
            {
                sprintf(names[i], "%d", i);
                name_ptrs[i] = names[i];
                ids[i] = i;
            }

            Wrapper = new TextMenuWrapper(name_ptrs, ids, ParkSlots, "ingame1.fnt", true);
        }
        else if (Wrapper->TestComplete())
        {
            Sint32 id = Wrapper->GetHighlightedId();
            if (id >= 0 && id < ParkSlots)
            {
                char load_name[14];
                sprintf(load_name, "park%d.prk", id);
                Uint32 *pFile = (Uint32 *)Mem_New(FileIO_Open(load_name), BIGHEAP, 1);
                FileIO_Load(pFile);
                FileIO_Sync();
                LevelGenerator::LoadMapFromBuffer(pFile, &mMapInfo);
                NewTheme = mMapInfo.theme;
                mNewMapIndex = mMapInfo.gridSizeIndex;
                Mem_Delete(pFile);
                MenuState = NOTHING;
                DidLoad = true;
            }
            else
            {
                MenuState = MAIN;
            }
            LastMenuState = LOAD_PC;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case VERIFY_CHOICE:
        if (!Wrapper)
        {
            char *names[3] = {"", "YES", "NO"};
            Sint32 ids[3] = {MenuTitleId, SELECT_YES, SELECT_NO};
            char title[30];

            switch (LastMenuState)
            {
            case SAVE_PC: sprintf(title, "save over this file?"); break;
            case NEW_PARK: sprintf(title, "erase current park?"); break;
            default: sprintf(title, "are you sure?"); break;
            }
            names[0] = title;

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
                    PieceManager->SetTheme(NoTheme, mNewMapIndex);
                    PieceManager->ChangePiece(0);
                    mCursor->SetPiece(PieceManager->GetPieceIndex());
                    mCursor->Move(0, 0, 0);
                    Gen->NewThemeOrMap(NoTheme, mNewMapIndex, true);
                    PieceManager->SetMaxAvailableMemory();
                    Gen->CreatePSX(&mRegion, true);
                    pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
                    printf("got here\n");
                    mCursor->Move(GridSizeMap[mNewMapIndex].X >> 1, 0, GridSizeMap[mNewMapIndex].Z >> 1);
                    MenuState = NOTHING;
                    break;
                case MAIN: MenuState = DONE; break;
                }
            }
        }
        break;
    }

    if (Wrapper) Wrapper->HandleInput();
}

/**
 * Return how much memory the park can still use, without what the game needs
 * besides and, except in the outdoor theme, what the size of the park needs.
 */
Sint32 LevelEditor::GetAvailableMemory()
{
    enum { ReservedMemory = 102600 };
    Sint32 padding;
    if (GenerateThemeNumber != THEME_OUTDOOR)
        padding = MemoryPadding[GridSizeIndex];
    else
        padding = 0;
    Sint32 freeBytes = Mem_GetFree(BIGHEAP) - ReservedMemory;
    Sint32 available = freeBytes - padding;
    if (available < 0) available = 0;
    return available;
}

/**
 * Does nothing, and nothing calls it. Its name is a best guess: the finished game has
 * a function of this name next to GetAvailableMemory, which checks that the park still
 * has room.
 */
void LevelEditor::CheckResources()
{
}

/**
 * Count the pieces and the sets, and lay out the windows for them and the four
 * button prompts.
 */
SelectManager::SelectManager()
{
    Sint32 i = 0;
    while (PieceMap[i].map[0] != DEAD_PIECE)
    {
        i++;
    }
    NumPieces = i;

    i = 0;
    while (CategoryMap[i].firstPiece != DEAD_PIECE)
    {
        i++;
    }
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
    Category = -1;
    Piece = NoSelectedPiece;
    UnpackCount = 0;
    SetCategory(0);

    PromptItem[PROMPT_VIEW] = new PromptScreenElement("s2EDsqua.bmp", "view ", &PromptFont, 60, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_PIECE] = new PromptScreenElement("s2EDcirc.bmp", "piece ", &PromptFont, 144, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_PLACE] = new PromptScreenElement("s2EDcros.bmp", "place ", &PromptFont, 264, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_ERASE] = new PromptScreenElement("s2EDtria.bmp", "erase ", &PromptFont, 358, PromptY + 1, StartAtHome, HiddenPromptY);

    SetMenuState(true);
    mBarCurrentX = BAR_HIDDEN_LEFT;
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
 * Draw the selected set and piece, the prompts, and the bar that shows how much
 * of the memory the park takes.
 *
 * The bar is green, and becomes yellow and then red as the memory runs out.
 */
void SelectManager::Draw()
{
    LeftButton->draw(LeftX, WindowTop + WindowMidpoint, 0);
    TheFont.draw(CatStringX[0], WindowTop + CatStringY[0], CatString[0], 0);
    TheFont.draw(CatStringX[1], WindowTop + CatStringY[1], CatString[1], 0);

    RightButton->draw(RightX, WindowTop + WindowMidpoint, 0);
    TheFont.draw(PieceStringX[0], WindowTop + PieceStringY[0], PieceString[0], 0);
    TheFont.draw(PieceStringX[1], WindowTop + PieceStringY[1], PieceString[1], 0);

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
    Sint32 red;
    Sint32 green;
    if (freeMemory >= YellowMemory)
    {
        red = 0;
        green = 255;
    }
    else if (freeMemory >= RedMemory)
    {
        red = 192;
        green = 192;
    }
    else
    {
        red = 255;
        green = 0;
    }

    TheFont.JustX = JUST_RIGHT;
    TheFont.JustY = JUST_BOTTOM;
    TheFont.draw(mBarCurrentX + BAR_WIDTH, BAR_TOP - 1, "100%", 0);
    TheFont.JustY = JUST_TOP;
    TheFont.draw(mBarCurrentX + BAR_WIDTH, BAR_TOP + BAR_HEIGHT + 1, "0%", 0);
    TheFont.JustX = JUST_LEFT;

    Sint32 height = (mMaxAvailableMemory - freeMemory) * BAR_HEIGHT / mMaxAvailableMemory;
    // Show the last bit of room, so that only a full park has a full bar.
    if (height == BAR_HEIGHT - 2 || height == BAR_HEIGHT - 1) height = BAR_HEIGHT - 3;
    Sint32 top = BAR_TOP + BAR_HEIGHT - height;
    DrawColoredBox2(mBarCurrentX, BAR_TOP, BAR_WIDTH, BAR_HEIGHT - height, 0, 0, 0);
    DrawColoredBox2(mBarCurrentX, top, BAR_WIDTH, height, red, green, 0);
}

/** Slide the windows, the bar and the prompts toward their places. */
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

    if (UnpackCount != 0) UnpackCount--;
    for (Sint32 i = 0; i < PromptCount; i++)
        PromptItem[i]->update();
}

/**
 * Select a piece of the present set and write its number and name.  Does nothing
 * in the frame after a piece was selected.
 *
 * @param piece Entry of the table of pieces.  When the park is too narrow for
 *              it, the first piece of the set is taken instead.
 */
void SelectManager::SetPiece(Sint32 piece)
{
    if (UnpackCount != 0) return;
    if (Piece != NoSelectedPiece)
    {
        PieceToUnpack = Piece;
        UnpackCount = 2;
    }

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
 * its number and name.  Does nothing in the frame after a piece was selected.
 *
 * @param category Category index to activate.
 */
void SelectManager::SetCategory(Sint32 category)
{
    if (UnpackCount != 0)
    {
        return;
    }

    Sint32 last_used_piece = NoSelectedPiece;
    for (Sint32 i = 0; i < NumPieces + 1; i++)
    {
        if (PieceMap[i].map[Theme] == CategoryMap[category].lastUsedPiece)
        {
            last_used_piece = i;
        }

        if (PieceMap[i].map[0] == CategoryMap[category].firstPiece)
        {
            FirstPieceInCategory = i;
        }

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
 * Send the window, the prompts and the bar to their places on the screen, or off it.
 *
 * @param turn_on  Whether to show them.
 */
void SelectManager::SetMenuState(bool turn_on)
{
    if (turn_on)
    {
        WindowTarget = 0;
        for (Sint32 i = 0; i < PromptCount; i++)
        {
            PromptItem[i]->mHomeY = PromptShownY;
        }
        mBarTargetX = BAR_LEFT;
    }
    else
    {
        WindowTarget = -WindowHeight;
        for (Sint32 i = 0; i < PromptCount; i++)
        {
            PromptItem[i]->mHomeY = PromptHiddenY;
        }
        mBarTargetX = BAR_HIDDEN_LEFT;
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
    enum { ParkMemory = 250000 };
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

/**
 * Put the cursor in the middle of the park, with no piece on it.
 *
 * @param ed  Level generator that holds the park.
 */
Cursor::Cursor(LevelGenerator &ed)
{
    Ed = &ed;
    Rot = 0;
    X = GridSizeX >> 1;
    Y = 0;
    Z = GridSizeZ >> 1;
    XRot = 0;
    ZRot = 0;
    WRot = 1;
    LRot = 1;
    Gradient = MoveFrames;
    NewLocation = true;
    Models[0].index = NoGridModel;
}

/** The cursor owns nothing. */
Cursor::~Cursor()
{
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
 * highest square under it.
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
 * It needs memory, and squares of one height without anything in the way, and
 * may not reach above the top slot.  A pool goes into the ground only, and has to
 * fit the pools on its four sides.
 *
 * @return Whether the piece was placed.
 */
bool Cursor::Stamp()
{
    Sint32 link1;
    EditorOutModel *mod;

    if (LevelEditor::GetAvailableMemory() == 0) return false;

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
 * Show only the models behind the piece, or only those in front of it. The models
 * are in the order in which they are drawn, so the last one that the camera sees
 * behind the piece ends the first group.
 *
 * @param draw_back True for the models behind the piece.
 */
void Cursor::PushbackPieces(bool draw_back)
{
    Sint32 count = Ed->SortListEnd;
    EditorOutModel **ppModels = Ed->SortList;
    Sint32 last_blocked = 0;
    for (Sint32 i = 0; i < count; i++)
    {
        EditorOutModel *model = ppModels[i];
        bool behind = true;
        if (CameraDirX < 0 && XRot + WRot <= model->XCell)
        {
            behind = false;
        }
        else if (CameraDirX > 0 && model->XCell + model->WCell <= XRot)
        {
            behind = false;
        }
        if (CameraDirZ < 0 && ZRot + LRot <= model->ZCell)
        {
            behind = false;
        }
        else if (CameraDirZ > 0 && model->ZCell + model->LCell <= ZRot)
        {
            behind = false;
        }
        if (YRot + RealH <= model->YCell)
        {
            behind = false;
        }

        if (behind)
        {
            last_blocked = i;
        }
    }

    for (Sint32 i = 0; i < count; i++)
    {
        EditorOutModel *model = ppModels[i];
        bool draw_it;
        if (i <= last_blocked)
        {
            draw_it = draw_back;
        }
        else
        {
            draw_it = !draw_back;
        }

        if (draw_it)
        {
            if ((model->TargetModel->Flags & MODELFLAGS_KEEPFLOORHIDDEN) == 0)
            {
                model->TargetModel->Flags &= ~MODELFLAGS_INVISIBLE;
            }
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
