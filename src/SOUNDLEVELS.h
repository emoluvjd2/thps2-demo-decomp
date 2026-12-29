#ifndef SOUNDLEVELS_INC_H
#define SOUNDLEVELS_INC_H

#include "TYPES.h"

/** Bits of the volume of an effect. */
enum { SfxGainBits = 14 };
/** Volume at which an effect is not scaled, and the loudest of the streamed music. */
static const Sint32 SfxUnityGain = 1 << SfxGainBits;
static const Sint32 XA_MAX_VOL = 255;
static const Sint32 MaxSoundVolume = SfxUnityGain - 1;
/** Nearly every sound is played at half the gain. */
static const Sint32 NormalSoundVolume = SfxUnityGain / 2;
static const Sint32 MaxSavedVolume = 12;
static const Sint32 CareerSfxLevelPerVolume = SfxUnityGain / MaxSavedVolume;
static const Sint32 CareerMusicLevelPerVolume = XA_MAX_VOL / MaxSavedVolume;

/** Global sound-effect volume. */
extern Sint32 SFXLEVEL;

/** Global streamed-music volume. */
extern Sint32 XALEVEL;

/** Global MIDI volume. */
extern Sint32 MIDILEVEL;

#endif // SOUNDLEVELS_INC_H
