// MESS.cpp -- On-screen text: animated messages, text measurement and drawing, font loading

#include "TYPES.h"
#include "UTILS.h"
#include "MAIN.h"
#include "DB.h"
#include "MESS.h"
#include "BIGFONTMAPPING.h"
#include "FONT.h"
#include "FONTTOOLS.h"

#include "PDOUBLEBUFFER.h"

#include "FILEIO.h"
#include "PAL.h"
#include "MEM.h"
#include "PACK.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "PANEL.h"
#include "GPUCODES.h"
#include <STDIO.H>
#include <STRINGS.H>

/** What GetCharIndex and the big font have for a space; the escape codes are below it. */
enum { SpaceCode = 255 };

/** Where one glyph of a loaded font is in video memory, and its size. */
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

Sint32 Mess_TextWidth2(const char *pMessage);
Sint32 Mess_TextHeight2(const char *pMessage);
Sint32 Mess_TextHeightAboveBaseline2(const char *pMessage);
Sint32 Mess_TextHeightBelowBaseline2(const char *pMessage);
static Message *CreateMessage(void);
void Mess_DeleteMessage(Message *pMessage);
Sint32 GetCharIndex(char ch);
void Mess_SetNewFont(Uint8 which);

/** A step in opaque white, centered 90 lines down the screen; only the size changes. */
#define MESSAGE_PROGRAM(duration, start_scale, end_scale, color_cycle, next_offset) \
    {                                                                               \
        duration, 1, CENTREJUSTIFY, start_scale, end_scale,                         \
        255, 255, 255, 255, 255, 255,                                               \
        0, 0, 256, 90, 256, 90, 0, color_cycle, next_offset                         \
    }

/** Standard zoom-in, hold, and zoom-out message animation. */
SMessageProg Messprog_Zoom[5] = {
    MESSAGE_PROGRAM(5, 0, ZOOM_OVERSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(1, ZOOM_OVERSIZE_SCALE, ZOOM_OVERSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(4, ZOOM_OVERSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(10, ZOOM_FULLSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(15, ZOOM_FULLSIZE_SCALE, 0, 0, SMessageProg::DELETE_MESSAGE),
};

/** Goal/tape notification variant with color cycling enabled. */
SMessageProg Messprog_Goal[5] = {
    MESSAGE_PROGRAM(5, 0, ZOOM_OVERSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(1, ZOOM_OVERSIZE_SCALE, ZOOM_OVERSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(4, ZOOM_OVERSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(30, ZOOM_FULLSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(15, ZOOM_FULLSIZE_SCALE, 0, 1, SMessageProg::DELETE_MESSAGE),
};

/** The loaded fonts, filled by Mess_LoadFont. */
FontInfo Font_table[10] = {{0}};

#undef MESSAGE_PROGRAM

/** How many entries of Font_table are in use, free ones between them included. */
Sint32 Num_fonts = 0;

/** The entry of the font that text is measured and drawn with. */
Sint32 Current_font = 0;

/** The messages that are showing, newest first. */
Message *pMessages = 0;

/** How text lies at its position: CENTREJUSTIFY, LEFTJUSTIFY or RIGHTJUSTIFY. */
static Uint8 TextJustification = CENTREJUSTIFY;

// The GPU command occupies the high byte of the first color word.
static const Uint32 MessSemiTransparent = SemiTransparentCode << 24;
static const Uint32 MessQuadCommand = PolyFT4Code << 24;
static const Uint32 MessTranslucentQuadCommand = MessQuadCommand | MessSemiTransparent;
static const Uint32 MessTranslucentGlyphCommand = (PolyGT4Code << 24) | MessSemiTransparent;

/** Color of the text, with the drawing command in the high byte. */
static Uint32 FlagsBGR = MessQuadCommand | NeutralColor;
/** Text scale of the big font. */
static Uint16 Scale = 0;

/** Place in the ordering table of text drawn outside the panel's list. */
static Uint16 Sort = 0;

/** Nothing uses this one. */
Sint32 MessFade = 64;

/** Text color saved by an inline color code and restored by the reset code. */
static Uint32 LastFlagsBGR;

/** Palette of the most recently loaded font. */
Uint16 Clut;

/** Whether text uses the loaded fonts instead of the big font. */
Uint8 NewFont;

/**
 * Set the horizontal justification used by subsequent text drawing.
 *
 * @param j  CENTREJUSTIFY, LEFTJUSTIFY or RIGHTJUSTIFY.
 */
void Mess_SetTextJustify(Uint8 j)
{
    TextJustification = j;
}

/**
 * Set the text scale: the current loaded font's scale in new-font mode,
 * otherwise the scale of the big font.
 *
 * @param scale  8.8 fixed-point text scale.
 */
void Mess_SetScale(Sint32 scale)
{
    if (NewFont)
        Mess_SetFontScale(scale);
    else
        Scale = scale;
}

/**
 * Get the text scale: the current loaded font's scale in new-font mode,
 * otherwise the scale of the big font.
 *
 * @return The active 8.8 fixed-point text scale.
 */
Sint32 Mess_GetScale(void)
{
    if (NewFont)
        return Mess_GetFontScale();
    return Scale;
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

/**
 * Set the text color, packed with the textured-quad GPU command into FlagsBGR.
 *
 * @param r  Red level of the text color.
 * @param g  Green level of the text color.
 * @param b  Blue level of the text color.
 * @param semitrans  Whether to select the semitransparent GPU command.
 */
void Mess_SetRGB(Uint8 r, Uint8 g, Uint8 b, Sint32 semitrans)
{
    FlagsBGR = (b << 16) | (g << 8) | r;
    if (semitrans)
        FlagsBGR |= MessTranslucentQuadCommand;
    else
        FlagsBGR |= MessQuadCommand;
}

/**
 * Draw text through the panel primitive list (Mess_DrawText with IsPanel set).
 *
 * @param x  Screen X of the justification anchor.
 * @param y  Screen Y of the text baseline.
 * @param pMessage  Null-terminated text to draw.
 * @param Angle  Zero for semitransparent text, anything else for solid text.
 * @param FireRGB  Not used.
 * @param FireSquash  Not used.
 * @return The rendered text width.
 */
Sint32 Mess_DrawPanelText(Sint32 x, Sint32 y, const char *pMessage, Sint32 Angle, Uint32 FireRGB, Sint32 FireSquash)
{
    return Mess_DrawText(x, y, pMessage, Angle, FireRGB, FireSquash, 1);
}

/**
 * Find the picture of a character in the big font.
 *
 * @param Letter  The character.
 * @return The frame of the font, or -1 when the character has no picture.
 */
static inline Sint32 BigFontFrame(char Letter)
{
    Sint32 frame = BigFont_Mapping[Letter];
    if (frame == ESC_CHAR_RESTORE)
        frame = -1;
    if (frame == ESC_CHAR_BLUE)
        frame = -1;
    if (frame == ESC_CHAR_ORANGE)
        frame = -1;
    if (frame == ESC_CHAR_GRAY)
        frame = -1;
    if (frame == ESC_CHAR_RED)
        frame = -1;
    if (frame == ESC_CHAR_GREEN)
        frame = -1;
    if (frame == ESC_CHAR_TOGGLESCALE)
        frame = -1;
    if (frame == SpaceCode)
        frame = -1;
    return frame;
}

/**
 * Measure text width in the big font.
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
        Sint32 frame = BigFontFrame(*pScan);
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
 * Measure the tallest glyph of text in the big font.
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The tallest glyph height, scaled by the scale of the big font.
 */
Sint32 Mess_TextHeight2(const char *pMessage)
{
    const char *pScan = pMessage;
    Sint32 Height = 0;
    Sint32 temp;
    while (*pScan)
    {
        Sint32 frame = BigFontFrame(*pScan);
        if (frame >= 0)
        {
            temp = BigFontAnim[frame].Height;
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
 * Measure text height above the baseline in the big font, which is its
 * full height (Mess_TextHeight2).
 *
 * @param pMessage  Null-terminated text to measure.
 * @return The height of the text.
 */
Sint32 Mess_TextHeightAboveBaseline2(const char *pMessage)
{
    return Mess_TextHeight2(pMessage);
}

/**
 * Measure text height below the baseline in the big font.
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
    Message *pNew = (Message *)Mem_New(sizeof(Message), SMALLHEAP, 1);
    pNew->pPrevious = 0;
    pNew->pNext = pMessages;
    pMessages = pNew;
    if (pNew->pNext)
        pNew->pNext->pPrevious = pNew;
    return pNew;
}

/**
 * Unlink a message from the active message list and free it.
 *
 * @param pMessage  Message to delete.
 */
void Mess_DeleteMessage(Message *pMessage)
{
    if (pMessage->pNext)
        pMessage->pNext->pPrevious = pMessage->pPrevious;
    if (pMessage->pPrevious)
        pMessage->pPrevious->pNext = pMessage->pNext;
    if (pMessage == pMessages)
        pMessages = pMessage->pNext;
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
    pNew->pText = pText;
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
 * step's NextOff; DELETE_MESSAGE and STICK are no offsets: the latter holds the
 * final step.
 */
void Mess_Update(void)
{
    Message *pMess = pMessages;
    Message *pNext;
    if (pMess)
        pNext = pMess->pNext;
    while (pMess)
    {
        if (pMess->T >= pMess->pProg->Duration)
        {
            if (pMess->pProg->NextOff == SMessageProg::DELETE_MESSAGE)
            {
                Mess_DeleteMessage(pMess);
            }
            else if (pMess->pProg->NextOff != SMessageProg::STICK)
            {
                pMess->pProg += pMess->pProg->NextOff;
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

/**
 * Draw every active message at its current animation state.
 *
 * Scale, color, position and the solid-text selector are interpolated between
 * the program step's start and end values. Flashing steps skip alternate
 * intervals, and color cycling replaces the color by one whose red part
 * rises from zero again and again, three times in a second. Messages marked for recentering are stacked 32 pixels apart around the
 * program's Y position.
 */
void Mess_Display(void)
{
    Message *pMess;
    Sint32 i = 0;
    for (pMess = pMessages; pMess; pMess = pMess->pNext)
    {
        if (pMess->recenter)
            i++;
    }

    Sint32 y_offset = (i - 1) * 16;
    pMess = pMessages;
    while (pMess != 0)
    {
        const SMessageProg *pProg = pMess->pProg;
        if (pProg->FlashDuration == 0 || (pMess->T / pProg->FlashDuration) & 1)
        {
            TextJustification = pProg->Justify;
            Uint16 Dur = pProg->Duration;
            Scale = pProg->StartScale + (pProg->EndScale - pProg->StartScale) * pMess->T / Dur;
            Mess_SetScale(Scale);

            Uint8 r = pProg->StartR + (pProg->EndR - pProg->StartR) * pMess->T / Dur;
            Uint8 g = pProg->StartG + (pProg->EndG - pProg->StartG) * pMess->T / Dur;
            Uint8 b = pProg->StartB + (pProg->EndB - pProg->StartB) * pMess->T / Dur;
            FlagsBGR = (b << 16) | (g << 8) | r;
            if (pProg->Semitrans)
                FlagsBGR |= MessTranslucentQuadCommand;
            else
                FlagsBGR |= MessQuadCommand;

            if (pProg->ColorCycle)
                Mess_SetRGB((Xblanks % 20) * 12, 100, 100, 0);

            Sint32 TextX = pProg->StartX + (pProg->EndX - pProg->StartX) * pMess->T / Dur + pMess->xOffset;
            Sint32 TextY = pProg->StartY + (pProg->EndY - pProg->StartY) * pMess->T / Dur + pMess->yOffset;
            if (pMess->recenter)
            {
                TextY += y_offset;
                y_offset -= 32;
            }

            Mess_DrawPanelText(TextX, TextY, pMess->pText,
                               pProg->StartAngle + (pProg->EndAngle - pProg->StartAngle) * pMess->T / Dur, 0, 256);
        }

        pMess = pMess->pNext;
    }
}

/**
 * Measure rendered text width in the big font or the current loaded font. Formatting codes take no space.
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
        if ((c >= ESC_CHAR_GRAY && c <= ESC_CHAR_BLUE) || c == ESC_CHAR_RED || c == ESC_CHAR_GREEN ||
            c == ESC_CHAR_RESTORE || c == ESC_CHAR_TOGGLESCALE)
        {
            // Formatting codes take no space.
        }
        else if (c == SpaceCode)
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
    Sint32 temph;
    while (*pScan)
    {
        Sint32 c = GetCharIndex(*pScan);
        if ((c >= ESC_CHAR_GRAY && c <= ESC_CHAR_BLUE) || c == ESC_CHAR_RED || c == ESC_CHAR_GREEN ||
            c == ESC_CHAR_RESTORE || c == ESC_CHAR_TOGGLESCALE || c == SpaceCode)
        {
            temph = 0;
        }
        else
        {
            temph = Font_table[Current_font].mChar_table[c].h - Font_table[Current_font].mChar_table[c].baseline;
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
    Sint32 temph;
    while (*pScan)
    {
        Sint32 c = GetCharIndex(*pScan);
        if ((c >= ESC_CHAR_GRAY && c <= ESC_CHAR_BLUE) || c == ESC_CHAR_RED || c == ESC_CHAR_GREEN ||
            c == ESC_CHAR_RESTORE || c == ESC_CHAR_TOGGLESCALE || c == SpaceCode)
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
 * current loaded font, or the height in the big font.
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
 * code: SpaceCode for a space and ESC_CHAR_GREEN to ESC_CHAR_RESTORE for the escape
 * characters. The text is drawn backward, so an opening bracket ends a color
 * and the closing one starts it. Fonts with fewer than 15 glyphs contain only
 * the digits and ':'.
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
            return NUMERIC_COLON;
        return 0;
    }

    if (ch == ' ')
        return SpaceCode;
    if (ch == '[')
        return ESC_CHAR_RESTORE;
    if (ch == ']')
        return ESC_CHAR_BLUE;
    if (ch == '{')
        return ESC_CHAR_RESTORE;
    if (ch == '}')
        return ESC_CHAR_ORANGE;
    if (ch == '<')
        return ESC_CHAR_RESTORE;
    if (ch == '>')
        return ESC_CHAR_GRAY;
    if (ch == '|')
        return ESC_CHAR_RESTORE;
    if (ch == '`')
        return ESC_CHAR_RED;
    if (ch == '~')
        return ESC_CHAR_RESTORE;
    if (ch == '&')
        return ESC_CHAR_GREEN;
    if (ch == '^')
        return ESC_CHAR_TOGGLESCALE;

    if (ch >= 'A' && ch <= 'Z')
        return ch - 'A';
    if (ch >= 'a' && ch <= 'z')
        return ch - 'a';
    if (ch >= '0' && ch <= '9')
        return ch - '0' + 26;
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
    // This is never reached: the character starts green text above.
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
 * Each glyph is a Gouraud-shaded textured quad over two copies that darken what is
 * behind them, one of them shifted by the font's shadow offset. Inline formatting codes
 * (see GetCharIndex) change the color or scale. Drawing stops early when the
 * primitive buffer is full.
 *
 * @param x  Screen X of the justification anchor.
 * @param y  Screen Y of the text baseline.
 * @param pMessage  Null-terminated text to draw.
 * @param DrawSolid  Whether glyphs use the solid rather than semitransparent path.
 * @param FireRGB  Not used.
 * @param FireSquash  Not used.
 * @param IsPanel  Whether to submit primitives through Panel_addPrim.
 * @return The rendered text width.
 */
Sint32 Mess_DrawText(Sint32 x, Sint32 y, const char *pMessage, Sint32 DrawSolid, Uint32 FireRGB, Sint32 FireSquash, bool IsPanel)
{
    const char *pScan;
    Sint32 Off;
    Sint32 length = Mess_TextWidth(pMessage);
    Sint32 currentScale = Mess_GetScale();
    Sint32 useCurrentScale = 1;

    switch (TextJustification)
    {
    case CENTREJUSTIFY:
        Off = -length / 2;
        break;
    case RIGHTJUSTIFY:
        Off = -length;
        break;
    case LEFTJUSTIFY:
        Off = 0;
        break;
    }

    Sint32 ScreenX = x + Off;

    // The same offset for x and y, which share a word.
    Uint32 shadow_off = ((Uint32)(Font_table[Current_font].mFont_shadow_offset * Font_table[Current_font].mFont_scale) >> 8) * 0x10001;

    // The characters are drawn from the last to the first, so both the position
    // and the scan pointer move to the end of the text.
    pScan = pMessage;
    Sint32 n;
    Sint32 char_count = strlen(pScan);
    ScreenX += length;
    pScan += char_count;

    while (char_count)
    {
        POLY_GT4 *apoly;
        POLY_FT4 *shadow;
        POLY_FT4 *anothershadow;
        Uint8 *newppoly;

        --pScan;
        --char_count;
        n = GetCharIndex(*pScan);

        if (n == ESC_CHAR_TOGGLESCALE)
        {
            useCurrentScale = !useCurrentScale;
            Mess_SetScale(useCurrentScale ? currentScale : ZOOM_FULLSIZE_SCALE);
            continue;
        }
        if (n == ESC_CHAR_RESTORE)
        {
            FlagsBGR = LastFlagsBGR;
            continue;
        }
        if (n == ESC_CHAR_BLUE)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(0, 128, 255, 0);
            continue;
        }
        if (n == ESC_CHAR_ORANGE)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(255, 128, 0, 0);
            continue;
        }
        if (n == ESC_CHAR_GRAY)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(DimGrayLevel, DimGrayLevel, DimGrayLevel, 0);
            continue;
        }
        if (n == ESC_CHAR_RED)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(128, 64, 64, 0);
            continue;
        }
        if (n == ESC_CHAR_GREEN)
        {
            LastFlagsBGR = FlagsBGR;
            Mess_SetRGB(64, 128, 64, 0);
            continue;
        }
        if (n == SpaceCode)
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

        *(Uint32 *)&apoly->r0 = (FlagsBGR & RGBMask) + MessTranslucentGlyphCommand;
        *(Uint32 *)&apoly->r1 = FlagsBGR;
        *(Uint32 *)&apoly->r2 = FlagsBGR;
        *(Uint32 *)&apoly->r3 = FlagsBGR;

        // The high byte counts the packet words following the tag.
        apoly->tag = (sizeof(*apoly) / sizeof(Uint32) - 1) << 24;

        // u0 and u1 share their words with the CLUT and texture page.
        Uint32 u0 = *(Uint32 *)&Font_table[Current_font].mChar_table[n].u0;
        Uint32 u1 = *(Uint32 *)&Font_table[Current_font].mChar_table[n].u1;
        Uint16 u2 = *(Uint16 *)&Font_table[Current_font].mChar_table[n].u2;
        Uint16 u3 = *(Uint16 *)&Font_table[Current_font].mChar_table[n].u3;
        // An enlarged glyph leaves out the last texel, or a line of its neighbor shows.
        if (Font_table[Current_font].mFont_scale > ZOOM_FULLSIZE_SCALE)
        {
            u1--;
            u2 -= 256;
            u3 -= 257;
        }
        *(Uint32 *)&apoly->u0 = u0;
        *(Uint32 *)&apoly->u1 = u1;
        *(Uint16 *)&apoly->u2 = u2;
        *(Uint16 *)&apoly->u3 = u3;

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
            apoly->tpage = (apoly->tpage & ~BlendMask) | getTPage(Texture4Bit, TransAdd, 0, 0);
        }

        // Both shadows use the glyph texture and corners.
        shadow->tag = (sizeof(*shadow) / sizeof(Uint32) - 1) << 24;
        *(Uint32 *)&shadow->r0 = FlagsBGR;
        *(Uint32 *)&shadow->u0 = u0;
        *(Uint32 *)&shadow->u1 = u1;
        *(Uint16 *)&shadow->u2 = u2;
        *(Uint16 *)&shadow->u3 = u3;
        setXY4(shadow,
               apoly->x0, apoly->y0,
               apoly->x1, apoly->y1,
               apoly->x2, apoly->y2,
               apoly->x3, apoly->y3);
        setSemiTrans(shadow, 1);
        setRGB0(shadow, 128, 128, 128);
        shadow->tpage = (shadow->tpage & ~BlendMask) | getTPage(Texture4Bit, TransSubtract, 0, 0);

        // Copy the shadow quad to anothershadow, then move all four vertices
        // of the first shadow right and down by the shadow offset (shadow_off
        // adds the same amount to both x and y).
        Uint8 LargestRGB;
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
        anothershadow->tpage = (anothershadow->tpage & ~BlendMask) | getTPage(Texture4Bit, TransSubtract, 0, 0);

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
 * Uploads the font's 16-color palette and each glyph image to VRAM, builds
 * the glyph table, and frees the file buffer. If a font with the same name is
 * already loaded, that font is selected instead.
 *
 * @param filename  Font name recorded in the font table.
 * @param file_buffer  Contents of the font file; freed by this call.
 * @param char_sep  Inter-glyph spacing, or -1 to derive it from glyph zero.
 * @param shadow_offset  Shadow displacement, or -1 to derive it from glyph zero.
 * @param width  Glyph advance width: -1 uses each glyph's own width, 0 uses
 *               glyph zero's width for every glyph, otherwise this fixed width.
 * @return The installed font-table index, or 0 when the font was already loaded.
 */
Sint32 Mess_LoadFont(char *filename, char *file_buffer, Sint32 char_sep, Sint32 shadow_offset, Sint32 width)
{
    Mess_SetNewFont(1);

    Sint32 this_font = Num_fonts;
    for (Sint32 the_font = 0; the_font < Num_fonts; the_font++)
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

    Pack_NoBottom = 1;
    Pack_NoRight = 1;
    if (this_font == Num_fonts)
        Num_fonts++;

    Font_table[this_font].mNum_chars = *(Sint32 *)file_buffer;
    strcpy(Font_table[this_font].mFont_name, filename);

    Sint32 clutx = Pal16X;
    Sint32 cluty = Pal16Y + GetFree16Slot();
    Uint16 *clut = (Uint16 *)Mem_New(Palette16ColorCount * sizeof(Uint16), BIGHEAP, 1);
    for (Sint32 i = 0; i < Palette16ColorCount; i++)
        clut[i] = ((Uint16 *)&file_buffer[sizeof(Sint32) + Font_table[this_font].mNum_chars * sizeof(FontFileCharacter)])[i];

    RECT r;
    r.x = clutx;
    r.y = cluty;
    r.w = Palette16ColorCount;
    r.h = 1;
    LoadImage(&r, (unsigned long *)clut);
    Mem_Delete(clut);
    Clut = GetClut(clutx, cluty);

    Font_table[this_font].mChar_table =
        (Character *)Mem_New(Font_table[this_font].mNum_chars * sizeof(Character), SMALLHEAP, 1);
    Font_table[this_font].mFont_scale = ZOOM_FULLSIZE_SCALE;
    if (!Font_table[this_font].mChar_table)
    {
        printf("\nmemory error");
    }

    char *db = &file_buffer[sizeof(Sint32) + Font_table[this_font].mNum_chars * sizeof(FontFileCharacter)] + Palette16ColorCount * sizeof(Uint16);
    char *tb = &file_buffer[sizeof(Sint32)];
    Sint32 x;
    Sint32 y;
    for (Sint32 i = 0; i < Font_table[this_font].mNum_chars; i++)
    {
        FontFileCharacter *pChar = (FontFileCharacter *)tb;
        Sint32 w = pChar->ImageW;
        Sint32 h = pChar->H;
        RECT r;

        Pack_Pack(PackInPage, w * 4, h, &x, &y, 4, PackAnywhere, 0);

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
        Font_table[this_font].mChar_table[i].baseline = pChar->Baseline;

        if (width == -1 || (width == 0 && i == 0))
        {
            Font_table[this_font].mChar_table[i].real_w = pChar->W;
        }
        else if (width == 0)
        {
            Font_table[this_font].mChar_table[i].real_w = Font_table[this_font].mChar_table[0].real_w;
        }
        else
        {
            Font_table[this_font].mChar_table[i].real_w = width;
        }

        Font_table[this_font].mChar_table[i].u0 = x << 2;
        Font_table[this_font].mChar_table[i].v0 = y;
        Font_table[this_font].mChar_table[i].u1 = Font_table[this_font].mChar_table[i].u0 + w * 4;
        Font_table[this_font].mChar_table[i].v1 = Font_table[this_font].mChar_table[i].v0;
        Font_table[this_font].mChar_table[i].u2 = Font_table[this_font].mChar_table[i].u0;
        Font_table[this_font].mChar_table[i].v2 = Font_table[this_font].mChar_table[i].v0 + h;
        Font_table[this_font].mChar_table[i].u3 = Font_table[this_font].mChar_table[i].u1;
        Font_table[this_font].mChar_table[i].v3 = Font_table[this_font].mChar_table[i].v2;
        Font_table[this_font].mChar_table[i].tp = GetTPage(Texture4Bit, TransAverage, x, y);
        Font_table[this_font].mChar_table[i].clut = Clut;

        // The pixels are 16-bit words, and every glyph starts at a multiple of four bytes.
        Sint32 padding = (w * h & 1) * 2;
        db += w * h * 2 + padding;
        tb += sizeof(FontFileCharacter);
    }

    Mem_Delete(file_buffer);

    if (shadow_offset == -1)
    {
        Font_table[this_font].mFont_shadow_offset = Font_table[this_font].mChar_table[0].w >> 1;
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

    Font_table[this_font].mSpace_width = Font_table[this_font].mChar_table[0].w * 28 / 10;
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
 * @return The installed font-table index, or 0 when the font was already loaded.
 */
Sint32 Mess_LoadFont(char *filename, Sint32 char_sep, Sint32 shadow_offset, Sint32 width)
{
    char *buf = (char *)Mem_New(FileIO_Open(filename), BIGHEAP, 1);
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
    for (Sint32 i = 0; i < Font_table[Current_font].mNum_chars; i++)
    {
        Pack_Unpack(Font_table[Current_font].mChar_table[i].x, Font_table[Current_font].mChar_table[i].y);
    }

    Free16Slot(Font_table[Current_font].mChar_table->clut);
    Mem_Delete(Font_table[Current_font].mChar_table);

    Font_table[Current_font].mChar_table = 0;

    if (Current_font == Num_fonts - 1)
    {
        // A mistake of the original: the entry before the first is read when no font is left.
        while (!Font_table[Num_fonts - 1].mChar_table && Num_fonts > 0)
            Num_fonts--;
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
 * Set the current loaded font's scale, or the scale of the big font when that
 * is in use.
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
 * @return The loaded font's 8.8 scale, or zero when the big font is in use.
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
 * Choose between the loaded fonts and the big font.
 *
 * @param which  Nonzero for the loaded fonts.
 */
void Mess_SetNewFont(Uint8 which)
{
    NewFont = which;
}
