// FONTTOOLS.cpp -- Font loading, glyph drawing and measurement, and
// FontManager's font registry

#include "FONTTOOLS.h"
#include "TYPES.h"
#include "IMAGE.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "TEXTEFFECT.h"
#include "CVECTOR.h"

#include "FILEIO.h"
#include "PAL.h"
#include "MEM.h"
#include <STRINGS.H>
#include <STDIO.H>

/** Characters that a drawn text can have. Nothing checks it. */
enum { MaxTextLength = 64 };

/** Glyph of the colon in a font of digits. */
enum { NUMERIC_COLON = 10 };

/** What the escape characters do: they change the color, or go back to the one before. */
enum {
    ESC_CHAR_GREEN = 248,
    ESC_CHAR_RED,
    /** Not drawn, and changes nothing. */
    ESC_CHAR_TOGGLESCALE,
    ESC_CHAR_GRAY,
    ESC_CHAR_ORANGE,
    ESC_CHAR_BLUE,
    ESC_CHAR_RESTORE
};

/** What a font file says of a glyph. */
struct FontFileCharacter
{
    /** Width of the picture in words of four pixels each. */
    Sint32 ImageW;
    Sint32 H;
    Sint32 Baseline;
    Sint32 W;
};

/** The start of a font file. The palette of 16 colors and the pixels follow. */
struct FontFile
{
    Sint32 NumChars;
    FontFileCharacter Chars[1];
};

/** The loaded fonts. An entry without a font is free. */
Font *FontManager::FontTab[MAX_FONTS];

/** The names the loaded fonts are found by. */
char FontManager::FontName[MAX_FONTS][FONT_NAME_LENGTH];

/** Nothing uses this one. */
Sint32 FontManager::dumb = 0;

/** The name of the main font, and a text to try it with. Nothing uses them. */
static char FontTools_DefaultFontName[] = "mainf.fnt";
static char FontTools_Greeting[] = "Hello world";

/**
 * Construct a font without glyphs, to be assigned from a loaded one.
 */
Font::Font()
{
    Clut = NoClut;
}

/**
 * Build a font from the contents of a font file.
 *
 * Sets the defaults for drawing, uploads the 16-color palette, creates the
 * glyph images, and builds the fallback glyph, which has the size of the first
 * glyph and stands for characters the font does not have.
 *
 * @param buf  Contents of the font file.
 */
Font::Font(Uint8 *buf)
{
    Sint32 clutx;
    Sint32 cluty;
    Uint16 *colors;
    RECT r;
    Uint8 *db;
    FontFileCharacter *tb;
    Sint32 image_w;
    Sint32 crap_size;
    Uint8 *crap;

    JustX = JUST_LEFT;
    JustY = JUST_TOP;
    R = 128;
    G = 128;
    B = 128;
    SpaceX = 4;
    SpaceY = 4;
    Aliased = false;
    Shadow = true;
    ShadowDx = 4;
    ShadowDy = 4;
    FixedWidth = 0;
    Scale = NormalTextScale;
    CurrentTextEffect = 0;

    FontFile *pFile = (FontFile *)buf;
    NumChars = pFile->NumChars;
    SetCharMap(CHARMAP_ALPHANUMERIC);
    CharTab = (FontCharacter *)Mem_New((NumChars + 1) * sizeof(FontCharacter), SMALLHEAP, 1);

    clutx = Pal16X;
    cluty = Pal16Y + GetFree16Slot();
    colors = (Uint16 *)Mem_New(Palette16ColorCount * sizeof(Uint16), SMALLHEAP, 1);
    for (Sint32 i = 0; i < Palette16ColorCount; ++i)
        colors[i] = ((Uint16 *)&pFile->Chars[NumChars])[i];

    r.x = clutx;
    r.y = cluty;
    r.w = Palette16ColorCount;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colors);
    Mem_Delete(colors);
    Clut = GetClut(clutx, cluty);

    tb = pFile->Chars;
    db = (Uint8 *)&pFile->Chars[NumChars] + Palette16ColorCount * sizeof(Uint16);
    FontFileCharacter *pFirst = tb;
    for (Sint32 i = 0; i < NumChars; i++)
    {
        CharTab[i].W = tb->W;
        CharTab[i].H = tb->H;
        CharTab[i].Baseline = tb->Baseline;
        Sint32 image_w = tb->ImageW;
        CharTab[i].Image = new SlicedImage2(db, image_w * 4, CharTab[i].H, 0, 0, 4, Clut);
        CharTab[i].Image->pack();
        CharTab[i].Image->removeFromMemory();
        CharTab[i].Image->JustX = JUST_LEFT;
        CharTab[i].Image->JustY = JUST_TOP;
        CharTab[i].Image->Shaded = true;

        // The pixels are 16-bit words, and every glyph starts at a multiple of four bytes.
        Sint32 padding = ((image_w * CharTab[i].H) & 1) * 2;
        db += image_w * CharTab[i].H * 2 + padding;
        tb++;
    }

    CharTab[NumChars].W = pFirst->W;
    CharTab[NumChars].H = pFirst->H;
    CharTab[NumChars].Baseline = pFirst->Baseline;

    image_w = pFile->Chars[0].ImageW;
    crap_size = image_w * 2 * CharTab[NumChars].H;
    crap = (Uint8 *)Mem_New(crap_size, SMALLHEAP, 1);

    // The fallback glyph is a pattern of colors 2 and 1. That a variable holds the test of this
    // loop is a best guess, as is its name.
    Sint32 i = 0;
    bool moreBytes = i < crap_size;
    while (moreBytes)
    {
        crap[i++] = 0x12;
        moreBytes = i < crap_size;
    }

    CharTab[NumChars].Image = new SlicedImage2(crap, image_w * 4, CharTab[NumChars].H, 0, 0, 4, Clut);
    Mem_Delete(crap);
    CharTab[NumChars].Image->pack();
    CharTab[NumChars].Image->removeFromMemory();
    CharTab[NumChars].Image->JustX = JUST_LEFT;
    CharTab[NumChars].Image->JustY = JUST_TOP;
    CharTab[NumChars].Image->Shaded = true;
}

/**
 * Destroy a font. Glyph storage is released separately by unload().
 */
Font::~Font()
{
}

/**
 * Draw a string using the font's justification, color and scale.
 *
 * The first pass places every glyph relative to the start of the string and
 * finds the string's width and its extent above and below the baseline. The
 * second pass draws the glyphs. Escape characters change the color; spaces
 * advance by the first glyph's width. An attached text effect adjusts each
 * glyph's position and color, and once the glyph is drawn it is given the
 * position before its change and the new Y. Shadow adds a semi-transparent
 * pass per glyph, offset by ShadowDx and ShadowDy.
 *
 * @param x          Screen X of the anchor: the left edge, center or right
 *                   edge of the string, as JustX says.
 * @param y          Screen Y of the anchor: the top, center, bottom or
 *                   baseline of the string, as JustY says.
 * @param str        Text to draw, at most 64 characters; may contain color
 *                   escape characters.
 * @param drawFirst  Draw-order flag forwarded to each glyph sprite.
 */
void Font::draw(Sint32 x, Sint32 y, const char *str, Sint32 drawFirst)
{
    Sint32 ScreenX[MaxTextLength];
    Sint32 ScreenY[MaxTextLength];
    Sint32 PreEffectX[MaxTextLength];
    Sint32 PreEffectY[MaxTextLength];

    if (Scale == 0 && FixedWidth == 0) return;

    Sint32 strWidth = 0;
    Sint32 above = 0;
    Sint32 below = 0;
    const char *ltr = str;
    Sint32 n = 0;
    while (*ltr != 0)
    {
        Uint8 i = CharIndex[*ltr];
        if (i == NoGlyph)
        {
            if (!isEscapeChar(*ltr)) strWidth += CharTab[0].W * Scale;
        }
        else
        {
            ScreenX[n] = strWidth;
            Sint32 glyphBelow = (CharTab[i].H - CharTab[i].Baseline) * Scale;
            if (below < glyphBelow) below = glyphBelow;
            Sint32 glyphAbove = CharTab[i].Baseline * Scale;
            if (above < glyphAbove) above = glyphAbove;
            ScreenY[n] = -glyphAbove;

            if (CurrentTextEffect != 0)
            {
                PreEffectX[n] = ScreenX[n];
                PreEffectY[n] = ScreenY[n];
                CurrentTextEffect->getScreenPos(&ScreenX[n], &ScreenY[n]);
            }

            if (FixedWidth != 0)
            {
                ScreenX[n] += (fixedCharWidth(*ltr) << FRACBITS) - CharTab[i].W * Scale;
                strWidth += fixedCharWidth(*ltr) << FRACBITS;
            }
            else
            {
                strWidth += (CharTab[i].W + SpaceX) * Scale;
            }
        }
        ltr++;
        n++;
    }

    Sint32 xstart;
    switch (JustX)
    {
    case JUST_LEFT: xstart = x << FRACBITS; break;
    case JUST_CENTER: xstart = (x << FRACBITS) - (strWidth >> 1); break;
    case JUST_RIGHT: xstart = (x << FRACBITS) - strWidth; break;
    }

    Sint32 strHeight = above + below;
    Sint32 ystart;
    switch (JustY)
    {
    case JUST_TOP: ystart = (y << FRACBITS) + above; break;
    case JUST_CENTER: ystart = (y << FRACBITS) - below + (strHeight >> 1); break;
    case JUST_BASELINE: ystart = y << FRACBITS; break;
    case JUST_BOTTOM: ystart = (y << FRACBITS) - below; break;
    }

    Sint32 shadowX = ShadowDx * Scale;
    Sint32 shadowY = ShadowDy * Scale;
    ltr = str;
    n = 0;
    while (*ltr != 0)
    {
        Uint8 i = CharIndex[*ltr];
        if (i == NoGlyph)
        {
            if (isEscapeChar(*ltr)) handleEscapeChar(*ltr);
        }
        else
        {
            CharTab[i].Image->Scale = Scale;
            CharTab[i].Image->Transparent = false;
            CharTab[i].Image->TransType = TransAdd;
            CharTab[i].Image->R = R;
            CharTab[i].Image->G = G;
            CharTab[i].Image->B = B;

            if (CurrentTextEffect != 0)
            {
                CurrentTextEffect->getColor(&CharTab[i].Image->R, &CharTab[i].Image->G, &CharTab[i].Image->B);
            }

            CharTab[i].Image->draw((xstart + ScreenX[n]) >> FRACBITS, (ystart + ScreenY[n]) >> FRACBITS, drawFirst);

            if (Shadow)
            {
                CharTab[i].Image->Transparent = true;
                CharTab[i].Image->TransType = TransSubtract;
                CharTab[i].Image->R = 255;
                CharTab[i].Image->G = 255;
                CharTab[i].Image->B = 255;
                CharTab[i].Image->draw((xstart + ScreenX[n] + shadowX) >> FRACBITS, (ystart + ScreenY[n] + shadowY) >> FRACBITS, drawFirst);
            }

            if (CurrentTextEffect != 0)
            {
                CurrentTextEffect->PostEffect(xstart + PreEffectX[n], ystart + PreEffectY[n], ystart + ScreenY[n], n);
            }
        }
        ltr++;
        n++;
    }
}

/**
 * Measure a string's proportional width at the font's scale.
 *
 * Each glyph adds its width plus SpaceX, a space adds the first glyph's width,
 * and escape characters add nothing.
 *
 * @param str  Text to measure.
 * @return Scaled pixel width of the whole string.
 */
Sint32 Font::width(char *str)
{
    Sint32 w = 0;
    while (*str != 0)
    {
        Uint8 i = CharIndex[*str];
        if (i == NoGlyph)
        {
            if (!isEscapeChar(*str)) w += CharTab[0].W;
        }
        else
            w += SpaceX + CharTab[i].W;
        str++;
    }
    return (w * Scale) >> FRACBITS;
}

/**
 * Return a string's total height: its extent above the baseline plus its
 * extent below it.
 *
 * @param str  Text to measure.
 * @return Scaled pixel height of the string.
 */
Sint32 Font::height(char *str)
{
    return heightAboveBaseline(str) + heightBelowBaseline(str);
}

/**
 * Measure how far a string extends above its baseline at the font's scale.
 *
 * The result is the largest Baseline of the string's glyphs; spaces and escape
 * characters are ignored.
 *
 * @param str  Text to measure.
 * @return Scaled maximum ascent of the string.
 */
Sint32 Font::heightAboveBaseline(char *str)
{
    Sint32 max_h = 0;
    while (*str != 0)
    {
        Uint8 i = CharIndex[*str];
        if (i != NoGlyph && max_h < CharTab[i].Baseline) max_h = CharTab[i].Baseline;
        str++;
    }
    return (max_h * Scale) >> FRACBITS;
}

/**
 * Measure how far a string extends below its baseline at the font's scale.
 *
 * The result is the largest H - Baseline of the string's glyphs; spaces and
 * escape characters are ignored.
 *
 * @param str  Text to measure.
 * @return Scaled maximum descent of the string.
 */
Sint32 Font::heightBelowBaseline(char *str)
{
    Sint32 max_h = 0;
    while (*str != 0)
    {
        Uint8 i = CharIndex[*str];
        if (i != NoGlyph && max_h < CharTab[i].H - CharTab[i].Baseline) max_h = CharTab[i].H - CharTab[i].Baseline;
        str++;
    }
    return (max_h * Scale) >> FRACBITS;
}

/**
 * Map a character to its glyph index for the font's CharMap mode.
 *
 * CHARMAP_ALPHANUMERIC has letters, digits, punctuation and accented letters,
 * CHARMAP_NUMERIC digits and a colon, and CHARMAP_LOWERCASE is like the first with
 * lowercase letters and their own accented ones behind it. The accented letters are
 * mostly those of French and German, with their codes in the Windows character set; several
 * accents share one glyph.
 *
 * @param asc  Character to map.
 * @return Glyph index, NoGlyph for space and escape characters, or NumChars
 *         (the fallback glyph) for unmapped characters.
 */
Uint8 Font::getCharIndex(char asc)
{
    Sint32 myCharMap = CharMap;
    if (myCharMap == CHARMAP_LOWERCASE)
    {
        if (asc >= 'a' && asc <= 'z') return asc - 'a' + 49;
        if (asc == 0xC0 || asc == 0xC1) // A grave, A acute
            return 75;
        if (asc == 0xC7) // C cedilla
            return 76;
        if (asc == 0xC8 || asc == 0xC9 || asc == 0xCA) // E grave, acute, circumflex
            return 77;
        if (asc == 0xD4) // O circumflex
            return 78;
        if (asc == 0xD9 || asc == 0xDA) // U grave, U acute
            return 79;
        if (asc == 0x8C) // OE ligature
            return 80;
        if (asc == 0xC4) // A umlaut
            return 81;
        if (asc == 0xD6) // O umlaut
            return 82;
        if (asc == 0xDC) // U umlaut
            return 83;
        if (asc == 0xDF) // Sharp s
            return 84;
        if (asc == 0xE0 || asc == 0xE1) // a grave, a acute
            return 85;
        if (asc == 0xE7) // c cedilla
            return 86;
        if (asc == 0xE8 || asc == 0xE9 || asc == 0xEA) // e grave, acute, circumflex
            return 87;
        if (asc == 0xF4) // o circumflex
            return 88;
        if (asc == 0xF9 || asc == 0xFA) // u grave, u acute
            return 89;
        if (asc == 0x9C) // oe ligature
            return 90;
        if (asc == 0xE4) // a umlaut
            return 91;
        if (asc == 0xF6) // o umlaut
            return 92;
        if (asc == 0xFC) // u umlaut
            return 93;
        myCharMap = CHARMAP_ALPHANUMERIC;
    }
    if (myCharMap == CHARMAP_ALPHANUMERIC)
    {
        if (asc >= 'A' && asc <= 'Z') return asc - 'A';
        if (asc >= 'a' && asc <= 'z') return asc - 'a';
        if (asc >= '0' && asc <= '9') return asc - '0' + 26;
        if (asc == ' ') return NoGlyph;
        // The punctuation a font carries depends on how many characters it has.
        if (asc == '?' && NumChars >= 37) return 36;
        if (asc == '!' && NumChars >= 38) return 37;
        if (asc == ':' && NumChars >= 39) return 38;
        if (asc == '.' && NumChars >= 40) return 39;
        if (asc == ',' && NumChars >= 41) return 40;
        if (asc == '-' && NumChars >= 42) return 41;
        if (asc == '%' && NumChars >= 43) return 42;
        if (asc == '+' && NumChars >= 44) return 43;
        if (asc == '\'' && NumChars >= 45) return 44;
        if (asc == '#' && NumChars >= 46) return 45;
        if (asc == '/' && NumChars >= 47) return 46;
        if (asc == '$' && NumChars >= 48) return 47;
        if (asc == '_' && NumChars >= 49) return 48;
        // Both cases of an accented letter share one glyph.
        if (asc == 0xC0 || asc == 0xC1 || asc == 0xE0 || asc == 0xE1) // A grave, acute
            return 49;
        if (asc == 0xC7 || asc == 0xE7) // C cedilla
            return 50;
        if (asc == 0xC8 || asc == 0xC9 || asc == 0xE8 || asc == 0xE9 || asc == 0xCA || asc == 0xEA) // E grave, acute, circumflex
            return 51;
        if (asc == 0xD4 || asc == 0xF4) // O circumflex
            return 52;
        if (asc == 0xD9 || asc == 0xDA || asc == 0xF9 || asc == 0xFA) // U grave, acute
            return 53;
        if (asc == 0x8C || asc == 0x9C) // OE ligature
            return 54;
        if (asc == 0xC4 || asc == 0xE4) // A umlaut
            return 55;
        if (asc == 0xD6 || asc == 0xF6) // O umlaut
            return 56;
        if (asc == 0xDC || asc == 0xFC) // U umlaut
            return 57;
        if (asc == 0xDF) // Sharp s
            return 58;
    }
    else if (myCharMap == CHARMAP_NUMERIC)
    {
        if (asc >= '0' && asc <= '9') return asc - '0';
        if (asc == ':') return NUMERIC_COLON;
        if (asc == ' ') return NoGlyph;
    }
    if (isEscapeChar(asc)) return NoGlyph;
    return NumChars;
}

/**
 * Decode a text-formatting escape character.
 *
 * ']', '}' and '>' go back to the color before; '[', '{', '<', '|', '~' and '^'
 * each have a code of their own.
 *
 * @param asc  Character to test.
 * @return ESC_CHAR_GREEN to ESC_CHAR_RESTORE, or 0 if it is not an escape character.
 */
Sint32 Font::isEscapeChar(char asc)
{
    if (asc == ']') return ESC_CHAR_RESTORE;
    if (asc == '[') return ESC_CHAR_BLUE;
    if (asc == '}') return ESC_CHAR_RESTORE;
    if (asc == '{') return ESC_CHAR_ORANGE;
    if (asc == '>') return ESC_CHAR_RESTORE;
    if (asc == '<') return ESC_CHAR_GRAY;
    if (asc == '|') return ESC_CHAR_RED;
    if (asc == '~') return ESC_CHAR_GREEN;
    if (asc == '^') return ESC_CHAR_TOGGLESCALE;
    return 0;
}

/**
 * Apply a color-changing escape character.
 *
 * ESC_CHAR_RESTORE goes back to the color saved in OldR, OldG and OldB. The codes
 * named after a color save the current one there and set their own.
 * ESC_CHAR_TOGGLESCALE changes nothing.
 *
 * @param asc  Escape character to apply.
 */
void Font::handleEscapeChar(char asc)
{
    Sint32 escCode = isEscapeChar(asc);
    if (escCode == ESC_CHAR_TOGGLESCALE) return;
    if (escCode == ESC_CHAR_RESTORE)
    {
        R = OldR;
        G = OldG;
        B = OldB;
    }
    else if (escCode == ESC_CHAR_BLUE)
    {
        OldR = R;
        OldG = G;
        OldB = B;
        R = 0;
        G = 128;
        B = 255;
    }
    else if (escCode == ESC_CHAR_ORANGE)
    {
        OldR = R;
        OldG = G;
        OldB = B;
        R = 255;
        G = 128;
        B = 0;
    }
    else if (escCode == ESC_CHAR_GRAY)
    {
        OldR = R;
        OldG = G;
        OldB = B;
        R = 64;
        G = 64;
        B = 64;
    }
    else if (escCode == ESC_CHAR_RED)
    {
        OldR = R;
        OldG = G;
        OldB = B;
        R = 128;
        G = 64;
        B = 64;
    }
    else if (escCode == ESC_CHAR_GREEN)
    {
        OldR = R;
        OldG = G;
        OldB = B;
        R = 64;
        G = 128;
        B = 64;
    }
}

/**
 * Return one character's advance in fixed-width layout.
 *
 * Escape characters have no advance. With CHARMAP_NUMERIC a ':' is as wide as its own
 * glyph (NUMERIC_COLON); every other character is as wide as the first glyph. A
 * CharMap that is none of the three gives no advance.
 *
 * @param asc  Character to measure.
 * @return Width in pixels, at the font's scale.
 */
Sint32 Font::fixedCharWidth(char asc)
{
    Sint32 charWidth = 0;
    if (isEscapeChar(asc)) return 0;
    if (CharMap == CHARMAP_ALPHANUMERIC || CharMap == CHARMAP_LOWERCASE)
    {
        charWidth = (CharTab[0].W + SpaceX) * Scale;
    }
    else if (CharMap == CHARMAP_NUMERIC)
    {
        if (asc == ':')
            charWidth = (CharTab[NUMERIC_COLON].W + SpaceX) * Scale;
        else
            charWidth = (CharTab[0].W + SpaceX) * Scale;
    }
    return charWidth >> FRACBITS;
}

/**
 * Set the current text color.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void Font::setRGB(Sint32 r, Sint32 g, Sint32 b)
{
    R = r;
    G = g;
    B = b;
}

/**
 * Attach the effect used while drawing text.
 *
 * @param pEffect  Effect that adjusts each glyph's color and position, or 0
 *                 for none.
 */
void Font::SetTextEffect(TextEffect *pEffect)
{
    CurrentTextEffect = pEffect;
}

/**
 * Select how characters map to glyphs and rebuild the glyph table.
 *
 * @param map  CHARMAP_ALPHANUMERIC, CHARMAP_NUMERIC or CHARMAP_LOWERCASE.
 */
void Font::SetCharMap(Sint32 map)
{
    CharMap = map;
    for (Sint32 i = 0; i < CharCodeCount; i++)
        CharIndex[i] = getCharIndex(i);
}

/**
 * Cut a string that is too wide and end it with three dots.
 *
 * The last three characters become dots, one character shorter each time,
 * until the text fits. The test adds three more dots to a text that has its own
 * already, a mistake of the original: it gets shorter than it has to.
 *
 * @param str       Text to shorten in place.
 * @param maxWidth  Width in pixels it has to stay below.
 */
void Font::getTruncatedString(char *str, Sint32 maxWidth)
{
    char buf[128];

    if (width(str) < maxWidth) return;
    sprintf(buf, "%s...", str);
    while (maxWidth < width(buf))
    {
        Sint32 length = strlen(str);
        str[length - 4] = '.';
        str[length - 3] = '.';
        str[length - 2] = '.';
        str[length - 1] = 0;
        sprintf(buf, "%s...", str);
    }
}

/**
 * Release the font's palette slot, destroy every glyph image including the
 * fallback glyph, and free the character table.
 */
void Font::unload()
{
    if (Clut != NoClut) Free16Slot(Clut);
    for (Sint32 i = 0; i < NumChars + 1; ++i)
        delete CharTab[i].Image;
    Mem_Delete(CharTab);
}

/**
 * Load a font file and register it under its file name.
 *
 * The file's data is freed once the font has been built from it.
 *
 * @param filename  Font file to load; also the name it is registered under.
 * @return The registered font.
 */
Font *FontManager::LoadFont(char *filename)
{
    Sint32 size = FileIO_Open(filename);
    Uint8 *pData = (Uint8 *)Mem_New(size, SMALLHEAP, 1);
    FileIO_Load(pData);
    FileIO_Sync();
    Font *loadedFont = FontManager::LoadFont(pData, filename);
    Mem_Delete(pData);
    return loadedFont;
}

/**
 * Construct a font from packed data and register it in the first free slot.
 *
 * The registry is assumed to have a free slot; a full one is not checked.
 *
 * @param pData     Packed font data.
 * @param fontname  Name to register the font under.
 * @return The registered font.
 */
Font *FontManager::LoadFont(Uint8 *pData, char *fontname)
{
    Sint32 slot;
    for (slot = 0; slot < MAX_FONTS; ++slot)
    {
        if (FontTab[slot] == 0) break;
    }
    FontTab[slot] = new Font(pData);
    strcpy(FontName[slot], fontname);
    return FontTab[slot];
}

/**
 * Tell whether a font is registered under a name.
 *
 * @param fontname  Name to look for.
 * @return Whether a font with this name is loaded.
 */
bool FontManager::IsFontLoaded(char *fontname)
{
    for (Sint32 slot = 0; slot < MAX_FONTS; ++slot)
    {
        if (strcmp(FontName[slot], fontname) == 0 && FontTab[slot] != 0) return true;
    }
    return false;
}

/**
 * Find a registered font by name.
 *
 * @param fontname  Name of a previously loaded font.
 * @return Matching font pointer; the name must be registered.
 */
Font *FontManager::GetFont(char *fontname)
{
    Sint32 slot;
    for (slot = 0; slot < MAX_FONTS; ++slot)
    {
        if (strcmp(FontName[slot], fontname) == 0) break;
    }
    return FontTab[slot];
}

/**
 * Unload, destroy and unregister a font by name.
 *
 * @param fontname  Name of a previously loaded font.
 */
void FontManager::UnloadFont(char *fontname)
{
    Sint32 slot;
    for (slot = 0; slot < MAX_FONTS; ++slot)
    {
        if (strcmp(FontName[slot], fontname) == 0) break;
    }
    FontTab[slot]->unload();
    delete FontTab[slot];
    FontTab[slot] = 0;
}
