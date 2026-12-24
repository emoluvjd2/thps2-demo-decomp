// Header for MAIN.cpp
#ifndef MAIN_INC_H
#define MAIN_INC_H

#include "TYPES.h"
#include "SVIEWPORT.h"

/** Eight-letter score code for the Big Score Competition. */
extern char Code_String[9];

/** Write the eight-letter score code when a run ends. */
void CheckSum_Encode(u32 Score, u8 Random, s32 gs);

/** Recomputes the end of the shared polygon buffer after display-list changes. */
void CalcPolyBufferEnd(void);

/** Service pending development-host communication. */
void PollHost(void);

/** Upload one decoded bitmap and its palette into video memory. */
void DownloadBMP(char *data, s32 x, s32 y, s32 clutX, s32 clutY);

/** Replace one loaded texture with an image read from disc. */
void ReplaceTexture(u32 checksum, char *filename);

/** Reset the main-loop demo timer. */
void ResetMainDemoTimer(void);

/** Finish the active game and update its result state. */
void Game_Over(void);

/** Construct the active skaters and their cameras. */
void CreateSkatersAndCameras(void);

/** Launch gameplay from the high-resolution front end. */
s32 LaunchGame(void);

struct CPowerUp;
struct SCareer;
struct Sprite;

/** Persistent career progress and preferences, defined by MAIN.cpp. */
extern SCareer GCareer;

/** Reasons the gameplay loop can return to the front end. */
enum EEndCode
{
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
enum SinglePlayerMode
{
    GAME_CAREER = 1,
    GAME_FREE_SKATE = 2,
    GAME_SINGLE_SESSION = 3
};

/** Multiplayer mode IDs stored by the front end and replay headers. */
enum MultiplayerMode
{
    GAME_TRICK_ATTACK = 5,
    GAME_HORSE = 7,
    GAME_GRAFFITI = 8,
    GAME_TAG = 9,
    GAME_CONTEST = 10
};

/** Reason the gameplay loop should return to the front end. */
extern EEndCode EndCode;

/** General-purpose frame timer shared by gameplay and front-end systems. */
extern s32 TTime;

/** Current water-surface heights shared by rendering and physics. */
extern s32 CurrentWaterLevel;
extern s32 CurrentWaterLevel2;

/** Number of active local skaters. */
extern s32 GNumberOfPlayers;

/** Active game mode selected by the front end. */
extern s32 GGame;

/** Enables the main loop's automated gameplay sequence. */
extern s32 GAutoTest;

/** Word chosen for the current HORSE round. */
extern s32 GHorseWordChosen;

/** Loaded trick image. */
extern s16 *GTricks;

/** Mirrors horizontal input and presentation around the screen center. */
extern s32 Cheat_FlipScreen;

/** Second skater selected for multiplayer gameplay. */
extern s32 SelectedSkater2;

/** Freeze flag shared by the main loop, camera, panels, and replay playback. */
extern s32 GameFrozen;

/** Whether the in-game score panel is enabled. */
extern s32 Cheat_PanelOn;

/** Cheat flag consumed by rail and manual balance logic. */
extern s32 Cheat_L2KillsBaddies;

/** Allow the player to select a restart point from the pause menu. */
extern s32 Cheat_RestartSkip;

/** Show the in-game diagnostics panel. */
extern s32 Cheat_GameInfo;

/** Enables the frame-rate diagnostic and related stat display. */
extern s32 Cheat_FPS;

/** Enables impact blood effects. */
extern s32 Cheat_Blood;

/** Enables oversized heads while loading front-end skater models. */
extern s32 Cheat_BigHead;

/** Enables screenshot input handling in gameplay and camera paths. */
extern s32 Cheat_ScreenShots;

/** Cheat flag consumed by skater-stat and special-meter logic. */
extern s32 Cheat_Fire;

/** Whether replay or movie playback has paused the music stream. */
extern s32 MusicStopped;

/** Allocation charges for CClass objects. Deletion uses the actual heap delta. */
extern s32 TotalCClassUsage;

/** Selects the active viewport layout. */
extern s32 ViewportMode;

/*
 * The globals MAIN.cpp defines without initializers, declared in their
 * small-data order.  MAIN.cpp includes this header first.
 */

/** Stack pointer saved while a call runs on the scratchpad stack. */
extern void *OldSP;

#include "CURRENTGAMELEVEL.h" // CurrentGameLevel

/** Damage value associated with the current water volume. */
extern s32 CurrentWaterDamage;

/** Difficulty level of the current game. */
extern s32 CurrentDifficultyLevel;

/** Main-loop frame counter shared by gameplay and presentation systems. */
extern s32 XFrames;

/** Fixed-point simulation time scale shared by animation and physics. */
extern s32 TimeScale;

/** Squared fixed-point time scale used by physics integration. */
extern s32 TimeScaleSquared;

/** Last byte available to the active polygon command buffer. */
extern u8 *PolyBufferEnd;

/** Current main-loop gameplay state. */
extern s32 GState;

/** Countdown used while transitioning out of gameplay, and its speed. */
extern s32 GSpin;
extern s32 GSpinSpeed;

/** Vblank timestamp shared by the main loop and front-end selection screens. */
extern s32 GStartTime;

/** Loaded model regions for the two active skaters. */
extern s32 GSkaterRegion[2];

/** Current HORSE round state shared by gameplay and presentation. */
extern s32 GHorsePlayer;
extern s32 GHorseMode;
extern s32 GHorseScore;
extern s32 GHorseDoneStart;
extern s32 GHorseRestart;
extern s32 GHorseLetters[2];
extern s32 GHorseCursorPos;
extern s32 GHorseWaitTime;
extern s32 GHorseClearInput2;

/** Video-mode flags of the current game. */
extern char GVideoFlags;

/** Byte-offset table views into the loaded trick image. */
extern s16 *GTricksKeys;
extern s16 *GGrindTricksList;
extern s16 *GBailsList;

#include "GSKATER_STATE.h" // GSkater

/** Live collectible-letter and secret-tape pickup objects. */
extern CPowerUp *GPowS;
extern CPowerUp *GPowK;
extern CPowerUp *GPowA;
extern CPowerUp *GPowT;
extern CPowerUp *GPowE;
extern CPowerUp *GPowTape;

/** Per-player clear requests exchanged with the front end. */
extern s32 GClear1;
extern s32 GClear2;

/** Per-frame counts of the items rendered by each path. */
extern s32 GRenderedInvisible;
extern s32 GRenderedCulled;
extern s32 GRenderedFast;
extern s32 GRenderedNonRotated;
extern s32 GRenderedRotated;

/** Per-frame counts of the primitives drawn, by type. */
extern s32 NumPolyF3;
extern s32 NumPolyFT3;
extern s32 NumPolyG3;
extern s32 NumPolyGT3;
extern s32 NumPolyF4;
extern s32 NumPolyFT4;
extern s32 NumPolyG4;
extern s32 NumPolyGT4;
extern s32 NumSetTile;
extern s32 NumTile1;
extern s32 NumOther;

/** Toggles the close camera view. */
extern s32 CloseCam;

/** Primitives drawn in the current frame. */
extern s32 PrimitiveCount;

/** Frame counter scaled by the current time scale. */
extern s32 XFramesShifted;

/** Frame times of the last three frames, and the vblank count they end at. */
extern s32 FPS[3];
extern s32 LastXblanks;

/** Profiling flag. */
extern s32 Profile_Bop;

/** HUD sprites loaded by the front end and drawn by the panel. */
extern Sprite *pScoreSprite;
extern Sprite *pSpecialSprite;
extern Sprite *pBarSprite;

#include "PAUSEDSPRITE.h" // pPausedSprite

/** Memory-report loop counter. */
extern s32 MemDumpLoop;

/** Size of the recorded demo. */
extern s32 DemoSize;

#endif // MAIN_INC_H
