#ifndef SOPTIONS_INC_H
#define SOPTIONS_INC_H

#include "TYPES.h"

/** Persistent game and controller options stored with a career save. */
struct SOptions {
    s32 SFXVolume;
    s32 MusicVolume;
    s32 OtherOptions[63];
    s32 AutoKickEnabled[2];
    s32 VibrationEnabled[2];
    s32 ControllerFunction[2][4];
    char LastHighScoreInitials[4];
    s32 TrickTipUsed[2];
    s32 TrickTipMask[2];
    s32 MedalMessagesUsed[14];
    s32 unused0;
    s32 TrickTipsEnabled;
    s32 ScoreDisplayEnabled;
    s32 HorseLen;
    char HorseWord[16];
};

#endif // SOPTIONS_INC_H
