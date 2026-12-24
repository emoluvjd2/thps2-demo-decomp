#ifndef SOUNDLEVELS_INC_H
#define SOUNDLEVELS_INC_H

#include "TYPES.h"

/** The effects mixer uses a 14-bit gain, while XA uses a byte. */
static const s32 SfxUnityGain = 1 << 14;
static const s32 XaMaxLevel = 255;
static const s32 MenuSoundVolume = SfxUnityGain / 2;
static const s32 MaxSavedVolume = 12;
static const s32 CareerSfxLevelPerVolume = SfxUnityGain / MaxSavedVolume;
static const s32 CareerMusicLevelPerVolume = XaMaxLevel / MaxSavedVolume;

/* Audio-level words, defined by FRONT.cpp. */

/** Global sound-effect volume. */
extern s32 SFXLEVEL;

/** Global streamed-music volume. */
extern s32 XALEVEL;

/** Global MIDI volume. */
extern s32 MIDILEVEL;

#endif // SOUNDLEVELS_INC_H
