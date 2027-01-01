// The park editor's screen, defined in LEVELEDITOR.cpp.
#ifndef LEVELEDITOR_INC_H
#define LEVELEDITOR_INC_H

#include "TYPES.h"
#include "globals.h"
#include "CBODY.h"
#include "CCAMERA.h"
#include "DBAPI.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "LEVELGENERATOR.h"
#include "SVIEWPORT.h"
#include "GENERATELEVEL.h"

/** Menus of the park editor. */
enum EnumMenuState {
    NOTHING = 0,
    MAIN = 1,
    SAVE = 2,
    LOAD = 3,
    DONE = 4,
    SET_THEME = 5,
    VERIFY_CHOICE = 6,
};

/** Directions in the park, as Cursor::Move takes them. */
enum EDirection {
    DIRECTION_NONE = -1,
    DIRECTION_RIGHT = 0, // +X
    DIRECTION_UP = 1,    // -Z
    DIRECTION_LEFT = 2,  // -X
    DIRECTION_DOWN = 3   // +Z
};

/** A park editing session with its menu, piece selection and viewport. */
struct LevelEditor : CClass
{
    /** Construct an editing session with its camera, cursor and piece selection. */
    LevelEditor();
    /** Destroy the session with the parts that it owns. */
    ~LevelEditor();
    /** Draw the park, the cursor and the menus. */
    void Draw();
    /** Advance the editor and report whether the player leaves it. */
    bool Update();
    /** Handle the buttons while a piece is placed. */
    void HandleInput();
    /** Start without menus. */
    void CreateMenu();
    /** Run the open menu. */
    void UpdateMenu();
    Sint32 NewTheme;
    struct TextMenuWrapper *Wrapper;
    EnumMenuState MenuState;
    EnumMenuState LastMenuState;
    char SaveName[14];
    bool DidLoad;
    struct SelectManager *PieceManager;
    LevelGenerator *Gen;
    Item *pItemList;
    struct EditorCamera *mCamera;
    struct Cursor *mCursor;
    SViewport mViewPort;
    Sint32 mTime;
    Sint32 mRegion;
    Sint32 mPadWait;
};

/** Piece palette for the current theme and category. */
struct SelectManager : CClass
{
    /** The button prompts. */
    enum EPrompt { PROMPT_VIEW = 0, PROMPT_PIECE = 1, PROMPT_PLACE = 2, PROMPT_ERASE = 3, NUM_PROMPTS = 4 };

    enum {
        /** Places of the prompts while they are shown and hidden, counted from MenuTop. */
        PromptShownY = SCREENHEIGHT - 25,
        PromptHiddenY = SCREENHEIGHT + 11,
        /** Where the prompts start, below the screen, also counted from MenuTop. The number was not changed for PAL. The name is a best guess. */
        PromptStartY = 260,
        /** Frames in which the note about a piece that the demo lacks blinks once, and those without it. */
        BlinkPeriod = 48,
        BlinkHidden = 12,
        /** Value of Piece before one is selected. */
        NoSelectedPiece = -1
    };

    /** Construct the piece selection. */
    SelectManager();
    /** Draw the piece selection. */
    void Draw();
    /** Advance the movement of the menu, the prompts and the text for the points that are left. */
    void Update();
    /** Select a piece and write its number and name. */
    void SetPiece(Sint32 piece);
    /** Move the piece selection within the category. */
    void ChangePiece(Sint32 dir);
    /** Select a category and the piece last used in it. */
    void SetCategory(Sint32 category);
    /** Step to another category. */
    void ChangeCategory(Sint32 dir);
    /** Open or hide the selector menu. */
    void SetMenuState(bool turn_on);
    /** Return the number the selected piece has in the theme. */
    Sint32 GetPieceIndex();
    /** Store the active editor theme. */
    void SetTheme(Sint32 theme);
    /** Unload the font and delete the arrows and prompts. */
    ~SelectManager();
    Sint32 WindowTop;
    Sint32 WindowTarget;
    Sint32 WindowHeight;
    Sint32 WindowMidpoint;
    char CatString[2][40];
    Sint32 CatStringX[2];
    Sint32 CatStringY[2];
    char PieceString[4][40];
    Sint32 PieceStringX[4];
    Sint32 PieceStringY[4];
    Sint32 OldPiecesRemaining;
    Sint32 Blink;
    bool NotInDemo;
    Sprite2 *LeftButton;
    Sint32 LeftX;
    Sprite2 *RightButton;
    Sint32 RightX;
    struct ScreenElement *PromptItem[NUM_PROMPTS];
    Sint32 Theme;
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
};

/** Editor view and target, with quarter-turn controls. */
struct EditorCamera : CClass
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
    /** Quarter turns, 0 to 3. */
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
    Sint32 ScreenX;
    Sint32 ScreenY;
    Sint32 ScreenZ;
};

/**
 * Tracks the placement preview, its footprint and drawing order, and the
 * cursor and camera positions during a move or rotation.
 */
struct Cursor : CClass
{
    /** Frames in which the piece makes a step or a turn. */
    enum { MoveFrames = 4 };
    /** The piece, and the floor on top of one that raises the floor. The rest is not used. */
    enum { MODELS_PER_PIECE = 4 };

    CursorModel Models[MODELS_PER_PIECE];
    EditorOutModel *SortList[1200];
    Sint32 LatestModel;
    Sint8 CameraDirX;
    Sint8 CameraDirZ;
    bool ResortGrid;
    Sint32 Piece;
    /** Quarter turns, 0 to 3. */
    Sint32 Rot;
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
    Sint32 StartAngle;
    Sint32 TargetAngle;
    Sint32 StartScreenX;
    Sint32 StartScreenZ;
    Sint32 TargetScreenX;
    Sint32 TargetScreenZ;
    Sint32 Gradient;
    bool NewLocation;
    Sint32 CameraX;
    Sint32 CameraZ;
    Sint32 StartCameraX;
    Sint32 StartCameraZ;
    Sint32 TargetCameraX;
    Sint32 TargetCameraZ;
    Sint32 Angle;
    Sint32 ScreenX;
    Sint32 ScreenY;
    Sint32 ScreenZ;
    LevelGenerator *Ed;
    SVector CamVect;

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
    /** Work out which squares the piece covers and where its models are drawn. */
    void SetPosition();
    /** Move the piece and the camera's target toward their new places. */
    void Update();
    /** Draw the piece. */
    void Draw();
    /** Place the piece into the park if it fits, and report whether it did. */
    bool Stamp();
    /** Remove the models under the cursor and report whether there were any. */
    bool Remove();
    /** Show the models under the cursor as wireframes, or in full again. */
    void WireframeCollidingPieces(bool wireframe_on);
    /** Show only the models behind the piece, or only those in front of it. */
    void PushbackPieces(bool draw_back);
    /** Put a model into its place in the drawing order. */
    void AddSortModel(EditorOutModel *new_model);
    /** Sort all models of the park for the present view. */
    void SortModels();
    /** Store the direction in which the camera looks. */
    void SetCameraTargetVector(SVector camera);
};

/** Theme of the park, from 0. */
extern Sint32 GenerateThemeNumber;

/** Points left to place pieces with. */
extern Sint32 PiecesRemaining;

/** Run the park editor until the player leaves it. */
void LevelEditor_Main(void);

#endif // LEVELEDITOR_INC_H
