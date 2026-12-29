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

/** The loaded fonts. An entry without a font is free. */
Font *FontManager::FontTab[MAX_FONTS];

/** The names the loaded fonts are found by. */
char FontManager::FontName[MAX_FONTS][NameLength];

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
    Uint8 *tb;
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
    CharMap = 0;
    FixedWidth = 0;
    Scale = NormalTextScale;
    CurrentTextEffect = 0;

    NumChars = *(Sint32 *)buf;
    CharTab = (FontCharacter *)Mem_New((NumChars + 1) * sizeof(FontCharacter), BIGHEAP, 1);

    clutx = Pal16X;
    cluty = Pal16Y + GetFree16Slot();
    colors = (Uint16 *)Mem_New(Palette16ColorCount * sizeof(Uint16), BIGHEAP, 1);
    for (Sint32 i = 0; i < Palette16ColorCount; ++i)
        colors[i] = ((Uint16 *)&buf[sizeof(Sint32) + NumChars * sizeof(FontFileCharacter)])[i];

    r.x = clutx;
    r.y = cluty;
    r.w = Palette16ColorCount;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colors);
    Mem_Delete(colors);
    Clut = GetClut(clutx, cluty);

    tb = &buf[sizeof(Sint32)];
    db = &buf[sizeof(Sint32) + NumChars * sizeof(FontFileCharacter)] + Palette16ColorCount * sizeof(Uint16);
    for (Sint32 i = 0; i < NumChars; i++)
    {
        FontFileCharacter *pChar = (FontFileCharacter *)tb;
        CharTab[i].W = pChar->W;
        CharTab[i].H = pChar->H;
        CharTab[i].Baseline = pChar->Baseline;

        Sint32 image_w = pChar->ImageW;
        CharTab[i].Image = new SlicedImage2(db, image_w * 4, CharTab[i].H, 0, 0, 4, Clut);
        CharTab[i].Image->pack();
        CharTab[i].Image->removeFromMemory();
        CharTab[i].Image->JustX = JUST_LEFT;
        CharTab[i].Image->JustY = JUST_TOP;
        CharTab[i].Image->Shaded = true;

        // The pixels are 16-bit words, and every glyph starts at a multiple of four bytes.
        Sint32 padding = ((image_w * CharTab[i].H) & 1) * 2;
        db += image_w * CharTab[i].H * 2 + padding;
        tb += sizeof(FontFileCharacter);
    }

    FontFileCharacter *pFirst = (FontFileCharacter *)&buf[sizeof(Sint32)];
    CharTab[NumChars].W = pFirst->W;
    CharTab[NumChars].H = pFirst->H;
    CharTab[NumChars].Baseline = pFirst->Baseline;

    tb = &buf[sizeof(Sint32)];
    image_w = ((FontFileCharacter *)tb)->ImageW;
    crap_size = image_w * 2 * CharTab[NumChars].H;
    crap = (Uint8 *)Mem_New(crap_size, BIGHEAP, 1);
    // The fallback glyph is a pattern of colors 2 and 1. That a variable holds the
    // test of this loop is a best guess, as is its name.
    Sint32 i = 0;
    bool moreBytes = i < crap_size;
    while (moreBytes)
    {
        crap[i++] = 0x12;
        moreBytes = i < crap_size;
    }

    CharTab[NumChars].Image = new SlicedImage2(
        crap, image_w * 4, CharTab[NumChars].H,
        0, 0, 4, Clut);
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
 * Escape characters change the color; spaces advance by the first glyph's
 * width. When a text effect is attached it adjusts each glyph's color and
 * position before drawing and receives the positions before and after its
 * change afterward. Aliased and Shadow add extra semi-transparent passes per glyph,
 * the shadow pass offset by ShadowDx/ShadowDy.
 *
 * @param x          Screen X of the anchor: the left edge, center or right
 *                   edge of the string, as JustX says.
 * @param y          Screen Y of the anchor: the top, center, bottom or
 *                   baseline of the string, as JustY says.
 * @param str        Text to draw; may contain color escape characters.
 * @param drawFirst  Draw-order flag forwarded to each glyph sprite.
 */
void Font::draw(Sint32 x, Sint32 y, char *str, Sint32 drawFirst)
{
    Sint32 xstart;
    Sint32 strWidth;
    if (FixedWidth == 1)
        strWidth = fixedWidth(str);
    else
        strWidth = width(str);

    switch (JustX)
    {
    case JUST_LEFT:
        xstart = x;
        break;
    case JUST_CENTER:
        xstart = x - (strWidth >> 1);
        break;
    case JUST_RIGHT:
        xstart = x - strWidth;
        break;
    }

    Sint32 ystart;
    switch (JustY)
    {
    case JUST_TOP:
        ystart = y + heightAboveBaseline(str);
        break;
    case JUST_CENTER:
        ystart = y - (height(str) >> 1) + heightAboveBaseline(str);
        break;
    case JUST_BASELINE:
        ystart = y;
        break;
    case JUST_BOTTOM:
        ystart = y - height(str) + heightAboveBaseline(str);
        break;
    }

    char *ltr = str;
    Sint32 xt = xstart << FRACBITS;
    Sint32 yt = ystart << FRACBITS;
    while (*ltr != 0)
    {
        Sint32 i = getCharIndex(*ltr);
        if (i == NoGlyph)
        {
            if (isEscapeChar(*ltr))
            {
                handleEscapeChar(*ltr);
            }
            else
            {
                xt += CharTab[0].W * Scale;
            }
        }
        else
        {
            Sint32 ScreenX;
            Sint32 ScreenY;
            Sint32 PostEffectX;
            Sint32 PostEffectY;
            Sint32 PreEffectX;
            Sint32 PreEffectY;

            CharTab[i].Image->Scale = Scale;
            CharTab[i].Image->Transparent = false;
            CharTab[i].Image->TransType = TransAdd;
            CharTab[i].Image->R = R;
            CharTab[i].Image->G = G;
            CharTab[i].Image->B = B;

            ScreenX = xt;
            ScreenY = yt - CharTab[i].Baseline * Scale;

            if (CurrentTextEffect != 0)
            {
                PreEffectX = ScreenX;
                PreEffectY = ScreenY;
                CurrentTextEffect->getColor(
                    &CharTab[i].Image->R, &CharTab[i].Image->G, &CharTab[i].Image->B);
                CurrentTextEffect->getScreenPos(&ScreenX, &ScreenY);
                PostEffectX = ScreenX;
                PostEffectY = ScreenY;
            }

            if (FixedWidth != 0)
            {
                ScreenX += (fixedCharWidth(*ltr) << FRACBITS) - CharTab[i].W * Scale;
                xt += fixedCharWidth(*ltr) << FRACBITS;
            }
            else
            {
                xt += (CharTab[i].W + SpaceX) * Scale;
            }

            CharTab[i].Image->draw(ScreenX >> FRACBITS, ScreenY >> FRACBITS, drawFirst);

            if (Aliased)
            {
                CharTab[i].Image->Transparent = true;
                CharTab[i].Image->TransType = TransSubtract;
                CharTab[i].Image->draw(ScreenX >> FRACBITS, ScreenY >> FRACBITS, drawFirst);
            }

            if (Shadow)
            {
                CharTab[i].Image->Transparent = true;
                CharTab[i].Image->TransType = TransSubtract;
                CharTab[i].Image->R = 255;
                CharTab[i].Image->G = 255;
                CharTab[i].Image->B = 255;

                ScreenX += ShadowDx * Scale;
                ScreenY += ShadowDy * Scale;
                CharTab[i].Image->draw(ScreenX >> FRACBITS, ScreenY >> FRACBITS, drawFirst);
            }

            if (CurrentTextEffect != 0)
                CurrentTextEffect->PostEffect(PreEffectX, PreEffectY, PostEffectX, PostEffectY);
        }
        ltr++;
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
        Sint32 i = getCharIndex(*str);
        if (i == NoGlyph)
        {
            if (!isEscapeChar(*str))
                w += CharTab[0].W;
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
        Sint32 i = getCharIndex(*str);
        if (i != NoGlyph && max_h < CharTab[i].Baseline)
            max_h = CharTab[i].Baseline;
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
        Sint32 i = getCharIndex(*str);
        if (i != NoGlyph && max_h < CharTab[i].H - CharTab[i].Baseline)
            max_h = CharTab[i].H - CharTab[i].Baseline;
        str++;
    }
    return (max_h * Scale) >> FRACBITS;
}

/**
 * Map a character to its glyph index for the font's CharMap mode.
 *
 * CHARMAP_ALPHANUMERIC has letters, digits and punctuation, CHARMAP_NUMERIC digits and a
 * colon, and CHARMAP_LOWERCASE is like the first with its own lowercase letters
 * behind the punctuation.
 *
 * @param asc  Character to map.
 * @return Glyph index, NoGlyph for space and escape characters, or NumChars
 *         (the fallback glyph) for characters the font does not have.
 */
Sint32 Font::getCharIndex(char asc)
{
    Sint32 myCharMap = CharMap;
    if (myCharMap == CHARMAP_LOWERCASE)
    {
        if (asc >= 'a' && asc <= 'z')
            return asc - 'a' + 48;
        myCharMap = CHARMAP_ALPHANUMERIC;
    }
    if (myCharMap == CHARMAP_ALPHANUMERIC)
    {
        if (asc >= 'A' && asc <= 'Z')
            return asc - 'A';
        if (asc >= 'a' && asc <= 'z')
            return asc - 'a';
        if (asc >= '0' && asc <= '9')
            return asc - '0' + 26;
        if (asc == ' ')
            return NoGlyph;
        // The punctuation a font carries depends on how many characters it has.
        if (asc == '?' && NumChars >= 37)
            return 36;
        if (asc == '!' && NumChars >= 38)
            return 37;
        if (asc == ':' && NumChars >= 39)
            return 38;
        if (asc == '.' && NumChars >= 40)
            return 39;
        if (asc == ',' && NumChars >= 41)
            return 40;
        if (asc == '-' && NumChars >= 42)
            return 41;
        if (asc == '%' && NumChars >= 43)
            return 42;
        if (asc == '+' && NumChars >= 44)
            return 43;
        if (asc == '\'' && NumChars >= 45)
            return 44;
        if (asc == '#' && NumChars >= 46)
            return 45;
        if (asc == '/' && NumChars >= 47)
            return 46;
        if (asc == '$' && NumChars >= 48)
            return 47;
    }
    else if (myCharMap == CHARMAP_NUMERIC)
    {
        if (asc >= '0' && asc <= '9')
            return asc - '0';
        if (asc == ':')
            return NUMERIC_COLON;
        if (asc == ' ')
            return NoGlyph;
    }
    if (isEscapeChar(asc))
        return NoGlyph;
    return NumChars;
}

/**
 * Decode a text-formatting escape character.
 *
 * ']', '}', '>', '`' and '&' go back to the color before; '[', '{', '<', '|',
 * '~' and '^' each have a code of their own.
 *
 * @param asc  Character to test.
 * @return ESC_CHAR_GREEN to ESC_CHAR_RESTORE, or 0 if it is not an escape character.
 */
Sint32 Font::isEscapeChar(char asc)
{
    if (asc == ']')
        return ESC_CHAR_RESTORE;
    if (asc == '[')
        return ESC_CHAR_BLUE;
    if (asc == '}')
        return ESC_CHAR_RESTORE;
    if (asc == '{')
        return ESC_CHAR_ORANGE;
    if (asc == '>')
        return ESC_CHAR_RESTORE;
    if (asc == '<')
        return ESC_CHAR_GRAY;
    if (asc == '`')
        return ESC_CHAR_RESTORE;
    if (asc == '|')
        return ESC_CHAR_RED;
    if (asc == '&')
        return ESC_CHAR_RESTORE;
    if (asc == '~')
        return ESC_CHAR_GREEN;
    if (asc == '^')
        return ESC_CHAR_TOGGLESCALE;
    return 0;
}

/**
 * Apply a color-changing escape character.
 *
 * ESC_CHAR_RESTORE goes back to the color saved in OldR, OldG and OldB. The codes
 * named after a color save the current one there and set their own. ESC_CHAR_TOGGLESCALE
 * changes nothing.
 *
 * @param asc  Escape character to apply.
 */
void Font::handleEscapeChar(char asc)
{
    Sint32 escCode = isEscapeChar(asc);
    if (escCode == ESC_CHAR_TOGGLESCALE)
        return;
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
 * Measure a string as the sum of each character's fixed advance.
 *
 * @param pString  Text to measure.
 * @return Sum of the fixed advances of every character.
 */
Sint32 Font::fixedWidth(char *pString)
{
    Sint32 width = 0;
    for (; *pString != 0; pString++)
        width += fixedCharWidth(*pString);
    return width;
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
    if (isEscapeChar(asc))
        return 0;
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
 * Release the font's palette slot, destroy every glyph image including the
 * fallback glyph, and free the character table.
 */
void Font::unload()
{
    if (Clut != NoClut)
    {
        Free16Slot(Clut);
    }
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
    Uint8 *pData = (Uint8 *)Mem_New(size, BIGHEAP, 1);
    FileIO_Load(pData);
    FileIO_Sync();
    // That a variable holds the font is a best guess, as is its name.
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
        if (FontTab[slot] == 0)
            break;
    }
    FontTab[slot] = new Font(pData);
    strcpy(FontName[slot], fontname);
    return FontTab[slot];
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
        if (strcmp(FontName[slot], fontname) == 0)
            break;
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
        if (strcmp(FontName[slot], fontname) == 0)
            break;
    }
    FontTab[slot]->unload();
    delete FontTab[slot];
    FontTab[slot] = 0;
}
