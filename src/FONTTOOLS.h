// Interface for FONTTOOLS.cpp.
#ifndef FONTTOOLS_INC_H
#define FONTTOOLS_INC_H

#include "globals.h"

struct Font;
struct SlicedImage2;
struct TextEffect;

/** Registry for the eight resident fonts. */
struct FontManager {
    static Font *LoadFont(char *filename);
    static Font *LoadFont(unsigned char *pData, char *fontname);
    static Font *GetFont(char *fontname);
    static void UnloadFont(char *fontname);

private:
    static char FontName[8][16];
    static Font *FontTab[8];
    static int dumb;
};

/** Metrics and image storage for one font glyph. */
struct FontCharacter {
    SlicedImage2 *Image;
    int W;
    int H;
    int Baseline;
};

/** Stateful renderer for one loaded bitmap font. */
struct Font : CClass {
    int JustX;
    int JustY;
    int SpaceX;
    int SpaceY;
    int R;
    int G;
    int B;
    bool Aliased;
    bool Shadow;
    int ShadowDx;
    int ShadowDy;
    int CharMap;
    int FixedWidth;
    int Scale;
    FontCharacter *CharTab;
    int NumChars;
    int Clut;
    TextEffect *CurrentTextEffect;
    unsigned char OldR;
    unsigned char OldG;
    unsigned char OldB;

    Font();
    Font(unsigned char *buf);
    virtual ~Font();

    virtual void draw(int x, int y, char *str, int drawFirst);
    int width(char *str);
    int height(char *str);
    int heightAboveBaseline(char *str);
    int heightBelowBaseline(char *str);
    int getCharIndex(char asc);
    int isEscapeChar(char asc);
    void handleEscapeChar(char asc);
    int fixedWidth(char *pString);
    int fixedCharWidth(char asc);
    void setRGB(int r, int g, int b);
    void SetTextEffect(TextEffect *pEffect);
    void unload();
};

#endif // FONTTOOLS_INC_H
