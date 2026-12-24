// Shell drawing, captured sprites, and vertical menus.
#ifndef SHELLUTILS_INC_H
#define SHELLUTILS_INC_H

#include "TYPES.h"
#include "SPRITE.h"

/** Text metrics, position, and erase backing for one vertical-menu entry. */
struct VerticalMenuItem {
    Sprite *erase_sprite;
    char string[32];
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    s32 baseline;
    s32 grayed;
    s32 erase_sprite_x;
};

/** Animated vertical text menu with selection and erase sprites. */
struct VerticalMenu : CClass {
    s32 item_spacing;
    s32 font_scale;
    s32 font_scale_big;
    s32 num_items;
    s32 old_selected;
    s32 selected;
    VerticalMenuItem list[12];
    s32 tick;
    Sprite *mTri1;
    Sprite *mTri2;
    Sprite *mEraseTri1;
    Sprite *mEraseTri2;
    s32 mDontDeleteSprites;

    /** Build the item metrics and erase sprites used by a vertical shell menu. */
    VerticalMenu(s32 top, s32 bottom, s32 spacing, char **items, s32 num,
                 s32 *xlist, s32 *ylist, s32 selection);

    /** Release the menu's triangle and per-item erase sprites. */
    ~VerticalMenu();

    /** Draw the erase sprites covering the current menu state. */
    void erase();

    /** Draw menu entries and advance the selection animation. */
    virtual void draw();

    /** Replace an item's text and refresh its active selection state. */
    void setString(s32 i, char *string);

    /** Select an enabled item and restart the cursor animation. */
    void select(s32 num);

    /** Return the selected item index. */
    s32 getSelected();

    /** Move to the previous enabled item. */
    void up();

    /** Move to the next enabled item. */
    void down();
};

/** Draw a flat quad of colour (r, g, b) at (x, y), w wide and h high. */
void DrawColoredBox(s32 x, s32 y, s32 w, s32 h, u8 r,
                    u8 g, u8 b);

/** Clip the shell drawing that follows to the rectangle at (x, y), w by h. */
void SetClippingBox(s32 x, s32 y, s32 w, s32 h);

/** Rewind the shell ordering-table cursor to the back of the table. */
void ResetOT(void);

#endif // SHELLUTILS_INC_H
