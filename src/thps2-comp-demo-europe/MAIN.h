// Header for MAIN.cpp
#ifndef MAIN_INC_H
#define MAIN_INC_H

#include "TYPES.h"
#include "SVIEWPORT.h"

/** Eight-letter score code for the Big Score Competition. */
extern char Code_String[9];

/** Write the eight-letter score code when a run ends. */
void CheckSum_Encode(Uint32 Score, Uint8 Random, Sint32 gs);

/** Recomputes the end of the shared polygon buffer after display-list changes. */
void CalcPolyBufferEnd(void);

/** Service the development host. It does nothing. */
void PollHost(void);

/** Upload an 8-bit bitmap file and its palette into video memory. */
void DownloadBMP(char *pData, Sint32 x, Sint32 y, Sint32 ClutX, Sint32 ClutY);

/** Replace one loaded texture with an image read from disc. */
void ReplaceTexture(Uint32 Checksum, char *pFile);

/** Restart the wait before the attract demo. It does nothing. */
void ResetMainDemoTimer(void);

/** Finish the active game and update its result state. */
void Game_Over(void);

/** Construct the active skaters and their cameras. */
void CreateSkatersAndCameras(void);

/** Load the level chosen in the front end and play it until it ends. */
Sint32 LaunchGame(void);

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
enum MultiplayerMode { GAME_TRICK = 5, GAME_HORSE = 7, GAME_GRAFFITI = 8, GAME_TAG = 9, GAME_CONTEST = 10 };

/** Reason the gameplay loop should return to the front end. */
extern EEndCode EndCode;

/** Frames of the level, or of the high-resolution menus, so far. */
extern Sint32 TTime;

/** Current water-surface heights shared by rendering and physics. */
extern Sint32 CurrentWaterLevel;
extern Sint32 CurrentWaterLevel2;

/** Number of active local skaters. */
extern Sint32 GNumberOfPlayers;

/** Active game mode selected by the front end. */
extern Sint32 GGame;

/** End every run after 100 sixtieths of a second, to go through the levels. Nothing sets it. */
extern Sint32 GAutoTest;

/** The word that HORSE is played for has been chosen. */
extern Sint32 GHorseWordChosen;

/** Loaded trick file. */
extern Sint16 *GTricks;

/** Mirror the picture, and left and right on the pads. */
extern Sint32 Cheat_FlipScreen;

/** Second skater selected for multiplayer gameplay. */
extern Sint32 SelectedSkater2;

/** The level stands still while something is shown over it. */
extern Sint32 GameFrozen;

/** Whether the in-game score panel is enabled. Nothing turns it off. */
extern Sint32 Cheat_PanelOn;

/** Skaters never lose their balance on a rail or in a manual. Nothing sets it. */
extern Sint32 Cheat_L2KillsBaddies;

/** Allow the player to select a restart point from the pause menu. Nothing sets it. */
extern Sint32 Cheat_RestartSkip;

/** Show the in-game diagnostics panel. Nothing sets it. */
extern Sint32 Cheat_GameInfo;

/** Enables the frame-rate diagnostic and related stat display. Nothing sets it. */
extern Sint32 Cheat_FPS;

/** Enables impact blood effects. Nothing turns it off. */
extern Sint32 Cheat_Blood;

/** Gives the skaters big heads when their models are loaded. Nothing sets it. */
extern Sint32 Cheat_BigHead;

/** Enables screenshot input handling in gameplay and camera paths. Nothing sets it. */
extern Sint32 Cheat_ScreenShots;

/** The special meter is always full. Nothing sets it. */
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

/**
 * TimeScale with which the game moves on by 1/30 second in each frame, as long as a normal frame
 * of NTSC lasts. The menus with a skater set it, though their frames last 1/25 second on PAL.
 */
enum { TimeScaleShift = 8, NormalTimeScale = 1 << TimeScaleShift };

/**
 * Vertical blanks in a second of NTSC television, and those that a frame of normal speed takes.
 * PAL television has 50, but TimeScale makes up for that: XFrames still counts 60 in a second and
 * a skater's velocity is still the way for 1/30 second, so what is worked out from them with the
 * 60 is right. Only where real blanks or frames are counted is it a fifth too many: for the frame
 * rate that the cheat shows, and for the wait before a memory card is formatted again.
 * Pickups and platforms move once a frame without TimeScale. Some of their values were converted
 * by hand instead: speeds by 6 / 5, accelerations by its square, 36 / 25, and numbers of frames by
 * 5 / 6. Others were left as they were.
 */
enum { FramesPerSecond = 60, NormalFrameBlanks = 2 };

/** Squared fixed-point time scale used by physics integration. */
extern Sint32 TimeScaleSquared;

/** Where building primitives must stop. */
extern Uint8 *PolyBufferEnd;

/** Values of GState: the run goes on, or it is over and the skaters are coming to a halt. */
enum { RUN_GOING = 0, RUN_ENDING = 1 };

/** Whether the run is over, RUN_GOING or RUN_ENDING. */
extern Sint32 GState;

/** Frames left of the wait at the end of a run, and how fast the camera turns in it. */
extern Sint32 GSpin;
extern Sint32 GSpinSpeed;

/** Vblank timestamp shared by the main loop and front-end selection screens. */
extern Sint32 GStartTime;

/** Loaded model regions for the two active skaters. Nothing reads them. */
extern Sint32 GSkaterRegion[2];

/**
 * Values of GHorseMode, a score is to be set or matched, and of NextHorseMode,
 * where the game can also be over.
 */
enum { HORSE_SET = 0, HORSE_MATCH = 1, HORSE_OVER = 2 };

/** Most skaters in a level at once, one for each player. */
enum { MaxSkatersInLevel = 2 };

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
enum { VideoTapeTaken = 1, VideoLettersTaken = 2 };

/** What is already collected in the level. */
extern char GVideoFlags;

/** Tables in the loaded trick file: the skaters' own tricks, the grinds and the bails. */
extern Sint16 *GTricksKeys;
extern Sint16 *GGrindTricksList;
extern Sint16 *GBailsList;

#include "GSKATER_STATE.h" // GSkater

/** Live collectible-letter and secret-tape pickup objects. */
extern CPowerUp *GPowS;
extern CPowerUp *GPowK;
extern CPowerUp *GPowA;
extern CPowerUp *GPowT;
extern CPowerUp *GPowE;
extern CPowerUp *GPowTape;

/** Ignore the first or second pad. */
extern Sint32 GClear1;
extern Sint32 GClear2;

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

/** Toggles the close camera view. */
extern Sint32 CloseCam;

/** Nothing uses it. */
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

/** Pictures of the panel. Nothing shows the one for special tricks. */
extern Sprite *pScoreSprite;
extern Sprite *pSpecialSprite;
extern Sprite *pBarSprite;

#include "PAUSEDSPRITE.h" // pPausedSprite

/** Set to zero when a level starts. Nothing reads it. */
extern Sint32 MemDumpLoop;

/** Nothing uses it. */
extern Sint32 DemoSize;

#endif // MAIN_INC_H
