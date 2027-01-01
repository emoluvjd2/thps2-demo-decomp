// MENU.cpp -- Menu items (text, columns, titles, skills), vertical, scrolling
// and grid menus, the on-screen keyboard, and pad reading for menus

#include "TYPES.h"
#include "MENU.h"
#include "DBAPI.h"

#include "CAREER.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MEM.h"
#include "PAD.h"
#include "UTILS.h"
#include "SFX.h"

#include <STDIO.H>
#include <STRINGS.H>

/** Frames in which a newly highlighted item shrinks from its big size to the normal one. */
const Sint32 PulseFrames = 4;

/** Frames in which the lights that were added to a bar get brighter and darker again. */
enum { PIP_FLASH_TIME = 30 };

/** Width of one light in the picture, and where the bar of a skill begins. */
enum { PIP_WIDTH = 12, PIP_OFFSET_X = 100 };

/** Frames in which the line under the next letter of a name appears and disappears. */
enum { CursorBlinkFrames = 20 };

/**
 * Go from one value to another in equal steps.
 *
 * @param A  Value before the first step.
 * @param B  Value after the last step.
 * @param Pos  Steps made so far.
 * @param Duration  Steps to make in all.
 * @return The value after this step.
 */
static inline Sint32 Blend(Sint32 A, Sint32 B, Sint32 Pos, Sint32 Duration)
{
    return A + (B - A) * Pos / Duration;
}

/**
 * Read a direction that was just pressed from the pads.
 *
 * Left comes before right, up and down, and the press loses its trigger.
 *
 * @param pad  Pad to read, or BothPads to read both. The second pad counts when both were pressed.
 * @return PressLeft, PressRight, PressUp, PressDown, or PressNone.
 */
Sint32 Menu_GetPress(Sint32 pad)
{
    Sint32 press = PressNone;
    Sint32 first;
    Sint32 last;
    if (pad == BothPads)
    {
        first = 0;
        last = 1;
    }
    else
    {
        first = last = pad;
    }
    for (Sint32 i = first; i <= last; i++)
    {
        if (Pad[i].Left.Triggered)
        {
            Pad[i].Left.Triggered = 0;
            press = PressLeft;
        }
        else if (Pad[i].Right.Triggered)
        {
            Pad[i].Right.Triggered = 0;
            press = PressRight;
        }
        else if (Pad[i].Up.Triggered)
        {
            Pad[i].Up.Triggered = 0;
            press = PressUp;
        }
        else if (Pad[i].Down.Triggered)
        {
            Pad[i].Down.Triggered = 0;
            press = PressDown;
        }
    }
    return press;
}

/**
 * Read a direction from the first pad, or from the second when it has none.
 *
 * @return Press code as from Menu_GetPress.
 */
Sint32 Menu_GetAnyPress(void)
{
    Sint32 press = Menu_GetPress(0);
    if (press == PressNone) press = Menu_GetPress(1);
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
    PulseCounter = 0;
    UsePulse = false;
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
    ID = id;
    TheProperties = &properties;
    Selectable = true;
    Choosable = true;
    properties.TheFont.Scale = properties.BigScale;
    setText(text);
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
 * Change the item's label and measure it at the properties' big scale.
 *
 * @param text  New label, copied into the item.
 */
void TextMenuItem::setText(const char *text)
{
    strcpy(Text, text);
    TheProperties->TheFont.Scale = TheProperties->BigScale;
    W = TheProperties->TheFont.width(Text);
    H = TheProperties->TheFont.height("A");
}

/**
 * Draw the label in gray when it cannot be selected, else in the normal or the
 * selected color.
 *
 * A highlighted item is drawn at the big scale; one that pulses shrinks back
 * to the normal scale as its PulseCounter runs out.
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
        if (UsePulse)
            TheProperties->TheFont.Scale = Blend(TheProperties->NormalScale, TheProperties->BigScale, PulseCounter, PulseFrames);
        else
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
    if (PulseCounter > 0) PulseCounter--;
}

/**
 * Construct an item with several columns of text, all empty but the first.
 *
 * @param id  Identifier a menu reports while the item is highlighted.
 * @param text  Text of the first column.
 * @param properties  Shared font and styling properties.
 * @param numColumns  Number of columns to draw.
 * @param pLeftArrow  Arrow drawn left of the second column, or 0 for none.
 * @param pRightArrow  Arrow drawn right of the second column, or 0 for none.
 */
ColumnTextMenuItem::ColumnTextMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, Sint32 numColumns, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : TextMenuItem(id, text, properties)
{
    mNumColumns = numColumns;
    setText(text, 0, 0, 0);
    mOffsetX[0] = 0;
    mpProperties[0] = &properties;
    for (Sint32 i = 1; i < mNumColumns; i++)
    {
        setText("", i, 0, &properties);
    }
    mpLeftArrow = pLeftArrow;
    mpRightArrow = pRightArrow;
}

/**
 * Set the text, the place and the styling of one column.
 *
 * @param text  New text, copied into the item.
 * @param column  Column to change.
 * @param columnOffset  Left edge of the column from the item's left edge.
 * @param pProperties  Styling of the column, or 0 for that of the item.
 */
void ColumnTextMenuItem::setText(const char *text, Sint32 column, Sint32 columnOffset, TextMenuProperties *pProperties)
{
    strcpy(mpText[column], text);
    mOffsetX[column] = columnOffset;
    mpProperties[column] = pProperties;
}

/**
 * Destroy the item.
 */
ColumnTextMenuItem::~ColumnTextMenuItem()
{
}

/**
 * Draw every column, and blinking arrows around the second one while the item
 * is highlighted.
 */
void ColumnTextMenuItem::draw()
{
    for (Sint32 i = 0; i < mNumColumns; i++)
    {
        TextMenuProperties *properties = TheProperties;
        if (mpProperties[i]) properties = mpProperties[i];
        properties->TheFont.JustY = JUST_CENTER;
        properties->TheFont.Scale = properties->NormalScale;
        if (!Selectable)
        {
            properties->TheFont.R = properties->GrayR;
            properties->TheFont.G = properties->GrayG;
            properties->TheFont.B = properties->GrayB;
        }
        else if (!Highlighted)
        {
            properties->TheFont.R = properties->NormalR;
            properties->TheFont.G = properties->NormalG;
            properties->TheFont.B = properties->NormalB;
        }
        else
        {
            if (UsePulse)
                properties->TheFont.Scale = Blend(properties->NormalScale, properties->BigScale, PulseCounter, PulseFrames);
            else
                properties->TheFont.Scale = properties->BigScale;
            properties->TheFont.R = properties->SelectedR;
            properties->TheFont.G = properties->SelectedG;
            properties->TheFont.B = properties->SelectedB;
        }
        if (TheProperties->TheFont.JustX == JUST_CENTER)
        {
            properties->TheFont.draw(mOffsetX[i] + X + (properties->TheFont.width(mpText[i]) >> 1), Y + (H >> 1), mpText[i], 0);
        }
        else
        {
            properties->TheFont.draw(mOffsetX[i] + X, Y + (H >> 1), mpText[i], 0);
        }
    }
    if (PulseCounter > 0) PulseCounter--;
    if (Highlighted && Xblanks % ArrowBlinkPeriod > ArrowBlinkPeriod / 2)
    {
        TextMenuProperties *properties = TheProperties;
        if (mpProperties[1]) properties = mpProperties[1];
        Sint32 space = 10;
        if (mpLeftArrow)
        {
            if (properties->TheFont.JustX == JUST_CENTER)
            {
                mpLeftArrow->draw(mOffsetX[1] + X - ((properties->TheFont.width(mpText[1]) >> 1) + space), Y + H / 2, 0);
            }
            else
            {
                mpLeftArrow->draw(mOffsetX[1] + X - space, Y + H / 2, 0);
            }
        }
        if (mpRightArrow)
        {
            if (properties->TheFont.JustX == JUST_CENTER)
            {
                mpRightArrow->draw(X + mOffsetX[1] + ((properties->TheFont.width(mpText[1]) >> 1) + space), Y + H / 2, 0);
            }
            else
            {
                mpRightArrow->draw(X + mOffsetX[1] + (properties->TheFont.width(mpText[1]) + space), Y + H / 2, 0);
            }
        }
    }
}

/**
 * Build an item with a number.
 *
 * @param id               Identifier of the item.
 * @param text             Text left of the number.
 * @param value            Number to start with.
 * @param minimum          Lowest number.
 * @param maximum          Highest number.
 * @param x                Place of the number within the item.
 * @param properties       Font and colors of the text.
 * @param valueProperties  Font and colors of the number.
 * @param leftArrow        Arrow left of the number, or 0.
 * @param rightArrow       Arrow right of the number, or 0.
 */
NumberMenuItem::NumberMenuItem(Sint32 id, const char *text, Sint32 value, Sint32 minimum, Sint32 maximum, Sint32 x, TextMenuProperties &properties,
                               TextMenuProperties *valueProperties, Sprite2 *leftArrow, Sprite2 *rightArrow)
    : ColumnTextMenuItem(id, text, properties, 2, leftArrow, rightArrow)
{
    char number[32];

    mMinVal = minimum;
    mMaxVal = maximum;
    mVal = value;
    sprintf(number, "%d", value);
    mpProperties[1] = valueProperties;
    mOffsetX[1] = x;
    setText(number, 1, x, valueProperties);
    mLeftRepeat = FirstRepeatDelay;
    mRightRepeat = FirstRepeatDelay;
}

/** Destroy the item. */
NumberMenuItem::~NumberMenuItem()
{
}

/** Return the number. */
Sint32 NumberMenuItem::getValue()
{
    return mVal;
}

/** Go on lowering or raising the number of the highlighted item while left or right is held down. */
void NumberMenuItem::updateRepeat()
{
    char number[32];

    if (Highlighted)
    {
        if (Pad[0].Left.Pressed)
        {
            if (--mLeftRepeat < 0)
            {
                mLeftRepeat = RepeatDelay;
                mVal--;
            }
        }
        else
        {
            mLeftRepeat = FirstRepeatDelay;
        }
        if (Pad[0].Right.Pressed)
        {
            if (--mRightRepeat < 0)
            {
                mRightRepeat = RepeatDelay;
                mVal++;
            }
        }
        else
        {
            mRightRepeat = FirstRepeatDelay;
        }
        if (mVal < mMinVal) mVal = mMinVal;
        if (mVal > mMaxVal) mVal = mMaxVal;
        sprintf(number, "%d", mVal);
        setText(number, 1, mOffsetX[1], mpProperties[1]);
    }
}

/** Lower or raise the number with left and right, within its limits. */
void NumberMenuItem::processPress(Sint32 press)
{
    char number[32];

    if (press == PressLeft)
    {
        mLeftRepeat = FirstRepeatDelay;
        mVal--;
    }
    if (press == PressRight)
    {
        mRightRepeat = FirstRepeatDelay;
        mVal++;
    }
    if (mVal < mMinVal) mVal = mMinVal;
    if (mVal > mMaxVal) mVal = mMaxVal;
    sprintf(number, "%d", mVal);
    setText(number, 1, mOffsetX[1], mpProperties[1]);
}

/**
 * Construct a bar of lights.
 *
 * @param id  Not used.
 * @param pDotsSprite  Picture of all the lights, 12 pixels each.
 * @param value  Lights that are on.
 * @param max_value  Lights on the whole bar.
 */
LightBar::LightBar(Sint32 id, Sprite2 *pDotsSprite, Sint32 value, Sint32 max_value)
{
    mVal = value;
    mMinVal = value;
    mpDots = pDotsSprite;
    mMaxVal = max_value;
    pDotsSprite->Shaded = 1;
    mFlash = PIP_FLASH_TIME;
}

/**
 * Draw the bar in three parts: the lights that stay on, the ones added since
 * in a color that comes and goes, and the rest dark.
 *
 * What is added last is drawn first, so each clipping box is for the picture
 * that is added before it.
 *
 * @param x  Left edge in screen pixels.
 * @param y  Center line in screen pixels.
 */
void LightBar::draw(Sint32 x, Sint32 y)
{
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
    mpDots->R = mpDots->G = mpDots->B = 128;
    mpDots->draw(x, y, 0);
    SetClippingBox2(x, 0, mMinVal * PIP_WIDTH, SCREENHEIGHT, 0);
    Sint32 shade = mFlash > PIP_FLASH_TIME / 2 ? PIP_FLASH_TIME - mFlash : mFlash;
    mpDots->R = mpDots->G = mpDots->B = Blend(64, 128, shade, PIP_FLASH_TIME / 2);
    mpDots->draw(x, y, 0);
    SetClippingBox2(mMinVal * PIP_WIDTH + x, 0, (mVal - mMinVal) * PIP_WIDTH, SCREENHEIGHT, 0);
    mpDots->R = mpDots->G = mpDots->B = 32;
    mpDots->draw(x, y, 0);
    SetClippingBox2(mVal * PIP_WIDTH + x, 0, (mMaxVal - mVal) * PIP_WIDTH, SCREENHEIGHT, 0);
    if (--mFlash <= 0) mFlash = PIP_FLASH_TIME;
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
}

/**
 * Set how many lights are on.
 *
 * @param min_value  Lights that stay on.
 * @param value  Lights that are on, at least the minimum.
 */
void LightBar::setValues(Sint32 min_value, Sint32 value)
{
    mVal = value;
    mMinVal = min_value;
    if (mVal < mMinVal) mVal = mMinVal;
}

/**
 * Construct the item for one skill.
 *
 * @param id  Skill the item buys and sells, also its identifier in the menu.
 * @param text  Name of the skill.
 * @param properties  Shared font and styling properties.
 * @param pDotsSprite  Picture of the ten lights of the bar.
 * @param value  Points the skater has in the skill.
 * @param pLeftArrow  Arrow drawn left of the bar, or 0 for none.
 * @param pRightArrow  Arrow drawn right of the bar, or 0 for none.
 */
StatsMenuItem::StatsMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, Sprite2 *pDotsSprite, Sint32 value, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : LightBar(id, pDotsSprite, value, 10), TextMenuItem(id, text, properties)
{
    mpLeftArrow = pLeftArrow;
    mpRightArrow = pRightArrow;
}

/** Destroy the item with its bar and its text. */
StatsMenuItem::~StatsMenuItem()
{
}

/**
 * Allocate zeroed storage for an item.
 *
 * @param size  Size of the item.
 * @return The storage, or 0 when there is none left.
 */
void *StatsMenuItem::operator new(Uint32 size) throw()
{
    return CClass::operator new(size);
}

/**
 * Release the item's storage.
 *
 * @param storage  Storage of the item.
 */
void StatsMenuItem::operator delete(void *storage)
{
    CClass::operator delete(storage);
}

/**
 * Show a new number of points; the skill cannot be lowered below it. The name
 * of this function is a best guess.
 *
 * @param value  Points of the skill.
 */
void StatsMenuItem::setValue(Sint32 value)
{
    setValues(value, value);
}

/**
 * Draw the skill's name, its bar, and blinking arrows around the bar while the
 * item is highlighted. The bar counts mFlash down as well, so here everything
 * flashes twice as fast.
 */
void StatsMenuItem::draw()
{
    LightBar::draw(TextMenuItem::X + PIP_OFFSET_X, TextMenuItem::Y + 2);
    TextMenuItem::draw();
    Sint32 x = TextMenuItem::X + PIP_OFFSET_X;
    if (Highlighted && mFlash > PIP_FLASH_TIME / 2)
    {
        if (mpLeftArrow) mpLeftArrow->draw(x - 6, Y + H / 2, 0);
        if (mpRightArrow) mpRightArrow->draw(x + mMaxVal * PIP_WIDTH + 6, Y + H / 2, 0);
    }
    if (--mFlash <= 0) mFlash = PIP_FLASH_TIME;
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
}

/**
 * Sell a point of the skill on a left press and buy one on a right press.
 *
 * A point the skater had before cannot be sold; a buzzer sounds then, and when
 * a point cannot be bought.
 *
 * @param press  Press code from Menu_GetPress; up and down are ignored.
 */
void StatsMenuItem::processPress(Sint32 press)
{
    if (press == PressLeft)
    {
        if (mVal > mMinVal)
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            Career_SellPoint(ID);
            mVal--;
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }
    if (press == PressRight)
    {
        if (Career_BuyPoint(ID, Career_GetPointCost()))
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            mVal++;
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }
}

/**
 * Construct a title, which cannot be selected.
 *
 * @param id  Identifier stored in ID; TextMenuWrapper passes a negative one.
 * @param text  Label displayed by the title.
 * @param properties  Shared font and styling properties.
 * @param spaceBelow  Leave half a line free under the title.
 */
TitleMenuItem::TitleMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, bool spaceBelow) : TextMenuItem(id, text, properties)
{
    Selectable = false;
    TextH = H;
    if (spaceBelow) H += H >> 1;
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
        TheProperties->TheFont.draw(X + (W >> 1), Y + (TextH >> 1), Text, 0);
    }
    else
    {
        TheProperties->TheFont.draw(X, Y + (TextH >> 1), Text, 0);
    }
}

/**
 * Build an item that cycles through several texts.
 *
 * @param id           Identifier of the item.
 * @param properties   Font and colors of the texts.
 * @param option       The item's label and its choices.
 * @param num_options  Number of texts, with the label.
 * @param first        Number of the choice it starts with, from 1.
 */
SelectMenuItem::SelectMenuItem(Sint32 id, TextMenuProperties &properties, const char **option, Sint32 num_options, Sint32 first) : VMenuItem(id)
{
    NumOptions = num_options;
    for (Sint32 i = 0; i < NumOptions; i++)
    {
        strcpy(Option[i], option[i]);
        if (i < NumOptions - 1)
        {
            // Leave a space before the next text.
            Sint32 length = 0;
            while (Option[i][length])
                length++;
            Option[i][length] = ' ';
            Option[i][length + 1] = 0;
        }
    }
    Selectable = true;
    Choosable = false;
    AmHighlighted = false;
    InternalState = first;
    TheProperties = &properties;
    properties.TheFont.Scale = properties.BigScale;
    W = 0;
    H = 0;
    for (Sint32 i = 0; i < NumOptions; i++)
    {
        W += TheProperties->TheFont.width(Option[i]);
        Sint32 height = TheProperties->TheFont.height(Option[i]);
        if (H < height) H = height;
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
 * Draw the texts from left to right on one line. The label and the chosen
 * text have the selected or the normal color, the others are gray, as is
 * everything while the item cannot be selected. A centered item is moved to
 * allow for its smaller size, also while it is highlighted and large: nothing
 * ever sets AmHighlighted, a mistake of the original.
 */
void SelectMenuItem::draw()
{
    TheProperties->TheFont.JustX = JUST_LEFT;
    TheProperties->TheFont.JustY = JUST_CENTER;
    if (Highlighted)
        TheProperties->TheFont.Scale = TheProperties->BigScale;
    else
        TheProperties->TheFont.Scale = TheProperties->NormalScale;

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
        if ((i == 0 || i == InternalState) && Selectable)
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
 * Go to the previous or the next text with left and right, skipping the label.
 *
 * @param press Press code from Menu_GetPress: left chooses the previous option
 *         and right the next; other codes are ignored.
 */
void SelectMenuItem::processPress(Sint32 press)
{
    if (press == PressLeft)
    {
        InternalState--;
        if (InternalState <= 0) InternalState = NumOptions - 1;
    }
    else if (press == PressRight)
    {
        InternalState++;
        if (InternalState >= NumOptions) InternalState = 1;
    }
}

/**
 * Darken the screen behind the menu if it is shaded.
 */
void BasicMenu::draw()
{
    if (Shaded) DrawTransparentBox2(X, Y - 2, W, H + 3, 60, 60, 60);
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
 * Highlight the first item that can be selected, or the first of all when none
 * can.
 */
void BasicMenu::resetMenu()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (Item[i] && Item[i]->Selectable)
        {
            setHighlighted(Item[i]->ID);
            return;
        }
    }
    setHighlighted(Item[0]->ID);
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
 * @param doPulseEffect  Show a newly highlighted item large and let it shrink back.
 */
VerticalMenu2::VerticalMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 just_y, Sint32 spacing, bool doPulseEffect)
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        Item[i] = 0;
    }
    H = h;
    JustX = just_x;
    JustY = just_y;
    Spacing = spacing;
    HighestSlot = 0;
    X = x;
    Y = y;
    W = w;
    RightArrow = 0;
    LeftArrow = 0;
    ArrowSpace = 0;
    Selected = 0;
    Shaded = false;
    UsePulse = doPulseEffect;
}

/**
 * Destroy a vertical menu.
 */
VerticalMenu2::~VerticalMenu2()
{
}

/**
 * Shrink the menu to its items, lay them out top to bottom and highlight the
 * selected one. When that one cannot be selected, the selection first moves on
 * by one item, whether or not the next can be.
 */
void VerticalMenu2::activate()
{
    Sint32 total_h = 0;
    Sint32 width = 0;
    for (Sint32 i = 0; i < HighestSlot; i++)
    {
        if (Item[i]->W > width) width = Item[i]->W;
        total_h += Item[i]->H + Spacing;
    }
    Sint32 y;
    if (JustY == JUST_CENTER)
    {
        y = Y + ((H - total_h) >> 1);
        H = total_h;
        Y = y;
    }
    else
    {
        y = Y;
        H = total_h;
    }
    if (JustX == JUST_CENTER)
    {
        X = X + (W >> 1) - (width >> 1);
        W = width;
    }
    else
    {
        W = width;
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
        Item[i]->UsePulse = UsePulse;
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
        LeftArrow->draw(Item[Selected]->X - ArrowSpace, Item[Selected]->Y + (Item[Selected]->H >> 1), 0);
    }
    if (RightArrow)
    {
        RightArrow->draw(Item[Selected]->X + Item[Selected]->W + ArrowSpace, Item[Selected]->Y + (Item[Selected]->H >> 1), 0);
    }
    for (Sint32 i = MaxMenuItems - 1; i >= 0; i--)
    {
        if (Item[i]) Item[i]->draw();
    }
    BasicMenu::draw();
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
 * @param press  Press code from Menu_GetPress: left and right are passed to
 *               the selected item, up and down move the highlight.
 */
void VerticalMenu2::processPress(Sint32 press)
{
    if (press == PressLeft || press == PressRight)
    {
        Item[Selected]->processPress(press);
    }

    Item[Selected]->setHighlightState(0);
    Sint32 oldSelected = Selected;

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
    if (Selected != oldSelected) Item[Selected]->PulseCounter = PulseFrames;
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
 * @param x              Screen X of the visible rectangle's left edge.
 * @param y              Screen Y of the visible rectangle's top edge.
 * @param w              Width of the visible rectangle.
 * @param h              Height of the visible rectangle.
 * @param just_x         Item alignment: JUST_CENTER centers each item in the rectangle;
 *                       other values place items at the left edge, past the
 *                       arrow.
 * @param slide_amount   Pixels that the view scrolls in a frame.
 * @param spacing        Vertical gap between items.
 * @param doPulseEffect  Show a newly highlighted item large and let it shrink back.
 */
ScrollingMenu2::ScrollingMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 slide_amount, Sint32 spacing, bool doPulseEffect)
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        Item[i] = 0;
    }
    JustX = just_x;
    Spacing = spacing;
    ArrowSlide = slide_amount;
    UsePulse = doPulseEffect;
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
    DrawLines = false;
    Shaded = false;
    Fitted = false;
}

/**
 * Destroy a scrolling menu.
 */
ScrollingMenu2::~ScrollingMenu2()
{
}

/**
 * Lay out the entries top to bottom starting from the scroll position and
 * highlight the selected one. When that one cannot be selected, the selection
 * first moves on by one item, whether or not the next can be.
 *
 * The first time, let the menu end below the entry that reaches its height, so
 * that this one shows in full. The spaces between the entries are left out of the
 * sum.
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
        y += Item[i]->H + Spacing;
        Item[i]->UsePulse = UsePulse;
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
    if (!Fitted)
    {
        Sint32 height = 0;
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (Item[i])
            {
                height += Item[i]->H;
                if (height >= H)
                {
                    Bottom = H = height;
                    break;
                }
            }
        }
        Fitted = true;
    }
}

/**
 * Draw the arrows beside the selected item, vertically clamped to the menu
 * rectangle, then the items in and next to the menu, clipped to it.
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
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
    for (Sint32 i = MaxMenuItems - 1; i >= 0; i--)
    {
        if (Item[i] && Item[i]->Y <= Y + H && Item[i]->Y >= Y - H)
        {
            Item[i]->draw();
            if (DrawLines)
            {
                DrawColoredBox2(Item[i]->X, Item[i]->Y + Item[i]->H + 2, W, 1, 64, 64, 128);
            }
            SetClippingBox2(X, Y, W, H, 0);
        }
    }
    BasicMenu::draw();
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
    Sint32 oldSelected = Selected;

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
    if (Selected != oldSelected) Item[Selected]->PulseCounter = PulseFrames;
}

/**
 * Append an item and record its scroll offset: the total height of the items
 * before it and the gaps between them.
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
        RY[HighestSlot] = RY[HighestSlot - 1] + Item[HighestSlot - 1]->H + Spacing;
    }
    HighestSlot++;
}

/**
 * Construct an empty menu with items in rows and columns.
 *
 * @param x  Screen X the grid is centered on.
 * @param y  Screen Y the grid is centered on.
 * @param numColumns  Items in a row.
 * @param numRows  Number of rows.
 * @param spacingX  Gap between columns.
 * @param spacingY  Gap between rows.
 * @param doPulseEffect  Show a newly highlighted item large and let it shrink back.
 */
GridMenu::GridMenu(Sint32 x, Sint32 y, Sint32 numColumns, Sint32 numRows, Sint32 spacingX, Sint32 spacingY, bool doPulseEffect)
{
    X = x;
    Y = y;
    mNumColumns = numColumns;
    HighestSlot = 0;
    SelectedX = 0;
    SelectedY = 0;
    mNumRows = numRows;
    SpacingX = spacingX;
    SpacingY = spacingY;
    Sint32 size = numRows * numColumns;
    pItem = (VMenuItem **)Mem_New(size * sizeof(VMenuItem *), SMALLHEAP, 1);
    for (Sint32 i = 0; i < size; i++)
    {
        pItem[i] = 0;
    }
    JustX = JUST_CENTER;
    JustY = JUST_CENTER;
    UsePulse = doPulseEffect;
}

/**
 * Release the list of items; the items themselves stay.
 */
GridMenu::~GridMenu()
{
    Mem_Delete(pItem);
}

/**
 * Lay out the items, each row as high as its first item and each column as wide
 * as its first, and highlight the selected one, or the next that can be selected.
 */
void GridMenu::activate()
{
    Sint32 height = 0;
    for (Sint32 row = 0; row < mNumRows; row++)
    {
        if (pItem[row * mNumColumns]) height += pItem[row * mNumColumns]->H + SpacingY;
    }
    height -= SpacingY;
    Sint32 width = 0;
    for (Sint32 column = 0; column < mNumColumns; column++)
    {
        if (pItem[column]) width += pItem[column]->W + SpacingX;
    }
    width -= SpacingX;
    Sint32 y;
    if (JustY == JUST_CENTER)
        y = Y - (height >> 1);
    else
        y = Y;
    Sint32 left;
    if (JustX == JUST_CENTER)
        left = X - (width >> 1);
    else
        left = X;
    for (Sint32 row = 0; row < mNumRows; row++)
    {
        Sint32 x = left;
        for (Sint32 column = 0; column < mNumColumns; column++)
        {
            VMenuItem *item = pItem[row * mNumColumns + column];
            if (item)
            {
                if (item->JustX == JUST_CENTER)
                    item->setXY(x - (item->W >> 1), y);
                else
                    item->setXY(x - item->W / 2 + pItem[column]->W / 2, y);
                x += pItem[column]->W + SpacingX;
                pItem[row * mNumColumns + column]->UsePulse = UsePulse;
            }
        }
        if (pItem[row * mNumColumns]) y += pItem[row * mNumColumns]->H + SpacingY;
    }
    Sint32 selected = SelectedY * mNumColumns + SelectedX;
    while (!pItem[selected]->Selectable)
    {
        selected++;
        if (selected >= mNumRows * mNumColumns) selected = 0;
    }
    pItem[selected]->setHighlightState(1);
}

/**
 * Draw every item and darken the whole screen behind them.
 */
void GridMenu::draw()
{
    for (Sint32 i = mNumRows * mNumColumns - 1; i >= 0; i--)
    {
        if (pItem[i]) pItem[i]->draw();
    }
    DrawTransparentBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 8, 8, 8);
}

/**
 * Move the highlight one item in a direction, past empty places and around the
 * edges.
 *
 * @param press  Press code from Menu_GetPress.
 */
void GridMenu::processPress(Sint32 press)
{
    Sint32 selected = SelectedY * mNumColumns + SelectedX;
    pItem[selected]->setHighlightState(0);
    Sint32 oldSelected = selected;
    do
    {
        switch (press)
        {
        case PressLeft:
            SelectedX--;
            if (SelectedX < 0) SelectedX = mNumColumns - 1;
            break;
        case PressRight:
            SelectedX++;
            if (SelectedX >= mNumColumns) SelectedX = 0;
            break;
        case PressUp:
            SelectedY--;
            if (SelectedY < 0) SelectedY = mNumRows - 1;
            break;
        case PressDown:
            SelectedY++;
            if (SelectedY >= mNumRows) SelectedY = 0;
            break;
        }
        selected = SelectedY * mNumColumns + SelectedX;
    } while (!pItem[selected]);
    pItem[selected]->setHighlightState(1);
    if (selected != oldSelected) pItem[selected]->PulseCounter = PulseFrames;
}

/**
 * Put an item in the next free place, row by row.
 *
 * @param item  Item to add.
 */
void GridMenu::addItem(VMenuItem *item)
{
    pItem[HighestSlot] = item;
    HighestSlot++;
}

/**
 * Return the identifier of the highlighted item.
 *
 * @return Identifier of the highlighted item, or NoMenuItem.
 */
Sint32 GridMenu::getHighlighted()
{
    for (Sint32 i = 0; i < mNumRows * mNumColumns; i++)
    {
        if (pItem[i] && pItem[i]->Highlighted) return pItem[i]->ID;
    }
    return NoMenuItem;
}

/**
 * Clear the current highlight, then select and highlight the first item whose
 * identifier matches. There has to be one.
 *
 * @param id  Item identifier to select.
 */
void GridMenu::setHighlighted(Sint32 id)
{
    pItem[SelectedY * mNumColumns + SelectedX]->setHighlightState(0);
    Sint32 i;
    for (i = 0; i < mNumRows * mNumColumns; i++)
    {
        if (pItem[i] && pItem[i]->ID == id) break;
    }
    SelectedX = i % mNumColumns;
    SelectedY = i / mNumColumns;
    pItem[i]->setHighlightState(1);
}

/** Pixels from one letter of a name to the next. */
enum { LetterSpace = 20 };

/**
 * Build the on-screen keyboard: the letters, the keys asked for, and one key
 * each to delete a letter and to end.
 *
 * @param font  Font of the name and the keys.
 * @param maxLength  Letters a name can have.
 * @param x  Screen X the name is centered on.
 * @param y  Screen Y of the name.
 * @param gridX  Screen X the keys are centered on.
 * @param gridY  Screen Y the keys are centered on.
 * @param minLength  Letters a name must have before it can be entered.
 * @param space  Add a key for a space.
 * @param digits  Add the ten digits.
 */
NameControl::NameControl(Font *font, Sint32 maxLength, Sint32 x, Sint32 y, Sint32 gridX, Sint32 gridY, Sint32 minLength, bool space, bool digits)
{
    mNamePosX = x;
    mpFont = font;
    mNumChars = maxLength + 1;
    mNamePosY = y;
    MinLength = minLength;
    strcpy(mNameSelected, "EMPTY");
    mCursorPos = 0;
    for (Sint32 i = 0; i < NAMECONTROL_MAXALPHABET; i++)
    {
        mpAlphabetItem[i] = 0;
    }
    mProps = new TextMenuProperties;
    mProps->TheFont = *mpFont;
    mProps->TheFont.JustX = JUST_LEFT;
    mProps->TheFont.Scale = NormalTextScale;
    mProps->BigScale = LargeTextScale;
    mProps->NormalScale = NormalTextScale;
    mpGridMenu = new GridMenu(gridX, gridY, 8, 5, 40, 8, true);
    Sint32 numKeys = 0;
    TextMenuItem *key;
    char text[8];
    text[1] = 0;
    for (Sint32 i = 0; i < 26; i++)
    {
        text[0] = 'A' + i;
        key = mpAlphabetItem[numKeys] = new TextMenuItem('A' + i, text, *mProps);
        numKeys++;
        mpGridMenu->addItem(key);
    }
    if (digits)
    {
        for (Sint32 i = 0; i < 10; i++)
        {
            text[0] = '0' + i;
            key = mpAlphabetItem[numKeys] = new TextMenuItem('0' + i, text, *mProps);
            numKeys++;
            mpGridMenu->addItem(key);
        }
    }
    if (space)
    {
        strcpy(text, "SPC");
        key = mpAlphabetItem[numKeys] = new TextMenuItem(NAMECONTROL_SPACE_ID, text, *mProps);
        numKeys++;
        mpGridMenu->addItem(key);
    }
    strcpy(text, "DEL");
    key = mpAlphabetItem[numKeys] = new TextMenuItem(NAMECONTROL_DEL_ID, text, *mProps);
    numKeys++;
    mpGridMenu->addItem(key);
    strcpy(text, "END");
    key = mpAlphabetItem[numKeys] = new TextMenuItem(NAMECONTROL_END_ID, text, *mProps);
    numKeys++;
    mpGridMenu->addItem(key);
    mpGridMenu->activate();
    SetDefaultName("EMPTY");
    SetHelpText("", mNamePosX, mNamePosY - 15);
    BlinkTime = 0;
}

/**
 * Release the keys, their styling and the grid.
 */
NameControl::~NameControl()
{
    delete mProps;
    for (Sint32 i = 0; i < NAMECONTROL_MAXALPHABET; i++)
    {
        delete mpAlphabetItem[i];
    }
    delete mpGridMenu;
}

/**
 * Return the name as entered so far.
 *
 * @return The name, kept in this object.
 */
char *NameControl::GetName()
{
    return mNameSelected;
}

/**
 * Start from a name, with the end key highlighted. The cursor is behind the
 * name, or on its last letter when the name is as long as it can be.
 *
 * @param pName  Name to start from.
 */
void NameControl::SetDefaultName(const char *pName)
{
    strcpy(mNameSelected, pName);
    mpGridMenu->setHighlighted(NAMECONTROL_END_ID);
    mCursorPos = strlen(pName);
    if (mCursorPos >= mNumChars - 1) mCursorPos = mNumChars - 2;
}

/**
 * Set the line of text shown with the name.
 *
 * @param pText  Text to show, copied into this object.
 * @param x  Screen X of the text.
 * @param y  Screen Y of the text.
 */
void NameControl::SetHelpText(const char *pText, Sint32 x, Sint32 y)
{
    strcpy(mHelpText, pText);
    mHelpPosX = x;
    mHelpPosY = y;
}

/**
 * Draw the help text, the letters of the name over their underlines, the one
 * at the cursor blinking, and the keys.
 */
void NameControl::draw()
{
    if (++BlinkTime > CursorBlinkFrames) BlinkTime = 0;
    bool showCursor = BlinkTime > CursorBlinkFrames / 2;
    mpFont->draw(mHelpPosX, mHelpPosY, mHelpText, 0);
    Sint32 width = LetterSpace * (mNumChars - 2);
    for (Sint32 i = 0; i < mNumChars - 1; i++)
    {
        char text[2];
        text[0] = mNameSelected[i];
        text[1] = 0;
        if (i <= mCursorPos)
        {
            mpFont->draw(mNamePosX - width / 2 + i * LetterSpace, mNamePosY, text, 0);
        }
        text[0] = '-';
        if (i != mCursorPos || showCursor)
        {
            mpFont->draw(mNamePosX - width / 2 + i * LetterSpace, mNamePosY + 10, text, 0);
        }
    }
    mpGridMenu->draw();
}

/**
 * Move over the keys, or use the highlighted one when X is pressed.
 *
 * The end key works once the name has its least number of letters and one that
 * is not a space. It is meant to remove the spaces behind it, but does not. The
 * delete key needs a letter to remove, and the others need room for one more. A
 * buzzer sounds when a key does not work. Left and right make a sound when the
 * trigger of the first pad is still there. Triangle cancels.
 *
 * @param press  Press code from Menu_GetPress.
 * @return NAME_ENTERED or NAME_CANCELED when the player is done, else
 *         NAME_EDITING.
 */
Sint32 NameControl::processPress(Sint32 press)
{
    if (Pad[0].Left.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    if (Pad[0].Right.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    mpGridMenu->processPress(press);
    if (Pad[0].X.Triggered)
    {
        Pad[0].X.Triggered = 0;
        bool canPress;
        switch (mpGridMenu->getHighlighted())
        {
        case NAMECONTROL_END_ID:
            canPress = false;
            for (Sint32 i = 0; i < mCursorPos; i++)
            {
                if (mNameSelected[i] != ' ')
                {
                    canPress = true;
                    break;
                }
            }
            if (canPress) canPress = mCursorPos >= MinLength;
            break;
        case NAMECONTROL_DEL_ID: canPress = mCursorPos != 0; break;
        case NAMECONTROL_SPACE_ID:
        default: canPress = mCursorPos < mNumChars - 1; break;
        }
        if (!canPress)
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            return NAME_EDITING;
        }
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        switch (mpGridMenu->getHighlighted())
        {
        case NAMECONTROL_END_ID:
            // A mistake: this starts behind the name, in mCursorPos, and so ends
            // without removing a space.
            for (Sint32 i = sizeof(mNameSelected); i >= 0; i--)
            {
                if (mNameSelected[i] != ' ') break;
                mNameSelected[i] = 0;
            }
            printf("Name selected = [%s]\n", mNameSelected);
            return NAME_ENTERED;
        case NAMECONTROL_DEL_ID:
            if (mCursorPos > 0) mCursorPos--;
            mNameSelected[mCursorPos] = 0;
            break;
        case NAMECONTROL_SPACE_ID:
        default:
            mNameSelected[mCursorPos] = mpGridMenu->getHighlighted();
            if (mpGridMenu->getHighlighted() == NAMECONTROL_SPACE_ID) mNameSelected[mCursorPos] = ' ';
            mCursorPos++;
            mNameSelected[mCursorPos] = 0;
            break;
        }
    }
    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        return NAME_CANCELED;
    }
    return NAME_EDITING;
}

/**
 * Builds a text-menu wrapper, its menu container, and all supplied entries,
 * then highlights the first entry that is no title and activates the menu.
 *
 * The vertical layout fills the screen; the scrolling layout shows a band
 * 120 pixels high that starts 60 pixels down. The ingame1.fnt font is drawn at
 * larger scales than other fonts.
 *
 * @param string_list         Text for each menu entry.
 * @param id_list             Identifier for each entry; a negative one makes
 *                            the entry a title, and MenuTitleId leaves half a
 *                            line free under it.
 * @param num_items           Number of entries to create.
 * @param font_name           Name of a registered font; the menu draws with a
 *                            copy of it.
 * @param use_scrolling_menu  Selects the scrolling rather than vertical layout.
 */
TextMenuWrapper::TextMenuWrapper(char *const *string_list, Sint32 *id_list, Sint32 num_items, char *font_name, bool use_scrolling_menu)
{
    if (use_scrolling_menu)
    {
        Menu = new ScrollingMenu2(80, 60, 352, 120, JUST_CENTER, 4, 0, false);
        Menu->Shaded = true;
    }
    else
    {
        Menu = new VerticalMenu2(0, 0, SCREENWIDTH, 256, JUST_CENTER, JUST_CENTER, 4, false);
        Menu->Shaded = true;
    }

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
        if (id_list[i] < 0)
        {
            bool spaceBelow = id_list[i] == MenuTitleId;
            ItemList[i] = new TitleMenuItem(id_list[i], string_list[i], Props, spaceBelow);
        }
        else
        {
            ItemList[i] = new TextMenuItem(id_list[i], string_list[i], Props);
        }
        Menu->addItem(ItemList[i]);
    }
    for (Sint32 i = 0; i < NumItems; i++)
    {
        if (id_list[i] >= 0)
        {
            Menu->setHighlighted(id_list[i]);
            break;
        }
    }
    PadNumber = 0;
    Menu->activate();
}

/**
 * Destroy every item and the menu itself.
 */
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
    Sint32 press = Menu_GetPress(PadNumber);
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
    if (Pad[PadNumber].Start.Triggered || Pad[PadNumber].X.Triggered)
    {
        Pad[PadNumber].Start.Triggered = 0;
        Pad[PadNumber].X.Triggered = 0;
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
    if (Pad[PadNumber].Triangle.Triggered)
    {
        Pad[PadNumber].Triangle.Triggered = 0;
        HighlightedId = NoMenuItem;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        return true;
    }
    return false;
}
