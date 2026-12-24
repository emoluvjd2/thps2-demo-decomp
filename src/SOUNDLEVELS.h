#ifndef SOUNDLEVELS_INC_H
#define SOUNDLEVELS_INC_H

#include "TYPES.h"

/** The effects mixer uses a 14-bit gain, while XA uses a byte. */
static const Sint32 SfxUnityGain = 1 << 14;
static const Sint32 XaMaxLevel = 255;
static const Sint32 MenuSoundVolume = SfxUnityGain / 2;
static const Sint32 MaxSavedVolume = 12;
static const Sint32 CareerSfxLevelPerVolume = SfxUnityGain / MaxSavedVolume;
static const Sint32 CareerMusicLevelPerVolume = XaMaxLevel / MaxSavedVolume;

/* Audio-level words, defined by FRONT.cpp. */

/** Global sound-effect volume. */
extern Sint32 SFXLEVEL;

/** Global streamed-music volume. */
extern Sint32 XALEVEL;

/** Global MIDI volume. */
extern Sint32 MIDILEVEL;

#endif // SOUNDLEVELS_INC_H
