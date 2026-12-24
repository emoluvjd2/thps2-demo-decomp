// Public declarations and record types for SFX.cpp.
#ifndef SFX_INC_H
#define SFX_INC_H

#include "TYPES.h"

struct CVector;

/** Start a delayed stereo depth change after the SPU enables reverb. */
static const s32 SFX_REVERB_DELAY_TICKS = 240;
static const s32 SFX_REVERB_DELAYED_DEPTH = 32;

/** Enabled vertical blank updates remaining before the depth change. */
extern u32 SFX_ReverbDepthSetTimer;

/** Volume copied by both looping sound commands in CScriptOnlyBaddy. */
extern s32 SFX_v;

/** Retained VAB header bytes in main memory, excluding SPU waveform data. */
extern s32 TotalVabUsage;

/** Initializes the SPU and the sound-RAM allocator. */
void SFX_InitAtStart(void);
/** Loads the global VAB and its SFX metadata. */
void SFX_Init(char *filename);
void SFX_SpoolInLevelSFX(const char *name);
void SFX_SpoolOutLevelSFX(void);
void SFX_SpoolInMIDI(const char *name);
void SFX_SpoolOutMIDI(void);
/** Play a sound effect at equal left/right volume. */
u32 SFX_PlayX(
    u32 sound, s16 volume, s32 pitchOffset);
u32 SFX_PlayLR(u32 sound, s16 left, s16 right,
                        s32 pitchOffset);
u32 SFX_PlayPos(u32 sound, const CVector &position,
                         s32 pitchOffset);
u16 SFX_GetVoicePitch(u32 voiceBits);
void SFX_SetVoicePitch(u32 voiceBits, u16 pitch);
void SFX_ModifyPos(u32 voiceBits, const CVector &position,
                   s32 deltaDistance);
void SFX_ModifyVol(u32 voiceBits, s32 left, s32 right);
void SFX_ResetMIDIPausedPriorToPause(void);
void SFX_LevelStart(void);
void SFX_Pause(void);
void SFX_Unpause(void);
void SFX_StopAll(void);
void SFX_Stop(u32 voiceBits);
/** Close the sound system. */
void SFX_ShutDown(void);
void SFX_SetReverbType(u8 reverbType);
void SFX_ReverbOff(void);
void SFX_SetReverbDepth(u8 left, u8 right);
void SFX_MIDIFadeOut(s32 ticks);
void SFX_MIDIStop(void);
void SFX_MIDIFadeIn(s32 ticks);
void SFX_MIDIChannelMute(u16 mute);
void SFX_ProcessingPerFrame(void);

#endif // SFX_INC_H
