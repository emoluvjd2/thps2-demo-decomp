#ifndef THPS2_M3DINIT_H
#define THPS2_M3DINIT_H

#include "TYPES.h"

struct STexWibItemInfo;

/** Fog interval used when setting up the renderer and the front-end screens. */
static const Sint32 M3dDefaultFogMinimum = 6000;
static const Uint32 M3dDefaultFogRange = 2048;

/** Sentinel for an unassigned head, board or wheel model. */
static const Sint32 NoSkaterPart = -1;

/**
 * Model part index of the skater's head while skaters are loaded with the cheat
 * that widens them, otherwise -1. M3dInit_ParsePSX widens every part of him then,
 * not only the head.
 */
extern Sint32 GHeadPart;

/** The skater's neck stat, for the height of an enlarged head. Nothing uses it. */
extern Sint32 GHeadUp;

/** Initialize renderer scratch storage and default projection state. */
void M3dInit_InitAtStart(void);

/** Set the display resolution and derived fixed-point pixel aspect. */
void M3dInit_SetResolution(Uint32 X, Uint32 Y);

/** Set the renderer's fog interval and normalized depth shift. */
void M3dInit_SetFoggingParams(Sint32 Dummy, Sint32 Min, Uint32 Range);

/** Apply runtime fixups to the models and items in a loaded PSX region. */
void M3dInit_ParsePSX(Sint32 Region);

/** Mark texture-wibble items whose U or V amplitudes are all below six. */
void M3dInit_FlagZeroWibbles(STexWibItemInfo *pTexWibItemInfo);

#endif // THPS2_M3DINIT_H
