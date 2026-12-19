// MENU.cpp -- Menu items (text, title, select), vertical and scrolling menus,
// and pad-press reading for menus
// Object: MENU.CPP, text 0x80087A98-0x80089824

#include "MENU.h"
#include "globals.h"

#include "IMAGE.h"

#include "SFX.h"
#include "PAD.h"

#include <STDIO.H>
#include <STRINGS.H>

// Functions

/**
 * Consume the first triggered direction on pad 0, checking left, right, up and
 * down in that order, and clear its triggered flag.
 *
 * Address:   0x80087A98
 * Menu_GetPress(void)
 *
 * @return Press code: 0 left, 1 right, 2 up, 3 down, or -1 when none triggered.
 */
int Menu_GetPress(void) {
    SControl *pad = &Pad[0];
    int press = -1;
    if (pad->Left.Triggered != 0) {
        pad->Left.Triggered = 0;
        press = 0;
        goto done;
    }
    if (pad->Right.Triggered != 0) {
        pad->Right.Triggered = 0;
        press = 1;
        goto done;
    }
    if (pad->Up.Triggered != 0) {
        pad->Up.Triggered = 0;
        press = 2;
        goto done;
    }
    if (pad->Down.Triggered != 0) {
        pad->Down.Triggered = 0;
        press = 3;
    }
done:
    return press;
}

/**
 * Construct a menu item with the given identifier.
 *
 * Address:   0x80087B14
 * MenuItem::MenuItem(int)
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 */
MenuItem::MenuItem(int id) {
    this->ID = id;
}

/**
 * Destroy a menu item.
 *
 * Address:   0x80087B2C
 * MenuItem::~MenuItem()
 */
MenuItem::~MenuItem() {
}

/**
 * Set whether the item is highlighted.
 *
 * Address:   0x80087B5C
 * MenuItem::setHighlightState(bool)
 *
 * @param highlight_state  True to highlight the item, false to clear it.
 */
void MenuItem::setHighlightState(bool highlight_state) {
    this->Highlighted = highlight_state;
}

/**
 * Set the item's interaction state.
 *
 * Address:   0x80087B64
 * MenuItem::setItemState(int)
 *
 * @param state  Value for InternalState; a SelectMenuItem keeps the index of
 *               its chosen option there.
 */
void MenuItem::setItemState(int state) {
    this->InternalState = state;
}

/**
 * Default press handler: prints the item's highlight state.
 *
 * Address:   0x80087B6C
 * MenuItem::processPress(int)
 *
 * @param press  Press code from Menu_GetPress; not used.
 */
void MenuItem::processPress(int press) {
    printf("Highlighted is %d\n", this->Highlighted);
}

/**
 * Default per-frame update; does nothing.
 *
 * Address:   0x80087B94
 * MenuItem::update(void)
 */
void MenuItem::update() {
}

/**
 * Construct a menu item that can be added to a menu, with the given identifier.
 *
 * Address:   0x80087B9C
 * VMenuItem::VMenuItem(int)
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 */
VMenuItem::VMenuItem(int id) : MenuItem(id) {
}

/**
 * Return the identifier recorded for the highlighted item.
 *
 * Address:   0x80087BD0
 * MenuWrapper::GetHighlightedId(void)
 *
 * @return Identifier cached for the highlighted menu item.
 */
int MenuWrapper::GetHighlightedId() {
    return this->HighlightedId;
}

/**
 * Construct text-menu styling with default scales and selected, normal and
 * gray colours.
 *
 * Address:   0x80087BDC
 * TextMenuProperties::TextMenuProperties(void)
 */
TextMenuProperties::TextMenuProperties() {
    this->BigScale = 4900;
    this->NormalScale = 0x1000;
    this->SelectedR = 182;
    this->SelectedG = 132;
    this->SelectedB = 36;
    this->NormalR = 122;
    this->NormalG = 122;
    this->NormalB = 122;
    this->GrayR = 64;
    this->GrayG = 64;
    this->GrayB = 64;
}

/**
 * Construct a selectable text item, copying its label and measuring it at the
 * properties' big scale.
 *
 * Address:   0x80087C58
 * TextMenuItem::TextMenuItem(int, const char *, TextMenuProperties &)
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 * @param text  Label displayed by the item.
 * @param properties  Shared font and styling properties.
 */
TextMenuItem::TextMenuItem(
    int id, const char *text, TextMenuProperties &properties)
    : VMenuItem(id) {
    strcpy(Text, text);
    ID = id;
    TheProperties = &properties;
    Selectable = 1;
    Choosable = 1;
    properties.TheFont.Scale = properties.BigScale;
    int w = TheProperties->TheFont.width(Text);
    W = w;
    int h = TheProperties->TheFont.height(Text);
    H = h;
}

/**
 * Destroy a text menu item through its MenuItem base.
 *
 * Address:   0x80087D10
 * TextMenuItem::~TextMenuItem()
 */
TextMenuItem::~TextMenuItem() {
}

/**
 * Set the item's top-left position.
 *
 * Address:   0x80087D64
 * TextMenuItem::setXY(int, int)
 *
 * @param x  Screen X of the item's left edge.
 * @param y  Screen Y of the item's top edge.
 */
void TextMenuItem::setXY(int x, int y) {
    this->X = x;
    this->Y = y;
}

/**
 * Draws a text menu item with the current selection and disabled-state styling.
 *
 * Address:   0x80087D70
 * TextMenuItem::draw(void)
 */
void TextMenuItem::draw() {
    TextMenuProperties *props = TheProperties;
    props->TheFont.JustX = JustX;
    TextMenuProperties *props2 = TheProperties;
    props2->TheFont.JustY = 1;
    TextMenuProperties *font = TheProperties;
    font->TheFont.Scale = font->NormalScale;
    if (Selectable == 0) {
        TextMenuProperties *p = TheProperties;
        p->TheFont.R = p->GrayR;
        TextMenuProperties *p2 = TheProperties;
        p2->TheFont.G = p2->GrayG;
        TextMenuProperties *p3 = TheProperties;
        p3->TheFont.B = p3->GrayB;
    } else if (Highlighted == 0) {
        TextMenuProperties *p = TheProperties;
        p->TheFont.R = p->NormalR;
        TextMenuProperties *p2 = TheProperties;
        p2->TheFont.G = p2->NormalG;
        TextMenuProperties *p3 = TheProperties;
        p3->TheFont.B = p3->NormalB;
    } else {
        TextMenuProperties *p = TheProperties;
        p->TheFont.Scale = p->BigScale;
        TextMenuProperties *p2 = TheProperties;
        p2->TheFont.R = p2->SelectedR;
        TextMenuProperties *p3 = TheProperties;
        p3->TheFont.G = p3->SelectedG;
        TextMenuProperties *p4 = TheProperties;
        p4->TheFont.B = p4->SelectedB;
    }
    if (TheProperties->TheFont.JustX == 1) {
        TheProperties->TheFont.draw(X + (W >> 1), Y + (H >> 1), Text, 0);
    } else {
        TheProperties->TheFont.draw(X, Y + (H >> 1), Text, 0);
    }
}

/**
 * Construct a non-selectable title item one and a half times as tall as a
 * text item.
 *
 * Address:   0x80087F0C
 * TitleMenuItem::TitleMenuItem(int, const char *, TextMenuProperties &)
 *
 * @param id  Identifier stored in ID; TextMenuWrapper passes -1 for titles.
 * @param text  Label displayed by the title.
 * @param properties  Shared font and styling properties.
 */
TitleMenuItem::TitleMenuItem(
    int id, const char *text, TextMenuProperties &properties)
    : TextMenuItem(id, text, properties) {
    Selectable = 0;
    int h = H;
    h = h + (h >> 1);
    H = h;
}

/**
 * Draws a title menu item with the selected title color and scale.
 *
 * Address:   0x80087F54
 * TitleMenuItem::draw(void)
 */
void TitleMenuItem::draw() {
    TextMenuProperties *props = TheProperties;
    props->TheFont.JustX = JustX;
    TextMenuProperties *props2 = TheProperties;
    props2->TheFont.JustY = 1;
    TextMenuProperties *fnt = TheProperties;
    fnt->TheFont.Scale = fnt->NormalScale;
    TextMenuProperties *p2 = TheProperties;
    p2->TheFont.R = p2->SelectedR;
    TextMenuProperties *p3 = TheProperties;
    p3->TheFont.G = p3->SelectedG;
    TextMenuProperties *p4 = TheProperties;
    p4->TheFont.B = p4->SelectedB;
    if (TheProperties->TheFont.JustX == 1) {
        TheProperties->TheFont.draw(X + (W >> 1), Y + (H >> 1), Text, 0);
    } else {
        TheProperties->TheFont.draw(X, Y + (H >> 1), Text, 0);
    }
}

/**
 * Destroy a select menu item through its MenuItem base.
 *
 * Address:   0x80088044
 * SelectMenuItem::~SelectMenuItem()
 */
SelectMenuItem::~SelectMenuItem() {
}

/**
 * Set the item's top-left position.
 *
 * Address:   0x80088098
 * SelectMenuItem::setXY(int, int)
 *
 * @param x  Screen X of the item's left edge.
 * @param y  Screen Y of the item's top edge.
 */
void SelectMenuItem::setXY(int x, int y) {
    X = x;
    Y = y;
}

/**
 * Draw the item's option strings left to right on one line.
 *
 * The first option and the option at InternalState use the selected colour when
 * the item is highlighted and the normal colour otherwise; every other option is
 * drawn gray. The font uses the big scale while highlighted. When the item is
 * centered (JustX == 1) and AmHighlighted is clear, the start X centers the
 * item width scaled by NormalScale / BigScale.
 *
 * Address:   0x800880A4
 * SelectMenuItem::draw(void)
 */
void SelectMenuItem::draw(void) {
    TextMenuProperties *props = TheProperties;
    props->TheFont.JustX = 0;
    TextMenuProperties *props2 = TheProperties;
    props2->TheFont.JustY = 1;
    if (Highlighted != 0) {
        TextMenuProperties *p = TheProperties;
        p->TheFont.Scale = p->BigScale;
    } else {
        TextMenuProperties *p = TheProperties;
        p->TheFont.Scale = p->NormalScale;
    }
    int x;
    if (JustX == 1 && AmHighlighted == 0) {
        int scale = (int)TheProperties;
        int w = W;
        int scaled = w * ((TextMenuProperties *)scale)->NormalScale;
        scale = ((TextMenuProperties *)scale)->BigScale;
        scaled = scaled / scale;
        x = X + (w >> 1) - (scaled >> 1);
    } else {
        x = X;
    }
    int count = NumOptions;
    if (count > 0) {
        int i = 0;
        char *str = Option[0];
        do {
            TextMenuProperties *p = TheProperties;
            if (i == 0 || i == InternalState) {
                if (Highlighted != 0) {
                    p->TheFont.R = p->SelectedR;
                    TextMenuProperties *p2 = TheProperties;
                    p2->TheFont.G = p2->SelectedG;
                    TextMenuProperties *p3 = TheProperties;
                    p3->TheFont.B = p3->SelectedB;
                } else {
                    p->TheFont.R = p->NormalR;
                    TextMenuProperties *p2 = TheProperties;
                    p2->TheFont.G = p2->NormalG;
                    TextMenuProperties *p3 = TheProperties;
                    p3->TheFont.B = p3->NormalB;
                }
            } else {
                p->TheFont.R = p->GrayR;
                TextMenuProperties *p2 = TheProperties;
                p2->TheFont.G = p2->GrayG;
                TextMenuProperties *p3 = TheProperties;
                p3->TheFont.B = p3->GrayB;
            }
            TextMenuProperties *fnt = TheProperties;
            int h = H;
            int y = Y;
            fnt->TheFont.draw(x, y + (h >> 1), str, 0);
            i++;
            TextMenuProperties *fnt2 = TheProperties;
            x += fnt2->TheFont.width(str);
            str += 32;
        } while (i < NumOptions);
    }
}

/**
 * Step the chosen option with a left or right press while the item is
 * highlighted.
 *
 * The choices are options 1 to NumOptions - 1 (option 0 is the item's label),
 * and the choice wraps at either end.
 *
 * Address:   0x800882C0
 * SelectMenuItem::processPress(int)
 *
 * @param press  Press code from Menu_GetPress: 0 (left) chooses the previous
 *               option and 1 (right) the next; other codes are ignored.
 */
void SelectMenuItem::processPress(int press) {
    if (Highlighted == 0) return;
    if (press != 0) goto up;
    {
        int state = InternalState - 1;
        InternalState = state;
        if (state > 0) return;
        int wrap = NumOptions - 1;
        InternalState = wrap;
        return;
    }
up:
    if (press != 1) return;
    {
        int state = InternalState;
        int max = NumOptions;
        state++;
        InternalState = state;
        if (state < max) return;
        InternalState = press;
    }
}

/**
 * Set the arrow sprites drawn beside the selected item.
 *
 * Right-justifies the left arrow and left-justifies the right arrow,
 * both vertically centered.
 *
 * Address:   0x80088330
 * BasicMenu::setArrows(SlicedImage2 *, SlicedImage2 *, int)
 *
 * @param left  Arrow drawn to the left of the selected item, or 0 for none.
 * @param right  Arrow drawn to the right of the selected item, or 0 for none.
 * @param spacing  Horizontal gap between each arrow and the item.
 */
void BasicMenu::setArrows(
    SlicedImage2 *left, SlicedImage2 *right, int spacing) {
    LeftArrow = left;
    RightArrow = right;
    ArrowSpace = spacing;
    if (left) {
        left->JustX = 2;
        SlicedImage2 *a = LeftArrow;
        a->JustY = 1;
    }
    {
        SlicedImage2 *d = RightArrow;
        if (d) {
            d->JustX = 0;
            SlicedImage2 *d2 = RightArrow;
            d2->JustY = 1;
        }
    }
}

/**
 * Return the identifier of the currently highlighted menu item.
 *
 * Address:   0x80088380
 * BasicMenu::getHighlighted(void)
 *
 * @return Identifier of the highlighted item, or -1 when none is highlighted.
 */
int BasicMenu::getHighlighted(void) {
    int i = 0;
    VMenuItem **ptr = Item;

    do {
        VMenuItem *item = *ptr;
        if (item != 0) {
            if (item->Highlighted != 0) {
                return item->ID;
            }
        }
        i++;
        ptr++;
    } while (i < 16);
    return -1;
}

/**
 * Clear the current highlight, select the first item whose identifier matches,
 * and highlight it.
 *
 * Address:   0x800883CC
 * BasicMenu::setHighlighted(int)
 *
 * @param id Item identifier to select.
 */
void BasicMenu::setHighlighted(int id) {
    Item[Selected]->setHighlightState(0);
    Selected = 0;
    while (1) {
        int selected = Selected;
        VMenuItem *current = Item[selected];
        if (current != 0 && current->ID == id) break;
        int next = selected + 1;
        Selected = next;
        if (next >= 16) break;
    }
    Item[Selected]->setHighlightState(1);
}

/**
 * Construct an empty vertical menu occupying the given rectangle.
 *
 * Address:   0x800884A8
 * VerticalMenu2::VerticalMenu2(int, int, int, int, int, int, int)
 *
 * @param x        Screen X of the menu rectangle's left edge.
 * @param y        Screen Y of the menu rectangle's top edge.
 * @param w        Width of the menu rectangle.
 * @param h        Height of the menu rectangle.
 * @param just_x   Item alignment: 1 centres each item in the rectangle; other
 *                 values place items at the left edge, past the arrow.
 * @param just_y   1 centres the items vertically in the rectangle; other
 *                 values start them at the top.
 * @param spacing  Vertical gap between items.
 */
VerticalMenu2::VerticalMenu2(
    int x, int y, int w, int h, int just_x, int just_y, int spacing) {
    int i = 0;
    VMenuItem **ptr = Item;
    do {
        *ptr = 0;
        i++;
        ptr++;
    } while (i < 16);
    H = h;
    JustX = just_x;
    HighestSlot = 0;
    X = x;
    Y = y;
    W = w;
    RightArrow = 0;
    LeftArrow = 0;
    ArrowSpace = 0;
    Selected = 0;
    JustY = just_y;
    Spacing = spacing;
}

/**
 * Destroy a vertical menu.
 *
 * Address:   0x80088518
 * VerticalMenu2::~VerticalMenu2()
 */
VerticalMenu2::~VerticalMenu2() {
}

/**
 * Lay out the entries top to bottom (vertically centered when JustY is 1),
 * advance the selection by one slot if it is not selectable, and highlight the
 * selected entry.
 *
 * Address:   0x80088548
 * VerticalMenu2::activate(void)
 */
void VerticalMenu2::activate() {
    int total_h;
    int initialCount;
    VMenuItem **items;
    {
        int i = 0;
        total_h = 0;
        initialCount = HighestSlot;
        items = Item;
        if (initialCount > 0) {
            int spacing = Spacing;
            VMenuItem **ptr = items;
            do {
                VMenuItem *item = *ptr;
                ptr++;
                i++;
                int h = item->H;
                h += spacing;
                total_h += h;
            } while (i < initialCount);
        }
    }
    int y;
    if (JustY == 1) {
        int space = H - total_h;
        y = Y + (space >> 1);
    } else {
        y = Y;
    }
    int arrow_x = ArrowSpace;
    SlicedImage2 *upArrow = LeftArrow;
    if (upArrow != 0) {
        int h = upArrow->W;
        h = h << 1;
        arrow_x += h;
    }
    {
        int i = 0;
        if (initialCount > 0) {
            VMenuItem **ptr = items;
            do {
                (*ptr)->JustX = JustX;
                int alignment = JustX;
                if (alignment == 1) {
                    int halfW = W >> 1;
                    int centerX = X + halfW;
                    VMenuItem *item = *ptr;
                    int itemHalfW = item->W >> 1;
                    item->setXY(centerX - itemHalfW, y);
                } else {
                    VMenuItem *item = *ptr;
                    item->setXY(X + arrow_x, y);
                }
                int h = (*ptr)->H;
                ptr++;
                i++;
                int spacing = Spacing;
                h += spacing;
                y += h;
            } while (i < HighestSlot);
        }
    }
    {
        int i = 0;
        int count = HighestSlot;
        for (; i < count; i++) {
            if (Item[Selected]->Selectable == 0) {
                Selected++;
                if (Selected == count) {
                    Selected = 0;
                }
                break;
            }
            count = HighestSlot;
        }
    }
    Item[Selected]->setHighlightState(1);
}

/**
 * Draw the optional arrows beside the selected item, then every populated item.
 *
 * Address:   0x80088758
 * VerticalMenu2::draw(void)
 */
void VerticalMenu2::draw() {
    SlicedImage2 *upArrow = LeftArrow;
    if (upArrow != 0) {
        VMenuItem *item = Item[Selected];
        int x = item->X - ArrowSpace;
        int y = item->Y + (item->H >> 1);
        upArrow->draw(x, y + (Spacing >> 1), 0);
    }
    VMenuItem **items = Item;
    SlicedImage2 *downArrow = RightArrow;
    if (downArrow != 0) {
        int itemOffset = Selected * sizeof(*items);
        char *itemAddress = (char *)items;
        itemAddress += itemOffset;
        VMenuItem **itemSlot = (VMenuItem **)itemAddress;
        VMenuItem *item = *itemSlot;
        int x = item->X + item->W + ArrowSpace;
        int y = item->Y + (item->H >> 1);
        downArrow->draw(x, y + (Spacing >> 1), 0);
    }
    int i = 15;
    VMenuItem **ptr = &Item[15];
    do {
        VMenuItem *item = *ptr;
        if (item != 0) {
            item->draw();
        }
        i--;
        ptr--;
    } while (i >= 0);
}

/**
 * Update each populated item in this vertical menu.
 *
 * Address:   0x80088878
 * VerticalMenu2::update(void)
 */
void VerticalMenu2::update(void) {
    int count = HighestSlot;
    if (count > 0) {
        int i = 0;
        VMenuItem **ptr = Item;
        do {
            VMenuItem *item = *ptr;
            item->update();
            ptr++;
            count = HighestSlot;
            i++;
        } while (i < count);
    }
}

/**
 * Pass a press to the selected item and move the highlight through selectable
 * entries, wrapping at either end of the menu.
 *
 * Address:   0x800888F0
 * VerticalMenu2::processPress(int)
 *
 * @param press  Press code from Menu_GetPress: left and right (0, 1) are passed
 *               to the selected item, up and down (2, 3) move the highlight.
 */
void VerticalMenu2::processPress(int press) {
    Item[Selected]->setHighlightState(0);

    if ((unsigned int)press < 2) {
        Item[Selected]->processPress(press);
    }

    if (press == 2) {
        do {
            Selected--;
            if (Selected < 0) {
                Selected = HighestSlot - 1;
            }
        } while (Item[Selected]->Selectable == 0);
    }

    if (press == 3) {
        do {
            Selected++;
            if (Selected >= HighestSlot) {
                Selected = 0;
            }
        } while (Item[Selected]->Selectable == 0);
    }

    Item[Selected]->setHighlightState(1);
}

/**
 * Append an item to the next free slot.
 *
 * Address:   0x80088A60
 * VerticalMenu2::addItem(VMenuItem *)
 *
 * @param item  Menu item to append.
 */
void VerticalMenu2::addItem(VMenuItem *item) {
    int count = this->HighestSlot;
    this->Item[count] = item;
    this->HighestSlot = this->HighestSlot + 1;
}

/**
 * Construct an empty scrolling menu whose visible window starts at the top.
 *
 * Address:   0x80088A88
 * ScrollingMenu2::ScrollingMenu2(int, int, int, int, int, int)
 *
 * @param x             Screen X of the visible rectangle's left edge.
 * @param y             Screen Y of the visible rectangle's top edge.
 * @param w             Width of the visible rectangle.
 * @param h             Height of the visible rectangle.
 * @param just_x        Item alignment: 1 centres each item in the rectangle;
 *                      other values place items at the left edge, past the
 *                      arrow.
 * @param slide_amount  Distance the view scrolls per update.
 */
ScrollingMenu2::ScrollingMenu2(
    int x, int y, int w, int h, int just_x, int slide_amount) {
    int i = 0;
    VMenuItem **ptr = Item;
    do {
        *ptr = 0;
        i++;
        ptr++;
    } while (i < 16);
    HighestSlot = 0;
    X = x;
    Y = y;
    W = w;
    H = h;
    RightArrow = 0;
    LeftArrow = 0;
    ArrowSpace = 0;
    Top = 0;
    Bottom = h;
    Selected = 0;
    JustX = just_x;
    ArrowSlide = slide_amount;
}

/**
 * Destroy a scrolling menu.
 *
 * Address:   0x80088AF8
 * ScrollingMenu2::~ScrollingMenu2()
 */
ScrollingMenu2::~ScrollingMenu2() {
}

/**
 * Lay out the entries top to bottom starting from the scroll position, advance
 * the selection by one slot if it is not selectable, and highlight the
 * selected entry.
 *
 * Address:   0x80088B28
 * ScrollingMenu2::activate(void)
 */
void ScrollingMenu2::activate() {
    int arrow_x = ArrowSpace;
    SlicedImage2 *upArrow = LeftArrow;
    if (upArrow != 0) {
        int h = upArrow->W;
        h = h << 1;
        arrow_x += h;
    }
    int j = 0;
    VMenuItem **items = Item;
    int y = Y - Top;
    if (HighestSlot > 0) {
        VMenuItem **ptr = items;
        do {
            (*ptr)->JustX = JustX;
            int alignment = JustX;
            if (alignment == 1) {
                int halfW = W >> 1;
                int centerX = X + halfW;
                VMenuItem *item = *ptr;
                int itemHalfW = item->W >> 1;
                item->setXY(centerX - itemHalfW, y);
            } else {
                VMenuItem *item = *ptr;
                item->setXY(X + arrow_x, y);
            }
            int h = (*ptr)->H;
            ptr++;
            j++;
            y += h;
        } while (j < HighestSlot);
    }
    int count = HighestSlot;
    for (int i = 0; i < count; i++) {
        if (Item[Selected]->Selectable == 0) {
            Selected++;
            if (Selected == count) {
                Selected = 0;
            }
            break;
        }
        count = HighestSlot;
    }

    Item[Selected]->setHighlightState(1);
}

/**
 * Draw the arrows beside the selected item, vertically clamped to the menu
 * rectangle, then set a full-screen clipping box, draw every populated item,
 * and set the clipping box to the menu rectangle.
 *
 * Address:   0x80088CD8
 * ScrollingMenu2::draw(void)
 */
void ScrollingMenu2::draw(void) {
    int y = Item[Selected]->Y + (Item[Selected]->H >> 1);
    if (y < Y) {
        y = Y;
    } else if (y >= Y + H) {
        y = Y + H - 1;
    }
    if (LeftArrow != 0) {
        LeftArrow->draw(Item[Selected]->X - ArrowSpace, y, 0);
    }
    if (RightArrow != 0) {
        RightArrow->draw(Item[Selected]->X + Item[Selected]->W + ArrowSpace, y, 0);
    }
    SetClippingBox2(0, 0, 512, 256);
    for (int i = 15; i >= 0; i--) {
        if (Item[i] != 0) {
            Item[i]->draw();
        }
    }
    SetClippingBox2(X, Y, W, H);
}

/**
 * Scroll the view by ArrowSlide toward the selected item without passing it,
 * re-run activate to reposition the items, and update every item.
 *
 * Address:   0x80088E60
 * ScrollingMenu2::update(void)
 */
void ScrollingMenu2::update() {
    if (RY[Selected] < Top) {
        Top -= ArrowSlide;
        Bottom -= ArrowSlide;
        if (Top < RY[Selected]) {
            Top = RY[Selected];
            Bottom = Top + H;
        }
    } else if (Bottom < RY[Selected] + Item[Selected]->H) {
        Top += ArrowSlide;
        Bottom += ArrowSlide;
        if (RY[Selected] + Item[Selected]->H < Bottom) {
            Bottom = RY[Selected] + Item[Selected]->H;
            Top = Bottom - H;
        }
    }
    activate();
    for (int i = 0; i < HighestSlot; i++) {
        Item[i]->update();
    }
}

/**
 * Pass a press to the selected item and move to the next selectable entry
 * without wrapping beyond the ends of a scrolling menu.
 *
 * Address:   0x80088FC4
 * ScrollingMenu2::processPress(int)
 *
 * @param press  Press code from Menu_GetPress: left and right (0, 1) are passed
 *               to the selected item, up and down (2, 3) move the highlight.
 */
void ScrollingMenu2::processPress(int press) {
    Item[Selected]->setHighlightState(0);
    if ((unsigned int)press < 2) {
        Item[Selected]->processPress(press);
    }
    if (press == 2) {
        int target;
        for (target = Selected - 1; target >= 0; target--) {
            if (Item[target]->Selectable) break;
        }
        if (target >= 0) {
            Selected = target;
        }
    }
    if (press == 3) {
        int target;
        for (target = Selected + 1; target < HighestSlot; target++) {
            if (Item[target]->Selectable) break;
        }
        if (target < HighestSlot) {
            Selected = target;
        }
    }
    Item[Selected]->setHighlightState(1);
}

/**
 * Append an item and record its scroll offset: the total height of the items
 * before it.
 *
 * Address:   0x80089140
 * ScrollingMenu2::addItem(VMenuItem *)
 *
 * @param item  Menu item to append.
 */
void ScrollingMenu2::addItem(VMenuItem *item) {
    Item[HighestSlot] = item;
    if (HighestSlot == 0) {
        RY[0] = 0;
    } else {
        RY[HighestSlot] =
            RY[HighestSlot - 1] + Item[HighestSlot - 1]->H;
    }
    HighestSlot++;
}

/**
 * Builds a text-menu wrapper, its menu container, and all supplied entries,
 * then activates the menu.
 *
 * The vertical layout fills the screen; the scrolling layout shows a band
 * 0x50 pixels high starting 0x50 pixels down. The ingame1.fnt font is drawn at
 * larger scales than other fonts.
 *
 * Address:   0x800891B0
 * TextMenuWrapper::TextMenuWrapper(const char **, int *, int, char *, bool)
 *
 * @param string_list         Text for each menu entry.
 * @param id_list             Identifier for each entry; -1 makes the entry a
 *                            title.
 * @param num_items           Number of entries to create.
 * @param font_name           Name of a registered font; the menu draws with a
 *                            copy of it.
 * @param use_scrolling_menu  Selects the scrolling rather than vertical layout.
 */
TextMenuWrapper::TextMenuWrapper(
    char *const *string_list, int *id_list, int num_items,
    char *font_name, bool use_scrolling_menu)
{
    TextMenuProperties *properties = &Props;

    if (use_scrolling_menu)
        Menu = new ScrollingMenu2(0, 80, 512, 80, 1, 4);
    else
        Menu = new VerticalMenu2(0, 0, 512, 256, 1, 1, 4);

    Props.TheFont = *FontManager::GetFont(font_name);

    if (strcmp(font_name, "ingame1.fnt") == 0)
    {
        Props.BigScale = 4900;
        Props.NormalScale = 0x1000;
    }
    else
    {
        Props.BigScale = 3675;
        Props.NormalScale = 0xc00;
    }

    {
        int i = 0;

        Props.TheFont.ShadowDx = 2;
        Props.TheFont.ShadowDy = 2;
        NumItems = num_items;
        if (num_items > 0)
        {
            int titleId = -1;
            VMenuItem **itemsPtr = ItemList;
            char *const *strPtr = string_list;
            int *idsPtr = id_list;

            do
            {
                if (*idsPtr == titleId)
                    *itemsPtr = new TitleMenuItem(*idsPtr, *strPtr, *properties);
                else
                    *itemsPtr = new TextMenuItem(*idsPtr, *strPtr, *properties);

                Menu->addItem(*itemsPtr);
                itemsPtr++;
                strPtr++;
                idsPtr++;
                i++;
            } while (i < NumItems);
        }
    }

    Menu->activate();
}

/**
 * Destroy every item and the menu container, then the embedded font.
 *
 * Address:   0x80089420
 * TextMenuWrapper::~TextMenuWrapper()
 */
TextMenuWrapper::~TextMenuWrapper() {
    for (int i = 0; i < NumItems; i++) {
        delete ItemList[i];
    }
    delete Menu;
}

/**
 * Read a directional press, play the move sound for up or down, pass the press
 * to the menu, and update the menu.
 *
 * Address:   0x80089504
 * TextMenuWrapper::HandleInput(void)
 */
void TextMenuWrapper::HandleInput(void) {
    int press = Menu_GetPress();
    if ((unsigned int)(press - 2) < 2) {
        SFX_PlayX(144, 0x2000, 0);
    }
    Menu->processPress(press);
    Menu->update();
}

/**
 * Test whether this wrapped menu accepted or cancelled input.
 *
 * Start or X accepts, recording the highlighted item's identifier (or -1 when
 * none is highlighted) and clearing both buttons' triggers; Triangle cancels,
 * recording -1 and clearing its trigger. Each plays its own sound.
 *
 * Address:   0x80089590
 * TextMenuWrapper::TestComplete(void)
 *
 * @return True when the menu accepts or cancels input, otherwise false.
 */
bool TextMenuWrapper::TestComplete(void) {
    int i;
    if (Pad[0].Start.Triggered || Pad[0].X.Triggered) {
        Pad[0].Start.Triggered = 0;
        Pad[0].X.Triggered = 0;
        HighlightedId = -1;
        for (i = 0; i < NumItems; i++) {
            if (ItemList[i]->Highlighted) {
                HighlightedId = ItemList[i]->ID;
                break;
            }
        }
        SFX_PlayX(145, 0x2000, 0);
        return true;
    }
    if (Pad[0].Triangle.Triggered) {
        Pad[0].Triangle.Triggered = 0;
        HighlightedId = -1;
        SFX_PlayX(147, 0x2000, 0);
        return true;
    }
    return false;
}
