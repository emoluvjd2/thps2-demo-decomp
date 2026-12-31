// CREATE_COLOR.cpp -- RGB/HSV color conversion and HSV palette rebuilding for
// the character editor.

#include "TYPES.h"
#include "CREATE_COLOR.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "PAL.h"

/** Component range, hue circle and Q20 fixed-point limits used by the color conversions. */
enum CreateColorConstants {
    /** Number of values a color component has. */
    COMPONENT_RANGE = 256,
    /** Degrees in one sixth of the color circle, from one pure color to the next. */
    HUE_SLICE = HUE_CIRCLE / 6,
    HSV_FRACBITS = 20,
    /** Both sides of a product give up half of the fraction. */
    HSV_HALF_FRACBITS = HSV_FRACBITS / 2,
    /** Leaves a value in the range of a component, 0-255. */
    HSV_COMPONENT_SHIFT = HSV_FRACBITS - 8,
    HSV_ONE = 1 << HSV_FRACBITS,
    /** The bits of the fraction, and the highest saturation and value. */
    HSV_LOWMASK = HSV_ONE - 1,
    HSV_HUE_CYCLE = HUE_CIRCLE << HSV_FRACBITS,
    HSV_HUE_MAX = HSV_HUE_CYCLE - 1
};

/** The five highest bits of a component, which are those that a palette keeps. */
enum { PaletteKeptBits = PaletteComponentMask << PaletteComponentShift };

// clang-format off
/** Saturation response curve with 33 samples. Nothing uses it. */
Sint32 saturationCurve[33] = {
      8,  12,  14,  18,  24,  36,  46,  60,
     76,  94, 114, 140, 168, 192, 214, 230,
    240, 246, 250, 254, 256, 256, 254, 252,
    246, 230, 210, 192, 180, 168, 154, 130,
      0,
};
// clang-format on

/**
 * Returns the least of three eight-bit color components.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 * @return The smallest component.
 */
Uint8 MIN3(Uint8 r, Uint8 g, Uint8 b)
{
    char min = r;
    if (g < min) min = g;
    if (b < min) min = b;
    return min;
}

/**
 * Returns the greatest of three eight-bit color components.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 * @return The largest component.
 */
Uint8 MAX3(Uint8 r, Uint8 g, Uint8 b)
{
    Uint8 max = r;
    if (max < g) max = g;
    if (max < b) max = b;
    return max;
}

/**
 * Converts an RGB color to Q20 fixed-point HSV components.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 * @param pH  Receives hue in degrees, represented as Q20 fixed point.
 * @param pS  Receives saturation in the Q20 range [0, 1].
 * @param pV  Receives value (largest component / 256) as Q20 fixed point.
 */
void Create_RGB2HSV(Uint8 r, Uint8 g, Uint8 b, Sint32 *pH, Sint32 *pS, Sint32 *pV)
{
    Sint32 min;
    Sint32 max;
    Sint32 delta;
    Sint32 diff;
    Sint32 rotOffset;

    min = MIN3(r, g, b);
    max = MAX3(r, g, b);

    *pV = (max << HSV_FRACBITS) / COMPONENT_RANGE;
    delta = max - min;
    if (max != 0)
    {
        *pS = (delta << HSV_FRACBITS) / max;
    }
    // Black has neither saturation nor hue.
    if (max == 0)
    {
        *pS = 0;
        *pH = 0;
        return;
    }

    if (r == max)
    {
        diff = g - b;
        rotOffset = 0;
    }
    else if (g == max)
    {
        diff = b - r;
        rotOffset = 2;
    }
    else
    {
        diff = r - g;
        rotOffset = 4;
    }

    // For a gray delta is zero, and this divides by it: a mistake of the original.
    *pH = (rotOffset * HSV_ONE + (diff << HSV_FRACBITS) / delta) * HUE_SLICE;
    if (*pH < 0)
    {
        *pH += HSV_HUE_CYCLE;
    }
}

/**
 * Converts Q20 fixed-point HSV components to an RGB color. The hue is brought
 * into one turn of the color circle; saturation and value are limited.
 *
 * @param h  Hue in degrees, represented as Q20 fixed point.
 * @param s  Saturation in the Q20 range [0, 1].
 * @param v  Value as Q20 fixed point; shifted by HSV_COMPONENT_SHIFT it is the 0-255 component.
 * @param pR  Receives the red component (0-255).
 * @param pG  Receives the green component (0-255).
 * @param pB  Receives the blue component (0-255).
 */
void Create_HSV2RGB(Sint32 h, Sint32 s, Sint32 v, Uint8 *pR, Uint8 *pG, Uint8 *pB)
{
    Sint32 i;
    Sint32 f;
    Sint32 p;
    Sint32 q;
    Sint32 t;

    if (h < 0)
    {
        h += HSV_HUE_CYCLE;
    }
    if (h > HSV_HUE_MAX)
    {
        h -= HSV_HUE_CYCLE;
        if (h > HSV_HUE_MAX)
        {
            h -= HSV_HUE_CYCLE;
        }
    }

    if (v > HSV_LOWMASK)
    {
        v = HSV_LOWMASK;
    }
    if (v < 0)
    {
        v = 0;
    }
    if (s > HSV_LOWMASK)
    {
        s = HSV_LOWMASK;
    }
    if (s < 0)
    {
        s = 0;
    }

    if (s == 0)
    {
        v >>= HSV_COMPONENT_SHIFT;
        *pB = v;
        *pG = v;
        *pR = v;
        return;
    }

    h /= HUE_SLICE;
    f = h & HSV_LOWMASK;
    p = (v >> HSV_HALF_FRACBITS) * ((HSV_ONE - s) >> HSV_HALF_FRACBITS);
    q = (v >> HSV_HALF_FRACBITS) * ((HSV_ONE - ((s >> HSV_HALF_FRACBITS) * (f >> HSV_HALF_FRACBITS))) >> HSV_HALF_FRACBITS);
    t = (v >> HSV_HALF_FRACBITS) * ((HSV_ONE - ((s >> HSV_HALF_FRACBITS) * ((HSV_ONE - f) >> HSV_HALF_FRACBITS))) >> HSV_HALF_FRACBITS);
    v >>= HSV_COMPONENT_SHIFT;
    p >>= HSV_COMPONENT_SHIFT;
    q >>= HSV_COMPONENT_SHIFT;
    t >>= HSV_COMPONENT_SHIFT;
    // Each sixth of the color circle has its own order of the components.
    i = (Uint32)h >> HSV_FRACBITS;

    switch (i)
    {
    case 0:
        *pR = v;
        *pG = t;
        *pB = p;
        break;
    case 1:
        *pR = q;
        *pG = v;
        *pB = p;
        break;
    case 2:
        *pR = p;
        *pG = v;
        *pB = t;
        break;
    case 3:
        *pR = p;
        *pG = q;
        *pB = v;
        break;
    case 4:
        *pR = t;
        *pG = p;
        *pB = v;
        break;
    case 5:
        *pR = v;
        *pG = p;
        *pB = q;
        break;
    }
}

/**
 * Copies a CLUT into HSV entries for later palette transforms.
 *
 * @param pPal  Palette structure.
 * @param pDestPalette  Destination HSV entries.
 */
void Create_RememberPalette(tag_S_Pal *pPal, HSV_VALUE *pDestPalette)
{
    Uint16 TempPalette[Palette256ColorCount];
    HSV_VALUE *pEntry32 = pDestPalette;
    Uint16 *pEntry16 = TempPalette;
    Sint32 PalSize = Palette256ColorCount;

    Pal_CopyToMemory(pPal, TempPalette);
    DrawSync(0);
    if ((pPal->flags & PALETTE_16_ENTRY) != 0)
    {
        PalSize = Palette16ColorCount;
    }

    for (Sint32 i = 0; i < PalSize; i++)
    {
        Uint16 color = *pEntry16;
        Uint8 r = (color & PaletteComponentMask) << PaletteComponentShift;
        Uint8 g = (color >> 2) & PaletteKeptBits;
        Uint8 b = (color >> 7) & PaletteKeptBits;
        // Always so: no palette has more colors.
        if (i < Palette256ColorCount)
        {
            Sint32 h = 0;
            Sint32 s = 0;
            Sint32 v = 0;
            Create_RGB2HSV(r, g, b, &h, &s, &v);
            pEntry32->h = h;
            pEntry32->s = s;
            pEntry32->v = v;
            pEntry32->flags = color & PaletteSemiTransparent;
        }
        pEntry16++;
        pEntry32++;
    }
}

/**
 * Returns one remembered color in degrees and in the range 0-255.
 *
 * @param palIndex  Number of the color, counted from one; 0 also means the first.
 * @param pSourcePalette  Remembered HSV entries.
 * @param pH  Receives hue in whole degrees.
 * @param pS  Receives saturation (0-255).
 * @param pV  Receives value (0-255).
 */
void Create_GetSourceHSV(Sint32 palIndex, HSV_VALUE *pSourcePalette, Sint32 *pH, Sint32 *pS, Sint32 *pV)
{
    HSV_VALUE color = *pSourcePalette;

    for (Sint32 i = 0; i < palIndex; i++)
    {
        color = *pSourcePalette++;
    }

    *pH = color.h >> HSV_FRACBITS;
    *pS = (color.s * (COMPONENT_RANGE - 1)) >> HSV_FRACBITS;
    *pV = (color.v * (COMPONENT_RANGE - 1)) >> HSV_FRACBITS;
}

/**
 * Rebuilds a CLUT from remembered HSV values after applying transforms.
 *
 * @param pPal  Palette structure.
 * @param pSourcePalette  Source HSV entries.
 * @param hXForm  Hue offset in whole degrees.
 * @param sXForm  Saturation scale; 128 is neutral.
 * @param vXForm  Value scale; 128 is neutral.
 * @param numToCycle  Number of colors, from the first, that are changed.
 */
void Create_UpdatePalette(tag_S_Pal *pPal, HSV_VALUE *pSourcePalette, Uint16 hXForm, Uint16 sXForm, Uint16 vXForm, Sint32 numToCycle)
{
    Uint16 TempPalette[Palette256ColorCount];
    HSV_VALUE *pEntry32 = pSourcePalette;
    Uint16 *pEntry16 = TempPalette;
    Sint32 PalSize = Palette256ColorCount;

    if ((pPal->flags & PALETTE_16_ENTRY) != 0)
    {
        PalSize = Palette16ColorCount;
    }

    for (Sint32 i = 0; i < PalSize; i++)
    {
        HSV_VALUE bgr = *pEntry32;
        Sint32 h = bgr.h;
        Sint32 s = bgr.s;
        Sint32 v = bgr.v;
        pEntry32++;

        if (i < numToCycle)
        {
            h += hXForm << HSV_FRACBITS;

            s = (s >> HSV_HALF_FRACBITS) * (((sXForm << HSV_FRACBITS) / SATURATION_FULL) >> HSV_HALF_FRACBITS);
            v = (v >> HSV_HALF_FRACBITS) * (((vXForm << HSV_FRACBITS) / SATURATION_FULL) >> HSV_HALF_FRACBITS);
        }

        Uint8 r;
        Uint8 g;
        Uint8 b;
        Create_HSV2RGB(h, s, v, &r, &g, &b);
        r >>= PaletteComponentShift;
        g >>= PaletteComponentShift;
        b >>= PaletteComponentShift;

        // Every color has a trace of red: black would be see-through.
        if (r == 0)
        {
            r = 1;
        }
        // Never so: no palette has more colors.
        if (i >= Palette256ColorCount)
        {
            r = 0;
            g = 0;
            b = 0;
        }

        *pEntry16++ = (bgr.flags & PaletteSemiTransparent) + (b << 10) + (g << 5) + r;
    }

    Pal_StoreFromMemory(pPal, TempPalette);
    DrawSync(0);
}
