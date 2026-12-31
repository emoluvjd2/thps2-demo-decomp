// FRONTTOOLS.cpp -- Screen elements, menu items and helpers that several
// front-end screens use. Every front-end module carries its own copy.

#include "TYPES.h"
#include "CAREER.h"
#include "CREATE.h"
#include "CREATE_COLOR.h"
#include "CSUPER.h"
#include "CUSTOMSKATER.h"
#include "DB.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "IMAGE.h"
#include "M3D.h"
#include "MAIN.h"
#include "MECH.h"
#include "PDOUBLEBUFFER.h"
#include "PLAYERS.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "SFX.h"
#include "SLIGHT.h"
#include "SOUNDLEVELS.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "STATS.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "SCREENELEMENTS.h"
#include "COLORMENUITEM.h"
#include "FRONTTOOLS.h"
#include "MEM.h"

/** Change of the shell music's volume in each call. */
static const Sint32 MusicLoopFadeStep = 136;

/** Turn in each frame of a skater on show, and of a model without animation. */
enum { CharacterTurnSpeed = 30, ItemTurnSpeed = 60 };

/**
 * Move the shell music's volume a step toward the volume wanted, and stop the
 * music once it has faded out. The music level scales the volume, whatever
 * the level of the sound effects.
 */
void FrontEnd2_UpdateMusicLoop(void)
{
    if (FrontEnd2_MusicLoopVoice == NoMusicLoop) return;

    if (FrontEnd2_MusicLoopCurrentVol == FrontEnd2_MusicLoopDesiredVol)
    {
        if (FrontEnd2_MusicLoopDesiredVol == 0)
        {
            SFX_Stop(FrontEnd2_MusicLoopVoice);
            FrontEnd2_MusicLoopVoice = NoMusicLoop;
            return;
        }
    }
    else if (FrontEnd2_MusicLoopCurrentVol < FrontEnd2_MusicLoopDesiredVol)
    {
        FrontEnd2_MusicLoopCurrentVol += MusicLoopFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol) FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;
    }
    else if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol)
    {
        FrontEnd2_MusicLoopCurrentVol -= MusicLoopFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol < FrontEnd2_MusicLoopDesiredVol) FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;
    }

    Sint32 SfxLevel = SFXLEVEL;
    Sint32 Volume = FrontEnd2_MusicLoopCurrentVol * XALEVEL / XA_MAX_VOL >> 1;
    SFXLEVEL = MaxSoundVolume;
    SFX_ModifyVol(FrontEnd2_MusicLoopVoice, Volume, Volume);
    SFXLEVEL = SfxLevel;
}

/**
 * Set up the light that skaters are shown in: the light of New York, with
 * the third lamp twice as bright and shining from another side, the second
 * half as bright, and half as much light again from all around.
 */
void FrontEnd2_SetSkaterLight(SLight *pLight)
{
    *pLight = Skater_LevelLight[LEVEL_NEW_YORK];
    pLight->LightMatrix[2][0] = -4017;
    pLight->LightMatrix[2][1] = 0;
    pLight->LightMatrix[2][2] = -799;
    pLight->ColorMatrix[0][1] /= 2;
    pLight->ColorMatrix[1][1] /= 2;
    pLight->ColorMatrix[2][1] /= 2;
    pLight->ColorMatrix[0][2] *= 2;
    pLight->ColorMatrix[1][2] *= 2;
    pLight->ColorMatrix[2][2] *= 2;
    pLight->BackColor[0] = pLight->BackColor[0] * 3 / 2;
    pLight->BackColor[1] = pLight->BackColor[1] * 3 / 2;
    pLight->BackColor[2] = pLight->BackColor[2] * 3 / 2;
}

/**
 * Find the board a skater uses and the skater it belongs to: the one the player
 * has chosen when the player is that skater, otherwise the skater's own choice.
 */
static void Spool_GetSkaterBoard(Sint32 skater, Sint32 player, Sint32 *pDeck, Sint32 *pOwner)
{
    if (GPreferences.Skater[player] != skater)
    {
        *pDeck = GPreferences.SkaterDeck[skater];
        *pOwner = GPreferences.SkaterDeckOwner[skater];
    }
    else
    {
        *pDeck = GPreferences.Deck[player];
        *pOwner = GPreferences.DeckOwner[player];
    }
}

/**
 * Find the color table in the chunks of a model file.
 *
 * @param pPacket  First chunk: its type, its length and its contents. A type
 *                 of -1 ends the chunks.
 * @return Contents of the color chunk, or 0 when there is none.
 */
Uint32 *Spool_FindColorTable(Uint32 *pPacket)
{
    Sint32 Type;

    while ((Type = *pPacket) != PK_END)
    {
        pPacket++;
        Uint32 Length = *pPacket++;
        if (Type == PK_VERTEXCOLOURS) return pPacket;
        pPacket = (Uint32 *)((char *)pPacket + Length);
    }
    return 0;
}

/**
 * Return the checksum of the board texture of a skater's model: the texture
 * with the most colors on the board. A skater built by the player has none.
 */
Uint32 Spool_GetBoardTextureChecksum(Sint32 skater, CSuper *pSuper)
{
    Uint32 Checksum = 0;

    if (!(Stats[skater].Flags & SKATER_CUSTOM))
    {
        Uint32 Checksums[32];
        Sint32 NumChecksums;
        Sint32 Region = pSuper->mRegion;
        Sint32 Part;

        for (Part = 0; Part < CREATE_PARTS; Part++)
        {
            if (pSuper->mAnimOrder[Part] == BOARD_ANIM_ORDER) break;
        }

        SModel *pModel = PSXRegion[Region].ppModels[Part];
        NumChecksums = 0;
        Spool_BuildChecksumList(&PSXRegion[Region], pModel, Checksums, &NumChecksums);

        Sint32 MostColors = 0;
        for (Sint32 i = 0; i < NumChecksums; i++)
        {
            Sint32 NumColors = Spool_CountColors(Checksums[i]);
            if (NumColors > MostColors)
            {
                MostColors = NumColors;
                Checksum = Checksums[i];
            }
        }
    }
    return Checksum;
}

/**
 * Put the picture of the board that a skater uses on the skater's model.
 *
 * @param checksum  Texture to replace, or 0 for none.
 * @param skater  The skater.
 * @param player  Player the skater is shown for.
 */
void Spool_ApplyBoardTextures(Uint32 checksum, Sint32 skater, Sint32 player)
{
    if (checksum != 0)
    {
        char Name[24];
        Sint32 Deck;
        Sint32 Owner;

        Spool_GetSkaterBoard(skater, player, &Deck, &Owner);
        sprintf(Name, "%s", GetBoardInfoPointer(Owner, Deck)->BoardTexture);
        // The names begin with "s2d" for the menus' pictures and "s2g" for the models'.
        Name[2] = 'g';
        Spooler::SpoolMgr->Pause();
        ReplaceTexture(checksum, Name);
        Spooler::SpoolMgr->Continue();
    }
}

/**
 * Build an animated amount of money, which starts at 0.
 *
 * @param value  Amount to move to.
 * @param pFont  Font of the amount.
 * @param x      Home X of the amount within its parent.
 * @param y      Home Y of the amount within its parent.
 */
ScoreScreenElement::ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y) : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    char newString[32];
    ScreenElement *item[1];

    mValue = 0;
    mTargetValue = value;
    mpFont = pFont;
    sprintf(newString, "$%6d", 0);

    item[0] = new TextScreenElement(newString, pFont, 0, 0, StartAtHome, StartAtHome);
    addItem(item[0]);
    mpScoreElement = (TextScreenElement *)item[0];
}

/** Destroy the amount and its text. */
ScoreScreenElement::~ScoreScreenElement()
{
}

/** Set the amount to move to, at most MaxShownCash. */
void ScoreScreenElement::setValue(Sint32 value)
{
    if (value > MaxShownCash) value = MaxShownCash;
    mTargetValue = value;
}

/**
 * Draw the amount with digits of one width.
 *
 * @param x Horizontal offset added to the row's screen position.
 * @param y Vertical offset added to the row's screen position.
 */
void ScoreScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 oldFixedWidth = mpFont->FixedWidth;
    mpFont->FixedWidth = 1;
    ScreenElementList::draw(x, y);
    mpFont->FixedWidth = oldFixedWidth;
}

/**
 * Move the amount shown halfway to the target, or onto it from one away. A
 * negative target shows dashes.
 */
void ScoreScreenElement::update()
{
    Sint32 diff = mTargetValue - mValue;

    mValue += diff >> 1;
    if (diff >= -1 && diff <= 1) mValue = mTargetValue;

    char newString[32];
    if (mTargetValue >= 0)
        sprintf(newString, "$%6d", mValue);
    else
        sprintf(newString, "$   ---", mValue);
    mpScoreElement->setString(newString);
    ScreenElement::update();
}

/**
 * Build the summary of the chosen skater's career: earnings and cash over
 * their background, and the three medals.
 *
 * @param pFont    Font of the amounts.
 * @param homeX    Screen X to rest at.
 * @param homeY    Screen Y to rest at.
 * @param screenX  Starting screen X, or StartAtHome to start at home.
 * @param screenY  Starting screen Y, or StartAtHome to start at home.
 */
CareerScreenElement::CareerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[3];

    item[0] = new ScoreScreenElement(0, pFont, 166, 14);
    addItem(item[0]);
    item[1] = new ScoreScreenElement(0, pFont, 166, 26);
    addItem(item[1]);
    item[2] = new SpriteScreenElement("s2win4.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(item[2]);
    mpMedalIcons[0] = new SpriteScreenElement("s2medal1.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[1] = new SpriteScreenElement("s2medal2.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[2] = new SpriteScreenElement("s2medal3.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
}

/** Destroy the medals and the list. */
CareerScreenElement::~CareerScreenElement()
{
    delete mpMedalIcons[0];
    delete mpMedalIcons[1];
    delete mpMedalIcons[2];
}

/** Pixels from the medal of one competition to the next. */
enum { MedalSpacing = 68 };

/**
 * Draw the medal won in each competition, then the background and amounts.
 *
 * @param x  Horizontal offset of the parent.
 * @param y  Vertical offset of the parent.
 */
void CareerScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 competition = 0;

    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition)
        {
            Uint16 goals = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->GoalMask[i];
            if (goals & GOLD_MEDAL_MASK)
                mpMedalIcons[0]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            else if (goals & SILVER_MEDAL_MASK)
                mpMedalIcons[1]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            else if (goals & BRONZE_MEDAL_MASK)
                mpMedalIcons[2]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            competition++;
        }
    }
    for (Sint32 i = 0; i < mCount; i++)
        mpItem[i]->draw(mScreenX + x, mScreenY + y);
}

/** Show the chosen skater's earnings and cash. */
void CareerScreenElement::update()
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());

    ((ScoreScreenElement *)mpItem[0])->setValue(progress->CareerEarnings);
    ((ScoreScreenElement *)mpItem[1])->setValue(progress->Cash);
    ScreenElementList::update();
}

/**
 * Build a text that slides to its place.
 *
 * @param pString  Text to show.
 * @param pFont    Font of the text.
 * @param fast     Whether each step covers half of the way, not a quarter.
 * @param homeX    Screen X to rest at.
 * @param homeY    Screen Y to rest at.
 * @param screenX  Starting screen X, or StartAtHome to start at home.
 * @param screenY  Starting screen Y, or StartAtHome to start at home.
 */
NameScreenElement::NameScreenElement(char *pString, Font *pFont, bool fast, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : TextScreenElement(pString, pFont, homeX, homeY, screenX, screenY)
{
    mShift = fast ? 1 : 2;
}

/** Destroy the text. */
NameScreenElement::~NameScreenElement()
{
}

/**
 * Move the text toward its home position by a half or a quarter of the way that
 * is left, as mShift says. A positive mDelay only counts down.
 */
void NameScreenElement::update()
{
    if (mDelay > 0)
    {
        mDelay--;
        return;
    }

    Sint32 distX = mHomeX - mScreenX;
    if (distX >= -1 && distX <= 1)
    {
        mScreenX = mHomeX;
    }
    else
    {
        Sint32 add = distX >> mShift;
        if (add == 0) add = distX >> 1;
        mScreenX += add;
    }

    Sint32 distY = mHomeY - mScreenY;
    if (distY == 0)
    {
        mScreenY = mHomeY;
    }
    else
    {
        Sint32 add = distY >> mShift;
        // Half of the way across is taken for half of the way down, a mistake of the
        // original: the text can stop up to three pixels above its place.
        if (add == 0) add = distX >> 1;
        mScreenY += add;
    }

    if (mScreenY == mHomeY && mScreenX == mHomeX)
        mAtHome = true;
    else
        mAtHome = false;
}

/** Frames of one blink of the arrows. */
static const Sint32 ArrowBlinkFrames = 30;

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

/** Show another number. */
void NumberMenuItem::setValue(Sint32 value)
{
    char number[32];

    mVal = value;
    sprintf(number, "%d", value);
    setText(number, 1, mOffsetX[1], mpProperties[1]);
}

/** Lower or raise the number with left and right, within its limits. */
void NumberMenuItem::processPress(Sint32 press)
{
    char number[32];

    if (press == PressLeft) mVal--;
    if (press == PressRight) mVal++;
    if (mVal < mMinVal) mVal = mMinVal;
    if (mVal > mMaxVal) mVal = mMaxVal;
    sprintf(number, "%d", mVal);
    setText(number, 1, mOffsetX[1], mpProperties[1]);
}

/**
 * Load a model and show it turning, with its first animation if it has any.
 *
 * @param pName      Name of the model file.
 * @param pCamera    Camera to draw it with.
 * @param pViewport  Part of the screen to draw it in.
 * @param pLight     Its light.
 * @param x          Place of the model in the scene, as are y and z.
 */
M3dScreenElement::M3dScreenElement(char *pName, SCamera *pCamera, SViewport *pViewport, SLight *pLight, Sint32 x, Sint32 y, Sint32 z)
    : ScreenElement(0, 0, StartAtHome, StartAtHome)
{
    mRegion = Spool_PSX(pName, FILE_PSX, 0, SMALLHEAP);
    Spool_Sync();
    mpSuper = 0;
    mpItem = 0;
    if (PSXRegion[mRegion].IsSuper)
    {
        mpSuper = new CSuper;
        mpSuper->mpLight = pLight;
        mpSuper->InitItem(pName);
        mpSuper->SetAnimSpeed(CSuper::AnimationFrameUnit);
        TimeScale = NormalTimeScale;
        mpSuper->CycleAnim(0, 1);
        mpSuper->mPos.vx = x << FRACBITS;
        mpSuper->mPos.vy = y << FRACBITS;
        mpSuper->mPos.vz = z << FRACBITS;
    }
    else
    {
        mpItem = new CItem;
        mpItem->mpLight = pLight;
        mpItem->InitItem(pName);
        mpItem->mPos.vx = x << FRACBITS;
        mpItem->mPos.vy = y << FRACBITS;
        mpItem->mPos.vz = z << FRACBITS;
    }
    mpCamera = pCamera;
    mpViewport = pViewport;
    mTurnSpeed = ItemTurnSpeed;
}

/** Unload the model. */
M3dScreenElement::~M3dScreenElement()
{
    ClearRegion(mRegion, 1, 0);
    PSXRegion[mRegion].Filename[0] = 0;
    delete mpSuper;
    delete mpItem;
}

/** Turn the model. */
void M3dScreenElement::update()
{
    if (mpSuper)
    {
        mpSuper->mAngles.vy += CharacterTurnSpeed;
        // Keeps all bits of the angle, so it does nothing.
        mpSuper->mAngles.vy &= 0xFFFF;
    }
    else
    {
        mpItem->mAngles.vy += mTurnSpeed;
        mpItem->mAngles.vy &= AngleMask;
    }
}

/** Draw the model unless the element is hidden or still waiting. */
void M3dScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mDelay > 0 || mHide) return;

    M3d_RenderSetup(mpCamera, mpViewport, pDoubleBuffer->OrderingTable);
    if (mpSuper)
    {
        M3d_BuildTransform(mpSuper);
        M3d_Render(mpSuper);
    }
    else
    {
        M3d_Render(mpItem);
    }
    M3d_RenderCleanup();
}

/**
 * Build three initials, all A.
 *
 * @param pFont    Font of the initials.
 * @param homeX    Screen X to rest at.
 * @param homeY    Screen Y to rest at.
 * @param screenX  Starting screen X, or StartAtHome to start at home.
 * @param screenY  Starting screen Y, or StartAtHome to start at home.
 */
InitialsScreenElement::InitialsScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    for (Sint32 i = 0; i < 3; i++)
    {
        mpInitial[i] = new TextScreenElement("A", pFont, (i - 1) * 30, 0, StartAtHome, StartAtHome);
        addItem(mpInitial[i]);
    }
}

/** Destroy the initials. */
InitialsScreenElement::~InitialsScreenElement()
{
}

/** Show other initials. */
void InitialsScreenElement::setInitials(char first, char second, char third)
{
    char text[2];

    text[0] = first;
    text[1] = 0;
    mpInitial[0]->setString(text);
    text[0] = second;
    mpInitial[1]->setString(text);
    text[0] = third;
    mpInitial[2]->setString(text);
}
