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
void GameFMV_PlayMovie(Sint32 track);

/** Selects a movie track and copies its decoder metadata into active state. */
void GameFMV_SetStartTrack(Sint32 track);

/** Starts asynchronous movie playback, with 1 also getting the memory to decode it. */
void GameFMV_StartFMV(Sint32 Decoding);

/** Stops asynchronous movie playback and releases its decoder buffers. */
void GameFMV_StopFMV(void);

/** Advances asynchronous movie playback, and stops the disc while the game is paused. */
void GameFMV_SyncFMV(Sint32 DecodeData);

/** Whether a movie is playing. */
extern Sint32 GameFMV_Active;
/** Cleared when a movie stops; nothing sets or reads it. */
extern Sint32 GameFMV_FrameBufferCopyActive;

/** Set when the movie has reached its end: one in a level starts again, a full-screen one is over. */
extern Sint32 GameFMV_RewindSwitch;

/** Read position, decode buffers and destination of the active movie. */
extern Sint32 GameFMV_CurrentFrame;
extern Sint16 GameFMV_StartX;
extern Sint32 GameFMV_StartSector;
extern Sint32 GameFMV_EndFrame;
extern Uint32 GameFMV_VLCBufferSize;
extern Uint32 GameFMV_RingBufferSectors;
extern Uint8 GameFMV_SliceBuffers;
extern Sint16 GameFMV_StartY;
extern Uint16 GameFMV_EndX;

#endif // GAMEFMV_INC_H
