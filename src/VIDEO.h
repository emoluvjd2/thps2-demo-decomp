#ifndef VIDEO_INC_H
#define VIDEO_INC_H

#include <LIMITS.H>

struct SVideoHead;
struct CBruce;

/** Number of 32-bit words reserved for each player's replay in the demo. */
enum { VideoStreamWords = 32 };

/** Use the stored replay length instead of an explicit last frame. */
enum { VideoNoEndFrame = INT_MAX };

/** Selects full-replay or highlight playback for the active replay. */
extern int GVideoReplay; // 0x800DA7F4

/** Replay stream mode used by the recorder and playback engine. */
enum EVideoMode
{
    VIDEO_OFF = 0,
    VIDEO_RECORD = 1,
    VIDEO_PLAYBACK = 2,
};

/** Queue a replay play command for a non-looping sound started by SFX_PlayX. */
void Video_SFXPlay(int sound, short volume, int pitchOffset);

/** Record one skater blood-splat event in the active replay stream. */
void Video_BloodSplat(CBruce *skater, int bodyPart, int maxBloodBits);

/** Mark the start of one replay highlight window. */
void Video_HighlightStart(CBruce *skater);

/** Close the active replay highlight window with its score. */
void Video_HighlightEnd(CBruce *skater, int score);

/** Sort and merge the recorded highlight windows. */
void Video_SortAndMerge(void);

/** Copy replay metadata into one serialized video header. */
void Video_SetHeader(SVideoHead *Head, int SkaterNum);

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
                 int StartFrame, int EndFrame);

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
    short FromFrame;
    short ToFrame;
    int Score;
};

/** Serialized replay header stored after the memory-card sector prefix. */
struct SVideoHead {
    unsigned long NumFrames;
    struct SHighlight Highlights[5];
    short NumSkaters;
    short Skater;
    short Skater2;
    short Level;
    short GGame;
    short Checksum;
    char VideoFlags;
    char Padding[7];
};

#endif // VIDEO_INC_H
