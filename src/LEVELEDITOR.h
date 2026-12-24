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
    Sint32 NewTheme;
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
    Sint32 mTime;
    Sint32 mRegion;
    Sint32 mPadWait;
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
    void SetPiece(Sint32 piece);
    /** Move the piece selection within the active category. */
    void ChangePiece(Sint32 direction);
    /** Select a category and its first piece. */
    void SetCategory(Sint32 category);
    /** Move the category selection with wrapping. */
    void ChangeCategory(Sint32 direction);
    /** Open or hide the selector menu. */
    void SetMenuState(bool turnOn);
    /** Return the active piece index for the current theme and category. */
    Sint32 GetPieceIndex();
    /** Store the active editor theme. */
    void SetTheme(Sint32 theme);
    ~SelectManager();
#endif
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
    struct ScreenElement *PromptItem[4];
    Sint32 Theme;
    Sint32 Category;
    Sint32 Piece;
    Sprite2 *GridSprt;
    Sprite2 *IconSprt[256];
    Sint32 NumPieces;
    Sint32 NumCategories;
    Sint32 FirstPieceInCategory;
    Sint32 NumPiecesInCategory;
    Sint32 PieceToUnpack;
    Uint8 UnpackCount;
    Font TheFont;
    Font PromptFont;
};

/** Editor view and target, with quarter-turn controls. */
struct EditorCamera : CClass {
#ifdef __cplusplus
    /** Constructs the editor camera and its owned runtime bodies. */
    EditorCamera();
    /** Stores the editor camera's target position. */
    void SetTarget(Sint32 x, Sint32 y, Sint32 z);
    /** Advances to the next editor camera view type. */
    void SwitchType();
    /** Begins the next editor camera quarter-turn. */
    void Rotate();
    /** Updates the editor camera's rotation, tripod, and focus. */
    void Update();
    /** Maps a directional press into camera-relative space. */
    Sint32 TranslatePress(Sint32 press);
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
    Sint32 Rot;
    Sint32 TargetRot;
    Sint32 Change;
    CBody *CamTri;
    CCamera *Camera;
    struct CVector Tripod;
    CBody *Target;
};

/** One piece model shown by the placement cursor, with its grid placement. */
struct CursorModel {
    struct Item item;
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
    Sint32 ScreenX;
    Sint32 ScreenY;
    Sint32 ScreenZ;
};

/**
 * Tracks the placement preview, its footprint and drawing order, and the
 * cursor and camera positions during a move or rotation.
 */
struct Cursor : CClass {
    CursorModel Models[4];
    EditorOutModel *SortList[1200];
    Sint32 LatestModel;
    Sint8 CameraDirX;
    Sint8 CameraDirZ;
    bool ResortGrid;
    Sint32 Piece;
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

    Cursor(LevelGenerator &ed);
    ~Cursor();
    bool SetPiece(Sint32 piece);
    void Rotate(Sint32 dir);
    bool Move(Sint32 x, Sint32 y, Sint32 z);
    bool Move(Sint32 dir);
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
extern Sint32 GenerateThemeNumber;

/** Remaining budget for placing pieces in a demo park. */
extern Sint32 PiecesRemaining;

/** Runs the interactive level editor until the user exits it. */
void LevelEditor_Main(void);

#endif // LEVELEDITOR_INC_H
