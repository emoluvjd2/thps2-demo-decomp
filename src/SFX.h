// Public declarations and record types for SFX.cpp.
#ifndef SFX_INC_H
#define SFX_INC_H

#include "TYPES.h"

struct CVector;

/** Start a delayed stereo depth change after the SPU enables reverb. */
static const Sint32 SFX_REVERB_DELAY_TICKS = 240;
static const Sint32 SFX_REVERB_DELAYED_DEPTH = 32;

/** Enabled vertical blank updates remaining before the depth change. */
extern Uint32 SFX_ReverbDepthSetTimer;

/** Volume copied by both looping sound commands in CScriptOnlyBaddy. */
extern Sint32 SFX_v;

/** Retained VAB header bytes in main memory, excluding SPU waveform data. */
extern Sint32 TotalVabUsage;

/** Initializes the SPU and the sound-RAM allocator. */
void SFX_InitAtStart(void);
/** Loads the global VAB and its SFX metadata. */
void SFX_Init(char *filename);
void SFX_SpoolInLevelSFX(const char *name);
void SFX_SpoolOutLevelSFX(void);
void SFX_SpoolInMIDI(const char *name);
void SFX_SpoolOutMIDI(void);
/** Play a sound effect at equal left/right volume. */
Uint32 SFX_PlayX(
    Uint32 sound, Sint16 volume, Sint32 pitchOffset);
Uint32 SFX_PlayLR(Uint32 sound, Sint16 left, Sint16 right,
                        Sint32 pitchOffset);
Uint32 SFX_PlayPos(Uint32 sound, const CVector &position,
                         Sint32 pitchOffset);
Uint16 SFX_GetVoicePitch(Uint32 voiceBits);
void SFX_SetVoicePitch(Uint32 voiceBits, Uint16 pitch);
void SFX_ModifyPos(Uint32 voiceBits, const CVector &position,
                   Sint32 deltaDistance);
void SFX_ModifyVol(Uint32 voiceBits, Sint32 left, Sint32 right);
void SFX_ResetMIDIPausedPriorToPause(void);
void SFX_LevelStart(void);
void SFX_Pause(void);
void SFX_Unpause(void);
void SFX_StopAll(void);
void SFX_Stop(Uint32 voiceBits);
/** Close the sound system. */
void SFX_ShutDown(void);
void SFX_SetReverbType(Uint8 reverbType);
void SFX_ReverbOff(void);
void SFX_SetReverbDepth(Uint8 left, Uint8 right);
void SFX_MIDIFadeOut(Sint32 ticks);
void SFX_MIDIStop(void);
void SFX_MIDIFadeIn(Sint32 ticks);
void SFX_MIDIChannelMute(Uint16 mute);
void SFX_ProcessingPerFrame(void);

#endif // SFX_INC_H
