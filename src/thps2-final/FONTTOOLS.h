// Interface for FONTTOOLS.cpp.
#ifndef FONTTOOLS_INC_H
#define FONTTOOLS_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "IMAGE.h"

struct Font;
struct TextEffect;

/** Registry for the loaded fonts, eight at most. */
struct FontManager
{
    /** Load a font file and register it under its file name. */
    static Font *LoadFont(char *filename);
    /** Build a font from a font file in memory and register it. */
    static Font *LoadFont(Uint8 *pData, char *fontname);
    /** Tell whether a font is registered under a name. */
    static bool IsFontLoaded(char *fontname);
    /** Find a registered font by name. */
    static Font *GetFont(char *fontname);
    /** Unload a font and take it out of the registry. */
    static void UnloadFont(char *fontname);

private:
    enum { MAX_FONTS = 8, FONT_NAME_LENGTH = 16 };

    /** The loaded fonts and their names. */
    static Font *FontTab[MAX_FONTS];
    static char FontName[MAX_FONTS][FONT_NAME_LENGTH];
    /** Nothing uses this one. */
    static Sint32 dumb;
};

/** Metrics and image storage for one font glyph. */
struct FontCharacter
{
    SlicedImage2 *Image;
    Uint8 W;
    Uint8 H;
    Uint8 Baseline;
};

/** Sizes of text for Font::Scale; the normal one is that of the glyphs in the file. */
enum {
    HalfTextScale = 2048,
    SmallTextScale = 3072,
    NormalTextScale = 4096,
    /** The highlighted item of a menu. */
    LargeTextScale = 4900
};

/** Color of the titles of the menus, a dark red. */
enum { TitleRed = 145, TitleGreen = 18, TitleBlue = 15 };

/** Gold of the chosen item of a menu, and gray of the others and of ordinary text. */
enum { GoldRed = 182, GoldGreen = 132, GoldBlue = 36, GrayLevel = 122 };

/** Darker gold and gray of the items that cannot be used. */
enum { DimGoldRed = 96, DimGoldGreen = 64, DimGoldBlue = 16, DimGrayLevel = 64 };

/** Stateful renderer for one loaded bitmap font. */
struct Font : CClass
{
    /** Which part of the text lies at the position: left, center or right. */
    Sint32 JustX;
    /** Likewise top, center, bottom or baseline. */
    Sint32 JustY;
    Sint32 SpaceX;
    Sint32 SpaceY;
    Sint32 R;
    Sint32 G;
    Sint32 B;
    /** Nothing reads this one. */
    bool Aliased;
    /** Draw a dark copy of every glyph beside it. */
    bool Shadow;
    Sint32 ShadowDx;
    Sint32 ShadowDy;
    /** Not 0: every character takes the same width, with its glyph at the right of it. */
    Sint32 FixedWidth;
    Sint32 Scale;
    FontCharacter *CharTab;
    Sint32 NumChars;
    Sint32 Clut;
    TextEffect *CurrentTextEffect;
    /** What the glyphs are: text, digits, or text with its own lowercase. */
    enum { CHARMAP_ALPHANUMERIC, CHARMAP_NUMERIC, CHARMAP_LOWERCASE };
    Sint32 CharMap;
    /** Color to go back to after an escape character. */
    Uint8 OldR;
    Uint8 OldG;
    Uint8 OldB;
    /** The glyph of every character code, or NoGlyph. */
    enum { CharCodeCount = 256 };
    Uint8 CharIndex[CharCodeCount];

    /** Entry of CharIndex for a space or an escape character. */
    enum { NoGlyph = 255 };
    /** Clut of a font that has no palette of its own. */
    enum { NoClut = -1 };

    /** Construct a font without glyphs, to be assigned from a loaded one. */
    Font();
    /** Build a font from the contents of a font file. */
    Font(Uint8 *buf);
    /** Destroy a font; unload() releases its glyphs. */
    virtual ~Font();

    /** Draw a string with the font's justification, color, scale and effect. */
    virtual void draw(Sint32 x, Sint32 y, const char *str, Sint32 drawFirst);
    /** Return the width of a string in pixels. */
    Sint32 width(char *str);
    /** Return the height of a string in pixels. */
    Sint32 height(char *str);
    /** Return how far a string reaches above its baseline. */
    Sint32 heightAboveBaseline(char *str);
    /** Return how far a string reaches below its baseline. */
    Sint32 heightBelowBaseline(char *str);
    /** Return the glyph of a character, or NoGlyph for a space or an escape character. */
    Uint8 getCharIndex(char asc);
    /** Return what an escape character does, or 0 for any other character. */
    Sint32 isEscapeChar(char asc);
    /** Change the color as an escape character asks. */
    void handleEscapeChar(char asc);
    /** Return the width in pixels that a character takes when all are equally wide. */
    Sint32 fixedCharWidth(char asc);
    /** Set the color of the text. */
    void setRGB(Sint32 r, Sint32 g, Sint32 b);
    /** Set the effect applied to every glyph, or 0 for none. */
    void SetTextEffect(TextEffect *pEffect);
    /** Choose which glyphs the characters stand for. */
    void SetCharMap(Sint32 map);
    /** Cut a string that is too wide and end it with three dots. */
    void getTruncatedString(char *str, Sint32 maxWidth);
    /** Release the glyphs and the palette. */
    void unload();
};

#endif // FONTTOOLS_INC_H
