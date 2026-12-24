#ifndef THPS2_M3DINIT_H
#define THPS2_M3DINIT_H

#include "TYPES.h"

struct STexWibItemInfo;

/** Fog interval used when setting up the renderer and the front-end screens. */
static const s32 M3dDefaultFogMinimum = 6000;
static const u32 M3dDefaultFogRange = 2048;

/** Sentinel for an unassigned head, board or wheel model. */
static const s32 NoSkaterPart = -1;

/**
 * Model part index of the skater's head, enlarged by M3dInit_ParsePSX while
 * skaters are loaded with the big-head cheat on; -1 when no part is enlarged.
 */
extern s32 GHeadPart;

/** Vertical offset (the skater's neck stat) applied to the enlarged head. */
extern s32 GHeadUp;

/** Initialize renderer scratch storage and default projection state. */
void M3dInit_InitAtStart(void);

/** Set the display resolution and derived fixed-point pixel aspect. */
void M3dInit_SetResolution(u32 X, u32 Y);

/** Set the renderer's fog interval and normalized depth shift. */
void M3dInit_SetFoggingParams(s32 Dummy, s32 Min, u32 Range);

/** Apply runtime fixups to the models and items in a loaded PSX region. */
void M3dInit_ParsePSX(s32 Region);

/** Mark texture-wibble items whose U or V amplitudes are all below six. */
void M3dInit_FlagZeroWibbles(STexWibItemInfo *pTexWibItemInfo);

#endif // THPS2_M3DINIT_H
