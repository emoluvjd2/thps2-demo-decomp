#ifndef SOPTIONS_INC_H
#define SOPTIONS_INC_H

#include "TYPES.h"

/** How short and how long the word of the HORSE game can be. */
enum { MIN_HORSE_LETTERS = 3, MAX_HORSE_LETTERS = 10 };

/** Persistent game and controller options stored with a career save. */
struct SOptions {
    Sint32 SFXVolume;
    Sint32 MusicVolume;
    /** Nothing uses these. */
    Sint32 OtherOptions[63];
    Sint32 AutoKickEnabled[2];
    Sint32 VibrationEnabled[2];
    Sint32 ControllerFunction[2][4];
    char LastHighScoreInitials[4];
    Sint32 TrickTipUsed[2];
    Sint32 TrickTipMask[2];
    Sint32 MedalMessagesUsed[14];
    Sint32 unused0;
    Sint32 TrickTipsEnabled;
    Sint32 ScoreDisplayEnabled;
    Sint32 HorseLen;
    char HorseWord[16];
};

#endif // SOPTIONS_INC_H
