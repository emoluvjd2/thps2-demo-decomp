// MENU.cpp -- Menu items (text, title, select), vertical and scrolling menus,
// and pad-press reading for menus

#include "TYPES.h"
#include "MENU.h"
#include "MENUINPUT.h"

#include "IMAGE.h"

#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "PAD.h"
#include "DBAPI.h"

#include <STDIO.H>
#include <STRINGS.H>

/**
 * Consume the first triggered direction on pad 0, checking left, right, up and
 * down in that order, and clear its triggered flag.
 *
 * @return PressLeft, PressRight, PressUp or PressDown, or PressNone.
 */
Sint32 Menu_GetPress(void)
{
    Sint32 press = PressNone;
    if (Pad[0].Left.Triggered)
    {
        Pad[0].Left.Triggered = 0;
        press = PressLeft;
    }
    else if (Pad[0].Right.Triggered)
    {
        Pad[0].Right.Triggered = 0;
        press = PressRight;
    }
    else if (Pad[0].Up.Triggered)
    {
        Pad[0].Up.Triggered = 0;
        press = PressUp;
    }
    else if (Pad[0].Down.Triggered)
    {
        Pad[0].Down.Triggered = 0;
        press = PressDown;
    }
    return press;
}

/**
 * Construct a menu item with the given identifier.
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 */
MenuItem::MenuItem(Sint32 id)
{
    ID = id;
}

/**
 * Destroy a menu item.
 */
MenuItem::~MenuItem()
{
}

/**
 * Set whether the item is highlighted.
 *
 * @param highlight_state  True to highlight the item, false to clear it.
 */
void MenuItem::setHighlightState(bool highlight_state)
{
    Highlighted = highlight_state;
}

/**
 * Set the item's interaction state.
 *
 * @param state  Value for InternalState; a SelectMenuItem keeps the index of
 *               its chosen option there.
 */
void MenuItem::setItemState(Sint32 state)
{
    InternalState = state;
}

/**
 * Default press handler: prints the item's highlight state.
 *
 * @param press  Press code from Menu_GetPress; not used.
 */
void MenuItem::processPress(Sint32 press)
{
    printf("Highlighted is %d\n", Highlighted);
}

/**
 * Default per-frame update; does nothing.
 */
void MenuItem::update()
{
}

/**
 * Construct a menu item that can be added to a menu, with the given identifier.
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 */
VMenuItem::VMenuItem(Sint32 id) : MenuItem(id)
{
}

/**
 * Return the identifier that TestComplete recorded.
 */
Sint32 MenuWrapper::GetHighlightedId()
{
    return HighlightedId;
}

/**
 * Construct text-menu styling with default scales and selected, normal and
 * gray colors.
 */
TextMenuProperties::TextMenuProperties()
{
    BigScale = LargeTextScale;
    NormalScale = NormalTextScale;
    SelectedR = GoldRed;
    SelectedG = GoldGreen;
    SelectedB = GoldBlue;
    NormalR = GrayLevel;
    NormalG = GrayLevel;
    NormalB = GrayLevel;
    GrayR = DimGrayLevel;
    GrayG = DimGrayLevel;
    GrayB = DimGrayLevel;
}

/**
 * Construct a selectable text item, copying its label and measuring it at the
 * properties' big scale.
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 * @param text  Label displayed by the item.
 * @param properties  Shared font and styling properties.
 */
TextMenuItem::TextMenuItem(Sint32 id, const char *text, TextMenuProperties &properties) : VMenuItem(id)
{
    strcpy(Text, text);
    ID = id;
    TheProperties = &properties;
    Selectable = true;
    Choosable = true;
    properties.TheFont.Scale = properties.BigScale;
    W = TheProperties->TheFont.width(Text);
    H = TheProperties->TheFont.height(Text);
}

/**
 * Destroy the item.
 */
TextMenuItem::~TextMenuItem()
{
}

/**
 * Set the item's top-left position.
 *
 * @param x  Screen X of the item's left edge.
 * @param y  Screen Y of the item's top edge.
 */
void TextMenuItem::setXY(Sint32 x, Sint32 y)
{
    X = x;
    Y = y;
}

/**
 * Draw the label in gray when it cannot be selected, else in the normal or the
 * selected color. A highlighted item is drawn at the big scale.
 */
void TextMenuItem::draw()
{
    TheProperties->TheFont.JustX = JustX;
    TheProperties->TheFont.JustY = JUST_CENTER;
    TheProperties->TheFont.Scale = TheProperties->NormalScale;
    if (!Selectable)
    {
        TheProperties->TheFont.R = TheProperties->GrayR;
        TheProperties->TheFont.G = TheProperties->GrayG;
        TheProperties->TheFont.B = TheProperties->GrayB;
    }
    else if (!Highlighted)
    {
        TheProperties->TheFont.R = TheProperties->NormalR;
        TheProperties->TheFont.G = TheProperties->NormalG;
        TheProperties->TheFont.B = TheProperties->NormalB;
    }
    else
    {
        TheProperties->TheFont.Scale = TheProperties->BigScale;
        TheProperties->TheFont.R = TheProperties->SelectedR;
        TheProperties->TheFont.G = TheProperties->SelectedG;
        TheProperties->TheFont.B = TheProperties->SelectedB;
    }
    if (TheProperties->TheFont.JustX == JUST_CENTER)
    {
        TheProperties->TheFont.draw(X + (W >> 1), Y + (H >> 1), Text, 0);
    }
    else
    {
        TheProperties->TheFont.draw(X, Y + (H >> 1), Text, 0);
    }
}

/**
 * Construct a non-selectable title item one and a half times as tall as a
 * text item.
 *
 * @param id  Identifier stored in ID; TextMenuWrapper passes MenuTitleId.
 * @param text  Label displayed by the title.
 * @param properties  Shared font and styling properties.
 */
TitleMenuItem::TitleMenuItem(Sint32 id, const char *text, TextMenuProperties &properties) : TextMenuItem(id, text, properties)
{
    Selectable = false;
    H += H >> 1;
}

/**
 * Draw the title in the selected color at the normal scale.
 */
void TitleMenuItem::draw()
{
    TheProperties->TheFont.JustX = JustX;
    TheProperties->TheFont.JustY = JUST_CENTER;
    TheProperties->TheFont.Scale = TheProperties->NormalScale;
    TheProperties->TheFont.R = TheProperties->SelectedR;
    TheProperties->TheFont.G = TheProperties->SelectedG;
    TheProperties->TheFont.B = TheProperties->SelectedB;
    if (TheProperties->TheFont.JustX == JUST_CENTER)
    {
        TheProperties->TheFont.draw(X + (W >> 1), Y + (H >> 1), Text, 0);
    }
    else
    {
        TheProperties->TheFont.draw(X, Y + (H >> 1), Text, 0);
    }
}

/** Destroy the item. */
SelectMenuItem::~SelectMenuItem()
{
}

/** Set the position of the item's top left corner. */
void SelectMenuItem::setXY(Sint32 x, Sint32 y)
{
    X = x;
    Y = y;
}

/**
 * Draw the item's option strings left to right on one line.
 *
 * The first option and the option at InternalState use the selected color when
 * the item is highlighted and the normal color otherwise; every other option is
 * drawn gray. The font uses the big scale while highlighted. When the item is
 * centered (JustX == JUST_CENTER) and AmHighlighted is clear, the start X centers the
 * item width scaled by NormalScale / BigScale.
 */
void SelectMenuItem::draw(void)
{
    TheProperties->TheFont.JustX = JUST_LEFT;
    TheProperties->TheFont.JustY = JUST_CENTER;
    if (Highlighted)
    {
        TheProperties->TheFont.Scale = TheProperties->BigScale;
    }
    else
    {
        TheProperties->TheFont.Scale = TheProperties->NormalScale;
    }
    Sint32 x;
    if (JustX == JUST_CENTER && !AmHighlighted)
    {
        x = X + (W >> 1) - (W * TheProperties->NormalScale / TheProperties->BigScale >> 1);
    }
    else
    {
        x = X;
    }
    for (Sint32 i = 0; i < NumOptions; i++)
    {
        if (i == 0 || i == InternalState)
        {
            if (Highlighted)
            {
                TheProperties->TheFont.R = TheProperties->SelectedR;
                TheProperties->TheFont.G = TheProperties->SelectedG;
                TheProperties->TheFont.B = TheProperties->SelectedB;
            }
            else
            {
                TheProperties->TheFont.R = TheProperties->NormalR;
                TheProperties->TheFont.G = TheProperties->NormalG;
                TheProperties->TheFont.B = TheProperties->NormalB;
            }
        }
        else
        {
            TheProperties->TheFont.R = TheProperties->GrayR;
            TheProperties->TheFont.G = TheProperties->GrayG;
            TheProperties->TheFont.B = TheProperties->GrayB;
        }
        TheProperties->TheFont.draw(x, Y + (H >> 1), Option[i], 0);
        x += TheProperties->TheFont.width(Option[i]);
    }
}

/**
 * Step the chosen option with a left or right press while the item is
 * highlighted.
 *
 * The choices are options 1 to NumOptions - 1 (option 0 is the item's label),
 * and the choice wraps at either end.
 *
 * @param press  Press code from Menu_GetPress: left chooses the previous
 *               option and right the next; other codes are ignored.
 */
void SelectMenuItem::processPress(Sint32 press)
{
    if (!Highlighted) return;
    if (press == PressLeft)
    {
        InternalState--;
        if (InternalState <= 0)
        {
            InternalState = NumOptions - 1;
        }
    }
    else if (press == PressRight)
    {
        InternalState++;
        if (InternalState >= NumOptions)
        {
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
void BasicMenu::setArrows(SlicedImage2 *left, SlicedImage2 *right, Sint32 spacing)
{
    LeftArrow = left;
    RightArrow = right;
    ArrowSpace = spacing;
    if (LeftArrow)
    {
        LeftArrow->JustX = JUST_RIGHT;
        LeftArrow->JustY = JUST_CENTER;
    }
    if (RightArrow)
    {
        RightArrow->JustX = JUST_LEFT;
        RightArrow->JustY = JUST_CENTER;
    }
}

/**
 * Return the identifier of the currently highlighted menu item.
 *
 * @return Identifier of the highlighted item, or NoMenuItem.
 */
Sint32 BasicMenu::getHighlighted(void)
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (Item[i] && Item[i]->Highlighted) return Item[i]->ID;
    }
    return NoMenuItem;
}

/**
 * Clear the current highlight, select the first item whose identifier matches,
 * and highlight it. There has to be one.
 *
 * @param id  Item identifier to select.
 */
void BasicMenu::setHighlighted(Sint32 id)
{
    Item[Selected]->setHighlightState(0);
    for (Selected = 0; Selected < MaxMenuItems; Selected++)
    {
        if (Item[Selected] && Item[Selected]->ID == id) break;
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
 * @param just_x   Item alignment: JUST_CENTER centers each item in the rectangle; other
 *                 values place items at the left edge, past the arrow.
 * @param just_y   JUST_CENTER centers the items vertically in the rectangle; other
 *                 values start them at the top.
 * @param spacing  Vertical gap between items.
 */
VerticalMenu2::VerticalMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 just_y, Sint32 spacing)
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        Item[i] = 0;
    }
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
VerticalMenu2::~VerticalMenu2()
{
}

/**
 * Lay out the items top to bottom, vertically centered with JUST_CENTER, and
 * highlight the selected one. When that one cannot be selected, the selection
 * first moves on by one item, whether or not the next can be.
 */
void VerticalMenu2::activate()
{
    Sint32 total_h = 0;
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        total_h += Item[i]->H + Spacing;
    }
    Sint32 y;
    if (JustY == JUST_CENTER)
    {
        y = Y + ((H - total_h) >> 1);
    }
    else
    {
        y = Y;
    }
    Sint32 arrow_x = ArrowSpace;
    if (LeftArrow) arrow_x += LeftArrow->W << 1;
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        Item[i]->JustX = JustX;
        if (JustX == JUST_CENTER)
            Item[i]->setXY(X + (W >> 1) - (Item[i]->W >> 1), y);
        else
            Item[i]->setXY(X + arrow_x, y);
        y += Item[i]->H + Spacing;
    }
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        if (!Item[Selected]->Selectable)
        {
            Selected++;
            if (Selected == HighestSlot) Selected = 0;
            break;
        }
    }
    Item[Selected]->setHighlightState(1);
}

/**
 * Draw the optional arrows beside the selected item, then every populated item.
 */
void VerticalMenu2::draw()
{
    if (LeftArrow)
    {
        LeftArrow->draw(Item[Selected]->X - ArrowSpace, Item[Selected]->Y + (Item[Selected]->H >> 1) + (Spacing >> 1), 0);
    }
    if (RightArrow)
    {
        RightArrow->draw(Item[Selected]->X + Item[Selected]->W + ArrowSpace, Item[Selected]->Y + (Item[Selected]->H >> 1) + (Spacing >> 1), 0);
    }
    for (Sint32 i = MaxMenuItems - 1; i >= 0; i--)
    {
        if (Item[i]) Item[i]->draw();
    }
}

/**
 * Update each populated item in this vertical menu.
 */
void VerticalMenu2::update(void)
{
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        Item[i]->update();
    }
}

/**
 * Pass a press to the selected item and move the highlight through selectable
 * entries, wrapping at either end of the menu.
 *
 * @param press  Press code from Menu_GetPress: left and right are passed
 *               to the selected item, up and down move the highlight.
 */
void VerticalMenu2::processPress(Sint32 press)
{
    Item[Selected]->setHighlightState(0);

    if (press == PressLeft || press == PressRight)
    {
        Item[Selected]->processPress(press);
    }

    if (press == PressUp)
    {
        do
        {
            Selected--;
            if (Selected < 0)
            {
                Selected = HighestSlot - 1;
            }
        } while (!Item[Selected]->Selectable);
    }

    if (press == PressDown)
    {
        do
        {
            Selected++;
            if (Selected >= HighestSlot)
            {
                Selected = 0;
            }
        } while (!Item[Selected]->Selectable);
    }

    Item[Selected]->setHighlightState(1);
}

/**
 * Append an item to the next free slot.
 *
 * @param item  Menu item to append.
 */
void VerticalMenu2::addItem(VMenuItem *item)
{
    Item[HighestSlot] = item;
    HighestSlot++;
}

/**
 * Construct an empty scrolling menu whose visible window starts at the top.
 *
 * @param x             Screen X of the visible rectangle's left edge.
 * @param y             Screen Y of the visible rectangle's top edge.
 * @param w             Width of the visible rectangle.
 * @param h             Height of the visible rectangle.
 * @param just_x        Item alignment: JUST_CENTER centers each item in the rectangle;
 *                      other values place items at the left edge, past the
 *                      arrow.
 * @param slide_amount  Distance the view scrolls per update.
 */
ScrollingMenu2::ScrollingMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 slide_amount)
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        Item[i] = 0;
    }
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
ScrollingMenu2::~ScrollingMenu2()
{
}

/**
 * Lay out the items top to bottom starting from the scroll position and
 * highlight the selected one. When that one cannot be selected, the selection
 * first moves on by one item, whether or not the next can be.
 */
void ScrollingMenu2::activate()
{
    Sint32 arrow_x = ArrowSpace;
    if (LeftArrow) arrow_x += LeftArrow->W << 1;
    Sint32 y = Y - Top;
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        Item[i]->JustX = JustX;
        if (JustX == JUST_CENTER)
            Item[i]->setXY(X + (W >> 1) - (Item[i]->W >> 1), y);
        else
            Item[i]->setXY(X + arrow_x, y);
        y += Item[i]->H;
    }
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        if (!Item[Selected]->Selectable)
        {
            Selected++;
            if (Selected == HighestSlot) Selected = 0;
            break;
        }
    }
    Item[Selected]->setHighlightState(1);
}

/**
 * Draw the arrows beside the selected item, vertically clamped to the menu
 * rectangle, then set a full-screen clipping box, draw every populated item,
 * and set the clipping box to the menu rectangle.
 */
void ScrollingMenu2::draw(void)
{
    Sint32 y = Item[Selected]->Y + (Item[Selected]->H >> 1);
    if (y < Y)
    {
        y = Y;
    }
    else if (y >= Y + H)
    {
        y = Y + H - 1;
    }
    if (LeftArrow != 0)
    {
        LeftArrow->draw(Item[Selected]->X - ArrowSpace, y, 0);
    }
    if (RightArrow != 0)
    {
        RightArrow->draw(Item[Selected]->X + Item[Selected]->W + ArrowSpace, y, 0);
    }
    SetClippingBox2(0, 0, SCREENWIDTH, 256);
    for (Sint32 i = MaxMenuItems - 1; i >= 0; i--)
    {
        if (Item[i])
        {
            Item[i]->draw();
        }
    }
    SetClippingBox2(X, Y, W, H);
}

/**
 * Scroll the view by ArrowSlide toward the selected item without passing it,
 * re-run activate to reposition the items, and update every item.
 */
void ScrollingMenu2::update()
{
    if (RY[Selected] < Top)
    {
        Top -= ArrowSlide;
        Bottom -= ArrowSlide;
        if (Top < RY[Selected])
        {
            Top = RY[Selected];
            Bottom = Top + H;
        }
    }
    else if (Bottom < RY[Selected] + Item[Selected]->H)
    {
        Top += ArrowSlide;
        Bottom += ArrowSlide;
        if (RY[Selected] + Item[Selected]->H < Bottom)
        {
            Bottom = RY[Selected] + Item[Selected]->H;
            Top = Bottom - H;
        }
    }
    activate();
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        Item[i]->update();
    }
}

/**
 * Pass a press to the selected item and move to the next selectable entry
 * without wrapping beyond the ends of a scrolling menu.
 *
 * @param press  Press code from Menu_GetPress: left and right are passed
 *               to the selected item, up and down move the highlight.
 */
void ScrollingMenu2::processPress(Sint32 press)
{
    Item[Selected]->setHighlightState(0);

    if (press == PressLeft || press == PressRight)
    {
        Item[Selected]->processPress(press);
    }
    if (press == PressUp)
    {
        Sint32 target;
        for (target = Selected - 1; target >= 0; target--)
        {
            if (Item[target]->Selectable) break;
        }
        if (target >= 0)
        {
            Selected = target;
        }
    }
    if (press == PressDown)
    {
        Sint32 target;
        for (target = Selected + 1; target < HighestSlot; target++)
        {
            if (Item[target]->Selectable) break;
        }
        if (target < HighestSlot)
        {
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
void ScrollingMenu2::addItem(VMenuItem *item)
{
    Item[HighestSlot] = item;
    if (HighestSlot == 0)
    {
        RY[0] = 0;
    }
    else
    {
        RY[HighestSlot] = RY[HighestSlot - 1] + Item[HighestSlot - 1]->H;
    }
    HighestSlot++;
}

/**
 * Builds a text-menu wrapper, its menu container, and all supplied entries,
 * then activates the menu.
 *
 * The vertical layout fills the screen; the scrolling layout shows a band
 * 80 pixels high starting 80 pixels down. The ingame1.fnt font is drawn at
 * larger scales than other fonts.
 *
 * @param string_list         Text for each menu entry.
 * @param id_list             Identifier for each entry; MenuTitleId makes the
 *                            entry a title.
 * @param num_items           Number of entries to create.
 * @param font_name           Name of a registered font; the menu draws with a
 *                            copy of it.
 * @param use_scrolling_menu  Selects the scrolling rather than vertical layout.
 */
TextMenuWrapper::TextMenuWrapper(char *const *string_list, Sint32 *id_list, Sint32 num_items, char *font_name, bool use_scrolling_menu)
{
    if (use_scrolling_menu)
        Menu = new ScrollingMenu2(0, 80, SCREENWIDTH, 80, JUST_CENTER, 4);
    else
        Menu = new VerticalMenu2(0, 0, SCREENWIDTH, 256, JUST_CENTER, JUST_CENTER, 4);

    Props.TheFont = *FontManager::GetFont(font_name);

    if (strcmp(font_name, "ingame1.fnt") == 0)
    {
        Props.BigScale = LargeTextScale;
        Props.NormalScale = NormalTextScale;
    }
    else
    {
        Props.BigScale = 3675;
        Props.NormalScale = SmallTextScale;
    }

    Props.TheFont.ShadowDx = 2;
    Props.TheFont.ShadowDy = 2;
    NumItems = num_items;
    for (Sint32 i = 0; i < NumItems; i++)
    {
        if (id_list[i] == MenuTitleId)
            ItemList[i] = new TitleMenuItem(id_list[i], string_list[i], Props);
        else
            ItemList[i] = new TextMenuItem(id_list[i], string_list[i], Props);
        Menu->addItem(ItemList[i]);
    }

    Menu->activate();
}

/** Destroy every item and the menu itself. */
TextMenuWrapper::~TextMenuWrapper()
{
    for (Sint32 i = 0; i < NumItems; i++)
    {
        delete ItemList[i];
    }
    delete Menu;
}

/**
 * Read a directional press, play the move sound for up or down, pass the press
 * to the menu, and update the menu.
 */
void TextMenuWrapper::HandleInput(void)
{
    Sint32 press = Menu_GetPress();
    if (press == PressUp || press == PressDown)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    }
    Menu->processPress(press);
    Menu->update();
}

/**
 * Test whether this wrapped menu accepted or canceled input.
 *
 * Start or X accepts, recording the highlighted item's identifier (NoMenuItem when
 * none is highlighted) and clearing both buttons' triggers; Triangle cancels,
 * recording NoMenuItem and clearing its trigger. Each plays its own sound.
 *
 * @return True when the menu accepts or cancels input, otherwise false.
 */
bool TextMenuWrapper::TestComplete(void)
{
    if (Pad[0].Start.Triggered || Pad[0].X.Triggered)
    {
        Pad[0].Start.Triggered = 0;
        Pad[0].X.Triggered = 0;
        HighlightedId = NoMenuItem;
        for (Sint32 i = 0; i < NumItems; i++)
        {
            if (ItemList[i]->Highlighted)
            {
                HighlightedId = ItemList[i]->ID;
                break;
            }
        }
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        return true;
    }
    if (Pad[0].Triangle.Triggered)
    {
        Pad[0].Triangle.Triggered = 0;
        HighlightedId = NoMenuItem;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        return true;
    }
    return false;
}
