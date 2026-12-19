// Header for GAMEFMV.cpp
#ifndef GAMEFMV_INC_H
#define GAMEFMV_INC_H

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBCD.H>
#include <LIBGPU.H>
#include "TYPES.h"

/** Initializes the disc-sector lookup table for all FMV tracks. */
void GameFMV_Init(void);

/** Plays a full-screen movie and releases its decoder buffers afterward. */
void GameFMV_PlayMovie(int track);

/** Selects a movie track and copies its decoder metadata into active state. */
void GameFMV_SetStartTrack(int track);

/** Starts asynchronous movie playback, optionally enabling VLC decoding. */
void GameFMV_StartFMV(int Decoding);

/** Stops asynchronous movie playback and releases its decoder buffers. */
void GameFMV_StopFMV(void);

/** Advances asynchronous movie playback and synchronizes pause state. */
void GameFMV_SyncFMV(int DecodeData);

// Globals, in GAMEFMV.cpp's data order
extern int CycleTracks;       // 0x800DBD84
extern int GameFMV_RewindSwitch;       // 0x800DBBC0
/** Whether asynchronous movie playback currently owns the decoder. */
extern int GameFMV_Active;
extern int GameFMV_FrameBufferCopyActive;       // 0x800DBBC8
/** Frame number most recently consumed from the active movie stream. */
extern int GameFMV_CurrentFrame;
/** Horizontal origin of the active movie decode region. */
extern Sint16 GameFMV_StartX;
extern int GameFMV_StartSector;       // 0x800DBD98
extern int GameFMV_EndFrame;       // 0x800DBD9C
extern unsigned int GameFMV_VLCBufferSize;       // 0x800DBDA0
extern unsigned int GameFMV_RingBufferSectors;       // 0x800DBDA4
extern Uint8 GameFMV_SliceBuffers;       // 0x800DBDA8
/** Vertical origin of the active movie decode region. */
extern Sint16 GameFMV_StartY;
/** Exclusive horizontal end of the active movie decode region. */
extern Uint16 GameFMV_EndX;
extern Uint16 GameFMV_Width;       // 0x800DBDAE
extern Uint16 GameFMV_Height;       // 0x800DBDB0
extern int GameFMV_NumSoundSources;       // 0x800DBDB4
extern Uint8 GameFMV_Is24Bit;       // 0x800DBDB8
extern Uint8 GameFMV_CurrentTrack;       // 0x800DBDB9
extern int GameFMV_MusicScale;       // 0x800DBDBC
extern RECT decodeSlice;       // 0x800DBDC0
/** Pointers to the two VLC decode buffers. */
extern unsigned int *vlcBuffer[2];

#endif // GAMEFMV_INC_H
