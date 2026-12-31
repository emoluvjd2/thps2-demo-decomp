// The park editor's screen, defined in LEVELEDITOR.cpp.
#ifndef LEVELEDITOR_INC_H
#define LEVELEDITOR_INC_H

#include "TYPES.h"
#include "EDITORINMODEL.h"
#include "EDITORGLOBAL.h"
#include "CBODY.h"
#include "CCAMERA.h"
#include "CVECTOR.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "LEVELGENERATOR.h"
#include "MENU.h"
#include "RELOC.h"
#include "SCENE.h"
#include "SVIEWPORT.h"
#include <LIBGTE.H>

struct Cursor;
struct EditorCamera;
struct PromptScreenElement;
struct SelectManager;

/** Menus of the park editor. */
enum EnumMenuState {
    NOTHING = 0,
    MAIN = 1,
    SAVE = 2,
    LOAD = 3,
    /** The player leaves the editor. */
    DONE = 4,
    SET_THEME = 5,
    NEW_PARK = 6,
    VERIFY_CHOICE = 7,
    SAVE_PC_MENU = 8,
    SAVE_PC = 9,
    LOAD_PC = 10
};

/** Choices of the editor's main menu. */
enum EMainMenuChoice {
    SELECT_QUIT = 0,
    SELECT_SAVE = 1,
    SELECT_CONTINUE = 2,
    SELECT_LOAD = 3,
    SELECT_PLAY = 4,
    SELECT_PLAY_2P = 5,
    SELECT_THEME = 6,
    SELECT_NEW_PARK = 7,
    SELECT_ACCESS_CD = 8
};

/** Choices of the menu that saves a park on the programmers' PC. */
enum EPCMenuChoice { PC_SAVE = 0, PC_LOAD = 1 };

/** Answers to a question. */
enum EAnswer { SELECT_YES = 0, SELECT_NO = 1 };

/** Directions in the park, as Cursor::Move takes them. */
enum EDirection {
    DIRECTION_NONE = -1,
    DIRECTION_RIGHT = 0, // +X
    DIRECTION_UP = 1,    // -Z
    DIRECTION_LEFT = 2,  // -X
    DIRECTION_DOWN = 3   // +Z
};

/** A park editing session with its menu, piece selection and viewport. */
struct LevelEditor
{
    /** Build the park the player is working on. */
    LevelEditor();
    /** Throw away the level and the parts of the editor. */
    ~LevelEditor();
    /** Draw the park, the cursor and the menus. */
    void Draw();
    /** Advance the editor and report whether the player leaves it. */
    bool Update();
    /** Give the park another theme and build it again at once. */
    void ChangeTheme(Sint32 theme);
    /** Handle the buttons while a piece is placed. */
    void HandleInput();
    /** Return how much memory the park can still use. */
    static Sint32 GetAvailableMemory();
    /** Does nothing. */
    void CheckResources();
    /** Start without menus. */
    void CreateMenu();
    /** Run the open menu. */
    void UpdateMenu();
    /** Theme that a menu asks for; NoTheme keeps the theme. */
    Sint32 NewTheme;
    MapInfo mMapInfo;
    Uint32 *mpLoadBuffer;
    Uint32 *mpSaveBuffer;
    /** Size that a menu asks for. */
    Sint32 mNewMapIndex;
    TextMenuWrapper *Wrapper;
    EnumMenuState MenuState;
    EnumMenuState LastMenuState;
    char SaveName[14];
    bool DidLoad;
    SelectManager *PieceManager;
    LevelGenerator *Gen;
    Item *pItemList;
    EditorCamera *mCamera;
    Cursor *mCursor;
    SViewport mViewPort;
    /** Vertical blanks counted at the last frame; the next frame waits for two more. */
    Sint32 mTime;
    /** Region of the generated level. */
    Sint32 mRegion;
    /** Frames until the cursor moves again while a direction is held. */
    Sint32 mPadWait;
};

/** The pieces the player can choose from, and the button prompts. */
struct SelectManager
{
    /** The button prompts. */
    enum EPrompt { PROMPT_VIEW = 0, PROMPT_PIECE = 1, PROMPT_PLACE = 2, PROMPT_ERASE = 3, PromptCount = 4 };

    enum {
        /** Height of the bar in pixels. */
        BAR_HEIGHT = 159,
        /** Width of the bar, its place on the screen, and one off the right edge. */
        BAR_WIDTH = 6,
        BAR_TOP = 55,
        BAR_LEFT = 485,
        BAR_HIDDEN_LEFT = 545
    };

    enum {
        /** Places of the prompts while they are shown and hidden. */
        PromptShownY = 215,
        PromptHiddenY = 251,
        /** Value of Piece before one is selected. */
        NoSelectedPiece = -1
    };

    /** Count the pieces and lay out the windows, the prompts and the bar. */
    SelectManager();
    /** Throw away the font, the pictures and the prompts. */
    ~SelectManager();
    /** Draw the windows, the prompts and the bar. */
    void Draw();
    /** Slide them toward their places. */
    void Update();
    /** Select a piece and write its number and name. */
    void SetPiece(Sint32 piece);
    /** Move the piece selection within the category. */
    void ChangePiece(Sint32 dir);
    /** Whether a piece fits into the park. */
    bool IsPieceUsable(Sint32 piece);
    /** Select a category and the piece last used in it. */
    void SetCategory(Sint32 category);
    /** Step to another category. */
    void ChangeCategory(Sint32 dir);
    /** Open or hide the selector menu. */
    void SetMenuState(bool turn_on);
    /** Return the number the selected piece has in the theme. */
    Sint32 GetPieceIndex();
    /** Change the size and the theme, which NoTheme keeps. */
    void SetTheme(Sint32 theme, Sint32 gridSizeIndex);
    /** Set how much memory a park can take. */
    void SetMaxAvailableMemory();

    /** Place of the two windows, and where they slide to. */
    Sint32 WindowTop;
    Sint32 WindowTarget;
    Sint32 WindowHeight;
    Sint32 WindowMidpoint;
    /** The two lines of each window; only two of the piece's four are used. */
    char CatString[2][40];
    Sint32 CatStringX[2];
    Sint32 CatStringY[2];
    char PieceString[4][40];
    Sint32 PieceStringX[4];
    Sint32 PieceStringY[4];
    Sprite2 *LeftButton;
    Sint32 LeftX;
    Sprite2 *RightButton;
    Sint32 RightX;
    PromptScreenElement *PromptItem[PromptCount];
    Sint32 Theme;
    Sint32 mGridSizeIndex;
    Sint32 Category;
    Sint32 Piece;
    /** Nothing uses these two. */
    Sprite2 *GridSprt;
    Sprite2 *IconSprt[256];
    Sint32 NumPieces;
    Sint32 NumCategories;
    Sint32 FirstPieceInCategory;
    Sint32 NumPiecesInCategory;
    /** The piece selected before, which nothing uses, and a count until the next can be. */
    Sint32 PieceToUnpack;
    Uint8 UnpackCount;
    Font TheFont;
    Font PromptFont;
    /** The bar that shows how full the park is. */
    Sint32 mBarCurrentX;
    Sint32 mBarTargetX;
    Sint32 mMaxAvailableMemory;
};

/** Editor view and target, with quarter-turn controls. */
struct EditorCamera
{
    /** Construct the camera with its tripod and target. */
    EditorCamera();
    /** Set the point the camera looks at. */
    void SetTarget(Sint32 x, Sint32 y, Sint32 z);
    /** Change to the next view. */
    void SwitchType();
    /** Begin the next quarter turn. */
    void Rotate();
    /** Update the rotation, the tripod and the focus. */
    void Update();
    /** Turn direction buttons into directions in the park. */
    Sint32 TranslatePress(Sint32 press);
    /** Return the way from the camera to its target once it has turned, in whole units. */
    SVector GetCameraTargetVector();
    /** Destroy the camera with its tripod and target. */
    ~EditorCamera();
    /** Views in the order selected by SwitchType. */
    typedef enum {
        ABOVE = 0,
        ISOMETRIC = 1,
        PERSPECTIVE = 2,
        HIGH_ABOVE = 3,
    } ViewType;
    ViewType Type;
    Sint32 Rot;
    Sint32 TargetRot;
    Sint32 Change;
    CBody *CamTri;
    CCamera *Camera;
    CVector Tripod;
    CBody *Target;
};

/** One piece model shown by the placement cursor, with its grid placement. */
struct CursorModel
{
    Item item;
    Sint32 index;
    Sint32 rot;
    Sint32 XRot;
    Sint32 YRot;
    Sint32 ZRot;
    Sint32 WRot;
    Sint32 HRot;
    Sint32 LRot;
    Sint32 X;
    Sint32 Y;
    Sint32 Z;
    Sint32 W;
    Sint32 H;
    Sint32 L;
    /** Slots in which the model can hide faces of the models next to it. */
    Sint32 RealH;
    Sint32 ScreenX;
    Sint32 ScreenY;
    Sint32 ScreenZ;
};

/** The piece the player is about to place, and where it is in the park. */
struct Cursor
{
    enum { MODELS_PER_PIECE = 4, MAX_FLOOR_SQUARES = 8 };

    /** Frames in which the piece makes a step or a turn. */
    enum { MoveFrames = 4 };

    /**
     * Frame and Anim of an item without an animation move it in the drawing order.
     * They are read as signed bytes, so this is -127 and brings a pool to the front.
     */
    enum { PoolDrawOrder = 129 };

    /** Put the cursor in the middle of the park of a level generator. */
    Cursor(LevelGenerator &ed);
    /** The cursor owns nothing. */
    ~Cursor();
    /** Carry a piece. */
    bool SetPiece(Sint32 piece);
    /** Turn the piece by quarters. */
    void Rotate(Sint32 dir);
    /** Move to a square. */
    bool Move(Sint32 x, Sint32 y, Sint32 z);
    /** Move one step in a direction of the park. */
    bool Move(Sint32 dir);
    /** Work out which squares the piece covers. */
    void SetPosition();
    /** Move the piece and the camera's target toward their new places. */
    void Update();
    /** Draw the piece. */
    void Draw();
    /** Place the piece into the park if it fits. */
    bool Stamp();
    /** Remove the highest pieces under the cursor. */
    bool Remove();
    /** Show the pieces in the way as wireframes, or in full again. */
    void WireframeCollidingPieces(bool wireframe_on);
    /** Let the generator sort the models for the direction of the camera. */
    void SortModels();
    /** Show only the models behind the piece, or only those in front of it. */
    void PushbackPieces(bool draw_back);
    /** Store the direction in which the camera looks. */
    void SetCameraTargetVector(SVector camera);
    /** Lay out the squares that are drawn under the piece. */
    void SetupBaseIndicator();
    /** Draw them in red. */
    void DrawBaseIndicator();

    /** The piece, and the floor on top of one that raises the floor. The rest is not used. */
    CursorModel Models[MODELS_PER_PIECE];
    Sint32 Piece;
    /** Quarter turns, and the squares and slots the turned piece covers. */
    Sint32 Rot;
    Sint32 XRot;
    Sint32 YRot;
    Sint32 ZRot;
    Sint32 WRot;
    Sint32 HRot;
    Sint32 LRot;
    /** Square of the cursor, and the size of the piece before it is turned. */
    Sint32 X;
    Sint32 Y;
    Sint32 Z;
    Sint32 W;
    Sint32 H;
    Sint32 L;
    Sint32 RealH;
    /** Start and end of the present move or turn. */
    Sint32 StartAngle;
    Sint32 TargetAngle;
    Sint32 StartScreenX;
    Sint32 StartScreenZ;
    Sint32 TargetScreenX;
    Sint32 TargetScreenZ;
    /** Quarters of the move that are done. */
    Sint32 Gradient;
    bool NewLocation;
    Sint32 CameraX;
    Sint32 CameraZ;
    Sint32 StartCameraX;
    Sint32 StartCameraZ;
    Sint32 TargetCameraX;
    Sint32 TargetCameraZ;
    Sint32 CameraDirX;
    Sint32 CameraDirZ;
    Sint32 Angle;
    Sint32 ScreenX;
    Sint32 ScreenY;
    Sint32 ScreenZ;
    LevelGenerator *Ed;
    SVector CamVect;
    bool mShowBase;
    Item mBaseTile[MAX_FLOOR_SQUARES][MAX_FLOOR_SQUARES];
};

/** Run the park editor until the player leaves it. */
void LevelEditor_Main(void);
/** Print the items, models and packets of a generated level. */
void CheckGeneratedPSX(Uint32 *psx);

/** Tell the main program what this code module offers. */
void EdMod_InitModule(reloc_mod *pModule);
/** Run the park editor for the main program. */
void EdMod_LaunchEditor(const Uint32 *p_in, Uint32 *p_out);
/** Build the level to skate in from the player's park. */
void EdMod_GeneratePark(const Uint32 *p_in, Uint32 *p_out);
/** Throw the level that was made from the park away. */
void EdMod_UnloadPark(const Uint32 *p_in, Uint32 *p_out);
#endif // LEVELEDITOR_INC_H
