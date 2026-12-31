// CREATE_COLOR.h -- RGB/HSV color conversion and HSV palette rebuilding.
#ifndef CREATE_COLOR_INC_H
#define CREATE_COLOR_INC_H

#include "TYPES.h"

struct tag_S_Pal;

/** Degrees of the circle of hues. */
enum { HUE_CIRCLE = 360 };

/** Saturation and value scales that leave a color as it is. */
enum { NeutralSaturationScale = 256, NeutralValueScale = 128 };

/** Saturation or value for Create_UpdatePalette that leaves a color as it is. */
enum { SATURATION_FULL = 128 };

/** Hue, saturation and value that stand for the color a texture already has. */
enum { NoColorChange = -1 };

/** Hue, saturation, value, and preserved palette flags for one color. */
struct HSV_VALUE
{
    Sint32 h;
    Sint32 s;
    Sint32 v;
    Sint32 flags;
};

/** Remembers a hardware palette as HSV values. */
void Create_RememberPalette(tag_S_Pal *pPal, HSV_VALUE *pDestPalette);

/** Applies HSV transforms and uploads the resulting hardware palette. */
void Create_UpdatePalette(tag_S_Pal *pPal, HSV_VALUE *pSourcePalette, Uint16 hXForm, Uint16 sXForm, Uint16 vXForm, Sint32 numToCycle);

/** Returns one remembered color of a palette, counted from one. */
void Create_GetSourceHSV(Sint32 palIndex, HSV_VALUE *pSourcePalette, Sint32 *pH, Sint32 *pS, Sint32 *pV);

/** Converts a hue in degrees, a saturation and a value, each with 20 bits of fraction, to RGB. */
void Create_HSV2RGB(Sint32 h, Sint32 s, Sint32 v, Uint8 *pR, Uint8 *pG, Uint8 *pB);

#endif // CREATE_COLOR_INC_H
