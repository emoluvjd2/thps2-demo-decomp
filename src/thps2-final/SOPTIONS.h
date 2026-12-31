#ifndef SOPTIONS_INC_H
#define SOPTIONS_INC_H

#include "TYPES.h"

enum { CheatCount = 17 };

/** How short and how long the word of the HORSE game can be. */
enum { MIN_HORSE_LETTERS = 3, MAX_HORSE_LETTERS = 10 };

/** What a shoulder button can do. At first L1, L2, R1 and R2 do these, in this order. */
enum EShoulderFunction { SHOULDER_SPIN_LEFT, SHOULDER_NOLLIE, SHOULDER_SPIN_RIGHT, SHOULDER_SWITCH_CONTROL, SHOULDER_FUNCTION_COUNT };

/** What the player has done with one cheat. */
struct SCheatState
{
    Uint8 Unlocked;
    /** Skater whose career unlocked it. */
    Uint8 Skater;
    Uint8 Active;
    /** Nothing uses this. */
    Uint8 unused;
};

/** Persistent game and controller options stored with a career save. */
struct SOptions
{
    Sint32 SFXVolume;
    Sint32 MusicVolume;
    /** Points added to every skill of a player in a two-player game, -5 to 5. */
    Sint32 Handicap[2];
    /** Nothing uses these. */
    Sint32 OtherOptions[31];
    SCheatState Cheats[CheatCount];
    Sint32 ControllerFunction[2][SHOULDER_FUNCTION_COUNT];
    Sint32 AutoKickEnabled[2];
    Sint32 VibrationEnabled[2];
    /** Nothing uses these. */
    Sint32 unused[8];
    char LastHighScoreInitials[4];
    Sint32 TrickTipUsed[2];
    Sint32 TrickTipMask[2];
    Sint32 MedalMessagesUsed[20];
    Sint32 TrickTipsEnabled;
    Sint32 ScoreDisplayEnabled;
    Sint32 HorseLen;
    char HorseWord[16];
};

#endif // SOPTIONS_INC_H
