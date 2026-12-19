#ifndef SOPTIONS_INC_H
#define SOPTIONS_INC_H

/** Persistent game and controller options stored with a career save. */
struct SOptions {
    int SFXVolume;
    int MusicVolume;
    int OtherOptions[63];
    int AutoKickEnabled[2];
    int VibrationEnabled[2];
    int ControllerFunction[2][4];
    char LastHighScoreInitials[4];
    int TrickTipUsed[2];
    int TrickTipMask[2];
    int MedalMessagesUsed[14];
    int unused0;
    int TrickTipsEnabled;
    int ScoreDisplayEnabled;
    int HorseLen;
    char HorseWord[16];
};

#endif // SOPTIONS_INC_H
