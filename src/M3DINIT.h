#ifndef THPS2_M3DINIT_H
#define THPS2_M3DINIT_H

struct STexWibItemInfo;

/**
 * Model part index of the skater's head, enlarged by M3dInit_ParsePSX while
 * skaters are loaded with the big-head cheat on; -1 when no part is enlarged.
 */
extern int GHeadPart; // 0x800DC574

/** Vertical offset (the skater's neck stat) applied to the enlarged head. */
extern int GHeadUp; // 0x800DC584

/** Initialize renderer scratch storage and default projection state. */
void M3dInit_InitAtStart(void);

/** Set the display resolution and derived fixed-point pixel aspect. */
void M3dInit_SetResolution(unsigned int X, unsigned int Y);

/** Set the renderer's fog interval and normalized depth shift. */
void M3dInit_SetFoggingParams(int Dummy, int Min, unsigned int Range);

/** Apply runtime fixups to the models and items in a loaded PSX region. */
void M3dInit_ParsePSX(int Region);

/** Mark texture-wibble items whose U or V amplitudes are all below six. */
void M3dInit_FlagZeroWibbles(STexWibItemInfo *pTexWibItemInfo);

/**
 * Board and wheel part indices chosen by M3dInit_ParsePSX while a skater's head
 * is enlarged.
 */
extern int GBoardPart, GWheel1Part, GWheel2Part;

#endif // THPS2_M3DINIT_H
