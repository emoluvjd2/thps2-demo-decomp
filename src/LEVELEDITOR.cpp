// LEVELEDITOR.cpp -- The park editor: its main loop, menus, piece selection,
// camera and cursor.

#include "TYPES.h"
#include "globals.h"
#include "CBODY.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "MAIN.h"
#include "M3D.h"
#include "EDITORPIECES.h"
#include "PACK.h"
#include "PAD.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
#include "M3DFACE.h"
#include "MODELBOUNDS.h"
#include "SCREENTOOLS.h"
#include "PROMPTSCREENELEMENT.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "SMODEL.h"
#include <LIBETC.H>
#include <LIBGPU.H>

#include "CCAMERA.h"
#include "LEVELEDITOR.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "LEVELGENERATOR.h"
#include "IMAGE.h"
#include "MENU.h"
#include "SCAMERA.h"
#include <STDIO.H>
#include "DB.h"
#include "PDOUBLEBUFFER.h"
#include "SPOOL.h"
#include "PAL.h"
#include "RCOSSIN.h"
#include "FRONTEND2.h"

/** Theme of the park, from 0. */
Sint32 GenerateThemeNumber = 0;

/** Set when the player leaves the editor to skate in the park. */
bool GenerateLevel;

/** Points left to place pieces with. */
Sint32 PiecesRemaining;

/**
 * A new demo park starts with 48 points. Large pieces cost two points
 * to stamp and refund both on removal.
 */
enum {
    DemoPieceBudget = 48,
    DoubleCostMinFaces = 37
};

/** Frames between two steps of the cursor while a direction is held. */
enum { MAX_PAD_WAIT = 4 };

/** Numbers of the views of the editor. */
enum {
    /** Quarter turns that a piece or the view can have. */
    RotationCount = 4,
    /** Entries of the ordering table between the piece and the park behind or in front of it. */
    CursorDepth = 100,
    /** M3d_OTPushback for the models of the park. */
    ParkPushback = 1024,
    /** A camera closer than this in front of a wall is put on the wall. */
    CameraWallRange = 30,
    /** Pushback of a pool piece under the cursor: as a signed byte, 127 steps to the front. */
    PoolDrawOrder = 129,
    /** An angle shifted right by this is the number of its quarter of a turn. */
    QuarterTurnShift = 10
};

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
    Db_Init();
    FontManager::LoadFont("ingame1.fnt");
    if (!GenerateLevel) {
        LevelGenerator::Init();
        EditorPieces_SetTheme(GenerateThemeNumber);
        PiecesRemaining = DemoPieceBudget;
    }
    GenerateLevel = 0;

    PieceManager = new SelectManager;
    PieceManager->SetTheme(GenerateThemeNumber);

    Gen = new LevelGenerator(false);
    sprintf(theme_name, "SkEd%d", GenerateThemeNumber + 1);
    Gen->LoadModels(theme_name);
    Gen->CreatePSX(&mRegion, true);
    pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
    printf("mRegion is %d\n", mRegion);

    mCamera = new EditorCamera;

    mCursor = new Cursor(*Gen);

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

/**
 * Tear down the editor's camera, cursor, level generator and piece selector,
 * unload editor resources, and reset the viewport and pushback state.
 */
LevelEditor::~LevelEditor()
{
    delete mCamera;
    delete mCursor;
    LevelGenerator::UnloadOutPSX(true);
    delete Gen;
    delete PieceManager;

    FontManager::UnloadFont("ingame1.fnt");
    M3d_OTPushback = 0;
    M3d_OTPushback2 = 0;
    pCurrentViewport = (SViewport *)-1;
}

/**
 * Draw the level editor and its active menu, cursor, and scene.
 */
void LevelEditor::Draw()
{
    Db_DisplayDraw();
    Db_FlipClear();
    SCamera *C = MikeCamera;
    PieceManager->Draw();

    if (Wrapper != 0)
    {
        Wrapper->Menu->draw();
    }

    M3d_RenderSetup(C, &mViewPort, pDoubleBuffer->OrderingTable);

    ForceWireFrameColor = M3dWireGreen;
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

    M3d_RenderCleanup();
    ForceWireFrameColor = 0;
}

/**
 * Runs one frame of the editor.  The pause menu is updated first, and the
 * editor finishes once it reaches DONE.  After a park has been loaded the
 * park model data is rebuilt and the cursor repositioned.  With no menu open
 * the piece selector slides in, controller input is handled, and a theme
 * chosen from the menu is applied by loading that theme's models; otherwise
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
        Gen->CreatePSX(&mRegion, true);
        pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
        mCursor->Move(mCursor->X, mCursor->Y, mCursor->Z);
        mCursor->ResortGrid = true;
    }

    if (MenuState == NOTHING)
    {
        PieceManager->SetMenuState(true);
        HandleInput();

        if (NewTheme != NoTheme)
        {
            char theme_name[10];

            GenerateThemeNumber = NewTheme;
            NewTheme = NoTheme;
            LevelGenerator::SetMapTheme(GenerateThemeNumber);
            PieceManager->SetTheme(GenerateThemeNumber);
            sprintf(theme_name, "SkEd%d", GenerateThemeNumber + 1);
            LevelGenerator::UnloadOutPSX(true);
            Gen->LoadModels(theme_name);
            Gen->CreatePSX(&mRegion, true);
            mCursor->ResortGrid = true;
            pItemList = PSXFile_Items(PSXRegion[mRegion].pPSX);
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
        mCursor->ResortGrid = true;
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
        mCursor->ResortGrid = true;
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
        mCursor->ResortGrid = true;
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
    if ((Pad[0].Left.Pressed != 0 && mPadWait == 0) ||
        Pad[0].Left.Triggered != 0)
    {
        mPadWait = MAX_PAD_WAIT;
        press = DIRECTION_LEFT;
        if (Pad[0].Left.Triggered != 0)
        {
            Pad[0].Left.Triggered = 0;
        }
    }

    if ((Pad[0].Right.Pressed != 0 && mPadWait == 0) ||
        Pad[0].Right.Triggered != 0)
    {
        mPadWait = MAX_PAD_WAIT;
        press = DIRECTION_RIGHT;
        if (Pad[0].Right.Triggered != 0)
        {
            Pad[0].Right.Triggered = 0;
        }
    }

    if ((Pad[0].Up.Pressed != 0 && mPadWait == 0) ||
        Pad[0].Up.Triggered != 0)
    {
        mPadWait = MAX_PAD_WAIT;
        press = DIRECTION_UP;
        if (Pad[0].Up.Triggered != 0)
        {
            Pad[0].Up.Triggered = 0;
        }
    }

    if ((Pad[0].Down.Pressed != 0 && mPadWait == 0) ||
        Pad[0].Down.Triggered != 0)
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

/**
 * Clear the level editor's menu state.
 */
void LevelEditor::CreateMenu()
{
    MenuState = NOTHING;
    Wrapper = 0;
    DidLoad = false;
}

/**
 * Advance the level editor's pause, save/load, theme, and confirmation menus.
 * The demo makes Save, Load and the last two themes unselectable.
 * The load handler still accepts park0.prk through park9.prk. Confirming
 * a save returns to the editor without writing the file.
 */
void LevelEditor::UpdateMenu()
{
    // The wrapper returns command IDs, independent of their displayed order
    // and of the editor's EnumMenuState values.
    enum { SELECT_QUIT, SELECT_SAVE, SELECT_CONTINUE, SELECT_LOAD, SELECT_PLAY, SELECT_THEME };
    enum { Prompt = -1, Yes, No };
    enum { ParkSlots = 10 };
    switch (MenuState)
    {
    case NOTHING:
        if (Pad[0].Start.Triggered != 0)
        {
            Pad[0].Start.Triggered = 0;
            LastMenuState = NOTHING;
            MenuState = MAIN;
        }
        break;

    case MAIN:
        if (Wrapper == 0)
        {
            char *names[6] = {
                "CONTINUE", "PLAY", "SET THEME", "SAVE", "LOAD", "QUIT"
            };
            Sint32 ids[6] = {
                SELECT_CONTINUE, SELECT_PLAY, SELECT_THEME, SELECT_SAVE, SELECT_LOAD, SELECT_QUIT
            };

            Wrapper = new TextMenuWrapper(
                names, ids, 6,
                "ingame1.fnt", false);
            Wrapper->ItemList[3]->Selectable = 0;
            Wrapper->ItemList[4]->Selectable = 0;
        }
        else if (Wrapper->TestComplete() != 0)
        {
            LastMenuState = MAIN;
            switch (Wrapper->GetHighlightedId())
            {
            case SELECT_QUIT:
                MenuState = VERIFY_CHOICE;
                break;
            case SELECT_SAVE:
                MenuState = SAVE;
                break;
            case SELECT_LOAD:
                MenuState = LOAD;
                break;
            case SELECT_CONTINUE:
            default:
                MenuState = NOTHING;
                break;
            case SELECT_PLAY:
                MenuState = DONE;
                GenerateLevel = true;
                break;
            case SELECT_THEME:
                MenuState = SET_THEME;
                break;
            }
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case SAVE:
        if (Wrapper == 0)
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

            Wrapper = new TextMenuWrapper(
                name_ptrs, ids, ParkSlots,
                "ingame1.fnt", true);
        }
        else if (Wrapper->TestComplete() != 0)
        {
            LastMenuState = SAVE;
            Sint32 id = Wrapper->GetHighlightedId();
            if (id >= 0 && id < ParkSlots)
            {
                sprintf(SaveName, "park%d.prk", id);
                MenuState = VERIFY_CHOICE;
            }
            else
            {
                MenuState = MAIN;
            }
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case LOAD:
        if (Wrapper == 0)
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

            Wrapper = new TextMenuWrapper(
                name_ptrs, ids, ParkSlots,
                "ingame1.fnt", true);
        }
        else if (Wrapper->TestComplete() != 0)
        {
            LastMenuState = LOAD;
            Sint32 id = Wrapper->GetHighlightedId();
            if (id >= 0 && id < ParkSlots)
            {
                char load_name[14];
                sprintf(load_name, "park%d.prk", id);
                LevelGenerator::LoadMap(load_name);
                MenuState = NOTHING;
                DidLoad = true;
            }
            else
            {
                MenuState = MAIN;
            }
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case DONE:
        break;

    case SET_THEME:
        if (Wrapper == 0)
        {
            char *names[EditorThemeMapCount] = {
                "THEME ONE", "THEME TWO", "THEME THREE", "THEME FOUR"
            };
            Sint32 ids[EditorThemeMapCount] = {0, 1, 2, 3};

            Wrapper = new TextMenuWrapper(
                names, ids, EditorThemeMapCount,
                "ingame1.fnt", false);
            Wrapper->ItemList[2]->Selectable = 0;
            Wrapper->ItemList[3]->Selectable = 0;
        }
        else if (Wrapper->TestComplete() != 0)
        {
            LastMenuState = SET_THEME;
            NewTheme = Wrapper->GetHighlightedId();
            MenuState = NOTHING;
            delete Wrapper;
            Wrapper = 0;
        }
        break;

    case VERIFY_CHOICE:
        if (Wrapper == 0)
        {
            char *names[3] = {"", "YES", "NO"};
            Sint32 ids[3] = {Prompt, Yes, No};
            char title[30];

            if (LastMenuState == SAVE)
            {
                sprintf(title, "save over this file?");
            }
            else
            {
                sprintf(title, "are you sure?");
            }
            names[0] = title;

            Wrapper = new TextMenuWrapper(
                names, ids, 3,
                "ingame1.fnt", false);
            Wrapper->Menu->setHighlighted(No);

            Wrapper->Menu->activate();
        }
        else if (Wrapper->TestComplete() != 0)
        {
            Sint32 id = Wrapper->GetHighlightedId();
            if (id == No || id == Prompt)
            {
                MenuState = NOTHING;
            }
            else
            {
                switch (LastMenuState)
                {
                case SAVE:
                    MenuState = NOTHING;
                    break;
                case MAIN:
                    MenuState = DONE;
                    break;
                }
            }
            delete Wrapper;
            Wrapper = 0;
        }
        break;
    }

    if (Wrapper != 0)
    {
        Wrapper->HandleInput();
    }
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

    PromptItem[PROMPT_VIEW] = new PromptScreenElement(
        "s2EDsqua.bmp", "view ", &PromptFont, 60, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_PIECE] = new PromptScreenElement(
        "s2EDcirc.bmp", "piece ", &PromptFont, 144, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_PLACE] = new PromptScreenElement(
        "s2EDcros.bmp", "place ", &PromptFont, 264, PromptY + 1, StartAtHome, HiddenPromptY);
    PromptItem[PROMPT_ERASE] = new PromptScreenElement(
        "s2EDtria.bmp", "erase ", &PromptFont, 358, PromptY + 1, StartAtHome, HiddenPromptY);

    SetMenuState(true);
    OldPiecesRemaining = -1;
    Blink = 1;
}

/**
 * Throw away the font, the pictures of the shoulder buttons and the prompts.
 */
SelectManager::~SelectManager()
{
    FontManager::UnloadFont("s2park1.fnt");

    delete LeftButton;
    delete RightButton;
    for (Sint32 i = 0; i < NUM_PROMPTS; ++i)
    {
        delete PromptItem[i];
    }
}

/**
 * Draw the selected set and piece between the pictures of the shoulder buttons,
 * the points that are left, the prompts, and a blinking note about a piece that
 * the demo does not have.
 */
void SelectManager::Draw()
{
    LeftButton->draw(LeftX, WindowTop + WindowMidpoint, 0);

    TheFont.draw(CatStringX[0], WindowTop + CatStringY[0], CatString[0], 0);
    TheFont.draw(CatStringX[1], WindowTop + CatStringY[1], CatString[1], 0);

    RightButton->draw(RightX, WindowTop + WindowMidpoint, 0);

    TheFont.draw(PieceStringX[0], WindowTop + PieceStringY[0], PieceString[0], 0);
    TheFont.draw(PieceStringX[1], WindowTop + PieceStringY[1], PieceString[1], 0);
    TheFont.draw(PieceStringX[2], WindowTop + PieceStringY[2], PieceString[2], 0);

    if (Blink > BlinkHidden && NotInDemo)
    {
        TheFont.draw(PieceStringX[3], WindowTop + PieceStringY[3], PieceString[3], 0);
    }

    Blink--;
    if (Blink == 0)
    {
        Blink = BlinkPeriod;
    }

    // A mistake: this gray box behind the labels is never added to the list of
    // what is drawn.
    POLY_F4 *Poly = (POLY_F4 *)pPoly;
    pPoly += sizeof(*Poly) / sizeof(*pPoly);
    setPolyF4(Poly);
    setRGB0(Poly, 60, 60, 60);
    setXY4(Poly,
           0, WindowTop,
           SCREENWIDTH, WindowTop,
           0, WindowTop + WindowHeight,
           SCREENWIDTH, WindowTop + WindowHeight);
    setSemiTrans(Poly, 1);

    Sint32 tpage = GetTPage(Texture16Bit, TransSubtract, 0, 0);
    DR_MODE *dr = (DR_MODE *)pPoly;
    pPoly += sizeof(*dr) / sizeof(*pPoly);
    SetDrawMode(dr, 0, 1, tpage, 0);
    addPrim(pDoubleBuffer->PanelOT, dr);

    for (Sint32 i = 0; i < NUM_PROMPTS; i++)
    {
        PromptItem[i]->draw(0, 0);
    }
}

/**
 * Slide the window and the prompts toward their places, and hide the blinking
 * note while the window moves.  When PiecesRemaining changes, write the line with
 * the points that are left anew, below the name of the piece.
 */
void SelectManager::Update()
{
    Sint32 diffY = WindowTarget - WindowTop;
    if (diffY >= -1 && diffY <= 1)
    {
        WindowTop = WindowTarget;
    }
    Sint32 change = diffY >> 2;
    if (change == 0)
    {
        change = diffY >> 1;
    }
    WindowTop += change;

    if (UnpackCount != 0)
    {
        UnpackCount--;
    }

    for (Sint32 i = 0; i < NUM_PROMPTS; i++)
    {
        PromptItem[i]->update();
    }

    if (diffY != 0)
    {
        Blink = 1;
    }

    if (PiecesRemaining != OldPiecesRemaining)
    {
        OldPiecesRemaining = PiecesRemaining;
        sprintf(PieceString[2], "demo pieces left: %d", PiecesRemaining);
        PieceStringX[2] = RightX - TheFont.width(PieceString[2]) - 6;
        PieceStringY[2] = WindowMidpoint + TheFont.height(PieceString[1]) + 3;
    }
}

/**
 * Select a piece and write its number and name.  Does nothing in the frame after
 * another piece was selected.
 *
 * @param piece  Index of the piece to select.
 */
void SelectManager::SetPiece(Sint32 piece)
{
    if (UnpackCount != 0)
    {
        return;
    }

    if (Piece != NoSelectedPiece)
    {
        PieceToUnpack = Piece;
        UnpackCount = 2;
    }

    Piece = piece;
    CategoryMap[Category].lastUsedPiece = PieceMap[piece].map[Theme];

    sprintf(PieceString[0], "Piece %d of %d:",
            Piece - FirstPieceInCategory + 1, NumPiecesInCategory);
    sprintf(PieceString[1], "%s", PieceMap[Piece].name);

    PieceStringX[0] = RightX - TheFont.width(PieceString[0]) - 6;
    PieceStringX[1] = RightX - TheFont.width(PieceString[1]) - 6;
    PieceStringY[0] = WindowMidpoint - TheFont.height(PieceString[0]) - 1;
    PieceStringY[1] = WindowMidpoint + 1;

    if ((PieceMap[Piece].flags & PIECEFLAG_NOTINDEMO) != 0)
    {
        NotInDemo = true;
    }
    else
    {
        NotInDemo = false;
    }

    sprintf(PieceString[3], "not available in demo");
    PieceStringX[3] = 256 - (TheFont.width(PieceString[3]) >> 1);
    PieceStringY[3] = 120 - (TheFont.height(PieceString[3]) >> 1);
}

/**
 * Step through the pieces of the set, around its ends.
 *
 * @param dir  Signed step added to the current piece.
 */
void SelectManager::ChangePiece(Sint32 dir)
{
    Sint32 piece = Piece + dir;
    Sint32 diff = piece - FirstPieceInCategory;
    if (diff < 0)
    {
        piece = FirstPieceInCategory + NumPiecesInCategory - 1;
    }
    if (diff >= NumPiecesInCategory)
    {
        piece = FirstPieceInCategory;
    }
    SetPiece(piece);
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
        if (PieceMap[i].map[Theme] ==
            CategoryMap[category].lastUsedPiece)
        {
            last_used_piece = i;
        }

        if (PieceMap[i].map[0] ==
            CategoryMap[category].firstPiece)
        {
            FirstPieceInCategory = i;
        }

        if (PieceMap[i].map[0] ==
            CategoryMap[category + 1].firstPiece)
        {
            NumPiecesInCategory = i - FirstPieceInCategory;
            break;
        }
    }

    Category = category;
    SetPiece(last_used_piece);

    sprintf(CatString[0], "Set %d of %d:", Category + 1, NumCategories);
    sprintf(CatString[1], "%s",
            CategoryMap[Category].name);

    CatStringX[0] = LeftX + 6;
    CatStringX[1] = LeftX + 6;
    CatStringY[0] = WindowMidpoint - TheFont.height(CatString[0]) - 1;
    CatStringY[1] = WindowMidpoint + 1;
}

/**
 * Step through the sets of pieces, around the ends.
 *
 * @param dir  Signed step added to the current category.
 */
void SelectManager::ChangeCategory(Sint32 dir)
{
    Sint32 cat = Category + dir;
    if (cat < 0)
    {
        cat = NumCategories - 1;
    }
    if (cat >= NumCategories)
    {
        cat = 0;
    }
    SetCategory(cat);
}

/**
 * Send the window and the prompts to their places on the screen, or above and
 * below it.  The note about a piece that the demo does not have goes along at once.
 *
 * @param turn_on  Whether to show them.
 */
void SelectManager::SetMenuState(bool turn_on)
{
    if (turn_on)
    {
        WindowTarget = 0;
        for (Sint32 i = 0; i < NUM_PROMPTS; i++)
        {
            PromptItem[i]->mHomeY = PromptShownY;
        }
    }
    else
    {
        WindowTarget = -WindowHeight;
        for (Sint32 i = 0; i < NUM_PROMPTS; i++)
        {
            PromptItem[i]->mHomeY = PromptHiddenY;
        }
    }

    if (turn_on)
    {
        PieceStringY[3] = 120 - (TheFont.height(PieceString[3]) >> 1);
    }
    else
    {
        PieceStringY[3] = -120;
    }
}

/** Return the number that the selected piece has in the present theme. */
Sint32 SelectManager::GetPieceIndex()
{
    return PieceMap[Piece].map[Theme];
}

/**
 * Tell the selection the theme of the park.
 *
 * @param theme  The theme, from 0.
 */
void SelectManager::SetTheme(Sint32 theme)
{
    Theme = theme;
}

/** Angles and distances of the editor's cameras. */
enum {
    DefaultHeading = 3 * QuarterTurn,
    IsometricAngle = 340,
    CameraRadius = 2000,
    OverheadHeight = 2000 * ONE,
    SideViewHeight = 1732 * ONE,
    HighViewHeight = 4000 * ONE,
    WallSnapPosition = 4082 * ONE
};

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

/**
 * Destroys the editor camera together with its tripod body, CCamera, and
 * target body.
 */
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
    Target->mPos.vx = x;
    Target->mPos.vy = y;
    Target->mPos.vz = z;
}

/**
 * Change to the next of the four views.
 */
void EditorCamera::SwitchType()
{
    Sint32 type = Type + 1;
    if (type > HIGH_ABOVE)
    {
        type = ABOVE;
    }
    Type = (ViewType)type;
}

/**
 * Begin a quarter turn in eight equal steps, unless the camera still turns.  The
 * views from above always look the same way: there the turn waits until the view
 * is changed.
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
    Sint32 wall = (GridSize * LevelGenerator::GridCellWidth) >> 1;
    Sint32 diffx = wall - (Tripod.vx >> FRACBITS);
    if (diffx >= 0 && diffx < CameraWallRange)
    {
        Tripod.vx = WallSnapPosition;
    }
    diffx = wall + (Tripod.vx >> FRACBITS);
    if (diffx >= 0 && diffx < CameraWallRange)
    {
        Tripod.vx = -WallSnapPosition;
    }

    Sint32 diffz = wall - (Tripod.vz >> FRACBITS);
    if (diffz >= 0 && diffz < CameraWallRange)
    {
        Tripod.vz = WallSnapPosition;
    }
    diffz = wall + (Tripod.vz >> FRACBITS);
    if (diffz >= 0 && diffz < CameraWallRange)
    {
        Tripod.vz = -WallSnapPosition;
    }

    Camera->SetTripodPosition(Tripod);
    Camera->SetFocus(Target);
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
 * Construct a cursor bound to the supplied level generator.
 *
 * @param ed Level generator whose model tables the cursor edits.
 */
Cursor::Cursor(LevelGenerator &ed)
{
    Ed = &ed;
    Rot = 0;
    X = GridSize >> 1;
    Y = 0;
    Z = GridSize >> 1;
    XRot = 0;
    ZRot = 0;
    WRot = 1;
    LRot = 1;
    ResortGrid = true;
    Gradient = MoveFrames;
    NewLocation = true;
    Models[0].index = NoGridModel;
    SetPiece(0);
}

/** The cursor owns nothing. */
Cursor::~Cursor()
{
}

/**
 * Makes a piece the cursor's current piece.  A piece flagged as unavailable
 * in the demo is replaced by the not-in-demo piece.  The wireframe is cleared
 * from pieces under the old footprint, the four cursor models are reset, and
 * the piece goes into the first; a piece with PIECEFLAG_RISERPIECE also gets the floor
 * piece of matching size (1x1, 1x2 or 2x2) stacked on top of it.  The
 * footprint becomes the models' bounding box, turned for the current
 * rotation, and the cursor snaps to its grid position.
 *
 * @param piece  Source model index of the piece to place.
 * @return Always true.
 */
bool Cursor::SetPiece(Sint32 piece)
{
    if ((Ed->SourceModelTab[piece].flags & PIECEFLAG_NOTINDEMO) != 0)
    {
        piece = NotInDemoPiece;
    }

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

    if ((Ed->SourceModelTab[piece].flags & PIECEFLAG_RISERPIECE) != 0)
    {
        if (Models[0].W == 1 && Models[0].L == 1)
        {
            Models[1].index = Floor1X1Piece[EditorFloorPieceCount - 1];
        }
        else if (Models[0].W == 2)
        {
            if (Models[0].L == 1)
            {
                Models[1].index = Floor1X2Piece[EditorFloorPieceCount - 1];
            }
            else if (Models[0].L == 2)
            {
                Models[1].index = Floor2X2Piece[EditorFloorPieceCount - 1];
            }
        }

        Models[1].W = Ed->SourceModelTab[Models[1].index].w;
        Models[1].H = Ed->SourceModelTab[Models[1].index].h;
        Models[1].L = Ed->SourceModelTab[Models[1].index].l;
        Models[1].Y = Models[0].H;
    }

    Item *pSourceItem = PSXFile_Items(PSXRegion[Ed->SourceRegion].pPSX);
    Sint32 min_x = 0;
    Sint32 max_x = -1;
    Sint32 min_y = 0;
    Sint32 max_y = -1;
    Sint32 min_z = 0;
    Sint32 max_z = -1;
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

            if (Models[i].X < min_x)
            {
                min_x = Models[i].X;
            }
            if (max_x < Models[i].X + Models[i].W)
            {
                max_x = Models[i].X + Models[i].W;
            }
            if (Models[i].Y < min_y)
            {
                min_y = Models[i].Y;
            }
            if (max_y < Models[i].Y + Models[i].H)
            {
                max_y = Models[i].Y + Models[i].H;
            }
            if (Models[i].Z < min_z)
            {
                min_z = Models[i].Z;
            }
            if (max_z < Models[i].Z + Models[i].L)
            {
                max_z = Models[i].Z + Models[i].L;
            }
        }
    }

    W = max_x - min_x;
    H = max_y - min_y;
    L = max_z - min_z;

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
    case DIRECTION_RIGHT:
        X += inc;
        break;
    case DIRECTION_UP:
        Z -= inc;
        break;
    case DIRECTION_LEFT:
        X -= inc;
        break;
    case DIRECTION_DOWN:
        Z += inc;
        break;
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
    // Nothing uses these two.
    static Sint32 last_x = XRot;
    static Sint32 last_z = ZRot;

    Sint32 rot_adjust = 0;

    if ((WRot & 1) != (LRot & 1))
    {
        rot_adjust = Rot;
    }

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
    while (XRot + WRot > GridSize)
    {
        XRot--;
        X--;
    }
    while (ZRot < 0)
    {
        ZRot++;
        Z++;
    }
    while (ZRot + LRot > GridSize)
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
    TargetScreenX = ((-GridSize >> 1) + XRot) * LevelGenerator::GridCellWidth + ((WRot * LevelGenerator::GridCellWidth) >> 1);
    TargetScreenZ = ((GridSize >> 1) - ZRot) * LevelGenerator::GridCellWidth - ((LRot * LevelGenerator::GridCellWidth) >> 1);
    TargetScreenX <<= FRACBITS;
    TargetScreenZ <<= FRACBITS;

    StartCameraX = CameraX;
    StartCameraZ = CameraZ;

    TargetCameraX = (((-GridSize >> 1) + X) * LevelGenerator::GridCellWidth) << FRACBITS;
    TargetCameraZ = (((GridSize >> 1) - Z) * LevelGenerator::GridCellWidth) << FRACBITS;

    ScreenY = (-H * LevelGenerator::GridCellHeight) >> 1;
    ScreenY <<= FRACBITS;

    Sint32 lowest_slot = 0;
    for (Sint32 j = 0; j < LRot; j++)
    {
        for (Sint32 i = 0; i < WRot; i++)
        {
            Sint32 temp =
                LevelGenerator::GridTab[ZRot + j][XRot + i].numUsedSlots - 1;
            if (lowest_slot < temp)
            {
                lowest_slot = temp;
            }
        }
    }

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
                Models[i].ZRot =
                    ZRot + LRot - Models[i].X - Models[i].W;
                Models[i].WRot = Models[i].L;
                Models[i].LRot = Models[i].W;
                break;

            case 2:
                Models[i].XRot =
                    XRot + WRot - Models[i].X - Models[i].W;
                Models[i].ZRot =
                    ZRot + LRot - Models[i].Z - Models[i].L;
                Models[i].WRot = Models[i].W;
                Models[i].LRot = Models[i].L;
                break;

            case 3:
                Models[i].XRot =
                    XRot + WRot - Models[i].Z - Models[i].L;
                Models[i].ZRot = ZRot + Models[i].X;
                Models[i].WRot = Models[i].L;
                Models[i].LRot = Models[i].W;
                break;
            }

            Models[i].YRot = Models[i].Y;
            Models[i].HRot = Models[i].H;
            Models[i].ScreenY =
                (-lowest_slot - Models[i].YRot) *
                LevelGenerator::GridCellHeight * ONE;
            Models[i].item.Model = Models[i].index;

            if (last_model >= 0)
            {
                Models[last_model].item.NextItem = &Models[i].item;
            }
            last_model = i;
        }
    }

    NewLocation = false;
}

/**
 * Move the piece and the camera's target a quarter of the way in each of the
 * four frames after a step or a turn, and keep the models that the piece would
 * run into as wireframes.
 */
void Cursor::Update()
{
    Angle = (StartAngle + (((TargetAngle - StartAngle) * Gradient) >> 2)) &
            AngleMask;
    ScreenX = StartScreenX +
              (((TargetScreenX - StartScreenX) * Gradient) >> 2);
    ScreenZ = StartScreenZ +
              (((TargetScreenZ - StartScreenZ) * Gradient) >> 2);
    CameraX = StartCameraX +
              (((TargetCameraX - StartCameraX) * Gradient) >> 2);
    CameraZ = StartCameraZ +
              (((TargetCameraZ - StartCameraZ) * Gradient) >> 2);

    if (NewLocation)
    {
        WireframeCollidingPieces(true);
        NewLocation = false;
    }

    if (Gradient < MoveFrames)
    {
        WireframeCollidingPieces(true);
        Gradient++;
        if (Gradient == MoveFrames)
        {
            NewLocation = true;
        }
    }

    for (Sint32 i = 0; i < MODELS_PER_PIECE; i++)
    {
        if (Models[i].index != NoGridModel)
        {
            Models[i].ScreenX =
                ScreenX +
                (Models[i].X * Cosine(Angle) -
                 Models[i].Z * Sine(Angle)) *
                    LevelGenerator::GridCellWidth;
            Models[i].ScreenZ =
                ScreenZ +
                (Models[i].X * Sine(Angle) +
                 Models[i].Z * Cosine(Angle)) *
                    LevelGenerator::GridCellWidth;

            Models[i].item.Position.vx = Models[i].ScreenX;
            Models[i].item.Position.vy = Models[i].ScreenY;
            Models[i].item.Position.vz = Models[i].ScreenZ;
            Models[i].item.Angles.vy = FullTurn - Angle;
        }
    }
}

/**
 * Draw the piece, a pool see-through.
 */
void Cursor::Draw()
{
    bool is_pool_piece = (Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_POOLPIECE) != 0;
    if (is_pool_piece)
        Ed->SourceModelTab[Models[0].index].SetTransparency(true);
    M3d_Render(&Models[0]);
    if (is_pool_piece)
        Ed->SourceModelTab[Models[0].index].SetTransparency(false);
}

/**
 * Place the piece into the park.
 * Placement fails when too few demo pieces remain (a piece with more than
 * 36 faces costs two), the piece is the not-in-demo piece, the stack would
 * rise above slot 4, the footprint cells are not all at the same height or
 * already hold a model in that slot, a pool piece would sit above ground
 * level, or the piece's pool edges do not join those of the neighboring
 * pieces.  On success the model is added, the squares under a piece that raises
 * the floor get higher, and the cost is taken from the points that are left.
 *
 * @return Whether the piece was placed.
 */
bool Cursor::Stamp()
{

    Sint32 num_faces = Ed->SourceModelTab[Models[0].index].mModel->NumFaces;
    Sint32 cost = 1;
    if (num_faces >= DoubleCostMinFaces)
    {
        cost = 2;
    }

    if (PiecesRemaining < cost)
    {
        return false;
    }

    if (Models[0].index == NotInDemoPiece)
    {
        return false;
    }

    Sint32 slot = LevelGenerator::GridTab[ZRot][XRot].numUsedSlots - 1;
    Sint32 top_slot;
    if ((Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_RISERPIECE) != 0)
    {
        top_slot = slot + Models[0].H;
    }
    else
    {
        top_slot = slot;
    }

    if (top_slot >= NUM_CELL_SLOTS)
    {
        return false;
    }

    for (Sint32 z = ZRot; z < ZRot + LRot; z++)
    {
        for (Sint32 x = XRot; x < XRot + WRot; x++)
        {
            if (LevelGenerator::GridTab[z][x].numUsedSlots - 1 != slot)
            {
                return false;
            }
            if (Ed->OutModelMap[z][x].modelInSlot[slot] != 0)
            {
                return false;
            }
        }
    }

    Sint32 this_slot = Models[0].YRot + slot;
    Sint32 link1;
    EditorOutModel *mod;
    if ((Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_POOLPIECE) != 0 &&
        this_slot > 0)
    {
        return false;
    }

    if (XRot > 0)
    {
        mod = Ed->OutModelMap[ZRot][XRot - 1].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_LEFT, Rot);
            if (ComparePoolLinks(
                    link1,
                    GetPoolLink(
                        mod->SourceModel->mIndex, POOL_SIDE_RIGHT, mod->Rot)) == 0)
            {
                return false;
            }
        }
    }

    if (XRot + WRot < GridSize)
    {
        mod = Ed->OutModelMap[ZRot][XRot + WRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_RIGHT, Rot);
            if (!ComparePoolLinks(link1, GetPoolLink(mod->SourceModel->mIndex, POOL_SIDE_LEFT, mod->Rot)))
                return false;
        }
    }

    if (ZRot > 0)
    {
        mod = Ed->OutModelMap[ZRot - 1][XRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_UP, Rot);
            if (ComparePoolLinks(
                    link1,
                    GetPoolLink(
                        mod->SourceModel->mIndex, POOL_SIDE_DOWN, mod->Rot)) == 0)
            {
                return false;
            }
        }
    }

    if (ZRot + LRot < GridSize)
    {
        mod = Ed->OutModelMap[ZRot + LRot][XRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, POOL_SIDE_DOWN, Rot);
            if (!ComparePoolLinks(link1, GetPoolLink(mod->SourceModel->mIndex, POOL_SIDE_UP, mod->Rot)))
                return false;
        }
    }

    Ed->AddModel(XRot, ZRot, this_slot, Rot, Models[0].index);

    // Never true: the piece stands in the last slot that is in use.
    if (LevelGenerator::GridTab[ZRot][XRot].numUsedSlots <= this_slot)
    {
        LevelGenerator::GridTab[ZRot][XRot].numUsedSlots =
            Models[0].H + this_slot;
    }

    if ((Ed->SourceModelTab[Models[0].index].flags & PIECEFLAG_RISERPIECE) != 0)
    {
        for (Sint32 z = ZRot; z < ZRot + LRot; z++)
        {
            for (Sint32 x = XRot; x < XRot + WRot; x++)
            {
                LevelGenerator::GridTab[z][x].numUsedSlots =
                    Models[0].H + this_slot + 1;
                for (Sint32 s = 1; s < Models[0].H + 1; s++)
                {
                    LevelGenerator::GridTab[z][x].modelIndex[this_slot + s] = NoGridModel;
                }
            }
        }
    }

    PiecesRemaining -= cost;
    return true;
}

/**
 * Remove the highest pieces under the cursor and give back what they cost.
 *
 * @return Whether at least one model was removed.
 */
bool Cursor::Remove()
{
    Sint32 lowest_removal_slot = 0;
    bool successful_remove = false;

    for (Sint32 cursor_z = ZRot; cursor_z < ZRot + LRot; cursor_z++)
    {
        for (Sint32 cursor_x = XRot; cursor_x < XRot + WRot; cursor_x++)
        {
            EditorInModel *in_model;
            bool result = Ed->RemoveModelFromMap(
                cursor_x, cursor_z, &lowest_removal_slot,
                &in_model);
            if (result)
            {
                successful_remove = true;
            }

            // A mistake: in_model has only been set when a piece was removed.
            Sint32 source_index = in_model->mIndex;
            Sint32 num_faces = Ed->SourceModelTab[source_index].mModel->NumFaces;
            Sint32 cost = 1;
            if (num_faces >= DoubleCostMinFaces)
            {
                cost = 2;
            }
            if (result)
            {
                PiecesRemaining += cost;
            }
        }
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
    Sint32 zbottom = (ZRot + LRot > GridSize) ? GridSize : ZRot + LRot;
    Sint32 xleft = XRot < 0 ? 0 : XRot;
    Sint32 xright = (XRot + WRot > GridSize) ? GridSize : XRot + WRot;

    Sint32 highest_slot = 0;
    for (Sint32 z = ztop; z < zbottom; z++)
    {
        for (Sint32 x = xleft; x < xright; x++)
        {
            if (highest_slot < LevelGenerator::GridTab[z][x].numUsedSlots - 1)
            {
                highest_slot = LevelGenerator::GridTab[z][x].numUsedSlots - 1;
            }
        }
    }

    for (Sint32 slot = 0; slot < highest_slot + 1; slot++)
    {
        for (Sint32 z = ztop; z < zbottom; z++)
        {
            for (Sint32 x = xleft; x < xright; x++)
            {
                EditorOutModel *das_model =
                    Ed->OutModelMap[z][x].modelInSlot[slot];

                if (das_model != 0 &&
                    (das_model->SourceModel->flags & PIECEFLAG_RISERPIECE) == 0)
                {
                    Ed->UnhideFaces(das_model, wireframe_on);

                    if (wireframe_on)
                    {
                        das_model->TargetModel->Flags |= MODELFLAGS_WIREFRAME;
                    }
                    else
                    {
                        das_model->TargetModel->Flags &=
                            ~(MODELFLAGS_WIREFRAME | MODELFLAGS_INVISIBLE);
                    }

                    Ed->UnhideFloor(das_model, wireframe_on);
                }
            }
        }
    }
}

/**
 * Chooses which placed models each of LevelEditor::Draw's two scene passes
 * renders.  After resorting the model list if needed, it finds the last sorted
 * model (floor pieces aside) that is not wholly past the cursor footprint
 * along the camera's grid direction.  The models up to that one are shown and
 * the rest hidden when draw_back is true; when it is false the choice is
 * reversed and the level's walls are hidden as well.
 *
 * @param draw_back Selects which of the two groups of models is shown.
 */
void Cursor::PushbackPieces(bool draw_back)
{
    if (ResortGrid)
    {
        SortModels();
        ResortGrid = false;
    }

    Sint32 last_blocked = 0;
    for (Sint32 i = 0; i < LatestModel; i++)
    {
        EditorOutModel *model = SortList[i];
        bool behind = true;
        if (CameraDirX < 0 &&
            XRot + WRot <= model->XCell)
        {
            behind = false;
        }
        else if (CameraDirX > 0 &&
                 model->XCell + model->WCell <= XRot)
        {
            behind = false;
        }
        if (CameraDirZ < 0 &&
            ZRot + LRot <= model->ZCell)
        {
            behind = false;
        }
        else if (CameraDirZ > 0 &&
                 model->ZCell + model->LCell <= ZRot)
        {
            behind = false;
        }

        if (behind && IsAFloorPiece(model->SourceModel->mIndex) == 0)
        {
            last_blocked = i;
        }
    }

    for (Sint32 i = 0; i < LatestModel; i++)
    {
        EditorOutModel *model = SortList[i];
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
 * Inserts a placed model into the cursor's sort list, which runs from
 * farthest to nearest along the camera's grid direction.  The model goes
 * in front of the first entry that does not lie wholly beyond it, and the
 * later entries each move down one place.
 *
 * @param new_model  Model to insert into the camera-relative sort order.
 */
void Cursor::AddSortModel(EditorOutModel *new_model)
{
    EditorOutModel *temp;
    Sint32 i;

    for (i = 0; i < LatestModel; i++)
    {
        bool behind = true;

        if (CameraDirX < 0 &&
            SortList[i]->XCell + SortList[i]->WCell <= new_model->XCell)
        {
            behind = false;
        }
        else if (CameraDirX > 0 &&
                 new_model->XCell + new_model->WCell <= SortList[i]->XCell)
        {
            behind = false;
        }

        if (CameraDirZ < 0 &&
            SortList[i]->ZCell + SortList[i]->LCell <= new_model->ZCell)
        {
            behind = false;
        }
        else if (CameraDirZ > 0 &&
                 new_model->ZCell + new_model->LCell <= SortList[i]->ZCell)
        {
            behind = false;
        }

        if (behind)
            break;
    }

    // Move the models behind the new one back by one place.
    while (i < LatestModel)
    {
        temp = SortList[i];
        SortList[i] = new_model;
        new_model = temp;
        i++;
    }

    SortList[LatestModel] = new_model;
    LatestModel++;
}

/**
 * Sort the pieces and the floors of the park for the direction of the camera.
 */
void Cursor::SortModels()
{
    CameraDirX = 0;
    if (CamVect.vx < 0)
    {
        CameraDirX = -1;
    }
    else if (CamVect.vx > 0)
    {
        CameraDirX = 1;
    }

    CameraDirZ = 0;
    if (CamVect.vz < 0)
    {
        CameraDirZ = 1;
    }
    else if (CamVect.vz > 0)
    {
        CameraDirZ = -1;
    }

    LatestModel = 0;

    for (Sint32 list = 0; list < 2; list++)
    {
        EditorOutModel *model;
        if (list == 0)
        {
            model = Ed->OutModelList;
        }
        else
        {
            model = Ed->FloorModelList;
        }
        while (model != 0)
        {
            AddSortModel(model);
            model = model->Next;
        }
    }
}

/**
 * Records the editor camera's viewing vector.  SortModels takes the camera's
 * grid direction from it when ordering the placed models.
 *
 * @param camera  New camera-target direction vector.
 */
void Cursor::SetCameraTargetVector(SVector camera)
{
    CamVect = camera;
}

/**
 * Print the generated park's item links, packed models and trailing packets.
 * It looks at no more than 16 models, and at 16 faces of each.
 *
 * Nothing calls it, and only its messages are left in the game: everything
 * else, its name included, is a best guess.
 */
static inline void CheckGeneratedPSX(Uint32 *psx)
{
    enum { DisplayLimit = 16 };
    printf("\nVERIFYING PSX\n\n");
    printf("version: %x\n", psx[CFILE_VERSION]);
    Sint32 itemCount = PSXFile_ItemCount(psx);
    printf("number of items: %d\n", itemCount);
    SItem *items = PSXFile_Items(psx);
    for (Sint32 i = 0; i < itemCount; ++i)
    {
        printf("Item %d at: %x, next at %x, diff is %d\n",
               i, &items[i],
               items[i].NextItem, sizeof(SItem));
    }

    // The generated model table starts with its count right after the items.
    const Uint32 *modelCount = PSXFile_ModelCountWord(psx, itemCount);
    Sint32 numModels = *modelCount;
    printf("\nnumber of models: %d\n", numModels);
    const Uint32 *models = modelCount + 1;
    const Uint8 *cursor = (const Uint8 *)(models + numModels);
    for (Sint32 i = 0; i < numModels && i < DisplayLimit; ++i)
    {
        printf("model %d: supposedly at %x, actually at %x\n",
               i, models[i], cursor);
        const SModel *model = (const SModel *)cursor;
        printf("   NumVertices %d, NumNormals %d, NumFaces %d\n",
               model->NumVertices, model->NumNormals, model->NumFaces);
        const ModelBounds *box = Model_Bounds(model);
        printf("   Box: [%d,%d],[%d,%d],[%d,%d]\n",
               box->xmax, box->xmin,
               box->ymax, box->ymin,
               box->zmax, box->zmin);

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
