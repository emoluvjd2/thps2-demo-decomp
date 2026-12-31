#ifndef VIDEO_INC_H
#define VIDEO_INC_H

#include "TYPES.h"
#include <LIMITS.H>

struct SVideoHead;
struct CBruce;

/** Number of 32-bit words reserved for each player's replay. */
enum { VideoStreamWords = 6144 };

/** Use the stored replay length instead of an explicit last frame. */
enum { VideoNoEndFrame = INT_MAX };

/** Selects full-replay or highlight playback for the active replay. */
extern Sint32 GVideoReplay;

/** What GVideoReplay can say besides the number of a highlight: 0 for nothing, or the whole run. */
enum { ReplayWholeRun = -1, ReplayFirstHighlight = 1 };

/** Replay stream mode used by the recorder and playback engine. */
enum EVideoMode {
    VIDEO_OFF = 0,
    VIDEO_RECORD = 1,
    VIDEO_PLAYBACK = 2,
};

/** Queue a replay play command for a non-looping sound started by SFX_PlayX. */
void Video_SFXPlay(Sint32 Sound, Sint16 Vol, Sint32 PitchOffset);

/** Record one skater blood-splat event in the active replay stream. */
void Video_BloodSplat(CBruce *pSkater, Sint32 BodyPart, Sint32 MaxBloodBits);

/** Record a trick object claimed by one player (1 or 2) in the active replay stream. */
void Video_TrickOb(Sint32 Skater, Sint32 TrickObIndex);

/** Mark the start of one replay highlight window. */
void Video_HighlightStart(CBruce *pSkater);

/** Close the active replay highlight window with its score. */
void Video_HighlightEnd(CBruce *pSkater, Sint32 Score);

/** Sort and merge the recorded highlight windows. */
void Video_SortAndMerge(void);

/** Copy replay metadata into one serialized video header. */
void Video_SetHeader(SVideoHead *Head, Sint32 SkaterNum);

/** Initialize replay storage that persists across level restarts. */
void Video_InitOnce(void);

/** Called when a level starts; does nothing. */
void Video_Init(void);

/** Before a highlight plays, let the objects go through the frames that are skipped. */
void Video_SyncObsIfNeeded(void);

/** Release the active replay buffers and transient state. */
void Video_Cleanup(void);

/** Start recording or playing one skater replay stream. */
void Video_Start(CBruce *pSkater, EVideoMode VMode, Sint32 StartFrame, Sint32 EndFrame);

/** Stop the active replay stream for one skater. */
void Video_Stop(CBruce *pSkater);

/** Record one frame of skater state. */
void Video_Record(CBruce *pSkater);

/** Play back one frame of skater state. */
void Video_Playback(CBruce *pSkater);

/** Apply one frame of paused replay stepping. */
void Video_HandleStepping(void);

/** Free the replay blocks. */
void Video_Delete(void);

/** Load the replay chosen from the memory card; returns 1 on failure. */
Sint32 Video_LoadReplay(void);

/** Collect the extra animations a loaded replay needs. */
void Video_ScanAnimations(void);

/** Whether a replay is playing back. */
bool Video_Playing(void);

/** Most highlights of a replay. */
enum { MAX_HIGHLIGHTS = 5 };

/** One recorded highlight window inside a replay stream. */
struct SHighlight
{
    Sint16 FromFrame;
    Sint16 ToFrame;
    Sint32 Score;
};

/** Serialized replay header stored after the header of a memory card file. */
struct SVideoHead
{
    unsigned long NumFrames;
    SHighlight Highlights[MAX_HIGHLIGHTS];
    Sint16 NumSkaters;
    Uint8 Skaters[2];
    Uint8 Costumes[2];
    Sint16 Level;
    Sint16 GGame;
    Sint16 Checksum;
    char VideoFlags;
    char VideoFlagMask;
    Sint32 VideoMoneyMask[2];
    Sint32 Boards[2];
    /** Skaters whose sets the boards are from. */
    Sint32 BoardOwners[2];
    /** Nothing uses this space. */
    Sint32 Unused[11];
    /** Custom skaters, for the players that use one. */
    char CustomSkater[2][256];
};

#endif // VIDEO_INC_H
