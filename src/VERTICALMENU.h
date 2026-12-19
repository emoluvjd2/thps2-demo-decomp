#ifndef VERTICALMENU_INC_H
#define VERTICALMENU_INC_H

#include "CCLASS.h"
#include "VERTICALMENUITEM.h"

/** Animated vertical text menu with selection and erase sprites. */
struct VerticalMenu : CClass {
    int item_spacing;
    int font_scale;
    int font_scale_big;
    int num_items;
    int old_selected;
    int selected;
    VerticalMenuItem list[12];
    int tick;
    Sprite *mTri1;
    Sprite *mTri2;
    Sprite *mEraseTri1;
    Sprite *mEraseTri2;
    int mDontDeleteSprites;

    /** Build the item metrics and erase sprites used by a vertical shell menu. */
    VerticalMenu(int top, int bottom, int spacing, char **items, int num,
                 int *xlist, int *ylist, int selection);

    /** Release the menu's triangle and per-item erase sprites. */
    ~VerticalMenu();

    /** Draw the erase sprites covering the current menu state. */
    void erase();

    /** Draw menu entries and advance the selection animation. */
    virtual void draw();

    /** Replace an item's text and refresh its active selection state. */
    void setString(int i, char *string);

    /** Select an enabled item and restart the cursor animation. */
    void select(int num);

    /** Return the selected item index. */
    int getSelected();

    /** Move to the previous enabled item. */
    void up();

    /** Move to the next enabled item. */
    void down();
};

#endif // VERTICALMENU_INC_H
