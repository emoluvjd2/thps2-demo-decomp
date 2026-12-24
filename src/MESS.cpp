// MESS.cpp -- On-screen text: animated messages, text measurement and drawing, font loading

#include "TYPES.h"
#include "UTILS.h"
#include "MAIN.h"
#include "DB.h"
#include "MESS.h"
#include "BIGFONTMAPPING.h"
#include "SANIMFRAME.h"
#include "FONT.h"

// Active display buffer (pDoubleBuffer).
#include "PDOUBLEBUFFER.h"

// File I/O and palette services.
#include "FILEIO.h"
#include "PAL.h"
#include "MEM.h"
#include "PACK.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "PANEL.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Runtime glyph placement and texture metadata. */
struct Character {
    Sint32 w;
    Sint32 h;
    Sint32 x;
    Sint32 y;
    Sint32 baseline;
    Uint8 u0;
    Uint8 v0;
    Uint16 clut;
    Uint8 u1;
    Uint8 v1;
    Uint16 tp;
    Uint8 u2;
    Uint8 v2;
    Uint8 u3;
    Uint8 v3;
    Sint32 real_w;
};

/** Loaded font descriptor used by the message renderer. */
struct FontInfo {
    char mFont_name[16];
    Sint32 mNum_chars;
    Character *mChar_table;
    Uint8 mFont_shadow_offset;
    Uint16 mFont_scale;
    Sint32 mChar_sep;
    Sint32 mSpace_width;
};

struct Texture;

enum {
    MessFontHeaderSize = sizeof(Sint32),
    MessFontFileGlyphSize = 4 * sizeof(Sint32),
    MessPaletteColorCount = 16,
    MessPaletteEntrySize = sizeof(Uint16)
};

// Prototypes
Sint32 Mess_TextWidth2(const char *pMessage);
Sint32 Mess_TextHeight2(const char *pMessage);
Sint32 Mess_TextHeightAboveBaseline2(const char *pMessage);
Sint32 Mess_TextHeightBelowBaseline2(const char *pMessage);
static Message *CreateMessage(void);
void Mess_DeleteMessage(Message *pMessage);
Sint32 GetCharIndex(char ch);
void Mess_SetNewFont(Uint8 which);

// Message programs and font table
#define MESSAGE_PROGRAM(duration, start_scale, end_scale, color_cycle, next_offset) \
    {                                                                            \
        duration, 1, 0, start_scale, end_scale,                                  \
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff,                                     \
        0, 0, 0x100, 0x5a, 0x100, 0x5a, 0, color_cycle, next_offset             \
    }

/** Standard zoom-in, hold, and zoom-out message animation. */
SMessageProg Messprog_Zoom[5] = {
    MESSAGE_PROGRAM(5, 0, 384, 0, 1),
    MESSAGE_PROGRAM(1, 384, 384, 0, 1),
    MESSAGE_PROGRAM(4, 384, 256, 0, 1),
    MESSAGE_PROGRAM(10, 256, 256, 0, 1),
    MESSAGE_PROGRAM(15, 256, 0, 0, 0),
};

/** Goal/tape notification variant with color cycling enabled. */
SMessageProg Messprog_Goal[5] = {
    MESSAGE_PROGRAM(5, 0, 384, 1, 1),
    MESSAGE_PROGRAM(1, 384, 384, 1, 1),
    MESSAGE_PROGRAM(4, 384, 256, 1, 1),
    MESSAGE_PROGRAM(30, 256, 256, 1, 1),
    MESSAGE_PROGRAM(15, 256, 0, 1, 0),
};

/** Runtime font descriptors populated by Mess_LoadFont. */
FontInfo Font_table[10] = {{0}};

#undef MESSAGE_PROGRAM

// Loaded-font count, current font and the active message list.
Sint32 Num_fonts = 0;
Sint32 Current_font = 0;
Message *pMessages = 0;

// Text drawing state: justification, packed colour and GPU command, legacy
// font scale, ordering-table bucket, and fade level.
static Uint8 TextJustification = 0;

// The GPU command occupies the high byte of the first colour word.
static const Uint32 MessSemiTransparent = 2 << 24;
static const Uint32 MessQuadCommand = 0x2C << 24;
static const Uint32 MessTranslucentQuadCommand = MessQuadCommand | MessSemiTransparent;
static const Uint32 MessTranslucentGlyphCommand = (0x3C << 24) | MessSemiTransparent;

static Uint32 FlagsBGR = MessQuadCommand | 0x808080;
static Uint16 Scale = 0;
static Uint16 Sort = 0;
Sint32 MessFade = 64;

/** Text colour saved by an inline colour code and restored by the reset code. */
static Uint32 LastFlagsBGR;

// CLUT of the most recently loaded font, and the loaded-font renderer switch.
Uint16 Clut;
Uint8 NewFont;

// Functions

/**
 * Set the horizontal justification used by subsequent text drawing.
 *
 * @param j  Text alignment: centered (0), left (1), or right (2).
 */
void Mess_SetTextJustify(Uint8 j)
{
    TextJustification = j;
}

/**
 * Set the text scale: the current loaded font's scale in new-font mode,
 * otherwise the legacy big-font scale.
 *
 * @param scale  8.8 fixed-point text scale.
 */
void Mess_SetScale(Sint32 scale)
{
    if (NewFont)
    {
        Mess_SetFontScale(scale);
    }
    else
    {
        Scale = scale;
    }
}

/**
 * Get the text scale: the current loaded font's scale in new-font mode,
 * otherwise the legacy big-font scale.
 *
 * @return The active 8.8 fixed-point text scale.
 */
Sint32 Mess_GetScale(void)
{
    if (NewFont)
    {
        return Mess_GetFontScale();
    }
    else
    {
        return Scale;
    }
}

/**
 * Set the ordering-table bucket used for text drawn outside the panel list.
 *
 * @param sort  Panel ordering-table bucket used for emitted primitives.
 */
void Mess_SetSort(Sint32 sort)
{
    Sort = sort;
}

/** Pack the red, green and blue bytes in GPU order. */
static inline Uint32 Mess_PackRGB(Uint8 r, Uint8 g, Uint8 b)
{
    return (b << 16) | (g << 8) | r;
}

/**
 * Set the text colour, packed with the textured-quad GPU command into FlagsBGR.
 *
 * @param r  Red level of the text colour.
 * @param g  Green level of the text colour.
 * @param b  Blue level of the text colour.
 * @param semitrans  Whether to select the semitransparent GPU command.
 */
void Mess_SetRGB(Uint8 r, Uint8 g, Uint8 b, Sint32 semitrans)
{
    FlagsBGR = Mess_PackRGB(r, g, b);
    FlagsBGR |= (semitrans ? MessTranslucentQuadCommand : MessQuadCommand);
}

/**
 * Draw text through the panel primitive list (Mess_DrawText with IsPanel set).
 *
 * @param x  Screen X of the justification anchor.
 * @param y  Screen Y of the text baseline.
 * @param pMessage  Null-terminated text to draw.
 * @param Angle  Legacy solid-text selector forwarded to Mess_DrawText.
 * @param FireRGB  Reserved fire-effect colour argument.
 * @param FireSquash  Reserved fire-effect squash argument.
 * @return The rendered text width.
 */
Sint32 Mess_DrawPanelText(Sint32 x, Sint32 y, const char *pMessage, Sint32 Angle, Uint32 FireRGB, Sint32 FireSquash)
{
    return Mess_DrawText(x, y, pMessage, Angle, FireRGB, FireSquash, 1);
}

/**
 * Measure text width in the legacy big font.
 *
 * Characters without a glyph count as 10 pixels before scaling.
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The scaled width plus 3 pixels of spacing per drawn glyph.
 */
Sint32 Mess_TextWidth2(const char *pMessage)
{
    const char *pScan = pMessage;
    Sint32 Length = 0;
    Sint32 NumLetters = 0;
    while (*pScan)
    {
        Sint32 frame = BigFont_Mapping[*pScan];
        if (frame == 254)
            frame = -1;
        if (frame == 253)
            frame = -1;
        if (frame == 252)
            frame = -1;
        if (frame == 251)
            frame = -1;
        if (frame == 249)
            frame = -1;
        if (frame == 248)
            frame = -1;
        if (frame == 250)
            frame = -1;
        if (frame == 0xFF)
            frame = -1;
        if (frame >= 0)
        {
            NumLetters++;
            Length += BigFontAnim[frame].Width +
                      BigFontAnim[frame].OffX;
        }
        else
        {
            Length += 10;
        }
        pScan++;
    }
    Length = Length * Scale >> 8;
    return Length + NumLetters * 3;
}

/**
 * Measure the tallest glyph of text in the legacy big font.
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The tallest glyph height, scaled by the legacy text scale.
 */
Sint32 Mess_TextHeight2(const char *pMessage)
{
    const char *pScan = pMessage;
    Sint32 Height = 0;
    while (*pScan)
    {
        Sint32 frame = BigFont_Mapping[*pScan];
        if (frame == 254)
            frame = -1;
        if (frame == 253)
            frame = -1;
        if (frame == 252)
            frame = -1;
        if (frame == 251)
            frame = -1;
        if (frame == 249)
            frame = -1;
        if (frame == 248)
            frame = -1;
        if (frame == 250)
            frame = -1;
        if (frame == 0xFF)
            frame = -1;
        if (frame >= 0)
        {
            Sint32 temp = BigFontAnim[frame].Height;
            if (Height < temp)
            {
                Height = temp;
            }
        }
        pScan++;
    }
    return Height * Scale >> 8;
}

/**
 * Measure text height above the baseline in the legacy big font, which is its
 * full height (Mess_TextHeight2).
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The legacy font height above the baseline.
 */
Sint32 Mess_TextHeightAboveBaseline2(const char *pMessage)
{
    return Mess_TextHeight2(pMessage);
}

/**
 * Measure text height below the baseline in the legacy big font.
 *
 * @param pMessage  Null-terminated text to measure (unused).
 * @return Always zero.
 */
Sint32 Mess_TextHeightBelowBaseline2(const char *pMessage)
{
    return 0;
}

/**
 * Allocate a message and insert it at the head of the pMessages list.
 *
 * @return The new, otherwise uninitialized message.
 */
static Message *CreateMessage(void)
{
    Message *pNew = (Message *)Mem_New(sizeof(Message), 0, 1);
    Message *old = pMessages;
    pNew->pPrevious = 0;
    pMessages = pNew;
    pNew->pNext = old;
    if (old)
    {
        old->pPrevious = pNew;
    }
    return pNew;
}

/**
 * Unlink a message from the active message list and free it.
 *
 * @param pMessage  Message to delete.
 */
void Mess_DeleteMessage(Message *pMessage)
{
    Message *next = pMessage->pNext;
    if (next)
    {
        next->pPrevious = pMessage->pPrevious;
    }
    Message *previous = pMessage->pPrevious;
    if (previous)
    {
        previous->pNext = pMessage->pNext;
    }
    if (pMessage == pMessages)
    {
        pMessages = pMessage->pNext;
    }
    Mem_Delete(pMessage);
}

/**
 * Free every active message and empty the pMessages list.
 */
void Mess_DeleteAll(void)
{
    Message *pMessage = pMessages;
    Message *pNext;
    if (pMessage)
        pNext = pMessage->pNext;
    while (pMessage)
    {
        Mem_Delete(pMessage);
        pMessage = pNext;
        if (pMessage)
            pNext = pMessage->pNext;
    }
    pMessages = 0;
}

/**
 * Start displaying an animated on-screen message.
 *
 * @param pText  Text to display; the pointer is stored, not copied.
 * @param pProg  First step of the message's animation program.
 * @param recenter  Whether the message participates in vertical recentering.
 * @param xOffset  Horizontal offset from the animation-program position.
 * @param yOffset  Vertical offset from the animation-program position.
 * @return The new message.
 */
Message *Mess_Message(const char *pText, SMessageProg *pProg, bool recenter, Sint16 xOffset, Sint16 yOffset)
{
    Message *pNew = CreateMessage();
    pNew->pText = (char *)pText;
    pNew->pProg = pProg;
    pNew->T = 0;
    pNew->T_total = 0;
    pNew->recenter = recenter;
    pNew->xOffset = xOffset;
    pNew->yOffset = yOffset;
    return pNew;
}

/**
 * Advance every active message's animation timer.
 *
 * A message whose current program step has run its Duration moves on by the
 * step's NextOff; an offset of 0 deletes the message and 0x7F holds the final
 * step.
 */
void Mess_Update(void)
{
    Message *pMess = pMessages;
    Message *pNext;
    if (pMess)
        pNext = pMess->pNext;
    while (pMess)
    {
        SMessageProg *pProg = pMess->pProg;
        if (pMess->T >= pProg->Duration)
        {
            Sint32 nextProg = pProg->NextOff;
            if (nextProg == 0)
            {
                Mess_DeleteMessage(pMess);
            }
            else if (nextProg != 127)
            {
                pMess->pProg = pProg + nextProg;
                pMess->T = 0;
                pMess->T_total++;
            }
        }
        else
        {
            pMess->T++;
            pMess->T_total++;
        }
        pMess = pNext;
        if (pMess)
            pNext = pMess->pNext;
    }
}

/** Interpolate an animation value with integer division toward zero. */
static inline Sint32 Mess_Interpolate(Sint32 start, Sint32 end, Sint32 elapsed, Sint32 duration)
{
    return start + (end - start) * elapsed / duration;
}

/**
 * Draw every active message at its current animation state.
 *
 * Scale, colour, position and the solid-text selector are interpolated between
 * the program step's start and end values. Flashing steps skip alternate
 * intervals. Messages marked for recentering are stacked 32 pixels apart
 * around the program's Y position.
 */
void Mess_Display(void)
{
    const Sint32 lineSpacing = 32;
    Message *pMess;
    Sint32 i = 0;
    for (pMess = pMessages; pMess; pMess = pMess->pNext)
    {
        if (pMess->recenter)
            i++;
    }

    Sint32 y_offset = (i - 1) * (lineSpacing / 2);
    for (pMess = pMessages; pMess; pMess = pMess->pNext)
    {
        const SMessageProg *pProg = pMess->pProg;
        if (pProg->FlashDuration && ((pMess->T / pProg->FlashDuration) & 1) == 0)
            continue;

        TextJustification = pProg->Justify;
        const Uint16 Dur = pProg->Duration;
        Scale = pProg->StartScale +
            (pProg->EndScale - pProg->StartScale) * pMess->T / Dur;
        Mess_SetScale(Scale);

        const Uint8 r = pProg->StartR +
            (pProg->EndR - pProg->StartR) * pMess->T / Dur;
        const Uint8 g = pProg->StartG +
            (pProg->EndG - pProg->StartG) * pMess->T / Dur;
        const Uint8 b = pProg->StartB +
            (pProg->EndB - pProg->StartB) * pMess->T / Dur;
        FlagsBGR = Mess_PackRGB(r, g, b);
        const Uint8 semitrans = pProg->Semitrans;
        FlagsBGR |= (semitrans ? MessTranslucentQuadCommand : MessQuadCommand);

        if (pProg->ColorCycle)
            Mess_SetRGB((Xblanks % 20) * 12, 100, 100, 0);

        Sint32 TextY = Mess_Interpolate(pProg->StartY, pProg->EndY, pMess->T, Dur)
                    + pMess->yOffset;
        Sint32 TextX = Mess_Interpolate(pProg->StartX, pProg->EndX, pMess->T, Dur)
                    + pMess->xOffset;
        if (pMess->recenter)
        {
            TextY += y_offset;
            y_offset -= lineSpacing;
        }

        const Sint32 angle = Mess_Interpolate(pProg->StartAngle, pProg->EndAngle,
                                           pMess->T, Dur);
        Mess_DrawPanelText(TextX, TextY, pMess->pText, angle, 0, 256);
    }
}

/**
 * Measure rendered text width with either the legacy big font or the current
 * loaded font. Formatting codes take no space.
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The scaled width of all drawable characters and spaces.
 */
Sint32 Mess_TextWidth(const char *pMessage)
{
    if (!NewFont)
    {
        return Mess_TextWidth2(pMessage);
    }
    const char *pScan = pMessage;
    Sint32 Length = 0;
    while (*pScan)
    {
        Sint32 c = GetCharIndex(*pScan);
        if ((c >= 251 && c <= 253) || c == 249 || c == 248 || c == 254 || c == 250)
        {
            // Formatting codes take no space.
        }
        else if (c == 0xFF)
        {
            Length += ((Font_table[Current_font].mSpace_width + Font_table[Current_font].mChar_sep) *
                       Font_table[Current_font].mFont_scale) >> 8;
        }
        else
        {
            Length += ((Font_table[Current_font].mChar_table[c].real_w +
                        Font_table[Current_font].mChar_sep) *
                       Font_table[Current_font].mFont_scale) >> 8;
        }
        pScan++;
    }
    return Length;
}

/**
 * Measure the deepest glyph extent below the baseline in the current font.
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The scaled maximum glyph extent below the baseline.
 */
Sint32 Mess_TextHeightBelowBaseline(const char *pMessage)
{
    if (!NewFont)
    {
        return Mess_TextHeightBelowBaseline2(pMessage);
    }
    const char *pScan = pMessage;
    Sint32 Height = 0;
    while (*pScan)
    {
        Sint32 c = GetCharIndex(*pScan);
        Sint32 temph = 0;
        if (!((c >= 251 && c <= 253) || c == 249 || c == 248 || c == 254 || c == 250 || c == 0xFF))
        {
            temph = Font_table[Current_font].mChar_table[c].h -
                    Font_table[Current_font].mChar_table[c].baseline;
        }
        if (Height < temph)
        {
            Height = temph;
        }
        pScan++;
    }
    return (Height * Font_table[Current_font].mFont_scale) >> 8;
}

/**
 * Measure the tallest glyph extent above the baseline in the current font.
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The scaled maximum glyph baseline height.
 */
Sint32 Mess_TextHeightAboveBaseline(const char *pMessage)
{
    if (!NewFont)
    {
        return Mess_TextHeightAboveBaseline2(pMessage);
    }
    const char *pScan = pMessage;
    Sint32 Height = 0;
    while (*pScan)
    {
        Sint32 c = GetCharIndex(*pScan);
        Sint32 temph;
        if ((c >= 251 && c <= 253) || c == 249 || c == 248 || c == 254 || c == 250 || c == 0xFF)
        {
            temph = 0;
        }
        else
        {
            temph = Font_table[Current_font].mChar_table[c].baseline;
        }
        if (Height < temph)
        {
            Height = temph;
        }
        pScan++;
    }
    return (Height * Font_table[Current_font].mFont_scale) >> 8;
}

/**
 * Measure total text height: the heights above and below the baseline in the
 * current loaded font, or the legacy big-font height.
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The total scaled text height.
 */
Sint32 Mess_TextHeight(const char *pMessage)
{
    if (!NewFont)
    {
        return Mess_TextHeight2(pMessage);
    }
    return Mess_TextHeightAboveBaseline(pMessage) +
           Mess_TextHeightBelowBaseline(pMessage);
}

/**
 * Map a character to a glyph index in the current font, or to a formatting
 * code: 0xFF space, 0xFE restore the saved colour, 0xFD/0xFC/0xFB/0xF9/0xF8
 * switch to a highlight colour, 0xFA toggle the text scale. Fonts with fewer
 * than 15 glyphs contain only the digits and ':'.
 *
 * @param ch  Character to map into the current font's glyph table.
 * @return A glyph index, formatting control code, or fallback glyph index.
 */
Sint32 GetCharIndex(char ch)
{
    if (Font_table[Current_font].mNum_chars < 15)
    {
        if (ch >= '0' && ch <= '9')
            return ch - '0';
        if (ch == ':')
            return 10;
        return 0;
    }

    if (ch == ' ')
        return 0xFF;
    if (ch == '[')
        return 254;
    if (ch == ']')
        return 253;
    if (ch == '{')
        return 254;
    if (ch == '}')
        return 252;
    if (ch == '<')
        return 254;
    if (ch == '>')
        return 251;
    if (ch == '|')
        return 254;
    if (ch == '`')
        return 249;
    if (ch == '~')
        return 254;
    if (ch == '&')
        return 248;
    if (ch == '^')
        return 250;

    if (ch >= 'A' && ch <= 'Z')
        return ch - 'A';
    if (ch >= 'a' && ch <= 'z')
        return ch - 'a';
    if (ch >= '0' && ch <= '9')
        return ch - 22;
    switch (ch)
    {
    case '!':
        return 37;
    case ':':
        return 38;
    case '.':
        return 39;
    case ',':
        return 40;
    case '-':
    case '_':
        return 41;
    case '%':
        return 42;
    case '+':
        return 43;
    case '\'':
        if (Font_table[Current_font].mNum_chars >= 45)
            return 44;
        // Fall through to the question mark in fonts without an apostrophe.
    case '?':
        return 36;
    case '#':
        return 45;
    case '"':
        return 46;
    case '&':
        return 47;
    case '@':
        return 48;
    default:
        return 36;
    }
}

/**
 * Draw text in the current loaded font, from the last character to the first.
 *
 * Each glyph is a Gouraud-shaded textured quad plus two grey semitransparent
 * copies, one shifted by the font's shadow offset. Inline formatting codes
 * (see GetCharIndex) change the colour or scale. Drawing stops early when the
 * primitive buffer is full.
 *
 * @param x  Screen X of the justification anchor.
 * @param y  Screen Y of the text baseline.
 * @param pMessage  Null-terminated text to draw.
 * @param DrawSolid  Whether glyphs use the solid rather than semitransparent path.
 * @param FireRGB  Reserved fire-effect colour argument.
 * @param FireSquash  Reserved fire-effect squash argument.
 * @param IsPanel  Whether to submit primitives through Panel_addPrim.
 * @return The rendered text width.
 */
Sint32 Mess_DrawText(Sint32 x, Sint32 y, const char *pMessage, Sint32 DrawSolid, Uint32 FireRGB, Sint32 FireSquash, bool IsPanel)
{
    const char *pScan;
    Sint32 Off;
    Sint32 length;
    Sint32 currentScale;
    Sint32 useCurrentScale;
    Sint32 ScreenX;
    Uint32 shadow_off;
    Sint32 n;
    Sint32 char_count;

    length = Mess_TextWidth(pMessage);
    currentScale = Mess_GetScale();
    useCurrentScale = 1;

    switch (TextJustification)
    {
    case 0:
        Off = -length / 2;
        break;
    case 2:
        Off = -length;
        break;
    case 1:
        Off = 0;
        break;
    }

    shadow_off = ((Uint32)(Font_table[Current_font].mFont_shadow_offset *
                                 Font_table[Current_font].mFont_scale) >> 8) *
                 0x10001;

    ScreenX = x + Off;
    pScan = pMessage;
    ScreenX += length;
    char_count = strlen(pScan);
    pScan += char_count;

    while (char_count)
    {
        POLY_GT4 *apoly;
        POLY_FT4 *shadow;
        POLY_FT4 *anothershadow;
        Uint8 *newppoly;
        Uint8 LargestRGB;

        --pScan;
        --char_count;
        n = GetCharIndex(*pScan);

        if (n == 250)
        {
            useCurrentScale = !useCurrentScale;
            Mess_SetScale(useCurrentScale ? currentScale : 256);
            continue;
        }
        if (n == 254)
        {
            FlagsBGR = LastFlagsBGR;
            continue;
        }
        if (n == 253)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(0, 128, 0xFF, 0);
            continue;
        }
        if (n == 252)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(0xFF, 128, 0, 0);
            continue;
        }
        if (n == 251)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(64, 64, 64, 0);
            continue;
        }
        if (n == 249)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(128, 64, 64, 0);
            continue;
        }
        if (n == 248)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(64, 128, 64, 0);
            continue;
        }
        if (n == 0xFF)
        {
            ScreenX -= ((Font_table[Current_font].mSpace_width +
                         Font_table[Current_font].mChar_sep) *
                        Font_table[Current_font].mFont_scale) >> 8;
            continue;
        }

        ScreenX -= ((Font_table[Current_font].mChar_table[n].real_w +
                     Font_table[Current_font].mChar_sep) *
                    Font_table[Current_font].mFont_scale) >> 8;

        apoly = (POLY_GT4 *)pPoly;
        shadow = (POLY_FT4 *)(apoly + 1);
        anothershadow = shadow + 1;
        newppoly = (Uint8 *)(anothershadow + 1);
        if (PolyBufferEnd < newppoly)
            return length;
        pPoly = (Uint32 *)newppoly;

        const Uint32 glyph = (FlagsBGR & 0x00FFFFFF) + MessTranslucentGlyphCommand;
        memcpy(&apoly->r0, &glyph, sizeof(P_CODE));
        memcpy(&apoly->r1, &FlagsBGR, sizeof(P_CODE));
        memcpy(&apoly->r2, &FlagsBGR, sizeof(P_CODE));
        memcpy(&apoly->r3, &FlagsBGR, sizeof(P_CODE));

        // The high byte counts the packet words following the tag.
        apoly->tag = (sizeof(*apoly) / sizeof(Uint32) - 1) << 24;

        // u0 and u1 share their words with the CLUT and texture page.
        const Character *characters = Font_table[Current_font].mChar_table;
        Uint32 u0, u1;
        memcpy(&u0, &characters[n].u0, sizeof(u0));
        memcpy(&u1, &characters[n].u1, sizeof(u1));
        Uint32 u2 = 0, u3 = 0;
        memcpy(&u2, &characters[n].u2, sizeof(Uint16));
        memcpy(&u3, &characters[n].u3, sizeof(Uint16));
        if (Font_table[Current_font].mFont_scale > 256)
        {
            u1--;
            // Each packed pair has U in the low byte and V in the high byte.
            u2 = Uint16(u2 - 256);
            u3 = Uint16(u3 - 257);
        }
        memcpy(&apoly->u0, &u0, sizeof(u0));
        memcpy(&apoly->u1, &u1, sizeof(u1));
        memcpy(&apoly->u2, &u2, sizeof(Uint16));
        memcpy(&apoly->u3, &u3, sizeof(Uint16));

        apoly->x0 = ScreenX;
        apoly->y0 = y - ((Font_table[Current_font].mChar_table[n].baseline *
                          Font_table[Current_font].mFont_scale) >> 8);
        apoly->x1 = ScreenX + (((Font_table[Current_font].mChar_table[n].w << 2) *
                               Font_table[Current_font].mFont_scale) >> 8);
        apoly->y1 = apoly->y0;
        apoly->x2 = ScreenX;
        apoly->y2 = apoly->y0 + ((Font_table[Current_font].mChar_table[n].h *
                                  Font_table[Current_font].mFont_scale) >> 8);
        apoly->x3 = apoly->x1;
        apoly->y3 = apoly->y2;

        setSemiTrans(apoly, 0);
        if (!DrawSolid)
        {
            setSemiTrans(apoly, 1);
            apoly->tpage = (apoly->tpage & 0xFF9F) | 0x20;
        }

        // Both shadows use the glyph texture and corners.
        shadow->tag = (sizeof(*shadow) / sizeof(Uint32) - 1) << 24;
        memcpy(&shadow->r0, &FlagsBGR, sizeof(P_CODE));
        memcpy(&shadow->u0, &u0, sizeof(u0));
        memcpy(&shadow->u1, &u1, sizeof(u1));
        memcpy(&shadow->u2, &u2, sizeof(Uint16));
        memcpy(&shadow->u3, &u3, sizeof(Uint16));
        setXY4(shadow,
               apoly->x0, apoly->y0,
               apoly->x1, apoly->y1,
               apoly->x2, apoly->y2,
               apoly->x3, apoly->y3);
        setSemiTrans(shadow, 1);
        setRGB0(shadow, 128, 128, 128);
        shadow->tpage = (shadow->tpage & 0xFF9F) | 0x40;

        // Copy the shadow quad to anothershadow, then move all four vertices
        // of the first shadow right and down by the shadow offset (shadow_off
        // adds the same amount to both x and y).
        {
            Uint32 w0, w1, w2, w3;
            Uint32 *shadowWords = (Uint32 *)shadow;
            Uint32 *otherShadowWords = (Uint32 *)anothershadow;

            w0 = shadowWords[0];
            w1 = shadowWords[1];
            w2 = shadowWords[2];
            w3 = shadowWords[3];
            otherShadowWords[0] = w0;
            otherShadowWords[1] = w1;
            otherShadowWords[2] = w2;
            otherShadowWords[3] = w3;
            w2 += shadow_off;
            shadowWords[2] = w2;

            w0 = shadowWords[4];
            w1 = shadowWords[5];
            w2 = shadowWords[6];
            w3 = shadowWords[7];
            otherShadowWords[4] = w0;
            otherShadowWords[5] = w1;
            otherShadowWords[6] = w2;
            otherShadowWords[7] = w3;
            w0 += shadow_off;
            shadowWords[4] = w0;
            w2 += shadow_off;
            shadowWords[6] = w2;

            w0 = shadowWords[8];
            w1 = shadowWords[9];
            otherShadowWords[8] = w0;
            otherShadowWords[9] = w1;
            w0 += shadow_off;
            shadowWords[8] = w0;
        }
        LargestRGB = 128;
        setRGB0(anothershadow, LargestRGB, LargestRGB, LargestRGB);
        setSemiTrans(anothershadow, 1);
        anothershadow->tpage = (anothershadow->tpage & 0xFF9F) | 0x40;

        if (IsPanel)
        {
            Panel_addPrim(apoly);
            Panel_addPrim(anothershadow);
            Panel_addPrim(shadow);
        }
        else
        {
            addPrim(pDoubleBuffer->PanelOT + Sort, apoly);
            addPrim(pDoubleBuffer->PanelOT + Sort, anothershadow);
            addPrim(pDoubleBuffer->PanelOT + Sort, shadow);
        }
    }

    return length;
}

/**
 * Install a font from a loaded font file, enable the loaded-font renderer, and
 * make the font current.
 *
 * Uploads the font's 16-colour palette and each glyph image to VRAM, builds
 * the glyph table, and frees the file buffer. If a font with the same name is
 * already loaded, that font is selected instead.
 *
 * @param filename  Font name recorded in the font table.
 * @param file_buffer  Serialized font metadata, palette, and glyph pixels;
 *                     freed by this call.
 * @param char_sep  Inter-glyph spacing, or -1 to derive it from glyph zero.
 * @param shadow_offset  Shadow displacement, or -1 to derive it from glyph zero.
 * @param width  Glyph advance width: -1 uses each glyph's own width, 0 uses
 *               glyph zero's width for every glyph, otherwise this fixed width.
 * @return The installed font-table index, or 0 when the font was already loaded.
 */
Sint32 Mess_LoadFont(char *filename, char *file_buffer, Sint32 char_sep, Sint32 shadow_offset, Sint32 width)
{
    Sint32 this_font;
    Sint32 clutx;
    Sint32 cluty;
    Uint16 *clut;
    RECT r;
    char *db;
    Sint32 x;
    Sint32 y;

    Mess_SetNewFont(1);

    this_font = Num_fonts;
    {
        Sint32 the_font;
        for (the_font = 0; the_font < Num_fonts; the_font++)
        {
            if (Font_table[the_font].mChar_table)
            {
                if (strcmp(Font_table[the_font].mFont_name, filename) == 0)
                {
                    Mem_Delete(file_buffer);
                    Current_font = the_font;
                    return 0;
                }
            }
            else
            {
                this_font = the_font;
            }
        }
    }

    Pack_NoBottom = 1;
    Pack_NoRight = 1;
    if (this_font == Num_fonts)
    {
        Num_fonts = this_font + 1;
    }

    {
        Sint32 the_font = this_font;
        Font_table[the_font].mNum_chars = *(Sint32 *)file_buffer;
        strcpy(Font_table[the_font].mFont_name, filename);

        clutx = Pal16X;
        cluty = Pal16Y + GetFree16Slot();
        clut = (Uint16 *)Mem_New(
            MessPaletteColorCount * MessPaletteEntrySize, 1, 1);
        for (Sint32 i = 0; i < MessPaletteColorCount; i++)
        {
            clut[i] = *(Uint16 *)(file_buffer +
                                         Font_table[this_font].mNum_chars * MessFontFileGlyphSize +
                                         MessFontHeaderSize + i * MessPaletteEntrySize);
        }
    }

    r.x = clutx;
    r.y = cluty;
    r.w = 16;
    r.h = 1;
    LoadImage(&r, (unsigned long *)clut);
    Mem_Delete(clut);
    Clut = GetClut(clutx, cluty);

    Font_table[this_font].mChar_table =
        (Character *)Mem_New(Font_table[this_font].mNum_chars * sizeof(Character), 0, 1);
    Font_table[this_font].mFont_scale = 256;
    if (!Font_table[this_font].mChar_table)
    {
        printf("\nmemory error");
    }

    {
        Sint32 i;
        // Glyph records (width, height, baseline, real width) follow the
        // character count; the palette and pixel data follow them.
        char *tb = file_buffer + sizeof(Sint32);
        db = file_buffer +
             (Font_table[this_font].mNum_chars * MessFontFileGlyphSize +
              MessFontHeaderSize) +
             MessPaletteColorCount * MessPaletteEntrySize;
        for (i = 0; i < Font_table[this_font].mNum_chars; i++)
        {
            Sint32 w = ((Sint32 *)tb)[0];
            Sint32 h = ((Sint32 *)tb)[1];
            RECT r;

            Pack_Pack(0, w * 4, h, &x, &y, 4, 0, 0);

            r.x = x;
            r.y = y;
            r.w = w;
            r.h = h;
            LoadImage(&r, (unsigned long *)db);
            DrawSync(0);

            Font_table[this_font].mChar_table[i].x = x;
            Font_table[this_font].mChar_table[i].y = y;
            Font_table[this_font].mChar_table[i].w = w;
            Font_table[this_font].mChar_table[i].h = h;
            Font_table[this_font].mChar_table[i].baseline = ((Sint32 *)tb)[2];

            if (width == -1 || (width == 0 && i == 0))
            {
                Font_table[this_font].mChar_table[i].real_w = ((Sint32 *)tb)[3];
            }
            else if (width == 0)
            {
                Font_table[this_font].mChar_table[i].real_w =
                    Font_table[this_font].mChar_table[0].real_w;
            }
            else
            {
                Font_table[this_font].mChar_table[i].real_w = width;
            }

            Font_table[this_font].mChar_table[i].u0 = x << 2;
            Font_table[this_font].mChar_table[i].v0 = y;
            Font_table[this_font].mChar_table[i].u1 =
                Font_table[this_font].mChar_table[i].u0 + w * 4;
            Font_table[this_font].mChar_table[i].v1 =
                Font_table[this_font].mChar_table[i].v0;
            Font_table[this_font].mChar_table[i].u2 =
                Font_table[this_font].mChar_table[i].u0;
            Font_table[this_font].mChar_table[i].v2 =
                Font_table[this_font].mChar_table[i].v0 + h;
            Font_table[this_font].mChar_table[i].u3 =
                Font_table[this_font].mChar_table[i].u1;
            Font_table[this_font].mChar_table[i].v3 =
                Font_table[this_font].mChar_table[i].v2;
            Font_table[this_font].mChar_table[i].tp = GetTPage(0, 0, x, y);
            Font_table[this_font].mChar_table[i].clut = Clut;

            Sint32 pixels = w * h;
            Sint32 oddBytes = pixels & 1;
            oddBytes <<= 1;
            pixels <<= 1;
            pixels += oddBytes;
            db += pixels;
            tb += MessFontFileGlyphSize;
        }
    }

    Mem_Delete(file_buffer);

    if (shadow_offset == -1)
    {
        Font_table[this_font].mFont_shadow_offset =
            Font_table[this_font].mChar_table[0].w >> 1;
    }
    else
    {
        Font_table[this_font].mFont_shadow_offset = shadow_offset;
    }

    if (char_sep == -1)
    {
        Font_table[this_font].mChar_sep = Font_table[this_font].mChar_table[0].w >> 2;
    }
    else
    {
        Font_table[this_font].mChar_sep = char_sep;
    }

    Font_table[this_font].mSpace_width =
        Font_table[this_font].mChar_table[0].w * 28 / 10;
    Pack_NoBottom = 0;
    Pack_NoRight = 0;
    Current_font = this_font;
    return this_font;
}

/**
 * Load a font file synchronously and install it (see the file-buffer
 * overload).
 *
 * @param filename  Font file to load; also the name recorded in the font table.
 * @param char_sep  Inter-glyph spacing, or -1 to derive it from glyph zero.
 * @param shadow_offset  Shadow displacement, or -1 to derive it from glyph zero.
 * @param width  Glyph advance width, as for the file-buffer overload.
 * @return The installed font-table index.
 */
Sint32 Mess_LoadFont(char *filename, Sint32 char_sep, Sint32 shadow_offset, Sint32 width)
{
    Sint32 size = FileIO_Open(filename);
    char *buf = (char *)Mem_New(size, 1, 1);
    FileIO_Load(buf);
    FileIO_Sync();
    return Mess_LoadFont(filename, buf, char_sep, shadow_offset, width);
}

/**
 * Release the current font's VRAM glyph rectangles, CLUT slot, and glyph
 * table, then trim trailing empty font-table entries.
 */
void Mess_UnloadFont(void)
{
    {
        Sint32 i;
        for (i = 0; i < Font_table[Current_font].mNum_chars; i++)
        {
            Pack_Unpack(Font_table[Current_font].mChar_table[i].x,
                        Font_table[Current_font].mChar_table[i].y);
        }
    }

    Free16Slot(Font_table[Current_font].mChar_table->clut);
    Mem_Delete(Font_table[Current_font].mChar_table);

    Sint32 remaining = Num_fonts;
    bool currentIsLast = Current_font == remaining - 1;
    Font_table[Current_font].mChar_table = 0;
    if (currentIsLast)
    {
        Sint32 previous;
        do
        {
            previous = remaining;
            if (previous < 1)
                return;
            Sint32 newCount = previous - 1;
            Num_fonts = newCount;
            remaining = newCount;
        } while (!Font_table[previous - 2].mChar_table);
    }
}

/**
 * Select the current font by font-table index.
 *
 * @param Font  Font-table index to select.
 */
void Mess_SetCurrentFont(Sint32 Font)
{
    Current_font = Font;
}

/**
 * Select the current font by name. When no loaded font matches, Current_font
 * becomes Num_fonts.
 *
 * @param font_name  Name of the font to select.
 */
void Mess_SetCurrentFont(char *font_name)
{
    Sint32 i;
    for (i = 0; i < Num_fonts; i++)
    {
        if (strcmp(font_name, Font_table[i].mFont_name) == 0)
            break;
    }
    Current_font = i;
}

/**
 * Set the current loaded font's scale, or the legacy text scale in big-font
 * mode.
 *
 * @param scale  8.8 fixed-point font scale.
 */
void Mess_SetFontScale(Uint32 scale)
{
    if (!NewFont)
    {
        Mess_SetScale(scale);
    }
    else
    {
        Font_table[Current_font].mFont_scale = scale;
    }
}

/**
 * Get the current loaded font's scale.
 *
 * @return The loaded font's 8.8 scale, or zero in legacy-font mode.
 */
Sint32 Mess_GetFontScale(void)
{
    if (!NewFont)
    {
        return 0;
    }
    return Font_table[Current_font].mFont_scale;
}

/**
 * Choose between the loaded-font renderer and the legacy big font.
 *
 * @param which  Nonzero to use the dynamically loaded font renderer.
 */
void Mess_SetNewFont(Uint8 which)
{
    NewFont = which;
}
