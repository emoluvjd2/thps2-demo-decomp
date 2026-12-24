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
void GameFMV_PlayMovie(s32 track);

/** Selects a movie track and copies its decoder metadata into active state. */
void GameFMV_SetStartTrack(s32 track);

/** Starts asynchronous movie playback, optionally enabling VLC decoding. */
void GameFMV_StartFMV(s32 Decoding);

/** Stops asynchronous movie playback and releases its decoder buffers. */
void GameFMV_StopFMV(void);

/** Advances asynchronous movie playback and synchronizes pause state. */
void GameFMV_SyncFMV(s32 DecodeData);

/** Active playback and frame-buffer copy flags. */
extern s32 GameFMV_Active;
extern s32 GameFMV_FrameBufferCopyActive;

/** Set when the movie decoder requests a restart. */
extern s32 GameFMV_RewindSwitch;

/** Read position, decode buffers and destination of the active movie. */
extern s32 GameFMV_CurrentFrame;
extern s16 GameFMV_StartX;
extern s32 GameFMV_StartSector;
extern s32 GameFMV_EndFrame;
extern u32 GameFMV_VLCBufferSize;
extern u32 GameFMV_RingBufferSectors;
extern u8 GameFMV_SliceBuffers;
extern s16 GameFMV_StartY;
extern u16 GameFMV_EndX;

#endif // GAMEFMV_INC_H
