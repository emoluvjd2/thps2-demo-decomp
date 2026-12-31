// Menu items that hold a choice.
#ifndef MENUITEMS_INC_H
#define MENUITEMS_INC_H

#include "TYPES.h"
#include "MENU.h"

/** Text item with a number that left and right change. */
class NumberMenuItem : public ColumnTextMenuItem
{
public:
    /** Make the item with its first value, its limits and the arrows beside it. */
    NumberMenuItem(Sint32 id, const char *text, Sint32 value, Sint32 minimum, Sint32 maximum, Sint32 x, TextMenuProperties &properties, TextMenuProperties *valueProperties,
                   Sprite2 *leftArrow, Sprite2 *rightArrow);
    /** Destroy the item. */
    ~NumberMenuItem();
    /** Change the number on left and right. */
    void processPress(Sint32 press);
    /** Return the number. */
    Sint32 getValue();
    /** Set the number. */
    void setValue(Sint32 value);

    Sint32 mVal;
    Sint32 mMinVal;
    Sint32 mMaxVal;
    /** Nothing uses these. */
    Sint32 mUnused[2];
};

/** Item with a label and several texts on one line, one of which is chosen. */
class SelectMenuItem : public VMenuItem
{
public:
    /** Make the item with copies of its label and texts, and the one chosen first. */
    SelectMenuItem(Sint32 id, TextMenuProperties &properties, const char **option, Sint32 num_options, Sint32 first);
    /** Destroy the item. */
    ~SelectMenuItem();
    /** Move the item. */
    void setXY(Sint32 x, Sint32 y);
    /** Draw the texts, the chosen one lit. */
    void draw();
    /** Choose the text before or after on left and right. */
    void processPress(Sint32 press);

    bool AmHighlighted;
    char Option[6][32];
    Sint32 NumOptions;
    Sint32 Spacing;
    TextMenuProperties *TheProperties;
    /** Nothing uses this one. */
    Sint32 SmallW;

    /** Choices in InternalState of an item whose texts are its label, "On" and "Off". */
    enum { ChoiceOn = 1, ChoiceOff = 2 };
};

#endif // MENUITEMS_INC_H
