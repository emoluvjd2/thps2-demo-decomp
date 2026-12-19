// Header for MAIN.cpp
#ifndef MAIN_INC_H
#define MAIN_INC_H

#include "SVIEWPORT.h"

/** Recomputes the end of the shared polygon buffer after display-list changes. */
void CalcPolyBufferEnd(void);

/** Service pending development-host communication. */
void PollHost(void);

/** Upload one decoded bitmap and its palette into video memory. */
void DownloadBMP(char *data, int x, int y, int clutX, int clutY);

/** Replace one loaded texture with an image read from disc. */
void ReplaceTexture(unsigned int checksum, char *filename);

/** Reset the main-loop demo timer. */
void ResetMainDemoTimer(void);

/** Finish the active game and update its result state. */
void Game_Over(void);

/** Construct the active skaters and their cameras. */
void CreateSkatersAndCameras(void);

/** Launch gameplay from the high-resolution front end. */
int LaunchGame(void);

struct CPowerUp;
struct SCareer;
struct Sprite;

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

/** Reason the gameplay loop should return to the front end. */
extern EEndCode EndCode; // 0x800D961C

/** Freeze flag shared by the main loop, camera, panels, and replay playback. */
extern int GameFrozen; // 0x800D9638

/** Current water-surface heights shared by rendering and physics. */
extern int CurrentWaterLevel; // 0x800D962C
extern int CurrentWaterLevel2; // 0x800D9630

/** Enables the main loop's automated gameplay sequence. */
extern int GAutoTest; // 0x800D95E4

/** Active game mode selected by the front end. */
extern int GGame; // 0x800D95DC

/** Loaded trick image. */
extern short *GTricks; // 0x800D95CC

/** Number of active local skaters. */
extern int GNumberOfPlayers; // 0x800D95E0

/** Word chosen for the current HORSE round. */
extern int GHorseWordChosen; // 0x800D9608

/** Second skater selected for multiplayer gameplay. */
extern int SelectedSkater2; // 0x800D9614

/** General-purpose frame timer shared by gameplay and front-end systems. */
extern int TTime; // 0x800D9620

/** Enables oversized heads while loading front-end skater models. */
extern int Cheat_BigHead; // 0x800D9660

/** Mirrors horizontal input and presentation around the screen center. */
extern int Cheat_FlipScreen; // 0x800D95C8

/** Enables the frame-rate diagnostic and related stat display. */
extern int Cheat_FPS; // 0x800D9654

/** Enables impact blood effects. */
extern int Cheat_Blood; // 0x800D9658

/** Cheat flag consumed by rail and manual balance logic. */
extern int Cheat_L2KillsBaddies; // 0x800D9640

/** Enables screenshot input handling in gameplay and camera paths. */
extern int Cheat_ScreenShots; // 0x800D9664

/** Cheat flag consumed by skater-stat and special-meter logic. */
extern int Cheat_Fire; // 0x800D9668

/** Selects the active viewport layout. */
extern int ViewportMode; // 0x800D968C

/*
 * The globals MAIN.cpp defines without initializers, declared in their
 * small-data order.  MAIN.cpp includes this header first.
 */

/** Stack pointer saved while a call runs on the scratchpad stack. */
extern void *OldSP; // 0x800D97A8

#include "CURRENTGAMELEVEL.h" // CurrentGameLevel, 0x800D97AC

/** Damage value associated with the current water volume. */
extern int CurrentWaterDamage; // 0x800D97B0

/** Difficulty level of the current game. */
extern int CurrentDifficultyLevel; // 0x800D97B4

/** Main-loop frame counter shared by gameplay and presentation systems. */
extern int XFrames; // 0x800D97B8

/** Fixed-point simulation time scale shared by animation and physics. */
extern int TimeScale; // 0x800D97BC

/** Squared fixed-point time scale used by physics integration. */
extern int TimeScaleSquared; // 0x800D97C0

/** Last byte available to the active polygon command buffer. */
extern unsigned char *PolyBufferEnd; // 0x800D97C4

/** Current main-loop gameplay state. */
extern int GState; // 0x800D97C8

/** Countdown used while transitioning out of gameplay, and its speed. */
extern int GSpin; // 0x800D97CC
extern int GSpinSpeed; // 0x800D97D0

/** Vblank timestamp shared by the main loop and front-end selection screens. */
extern int GStartTime; // 0x800D97D4

/** Loaded model regions for the two active skaters. */
extern int GSkaterRegion[2]; // 0x800D97D8

/** Current HORSE round state shared by gameplay and presentation. */
extern int GHorsePlayer; // 0x800D97E0
extern int GHorseMode; // 0x800D97E4
extern int GHorseScore; // 0x800D97E8
extern int GHorseDoneStart; // 0x800D97EC
extern int GHorseRestart; // 0x800D97F0
extern int GHorseLetters[2]; // 0x800D97F4
extern int GHorseCursorPos; // 0x800D97FC
extern int GHorseWaitTime; // 0x800D9800
extern int GHorseClearInput2; // 0x800D9804

/** Video-mode flags of the current game. */
extern char GVideoFlags; // 0x800D9808

/** Byte-offset table views into the loaded trick image. */
extern short *GTricksKeys; // 0x800D980C
extern short *GGrindTricksList; // 0x800D9810
extern short *GBailsList; // 0x800D9814

#include "GSKATER_STATE.h" // GSkater, 0x800D9818

/** Live collectible-letter and secret-tape pickup objects. */
extern CPowerUp *GPowS; // 0x800D9820
extern CPowerUp *GPowK; // 0x800D9824
extern CPowerUp *GPowA; // 0x800D9828
extern CPowerUp *GPowT; // 0x800D982C
extern CPowerUp *GPowE; // 0x800D9830
extern CPowerUp *GPowTape; // 0x800D9834

/** Per-player clear requests exchanged with the front end. */
extern int GClear1; // 0x800D9838
extern int GClear2; // 0x800D983C

/** Per-frame counts of the items rendered by each path. */
extern int GRenderedInvisible; // 0x800D9840
extern int GRenderedCulled; // 0x800D9844
extern int GRenderedFast; // 0x800D9848
extern int GRenderedNonRotated; // 0x800D984C
extern int GRenderedRotated; // 0x800D9850

/** Per-frame counts of the primitives drawn, by type. */
extern int NumPolyF3; // 0x800D9854
extern int NumPolyFT3; // 0x800D9858
extern int NumPolyG3; // 0x800D985C
extern int NumPolyGT3; // 0x800D9860
extern int NumPolyF4; // 0x800D9864
extern int NumPolyFT4; // 0x800D9868
extern int NumPolyG4; // 0x800D986C
extern int NumPolyGT4; // 0x800D9870
extern int NumSetTile; // 0x800D9874
extern int NumTile1; // 0x800D9878
extern int NumOther; // 0x800D987C

/** Toggles the close camera view. */
extern int CloseCam; // 0x800D9880

/** Primitives drawn in the current frame. */
extern int PrimitiveCount; // 0x800D9884

/** Frame counter scaled by the current time scale. */
extern int XFramesShifted; // 0x800D9888

/** Frame times of the last three frames, and the vblank count they end at. */
extern int FPS[3]; // 0x800D988C
extern int LastXblanks; // 0x800D9898

/** Profiling flag. */
extern int Profile_Bop; // 0x800D989C

/** HUD sprites loaded by the front end and drawn by the panel. */
extern Sprite *pScoreSprite; // 0x800D98A0
extern Sprite *pSpecialSprite; // 0x800D98A4
extern Sprite *pBarSprite; // 0x800D98A8

#include "PAUSEDSPRITE.h" // pPausedSprite, 0x800D98AC

/** Memory-report loop counter. */
extern int MemDumpLoop; // 0x800D98B0

/** Size of the recorded demo. */
extern int DemoSize; // 0x800D98B4

/** Persistent career progress and preferences, defined by MAIN.cpp. */
extern SCareer GCareer; // 0x800B7834

struct SControl;

/** One recorded demo step: logic count, time, button and state. */
struct SDemo {
    unsigned int Logics;
    unsigned short Time;
    unsigned char Button;
    unsigned char State;
};

// Globals
extern SViewport BottomRightBigViewport;     // 0x800B7820
extern SViewport BottomRightViewport;     // 0x800B77F8
extern SViewport BottomViewport;     // 0x800B77D0
extern char HexDigits[17];     // 0x800B774C
extern SViewport LeftViewport;     // 0x800B7794
extern SViewport RightViewport;     // 0x800B77A8
extern SControl TempPad;     // 0x800B81A8
extern SViewport TopLeftBigViewport;     // 0x800B780C
extern SViewport TopLeftViewport;     // 0x800B77E4
extern SViewport TopViewport;     // 0x800B77BC
extern SDemo pLittleDemo[4];     // 0x800B7760

#endif // MAIN_INC_H
