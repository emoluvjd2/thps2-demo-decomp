#ifndef SOPTIONS_INC_H
#define SOPTIONS_INC_H

#include "TYPES.h"

/** Persistent game and controller options stored with a career save. */
struct SOptions {
    Sint32 SFXVolume;
    Sint32 MusicVolume;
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
