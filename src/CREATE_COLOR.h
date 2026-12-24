// Public color-conversion and palette-transform declarations.
#ifndef CREATE_COLOR_INC_H
#define CREATE_COLOR_INC_H

#include "TYPES.h"

struct tag_S_Pal;

/** Hue, saturation, value, and preserved palette flags for one color. */
struct HSV_VALUE {
    s32 h;
    s32 s;
    s32 v;
    s32 flags;
};

/** Remembers a hardware palette as HSV values. */
void Create_RememberPalette(tag_S_Pal *pPal, HSV_VALUE *pDestPalette);

/** Applies HSV transforms and uploads the resulting hardware palette. */
void Create_UpdatePalette(
    tag_S_Pal *pPal, HSV_VALUE *pSourcePalette,
    u16 hXForm, u16 sXForm,
    u16 vXForm);

#endif // CREATE_COLOR_INC_H
