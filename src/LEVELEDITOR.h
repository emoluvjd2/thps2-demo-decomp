// Level-editor classes and entry point, defined in LEVELEDITOR.cpp.
#ifndef LEVELEDITOR_INC_H
#define LEVELEDITOR_INC_H

#include "TYPES.h"
#include "globals.h"
#include "CBODY.h"
#include "CCAMERA.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "LEVELGENERATOR.h"

#include "SVIEWPORT.h"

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

/** A park editing session with its menu, piece selection and viewport. */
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
    s32 NewTheme;
    struct TextMenuWrapper *Wrapper;
    enum EnumMenuState MenuState;
    enum EnumMenuState LastMenuState;
    char SaveName[14];
    bool DidLoad;
    struct SelectManager *PieceManager;
    LevelGenerator *Gen;
    struct Item *pItemList;
    struct EditorCamera *mCamera;
    struct Cursor *mCursor;
    struct SViewport mViewPort;
    s32 mTime;
    s32 mRegion;
    s32 mPadWait;
};

/** Piece palette for the current theme and category. */
struct SelectManager : CClass {
#ifdef __cplusplus
    /** Constructs the editor's piece-selection menu. */
    SelectManager();
    /** Draws the editor piece-selection menu. */
    void Draw();
    /** Advances selector animation, prompts, and remaining-piece text. */
    void Update();
    /** Select and refresh one editor piece. */
    void SetPiece(s32 piece);
    /** Move the piece selection within the active category. */
    void ChangePiece(s32 direction);
    /** Select a category and its first piece. */
    void SetCategory(s32 category);
    /** Move the category selection with wrapping. */
    void ChangeCategory(s32 direction);
    /** Open or hide the selector menu. */
    void SetMenuState(bool turnOn);
    /** Return the active piece index for the current theme and category. */
    s32 GetPieceIndex();
    /** Store the active editor theme. */
    void SetTheme(s32 theme);
    ~SelectManager();
#endif
    s32 WindowTop;
    s32 WindowTarget;
    s32 WindowHeight;
    s32 WindowMidpoint;
    char CatString[2][40];
    s32 CatStringX[2];
    s32 CatStringY[2];
    char PieceString[4][40];
    s32 PieceStringX[4];
    s32 PieceStringY[4];
    s32 OldPiecesRemaining;
    s32 Blink;
    bool NotInDemo;
    Sprite2 *LeftButton;
    s32 LeftX;
    Sprite2 *RightButton;
    s32 RightX;
    struct ScreenElement *PromptItem[4];
    s32 Theme;
    s32 Category;
    s32 Piece;
    Sprite2 *GridSprt;
    Sprite2 *IconSprt[256];
    s32 NumPieces;
    s32 NumCategories;
    s32 FirstPieceInCategory;
    s32 NumPiecesInCategory;
    s32 PieceToUnpack;
    u8 UnpackCount;
    Font TheFont;
    Font PromptFont;
};

/** Editor view and target, with quarter-turn controls. */
struct EditorCamera : CClass {
#ifdef __cplusplus
    /** Constructs the editor camera and its owned runtime bodies. */
    EditorCamera();
    /** Stores the editor camera's target position. */
    void SetTarget(s32 x, s32 y, s32 z);
    /** Advances to the next editor camera view type. */
    void SwitchType();
    /** Begins the next editor camera quarter-turn. */
    void Rotate();
    /** Updates the editor camera's rotation, tripod, and focus. */
    void Update();
    /** Maps a directional press into camera-relative space. */
    s32 TranslatePress(s32 press);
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
    s32 Rot;
    s32 TargetRot;
    s32 Change;
    CBody *CamTri;
    CCamera *Camera;
    struct CVector Tripod;
    CBody *Target;
};

/** One piece model shown by the placement cursor, with its grid placement. */
struct CursorModel {
    struct Item item;
    s32 index;
    s32 rot;
    s32 XRot;
    s32 YRot;
    s32 ZRot;
    s32 WRot;
    s32 HRot;
    s32 LRot;
    s32 X;
    s32 Y;
    s32 Z;
    s32 W;
    s32 H;
    s32 L;
    s32 ScreenX;
    s32 ScreenY;
    s32 ScreenZ;
};

/**
 * Tracks the placement preview, its footprint and drawing order, and the
 * cursor and camera positions during a move or rotation.
 */
struct Cursor : CClass {
    CursorModel Models[4];
    EditorOutModel *SortList[1200];
    s32 LatestModel;
    s8 CameraDirX;
    s8 CameraDirZ;
    bool ResortGrid;
    s32 Piece;
    s32 Rot;
    s32 XRot;
    s32 YRot;
    s32 ZRot;
    s32 WRot;
    s32 HRot;
    s32 LRot;
    s32 X;
    s32 Y;
    s32 Z;
    s32 W;
    s32 H;
    s32 L;
    s32 StartAngle;
    s32 TargetAngle;
    s32 StartScreenX;
    s32 StartScreenZ;
    s32 TargetScreenX;
    s32 TargetScreenZ;
    s32 Gradient;
    bool NewLocation;
    s32 CameraX;
    s32 CameraZ;
    s32 StartCameraX;
    s32 StartCameraZ;
    s32 TargetCameraX;
    s32 TargetCameraZ;
    s32 Angle;
    s32 ScreenX;
    s32 ScreenY;
    s32 ScreenZ;
    LevelGenerator *Ed;
    SVector CamVect;

    Cursor(LevelGenerator &ed);
    ~Cursor();
    bool SetPiece(s32 piece);
    void Rotate(s32 dir);
    bool Move(s32 x, s32 y, s32 z);
    bool Move(s32 dir);
    void SetPosition();
    void Update();
    void Draw();
    bool Stamp();
    bool Remove();
    void WireframeCollidingPieces(bool);
    void PushbackPieces(bool);
    void AddSortModel(EditorOutModel *new_model);
    void SortModels();
    void SetCameraTargetVector(SVector camera);
};

// Globals
#include "GENERATELEVEL.h"

/** Active theme index used while rebuilding a generated level. */
extern s32 GenerateThemeNumber;

/** Remaining budget for placing pieces in a demo park. */
extern s32 PiecesRemaining;

/** Runs the interactive level editor until the user exits it. */
void LevelEditor_Main(void);

#endif // LEVELEDITOR_INC_H
