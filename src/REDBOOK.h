// Header for REDBOOK.cpp
#ifndef REDBOOK_INC_H
#define REDBOOK_INC_H

#include "TYPES.h"

// Globals
#include "REDBOOKSTATE.h"

#include "GAMEFMV.h"
#include "SPOOLPOS.h"
#include "SOUNDLEVELS.h"

/** Position in the XA music: group, channel and disc sector. */
struct SONG_POS {
    int group;
    int channel;
    int sector;
};

#include "PAUSEDSONGPOS.h"

/** State and response storage, defined by REDBOOK.CPP. */
extern int Redbook_XAEndSector;
extern int Redbook_XACurrentSector;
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
