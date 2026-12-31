// BIOWINDOW.cpp -- The part of the skater editor with the name, hometown, age,
// style, stance and weight of the skater.

#include "TYPES.h"
#include "BIOWINDOW.h"
#include "CAREER.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "PAD.h"
#include "PLAYERS.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "STATS.h"
#include "STATSWINDOW.h"
#include "UTILS.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "MENUITEMS.h"
#include "FRONTTOOLS.h"
#include "PSXREGION.h"
#include "CREATETEXTURESETDATABASE.h"

/** Items of the menu. */
enum EBioItem {
    /** Room for the pictures of the style and the stance. */
    PERSONALINFO_SPACE = -2,
    PERSONALINFO_NAME = 0,
    PERSONALINFO_HOMETOWN = 1,
    PERSONALINFO_AGE = 2,
    PERSONALINFO_STYLE = 3,
    PERSONALINFO_STANCE = 4,
    PERSONALINFO_WEIGHT = 5
};

/** Places in the list of menu items. */
enum EBioSlot { SLOT_NAME = 0, SLOT_HOMETOWN = 1, SLOT_AGE = 2, SLOT_STYLE = 3, SLOT_STYLE_SPACE = 4, SLOT_STANCE = 5, SLOT_STANCE_SPACE = 6, SLOT_WEIGHT = 7, SLOT_CONTINUE = 9 };

/** Pictures. */
enum EBioIcon { CAS_ICON_STREET = 0, CAS_ICON_VERT = 1, CAS_ICON_ALLAROUND = 2, CAS_ICON_REGULAR = 3, CAS_ICON_GOOFY = 4 };

/** Where the values are centered, and how wide they can be. */
static const Sint32 ValueX = 160;
static const Sint32 MaxValueWidth = 165;

/** Lightest and heaviest weight, and one step between them, in percent. */
static const Sint32 MinWeight = 70;
static const Sint32 MaxWeight = 145;
static const Sint32 WeightStep = 5;

/** Youngest and oldest age that can be chosen. */
static const Sint32 MIN_AGE = 5;
static const Sint32 MAX_AGE = 55;

/**
 * The people who made the game, as skaters. An empty name ends the list. The columns:
 * name, hometown, age, skill points left, whether there are any, weight in percent, style,
 * stance, whether the skater is built, the colors of cap, shirt, sleeves and pants, the
 * added skills, build, number in the team, unused numbers, and the texture sets of head,
 * torso, logo, an unused place, legs, shins and shoes.
 */
SCustomInfo SkateTeam[] = {
    {"Jeremy Andersen", "Iowa City IA", 27, 0, 0, 105, STYLE_VERT, StanceGoofy, 1, {16, 3, 3, 8}, {0}, OrdinaryBuild, 1, {0}, {46, 285, 289, NoTextureSet, 324, 339, 344}},
    {"Aaron Cammarata", "Teaneck NJ", 28, 0, 0, 120, STYLE_ALLAROUND, StanceGoofy, 1, {16, 24, 24, 6}, {0}, OrdinaryBuild, 2, {0}, {47, 234, 234, NoTextureSet, 320, 340, 345}},
    {"The Pouncer", "Not Heaven", 28, 0, 0, 105, STYLE_ALLAROUND, StanceGoofy, 1, {16, 3, 3, 3}, {0}, OrdinaryBuild, 2, {0}, {47, 285, 292, NoTextureSet, 321, 340, 364}},
    {"Ralph D'amato", "Tustin CA", 31, 0, 0, 100, STYLE_VERT, StanceRegular, 1, {16, 16, 16, 6}, {0}, OrdinaryBuild, 3, {0}, {48, 120, 157, NoTextureSet, 320, 340, 351}},
    {"Edwin Fong", "Boston Ma", 26, 0, 0, 85, STYLE_ALLAROUND, StanceRegular, 1, {16, 1, 1, 3}, {0}, OrdinaryBuild, 4, {0}, {77, 82, 82, NoTextureSet, 329, 340, 352}},
    {"Noel Hines", "Leeds England", 32, 0, 0, 95, STYLE_ALLAROUND, StanceRegular, 1, {16, 1, 1, 25}, {0}, OrdinaryBuild, 5, {0}, {19, 82, 82, NoTextureSet, 332, 340, 353}},
    {"Gary Jesdanun", "Edison NJ", 26, 0, 0, 95, STYLE_STREET, StanceRegular, 1, {16, 11, 11, 0}, {0}, OrdinaryBuild, 6, {0}, {78, 283, 283, NoTextureSet, 325, 340, 357}},
    {"Joel Jewett", "Great Falls MT", 37, 0, 0, 100, STYLE_ALLAROUND, StanceRegular, 1, {16, 3, 3, 0}, {0}, OrdinaryBuild, 7, {0}, {49, 285, 287, NoTextureSet, 321, 343, 345}},
    {"Ryan McMahon", "Southbury CT", 25, 0, 0, 110, STYLE_STREET, StanceRegular, 1, {16, 26, 26, 31}, {0}, OrdinaryBuild, 8, {0}, {50, 82, 85, NoTextureSet, 319, 340, 345}},
    {"Nolan Nelson", "Orem UT", 27, 0, 0, 110, STYLE_ALLAROUND, StanceGoofy, 1, {16, 1, 1, 25}, {0}, OrdinaryBuild, 9, {0}, {51, 82, 108, NoTextureSet, 320, 340, 351}},
    {"Nggdynln", "Alberta Canada", 18, 0, 0, 90, STYLE_ALLAROUND, StanceGoofy, 1, {16, 0, 0, 0}, {0}, OrdinaryBuild, 9, {0}, {51, 196, 204, NoTextureSet, 323, 342, 352}},
    {"Johnny Ow", "Red China", 27, 0, 0, 85, STYLE_STREET, StanceGoofy, 1, {16, 14, 14, 6}, {0}, OrdinaryBuild, 10, {0}, {79, 82, 89, NoTextureSet, 338, 339, 356}},
    {"Scott Pease", "Sacramento CA", 28, 0, 0, 100, STYLE_STREET, StanceRegular, 1, {16, 20, 20, 29}, {0}, OrdinaryBuild, 11, {0}, {52, 272, 272, NoTextureSet, 320, 340, 344}},
    {"Silvio", "South Of France", 30, 0, 0, 90, STYLE_STREET, StanceRegular, 1, {3, 2, 25, 3}, {0}, OrdinaryBuild, 12, {0}, {53, 318, 318, NoTextureSet, 329, 340, 353}},
    {"Chris Rausch", "So Cal", 25, 0, 0, 105, STYLE_ALLAROUND, StanceRegular, 1, {16, 1, 1, 5}, {0}, OrdinaryBuild, 13, {0}, {54, 82, 105, NoTextureSet, 320, 340, 345}},
    {"Junki Saita", "Wantagh NY", 26, 0, 0, 100, STYLE_ALLAROUND, StanceRegular, 1, {16, 3, 3, 4}, {0}, OrdinaryBuild, 14, {0}, {80, 82, 91, NoTextureSet, 320, 339, 344}},
    {"Kage", "The Badlands", 26, 0, 0, 100, STYLE_ALLAROUND, StanceRegular, 1, {16, 4, 4, 3}, {0}, OrdinaryBuild, 14, {0}, {80, 318, 318, NoTextureSet, 332, 339, 344}},
    {"Aaron Skillman", "Portsmouth VA", 24, 0, 0, 95, STYLE_ALLAROUND, StanceGoofy, 1, {16, 1, 1, 15}, {0}, OrdinaryBuild, 15, {0}, {55, 82, 82, NoTextureSet, 328, 340, 355}},
    {"Darren Thorne", "Anchorage AK", 33, 0, 0, 100, STYLE_STREET, StanceGoofy, 1, {3, 21, 21, 6}, {0}, OrdinaryBuild, 16, {0}, {56, 82, 87, NoTextureSet, 320, 340, 344}},
    {"Jason Uyeda", "Simi Valley", 26, 0, 0, 85, STYLE_ALLAROUND, StanceRegular, 1, {1, 2, 2, 1}, {0}, OrdinaryBuild, 17, {0}, {81, 82, 95, NoTextureSet, 320, 339, 353}},
    {"Mick West", "Bingley England", 33, 0, 0, 90, STYLE_STREET, StanceRegular, 1, {16, 2, 2, 14}, {0}, OrdinaryBuild, 18, {0}, {57, 82, 82, NoTextureSet, 325, 342, 363}},
    {"Connor Jewett", "Newbury Park CA", 6, 0, 0, 70, STYLE_ALLAROUND, StanceRegular, 1, {16, 0, 0, 14}, {0}, KidBuild, 19, {0}, {366, 280, 280, NoTextureSet, 334, 342, 364}},
    {"Hudson", "Carlsbad CA", 8, 0, 0, 90, STYLE_ALLAROUND, StanceGoofy, 1, {16, 15, 15, 1}, {0}, KidBuild, 20, {0}, {367, 234, 240, NoTextureSet, 324, 340, 344}},
    {"Robert Earl", "Salsalito CA", 31, 0, 0, 110, STYLE_ALLAROUND, StanceGoofy, 1, {16, 7, 23, 1}, {0}, OrdinaryBuild, 21, {0}, {368, 283, 283, NoTextureSet, 338, 339, 347}},
    {""},
};

/** Build the pictures, the letters for the names, and the menu. */
BioWindow::BioWindow(Sint32 homeX, Sint32 homeY) : ScreenElementList(homeX, homeY, StartAtHome, StartAtHome)
{
    mState = STATE_MENU;

    mNameFont = *FontManager::GetFont("s2font1.fnt");
    mNameFont.JustX = JUST_CENTER;
    mNameFont.JustY = JUST_BASELINE;
    mNameFont.setRGB(128, 128, 128);
    mNameFont.Shadow = false;
    mNameFont.SpaceX = 0;
    mNameFont.SpaceY = 0;
    mNameFont.Scale = NormalTextScale;

    mpLeftArrow = new Sprite2("s2arrow6.bmp", 1, 0, 0);
    mpLeftArrow->JustX = JUST_RIGHT;
    mpLeftArrow->JustY = JUST_CENTER;
    mpLeftArrow->removeFromMemory();

    mpRightArrow = new Sprite2("s2arrow7.bmp", 1, 0, 0);
    mpRightArrow->JustX = JUST_LEFT;
    mpRightArrow->JustY = JUST_CENTER;
    mpRightArrow->removeFromMemory();

    mpIcon[CAS_ICON_STREET] = new SpriteScreenElement("s2icon3.bmp", 202, 87, StartAtHome, StartAtHome, JUST_CENTER, JUST_TOP);
    addItem(mpIcon[CAS_ICON_STREET]);
    mpIcon[CAS_ICON_VERT] = new SpriteScreenElement("s2icon4.bmp", 202, 87, StartAtHome, StartAtHome, JUST_CENTER, JUST_TOP);
    addItem(mpIcon[CAS_ICON_VERT]);
    mpIcon[CAS_ICON_ALLAROUND] = new SpriteScreenElement("s2icon7.bmp", 202, 87, StartAtHome, StartAtHome, JUST_CENTER, JUST_TOP);
    addItem(mpIcon[CAS_ICON_ALLAROUND]);
    mpIcon[CAS_ICON_REGULAR] = new SpriteScreenElement("s2icon5.bmp", 202, 111, StartAtHome, StartAtHome, JUST_CENTER, JUST_TOP);
    addItem(mpIcon[CAS_ICON_REGULAR]);
    mpIcon[CAS_ICON_GOOFY] = new SpriteScreenElement("s2icon6.bmp", 202, 111, StartAtHome, StartAtHome, JUST_CENTER, JUST_TOP);
    addItem(mpIcon[CAS_ICON_GOOFY]);

    mpNameControl = new NameControl(&mNameFont, 15, 256, 80, 256, 150, 1, true, true, true, true);
    mpNameControl->SetDefaultName(CURRENT_CUSTOM_SKATER.Name);
    mpNameControl->SetHelpText(GameText.pEnterName, 256, 60);

    set_up_menu();
}

/** Build the menu. The style and the stance have an empty item below them. */
void BioWindow::set_up_menu()
{
    mpMenu = new ScrollingMenu2(42, 47, 239, 150, JUST_LEFT, 3, 6, true);

    mpProperties = new TextMenuProperties;
    mpProperties->TheFont = *FontManager::GetFont("s2menu1.fnt");
    mpProperties->TheFont.JustX = JUST_RIGHT;
    mpProperties->TheFont.JustY = JUST_BASELINE;
    mpProperties->TheFont.setRGB(255, 96, 32);
    mpProperties->TheFont.Shadow = false;
    mpProperties->TheFont.SpaceX = 0;
    mpProperties->TheFont.SpaceY = 0;
    mpProperties->TheFont.Scale = NormalTextScale;
    mpProperties->BigScale = LargeTextScale;
    mpProperties->NormalScale = NormalTextScale;

    mpValueProperties = new TextMenuProperties;
    mpValueProperties->TheFont = *FontManager::GetFont("s2skata2.fnt");
    mpValueProperties->TheFont.JustX = JUST_CENTER;
    mpValueProperties->TheFont.JustY = JUST_BASELINE;
    mpValueProperties->TheFont.setRGB(255, 96, 32);
    mpValueProperties->TheFont.Shadow = false;
    mpValueProperties->TheFont.SpaceX = 0;
    mpValueProperties->TheFont.SpaceY = 0;
    mpValueProperties->TheFont.Scale = NormalTextScale;
    mpValueProperties->BigScale = LargeTextScale;
    mpValueProperties->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpItem[i] = 0;

    char text[32];
    sprintf(text, "         %s", GameText.pContinue);

    // Nothing is done with the progress of the skater.
    Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());

    mpItem[SLOT_NAME] = new ColumnTextMenuItem(PERSONALINFO_NAME, GameText.pName, *mpProperties, 2, 0, 0);
    mpItem[SLOT_HOMETOWN] = new ColumnTextMenuItem(PERSONALINFO_HOMETOWN, GameText.pHometown, *mpProperties, 2, 0, 0);
    mpItem[SLOT_AGE] =
        new NumberMenuItem(PERSONALINFO_AGE, GameText.pAge, CURRENT_CUSTOM_SKATER.Age, MIN_AGE, MAX_AGE, ValueX, *mpProperties, mpValueProperties, mpLeftArrow, mpRightArrow);
    mpItem[SLOT_STYLE] = new TextMenuItem(PERSONALINFO_STYLE, GameText.pBioStyle, *mpProperties);
    mpItem[SLOT_STYLE_SPACE] = new TextMenuItem(PERSONALINFO_SPACE, "", *mpProperties);
    mpItem[SLOT_STYLE_SPACE]->Selectable = false;
    mpItem[SLOT_STANCE] = new TextMenuItem(PERSONALINFO_STANCE, GameText.pStance, *mpProperties);
    mpItem[SLOT_STANCE_SPACE] = new TextMenuItem(PERSONALINFO_SPACE, "", *mpProperties);
    mpItem[SLOT_STANCE_SPACE]->Selectable = false;
    mpItem[SLOT_WEIGHT] = new ColumnTextMenuItem(PERSONALINFO_WEIGHT, GameText.pBioWeight, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    mpItem[SLOT_CONTINUE] = new TextMenuItem(MENU_CONTINUE, text, *mpProperties);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpItem[i] != 0) mpMenu->addItem(mpItem[i]);
    }

    mpMenu->activate();
}

/** Delete the menu, the letters and the arrows. */
BioWindow::~BioWindow()
{
    delete mpMenu;
    delete mpProperties;
    delete mpValueProperties;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpItem[i];
    delete mpNameControl;
    delete mpLeftArrow;
    delete mpRightArrow;
}

/**
 * Handle the pad: X enters a name or a hometown, goes on to the next window from
 * the last item and steps down from any other; Triangle leaves the window.
 *
 * @return WINDOW_OPEN, or how the window was left.
 */
Sint32 BioWindow::handlePress()
{
    mIsTeamMember = false;

    if (mState == STATE_ENTERING_NAME)
    {
        Sint32 result = mpNameControl->processPress(Menu_GetPress(0, false));
        if (result == NAME_ENTERED)
        {
            switch (mpMenu->getHighlighted())
            {
            case PERSONALINFO_NAME:
                strcpy(CURRENT_CUSTOM_SKATER.Name, mpNameControl->GetName());
                mIsTeamMember = is_team_member();
                break;
            case PERSONALINFO_HOMETOWN: strcpy(CURRENT_CUSTOM_SKATER.Hometown, mpNameControl->GetName()); break;
            }
            mState = STATE_MENU;
        }
        else if (result == NAME_CANCELED)
        {
            mState = STATE_MENU;
        }
        return WINDOW_OPEN;
    }

    if (Pad[0].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        if (mpMenu->getHighlighted() == MENU_CONTINUE) return WINDOW_ACCEPTED;
        if (mpMenu->getHighlighted() == PERSONALINFO_NAME)
        {
            mState = STATE_ENTERING_NAME;
            mpNameControl->SetDefaultName(CURRENT_CUSTOM_SKATER.Name);
            mpNameControl->SetHelpText(GameText.pEnterName, 256, 60);
            return WINDOW_OPEN;
        }
        if (mpMenu->getHighlighted() == PERSONALINFO_HOMETOWN)
        {
            mState = STATE_ENTERING_NAME;
            mpNameControl->SetDefaultName(CURRENT_CUSTOM_SKATER.Hometown);
            mpNameControl->SetHelpText(GameText.pEnterHometown, 256, 60);
            return WINDOW_OPEN;
        }
        mpMenu->processPress(PressDown);
    }
    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        return WINDOW_CLOSED;
    }
    return WINDOW_OPEN;
}

/**
 * Move through the menu, and change the style, the stance or the weight. The age
 * is taken from its item, which changes by itself.
 */
void BioWindow::update()
{
    if (!mHide)
    {
        CURRENT_CUSTOM_SKATER.Age = ((NumberMenuItem *)mpItem[SLOT_AGE])->getValue();

        if (mState != STATE_ENTERING_NAME)
        {
            Sint32 press = Menu_GetPress(0, false);
            mpMenu->processPress(press);
            mpMenu->update();

            if (press == PressUp || press == PressDown) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

            if (press == PressLeft || press == PressRight)
            {
                Sint32 step = -1;
                if (press == PressRight) step = 1;

                switch (mpMenu->getHighlighted())
                {
                case PERSONALINFO_AGE: break;
                case PERSONALINFO_STYLE:
                    CURRENT_CUSTOM_SKATER.Style += step;
                    if (CURRENT_CUSTOM_SKATER.Style < STYLE_VERT) CURRENT_CUSTOM_SKATER.Style = STYLE_ALLAROUND;
                    if (CURRENT_CUSTOM_SKATER.Style > STYLE_ALLAROUND) CURRENT_CUSTOM_SKATER.Style = STYLE_VERT;
                    break;
                case PERSONALINFO_STANCE:
                    CURRENT_CUSTOM_SKATER.Stance += step;
                    if (CURRENT_CUSTOM_SKATER.Stance < StanceRegular) CURRENT_CUSTOM_SKATER.Stance = StanceGoofy;
                    if (CURRENT_CUSTOM_SKATER.Stance > StanceGoofy) CURRENT_CUSTOM_SKATER.Stance = StanceRegular;
                    break;
                case PERSONALINFO_WEIGHT:
                    CURRENT_CUSTOM_SKATER.Weight += step * WeightStep;
                    if (CURRENT_CUSTOM_SKATER.Weight <= MinWeight)
                        CURRENT_CUSTOM_SKATER.Weight = MinWeight;
                    else if (CURRENT_CUSTOM_SKATER.Weight >= MaxWeight)
                        CURRENT_CUSTOM_SKATER.Weight = MaxWeight;
                    break;
                default: press = PressNone; break;
                }

                if (press != PressNone) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            }
            ScreenElementList::update();
        }
    }
}

/**
 * Draw the letters while a name is entered. Otherwise draw the menu with the
 * values, the pictures of the style and the stance with blinking arrows, and
 * the lines between the items.
 */
void BioWindow::draw(Sint32 x, Sint32 y)
{
    if (!mHide)
    {
        if (mState == STATE_ENTERING_NAME)
        {
            mpNameControl->draw(0, 0);
        }
        else
        {
            char text[32];

            strcpy(text, CURRENT_CUSTOM_SKATER.Name);
            mpValueProperties->TheFont.getTruncatedString(text, MaxValueWidth);
            ((ColumnTextMenuItem *)mpItem[SLOT_NAME])->setText(text, 1, ValueX, mpValueProperties);
            strcpy(text, CURRENT_CUSTOM_SKATER.Hometown);
            mpValueProperties->TheFont.getTruncatedString(text, MaxValueWidth);
            ((ColumnTextMenuItem *)mpItem[SLOT_HOMETOWN])->setText(text, 1, ValueX, mpValueProperties);

            for (Sint32 i = 0; i < IconCount; i++)
                mpIcon[i]->mHide = 1;

            switch (CURRENT_CUSTOM_SKATER.Style)
            {
            case STYLE_VERT: mpIcon[CAS_ICON_VERT]->mHide = 0; break;
            case STYLE_STREET: mpIcon[CAS_ICON_STREET]->mHide = 0; break;
            case STYLE_ALLAROUND: mpIcon[CAS_ICON_ALLAROUND]->mHide = 0; break;
            }
            switch (CURRENT_CUSTOM_SKATER.Stance)
            {
            case StanceGoofy: mpIcon[CAS_ICON_GOOFY]->mHide = 0; break;
            case StanceRegular: mpIcon[CAS_ICON_REGULAR]->mHide = 0; break;
            }

            Sint32 weight = CURRENT_CUSTOM_SKATER.Weight;
            Sint32 pounds = weight * weight * NormalPounds / FullBuildSquared;
            if (CURRENT_CUSTOM_SKATER.Build == KidBuild) pounds >>= 1;
            sprintf(text, "%d %s", pounds, GameText.pLbs);
            ((ColumnTextMenuItem *)mpItem[SLOT_WEIGHT])->setText(text, 1, ValueX, mpValueProperties);

            for (Sint32 i = 0; i < MaxMenuItems; i++)
            {
                if (mpItem[i] != 0)
                {
                    Sint32 lineX = mpItem[i]->X;
                    Sint32 lineY = mpItem[i]->Y + mpItem[i]->H + 2;
                    if (i != SLOT_STYLE && i != SLOT_STANCE) DrawColoredBox2(lineX, lineY, 224, 1, 64, 64, 128);

                    if (Xblanks % ArrowBlinkPeriod > ArrowBlinkPeriod / 2)
                    {
                        if (mpItem[i]->ID == PERSONALINFO_STYLE && mpMenu->getHighlighted() == PERSONALINFO_STYLE)
                        {
                            mpLeftArrow->draw(162, 100, 0);
                            mpRightArrow->draw(242, 100, 0);
                        }
                        else if (mpItem[i]->ID == PERSONALINFO_STANCE && mpMenu->getHighlighted() == PERSONALINFO_STANCE)
                        {
                            mpLeftArrow->draw(162, 128, 0);
                            mpRightArrow->draw(242, 128, 0);
                        }
                    }
                }
            }

            mpMenu->draw();
            ScreenElementList::draw(mScreenX + x, mScreenY + y);
        }
    }
}

/** Highlight the first item. */
void BioWindow::ResetMenu()
{
    mpMenu->resetMenu();
}

/** Test whether the letters for a name are shown. */
bool BioWindow::IsEnteringName()
{
    return mState == STATE_ENTERING_NAME;
}

/**
 * Test whether the skater has the name of a person who made the game, and set
 * the age to that of the person. Without the cheat for it nobody is found.
 */
bool BioWindow::is_team_member()
{
    if (Cheat_SkateTeam)
    {
        for (SCustomInfo *pMember = SkateTeam; pMember->Name[0] != 0; pMember++)
        {
            if (Utils_CompareStrings(CURRENT_CUSTOM_SKATER.Name, pMember->Name, CompareWholeString))
            {
                ((NumberMenuItem *)mpItem[SLOT_AGE])->setValue(pMember->Age);
                return true;
            }
        }
    }
    return false;
}
