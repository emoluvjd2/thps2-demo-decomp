// A screen for setting the light of a model by hand. Nothing opens it.
#ifndef LIGHTEDITOR_INC_H
#define LIGHTEDITOR_INC_H

#include "TYPES.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "SLIGHT.h"

/**
 * Lines of the light editor: the parts of each color, and two directions. The names are
 * a best guess, after the texts of the menu.
 */
enum ELightValue {
    AMBIENT_RED,
    AMBIENT_GREEN,
    AMBIENT_BLUE,
    TOP_RED,
    TOP_GREEN,
    TOP_BLUE,
    MIDDLE_RED,
    MIDDLE_GREEN,
    MIDDLE_BLUE,
    BOTTOM_RED,
    BOTTOM_GREEN,
    BOTTOM_BLUE,
    LIGHT_ANGLE,
    LIGHT_ANGLE2,
    NUM_LIGHT_VALUES
};

/**
 * A menu that changes the colors and the direction of a light while it shines on
 * something. The names of the class and its members are a best guess.
 */
struct LightEditor : ScreenElementList
{
    LightEditor(SLight *pLight);
    ~LightEditor();
    void draw(Sint32 x, Sint32 y);

    /** Most lines of the menu. */
    enum { MaxMenuItems = 96 };

    VerticalMenu2 *mpMenu;
    ColumnTextMenuItem *mpItem[MaxMenuItems];
    TextMenuProperties *mpProps;
    /** The light that is changed. */
    SLight *mpLight;
};

#endif // LIGHTEDITOR_INC_H
