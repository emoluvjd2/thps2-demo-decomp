// FONTTOOLS.cpp -- Font loading, glyph drawing and measurement, and
// FontManager's font registry

#include "FONTTOOLS.h"
#include "TYPES.h"
#include "IMAGE.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "TEXTEFFECT.h"

// File I/O and palette-slot APIs.
#include "FILEIO.h"
#include "PAL.h"
#include "MEM.h"
#include <STRINGS.H>

// Read a native int or Uint16 from packed font resource data.
#define FontTools_ReadInt(data) (*(Sint32 *)(data))
#define FontTools_ReadU16(data) (*(Uint16 *)(data))

/** Read the low byte of a little-endian word. */
inline Uint8 FontTools_LowByte(const Sint32 &word)
{
    return word;
}

/** Read the low halfword of a little-endian word. */
inline Uint16 FontTools_LowHalf(const Sint32 &word)
{
    return word;
}

/**
 * FontManager's registry: up to eight font names (16 bytes each) and the
 * matching loaded-font pointers.
 */
Font *FontManager::FontTab[8];
char FontManager::FontName[8][16];
Sint32 FontManager::dumb = 0;

// Both strings precede the Font vtable. Their original use is unknown.
static char FontTools_DefaultFontName[] = "mainf.fnt";
static char FontTools_Greeting[] = "Hello world";

// Functions

/**
 * Initialize an empty font.
 *
 * Marks the Clut unassigned (-1).
 */
Font::Font()
{
    Clut = -1;
}

/**
 * Construct a font from its packed resource data.
 *
 * Initializes font rendering defaults, uploads the embedded 16-color
 * palette, creates glyph images, and builds the fallback glyph.
 *
 * @param buf   Packed font data.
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

    JustX = 0;
    JustY = 0;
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
    Scale = 0x1000;
    CurrentTextEffect = 0;

    NumChars = FontTools_ReadInt(buf);
    CharTab = (FontCharacter *)Mem_New((NumChars + 1) * sizeof(FontCharacter), 1, 1);

    clutx = Pal16X;
    cluty = Pal16Y + GetFree16Slot();
    colors = (Uint16 *)Mem_New(16 * sizeof(Uint16), 1, 1);
    for (Sint32 i = 0; i < 16; ++i)
    {
        colors[i] = FontTools_ReadU16(
            buf + NumChars * sizeof(FontCharacter) + 4 + i * 2);
    }

    r.x = clutx;
    r.y = cluty;
    r.w = 16;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colors);
    Mem_Delete(colors);
    Clut = GetClut(clutx, cluty);

    tb = buf + 4;
    Sint32 imageDataOffset = NumChars * sizeof(FontCharacter) + 4;
    db = &buf[imageDataOffset] + 32;
    Uint8 *firstCharacter = tb;
    {
        Sint32 i = 0;
        FontCharacter *characterTable = CharTab;
        Uint8 *heightField;
        Uint8 *baselineField;
        if (NumChars > 0)
        {
            baselineField = buf + 12;
            heightField = buf + 8;
            do
            {
                characterTable[i].W = FontTools_ReadInt(heightField + 8);
                CharTab[i].H = FontTools_ReadInt(heightField);
                CharTab[i].Baseline = FontTools_ReadInt(baselineField);

                Sint32 image_w = FontTools_ReadInt(tb);
                CharTab[i].Image = new SlicedImage2(
                    db, image_w * 4, CharTab[i].H, 0, 0, 4, Clut);

                CharTab[i].Image->pack();
                CharTab[i].Image->removeFromMemory();
                CharTab[i].Image->JustX = 0;
                CharTab[i].Image->JustY = 0;
                CharTab[i].Image->Shaded = true;

                characterTable = CharTab;
                Sint32 pixelCount = image_w * characterTable[i].H;
                Sint32 oddPixelPadding = pixelCount & 1;
                oddPixelPadding <<= 1;
                pixelCount <<= 1;
                pixelCount += oddPixelPadding;
                heightField += sizeof(FontCharacter);
                baselineField += sizeof(FontCharacter);
                tb += sizeof(FontCharacter);
                db += pixelCount;
                i++;
            } while (i < NumChars);
        }
    }

    CharTab[NumChars].W = FontTools_ReadInt(firstCharacter + 12);
    CharTab[NumChars].H = FontTools_ReadInt(firstCharacter + 4);
    CharTab[NumChars].Baseline = FontTools_ReadInt(firstCharacter + 8);

    image_w = FontTools_ReadInt(buf + 4);
    crap_size = image_w * (CharTab[NumChars].H << 1);
    crap = (Uint8 *)Mem_New(crap_size, 1, 1);
    {
        /* Fill the fallback glyph's pixel buffer with 0x12. */
        Sint32 i = 0;
        bool moreBytes = i < crap_size;
        while (moreBytes)
        {
            crap[i++] = 18;
            moreBytes = i < crap_size;
        }
    }

    CharTab[NumChars].Image = new SlicedImage2(
        crap, image_w * 4, CharTab[NumChars].H,
        0, 0, 4, Clut);
    Mem_Delete(crap);
    CharTab[NumChars].Image->pack();
    CharTab[NumChars].Image->removeFromMemory();
    CharTab[NumChars].Image->JustX = 0;
    CharTab[NumChars].Image->JustY = 0;
    CharTab[NumChars].Image->Shaded = true;
}

/**
 * Destroy a font. Glyph storage is released separately by unload().
 */
Font::~Font()
{
}

/**
 * Draw a string using the font's justification, colour and scale.
 *
 * Escape characters change the colour; spaces advance by the first glyph's
 * width. When a text effect is attached it adjusts each glyph's colour and
 * position before drawing and receives the pre- and post-effect positions
 * afterwards. Aliased and Shadow add extra semi-transparent passes per glyph,
 * the shadow pass offset by ShadowDx/ShadowDy.
 *
 * @param x          Screen X of the anchor: the left edge, centre or right
 *                   edge of the string for JustX 0, 1 or 2.
 * @param y          Screen Y of the anchor: the top, centre, bottom or
 *                   baseline of the string for JustY 0, 1, 2 or 3.
 * @param str        Text to draw; may contain colour escape characters.
 * @param drawFirst  Draw-order flag forwarded to each glyph sprite.
 */
void Font::draw(Sint32 x, Sint32 y, char *str, Sint32 drawFirst)
{
    Sint32 strWidth;
    if (FixedWidth == 1)
    {
        strWidth = this->fixedWidth(str);
    }
    else
    {
        strWidth = width(str);
    }

    Sint32 xstart;
    {
        switch (JustX)
        {
        case 0:
            xstart = x;
            break;
        case 1:
            xstart = x - (strWidth >> 1);
            break;
        case 2:
            xstart = x - strWidth;
            break;
        default:
            break;
        }
    }

    Sint32 ystart;
    {
        switch (JustY)
        {
        case 0:
            ystart = y + heightAboveBaseline(str);
            break;
        case 1:
            ystart = y - (height(str) >> 1) + heightAboveBaseline(str);
            break;
        case 3:
            ystart = y;
            break;
        case 2:
            ystart = y - height(str) + heightAboveBaseline(str);
            break;
        default:
            break;
        }
    }

    Sint32 xt = xstart << 12;
    Sint32 yt = ystart << 12;
    char *ltr = str;
    for (; *ltr != 0; ltr++)
    {
        Sint32 i = getCharIndex(*ltr);
        if (i == -1)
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
            CharTab[i].Image->TransType = 1;
            CharTab[i].Image->R = R;
            CharTab[i].Image->G = G;
            CharTab[i].Image->B = B;

            Sint32 aboveScaled = CharTab[i].Baseline * Scale;
            ScreenX = xt;
            ScreenY = yt - aboveScaled;

            TextEffect *colourEffect = CurrentTextEffect;
            if (colourEffect != 0)
            {
                PreEffectX = ScreenX;
                PreEffectY = ScreenY;
                SlicedImage2 *sprite = CharTab[i].Image;
                colourEffect->getColor(&sprite->R, &sprite->G, &sprite->B);
                TextEffect *positionEffect = CurrentTextEffect;
                positionEffect->getScreenPos(&ScreenX, &ScreenY);
                PostEffectX = ScreenX;
                PostEffectY = ScreenY;
            }

            if (FixedWidth != 0)
            {
                ScreenX += (fixedCharWidth(*ltr) << 12) - CharTab[i].W * Scale;
                xt += fixedCharWidth(*ltr) << 12;
            }
            else
            {
                xt += (CharTab[i].W + SpaceX) * Scale;
            }

            {
                SlicedImage2 *sprite = CharTab[i].Image;
                sprite->draw(ScreenX >> 12, ScreenY >> 12, drawFirst);
            }

            if (Aliased)
            {
                CharTab[i].Image->Transparent = true;
                CharTab[i].Image->TransType = 2;
                SlicedImage2 *sprite = CharTab[i].Image;
                sprite->draw(ScreenX >> 12, ScreenY >> 12, drawFirst);
            }

            if (Shadow)
            {
                CharTab[i].Image->Transparent = true;
                CharTab[i].Image->TransType = 2;
                CharTab[i].Image->R = 0xFF;
                CharTab[i].Image->G = 0xFF;
                CharTab[i].Image->B = 0xFF;

                CharTab[i].Image->draw(
                    (ScreenX += ShadowDx * Scale) >> 12,
                    (ScreenY += ShadowDy * Scale) >> 12, drawFirst);
            }

            TextEffect *effect = CurrentTextEffect;
            if (effect != 0)
            {
                effect->PostEffect(
                    PreEffectX, PreEffectY, PostEffectX, PostEffectY);
            }
        }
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
    for (; *str != 0; ++str)
    {
        Sint32 i = getCharIndex(*str);
        if (i == -1)
        {
            if (!isEscapeChar(*str))
                w += CharTab[0].W;
        }
        else
            w += SpaceX + CharTab[i].W;
    }
    return (w * Scale) >> 12;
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
    for (; *str != 0; ++str)
    {
        Sint32 i = getCharIndex(*str);
        if (i != -1 && max_h < CharTab[i].Baseline)
            max_h = CharTab[i].Baseline;
    }
    return (max_h * Scale) >> 12;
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
    for (; *str != 0; ++str)
    {
        Sint32 i = getCharIndex(*str);
        if (i != -1 && max_h < CharTab[i].H - CharTab[i].Baseline)
            max_h = CharTab[i].H - CharTab[i].Baseline;
    }
    return (max_h * Scale) >> 12;
}

/**
 * Map a character to its glyph index for the font's CharMap mode.
 *
 * Modes: 0 = letters, digits and punctuation; 1 = digits and ':';
 * 2 = lowercase letters from index 48, otherwise as mode 0.
 *
 * @param asc  Character to map.
 * @return Glyph index, -1 for space/escape characters, or NumChars (the
 *         fallback glyph) for unmapped characters.
 */
Sint32 Font::getCharIndex(char asc)
{
    Sint32 myCharMap = CharMap;
    if (myCharMap == 2)
    {
        if (asc >= 'a' && asc <= 'z')
            return asc - 'a' + 48;
        myCharMap = 0;
    }
    if (myCharMap == 0)
    {
        if (asc >= 'A' && asc <= 'Z')
            return asc - 'A';
        if (asc >= 'a' && asc <= 'z')
            return asc - 'a';
        if (asc >= '0' && asc <= '9')
            return asc - '0' + 26;
        if (asc == ' ')
            return -1;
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
    else if (myCharMap == 1)
    {
        if (asc >= '0' && asc <= '9')
            return asc - '0';
        if (asc == ':')
            return 10;
        if (asc == ' ')
            return -1;
    }
    if (isEscapeChar(asc))
        return -1;
    return NumChars;
}

/**
 * Decode a text-formatting escape character.
 *
 * ']', '}', '>', '`' and '&' map to 0xFE; '[', '{', '<', '|', '~'
 * and '^' map to their own codes.
 *
 * @param asc  Character to test.
 * @return Escape code (0xF8-0xFE), or 0 if not an escape character.
 */
Sint32 Font::isEscapeChar(char asc)
{
    if (asc == ']')
        return 254;
    if (asc == '[')
        return 253;
    if (asc == '}')
        return 254;
    if (asc == '{')
        return 252;
    if (asc == '>')
        return 254;
    if (asc == '<')
        return 251;
    if (asc == '`')
        return 254;
    if (asc == '|')
        return 249;
    if (asc == '&')
        return 254;
    if (asc == '~')
        return 248;
    if (asc == '^')
        return 250;
    return 0;
}

/**
 * Apply a colour-changing escape character.
 *
 * Code 0xFE restores the colour saved in OldR/OldG/OldB. Codes 0xFD, 0xFC,
 * 0xFB, 0xF9 and 0xF8 save the low byte of each current colour component
 * there and set their own colour. Code 0xFA leaves the colour unchanged.
 *
 * @param asc  Escape character to apply.
 */
void Font::handleEscapeChar(char asc)
{
    Sint32 escCode = isEscapeChar(asc);
    if (escCode == 250)
        return;
    if (escCode == 254)
    {
        Sint32 r = OldR;
        Sint32 g = OldG;
        Sint32 b = OldB;
        R = r;
        G = g;
        B = b;
    }
    else if (escCode == 253)
    {
        Sint32 oldR = FontTools_LowByte(R);
        Sint32 oldG = FontTools_LowByte(G);
        Sint32 oldB = FontTools_LowByte(B);
        R = 0;
        G = 128;
        B = 0xFF;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
    }
    else if (escCode == 252)
    {
        Sint32 oldR = FontTools_LowByte(R);
        Sint32 oldG = FontTools_LowByte(G);
        Sint32 oldB = FontTools_LowByte(B);
        R = 0xFF;
        G = 128;
        B = 0;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
    }
    else if (escCode == 251)
    {
        Sint32 oldR = FontTools_LowByte(R);
        Sint32 oldG = FontTools_LowByte(G);
        Sint32 oldB = FontTools_LowByte(B);
        R = 64;
        G = 64;
        B = 64;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
    }
    else if (escCode == 249)
    {
        Sint32 oldR = FontTools_LowByte(R);
        Sint32 oldG = FontTools_LowByte(G);
        Sint32 oldB = FontTools_LowByte(B);
        R = 128;
        G = 64;
        B = 64;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
    }
    else if (escCode == 248)
    {
        Sint32 oldR = FontTools_LowByte(R);
        Sint32 oldG = FontTools_LowByte(G);
        Sint32 oldB = FontTools_LowByte(B);
        R = 64;
        G = 128;
        B = 64;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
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
    while (*pString != 0)
    {
        width += fixedCharWidth(*pString);
        pString++;
    }
    return width;
}

/**
 * Return one character's advance in fixed-width layout.
 *
 * Escape characters have no advance. In number mode (CharMap == 1) a ':' is
 * measured from its own glyph entry (CharTab[10]); every other character is
 * measured from the first entry. Any CharMap other than 0, 1 or 2 gives no
 * advance.
 *
 * @param asc  Character to measure.
 * @return Scaled fixed advance of the glyph.
 */
Sint32 Font::fixedCharWidth(char asc)
{
    Sint32 charWidth = 0;
    Uint8 character = asc;
    if (isEscapeChar(character) != 0)
    {
        return 0;
    }
    if (CharMap == 0 || CharMap == 2)
    {
        charWidth = (CharTab[0].W + SpaceX) * Scale;
    }
    else if (CharMap == 1)
    {
        if (character == ':')
            charWidth = (CharTab[10].W + SpaceX) * Scale;
        else
            charWidth = (CharTab[0].W + SpaceX) * Scale;
    }
    return charWidth >> 12;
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
 * @param pEffect  Effect that adjusts each glyph's colour and position, or 0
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
    if (Clut != -1)
    {
        Free16Slot(FontTools_LowHalf(Clut));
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
    Sint32 handle = FileIO_Open(filename);
    Uint8 *pData = (Uint8 *)Mem_New(handle, 1, 1);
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
 * @param pData  Packed font data.
 * @param fontname  Name to register the font under.
 * @return Loaded font pointer, or 0 on allocation failure.
 */
Font *FontManager::LoadFont(Uint8 *pData, char *fontname)
{
    Sint32 slot;
    for (slot = 0; slot < 8; ++slot)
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
    for (slot = 0; slot < 8; ++slot)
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
    for (slot = 0; slot < 8; ++slot)
    {
        if (strcmp(FontName[slot], fontname) == 0)
            break;
    }
    FontTab[slot]->unload();
    delete FontTab[slot];
    FontTab[slot] = 0;
}
