// The park editor's screen, defined in LEVELEDITOR.cpp.
#ifndef LEVELEDITOR_INC_H
#define LEVELEDITOR_INC_H

#include "TYPES.h"
#include "EDITORINMODEL.h"
#include "EDITORGLOBAL.h"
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
struct SelectManager;

/** What the memory of the park holds. */
enum EMapState {
    MAP_NONE = 0,
    /** Memory without a park. */
    MAP_NEW = 1,
    MAP_READY = 2,
    /** A park in the form in which it is saved. */
    MAP_PACKED = 3
};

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
    LOAD_PREMADE = 10,
    SAVE_BEFORE_QUIT = 11,
    GAP_MENU = 12,
    GAP_NAME = 13,
    GAP_POINTS = 14,
    GAP_TYPE = 15,
    GAP_ADJUST = 16
};

/** What the player does in the park editor. */
enum EEditorMode { EDITOR_PLACING = 0, EDITOR_PLACING_GAP = 1, EDITOR_MENU = 2, EDITOR_GAP_MENU = 3, EDITOR_ADJUSTING_GAP = 4, EDITOR_NO_CONTROLLER = 5 };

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
    SELECT_PREMADE_PARKS = 8
};

/** Choices of the menu that saves a park on the programmers' PC. */
enum EPCMenuChoice { PC_CLEAR_AND_SAVE = 0, PC_LOAD = 1, PC_SAVE = 2 };

/** Choices of the menu of a gap. */
enum EGapMenuChoice { SELECT_NAME_GAP = 0, SELECT_GAP_POINTS = 1, SELECT_ADJUST_GAP = 2, SELECT_GAP_TYPE = 3, SELECT_GAP_DONE = 4 };

/** Answers to a question. */
enum EAnswer { SELECT_YES = 0, SELECT_NO = 1 };

/** Directions in the park and on the screen, one bit each. */
enum EDirection { DIRECTION_LEFT = 1, DIRECTION_RIGHT = 2, DIRECTION_UP = 4, DIRECTION_DOWN = 8 };

/** A park editing session with its menu, piece selection and viewport. */
struct LevelEditor
{
    /** Whether the park has no memory or faces left. */
    static bool sOutOfResources;

    enum {
        /** Memory that the game itself needs for a park. */
        ReservedMemory = 0x6338
    };

    /** Build the park the player is working on. */
    LevelEditor();
    /** Throw away the level, the parts of the editor and its open menus. */
    ~LevelEditor();
    /** Draw the park, the cursor and the menus. */
    void Draw();
    /** Advance the editor and report whether the player leaves it. */
    bool Update();
    /** Handle the buttons while a piece is placed. */
    void HandleInput();
    /** Handle the buttons while a gap is adjusted. */
    void HandleGapAdjustInput();
    /** Start without menus. */
    void CreateMenu();
    /** Run the open menu. */
    void UpdateMenu();
    /** Do what the player's buttons mean in the present mode. */
    void UpdateCursor();
    /** Place the piece under the cursor, or one side of a gap. */
    void PlacePiece();
    /** Remove the piece under the cursor, or its gap. */
    void RemovePiece();
    /** Find out whether the park can still grow. */
    void CheckResources();
    /** Return the memory the park can still use. */
    static Sint32 GetAvailableMemory();

    /** Theme and size that a menu asks for; NoTheme keeps the theme. */
    Sint32 NewTheme;
    Sint32 mNewMapIndex;
    bool DidLoad;
    bool DidNewPark;
    bool DidSwitchTheme;
    MapInfo mMapInfo;
    Uint32 *mpLoadBuffer;
    Uint32 *mpSaveBuffer;
    /** Not used. */
    char SaveName[14];
    /** Whether the save menu opens in the next frame. */
    bool mStartSave;
    TextMenuWrapper *Wrapper;
    NameControl *mpNameControl;
    Font mNameFont;
    Sprite2 *mpGapSprite;
    EnumMenuState MenuState;
    EnumMenuState LastMenuState;
    ParkLoader *mpLoader;
    EEditorMode CursorState;
    /** Mode to return to when the controller is back. */
    EEditorMode LastCursorState;
    /** Gap that still needs its second side, or NoGap. */
    Sint32 mPendingGapIndex;
    /** Gap and side of it that the menus change. */
    Sint32 mEditGapIndex;
    Sint32 mEditGapHalf;
    SelectManager *PieceManager;
    LevelGenerator *Gen;
    Item *pItemList;
    EditorCamera *mCamera;
    Cursor *mCursor;
    SViewport mViewPort;
    /** When the editor was opened.  Nothing reads it. */
    Sint32 mTime;
    /** Region of the generated level. */
    Sint32 mRegion;
    /** Frames until the cursor moves again while a direction is held. */
    Sint32 mPadWait;
};

/** The pieces the player can choose from, the button prompts and the messages. */
struct SelectManager
{
    /** The button prompts. */
    enum EPrompt { PROMPT_VIEW = 0, PROMPT_PIECE = 1, PROMPT_PLACE = 2, PROMPT_ERASE = 3, PROMPT_LEFT_EDGE = 4, PROMPT_RIGHT_EDGE = 5, PROMPT_SELECT = 6, PromptCount = 7 };

    enum {
        /** Height of the bar in pixels. */
        BAR_HEIGHT = 159,
        /** Width of the bar, its place on the screen, and one off the right edge. */
        BAR_WIDTH = 6,
        BAR_TOP = 55,
        BAR_LEFT = 485,
        BAR_HIDDEN_LEFT = 552,
        /** Heights of the filled part from which it is yellow and red. */
        BAR_YELLOW_HEIGHT = BAR_HEIGHT * 3 / 4,
        BAR_RED_HEIGHT = BAR_HEIGHT * 9 / 10,
        /** Frames from one blink of a full bar to the next, and those it is black for. */
        BAR_BLINK_PERIOD = 12,
        BAR_BLINK_DARK = 3
    };

    enum {
        /** Place of the message off the right edge. */
        MessageHiddenX = 520,
        /** Places of the windows and prompts while they are shown and hidden. */
        WindowShownTop = 3,
        PromptShownY = 215,
        PromptHiddenY = 251,
        EdgePromptShownY = 25,
        SwitchSidesShownY = 42,
        UpperPromptHiddenY = -21,
        /** Value of Piece before one is selected. */
        NoSelectedPiece = -1
    };

    /** What the windows and prompts are for. */
    enum EMenuState { MENU_CHOOSING = 0, MENU_PLACING = 1, MENU_ADJUSTING_GAP = 2, MENU_HIDDEN = 3 };

    /** Messages about gaps and a full park. */
    enum EMessage { SELECT_FIRST_PIECE = 0, SELECT_SECOND_PIECE = 1, PIECE_ALREADY_IN_GAP = 2, PRESS_X_TO_EDIT = 3, PARK_IS_FULL = 4 };

    enum EMessageState { MESSAGE_SHOWN = 0, MESSAGE_LEAVING = 1, MESSAGE_GONE = 2 };

    enum { GapMessageSize = 44 };

    /** Text of the message about a gap. */
    static char spGapMessageStr[GapMessageSize];

    /** Count the pieces and lay out the windows, the prompts, the bar and the message. */
    SelectManager();
    /** Throw away the font, the pictures and the prompts. */
    ~SelectManager();
    /** Draw the windows, the prompts, the bar and the message. */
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
    /** Move the windows and prompts to where a state has them. */
    void SetMenuState(Sint32 new_state);
    /** Return the number the selected piece has in the theme. */
    Sint32 GetPieceIndex();
    /** Change the size and the theme, which NoTheme keeps. */
    void SetTheme(Sint32 theme, Sint32 gridSizeIndex);
    /** Work out how much a park of this theme and size can hold. */
    void SetMaxAvailableMemory();

    /** Place of the two windows, and where they slide to. */
    Sint32 WindowTop;
    Sint32 WindowTarget;
    Sint32 WindowHeight;
    Sint32 WindowMidpoint;
    Sint32 mMenuState;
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
    TextScreenElement *mpSwitchSides;
    Sint32 Theme;
    Sint32 mGridSizeIndex;
    Sint32 Category;
    Sint32 Piece;
    Sint32 NumPieces;
    Sint32 NumCategories;
    Sint32 FirstPieceInCategory;
    Sint32 NumPiecesInCategory;
    Font TheFont;
    Font PromptFont;
    /** The bar that shows how full the park is. */
    Sint32 mBarCurrentX;
    Sint32 mBarTargetX;
    Sint32 mBarBlink;
    Sint32 mMaxAvailableMemory;
    Sint32 mMaxFaces;
    /** The message on the screen and the one that comes next, with their gaps. */
    Sint32 mMessage;
    Sint32 mNextMessage;
    bool mShowMessage;
    Sint32 mNextMessageGap;
    Sint32 mMessageState;
    Sint32 mMessageX;
    Sint32 mMessageTargetX;
    Sint32 mMessageWidth;
    Sint32 mMessageHeight;
    Sint32 mMessageGap;
};

/** Editor view and target, with quarter-turn controls. */
struct EditorCamera
{
    /** Views in the order selected by SwitchType. */
    enum ViewType { ABOVE = 0, ISOMETRIC = 1, PERSPECTIVE = 2, HIGH_ABOVE = 3, ViewTypeCount = 4 };

    enum {
        /** Angle by which one frame turns or tilts a view, and the flattest tilt. */
        AdjustStep = 32,
        LowestTilt = 128,
        /** An angle shifted right by this is the number of its quarter of a turn. */
        QuarterTurnShift = 10
    };

    enum EState { STATE_WAITING = 1, STATE_TURNING = 2 };

    /** Start with the slanted view. */
    EditorCamera();
    /** The camera owns nothing. */
    ~EditorCamera();
    /** Set the point the camera looks at. */
    void SetTarget(Sint32 x, Sint32 y, Sint32 z);
    /** Change to the next view. */
    void SwitchType();
    /** Turn the camera with the player's buttons. */
    void Update();
    /** Work out where a camera with a heading is and how it looks. */
    void GetTransform(Sint32 heading, MATRIX *pMatrix, VECTOR *pPosition);
    /** Turn direction buttons into directions in the park. */
    Sint32 TranslatePress(Sint32 press);
    /** Get the direction in which the camera looks, and return whether its signs changed. */
    bool GetCameraTargetVector(SVector *pVector);

    ViewType Type;
    Sint32 Rot;
    Sint32 TargetRot;
    /** Angles of each view. */
    Sint32 mHeading[ViewTypeCount];
    Sint32 mTilt[ViewTypeCount];
    CVector mTarget;
    /** Never used. */
    Sint32 mUnused;
    Sint32 mState;
    /** Whether the select button is held, and turned the view. */
    bool mAdjusting;
    bool mAdjusted;
    Sint32 mLastDirX;
    Sint32 mLastDirZ;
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

    /** Whether a model stands behind the cursor or covers it. */
    enum ESide { SIDE_NONE = 0, SIDE_IN_FRONT = 1, SIDE_BEHIND = 2 };

    /** Leave everything to Init. */
    Cursor();
    /** The cursor owns nothing. */
    ~Cursor();
    /** Start in the middle of the park. */
    void Init(LevelGenerator *pGenerator);
    /** Carry a piece. */
    bool SetPiece(Sint32 piece);
    /** Turn the piece by quarters. */
    void Rotate(Sint32 dir);
    /** Move to a square. */
    bool Move(Sint32 x, Sint32 y, Sint32 z);
    /** Move one step in a direction of the park. */
    void Move(Sint32 press);
    /** Work out which squares the piece covers. */
    void SetPosition();
    /** Show the gap of the model under the cursor while the gap piece is chosen. */
    void RefreshGapTool();
    /** Return the gap under the cursor, or NoGap, and which side of it. */
    Sint32 GetOverlappedGapIndex(Sint32 *pHalfNumber);
    /** Move the piece and the camera's target toward their new places. */
    void Update();
    /** Draw the piece. */
    void Draw();
    /** Place the piece into the park if it fits. */
    bool Stamp();
    /** Place one side of a gap. */
    bool StampGapPiece(Sint32 gapIndex, Sint32 *pNewGapIndex);
    /** Remove the highest pieces under the cursor. */
    bool Remove();
    /** Take the gap under the cursor away. */
    bool RemoveGapPiece();
    /** Return the model on top of the square under the cursor, or null. */
    EditorOutModel *GetHighestOverlappedModel();
    /** Show the pieces in the way as wireframes, or in full again. */
    void WireframeCollidingPieces(bool wireframe_on);
    /** Let the generator sort the models for the direction of the camera. */
    void SortModels();
    /** Return on which side of the cursor a model is, as the camera sees it. */
    ESide CompareCursorPosition(EditorOutModel *model);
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
    /** Last model in the drawing order that is behind the piece. */
    Sint32 mLastBlocked;
    bool mShowBase;
    Item mBaseTile[MAX_FLOOR_SQUARES][MAX_FLOOR_SQUARES];
};

/** Run the park editor until the player leaves it. */
void LevelEditor_Main(void);

/** Tell the main program what this code module offers. */
void EdMod_InitModule(reloc_mod *pModule);
/** Run the park editor for the main program. */
void EdMod_LaunchEditor(const Uint32 *p_in, Uint32 *p_out);
/** Build the level to skate in from the player's park. */
void EdMod_GeneratePark(const Uint32 *p_in, Uint32 *p_out);
/** Throw the level that was made from the park away. */
void EdMod_UnloadPark(const Uint32 *p_in, Uint32 *p_out);
/** Make a copy of the park to save, and return where it is and its size. */
void EdMod_GenerateSaveBuffer(const Uint32 *p_in, Uint32 *p_out);

#endif // LEVELEDITOR_INC_H
