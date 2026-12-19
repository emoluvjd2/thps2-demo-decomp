#ifndef VERTICALMENUITEM_INC_H
#define VERTICALMENUITEM_INC_H

struct Sprite;

/** Text metrics, position, and erase backing for one vertical-menu entry. */
struct VerticalMenuItem {
    struct Sprite *erase_sprite;
    char string[32];
    int x;
    int y;
    int w;
    int h;
    int baseline;
    int grayed;
    int erase_sprite_x;
};

#endif // VERTICALMENUITEM_INC_H
