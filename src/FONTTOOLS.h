// Interface for FONTTOOLS.cpp.
#ifndef FONTTOOLS_INC_H
#define FONTTOOLS_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "IMAGE.h"

struct Font;
struct TextEffect;

/** Registry for the eight resident fonts. */
struct FontManager {
    static Font *LoadFont(char *filename);
    static Font *LoadFont(Uint8 *pData, char *fontname);
    static Font *GetFont(char *fontname);
    static void UnloadFont(char *fontname);

private:
    static Font *FontTab[8];
    static char FontName[8][16];
    static Sint32 dumb;
};

/** Metrics and image storage for one font glyph. */
struct FontCharacter {
    SlicedImage2 *Image;
    Sint32 W;
    Sint32 H;
    Sint32 Baseline;
};

/** Stateful renderer for one loaded bitmap font. */
struct Font : CClass {
    Sint32 JustX;
    Sint32 JustY;
    Sint32 SpaceX;
    Sint32 SpaceY;
    Sint32 R;
    Sint32 G;
    Sint32 B;
    bool Aliased;
    bool Shadow;
    Sint32 ShadowDx;
    Sint32 ShadowDy;
    Sint32 CharMap;
    Sint32 FixedWidth;
    Sint32 Scale;
    FontCharacter *CharTab;
    Sint32 NumChars;
    Sint32 Clut;
    TextEffect *CurrentTextEffect;
    Uint8 OldR;
    Uint8 OldG;
    Uint8 OldB;

    Font();
    Font(Uint8 *buf);
    virtual ~Font();

    virtual void draw(Sint32 x, Sint32 y, char *str, Sint32 drawFirst);
    Sint32 width(char *str);
    Sint32 height(char *str);
    Sint32 heightAboveBaseline(char *str);
    Sint32 heightBelowBaseline(char *str);
    Sint32 getCharIndex(char asc);
    Sint32 isEscapeChar(char asc);
    void handleEscapeChar(char asc);
    Sint32 fixedWidth(char *pString);
    Sint32 fixedCharWidth(char asc);
    void setRGB(Sint32 r, Sint32 g, Sint32 b);
    void SetTextEffect(TextEffect *pEffect);
    void unload();
};

#endif // FONTTOOLS_INC_H
