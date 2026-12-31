// Header for REDBOOK.cpp
#ifndef REDBOOK_INC_H
#define REDBOOK_INC_H

#include "TYPES.h"

#include "GAMEFMV.h"
#include "SOUNDLEVELS.h"

/** Position in the XA music: group, channel and disc sector. */
struct SONG_POS
{
    Sint32 group;
    Sint32 channel;
    Sint32 sector;
};

/** Where the music was when the game was paused, or the start of a newer track. */
extern SONG_POS Paused_SongPos;

/** Volume of the fade, from 255 down to 0. */
extern Sint32 Redbook_XAFadeScale;

/** End and current sector of the playing track. */
extern Sint32 Redbook_XAEndSector;
extern Sint32 Redbook_XACurrentSector;
/** CD command result: status bytes, then a CdlLOC position from byte 5. */
extern Uint8 CdControlComeback[8];

/** Allow or forbid music; does nothing. */
void Redbook_XAAllow(bool allow);
/** Set the volume of the CD; takes it down step by step after Redbook_XABeginFade. */
void Redbook_XAUpdateVolume(void);
/** Find the XA file and reset the playback state. */
void Redbook_XAInit(void);

/** Start a track; false when that was not possible. */
bool Redbook_XAPlay(Sint32 group, Sint32 channel);
/** Start a random track; false when that was not possible yet. */
bool Redbook_XAPlayRandom(void);
/** Stop playback and forget the mode of the drive. */
void Redbook_XAStop(void);
/** Play the next track. */
void Redbook_XANextTrack(void);

/** Pause or resume playback. */
void Redbook_XAPause(bool pauseIt);
/** Keep the music going: start, retry and end tracks. */
void Redbook_XAUpdate(void);
/** Turn the music off with the next volume update. */
void Redbook_XABeginFade(void);
/** Store the current track and sector. */
void Redbook_XARemember(SONG_POS *pSongPos);
/** Go back to a stored track, at its sector when it is still the current one. */
void Redbook_XARestore(SONG_POS *pSongPos);

#endif // REDBOOK_INC_H
