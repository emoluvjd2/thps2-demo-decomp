// Level-editor classes and entry point, defined in LEVELEDITOR.cpp.
#ifndef LEVELEDITOR_INC_H
#define LEVELEDITOR_INC_H

#include "globals.h"
#include "LEVELEDITOR_STATE.h"
#include "FACEREMOVAL.h"
#include "FONTTOOLS.h"

#include "SVIEWPORT.h"
#include "PDOUBLEBUFFER.h"

struct SDoubleBuffer;
struct SViewport;

/* Level editor classes. */

/** One piece model shown by the placement cursor, with its grid placement. */
struct CursorModel {
    struct Item item;
    int index;
    int rot;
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
    int ScreenX;
    int ScreenY;
    int ScreenZ;
};

/** States in the level editor's pause/menu workflow. */
enum EnumMenuState {
    NOTHING = 0,
    MAIN = 1,
    SAVE = 2,
    LOAD = 3,
    DONE = 4,
    SET_THEME = 5,
    VERIFY_CHOICE = 6,
};

struct LevelEditor : CClass {
#ifdef __cplusplus
    /** Constructs a level-editor session and its owned subsystems. */
    LevelEditor();
    /** Destroys the level editor and its owned subsystems. */
    ~LevelEditor();
    /** Draws the level editor scene and active menus. */
    void Draw();
    /** Advances the editor and reports whether it is leaving. */
    bool Update();
    /** Handles editor controller input. */
    void HandleInput();
    /** Clears the level editor's menu workflow state. */
    void CreateMenu();
    /** Advances the level editor's menus. */
    void UpdateMenu();
#endif
    int NewTheme;
    struct TextMenuWrapper *Wrapper;
    enum EnumMenuState MenuState;
    enum EnumMenuState LastMenuState;
    char SaveName[14];
    bool DidLoad;
    struct SelectManager *PieceManager;
    struct LevelGenerator *Gen;
    struct Item *pItemList;
    struct EditorCamera *mCamera;
    struct Cursor *mCursor;
    struct SViewport mViewPort;
    int mTime;
    int mRegion;
    int mPadWait;
};

struct SelectManager : CClass {
#ifdef __cplusplus
    /** Constructs the editor's piece-selection menu. */
    SelectManager();
    /** Draws the editor piece-selection menu. */
    void Draw();
    /** Advances selector animation, prompts, and remaining-piece text. */
    void Update();
    /** Select and refresh one editor piece. */
    void SetPiece(int piece);
    /** Move the piece selection within the active category. */
    void ChangePiece(int direction);
    /** Select a category and its first piece. */
    void SetCategory(int category);
    /** Move the category selection with wrapping. */
    void ChangeCategory(int direction);
    /** Open or hide the selector menu. */
    void SetMenuState(bool turnOn);
    /** Return the active piece index for the current theme and category. */
    int GetPieceIndex();
    /** Store the active editor theme. */
    void SetTheme(int theme);
    ~SelectManager();
#endif
    int WindowTop;
    int WindowTarget;
    int WindowHeight;
    int WindowMidpoint;
    char CatString[2][40];
    int CatStringX[2];
    int CatStringY[2];
    char PieceString[4][40];
    int PieceStringX[4];
    int PieceStringY[4];
    int OldPiecesRemaining;
    int Blink;
    bool NotInDemo;
    struct Sprite2 *LeftButton;
    int LeftX;
    struct Sprite2 *RightButton;
    int RightX;
    struct ScreenElement (*PromptItem[4]);
    int Theme;
    int Category;
    int Piece;
    struct Sprite2 *GridSprt;
    struct Sprite2 (*IconSprt[256]);
    int NumPieces;
    int NumCategories;
    int FirstPieceInCategory;
    int NumPiecesInCategory;
    int PieceToUnpack;
    unsigned char UnpackCount;
    Font TheFont;
    Font PromptFont;
};

struct EditorCamera : CClass {
#ifdef __cplusplus
    /** Constructs the editor camera and its owned runtime bodies. */
    EditorCamera();
    /** Stores the editor camera's target position. */
    void SetTarget(int x, int y, int z);
    /** Advances to the next editor camera view type. */
    void SwitchType();
    /** Begins the next editor camera quarter-turn. */
    void Rotate();
    /** Updates the editor camera's rotation, tripod, and focus. */
    void Update();
    /** Maps a directional press into camera-relative space. */
    int TranslatePress(int press);
    /** Return the vector from the camera-type offset point to the target, >> 12. */
    SVector GetCameraTargetVector();
    ~EditorCamera();
#endif
    /** Views in the order selected by SwitchType. */
    typedef enum
    {
        ABOVE = 0,
        ISOMETRIC = 1,
        PERSPECTIVE = 2,
        HIGH_ABOVE = 3,
    } ViewType;
    ViewType Type;
    int Rot;
    int TargetRot;
    int Change;
    struct CBody *CamTri;
    struct CCamera *Camera;
    struct CVector Tripod;
    struct CBody *Target;
};

// Globals
#include "GENERATELEVEL.h"
extern int PiecesRemaining;       // 0x800DC180

/** Runs the interactive level editor until the user exits it. */
void LevelEditor_Main(void);

#endif // LEVELEDITOR_INC_H
