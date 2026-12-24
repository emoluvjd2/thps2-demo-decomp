// MENU.cpp -- Menu items (text, title, select), vertical and scrolling menus,
// and pad-press reading for menus

#include "TYPES.h"
#include "MENU.h"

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
 * @return Press code: 0 left, 1 right, 2 up, 3 down, or -1 when none triggered.
 */
Sint32 Menu_GetPress(void) {
    SControl *pad = &Pad[0];
    Sint32 press = -1;
    if (pad->Left.Triggered != 0) {
        pad->Left.Triggered = 0;
        press = 0;
    } else if (pad->Right.Triggered != 0) {
        pad->Right.Triggered = 0;
        press = 1;
    } else if (pad->Up.Triggered != 0) {
        pad->Up.Triggered = 0;
        press = 2;
    } else if (pad->Down.Triggered != 0) {
        pad->Down.Triggered = 0;
        press = 3;
    }
    return press;
}

/**
 * Construct a menu item with the given identifier.
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 */
MenuItem::MenuItem(Sint32 id) {
    this->ID = id;
}

/**
 * Destroy a menu item.
 */
MenuItem::~MenuItem() {
}

/**
 * Set whether the item is highlighted.
 *
 * @param highlight_state  True to highlight the item, false to clear it.
 */
void MenuItem::setHighlightState(bool highlight_state) {
    this->Highlighted = highlight_state;
}

/**
 * Set the item's interaction state.
 *
 * @param state  Value for InternalState; a SelectMenuItem keeps the index of
 *               its chosen option there.
 */
void MenuItem::setItemState(Sint32 state) {
    this->InternalState = state;
}

/**
 * Default press handler: prints the item's highlight state.
 *
 * @param press  Press code from Menu_GetPress; not used.
 */
void MenuItem::processPress(Sint32 press) {
    printf("Highlighted is %d\n", this->Highlighted);
}

/**
 * Default per-frame update; does nothing.
 */
void MenuItem::update() {
}

/**
 * Construct a menu item that can be added to a menu, with the given identifier.
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 */
VMenuItem::VMenuItem(Sint32 id) : MenuItem(id) {
}

/**
 * Return the identifier recorded for the highlighted item.
 *
 * @return Identifier cached for the highlighted menu item.
 */
Sint32 MenuWrapper::GetHighlightedId() {
    return this->HighlightedId;
}

/**
 * Construct text-menu styling with default scales and selected, normal and
 * gray colours.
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
 * @param id  Identifier a menu reports while the item is highlighted.
 * @param text  Label displayed by the item.
 * @param properties  Shared font and styling properties.
 */
TextMenuItem::TextMenuItem(
    Sint32 id, const char *text, TextMenuProperties &properties)
    : VMenuItem(id) {
    strcpy(Text, text);
    ID = id;
    TheProperties = &properties;
    Selectable = 1;
    Choosable = 1;
    properties.TheFont.Scale = properties.BigScale;
    Sint32 w = TheProperties->TheFont.width(Text);
    W = w;
    Sint32 h = TheProperties->TheFont.height(Text);
    H = h;
}

/**
 * Destroy a text menu item through its MenuItem base.
 */
TextMenuItem::~TextMenuItem() {
}

/**
 * Set the item's top-left position.
 *
 * @param x  Screen X of the item's left edge.
 * @param y  Screen Y of the item's top edge.
 */
void TextMenuItem::setXY(Sint32 x, Sint32 y) {
    this->X = x;
    this->Y = y;
}

/**
 * Draws a text menu item with the current selection and disabled-state styling.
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
 * @param id  Identifier stored in ID; TextMenuWrapper passes -1 for titles.
 * @param text  Label displayed by the title.
 * @param properties  Shared font and styling properties.
 */
TitleMenuItem::TitleMenuItem(
    Sint32 id, const char *text, TextMenuProperties &properties)
    : TextMenuItem(id, text, properties) {
    Selectable = 0;
    Sint32 h = H;
    h = h + (h >> 1);
    H = h;
}

/**
 * Draws a title menu item with the selected title color and scale.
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
 */
SelectMenuItem::~SelectMenuItem() {
}

/**
 * Set the item's top-left position.
 *
 * @param x  Screen X of the item's left edge.
 * @param y  Screen Y of the item's top edge.
 */
void SelectMenuItem::setXY(Sint32 x, Sint32 y) {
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
    Sint32 x;
    if (JustX == 1 && AmHighlighted == 0) {
        Sint32 scale = (Sint32)TheProperties;
        Sint32 w = W;
        Sint32 scaled = w * ((TextMenuProperties *)scale)->NormalScale;
        scale = ((TextMenuProperties *)scale)->BigScale;
        scaled = scaled / scale;
        x = X + (w >> 1) - (scaled >> 1);
    } else {
        x = X;
    }
    Sint32 count = NumOptions;
    if (count > 0) {
        Sint32 i = 0;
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
            Sint32 h = H;
            Sint32 y = Y;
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
 * @param press  Press code from Menu_GetPress: 0 (left) chooses the previous
 *               option and 1 (right) the next; other codes are ignored.
 */
void SelectMenuItem::processPress(Sint32 press) {
    if (Highlighted == 0) return;
    if (press == 0) {
        InternalState--;
        if (InternalState <= 0) {
            InternalState = NumOptions - 1;
        }
    } else if (press == 1) {
        InternalState++;
        if (InternalState >= NumOptions) {
            InternalState = 1;
        }
    }
}

/**
 * Set the arrow sprites drawn beside the selected item.
 *
 * Right-justifies the left arrow and left-justifies the right arrow,
 * both vertically centered.
 *
 * @param left  Arrow drawn to the left of the selected item, or 0 for none.
 * @param right  Arrow drawn to the right of the selected item, or 0 for none.
 * @param spacing  Horizontal gap between each arrow and the item.
 */
void BasicMenu::setArrows(
    SlicedImage2 *left, SlicedImage2 *right, Sint32 spacing) {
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
 * @return Identifier of the highlighted item, or -1 when none is highlighted.
 */
Sint32 BasicMenu::getHighlighted(void) {
    Sint32 i = 0;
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
 * @param id Item identifier to select.
 */
void BasicMenu::setHighlighted(Sint32 id) {
    Item[Selected]->setHighlightState(0);
    Selected = 0;
    while (1) {
        Sint32 selected = Selected;
        VMenuItem *current = Item[selected];
        if (current != 0 && current->ID == id) break;
        Sint32 next = selected + 1;
        Selected = next;
        if (next >= 16) break;
    }
    Item[Selected]->setHighlightState(1);
}

/**
 * Construct an empty vertical menu occupying the given rectangle.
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
    Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 just_y, Sint32 spacing) {
    Sint32 i = 0;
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
 */
VerticalMenu2::~VerticalMenu2() {
}

/**
 * Lay out the entries top to bottom (vertically centered when JustY is 1),
 * advance the selection by one slot if it is not selectable, and highlight the
 * selected entry.
 */
void VerticalMenu2::activate() {
    Sint32 total_h;
    Sint32 initialCount;
    VMenuItem **items;
    {
        Sint32 i = 0;
        total_h = 0;
        initialCount = HighestSlot;
        items = Item;
        if (initialCount > 0) {
            Sint32 spacing = Spacing;
            VMenuItem **ptr = items;
            do {
                VMenuItem *item = *ptr;
                ptr++;
                i++;
                Sint32 h = item->H;
                h += spacing;
                total_h += h;
            } while (i < initialCount);
        }
    }
    Sint32 y;
    if (JustY == 1) {
        Sint32 space = H - total_h;
        y = Y + (space >> 1);
    } else {
        y = Y;
    }
    Sint32 arrow_x = ArrowSpace;
    SlicedImage2 *upArrow = LeftArrow;
    if (upArrow != 0) {
        Sint32 h = upArrow->W;
        h = h << 1;
        arrow_x += h;
    }
    {
        Sint32 i = 0;
        if (initialCount > 0) {
            VMenuItem **ptr = items;
            do {
                (*ptr)->JustX = JustX;
                Sint32 alignment = JustX;
                if (alignment == 1) {
                    Sint32 halfW = W >> 1;
                    Sint32 centerX = X + halfW;
                    VMenuItem *item = *ptr;
                    Sint32 itemHalfW = item->W >> 1;
                    item->setXY(centerX - itemHalfW, y);
                } else {
                    VMenuItem *item = *ptr;
                    item->setXY(X + arrow_x, y);
                }
                Sint32 h = (*ptr)->H;
                ptr++;
                i++;
                Sint32 spacing = Spacing;
                h += spacing;
                y += h;
            } while (i < HighestSlot);
        }
    }
    {
        Sint32 i = 0;
        Sint32 count = HighestSlot;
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
 */
void VerticalMenu2::draw() {
    SlicedImage2 *upArrow = LeftArrow;
    if (upArrow != 0) {
        VMenuItem *item = Item[Selected];
        Sint32 x = item->X - ArrowSpace;
        Sint32 y = item->Y + (item->H >> 1);
        upArrow->draw(x, y + (Spacing >> 1), 0);
    }
    VMenuItem **items = Item;
    SlicedImage2 *downArrow = RightArrow;
    if (downArrow != 0) {
        Sint32 itemOffset = Selected * sizeof(*items);
        char *itemAddress = (char *)items;
        itemAddress += itemOffset;
        VMenuItem **itemSlot = (VMenuItem **)itemAddress;
        VMenuItem *item = *itemSlot;
        Sint32 x = item->X + item->W + ArrowSpace;
        Sint32 y = item->Y + (item->H >> 1);
        downArrow->draw(x, y + (Spacing >> 1), 0);
    }
    Sint32 i = 15;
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
 */
void VerticalMenu2::update(void) {
    Sint32 count = HighestSlot;
    if (count > 0) {
        Sint32 i = 0;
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
 * @param press  Press code from Menu_GetPress: left and right (0, 1) are passed
 *               to the selected item, up and down (2, 3) move the highlight.
 */
void VerticalMenu2::processPress(Sint32 press) {
    Item[Selected]->setHighlightState(0);

    if ((Uint32)press < 2) {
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
 * @param item  Menu item to append.
 */
void VerticalMenu2::addItem(VMenuItem *item) {
    Sint32 count = this->HighestSlot;
    this->Item[count] = item;
    this->HighestSlot = this->HighestSlot + 1;
}

/**
 * Construct an empty scrolling menu whose visible window starts at the top.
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
    Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 slide_amount) {
    Sint32 i = 0;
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
 */
ScrollingMenu2::~ScrollingMenu2() {
}

/**
 * Lay out the entries top to bottom starting from the scroll position, advance
 * the selection by one slot if it is not selectable, and highlight the
 * selected entry.
 */
void ScrollingMenu2::activate() {
    Sint32 arrow_x = ArrowSpace;
    SlicedImage2 *upArrow = LeftArrow;
    if (upArrow != 0) {
        Sint32 h = upArrow->W;
        h = h << 1;
        arrow_x += h;
    }
    Sint32 j = 0;
    VMenuItem **items = Item;
    Sint32 y = Y - Top;
    if (HighestSlot > 0) {
        VMenuItem **ptr = items;
        do {
            (*ptr)->JustX = JustX;
            Sint32 alignment = JustX;
            if (alignment == 1) {
                Sint32 halfW = W >> 1;
                Sint32 centerX = X + halfW;
                VMenuItem *item = *ptr;
                Sint32 itemHalfW = item->W >> 1;
                item->setXY(centerX - itemHalfW, y);
            } else {
                VMenuItem *item = *ptr;
                item->setXY(X + arrow_x, y);
            }
            Sint32 h = (*ptr)->H;
            ptr++;
            j++;
            y += h;
        } while (j < HighestSlot);
    }
    Sint32 count = HighestSlot;
    for (Sint32 i = 0; i < count; i++) {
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
 */
void ScrollingMenu2::draw(void) {
    Sint32 y = Item[Selected]->Y + (Item[Selected]->H >> 1);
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
    for (Sint32 i = 15; i >= 0; i--) {
        if (Item[i] != 0) {
            Item[i]->draw();
        }
    }
    SetClippingBox2(X, Y, W, H);
}

/**
 * Scroll the view by ArrowSlide toward the selected item without passing it,
 * re-run activate to reposition the items, and update every item.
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
    for (Sint32 i = 0; i < HighestSlot; i++) {
        Item[i]->update();
    }
}

/**
 * Pass a press to the selected item and move to the next selectable entry
 * without wrapping beyond the ends of a scrolling menu.
 *
 * @param press  Press code from Menu_GetPress: left and right (0, 1) are passed
 *               to the selected item, up and down (2, 3) move the highlight.
 */
void ScrollingMenu2::processPress(Sint32 press) {
    Item[Selected]->setHighlightState(0);
    if ((Uint32)press < 2) {
        Item[Selected]->processPress(press);
    }
    if (press == 2) {
        Sint32 target;
        for (target = Selected - 1; target >= 0; target--) {
            if (Item[target]->Selectable) break;
        }
        if (target >= 0) {
            Selected = target;
        }
    }
    if (press == 3) {
        Sint32 target;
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
 * @param string_list         Text for each menu entry.
 * @param id_list             Identifier for each entry; -1 makes the entry a
 *                            title.
 * @param num_items           Number of entries to create.
 * @param font_name           Name of a registered font; the menu draws with a
 *                            copy of it.
 * @param use_scrolling_menu  Selects the scrolling rather than vertical layout.
 */
TextMenuWrapper::TextMenuWrapper(
    char *const *string_list, Sint32 *id_list, Sint32 num_items,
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
        Sint32 i = 0;

        Props.TheFont.ShadowDx = 2;
        Props.TheFont.ShadowDy = 2;
        NumItems = num_items;
        if (num_items > 0)
        {
            Sint32 titleId = -1;
            VMenuItem **itemsPtr = ItemList;
            char *const *strPtr = string_list;
            Sint32 *idsPtr = id_list;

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
 */
TextMenuWrapper::~TextMenuWrapper() {
    for (Sint32 i = 0; i < NumItems; i++) {
        delete ItemList[i];
    }
    delete Menu;
}

/**
 * Read a directional press, play the move sound for up or down, pass the press
 * to the menu, and update the menu.
 */
void TextMenuWrapper::HandleInput(void) {
    Sint32 press = Menu_GetPress();
    if (press == 2 || press == 3) {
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
 * @return True when the menu accepts or cancels input, otherwise false.
 */
bool TextMenuWrapper::TestComplete(void) {
    Sint32 i;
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
