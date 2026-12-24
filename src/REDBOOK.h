// Header for REDBOOK.cpp
#ifndef REDBOOK_INC_H
#define REDBOOK_INC_H

#include "TYPES.h"

#include "GAMEFMV.h"
#include "SOUNDLEVELS.h"

/** Position in the XA music: group, channel and disc sector. */
struct SONG_POS {
    Sint32 group;
    Sint32 channel;
    Sint32 sector;
};

/** XA playback position saved by the front end while the game is paused. */
extern SONG_POS Paused_SongPos;

/** State and response storage, defined by REDBOOK.CPP. */
extern Sint32 Redbook_XAEndSector;
extern Sint32 Redbook_XACurrentSector;
extern Uint8 CdControlComeback[8];

// Public redbook/XA interface
void Redbook_XAAllow(bool allow);
void Redbook_XAUpdateVolume(void);
void Redbook_XAInit(void);
/** Starts a randomly selected valid track and reports whether playback began. */
bool Redbook_XAPlayRandom(void);
void Redbook_XAStop(void);
void Redbook_XANextTrack(void);
void Redbook_XAPause(bool pauseIt);
void Redbook_XAUpdate(void);
void Redbook_XABeginFade(void);
void Redbook_XARemember(SONG_POS *pSongPos);
void Redbook_XARestore(SONG_POS *pSongPos);

#endif // REDBOOK_INC_H
