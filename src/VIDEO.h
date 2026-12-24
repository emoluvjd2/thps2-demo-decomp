#ifndef VIDEO_INC_H
#define VIDEO_INC_H

#include "TYPES.h"
#include <LIMITS.H>

struct SVideoHead;
struct CBruce;

/** Number of 32-bit words reserved for each player's replay in the demo. */
enum { VideoStreamWords = 32 };

/** Use the stored replay length instead of an explicit last frame. */
enum { VideoNoEndFrame = INT_MAX };

/** Selects full-replay or highlight playback for the active replay. */
extern Sint32 GVideoReplay;

/** Replay stream mode used by the recorder and playback engine. */
enum EVideoMode
{
    VIDEO_OFF = 0,
    VIDEO_RECORD = 1,
    VIDEO_PLAYBACK = 2,
};

/** Queue a replay play command for a non-looping sound started by SFX_PlayX. */
void Video_SFXPlay(Sint32 sound, Sint16 volume, Sint32 pitchOffset);

/** Record one skater blood-splat event in the active replay stream. */
void Video_BloodSplat(CBruce *skater, Sint32 bodyPart, Sint32 maxBloodBits);

/** Mark the start of one replay highlight window. */
void Video_HighlightStart(CBruce *skater);

/** Close the active replay highlight window with its score. */
void Video_HighlightEnd(CBruce *skater, Sint32 score);

/** Sort and merge the recorded highlight windows. */
void Video_SortAndMerge(void);

/** Copy replay metadata into one serialized video header. */
void Video_SetHeader(SVideoHead *Head, Sint32 SkaterNum);

/** Initialize replay storage that persists across level restarts. */
void Video_InitOnce(void);

/** Initialize the replay subsystem for one level. */
void Video_Init(void);

/** Synchronize recorded objects when the active replay requires it. */
void Video_SyncObsIfNeeded(void);

/** Release the active replay buffers and transient state. */
void Video_Cleanup(void);

/** Start recording or playing one skater replay stream. */
void Video_Start(CBruce *pSkater, EVideoMode VMode,
                 Sint32 StartFrame, Sint32 EndFrame);

/** Stop the active replay stream for one skater. */
void Video_Stop(CBruce *skater);

/** Record one frame of skater state. */
void Video_Record(CBruce *skater);

/** Play back one frame of skater state. */
void Video_Playback(CBruce *skater);

/** Apply one frame of paused replay stepping. */
void Video_HandleStepping(void);

/** One recorded highlight window inside a replay stream. */
struct SHighlight {
    Sint16 FromFrame;
    Sint16 ToFrame;
    Sint32 Score;
};

/** Serialized replay header stored after the memory-card sector prefix. */
struct SVideoHead {
    unsigned long NumFrames;
    struct SHighlight Highlights[5];
    Sint16 NumSkaters;
    Sint16 Skater;
    Sint16 Skater2;
    Sint16 Level;
    Sint16 GGame;
    Sint16 Checksum;
    char VideoFlags;
    char Padding[7];
};

#endif // VIDEO_INC_H
