// Public declarations and record types for SFX.cpp.
#ifndef SFX_INC_H
#define SFX_INC_H

struct CVector;

/** Initializes the SPU and the sound-RAM allocator. */
void SFX_InitAtStart(void);
/** Loads the global VAB and its SFX metadata. */
void SFX_Init(char *filename);
void SFX_SpoolInLevelSFX(const char *name);
void SFX_SpoolInMIDI(const char *name);
void SFX_SpoolOutMIDI(void);
/** Play a sound effect at equal left/right volume. */
unsigned int SFX_PlayX(
    unsigned int sound, short volume, int pitchOffset);
unsigned int SFX_PlayLR(unsigned int sound, short left, short right,
                        int pitchOffset);
unsigned int SFX_PlayPos(unsigned int sound, const CVector &position,
                         int pitchOffset);
unsigned short SFX_GetVoicePitch(unsigned int voiceBits);
void SFX_SetVoicePitch(unsigned int voiceBits, unsigned short pitch);
void SFX_ModifyPos(unsigned int voiceBits, const CVector &position,
                   int deltaDistance);
void SFX_ModifyVol(unsigned int voiceBits, int left, int right);
void SFX_ResetMIDIPausedPriorToPause(void);
void SFX_LevelStart(void);
void SFX_Pause(void);
void SFX_Unpause(void);
void SFX_StopAll(void);
void SFX_Stop(unsigned int voiceBits);
void SFX_SetReverbType(unsigned char reverbType);
void SFX_ReverbOff(void);
void SFX_SetReverbDepth(unsigned char left, unsigned char right);
void SFX_MIDIFadeOut(int ticks);
void SFX_MIDIStop(void);
void SFX_MIDIFadeIn(int ticks);
void SFX_MIDIChannelMute(unsigned short mute);
void SFX_ProcessingPerFrame(void);

#endif // SFX_INC_H
