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
    static Font *LoadFont(u8 *pData, char *fontname);
    static Font *GetFont(char *fontname);
    static void UnloadFont(char *fontname);

private:
    static Font *FontTab[8];
    static char FontName[8][16];
    static s32 dumb;
};

/** Metrics and image storage for one font glyph. */
struct FontCharacter {
    SlicedImage2 *Image;
    s32 W;
    s32 H;
    s32 Baseline;
};

/** Stateful renderer for one loaded bitmap font. */
struct Font : CClass {
    s32 JustX;
    s32 JustY;
    s32 SpaceX;
    s32 SpaceY;
    s32 R;
    s32 G;
    s32 B;
    bool Aliased;
    bool Shadow;
    s32 ShadowDx;
    s32 ShadowDy;
    s32 CharMap;
    s32 FixedWidth;
    s32 Scale;
    FontCharacter *CharTab;
    s32 NumChars;
    s32 Clut;
    TextEffect *CurrentTextEffect;
    u8 OldR;
    u8 OldG;
    u8 OldB;

    Font();
    Font(u8 *buf);
    virtual ~Font();

    virtual void draw(s32 x, s32 y, char *str, s32 drawFirst);
    s32 width(char *str);
    s32 height(char *str);
    s32 heightAboveBaseline(char *str);
    s32 heightBelowBaseline(char *str);
    s32 getCharIndex(char asc);
    s32 isEscapeChar(char asc);
    void handleEscapeChar(char asc);
    s32 fixedWidth(char *pString);
    s32 fixedCharWidth(char asc);
    void setRGB(s32 r, s32 g, s32 b);
    void SetTextEffect(TextEffect *pEffect);
    void unload();
};

#endif // FONTTOOLS_INC_H
