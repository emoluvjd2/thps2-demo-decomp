// LEVELEDITOR.cpp -- Level editor: main loop, LevelEditor, piece SelectManager,
// EditorCamera and placement Cursor
// Object: LEVELEDITOR.CPP, text 0x80082F4C-0x80087600

#include "CITEM.h"
#include "CBODY.h"
#include "SFX.h"
#include "LEVELGEN.h"
#include "MAIN.h"
#include "M3D.h"
#include "EDITORPIECES.h"
#include "PACK.h"
#include "PAD.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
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

// LevelEditor::Draw helpers
#include "DB.h"
#include "PDOUBLEBUFFER.h"

// LevelEditor constructor dependencies
#include "SPOOL.h"
#include "PAL.h"
#include "RCOSSIN.h"
#include "FRONTEND2.h"

// Types

class SelectManager;

/**
 * The level-editor cursor: the piece models being placed, the model sort
 * list, grid position and footprint, and screen/camera interpolation state.
 */
struct Cursor : CClass {
    struct CursorModel Models[4];
    EditorOutModel *SortList[1200];
    int LatestModel;
    signed char CameraDirX;
    signed char CameraDirZ;
    bool ResortGrid;
    int Piece;
    int Rot;
    int XRot;
    int YRot;
    int ZRot;
    int WRot;
    int HRot;
    int LRot;
    int X;
    int Y;
    int Z;
    int W;
    int H;
    int L;
    int StartAngle;
    int TargetAngle;
    int StartScreenX;
    int StartScreenZ;
    int TargetScreenX;
    int TargetScreenZ;
    int Gradient;
    bool NewLocation;
    int CameraX;
    int CameraZ;
    int StartCameraX;
    int StartCameraZ;
    int TargetCameraX;
    int TargetCameraZ;
    int Angle;
    int ScreenX;
    int ScreenY;
    int ScreenZ;
    struct LevelGenerator *Ed;
    SVector CamVect;

    Cursor(struct LevelGenerator &ed);
    ~Cursor();
    bool SetPiece(int piece);
    void Rotate(int dir);
    bool Move(int x, int y, int z);
    bool Move(int dir);
    void SetPosition();
    void Update();
    void Draw();
    bool Stamp();
    bool Remove();
    void WireframeCollidingPieces(bool);
    void PushbackPieces(bool);
    void AddSortModel(struct EditorOutModel *new_model);
    void SortModels();
    void SetCameraTargetVector(SVector camera);
};

// Externals

#define EditorSine(angle) \
    (SinCosTable[(angle) & 0xfff].Sin)
#define EditorCosine(angle) \
    (SinCosTable[(angle) & 0xfff].Cos)
/** Active theme index used while rebuilding a generated level. */
int GenerateThemeNumber = 0;
bool GenerateLevel;
int PiecesRemaining;

/**
 * A new demo park starts with 48 points. Large pieces cost two points
 * to stamp and refund both on removal.
 */
enum {
    DemoPieceBudget = 48,
    DoubleCostMinFaces = 37
};

// Functions

/**
 * Runs the park editor from the front end: creates a LevelEditor, then each
 * frame keeps the front-end music loop going and draws and updates the
 * editor until Update reports that the player has left, and destroys it.
 *
 * Address:   0x80082F4C
 * LevelEditor_Main(void)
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
 *
 * Address:   0x80082FC8
 * LevelEditor::LevelEditor(void)
 */
LevelEditor::LevelEditor()
{
    char theme_name[10];

    this->NewTheme = -1;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    printf("Welcome to the Level Editor\n");
    this->CreateMenu();
    Db_Init();
    FontManager::LoadFont("ingame1.fnt");
    if (!GenerateLevel) {
        LevelGenerator::Init();
        EditorPieces_SetTheme(GenerateThemeNumber);
        PiecesRemaining = DemoPieceBudget;
    }
    GenerateLevel = 0;

    void *obj;
    obj = new SelectManager;
    {
        int theme = GenerateThemeNumber;
        this->PieceManager = (SelectManager *)obj;
        this->PieceManager->SetTheme(theme);
    }

    obj = new LevelGenerator(false);
    int theme = GenerateThemeNumber;
    this->Gen = (LevelGenerator *)obj;
    sprintf(theme_name, "SkEd%d", theme + 1);
    this->Gen->LoadModels(theme_name);
    this->Gen->CreatePSX(&this->mRegion, true);
    int region = this->mRegion;
    this->pItemList = PSXFile_Items(PSXRegion[region].pPSX);
    printf("mRegion is %d\n", region);

    obj = new EditorCamera;
    this->mCamera = (EditorCamera *)obj;

    obj = new Cursor(*this->Gen);
    this->mCursor = (Cursor *)obj;

    {
        int pidx = this->PieceManager->GetPieceIndex();
        this->mCursor->SetPiece(pidx);
    }
    this->mCursor->SetCameraTargetVector(
        this->mCamera->GetCameraTargetVector());

    this->mViewPort.xR = 512;
    this->mViewPort.yB = 240;
    this->mViewPort.xL = 0;
    this->mViewPort.yT = 0;
    this->mViewPort.Hither = 10;
    this->mViewPort.Yon = 30000;
    this->mViewPort.TanHalf = 3413;
    this->mTime = VSync(-1);
    Pad_ClearTriggers(Pad);
    this->mPadWait = 0;
}

/**
 * Tear down the editor's camera, cursor, level generator and piece selector,
 * unload editor resources, and reset the viewport and pushback state.
 *
 * Address:   0x800831D4
 * LevelEditor::~LevelEditor()
 */
LevelEditor::~LevelEditor()
{
    ::CClass *obj = this->mCamera;
    if (obj != 0)
    {
        delete obj;
    }

    obj = this->mCursor;
    if (obj != 0)
    {
        delete obj;
    }

    LevelGenerator::UnloadOutPSX(true);

    obj = this->Gen;
    if (obj != 0)
    {
        delete obj;
    }

    obj = this->PieceManager;
    if (obj != 0)
    {
        delete obj;
    }

    FontManager::UnloadFont("ingame1.fnt");
    M3d_OTPushback = 0;
    M3d_OTPushback2 = 0;
    pCurrentViewport = (SViewport *)-1;
}

/**
 * Draw the level editor and its active menu, cursor, and scene.
 *
 * Address:   0x800832E8
 * LevelEditor::Draw(void)
 */
void LevelEditor::Draw()
{
    Db_DisplayDraw();
    Db_FlipClear();
    SCamera *C = MikeCamera;
    this->PieceManager->Draw();

    TextMenuWrapper *wrapper = this->Wrapper;
    if (wrapper != 0)
    {
        wrapper->Menu->draw();
    }

    M3d_RenderSetup(
        C, &this->mViewPort, pDoubleBuffer->OrderingTable);

    ForceWireFrameColor = M3dWireGreen;
    CurrentOrderingTable += 200;
    this->mCursor->PushbackPieces(true);
    M3d_Render(this->pItemList);

    M3d_OTPushback = 0;
    M3d_OTPushback2 = 0;
    CurrentOrderingTable -= 100;
    this->mCursor->Draw();

    M3d_OTPushback = 1024;
    M3d_OTPushback2 = 1024;
    CurrentOrderingTable -= 100;
    this->mCursor->PushbackPieces(false);
    M3d_Render(this->pItemList);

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
 * Address:   0x8008342C
 * LevelEditor::Update(void)
 *
 * @return One when the editor is leaving, otherwise zero.
 */
bool LevelEditor::Update()
{
    int new_time;

    this->UpdateMenu();
    if (this->MenuState == DONE)
    {
        return 1;
    }

    if (this->DidLoad)
    {
        this->DidLoad = false;
        this->Gen->CreatePSX(&this->mRegion, true);
        this->pItemList = PSXFile_Items(PSXRegion[this->mRegion].pPSX);
        this->mCursor->Move(this->mCursor->X,
                              this->mCursor->Y,
                              this->mCursor->Z);
        this->mCursor->ResortGrid = true;
    }

    if (this->MenuState == NOTHING)
    {
        this->PieceManager->SetMenuState(true);
        this->HandleInput();

        if (this->NewTheme != -1)
        {
            char theme_name[10];

            GenerateThemeNumber = this->NewTheme;
            this->NewTheme = -1;
            LevelGenerator::SetMapTheme(GenerateThemeNumber);
            this->PieceManager->SetTheme(GenerateThemeNumber);
            sprintf(theme_name, "SkEd%d", GenerateThemeNumber + 1);
            LevelGenerator::UnloadOutPSX(true);
            this->Gen->LoadModels(theme_name);
            this->Gen->CreatePSX(&this->mRegion, true);
            this->mCursor->ResortGrid = true;
            this->pItemList = PSXFile_Items(PSXRegion[this->mRegion].pPSX);
        }
    }
    else
    {
        this->PieceManager->SetMenuState(false);
    }

    this->mCursor->Update();
    this->mCamera->SetTarget(this->mCursor->CameraX,
                               0,
                               this->mCursor->CameraZ);
    this->mCamera->Update();
    this->PieceManager->Update();

    while (DrawSync(1) != 0)
    {
    }
    VSync(0);
    do
    {
        new_time = VSync(-1);
    } while (new_time < this->mTime + 2);
    this->mTime = new_time;

    if (this->mPadWait != 0)
    {
        this->mPadWait--;
    }

    Pad_Update();
    PollHost();

    return 0;
}

/**
 * Handle the editor controller buttons, piece/category selection, placement,
 * removal, and directional cursor movement.
 *
 * Address:   0x80083634
 * LevelEditor::HandleInput(void)
 */
void LevelEditor::HandleInput()
{
    if (Pad[0].Square.Triggered != 0)
    {
        Pad[0].Square.Triggered = 0;
        this->mCamera->Rotate();
        this->mCursor->SetCameraTargetVector(
            this->mCamera->GetCameraTargetVector());
        this->mCursor->ResortGrid = true;
    }

    if (Pad[0].Circle.Triggered != 0)
    {
        Pad[0].Circle.Triggered = 0;
        this->mCursor->Rotate(1);
    }

    if (Pad[0].Select.Triggered != 0)
    {
        Pad[0].Select.Triggered = 0;
        this->mCamera->SwitchType();
    }

    if (Pad[0].X.Triggered != 0)
    {
        Pad[0].X.Triggered = 0;
        if (this->mCursor->Stamp() != 0)
        {
            SFX_PlayX(234, 0x2000, 0);
            this->Gen->CreatePSX(&this->mRegion, false);
        }
        else
        {
            SFX_PlayX(146, 0x2000, 0);
        }
        this->mCursor->ResortGrid = true;
        this->pItemList = PSXFile_Items(PSXRegion[this->mRegion].pPSX);
    }

    if (Pad[0].Triangle.Triggered != 0)
    {
        Pad[0].Triangle.Triggered = 0;
        if (this->mCursor->Remove() != 0)
        {
            SFX_PlayX(147, 0x2000, 0);
            this->Gen->CreatePSX(&this->mRegion, false);
        }
        else
        {
            SFX_PlayX(146, 0x2000, 0);
        }
        this->mCursor->ResortGrid = true;
        this->pItemList = PSXFile_Items(PSXRegion[this->mRegion].pPSX);
    }

    if (Pad[0].LeftTwo.Triggered != 0)
    {
        Pad[0].LeftTwo.Triggered = 0;
        this->PieceManager->ChangeCategory(-1);
        this->mCursor->SetPiece(
            this->PieceManager->GetPieceIndex());
    }

    if (Pad[0].LeftOne.Triggered != 0)
    {
        Pad[0].LeftOne.Triggered = 0;
        this->PieceManager->ChangeCategory(1);
        this->mCursor->SetPiece(
            this->PieceManager->GetPieceIndex());
    }

    if (Pad[0].RightTwo.Triggered != 0)
    {
        Pad[0].RightTwo.Triggered = 0;
        this->PieceManager->ChangePiece(-1);
        this->mCursor->SetPiece(
            this->PieceManager->GetPieceIndex());
    }

    if (Pad[0].RightOne.Triggered != 0)
    {
        Pad[0].RightOne.Triggered = 0;
        this->PieceManager->ChangePiece(1);
        this->mCursor->SetPiece(
            this->PieceManager->GetPieceIndex());
    }

    int press = -1;
    if ((Pad[0].Left.Pressed != 0 && this->mPadWait == 0) ||
        Pad[0].Left.Triggered != 0)
    {
        this->mPadWait = 4;
        press = 2;
        if (Pad[0].Left.Triggered != 0)
        {
            Pad[0].Left.Triggered = 0;
        }
    }

    if ((Pad[0].Right.Pressed != 0 && this->mPadWait == 0) ||
        Pad[0].Right.Triggered != 0)
    {
        this->mPadWait = 4;
        press = 0;
        if (Pad[0].Right.Triggered != 0)
        {
            Pad[0].Right.Triggered = 0;
        }
    }

    if ((Pad[0].Up.Pressed != 0 && this->mPadWait == 0) ||
        Pad[0].Up.Triggered != 0)
    {
        this->mPadWait = 4;
        press = 1;
        if (Pad[0].Up.Triggered != 0)
        {
            Pad[0].Up.Triggered = 0;
        }
    }

    if ((Pad[0].Down.Pressed != 0 && this->mPadWait == 0) ||
        Pad[0].Down.Triggered != 0)
    {
        this->mPadWait = 4;
        press = 3;
        if (Pad[0].Down.Triggered != 0)
        {
            Pad[0].Down.Triggered = 0;
        }
    }

    if (press != -1)
    {
        press = this->mCamera->TranslatePress(press);
        this->mCursor->Move(press);
    }
}

/**
 * Clear the level editor's menu state.
 *
 * Address:   0x80083A58
 * LevelEditor::CreateMenu(void)
 */
void LevelEditor::CreateMenu()
{
    this->MenuState = NOTHING;
    this->Wrapper = 0;
    this->DidLoad = false;
}

/**
 * Advance the level editor's pause, save/load, theme, and confirmation menus.
 * The demo makes Save, Load and the last two themes unselectable.
 * The load handler still accepts park0.prk through park9.prk. Confirming
 * a save returns to the editor without writing the file.
 *
 * Address:   0x80083A68
 * LevelEditor::UpdateMenu(void)
 */
void LevelEditor::UpdateMenu()
{
    LevelEditor *editor = this;
    switch (editor->MenuState)
    {
    case NOTHING:
        if (Pad[0].Start.Triggered != 0)
        {
            Pad[0].Start.Triggered = 0;
            editor->LastMenuState = NOTHING;
            editor->MenuState = MAIN;
        }
        goto update_menu;

    case MAIN:
    {
        if (editor->Wrapper == 0)
        {
            char *names[6] = {
                "CONTINUE", "PLAY", "SET THEME", "SAVE", "LOAD", "QUIT"
            };
            int ids[6] = {2, 4, 5, 1, 3, 0};

            TextMenuWrapper *wrapper = new TextMenuWrapper(
                names, ids, 6,
                "ingame1.fnt", false);
            editor->Wrapper = wrapper;
            editor->Wrapper->ItemList[3]->Selectable = 0;
            editor->Wrapper->ItemList[4]->Selectable = 0;
            goto update_menu;
        }

        if (editor->Wrapper->TestComplete() == 0)
        {
            goto update_menu;
        }

        editor->LastMenuState = MAIN;
        EnumMenuState next_state;
        switch (editor->Wrapper->GetHighlightedId())
        {
        case 0:
            next_state = VERIFY_CHOICE;
            break;
        case 1:
            next_state = SAVE;
            break;
        case 3:
            next_state = LOAD;
            break;
        case 4:
            editor->MenuState = DONE;
            GenerateLevel = true;
            goto destroy_main_menu;
        case 5:
            next_state = SET_THEME;
            break;
        default:
            editor->MenuState = NOTHING;
            goto destroy_main_menu;
        }
        editor->MenuState = next_state;
destroy_main_menu:
        if (editor->Wrapper != 0)
        {
            TextMenuWrapper *wrapper = editor->Wrapper;
            delete wrapper;
        }
        editor->Wrapper = 0;
        break;
    }

    case SAVE:
        if (editor->Wrapper == 0)
        {
            char names[10][2];
            char *name_ptrs[10];
            int ids[10];

            for (int i = 0; i < 10; i++)
            {
                sprintf(names[i], "%d", i);
                name_ptrs[i] = names[i];
                ids[i] = i;
            }

            TextMenuWrapper *wrapper = new TextMenuWrapper(
                name_ptrs, ids, 10,
                "ingame1.fnt", true);
            editor->Wrapper = wrapper;
        }
        else if (editor->Wrapper->TestComplete() != 0)
        {
            editor->LastMenuState = SAVE;
            int id = editor->Wrapper->GetHighlightedId();
            if (id >= 0 && id < 10)
            {
                sprintf(editor->SaveName, "park%d.prk", id);
                editor->MenuState = VERIFY_CHOICE;
            }
            else
            {
                editor->MenuState = MAIN;
            }
            if (editor->Wrapper != 0)
            {
                TextMenuWrapper *wrapper = editor->Wrapper;
                delete wrapper;
            }
            editor->Wrapper = 0;
        }
        break;

    case LOAD:
        if (editor->Wrapper == 0)
        {
            char names[10][2];
            char *name_ptrs[10];
            int ids[10];

            for (int i = 0; i < 10; i++)
            {
                sprintf(names[i], "%d", i);
                name_ptrs[i] = names[i];
                ids[i] = i;
            }

            TextMenuWrapper *wrapper = new TextMenuWrapper(
                name_ptrs, ids, 10,
                "ingame1.fnt", true);
            editor->Wrapper = wrapper;
            goto update_menu;
        }

        if (editor->Wrapper->TestComplete() == 0)
        {
            goto update_menu;
        }

        editor->LastMenuState = LOAD;
        {
            int id = editor->Wrapper->GetHighlightedId();
            if (id >= 0 && id < 10)
            {
                char load_name[14];
                sprintf(load_name, "park%d.prk", id);
                LevelGenerator::LoadMap(load_name);
                editor->MenuState = NOTHING;
                editor->DidLoad = true;
            }
            else
            {
                editor->MenuState = MAIN;
            }
        }
        if (editor->Wrapper != 0)
        {
            TextMenuWrapper *wrapper = editor->Wrapper;
            delete wrapper;
        }
        editor->Wrapper = 0;
        break;

    case DONE:
        goto update_menu;

    case SET_THEME:
        if (editor->Wrapper == 0)
        {
            char *names[4] = {
                "THEME ONE", "THEME TWO", "THEME THREE", "THEME FOUR"
            };
            int ids[4] = {0, 1, 2, 3};

            TextMenuWrapper *wrapper = new TextMenuWrapper(
                names, ids, 4,
                "ingame1.fnt", false);
            editor->Wrapper = wrapper;
            editor->Wrapper->ItemList[2]->Selectable = 0;
            editor->Wrapper->ItemList[3]->Selectable = 0;
            goto update_menu;
        }

        if (editor->Wrapper->TestComplete() == 0)
        {
            goto update_menu;
        }

        editor->LastMenuState = SET_THEME;
        editor->NewTheme = editor->Wrapper->GetHighlightedId();
        editor->MenuState = NOTHING;
        if (editor->Wrapper != 0)
        {
            TextMenuWrapper *wrapper = editor->Wrapper;
            delete wrapper;
        }
        editor->Wrapper = 0;
        break;

    case VERIFY_CHOICE:
        if (editor->Wrapper == 0)
        {
            char *names[3] = {"", "YES", "NO"};
            int ids[3] = {-1, 0, 1};
            char title[30];

            if (editor->LastMenuState == SAVE)
            {
                sprintf(title, "save over this file?");
            }
            else
            {
                sprintf(title, "are you sure?");
            }
            names[0] = title;

            TextMenuWrapper *wrapper = new TextMenuWrapper(
                names, ids, 3,
                "ingame1.fnt", false);
            editor->Wrapper = wrapper;
            editor->Wrapper->Menu->setHighlighted(1);

            editor->Wrapper->Menu->activate();
            goto update_menu;
        }

        if (editor->Wrapper->TestComplete() == 0)
        {
            goto update_menu;
        }

        {
            int id = editor->Wrapper->GetHighlightedId();
            if (id == 1 || id == -1)
            {
                editor->MenuState = NOTHING;
            }
            else
            {
                if (editor->LastMenuState != MAIN)
                {
                    if (editor->LastMenuState == SAVE)
                    {
                        editor->MenuState = NOTHING;
                    }
                }
                else
                {
                    editor->MenuState = DONE;
                }
            }
        }
        if (editor->Wrapper != 0)
        {
            TextMenuWrapper *wrapper = editor->Wrapper;
            delete wrapper;
        }
        editor->Wrapper = 0;
        break;
    }

update_menu:
    if (editor->Wrapper != 0)
    {
        TextMenuWrapper *wrapper = editor->Wrapper;
        wrapper->HandleInput();
    }
}

/**
 * Builds the editor's category/piece selector, loads its fonts and arrows,
 * and creates the four controller-prompt elements.
 *
 * Address:   0x80084144
 * SelectManager::SelectManager(void)
 */
SelectManager::SelectManager()
{
    int i = 0;
    while (PieceMap[i].map[0] != EditorPieceUnavailable)
    {
        i++;
    }
    this->NumPieces = i;

    i = 0;
    while (CategoryMap[i].firstPiece != EditorPieceUnavailable)
    {
        i++;
    }
    this->NumCategories = i;

    Font *loaded_font = FontManager::LoadFont("s2park1.fnt");
    this->TheFont = *loaded_font;
    this->TheFont.JustX = 0;
    this->TheFont.ShadowDx = 2;
    this->TheFont.ShadowDy = 2;
    this->TheFont.SpaceX = 1;
    this->PromptFont = this->TheFont;
    this->PromptFont.JustY = 2;

    this->WindowHeight = 43;
    this->WindowMidpoint = 28;
    this->WindowTop = -43;
    Sprite2 *sprite = new Sprite2("s2l1l2.bmp", 1, 0, 0);
    this->LeftButton = sprite;
    this->LeftButton->JustX = 2;
    this->LeftButton->JustY = 1;
    this->LeftX =
        this->LeftButton->screenWidth() +
        12;

    sprite = new Sprite2("s2r1r2.bmp", 1, 0, 0);
    this->RightButton = sprite;
    this->RightButton->JustX = 0;
    this->RightButton->JustY = 1;
    this->RightX =
        498 - this->RightButton
                    ->screenWidth();

    this->Theme = 0;
    this->Category = -1;
    this->Piece = -1;
    this->UnpackCount = 0;
    this->SetCategory(0);

    PromptScreenElement *prompt = new PromptScreenElement(
        "s2EDsqua.bmp", "view ", &this->PromptFont,
        60, 221, -1, 260);
    this->PromptItem[0] = prompt;

    prompt = new PromptScreenElement(
        "s2EDcirc.bmp", "piece ", &this->PromptFont,
        144, 221, -1, 260);
    this->PromptItem[1] = prompt;

    prompt = new PromptScreenElement(
        "s2EDcros.bmp", "place ", &this->PromptFont,
        264, 221, -1, 260);
    this->PromptItem[2] = prompt;

    prompt = new PromptScreenElement(
        "s2EDtria.bmp", "erase ", &this->PromptFont,
        358, 221, -1, 260);
    this->PromptItem[3] = prompt;

    this->SetMenuState(true);
    this->OldPiecesRemaining = -1;
    this->Blink = 1;
}

/**
 * Unloads the selector's font and deletes its arrow buttons and controller
 * prompts.
 *
 * Address:   0x800844CC
 * SelectManager::~SelectManager()
 */
SelectManager::~SelectManager()
{
    FontManager::UnloadFont("s2park1.fnt");

    CClass *obj = LeftButton;
    if (obj != 0)
    {
        delete obj;
    }

    obj = RightButton;
    if (obj != 0)
    {
        delete obj;
    }

    int i = 0;
    ScreenElement **slot = PromptItem;
    do
    {
        CClass *item = *slot;
        if (item != 0)
        {
            delete item;
        }
        i++;
        slot++;
    } while (i < 4);

}

/**
 * Draws the category and piece labels, the scrolling window background, its
 * navigation buttons, and the four controller prompts.
 *
 * Address:   0x800845DC
 * SelectManager::Draw(void)
 */
void SelectManager::Draw()
{
    this->LeftButton->draw(
        this->LeftX, this->WindowTop + this->WindowMidpoint, 0);

    this->TheFont.draw(this->CatStringX[0],
                       this->WindowTop + this->CatStringY[0],
                       this->CatString[0], 0);
    this->TheFont.draw(this->CatStringX[1],
                       this->WindowTop + this->CatStringY[1],
                       this->CatString[1], 0);

    this->RightButton->draw(
        this->RightX, this->WindowTop + this->WindowMidpoint, 0);

    this->TheFont.draw(this->PieceStringX[0],
                       this->WindowTop + this->PieceStringY[0],
                       this->PieceString[0], 0);
    this->TheFont.draw(this->PieceStringX[1],
                       this->WindowTop + this->PieceStringY[1],
                       this->PieceString[1], 0);
    this->TheFont.draw(this->PieceStringX[2],
                       this->WindowTop + this->PieceStringY[2],
                       this->PieceString[2], 0);

    if (this->Blink > 12 && this->NotInDemo)
    {
        this->TheFont.draw(this->PieceStringX[3],
                           this->WindowTop + this->PieceStringY[3],
                           this->PieceString[3], 0);
    }

    this->Blink--;
    if (this->Blink == 0)
    {
        this->Blink = 48;
    }

    POLY_F4 *Poly = (POLY_F4 *)pPoly;
    pPoly = (unsigned int *)(Poly + 1);
    setPolyF4(Poly);
    setRGB0(Poly, 60, 60, 60);
    setXY4(Poly,
           0, this->WindowTop,
           512, this->WindowTop,
           0, this->WindowTop + this->WindowHeight,
           512, this->WindowTop + this->WindowHeight);
    setSemiTrans(Poly, 1);

    int tpage = GetTPage(2, 2, 0, 0);
    DR_MODE *dr = (DR_MODE *)pPoly;
    pPoly = (unsigned int *)(dr + 1);
    SetDrawMode(dr, 0, 1, tpage, 0);
    addPrim(pDoubleBuffer->PanelOT, dr);

    for (int i = 0; i < 4; i++)
    {
        this->PromptItem[i]->draw(0, 0);
    }
}

/**
 * Per-frame update for the piece selector.  Eases the window's top edge
 * toward its target, counts down a pending piece unpack, updates the four
 * controller prompts, and restarts the blink cycle while the window is
 * moving.  When PiecesRemaining changes, the "demo pieces left" line is
 * reformatted and placed below the piece name.
 *
 * Address:   0x800848A4
 * SelectManager::Update(void)
 */
void SelectManager::Update()
{
    int top = this->WindowTop;
    int target = this->WindowTarget;
    int diffY = target - top;

    if ((unsigned int)(diffY + 1) < 3)
    {
        this->WindowTop = target;
        top = target;
    }
    int change = diffY >> 2;
    if (change == 0)
    {
        change = diffY >> 1;
    }
    this->WindowTop = top + change;

    unsigned char count = this->UnpackCount;
    if (count != 0)
    {
        this->UnpackCount = count - 1;
    }

    int i = 0;
    ScreenElement **prompt = this->PromptItem;
    do
    {
        ScreenElement *item = *prompt;
        prompt++;
        item->update();
        i++;
    } while (i < 4);

    if (diffY != 0)
    {
        this->Blink = 1;
    }

    int pieces = PiecesRemaining;
    if (pieces != this->OldPiecesRemaining)
    {
        char *pieceString = this->PieceString[2];
        this->OldPiecesRemaining = pieces;
        sprintf(pieceString, "demo pieces left: %d", pieces);
        int width = this->TheFont.width(pieceString);
        int x = this->RightX - width - 6;
        this->PieceStringX[2] = x;
        int height = this->TheFont.height(
            this->PieceString[1]);
        this->PieceStringY[2] = this->WindowMidpoint + height + 3;
    }
}

/**
 * Selects a piece, refreshes its labels, and positions the piece/demo prompts.
 * Does nothing while the previous piece is still being unpacked.
 *
 * Address:   0x800849D0
 * SelectManager::SetPiece(int)
 *
 * @param piece  Index of the piece to select.
 */
void SelectManager::SetPiece(int piece)
{
    int pieceReg = piece;

    if (this->UnpackCount != 0)
    {
        return;
    }

    int current = this->Piece;
    if (current != -1)
    {
        this->PieceToUnpack = current;
        this->UnpackCount = 2;
    }

    this->Piece = pieceReg;
    CategoryMap[this->Category].lastUsedPiece =
        PieceMap[pieceReg].map[this->Theme];

    char *pieceCountString = this->PieceString[0];
    sprintf(pieceCountString, "Piece %d of %d:",
            this->Piece - this->FirstPieceInCategory + 1,
            this->NumPiecesInCategory);

    char *pieceNameString = this->PieceString[1];
    sprintf(pieceNameString, "%s",
            PieceMap[this->Piece].name);

    Font *font = &this->TheFont;
    int width = font->width(pieceCountString);
    this->PieceStringX[0] = this->RightX - width - 6;

    width = font->width(pieceNameString);
    this->PieceStringX[1] = this->RightX - width - 6;

    int height = font->height(pieceCountString);
    this->PieceStringY[0] = this->WindowMidpoint - height - 1;
    this->PieceStringY[1] = this->WindowMidpoint + 1;

    if ((PieceMap[this->Piece].flags & PieceLockedInDemo) != 0)
    {
        this->NotInDemo = true;
    }
    else
    {
        this->NotInDemo = false;
    }

    char *demoString = this->PieceString[3];
    sprintf(demoString, "not available in demo");

    width = font->width(demoString);
    this->PieceStringX[3] = 256 - (width >> 1);

    height = font->height(demoString);
    this->PieceStringY[3] = 120 - (height >> 1);
}

/**
 * Steps the selected piece within the current category, wrapping round, and
 * selects it.
 *
 * Address:   0x80084BCC
 * SelectManager::ChangePiece(int)
 *
 * @param dir  Signed step added to the current piece.
 */
void SelectManager::ChangePiece(int dir)
{
    int piece = this->Piece + dir;
    int diff = piece - this->FirstPieceInCategory;
    if (diff < 0)
    {
        piece = this->FirstPieceInCategory +
                this->NumPiecesInCategory - 1;
    }
    if (diff >= this->NumPiecesInCategory)
    {
        piece = this->FirstPieceInCategory;
    }
    this->SetPiece(piece);
}

/**
 * Chooses the active editor category, finds its first/default piece, refreshes
 * the displayed category strings, and recenters their screen positions.
 *
 * Address:   0x80084C28
 * SelectManager::SetCategory(int)
 *
 * @param category Category index to activate.
 */
void SelectManager::SetCategory(int category)
{
    int last_used_piece;

    if (UnpackCount != 0)
    {
        return;
    }

    last_used_piece = -1;
    int i = 0;
    while (i < NumPieces + 1)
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

        i++;
    }

    Category = category;
    SetPiece(last_used_piece);

    sprintf(CatString[0], "Set %d of %d:", Category + 1, NumCategories);
    sprintf(CatString[1], "%s",
            CategoryMap[Category].name);

    int y = LeftX + 6;
    CatStringX[0] = y;
    CatStringX[1] = y;

    int stringHeight = TheFont.height(CatString[0]);
    CatStringY[0] = WindowMidpoint - stringHeight - 1;
    CatStringY[1] = WindowMidpoint + 1;
}

/**
 * Steps the selected category, wrapping round, and selects it.
 *
 * Address:   0x80084DB8
 * SelectManager::ChangeCategory(int)
 *
 * @param dir  Signed step added to the current category.
 */
void SelectManager::ChangeCategory(int dir)
{
    int cat = this->Category + dir;
    if (cat < 0)
    {
        cat = this->NumCategories - 1;
    }
    if (cat >= this->NumCategories)
    {
        cat = 0;
    }
    this->SetCategory(cat);
    return;
}

/**
 * Slides the piece selector window and its controller prompts on or off
 * screen.  Turning it on targets the window at the top of the screen, moves
 * the prompts to their on-screen row, and centres the "not available in
 * demo" message; turning it off targets the window above the screen, moves
 * the prompts below it, and moves the message off screen.
 *
 * Address:   0x80084E08
 * SelectManager::SetMenuState(bool)
 *
 * @param turn_on  Nonzero to open the selector menu; zero to hide it.
 */
void SelectManager::SetMenuState(bool turn_on)
{
    if (turn_on)
    {
        this->WindowTarget = 0;
        int i = 0;
        int val = 215;
        ScreenElement **items = this->PromptItem;
        do
        {
            ScreenElement *item = *items++;
            i++;
            item->mHomeY = val;
        } while (i < 4);
    }
    else
    {
        int i = 0;
        int val = 251;
        int neg = this->WindowHeight;
        ScreenElement **items = this->PromptItem;
        this->WindowTarget = -neg;
        do
        {
            ScreenElement *item = *items++;
            i++;
            item->mHomeY = val;
        } while (i < 4);
    }

    if (turn_on)
    {
        int h = this->TheFont.height(
            this->PieceString[3]);
        int v = 120 - (h >> 1);
        this->PieceStringY[3] = v;
    }
    else
    {
        this->PieceStringY[3] = -120;
    }
}

/**
 * Return the selected piece's identifier in the current theme.
 *
 * Address:   0x80084EB8
 * SelectManager::GetPieceIndex(void)
 *
 * @return PieceMap[Piece].map[Theme].
 */
int SelectManager::GetPieceIndex()
{
    int theme = this->Theme;
    int category = this->Piece;
    return PieceMap[category].map[theme];
}

/**
 * Store the active theme index.
 *
 * Address:   0x80084EF0
 * SelectManager::SetTheme(int)
 *
 * @param theme  Theme identifier.
 */
void SelectManager::SetTheme(int theme)
{
    this->Theme = theme;
}

/** Camera rotations use a full turn of 4096. Positions have 12 fractional bits. */
enum {
    FullTurn = 4096,
    QuarterTurn = FullTurn / 4,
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
 *
 * Address:   0x80084EF8
 * EditorCamera::EditorCamera(void)
 *
 */
EditorCamera::EditorCamera()
{
    CBody *body1 = new CBody();
    this->CamTri = body1;
    this->CamTri->mPos.vx = 0;
    this->CamTri->mPos.vy = 0;
    this->CamTri->mPos.vz = 0;

    CCamera *cam = new CCamera(this->CamTri, 0);
    this->Camera = cam;
    cam->mCameraMode = CAMERAMODE_NO_BIG_AIR;
    CCamera *c1 = this->Camera;
    this->Tripod.vx = 0;
    this->Tripod.vy = -OverheadHeight;
    this->Tripod.vz = 0;
    c1->mCalcTripod = false;
    c1->mTripodPos = this->Tripod;
    c1->mTripod = 0;
    c1->new_focus = true;

    CBody *body2 = new CBody();
    this->Target = body2;
    this->Target->mPos.vx = 0;
    this->Target->mPos.vy = 0;
    this->Target->mPos.vz = 0;

    CCamera *camPtr = this->Camera;
    CBody *focus = this->Target;
    camPtr->mCalcFocus = true;
    camPtr->mFocus = focus;
    camPtr->new_focus = true;
    this->Type = ISOMETRIC;
    this->Rot = DefaultHeading;
    this->TargetRot = DefaultHeading;
    this->Change = 0;
}

/**
 * Destroys the editor camera together with its tripod body, CCamera, and
 * target body.
 *
 * Address:   0x80085028
 * EditorCamera::~EditorCamera()
 *
 */
EditorCamera::~EditorCamera()
{
    delete CamTri;
    delete Camera;
    delete Target;
}

/**
 * Store x, y, and z in the target body's position.
 *
 * Address:   0x800850E4
 * EditorCamera::SetTarget(int, int, int)
 *
 * @param x  X coordinate.
 * @param y  Y coordinate.
 * @param z  Z coordinate.
 */
void EditorCamera::SetTarget(int x, int y, int z)
{
    this->Target->mPos.vx = x;
    this->Target->mPos.vy = y;
    this->Target->mPos.vz = z;
}

/**
 * Advances to the next of the four camera view types, wrapping round.
 *
 * Address:   0x80085108
 * EditorCamera::SwitchType(void)
 *
 */
void EditorCamera::SwitchType()
{
    int type = this->Type + 1;
    if (type > HIGH_ABOVE)
    {
        type = ABOVE;
    }
    this->Type = static_cast<ViewType>(type);
}

/**
 * Start the next quarter-turn when no turn is active.
 * Begin a quarter turn in eight equal steps.
 *
 * Address:   0x8008512C
 * EditorCamera::Rotate(void)
 *
 */
void EditorCamera::Rotate()
{
    if (this->Change == 0)
    {
        this->Change = QuarterTurn / 8;
        this->TargetRot += QuarterTurn;
    }
}

/**
 * Advances an in-progress camera rotation, derives the editor tripod from the
 * selected view mode, clamps it to the buildable grid, and updates CCamera.
 *
 * Address:   0x80085154
 * EditorCamera::Update(void)
 */
void EditorCamera::Update()
{
    int wall;
    int diffx;
    int diffz;

    if (this->Change != 0)
    {
        int start_sector = this->Rot >> 10;
        this->Rot += this->Change;
        if ((this->Rot >> 10) != start_sector)
        {
            this->Rot &= 3 * QuarterTurn;
            // The demo checks for a full turn even after masking Rot to 0, 90, 180 or 270 degrees.
            if (this->Rot >= FullTurn)
            {
                this->Rot -= FullTurn;
            }
            this->Change = 0;
        }
    }

    switch (this->Type)
    {
    case ABOVE:
        this->Tripod.vx =
            this->Target->mPos.vx;
        this->Tripod.vy =
            this->Target->mPos.vy - OverheadHeight;
        this->Tripod.vz =
            this->Target->mPos.vz;
        this->Rot = DefaultHeading;
        break;

    case ISOMETRIC:
        this->Tripod.vx =
            this->Target->mPos.vx +
            EditorCosine(this->Rot + IsometricAngle) * CameraRadius;
        this->Tripod.vy =
            this->Target->mPos.vy - SideViewHeight;
        this->Tripod.vz =
            this->Target->mPos.vz +
            EditorSine(this->Rot + IsometricAngle) * CameraRadius;
        break;

    case PERSPECTIVE:
        this->Tripod.vx =
            this->Target->mPos.vx +
            EditorCosine(this->Rot) * CameraRadius;
        this->Tripod.vy =
            this->Target->mPos.vy - SideViewHeight;
        this->Tripod.vz =
            this->Target->mPos.vz +
            EditorSine(this->Rot) * CameraRadius;
        break;

    case HIGH_ABOVE:
        this->Tripod.vx =
            this->Target->mPos.vx;
        this->Tripod.vy =
            this->Target->mPos.vy - HighViewHeight;
        this->Tripod.vz =
            this->Target->mPos.vz;
        this->Rot = DefaultHeading;
        break;
    }

    // Snap to the fixed limit when the camera is within 30 units of the inside wall.
    wall = (GridSize * LevelGenerator::GridCellWidth) >> 1;
    diffx = wall - (this->Tripod.vx >> 12);
    if (diffx >= 0 && diffx < 30)
    {
        this->Tripod.vx = WallSnapPosition;
    }
    diffx = wall + (this->Tripod.vx >> 12);
    if (diffx >= 0 && diffx < 30)
    {
        this->Tripod.vx = -WallSnapPosition;
    }

    diffz = wall - (this->Tripod.vz >> 12);
    if (diffz >= 0 && diffz < 30)
    {
        this->Tripod.vz = WallSnapPosition;
    }
    diffz = wall + (this->Tripod.vz >> 12);
    if (diffz >= 0 && diffz < 30)
    {
        this->Tripod.vz = -WallSnapPosition;
    }

    {
        CCamera *camera = this->Camera;
        camera->mCalcTripod = false;
        camera->mTripodPos = this->Tripod;
        camera->mTripod = 0;
        camera->new_focus = true;
    }
    {
        CCamera *camera = this->Camera;
        CBody *focus = this->Target;
        camera->mCalcFocus = true;
        camera->mFocus = focus;
        camera->new_focus = true;
    }
    this->Camera->AI();
}

/**
 * Maps d-pad direction based on the camera rotation.
 *
 * Address:   0x800853F4
 * EditorCamera::TranslatePress(int)
 *
 * @param press  Button press code.
 * @return The press code rotated into camera-relative direction space.
 */
int EditorCamera::TranslatePress(int press)
{
    // Centre each sector on a quarter turn. Unsigned subtraction wraps at zero.
    const Uint32 offset = this->Rot - QuarterTurn / 2u;
    if (offset >= 3 * QuarterTurn)
    {
        return (press + 1) & 3;
    }
    if (offset < QuarterTurn)
    {
        return (press + 2) & 3;
    }
    if (offset - QuarterTurn < QuarterTurn)
    {
        return (press + 3) & 3;
    }
    return press;
}

/**
 * Return the vector from an offset point to the target body's position,
 * shifted down by 12 bits.
 * ISOMETRIC and PERSPECTIVE place the point 2000 units along TargetRot.
 * ISOMETRIC adds 340 angle units. Both overhead views offset only Y.
 *
 * Address:   0x80085448
 * EditorCamera::GetCameraTargetVector(void)
 *
 * @return Target position minus the offset point, each component >> 12.
 */
SVector EditorCamera::GetCameraTargetVector()
{
    Vector temp;
    SVector vect;

    switch (this->Type)
    {
    case ISOMETRIC:
        temp.vx = this->Target->mPos.vx +
            EditorCosine(this->TargetRot + IsometricAngle) * CameraRadius;
        temp.vy = this->Target->mPos.vy - SideViewHeight;
        temp.vz = this->Target->mPos.vz +
            EditorSine(this->TargetRot + IsometricAngle) * CameraRadius;
        break;

    case PERSPECTIVE:
        temp.vx = this->Target->mPos.vx +
            EditorCosine(this->TargetRot) * CameraRadius;
        temp.vy = this->Target->mPos.vy - SideViewHeight;
        temp.vz = this->Target->mPos.vz +
            EditorSine(this->TargetRot) * CameraRadius;
        break;

    default:
        temp.vx = this->Target->mPos.vx;
        temp.vy = this->Target->mPos.vy - HighViewHeight;
        temp.vz = this->Target->mPos.vz;
        break;
    }

    vect.vx = (this->Target->mPos.vx - temp.vx) >> 12;
    vect.vy = (this->Target->mPos.vy - temp.vy) >> 12;
    vect.vz = (this->Target->mPos.vz - temp.vz) >> 12;
    return vect;
}

/**
 * Construct a cursor bound to the supplied level generator.
 *
 * Address:   0x80085604
 * Cursor::Cursor(LevelGenerator &)
 *
 * @param ed Level generator whose model tables the cursor edits.
 */
Cursor::Cursor(struct LevelGenerator &ed)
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
    Gradient = 4;
    NewLocation = true;
    Models[0].index = -1;
    SetPiece(0);
}

/**
 * Destroy the cursor; it owns no resources of its own.
 *
 * Address:   0x80085688
 * Cursor::~Cursor()
 */
Cursor::~Cursor()
{
}

/**
 * Makes a piece the cursor's current piece.  A piece flagged as unavailable
 * in the demo is replaced by the not-in-demo piece.  The wireframe is cleared
 * from pieces under the old footprint, the four cursor models are reset, and
 * the piece goes into the first; a piece with flag 0x10 also gets the floor
 * piece of matching size (1x1, 1x2 or 2x2) stacked on top of it.  The
 * footprint becomes the models' bounding box, turned for the current
 * rotation, and the cursor snaps to its grid position.
 *
 * Address:   0x800856B8
 * Cursor::SetPiece(int)
 *
 * @param piece  Source model index of the piece to place.
 * @return Always 1.
 */
bool Cursor::SetPiece(int piece)
{
    Item *pSourceItem;
    int min_x;
    int max_x;
    int min_y;
    int max_y;
    int min_z;
    int max_z;

    if ((Ed->SourceModelTab[piece].flags & PieceLockedInDemo) != 0)
    {
        piece = NotInDemoPiece;
    }

    WireframeCollidingPieces(false);

    for (int i = 0; i < 4; i++)
    {
        Models[i].index = -1;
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
        Models[i].item.RGB = 0xff00;
        Models[i].item.NextItem = 0;
    }

    Piece = piece;
    Models[0].index = piece;
    Models[0].W = Ed->SourceModelTab[piece].w;
    Models[0].H = Ed->SourceModelTab[piece].h;
    Models[0].L = Ed->SourceModelTab[piece].l;

    if ((Ed->SourceModelTab[piece].flags & PieceUseModelHeight) != 0)
    {
        if (Models[0].W == 1 && Models[0].L == 1)
        {
            Models[1].index = Floor1X1Piece[4];
        }
        else if (Models[0].W == 2)
        {
            if (Models[0].L == 1)
            {
                Models[1].index = Floor1X2Piece[4];
            }
            else if (Models[0].L == 2)
            {
                Models[1].index = Floor2X2Piece[4];
            }
        }

        Models[1].W = Ed->SourceModelTab[Models[1].index].w;
        Models[1].H = Ed->SourceModelTab[Models[1].index].h;
        Models[1].L = Ed->SourceModelTab[Models[1].index].l;
        Models[1].Y = Models[0].H;
    }

    min_x = 0;
    max_x = -1;
    min_y = 0;
    max_y = -1;
    min_z = 0;
    max_z = -1;
    pSourceItem = PSXFile_Items(PSXRegion[Ed->SourceRegion].pPSX);

    for (int i = 0; i < 4; i++)
    {
        if (Models[i].index != -1)
        {
            Models[i].item.Frame = pSourceItem[Models[i].index].Frame;
            Models[i].item.Anim = pSourceItem[Models[i].index].Anim;

            if ((Ed->SourceModelTab[Models[i].index].flags & PiecePool) != 0)
            {
                Models[i].item.Frame = 129;
                Models[i].item.Anim = 129;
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

    Gradient = 4;
    SetPosition();
    NewLocation = true;
    return 1;

}

/**
 * Rotate the cursor by quarter turns, swapping the footprint's width and length
 * on odd rotations, and start the turn from the previous angle.
 *
 * Address:   0x80085BA0
 * Cursor::Rotate(int)
 *
 * @param dir  Quarter turns to add to the rotation.
 */
void Cursor::Rotate(int dir)
{
    int deltaReg = dir;
    WireframeCollidingPieces(false);

    int rot = Rot;
    int scale = rot << 10;
    scale += 0x1000;
    rot += deltaReg;
    StartAngle = scale;
    scale = rot << 10;
    scale += 0x1000;
    Rot = rot;
    rot += 4;
    rot &= 3;
    TargetAngle = scale;
    Rot = rot;

    switch (rot)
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
 * Moves the cursor to a grid position: stores it, restarts the move
 * interpolation at the current rotation's angle, and repositions the cursor.
 *
 * Address:   0x80085C70
 * Cursor::Move(int, int, int)
 *
 * @param x  Grid X coordinate.
 * @param y  Grid slot.
 * @param z  Grid Z coordinate.
 * @return Always one after starting the move.
 */
bool Cursor::Move(int x, int y, int z)
{
    WireframeCollidingPieces(false);
    int scale = Rot;
    X = x;
    Y = y;
    Z = z;
    Gradient = 0;
    scale = (scale << 10) + 0x1000;
    TargetAngle = scale;
    StartAngle = scale;
    SetPosition();
    return 1;
}

/**
 * Steps the cursor across the grid in one direction: one cell, or two for
 * pool pieces, which sit on the coarse two-cell grid.  The new position is
 * applied through Move(int, int, int).
 *
 * Address:   0x80085CEC
 * Cursor::Move(int)
 *
 * @param dir  Grid direction: 0 is +X, 1 is -Z, 2 is -X and 3 is +Z.
 * @return Always 1.
 */
bool Cursor::Move(int dir)
{
    int index = Models[0].index;
    LevelGenerator *modelBase = Ed;
    int flags = modelBase->SourceModelTab[index].flags;
    int inc = 1;
    if (flags & PiecePool)
    {
        inc = 2;
    }

    switch (dir)
    {
    case 0:
        X += inc;
        break;
    case 1:
        Z -= inc;
        break;
    case 2:
        X -= inc;
        break;
    case 3:
        Z += inc;
        break;
    }

    return Move(X, Y, Z);
}

/**
 * Clamps the cursor footprint to the editor grid, computes its interpolated
 * screen and camera targets, and rotates each visible model into its placed
 * footprint.  The source-model flags also enforce the two-cell alignment used
 * by pieces that occupy the editor's coarse grid.
 *
 * Address:   0x80085DD4
 * Cursor::SetPosition(void)
 */
void Cursor::SetPosition()
{
    static int last_x = XRot;
    static int last_z = ZRot;

    int rot_adjust = 0;
    int lowest_slot;
    int last_model;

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

    if ((Ed->SourceModelTab[Models[0].index].flags & PiecePool) != 0)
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

    int screen_x = ((-GridSize >> 1) + XRot) * LevelGenerator::GridCellWidth;
    int screen_w = WRot * LevelGenerator::GridCellWidth;
    int screen_z = ((GridSize >> 1) - ZRot) * LevelGenerator::GridCellWidth;
    int screen_l = LRot * LevelGenerator::GridCellWidth;
    int camera_x = ((-GridSize >> 1) + X) * LevelGenerator::GridCellWidth;
    int camera_z = ((GridSize >> 1) - Z) * LevelGenerator::GridCellWidth;

    StartScreenX = ScreenX;
    StartScreenZ = ScreenZ;

    TargetScreenX = screen_x + (screen_w >> 1);
    TargetScreenZ = screen_z - (screen_l >> 1);

    TargetScreenX <<= 12;
    TargetScreenZ <<= 12;

    StartCameraX = CameraX;
    StartCameraZ = CameraZ;

    TargetCameraX = camera_x << 12;
    TargetCameraZ = camera_z << 12;

    ScreenY = (-H * LevelGenerator::GridCellHeight) >> 1;
    ScreenY <<= 12;

    lowest_slot = 0;
    for (int j = 0; j < LRot; j++)
    {
        for (int i = 0; i < WRot; i++)
        {
            int temp =
                LevelGenerator::GridTab[ZRot + j][XRot + i].numUsedSlots - 1;
            if (lowest_slot < temp)
            {
                lowest_slot = temp;
            }
        }
    }

    last_model = -1;
    for (int i = 0; i < 4; i++)
    {
        if (Models[i].index != -1)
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
                LevelGenerator::GridCellHeight * 0x1000;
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
 * Interpolates the cursor and editor-camera positions, advances an active
 * move, and transforms each visible cursor model into world space.
 *
 * Address:   0x800864D0
 * Cursor::Update(void)
 */
void Cursor::Update()
{
    Angle = (StartAngle + (((TargetAngle - StartAngle) * Gradient) >> 2)) &
            0xfff;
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

    if (Gradient < 4)
    {
        WireframeCollidingPieces(true);
        Gradient++;
        if (Gradient == 4)
        {
            NewLocation = true;
        }
    }

    for (int i = 0; i < 4; i++)
    {
        if (Models[i].index != -1)
        {
            Models[i].ScreenX =
                ScreenX +
                (Models[i].X * EditorCosine(Angle) -
                 Models[i].Z * EditorSine(Angle)) *
                    LevelGenerator::GridCellWidth;
            Models[i].ScreenZ =
                ScreenZ +
                (Models[i].X * EditorSine(Angle) +
                 Models[i].Z * EditorCosine(Angle)) *
                    LevelGenerator::GridCellWidth;

            Models[i].item.Position.vx = Models[i].ScreenX;
            Models[i].item.Position.vy = Models[i].ScreenY;
            Models[i].item.Position.vz = Models[i].ScreenZ;
            Models[i].item.Angles.vy = 0x1000 - Angle;
        }
    }
}

/**
 * Draws the cursor's first piece model; a pool piece (source flag 8) is drawn
 * semi-transparent.
 *
 * Address:   0x8008673C
 * Cursor::Draw(void)
 */
void Cursor::Draw()
{
    int idx = Models[0].index;
    unsigned int flags = Ed->SourceModelTab[idx].flags;
    const int isPool = (flags & PiecePool) != 0;
    if (isPool)
        Ed->SourceModelTab[idx].SetTransparency(true);
    M3d_Render(&Models[0]);
    if (isPool)
        Ed->SourceModelTab[Models[0].index].SetTransparency(false);
}

/**
 * Places the cursor's current piece into the park at the cursor footprint.
 * Placement fails when too few demo pieces remain (a piece with more than
 * 36 faces costs two), the piece is the not-in-demo piece, the stack would
 * rise above slot 4, the footprint cells are not all at the same height or
 * already hold a model in that slot, a pool piece would sit above ground
 * level, or the piece's pool edges do not join those of the neighbouring
 * pieces.  On success the model is added, the grid cell heights are raised
 * (every footprint cell for a piece using its full model height), and the cost is deducted.
 *
 * Address:   0x800867D4
 * Cursor::Stamp(void)
 *
 * @return 1 when the piece was placed, or 0 when placement is invalid.
 */
bool Cursor::Stamp()
{
    int num_faces;
    int cost;
    int slot;
    int top_slot;
    int this_slot;
    int link1;
    EditorOutModel *mod;

    num_faces = Ed->SourceModelTab[Models[0].index].mModel->NumFaces;
    cost = 1;
    if (num_faces >= DoubleCostMinFaces)
    {
        cost = 2;
    }

    if (PiecesRemaining < cost)
    {
        return 0;
    }

    if (Models[0].index == NotInDemoPiece)
    {
        return 0;
    }

    slot = LevelGenerator::GridTab[ZRot][XRot].numUsedSlots - 1;
    if ((Ed->SourceModelTab[Models[0].index].flags & PieceUseModelHeight) != 0)
    {
        top_slot = slot + Models[0].H;
    }
    else
    {
        top_slot = slot;
    }

    if (top_slot >= 5)
    {
        return 0;
    }

    for (int z = ZRot; z < ZRot + LRot; z++)
    {
        for (int x = XRot; x < XRot + WRot; x++)
        {
            if (LevelGenerator::GridTab[z][x].numUsedSlots - 1 != slot)
            {
                return 0;
            }
            if (Ed->OutModelMap[z][x].modelInSlot[slot] != 0)
            {
                return 0;
            }
        }
    }

    this_slot = Models[0].YRot + slot;
    if ((Ed->SourceModelTab[Models[0].index].flags & PiecePool) != 0 &&
        this_slot > 0)
    {
        return 0;
    }

    if (XRot > 0)
    {
        mod = Ed->OutModelMap[ZRot][XRot - 1].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, 2, Rot);
            if (ComparePoolLinks(
                    link1,
                    GetPoolLink(
                        mod->SourceModel->mIndex, 0, mod->Rot)) == 0)
            {
                return 0;
            }
        }
    }

    if (XRot + WRot < GridSize)
    {
        mod = Ed->OutModelMap[ZRot][XRot + WRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, 0, Rot);
            if (ComparePoolLinks(
                    link1,
                    GetPoolLink(
                        mod->SourceModel->mIndex, 2, mod->Rot)) == 0)
            {
                return 0;
            }
        }
    }

    if (ZRot > 0)
    {
        mod = Ed->OutModelMap[ZRot - 1][XRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, 1, Rot);
            if (ComparePoolLinks(
                    link1,
                    GetPoolLink(
                        mod->SourceModel->mIndex, 3, mod->Rot)) == 0)
            {
                return 0;
            }
        }
    }

    if (ZRot + LRot < GridSize)
    {
        mod = Ed->OutModelMap[ZRot + LRot][XRot].modelInSlot[this_slot];
        if (mod != 0)
        {
            link1 = GetPoolLink(Models[0].index, 3, Rot);
            if (ComparePoolLinks(
                    link1,
                    GetPoolLink(
                        mod->SourceModel->mIndex, 1, mod->Rot)) == 0)
            {
                return 0;
            }
        }
    }

    Ed->AddModel(XRot, ZRot, this_slot, Rot, Models[0].index);

    if (LevelGenerator::GridTab[ZRot][XRot].numUsedSlots <= this_slot)
    {
        LevelGenerator::GridTab[ZRot][XRot].numUsedSlots =
            Models[0].H + this_slot;
    }

    if ((Ed->SourceModelTab[Models[0].index].flags & PieceUseModelHeight) != 0)
    {
        for (int z = ZRot; z < ZRot + LRot; z++)
        {
            for (int x = XRot; x < XRot + WRot; x++)
            {
                LevelGenerator::GridTab[z][x].numUsedSlots =
                    Models[0].H + this_slot + 1;
                for (int s = 1; s < Models[0].H + 1; s++)
                {
                    LevelGenerator::GridTab[z][x].modelIndex[this_slot + s] = -1;
                }
            }
        }
    }

    PiecesRemaining -= cost;
    return 1;

}

/**
 * Removes models under the cursor footprint and refunds their demo-piece cost.
 *
 * Address:   0x80086DCC
 * Cursor::Remove(void)
 *
 * @return 1 when at least one model was removed, otherwise 0.
 */
bool Cursor::Remove()
{
    bool successful_remove = 0;
    int lowest_removal_slot = 0;
    struct EditorInModel *in_model;

    int cursor_z = ZRot;
    if (cursor_z < cursor_z + LRot)
    {
        do
        {
            int cursor_x = XRot;
            if (cursor_x < cursor_x + WRot)
            {
                do
                {
                    bool result = Ed->RemoveModelFromMap(
                        cursor_x, cursor_z, &lowest_removal_slot,
                        &in_model);
                    if (result != 0)
                    {
                        successful_remove = 1;
                    }

                    int cost = 1;
                    int source_index = in_model->mIndex;
                    LevelGenerator *generator = Ed;
                    int num_faces = generator->SourceModelTab[source_index]
                                        .mModel->NumFaces;
                    if (num_faces >= DoubleCostMinFaces)
                    {
                        cost = 2;
                    }
                    if (result != 0)
                    {
                        PiecesRemaining += cost;
                    }
                    cursor_x++;
                } while (cursor_x < XRot + WRot);
            }
            cursor_z++;
        } while (cursor_z < ZRot + LRot);
    }

    Move(X, Y, Z);
    return successful_remove;
}

/**
 * Applies or removes wireframe visibility on every placed model beneath the
 * cursor footprint, including models stacked in higher occupancy slots.
 *
 * Address:   0x80086F10
 * Cursor::WireframeCollidingPieces(bool)
 *
 * @param wireframe_on Whether intersecting models should be wireframed.
 */
void Cursor::WireframeCollidingPieces(bool wireframe_on)
{
    int ztop = ZRot;
    if (ztop < 0)
    {
        ztop = 0;
    }

    int zbottom = (ZRot + LRot > GridSize)
                      ? GridSize
                      : ZRot + LRot;

    int xleft = XRot;
    if (xleft < 0)
    {
        xleft = 0;
    }

    int xright = (XRot + WRot > GridSize)
                     ? GridSize
                     : XRot + WRot;

    int highest_slot = 0;
    for (int z = ztop; z < zbottom; z++)
    {
        for (int x = xleft; x < xright; x++)
        {
            int cell_highest = LevelGenerator::GridTab[z][x].numUsedSlots - 1;
            if (highest_slot < cell_highest)
            {
                highest_slot = cell_highest;
            }
        }
    }

    for (int slot = 0; slot < highest_slot + 1; slot++)
    {
        for (int z = ztop; z < zbottom; z++)
        {
            for (int x = xleft; x < xright; x++)
            {
                EditorOutModel *das_model =
                    Ed->OutModelMap[z][x].modelInSlot[slot];

                if (das_model != 0 &&
                    (das_model->SourceModel->flags & PieceUseModelHeight) == 0)
                {
                    Ed->UnhideFaces(das_model, wireframe_on);

                    if (wireframe_on)
                    {
                        das_model->TargetModel->Flags |= 0x400;
                    }
                    else
                    {
                        das_model->TargetModel->Flags &=
                            ~0x420;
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
 * Address:   0x800871AC
 * Cursor::PushbackPieces(bool)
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

    {
        int i = 0;
        int last_blocked = 0;
        if (LatestModel > 0)
        {
            do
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

                i++;
            } while (i < LatestModel);
        }

        {
            int i = 0;
            bool reversePushback = !draw_back;
            if (LatestModel > 0)
            {
                EditorOutModel **modelSlot = SortList;
                do
                {
                    EditorOutModel *model = *modelSlot;
                    bool draw_it = i <= last_blocked ? draw_back : reversePushback;

                    if (draw_it)
                    {
                        if ((model->TargetModel->Flags & SModel_KeepFloorHidden) == 0)
                        {
                            model->TargetModel->Flags &= ~SModel_Hidden;
                        }
                    }
                    else
                    {
                        model->TargetModel->Flags |= SModel_Hidden;
                    }

                    i++;
                    modelSlot++;
                } while (i < LatestModel);
            }

            Ed->HideWalls(reversePushback);
        }
    }
}

/**
 * Inserts a placed model into the cursor's sort list, which runs from
 * farthest to nearest along the camera's grid direction.  The model goes
 * in front of the first entry that does not lie wholly beyond it, and the
 * later entries each move down one place.
 *
 * Address:   0x80087390
 * Cursor::AddSortModel(EditorOutModel *)
 *
 * @param new_model  Model to insert into the camera-relative sort order.
 */
void Cursor::AddSortModel(struct EditorOutModel *new_model)
{
    EditorOutModel *temp;
    int i;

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
 * Build the cursor's sorted model list from the two editor model chains.
 *
 * Address:   0x800874D8
 * Cursor::SortModels(void)
 *
 */
void Cursor::SortModels()
{
    int val1 = CamVect.vx;
    CameraDirX = 0;
    if (val1 < 0)
    {
        CameraDirX = -1;
    }
    else if (val1 > 0)
    {
        CameraDirX = 1;
    }

    int val2 = CamVect.vz;
    CameraDirZ = 0;
    if (val2 < 0)
    {
        CameraDirZ = 1;
    }
    else if (val2 > 0)
    {
        CameraDirZ = -1;
    }

    LatestModel = 0;

    int list;
    for (list = 0; list < 2; list++)
    {
        LevelGenerator *generator = Ed;
        EditorOutModel *model;
        if (list == 0)
        {
            model = generator->OutModelList;
        }
        else
        {
            model = generator->FloorModelList;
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
 * Address:   0x800875A8
 * Cursor::SetCameraTargetVector(SVector)
 *
 * @param camera  New camera-target direction vector.
 */
void Cursor::SetCameraTargetVector(SVector camera)
{
    CamVect = camera;
}

/** Unused PSX model verification messages found in the demo. */
static const char verifyPsx[] = "\nVERIFYING PSX\n\n";
static const char itemCount[] = "number of items: %d\n";
static const char itemAddress[] =
    "Item %d at: %x, next at %x, diff is %d\n";
static const char modelCount[] = "\nnumber of models: %d\n";
static const char modelAddress[] =
    "model %d: supposedly at %x, actually at %x\n";
static const char modelDimensions[] =
    "   NumVertices %d, NumNormals %d, NumFaces %d\n";
static const char modelBox[] =
    "   Box: [%d,%d],[%d,%d],[%d,%d]\n";
static const char zonesOkay[] = "Zones packet seems OK\n";
static const char zonesIncorrect[] = "Zones packet incorrect\n";
static const char terminatorOkay[] = "Terminator packet seems OK\n";
static const char terminatorIncorrect[] =
    "Terminator packet incorrect\n";

/** The editor retains these face labels in small data. The diagnostic code is absent. */
static char versionFormat[] = "version: %x\n";
static char faceFormat[] = "      face %d: ";
static char texturedLabel[] = "textured ";
static char litLabel[] = "lit ";
static char tiledLabel[] = "tiled ";
static char endOfLine[] = "\n";
