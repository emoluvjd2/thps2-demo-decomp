// The menu item that picks a color.
#ifndef COLORMENUITEM_INC_H
#define COLORMENUITEM_INC_H

#include "TYPES.h"
#include "MENU.h"

/** One color of a ColorMenuItem: hue in degrees, and saturation and value up to SATURATION_FULL. */
struct SSwatchColor
{
    Sint32 h;
    Sint32 s;
    Sint32 v;
};

/** Text item with a bar that shows one of several colors. */
class ColorMenuItem : public TextMenuItem
{
public:
    /** Build an item that offers a choice of colors. */
    ColorMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, SSwatchColor *colorTable, Sint32 numTableEntries, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Draw the text, the bar if the item can be chosen, and blinking arrows while it is highlighted. */
    void draw();
    /** Go to the previous or the next color with left and right. */
    void processPress(Sint32 press);
    /** Set the color that the first choice stands for, and the shading of all. */
    void setRepresentativeHSV(Sint32 hue, Sint32 saturation, Sint32 value);
    /** Work out the color of one choice. */
    void modify_representative_hsv(Sint32 color, Uint8 *r, Uint8 *g, Uint8 *b);
    /** Return the chosen color, or NoColorChange in each part for the base color. */
    void getColor(Sint32 *hue, Sint32 *saturation, Sint32 *value);
    /** Choose a color by its number. */
    void setVal(Sint32 choice);
    /** Return the number of the chosen color. */
    Sint32 getVal();

    /** Bars of an item. */
    enum { BarCount = 1 };

    /** Color of the bar. */
    Uint8 mR[BarCount];
    Uint8 mG[BarCount];
    Uint8 mB[BarCount];
    /** Number of the chosen color, and how many there are. */
    Sint32 mVal;
    Sint32 mMaxVal;
    SSwatchColor *mSwatches;
    /** What the first choice stands for. */
    Sint32 mRepresentativeH;
    Sint32 mRepresentativeS;
    Sint32 mRepresentativeV;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    /** Frames left of one blink of the arrows. */
    Sint32 mFlash;
};

#endif // COLORMENUITEM_INC_H
