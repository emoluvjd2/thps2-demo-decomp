// DIALOGBOX.cpp -- The panel with a skater's cash and the price of the next skill point,
// boxes with a question to answer yes or no, and menu items with a choice of colors

#include <STRINGS.H>
#include <STDIO.H>
#include "LEVELUPWINDOW.h"
#include "DIALOGBOX.h"
#include "DBAPI.h"
#include "MENU.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "PAD.h"
#include "RFRONT.h"
#include "SFX.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CAREER.h"
#include "COLORMENUITEM.h"

/** Frames of one blink of the arrows. */
static const Sint32 ArrowBlinkFrames = 30;

/** Build the panel: cash, the price of a point and a frame. */
LevelUpWindow::LevelUpWindow(Font *pTitleFont, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    /** The first two places stay empty. */
    enum { ElementCount = 7 };
    ScreenElement *pElement[ElementCount];
    for (Sint32 i = 0; i < ElementCount; i++)
        pElement[i] = 0;

    mpCashItem = 0;
    mpNextPointItem = 0;

    Sint32 y = 23;
    pElement[2] = new TextScreenElement("Cash total", pTitleFont, 13, y, StartAtHome, StartAtHome);
    ScoreScreenElement *pCash = new ScoreScreenElement(0, pFont, 115, y);
    pElement[3] = pCash;
    mpCashItem = pCash;
    y += 12;
    pElement[4] = new TextScreenElement("Next point", pTitleFont, 13, y, StartAtHome, StartAtHome);
    ScoreScreenElement *pPrice = new ScoreScreenElement(0, pFont, 115, y);
    pElement[5] = pPrice;
    mpNextPointItem = pPrice;
    pElement[6] = new SpriteScreenElement("s2win6.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);

    for (Sint32 i = 0; i < ElementCount; i++)
    {
        if (pElement[i] != 0) addItem(pElement[i]);
    }

    SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        mInitialPoints[i] = pProgress->Stats[i];
    }
    mInitialCash = pProgress->Cash;
    refresh();
}

/** Delete the panel with its texts. */
LevelUpWindow::~LevelUpWindow()
{
}

/** Show the skater's cash, with the price of the next point below it. */
void LevelUpWindow::refresh()
{
    if (mpCashItem != 0) mpCashItem->setValue(Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater)->Cash);
    if (mpNextPointItem != 0) mpNextPointItem->setValue(Career_GetPointCost());
}

/** Give back the points bought since the window was opened, and their price. */
void LevelUpWindow::RestorePoints()
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        pProgress->Stats[i] = mInitialPoints[i];
    }
    pProgress->Cash = mInitialCash;
}

/**
 * Take the points of the skater's old style from the skills and give those of
 * the present style, both in the career and in the skills remembered here.
 * The skater editor does this for a new skater.
 */
void LevelUpWindow::ChangeStyle(Sint32 oldStyle)
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Uint8 *oldModifiers = StatModifiers[oldStyle];
    Uint8 *modifiers;

    if (SelectedSkater != SKATER_CUSTOM)
        modifiers = StatModifiers[Stats[SelectedSkater].Ability[SkaterStyleSlot]];
    else
        modifiers = StatModifiers[GCareer.CustomSkater[SelectedCustomSkater].Style];

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        pProgress->Stats[i] -= oldModifiers[i];
        mInitialPoints[i] -= oldModifiers[i];
        pProgress->Stats[i] += modifiers[i];
        mInitialPoints[i] += modifiers[i];
    }
}

/** Test whether points were bought since the window was opened. */
bool LevelUpWindow::PointsChanged()
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 oldTotal = 0;
    Sint32 total = 0;

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        oldTotal += mInitialPoints[i];
        total += pProgress->Stats[i];
    }
    return total != oldTotal;
}

/** Return the question to ask before the points are kept: what they cost. */
char *LevelUpWindow::GetConfirmationMessage()
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 oldTotal = 0;
    Sint32 total = 0;

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        oldTotal += mInitialPoints[i];
        total += pProgress->Stats[i];
    }
    sprintf(mConfirmationMsg, "spend $%d on %d point%s?", mInitialCash - pProgress->Cash, total - oldTotal, total - oldTotal == 1 ? "" : "s");
    return mConfirmationMsg;
}

/**
 * Construct a question with the answer no chosen.
 *
 * @param pFont  Font to draw with.
 * @param pText  The question.
 * @param x  Center of the lines in screen pixels.
 * @param y  Center of the question in screen pixels.
 */
DialogBox::DialogBox(Font *pFont, const char *pText, Sint32 x, Sint32 y)
{
    mpFont = pFont;
    mX = x;
    mY = y;
    mpProps = new TextMenuProperties();
    mpProps->TheFont = *pFont;
    mpProps->TheFont.Scale = NormalTextScale;
    mpProps->BigScale = NormalTextScale;
    mpProps->NormalScale = NormalTextScale;
    mpYesNoMenu = new VerticalMenu2(0, y + 20, SCREENWIDTH, y + 60, JUST_CENTER, JUST_TOP, 3);
    Yes = new TextMenuItem(1, "Yes", *mpProps);
    No = new TextMenuItem(0, "No", *mpProps);
    mpYesNoMenu->addItem(Yes);
    mpYesNoMenu->addItem(No);
    mpYesNoMenu->activate();
    mpYesNoMenu->setHighlighted(0);
    strcpy(mpText, pText);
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
 * Draw the question and its answers.
 */
void DialogBox::draw()
{
    mpFont->draw(mX, mY, mpText, 0);
    mpYesNoMenu->draw();
}

/**
 * Animate the menu.
 */
void DialogBox::update()
{
    mpYesNoMenu->update();
}

/**
 * Move between the answers, or take the highlighted one with X.
 *
 * @param press  Direction pressed.
 * @return An EDialogAnswer.
 */
Sint32 DialogBox::processPress(Sint32 press)
{
    mpYesNoMenu->processPress(press);
    if (Pad[0].X.Triggered)
    {
        Pad[0].X.Triggered = 0;
        if (mpYesNoMenu->getHighlighted() != 0) return DIALOG_YES;
        return DIALOG_NO;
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
