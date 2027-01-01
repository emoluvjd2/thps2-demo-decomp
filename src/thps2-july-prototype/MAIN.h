// Header for MAIN.cpp
#ifndef MAIN_INC_H
#define MAIN_INC_H

#include "TYPES.h"
#include "SVIEWPORT.h"

/** Recomputes the end of the shared polygon buffer after display-list changes. */
void CalcPolyBufferEnd(void);

/** Service the development host. It does nothing. */
void PollHost(void);

/** Upload an 8-bit bitmap file and its palette into video memory. */
void DownloadBMP(char *pData, Sint32 x, Sint32 y, Sint32 ClutX, Sint32 ClutY);

/** Upload a 4-bit bitmap file and its palette into video memory. */
void Download4BitBMP(char *pData, Sint32 x, Sint32 y, Sint32 ClutX, Sint32 ClutY);

/** Replace one loaded texture with an image read from disc. */
void ReplaceTexture(Uint32 Checksum, char *pFile);

/** Restart the wait before the attract demo. It does nothing. */
void ResetMainDemoTimer(void);

/** Finish the active game and update its result state. */
void Game_Over(void);

struct CBruce;
class CustomSkater;

/** Construct the active skaters and their cameras. */
void CreateSkatersAndCameras(void);

/** Set up the model, animation order and board picture of a player's skater. */
void SetSkater(Sint32 skaterIndex, CBruce *pBruce, char *filename);

struct CPowerUp;
struct SCareer;
struct Sprite;

/** The progress, options and high scores that are saved on the memory card. */
extern SCareer GCareer;

/** Reasons the gameplay loop can return to the front end. */
enum EEndCode {
    ENDCODE_NONE = 0,
    ENDCODE_E3TIMEOUT = 1,
    ENDCODE_BRUCEDIED = 2,
    ENDCODE_ENDLEVELNOSAVE = 3,
    ENDCODE_ENDLEVELDOSAVE = 4,
    ENDCODE_DEMOENDED = 5,
    ENDCODE_DEMOINTERRUPTED = 6,
    ENDCODE_TWEAKJUMP = 7,
    ENDCODE_PLAYERQUIT = 8,
    ENDCODE_LOADVIDEOFAILED = 9,
};

/** Single-player modes, shared by the shell, gameplay and score menus. */
enum SinglePlayerMode { GAME_CAREER = 1, GAME_PRACTICE = 2, GAME_SINGLE = 3 };

/** Multiplayer mode IDs stored by the front end and replay headers. */
enum MultiplayerMode { GAME_MULTI_FREE_SKATE = 4, GAME_TRICK = 5, GAME_HORSE = 7, GAME_GRAFFITI = 8, GAME_TAG = 9, GAME_CONTEST = 10 };

/**
 * Whether a game mode has one skater on the screen at a time. The players of a
 * contest skate one after another.
 */
#define OneSkaterAtATime(mode) (((mode) >= GAME_CAREER && (mode) <= GAME_SINGLE) || (mode) == GAME_CONTEST)

/** Reason the gameplay loop should return to the front end. */
extern EEndCode EndCode;

/** Frames of the level so far. */
extern Sint32 TTime;

/** Current water-surface heights shared by rendering and physics. */
extern Sint32 CurrentWaterLevel;
extern Sint32 CurrentWaterLevel2;

/** Number of active local skaters. */
extern Sint32 GNumberOfPlayers;

/** Active game mode selected by the front end. */
extern Sint32 GGame;

/** The levels run by themselves, each for a short time. A code of the shell turns it on. */
extern Sint32 GAutoTest;

/** Skaters and level that come next in the automatic test. */
extern Sint32 GAutoPlayer1;
extern Sint32 GAutoPlayer2;
extern Sint32 GAutoLevel;

/** The word that HORSE is played for has been chosen. */
extern Sint32 GHorseWordChosen;

/** Loaded trick file. */
extern Uint8 *GTricks;

/** Mirror the picture, and left and right on the pads. */
extern Sint32 Cheat_FlipScreen;

/** Skater of each player of a competition. */
extern Sint32 MultiPlayerList[8];

/** Costume of each player of a competition. */
extern Sint32 MultiPlayerCostume[8];

/** The level stands still while something is shown over it. */
extern Sint32 GameFrozen;

/** Whether the in-game score panel is enabled. A cheat code switches it. */
extern Sint32 Cheat_PanelOn;

/** The skater never loses his balance on a rail or in a manual. A cheat and a cheat code switch it. */
extern Sint32 Cheat_PerfectBalance;

/** Allow the player to select a restart point from the pause menu. */
extern Sint32 Cheat_RestartSkip;

/** Show the in-game diagnostics panel. A cheat code switches it. */
extern Sint32 Cheat_GameInfo;

/**
 * Meant to show and change the lights of the level. It only hides the panel and draws the
 * box for the list. A cheat code switches it.
 */
extern Sint32 Cheat_Light;

/** Slot of the main menu's wheel that was chosen last. */
extern Uint8 MainMenu_LastSelection;

/** Show the frame rate and the skater's stats. A cheat code switches it. */
extern Sint32 Cheat_FPS;

/** Enables impact blood effects. */
extern Sint32 Cheat_Blood;

/** Big heads. Nothing sets or reads it; the cheat is in the career's options. */
extern Sint32 Cheat_BigHead;

/** A cheat that nothing sets or tests. */
extern Sint32 Cheat_AllTapes;

/** Slow motion: time runs at a quarter of its speed. A cheat code switches it. */
extern Sint32 Cheat_SlowMo;

/** Flash the items of the level. */
extern Sint32 Cheat_Disco;

/** Open every level. */
extern Sint32 Cheat_LevelSelect;

/** Go through the levels without anyone playing. */
extern Sint32 Cheat_AutoTest;

/** Enables screenshot input handling in gameplay and camera paths. Cheat codes switch it. */
extern Sint32 Cheat_ScreenShots;

/** The special meter is always full. A cheat code switches it. */
extern Sint32 Cheat_Fire;

/** The music and the movies are stopped while a replay stands still. */
extern Sint32 MusicStopped;

/** Allocation charges for CClass objects. Deletion uses the actual heap delta. */
extern Sint32 TotalCClassUsage;

/** Selects the active viewport layout. */
extern Sint32 ViewportMode;

/** Arrangements of the viewports: one, or two beside each other, above each other or in corners. */
enum EViewportMode {
    VIEWPORT_FULL = 0,
    VIEWPORT_LEFT_RIGHT = 1,
    VIEWPORT_TOP_BOTTOM = 2,
    VIEWPORT_CORNERS = 3,
    /** The player can not choose this one. */
    VIEWPORT_BIG_CORNERS = 4
};

/** Stack pointer saved while a call runs on the scratchpad stack. */
extern void *OldSP;

#include "CURRENTGAMELEVEL.h" // CurrentGameLevel

/** Damage that the water does. Nothing reads it. */
extern Sint32 CurrentWaterDamage;

/** Nothing uses it. */
extern Sint32 CurrentDifficultyLevel;

/** Clock of the level: sixtieths of a second of game time since it started. */
extern Sint32 XFrames;

/** Fixed-point simulation time scale shared by animation and physics. */
extern Sint32 TimeScale;

/** TimeScale while a frame has the normal length. */
enum { TimeScaleShift = 8, NormalTimeScale = 1 << TimeScaleShift };

/** Vertical blanks of the game in a second, and those that a frame of normal speed takes. */
enum { FramesPerSecond = 60, NormalFrameBlanks = 2 };

/** Squared fixed-point time scale used by physics integration. */
extern Sint32 TimeScaleSquared;

/** Where building primitives must stop. */
extern Uint8 *PolyBufferEnd;

/** The run goes on, or it is over and the skaters are coming to a halt. */
enum { RUN_GOING = 0, RUN_ENDING = 1 };

/** Whether the run is over, RUN_GOING or RUN_ENDING. */
extern Sint32 GState;

/** Frames left of the wait at the end of a run, and how fast the camera turns in it. */
extern Sint32 GSpin;
extern Sint32 GSpinSpeed;

/** Vblank timestamp shared by the main loop and front-end selection screens. */
extern Sint32 GStartTime;

/** How much the screen is darkened while the game is paused, up to 40. */
extern Sint32 Mick_Darkness;
/** Darken the whole screen behind the menu. */
void Mick_Darken(void);

/** Loaded model regions for the two active skaters. */
extern Sint32 GSkaterRegion[2];

/**
 * State of a game of HORSE: whose turn it is, whether a score is being set or
 * beaten, the score to beat, whether the turn's menu was shown, the restart
 * point, the letters of each player, the cursor and the wait of the name
 * entry, and whether the second pad is ignored.
 */
extern Sint32 GHorsePlayer;
extern Sint32 GHorseMode;
extern Sint32 GHorseScore;
extern Sint32 GHorseDoneStart;
extern Sint32 GHorseRestart;
extern Sint32 GHorseLetters[2];
extern Sint32 GHorseCursorPos;
extern Sint32 GHorseWaitTime;
extern Sint32 GHorseClearInput2;

/** Items of a level that are already gone, one bit for each kind in GVideoFlags. */
enum { VideoTapeTaken = 1, VideoLettersTaken = 2, VideoItemsTaken = 4, VideoAllTaken = 7 };

/** Letters and tape that are already gone, and the level's own flags. */
extern char GVideoFlags;
extern char GVideoFlagMask;

/** Values of GHorseMode, a score is to be set or matched, and of NextHorseMode, where the game can also be over. */
enum { HORSE_SET = 0, HORSE_MATCH = 1, HORSE_OVER = 2 };

/** Take what is already done in the level from the career or the replay. */
void Video_HandleFlags(void);

/** Decide which items of the level about to start are gone. Always returns 0. */
Sint32 Video_StartupStuff(void);
/** Load the replay of the level about to start; 0 when it may go on. */
Sint32 Video_Loading(void);
/** Start playing a replay or recording the run. */
void Video_Startup(void);
/** Play the movie that was asked for during the frame. */
void MaybePlayAVideo(void);

/** One bit for each cash icon that is already gone. */
extern Sint32 GVideoMoneyMask[];

/** Tables in the loaded trick file: the skaters' own tricks, the grinds and the bails. */
extern Sint16 *GTricksKeys;
extern Sint16 *GGrindTricksList;
extern Sint16 *GBailsList;
/** Tricks and button combinations of each player's skater. */
extern Sint16 *GTrickTable1;
extern Sint16 *GTrickTable2;
/** Every trick a skater can own. */
extern Sint16 *GAllTricks;

/** Ignore the first or second pad. */
extern Sint32 GClear1;
extern Sint32 GClear2;

/** Most skaters in a level at once, one for each player. */
enum { MaxSkatersInLevel = 2 };

/** The built skaters of the two players. */
extern CustomSkater *GCustomSkater[MaxSkatersInLevel];

/** Active gameplay skaters. */
extern CBruce *GSkater[];

/** The arrow of a game of tag. */
class CIcon3d;
extern CIcon3d *pIcon3d;

/** Three pairs beside the state of a two-player game. Nothing uses them. */
extern Sint32 G2PSpare1[2];
extern Sint32 G2PSpare2[2];
extern Sint32 G2PSpare3[2];

/** The time of a two-player game has been asked for, and the time chosen. */
extern Sint32 G2PDoneStart;
extern Sint32 G2PTime;

/** Counts of the models drawn in each way. Nothing uses them. */
extern Sint32 GRenderedInvisible;
extern Sint32 GRenderedCulled;
extern Sint32 GRenderedFast;
extern Sint32 GRenderedNonRotated;
extern Sint32 GRenderedRotated;

/** Counts of the primitives drawn, by type. Nothing uses them. */
extern Sint32 NumPolyF3;
extern Sint32 NumPolyFT3;
extern Sint32 NumPolyG3;
extern Sint32 NumPolyGT3;
extern Sint32 NumPolyF4;
extern Sint32 NumPolyFT4;
extern Sint32 NumPolyG4;
extern Sint32 NumPolyGT4;
extern Sint32 NumSetTile;
extern Sint32 NumTile1;
extern Sint32 NumOther;

/** Bytes of primitives in the last frame. */
extern Sint32 PolyBufferBytesUsed;

/** Toggles the close camera view. */
extern Sint32 CloseCam;

/** Number of primitives, shown by Panel_Update. Nothing counts them, so it stays zero. */
extern Sint32 PrimitiveCount;

/** XFrames in 24.8 fixed point. */
extern Sint32 XFramesShifted;

/** Frames over which the speed of the game is averaged. */
enum { FPSFRAMES = 3 };

/** Vertical blanks that each of the last frames took, and when the last one ended. */
extern Sint32 FPS[FPSFRAMES];
extern Sint32 LastXblanks;

/** Nothing uses it. */
extern Sint32 Profile_Bop;

/** Pictures of the panel. Nothing uses the one for special tricks. */
struct Sprite2;
extern Sprite2 *pScoreSprite;
extern Sprite *pSpecialSprite;
extern Sprite2 *pBarSprite;
extern Sprite2 *pPausedSprite;

/** Nothing uses it. */
extern Sint32 DemoSize;

struct Font;

/** Show what the automatic test runs next. */
void DumpAutoTest(void);

/** Load a level, play it until it ends, and clean up after it. */
void kickIt(Sint32 level);

#endif // MAIN_INC_H
