// DIALOGBOX.cpp -- Boxes with a message, and with a question to answer yes or no,
// and the menu item that picks a color

#include <STRINGS.H>
#include <STDIO.H>
#include "DIALOGBOX.h"
#include "DBAPI.h"
#include "COLORMENUITEM.h"
#include "CREATE_COLOR.h"
#include "MENU.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "PAD.h"

/** Widest line of a text box, in pixels. */
static const Sint32 MaxLineWidth = 480;

/** Frames of one blink of the arrows. */
static const Sint32 ArrowBlinkFrames = 30;

/**
 * Construct a box of text.
 *
 * @param font  Font to draw with.
 * @param text  Text to break into lines.
 * @param x  Center of the lines in screen pixels.
 * @param y  Height of the last line in screen pixels.
 */
TextBox::TextBox(Font *font, const char *text, Sint32 x, Sint32 y)
{
    mpFont = font;
    NumLines = 0;
    mX = x;
    mY = y;
    setText(text);
}

/**
 * Destroy a box of text.
 */
TextBox::~TextBox()
{
}

/**
 * Draw the lines. The last one is at the box's height, the others are above it.
 */
void TextBox::draw()
{
    Sint32 lineHeight = 15;
    for (Sint32 i = 0; i < NumLines; i++)
        mpFont->draw(mX, mY - lineHeight * (NumLines - i - 1), mpText[i], 0);
}

/**
 * Copy the next word of a text. An ampersand ends a word too, and stays.
 *
 * @param text  Text to read.
 * @param word  Receives the word.
 * @return The text behind the word and its space.
 */
static const char *NextWord(const char *text, char *word)
{
    while (*text && *text != ' ' && *text != '&')
        *word++ = *text++;
    if (*text == ' ') text++;
    *word = 0;
    return text;
}

/**
 * Break a text into lines that fit the screen. An ampersand starts a new line.
 * Nothing checks that the text takes no more than MaxTextBoxLines, and a single
 * word that is too wide would never end.
 *
 * @param text  Text to break.
 */
void TextBox::setText(const char *text)
{
    char line[TextBoxLineSize];
    char word[TextBoxLineSize];
    NumLines = 0;
    const char *rest = text;
    for (Sint32 i = 0; i < MaxTextBoxLines; i++)
        strcpy(mpText[i], "");
    do
    {
        const char *next = NextWord(rest, word);
        bool lineHasText = strcmp(mpText[NumLines], "") != 0;
        sprintf(line, "%s%s%s", mpText[NumLines], lineHasText ? " " : "", word);
        if (mpFont->width(line) > MaxLineWidth)
        {
            // The word is tried again on the next line.
            NumLines++;
        }
        else
        {
            strcpy(mpText[NumLines], line);
            rest = next;
        }
        if (*rest == '&')
        {
            rest++;
            NumLines++;
        }
    } while (*rest);
    NumLines++;
}

/**
 * Construct a question with the answer no chosen.
 *
 * @param pFont  Font to draw with.
 * @param pText  The question.
 * @param x  Center of the lines in screen pixels.
 * @param y  Height of the last line of the question in screen pixels.
 */
DialogBox::DialogBox(Font *pFont, const char *pText, Sint32 x, Sint32 y) : TextBox(pFont, pText, x, y)
{
    mpProps = new TextMenuProperties();
    mpProps->TheFont = *pFont;
    mpProps->TheFont.Scale = NormalTextScale;
    mpProps->BigScale = LargeTextScale;
    mpProps->NormalScale = NormalTextScale;
    mpYesNoMenu = new VerticalMenu2(0, y + 20, SCREENWIDTH, y + 60, JUST_CENTER, JUST_TOP, 3, true);
    Yes = new TextMenuItem(1, GameText.pYes, *mpProps);
    No = new TextMenuItem(0, GameText.pNo, *mpProps);
    mpYesNoMenu->addItem(Yes);
    mpYesNoMenu->addItem(No);
    mpYesNoMenu->activate();
    setDefault(false);
}

/**
 * Destroy the menu and its answers.
 */
DialogBox::~DialogBox()
{
    delete Yes;
    delete No;
    delete mpYesNoMenu;
    delete mpProps;
}

/**
 * Choose the answer the box starts with.
 *
 * @param yes  Start on yes.
 */
void DialogBox::setDefault(bool yes)
{
    mpYesNoMenu->setHighlighted(yes);
}

/**
 * Draw the question and its answers.
 */
void DialogBox::draw()
{
    mpYesNoMenu->draw();
    TextBox::draw();
}

/**
 * Animate the menu.
 */
void DialogBox::update()
{
    mpYesNoMenu->update();
}

/**
 * Move between the answers, or take one. Triangle answers no.
 *
 * @param press  Direction pressed.
 * @param pad  Pad that may answer, or BothPads.
 * @return An EDialogAnswer.
 */
Sint32 DialogBox::processPress(Sint32 press, Sint32 pad)
{
    mpYesNoMenu->processPress(press);
    Sint32 first;
    Sint32 last;
    if (pad == BothPads)
    {
        first = 0;
        last = 1;
    }
    else
    {
        first = pad;
        last = pad;
    }
    for (Sint32 i = first; i <= last; i++)
    {
        if (Pad[i].X.Triggered)
        {
            Pad[i].X.Triggered = 0;
            if (mpYesNoMenu->getHighlighted() != 0) return DIALOG_YES;
            return DIALOG_NO;
        }
        if (Pad[i].Triangle.Triggered)
        {
            Pad[i].Triangle.Triggered = 0;
            return DIALOG_NO;
        }
    }
    return DIALOG_WAITING;
}

/**
 * Build an item that offers a choice of colors.
 *
 * @param id               Identifier of the item.
 * @param text             Text left of the bar.
 * @param properties       Font and colors of the text.
 * @param colorTable       Colors to choose from; the first is the base color.
 * @param numTableEntries  Number of colors.
 * @param pLeftArrow       Arrow left of the bar, or 0.
 * @param pRightArrow      Arrow right of the bar, or 0.
 */
ColorMenuItem::ColorMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, SSwatchColor *colorTable, Sint32 numTableEntries, Sprite2 *pLeftArrow,
                             Sprite2 *pRightArrow)
    : TextMenuItem(id, text, properties)
{
    for (Sint32 i = 0; i < BarCount; i++)
    {
        mR[i] = 255;
        mG[i] = 0;
        mB[i] = 255;
    }
    mSwatches = colorTable;
    mMaxVal = numTableEntries;
    mVal = 0;
    setRepresentativeHSV(0, SATURATION_FULL, SATURATION_FULL);
    mFlash = ArrowBlinkFrames;
    mpLeftArrow = pLeftArrow;
    mpRightArrow = pRightArrow;
}

/** Draw the bar, the text, and blinking arrows while the item is highlighted. */
void ColorMenuItem::draw()
{
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
    if (Selectable) DrawColoredBox2(X + 120, Y, 80, 8, mR[0], mG[0], mB[0]);
    TextMenuItem::draw();
    if (Highlighted && mFlash > ArrowBlinkFrames / 2)
    {
        if (mpLeftArrow) mpLeftArrow->draw(X + 114, Y + H / 2, 0);
        if (mpRightArrow) mpRightArrow->draw(X + 206, Y + H / 2, 0);
    }
    if (--mFlash <= 0) mFlash = ArrowBlinkFrames;
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
}

/** Set the hue that the first choice stands for, and the shading of all. */
void ColorMenuItem::setRepresentativeHSV(Sint32 hue, Sint32 saturation, Sint32 value)
{
    mRepresentativeH = hue;
    mRepresentativeS = saturation;
    mRepresentativeV = value;
    modify_representative_hsv(mVal, &mR[0], &mG[0], &mB[0]);
}

/**
 * Work out the color of one choice. Choice 0 is the base color. The others have
 * a hue of their own, and their saturation and value are scaled by the base
 * ones, where SATURATION_FULL stands for the whole. The value is then brought
 * down to 5/16.
 */
void ColorMenuItem::modify_representative_hsv(Sint32 color, Uint8 *r, Uint8 *g, Uint8 *b)
{
    Sint32 baseHue = mRepresentativeH;
    Sint32 s = mRepresentativeS << 20;
    Sint32 v = mRepresentativeV << 20;
    Sint32 hue = mSwatches[color].h;
    Sint32 saturation = mSwatches[color].s;
    Sint32 value = mSwatches[color].v;

    if (color == 0)
    {
        hue = baseHue;
        saturation = SATURATION_FULL;
        value = SATURATION_FULL;
    }
    Sint32 h = hue << 20;
    s = (s >> 10) * ((saturation << 20) / SATURATION_FULL >> 10) / SATURATION_FULL;
    v = (v >> 10) * ((value << 20) / SATURATION_FULL >> 10) / (4 * SATURATION_FULL);
    Create_HSV2RGB(h, s, v * 5 / 4, r, g, b);
}

/** Return the chosen color, or NoColorChange in each part for the base color. */
void ColorMenuItem::getColor(Sint32 *hue, Sint32 *saturation, Sint32 *value)
{
    if (mVal == 0)
    {
        *hue = NoColorChange;
        *saturation = NoColorChange;
        *value = NoColorChange;
    }
    else
    {
        *hue = mSwatches[mVal].h;
        *saturation = mSwatches[mVal].s;
        *value = mSwatches[mVal].v;
    }
}

/** Choose a color by its number. */
void ColorMenuItem::setVal(Sint32 choice)
{
    mVal = choice;
}

/** Return the number of the chosen color. */
Sint32 ColorMenuItem::getVal()
{
    return mVal;
}

/** Go to the previous or the next color with left and right. */
void ColorMenuItem::processPress(Sint32 press)
{
    if (press == PressLeft) mVal--;
    if (press == PressRight) mVal++;
    if (mVal < 0) mVal = mMaxVal - 1;
    if (mVal >= mMaxVal) mVal = 0;
}
