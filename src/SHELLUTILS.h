// Shell drawing, captured sprites, and vertical menus.
#ifndef SHELLUTILS_INC_H
#define SHELLUTILS_INC_H

#include "TYPES.h"
#include "SPRITE.h"

/** Circular buffer of controller states used by shell input. */
struct PadBuffer : CClass {
    /** Class-wide flag for ignoring the second controller's input. */
    static Sint32 mIgnoreTwo;

    Sint32 entries;
    Sint32 down;
    Sint32 buffer[64];
    Sint32 first;
    Sint32 last;
    Sint32 current;
    Sint32 mWhich_pad;

    /** Start with an empty buffer for one controller, or for both. */
    PadBuffer(Sint32 which);
};

/** Text metrics, position, and erase backing for one vertical-menu entry. */
struct VerticalMenuItem {
    Sprite *erase_sprite;
    char string[32];
    Sint32 x;
    Sint32 y;
    Sint32 w;
    Sint32 h;
    Sint32 baseline;
    Sint32 grayed;
    Sint32 erase_sprite_x;
};

/** Animated vertical text menu with selection and erase sprites. */
struct VerticalMenu : CClass {
    Sint32 item_spacing;
    Sint32 font_scale;
    Sint32 font_scale_big;
    Sint32 num_items;
    Sint32 old_selected;
    Sint32 selected;
    VerticalMenuItem list[12];
    Sint32 tick;
    Sprite *mTri1;
    Sprite *mTri2;
    Sprite *mEraseTri1;
    Sprite *mEraseTri2;
    Sint32 mDontDeleteSprites;

    /** Build the item metrics and erase sprites used by a vertical shell menu. */
    VerticalMenu(Sint32 top, Sint32 bottom, Sint32 spacing, char **items, Sint32 num,
                 Sint32 *xlist, Sint32 *ylist, Sint32 selection);

    /** Release the menu's triangle and per-item erase sprites. */
    ~VerticalMenu();

    /** Draw the erase sprites covering the current menu state. */
    void erase();

    /** Draw menu entries and advance the selection animation. */
    virtual void draw();

    /** Replace an item's text and refresh its active selection state. */
    void setString(Sint32 i, char *string);

    /** Select an enabled item and restart the cursor animation. */
    void select(Sint32 num);

    /** Return the selected item index. */
    Sint32 getSelected();

    /** Move to the previous enabled item. */
    void up();

    /** Move to the next enabled item. */
    void down();
};

/** Draw a flat quad of color (r, g, b) at (x, y), w wide and h high. */
void DrawColoredBox(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 r,
                    Uint8 g, Uint8 b);

/** Clip the shell drawing that follows to the rectangle at (x, y), w by h. */
void SetClippingBox(Sint32 x, Sint32 y, Sint32 w, Sint32 h);

/** Rewind the shell ordering-table cursor to the back of the table. */
void ResetOT(void);

#endif // SHELLUTILS_INC_H
