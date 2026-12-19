// FONTTOOLS.cpp -- Font loading, glyph drawing and measurement, and
// FontManager's font registry
// Object: FONTTOOLS.CPP, text 0x8005ACB8-0x8005C228

#include "FONTTOOLS.h"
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

// Forward declarations of other game structures
struct CBit;
struct CGlow;
struct CSpecialDisplay;
struct CFlatBit;
struct TextEffect;
struct RailPoint;
struct SCardHead;
struct SCamera;
struct STexWibVertInfo;
struct SViewport;
struct SColCache;
struct SLineInfo;
struct STexWibItemInfo;
struct SBlockHeader;
struct ControllerData;

/** Return the glyph entry at index in a character table. */
inline FontCharacter *FontTools_GetCharacter(FontCharacter *table, int index)
{
    return (FontCharacter *)(index * sizeof(FontCharacter) + (int)table);
}

/** Return the address of slot index in a font pointer table. */
inline Font **FontTools_GetFontSlot(Font **table, int index)
{
    return (Font **)(index * sizeof(Font *) + (int)table);
}

// Read a native int or Uint16 from packed font resource data.
#define FontTools_ReadInt(data) (*(int *)(data))
#define FontTools_ReadU16(data) (*(Uint16 *)(data))

/** Read the low byte of a little-endian word. */
inline Uint8 FontTools_LowByte(const int &word)
{
    return word;
}

/** Read the low halfword of a little-endian word. */
inline Uint16 FontTools_LowHalf(const int &word)
{
    return word;
}

/**
 * FontManager's registry: up to eight font names (16 bytes each) and the
 * matching loaded-font pointers.
 */
char FontManager::FontName[8][16] = {{0}};
Font *FontManager::FontTab[8] = {0};
int FontManager::dumb = 0;

// Default font file name and a test greeting; nothing in this file uses them.
static char FontTools_DefaultFontName[12] = "mainf.fnt";
static char FontTools_Greeting[12] = "Hello world";

// Functions

/**
 * Initialize an empty font.
 *
 * Marks the Clut unassigned (-1).
 *
 * Address:   0x8005ACB8
 * Font::Font(void)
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
 * Address:   0x8005ACD0
 * Font::Font(unsigned char *)
 *
 * @param buf   Packed font data.
 */
Font::Font(unsigned char *buf)
{
    int clutx;
    int cluty;
    unsigned short *colors;
    RECT r;
    unsigned char *db;
    unsigned char *tb;
    int image_w;
    int crap_size;
    unsigned char *crap;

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
    colors = (unsigned short *)Mem_New(16 * sizeof(unsigned short), 1, 1);
    {
        int i = 0;
        unsigned short *colorEntry = colors;
        do
        {
            *colorEntry = FontTools_ReadU16(
                buf + NumChars * sizeof(FontCharacter) + 4 + i * 2);
            i++;
            colorEntry++;
        } while (i < 16);
    }

    r.x = clutx;
    r.y = cluty;
    r.w = 16;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colors);
    Mem_Delete(colors);
    Clut = GetClut(clutx, cluty);

    tb = buf + 4;
    int imageDataOffset = NumChars * sizeof(FontCharacter) + 4;
    db = &buf[imageDataOffset] + 32;
    unsigned char *firstCharacter = tb;
    {
        int i = 0;
        FontCharacter *characterTable = CharTab;
        unsigned char *heightField;
        unsigned char *baselineField;
        if (NumChars > 0)
        {
            baselineField = buf + 12;
            heightField = buf + 8;
            do
            {
                characterTable[i].W = FontTools_ReadInt(heightField + 8);
                CharTab[i].H = FontTools_ReadInt(heightField);
                CharTab[i].Baseline = FontTools_ReadInt(baselineField);

                int image_w = FontTools_ReadInt(tb);
                CharTab[i].Image = new SlicedImage2(
                    db, image_w * 4, CharTab[i].H, 0, 0, 4, Clut);

                CharTab[i].Image->pack();
                CharTab[i].Image->removeFromMemory();
                CharTab[i].Image->JustX = 0;
                CharTab[i].Image->JustY = 0;
                CharTab[i].Image->Shaded = true;

                characterTable = CharTab;
                int pixelCount = image_w * characterTable[i].H;
                int oddPixelPadding = pixelCount & 1;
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
    crap = (unsigned char *)Mem_New(crap_size, 1, 1);
    {
        /* Fill the fallback glyph's pixel buffer with 0x12. */
        int i = 0;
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
 *
 * Address:   0x8005B150
 * Font::~Font()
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
 * Address:   0x8005B180
 * Font::draw(int x, int y, char *str, int depth)
 *
 * @param x          Screen X of the anchor: the left edge, centre or right
 *                   edge of the string for JustX 0, 1 or 2.
 * @param y          Screen Y of the anchor: the top, centre, bottom or
 *                   baseline of the string for JustY 0, 1, 2 or 3.
 * @param str        Text to draw; may contain colour escape characters.
 * @param drawFirst  Draw-order flag forwarded to each glyph sprite.
 */
void Font::draw(int x, int y, char *str, int drawFirst)
{
    int strWidth;
    if (FixedWidth == 1)
    {
        strWidth = this->fixedWidth(str);
    }
    else
    {
        strWidth = width(str);
    }

    int xstart;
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

    int ystart;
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

    int xt = xstart << 12;
    int yt = ystart << 12;
    char *ltr = str;
    if (*ltr == 0)
        return;

    do
    {
        int i = getCharIndex(*ltr);
        if (i == -1)
        {
            if (isEscapeChar(*ltr))
            {
                handleEscapeChar(*ltr);
                goto next;
            }

            xt += CharTab[0].W * Scale;
        }
        else
        {
            int ScreenX;
            int ScreenY;
            int PostEffectX;
            int PostEffectY;
            int PreEffectX;
            int PreEffectY;

            CharTab[i].Image->Scale = Scale;
            CharTab[i].Image->Transparent = false;
            CharTab[i].Image->TransType = 1;
            CharTab[i].Image->R = R;
            CharTab[i].Image->G = G;
            CharTab[i].Image->B = B;

            int aboveScaled = CharTab[i].Baseline * Scale;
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
    next:
        ltr++;
    } while (*ltr != 0);
}

/**
 * Measure a string's proportional width at the font's scale.
 *
 * Each glyph adds its width plus SpaceX, a space adds the first glyph's width,
 * and escape characters add nothing.
 *
 * Address:   0x8005B704
 * Font::width(char *)
 *
 * @param str  Text to measure.
 * @return Scaled pixel width of the whole string.
 */
int Font::width(char *str)
{
    int w = 0;
    if (*str != 0)
    {
        do
        {
            int i = getCharIndex(*str);
            if (i != -1)
                goto found;
            {
                int esc = isEscapeChar(*str);
                if (esc != 0)
                    goto next;
                w += CharTab[0].W;
                goto next;
            }
        found:
        {
            // A glyph advances by its width plus SpaceX.
            w += SpaceX + FontTools_GetCharacter(CharTab, i)->W;
        }
        next:
            str++;
        } while (*str != 0);
    }
    return (w * Scale) >> 12;
}

/**
 * Return a string's total height: its extent above the baseline plus its
 * extent below it.
 *
 * Address:   0x8005B7D4
 * Font::height(char *)
 *
 * @param str  Text to measure.
 * @return Scaled pixel height of the string.
 */
int Font::height(char *str)
{
    return heightAboveBaseline(str) + heightBelowBaseline(str);
}

/**
 * Measure how far a string extends above its baseline at the font's scale.
 *
 * The result is the largest Baseline of the string's glyphs; spaces and escape
 * characters are ignored.
 *
 * Address:   0x8005B820
 * Font::heightAboveBaseline(char *)
 *
 * @param str  Text to measure.
 * @return Scaled maximum ascent of the string.
 */
int Font::heightAboveBaseline(char *str)
{
    int max_h = 0;
    if (*str != 0)
    {
        do
        {
            int i = getCharIndex(*str);
            if (i != -1)
            {
                FontCharacter *entry = FontTools_GetCharacter(CharTab, i);
                if (max_h < entry->Baseline)
                {
                    max_h = entry->Baseline;
                }
            }
            str++;
        } while (*str != 0);
    }
    return (max_h * Scale) >> 12;
}

/**
 * Measure how far a string extends below its baseline at the font's scale.
 *
 * The result is the largest H - Baseline of the string's glyphs; spaces and
 * escape characters are ignored.
 *
 * Address:   0x8005B8D4
 * Font::heightBelowBaseline(char *)
 *
 * @param str  Text to measure.
 * @return Scaled maximum descent of the string.
 */
int Font::heightBelowBaseline(char *str)
{
    int max_h = 0;
    if (*str != 0)
    {
        do
        {
            int i = getCharIndex(*str);
            if (i != -1)
            {
                FontCharacter *entry = FontTools_GetCharacter(CharTab, i);
                if (max_h < entry->H - entry->Baseline)
                {
                    max_h = entry->H - entry->Baseline;
                }
            }
            str++;
        } while (*str != 0);
    }
    return (max_h * Scale) >> 12;
}

/**
 * Map a character to its glyph index for the font's CharMap mode.
 *
 * Modes: 0 = letters, digits and punctuation; 1 = digits and ':';
 * 2 = lowercase letters from index 48, otherwise as mode 0.
 *
 * Address:   0x8005B98C
 * Font::getCharIndex(char)
 *
 * @param asc  Character to map.
 * @return Glyph index, -1 for space/escape characters, or NumChars (the
 *         fallback glyph) for unmapped characters.
 */
int Font::getCharIndex(char asc)
{
    int myCharMap = CharMap;
    if (myCharMap == 2)
    {
        if ((Uint8)(asc - 'a') < 26)
            return asc - 'a' + 48;
        myCharMap = 0;
    }
    if (myCharMap != 0)
        goto mode1;
    // Mode 0: standard character mapping
    {
        if ((Uint8)(asc - 'A') < 26)
            return asc - 'A';
        if ((Uint8)(asc - 'a') < 26)
            return asc - 'a';
        if ((unsigned)(asc - '0') < 10)
            return asc - '0' + 26;
        if (asc == ' ')
            return -1;
        if (asc == '?')
        {
            if (NumChars >= 37)
                return 36;
        }
        if (asc == '!')
        {
            if (NumChars >= 38)
                return 37;
        }
        if (asc == ':')
        {
            if (NumChars >= 39)
                return 38;
        }
        if (asc == '.')
        {
            if (NumChars >= 40)
                return 39;
        }
        if (asc == ',')
        {
            if (NumChars >= 41)
                return 40;
        }
        if (asc == '-')
        {
            if (NumChars >= 42)
                return 41;
        }
        if (asc == '%')
        {
            if (NumChars >= 43)
                return 42;
        }
        if (asc == '+')
        {
            if (NumChars >= 44)
                return 43;
        }
        if (asc == '\'')
        {
            if (NumChars >= 45)
                return 44;
        }
        if (asc == '#')
        {
            if (NumChars >= 46)
                return 45;
        }
        if (asc == '/')
        {
            if (NumChars >= 47)
                return 46;
        }
        if (asc == '$')
        {
            if (NumChars >= 48)
                return 47;
        }
        goto escape_check;
    }
mode1:
    if (myCharMap != 1)
        goto escape_check;
    {
        if ((Uint8)(asc - '0') < 10)
            return asc - '0';
        if (asc == ':')
            return 10;
        if (asc == ' ')
            return -1;
    }
escape_check:
{
    int esc = isEscapeChar(asc);
    if (esc != 0)
        return -1;
    return NumChars;
}
}

/**
 * Decode a text-formatting escape character.
 *
 * ']', '}', '>', '`' and '&' map to 0xFE; '[', '{', '<', '|', '~'
 * and '^' map to their own codes.
 *
 * Address:   0x8005BC20
 * Font::isEscapeChar(char)
 *
 * @param asc  Character to test.
 * @return Escape code (0xF8-0xFE), or 0 if not an escape character.
 */
int Font::isEscapeChar(char asc)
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
 * Address:   0x8005BCC0
 * Font::handleEscapeChar(char)
 *
 * @param asc  Escape character to apply.
 */
void Font::handleEscapeChar(char asc)
{
    int escCode = isEscapeChar(asc);
    if (escCode == 250)
        goto done;
    if (escCode == 254)
    {
        int r = OldR;
        int g = OldG;
        int b = OldB;
        R = r;
        G = g;
        B = b;
        goto done;
    }
    if (escCode == 253)
    {
        int oldR = FontTools_LowByte(R);
        int oldG = FontTools_LowByte(G);
        int oldB = FontTools_LowByte(B);
        R = 0;
        G = 128;
        B = 0xFF;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
        goto done;
    }
    if (escCode == 252)
    {
        int oldR = FontTools_LowByte(R);
        int oldG = FontTools_LowByte(G);
        int oldB = FontTools_LowByte(B);
        R = 0xFF;
        G = 128;
        B = 0;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
        goto done;
    }
    if (escCode == 251)
    {
        int oldR = FontTools_LowByte(R);
        int oldG = FontTools_LowByte(G);
        int oldB = FontTools_LowByte(B);
        R = 64;
        G = 64;
        B = 64;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
        goto done;
    }
    if (escCode == 249)
    {
        int oldR = FontTools_LowByte(R);
        int oldG = FontTools_LowByte(G);
        int oldB = FontTools_LowByte(B);
        R = 128;
        G = 64;
        B = 64;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
        goto done;
    }
    if (escCode != 248)
        goto done;
    {
        int oldR = FontTools_LowByte(R);
        int oldG = FontTools_LowByte(G);
        int oldB = FontTools_LowByte(B);
        R = 64;
        G = 128;
        B = 64;
        OldR = oldR;
        OldG = oldG;
        OldB = oldB;
    }
done:;
}

/**
 * Measure a string as the sum of each character's fixed advance.
 *
 * Address:   0x8005BE14
 * Font::fixedWidth(char *)
 *
 * @param pString  Text to measure.
 * @return Sum of the fixed advances of every character.
 */
int Font::fixedWidth(char *pString)
{
    int width = 0;
    if (*pString == 0)
        goto done;
    do
    {
        int w = fixedCharWidth(*pString);
        pString++;
        width += w;
    } while (*pString != 0);
done:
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
 * Address:   0x8005BE7C
 * Font::fixedCharWidth(char)
 *
 * @param asc  Character to measure.
 * @return Scaled fixed advance of the glyph.
 */
int Font::fixedCharWidth(char asc)
{
    int charWidth = 0;
    unsigned char character = asc;
    if (isEscapeChar(character) != 0)
    {
        return 0;
    }
    if (CharMap == 0)
        goto defwidth;
    if (CharMap == 2)
        goto defwidth;
    if (CharMap != 1)
        goto done;
    if (character != ':')
        goto defwidth;
    charWidth = (CharTab[10].W + SpaceX) * Scale;
    goto done;
defwidth:
    charWidth = (CharTab[0].W + SpaceX) * Scale;
done:
    return charWidth >> 12;
}

/**
 * Set the current text color.
 *
 * Address:   0x8005BF24
 * Font::setRGB(int, int, int)
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void Font::setRGB(int r, int g, int b)
{
    R = r;
    G = g;
    B = b;
}

/**
 * Attach the effect used while drawing text.
 *
 * Address:   0x8005BF34
 * Font::SetTextEffect(TextEffect *)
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
 *
 * Address:   0x8005BF3C
 * Font::unload(void)
 */
void Font::unload()
{
    if (Clut != -1)
    {
        Free16Slot(FontTools_LowHalf(Clut));
    }
    int i = 0;
    if (NumChars + 1 <= 0)
        goto done;
    do
    {
        if (CharTab[i].Image != 0)
        {
            delete CharTab[i].Image;
        }
        i++;
    } while (i < NumChars + 1);
done:
    Mem_Delete(CharTab);
}

/**
 * Load a font file and register it under its file name.
 *
 * The file's data is freed once the font has been built from it.
 *
 * Address:   0x8005BFEC
 * FontManager::LoadFont(char *)
 *
 * @param filename  Font file to load; also the name it is registered under.
 * @return The registered font.
 */
Font *FontManager::LoadFont(char *filename)
{
    int handle = FileIO_Open(filename);
    unsigned char *pData = (unsigned char *)Mem_New(handle, 1, 1);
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
 * Address:   0x8005C058
 * FontManager::LoadFont(unsigned char *, char *)
 *
 * @param pData  Packed font data.
 * @param fontname  Name to register the font under.
 * @return Loaded font pointer, or 0 on allocation failure.
 */
Font *FontManager::LoadFont(unsigned char *pData, char *fontname)
{
    int slot = 0;
    Font **fontTab = FontManager::FontTab;
    Font **candidate = fontTab;
    do
    {
        if (*candidate == 0)
            goto found;
        slot++;
        candidate++;
    } while (slot < 8);
found:
{
    Font **fontSlot = FontTools_GetFontSlot(fontTab, slot);
    *fontSlot = new Font(pData);
    strcpy(FontManager::FontName[slot], fontname);
    return *fontSlot;
}
}

/**
 * Find a registered font by name.
 *
 * Address:   0x8005C10C
 * FontManager::GetFont(char *)
 *
 * @param fontname  Name of a previously loaded font.
 * @return Matching font pointer; the name must be registered.
 */
Font *FontManager::GetFont(char *fontname)
{
    int slot = 0;
    char *registeredName = &FontManager::FontName[0][0];
    do
    {
        if (strcmp(registeredName, fontname) == 0)
            goto found;
        slot++;
        registeredName += sizeof(FontManager::FontName[0]);
    } while (slot < 8);
found:
    return FontManager::FontTab[slot];
}

/**
 * Unload, destroy and unregister a font by name.
 *
 * Address:   0x8005C180
 * FontManager::UnloadFont(char *)
 *
 * @param fontname  Name of a previously loaded font.
 */
void FontManager::UnloadFont(char *fontname)
{
    int slot = 0;
    char *registeredName = &FontManager::FontName[0][0];
    do
    {
        if (strcmp(registeredName, fontname) == 0)
            goto found;
        slot++;
        if (slot >= 8)
            goto found;
        registeredName += sizeof(FontManager::FontName[0]);
    } while (1);
found:
{
    Font **fontSlot = FontTools_GetFontSlot(FontManager::FontTab, slot);
    (*fontSlot)->unload();
    if (*fontSlot != 0)
    {
        delete *fontSlot;
    }
    *fontSlot = 0;
}
}
