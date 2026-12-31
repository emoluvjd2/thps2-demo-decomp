// STATSWINDOW.cpp -- The list of a skater's skills, where points are bought,
// and the panel beside it that shows what they cost.

#include "TYPES.h"
#include "STATSWINDOW.h"
#include "CAREER.h"
#include "DIALOGBOX.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MENU.h"
#include "PAD.h"
#include "PLAYERS.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "STATS.h"
#include <STDIO.H>
#include "SCREENELEMENTS.h"
#include "FRONTTOOLS.h"

/** Menu item that leaves the list of skills. */
static const Sint32 ContinueItem = -1;

/** Y of the first line of the list of skills, and the way to the next line. */
static const Sint32 FirstSkillY = 47;
static const Sint32 SkillLineHeight = 13;

/** Build the list of skills, its fonts and pictures, and the panel beside it. */
StatsWindow::StatsWindow(Sint32 homeX, Sint32 homeY) : ScreenElementList(homeX, homeY, StartAtHome, StartAtHome)
{
    mMenuFont = *FontManager::GetFont("s2menu1.fnt");
    mMenuFont.JustX = JUST_LEFT;
    mMenuFont.JustY = JUST_BASELINE;
    mMenuFont.setRGB(128, 128, 128);
    mMenuFont.Shadow = false;
    mMenuFont.SpaceX = 0;
    mMenuFont.SpaceY = 0;
    mMenuFont.Scale = NormalTextScale;

    mNumberFont = *FontManager::GetFont("s2font3.fnt");
    mNumberFont.JustX = JUST_RIGHT;
    mNumberFont.JustY = JUST_BASELINE;
    mNumberFont.setRGB(128, 128, 128);
    mNumberFont.Shadow = false;
    mNumberFont.SpaceX = 0;

    mDialogFont = *FontManager::GetFont("s2font1.fnt");
    mDialogFont.JustX = JUST_CENTER;
    mDialogFont.JustY = JUST_BASELINE;
    mDialogFont.setRGB(128, 128, 128);
    mDialogFont.Shadow = false;
    mDialogFont.SpaceX = 0;
    mDialogFont.SpaceY = 0;
    mDialogFont.Scale = NormalTextScale;

    mpDots = new Sprite2("s2dots.bmp", 1, 0, 0);
    mpDots->removeFromMemory();

    mpLeftArrow = new Sprite2("s2arrow6.bmp", 1, 0, 0);
    mpLeftArrow->JustX = JUST_RIGHT;
    mpLeftArrow->JustY = JUST_CENTER;
    mpLeftArrow->removeFromMemory();

    mpRightArrow = new Sprite2("s2arrow7.bmp", 1, 0, 0);
    mpRightArrow->JustX = JUST_LEFT;
    mpRightArrow->JustY = JUST_CENTER;
    mpRightArrow->removeFromMemory();

    mpLevelUpWindow = new LevelUpWindow(&mMenuFont, &mNumberFont, 301, 161, StartAtHome, StartAtHome);
    addItem(mpLevelUpWindow);

    mpDialogBox = 0;
    mDialogResult = WINDOW_OPEN;
    set_up_menu();
}

/** Delete the menu, its items and pictures, and an open question. */
StatsWindow::~StatsWindow()
{
    delete mpMenu;
    delete mpMenuProps;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mpDialogBox;
    delete mpDots;
    delete mpLeftArrow;
    delete mpRightArrow;
}

/**
 * Handle the answer to an open question, or the X and Triangle buttons.
 * X on the last item asks first when points were bought, and always for a built
 * skater whose first points are not settled yet; on a skill it moves on to the
 * next one.  Triangle asks when points were bought, except for such a skater:
 * there it leaves without a question.
 *
 * @return WINDOW_OPEN, or how the window was left.
 */
Sint32 StatsWindow::handlePress()
{
    if (mpDialogBox != 0)
    {
        Sint32 answer = mpDialogBox->processPress(Menu_GetPress(0, false), BothPads);
        if (answer == DIALOG_YES)
        {
            CommitPurchase();
            delete mpDialogBox;
            mpDialogBox = 0;
            if (IsInitialCustomSkaterRevision(FrontEnd2_SkaterManager.GetSkaterID())) CURRENT_CUSTOM_SKATER.HasPoints = false;
            return mDialogResult;
        }
        if (answer == DIALOG_NO)
        {
            delete mpDialogBox;
            mpDialogBox = 0;
        }
    }
    else
    {
        if (Pad[0].X.Triggered)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            Pad[0].X.Triggered = 0;
            if (mpMenu->getHighlighted() == ContinueItem)
            {
                if (mpLevelUpWindow->PointsChanged() || IsInitialCustomSkaterRevision(FrontEnd2_SkaterManager.GetSkaterID()))
                {
                    mpDialogBox = new DialogBox(&mDialogFont, mpLevelUpWindow->GetConfirmationMessage(), 256, 120);
                    mDialogResult = WINDOW_ACCEPTED;
                }
                else
                {
                    CURRENT_CUSTOM_SKATER.HasPoints = false;
                    return WINDOW_ACCEPTED;
                }
            }
            else
            {
                mpMenu->processPress(PressDown);
            }
        }
        if (Pad[0].Triangle.Triggered)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Pad[0].Triangle.Triggered = 0;
            if (mpLevelUpWindow->PointsChanged())
            {
                if (!IsInitialCustomSkaterRevision(FrontEnd2_SkaterManager.GetSkaterID()))
                {
                    mpDialogBox = new DialogBox(&mDialogFont, mpLevelUpWindow->GetConfirmationMessage(), 256, 120);
                    mDialogResult = WINDOW_CLOSED;
                }
                else
                {
                    return WINDOW_CLOSED;
                }
            }
            else
            {
                return WINDOW_CLOSED;
            }
        }
    }
    return WINDOW_OPEN;
}

/** Draw the question, the menu and the panel, unless the window is hidden. */
void StatsWindow::draw(Sint32 x, Sint32 y)
{
    if (!mHide)
    {
        if (mpDialogBox != 0) mpDialogBox->draw();
        mpMenu->draw();
        ScreenElementList::draw(mScreenX + x, mScreenY + y);
    }
}

/** Move through the menu while no question is open, and update the panel. */
void StatsWindow::update()
{
    if (!mHide)
    {
        if (mpDialogBox == 0)
        {
            if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            mpMenu->processPress(Menu_GetPress(0, false));
            mpMenu->update();
            mpLevelUpWindow->refresh();
        }
        ScreenElementList::update();
    }
}

/** Build the menu: one item for each skill and one to continue. */
void StatsWindow::set_up_menu()
{
    mpMenu = new ScrollingMenu2(42, FirstSkillY, 239, 150, JUST_LEFT, 3, 6, true);
    mpMenu->DrawLines = true;

    mpMenuProps = new TextMenuProperties;
    mpMenuProps->TheFont = mMenuFont;
    mpMenuProps->TheFont.JustX = JUST_RIGHT;
    mpMenuProps->TheFont.JustY = JUST_BASELINE;
    mpMenuProps->TheFont.setRGB(255, 96, 32);
    mpMenuProps->TheFont.Shadow = false;
    mpMenuProps->TheFont.SpaceX = 0;
    mpMenuProps->TheFont.SpaceY = 0;
    mpMenuProps->BigScale = LargeTextScale;
    mpMenuProps->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    mpMenuItem[0] = new StatsMenuItem(STATS_AIR, GameText.pStatAir, *mpMenuProps, mpDots, pProgress->Stats[STATS_AIR], mpLeftArrow, mpRightArrow);
    mpMenuItem[1] = new StatsMenuItem(STATS_HANGTIME, GameText.pStatHangTime, *mpMenuProps, mpDots, pProgress->Stats[STATS_HANGTIME], mpLeftArrow, mpRightArrow);
    mpMenuItem[2] = new StatsMenuItem(STATS_OLLIE, GameText.pStatOllie, *mpMenuProps, mpDots, pProgress->Stats[STATS_OLLIE], mpLeftArrow, mpRightArrow);
    mpMenuItem[3] = new StatsMenuItem(STATS_SPEED, GameText.pStatSpeed, *mpMenuProps, mpDots, pProgress->Stats[STATS_SPEED], mpLeftArrow, mpRightArrow);
    mpMenuItem[4] = new StatsMenuItem(STATS_SPIN, GameText.pStatSpin, *mpMenuProps, mpDots, pProgress->Stats[STATS_SPIN], mpLeftArrow, mpRightArrow);
    mpMenuItem[5] = new StatsMenuItem(STATS_LANDING, GameText.pStatLanding, *mpMenuProps, mpDots, pProgress->Stats[STATS_LANDING], mpLeftArrow, mpRightArrow);
    mpMenuItem[6] = new StatsMenuItem(STATS_SWITCH, GameText.pStatSwitch, *mpMenuProps, mpDots, pProgress->Stats[STATS_SWITCH], mpLeftArrow, mpRightArrow);
    mpMenuItem[7] = new StatsMenuItem(STATS_RAILBALANCE, GameText.pStatRailBalance, *mpMenuProps, mpDots, pProgress->Stats[STATS_RAILBALANCE], mpLeftArrow, mpRightArrow);
    mpMenuItem[8] = new StatsMenuItem(STATS_LIPBALANCE, GameText.pStatLipBalance, *mpMenuProps, mpDots, pProgress->Stats[STATS_LIPBALANCE], mpLeftArrow, mpRightArrow);
    mpMenuItem[9] = new StatsMenuItem(STATS_MANUALS, GameText.pStatManuals, *mpMenuProps, mpDots, pProgress->Stats[STATS_MANUALS], mpLeftArrow, mpRightArrow);

    char text[32];
    sprintf(text, "         %s", GameText.pContinue);
    mpMenuItem[10] = new TextMenuItem(ContinueItem, text, *mpMenuProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0) mpMenu->addItem(mpMenuItem[i]);
    }

    mpMenu->activate();

    for (Sint32 i = 0; i < MaxMenuItems - 1; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            if (mpMenuItem[i]->ID == ContinueItem)
                mpMenuItem[i]->setXY(mpMenuItem[i]->X + 60, 60 + i * SkillLineHeight);
            else
                mpMenuItem[i]->setXY(mpMenuItem[i]->X, FirstSkillY + i * SkillLineHeight);
        }
    }
}

/** Highlight the first skill. */
void StatsWindow::ResetMenu()
{
    mpMenu->resetMenu();
}

/**
 * Take the points of a built skater's old style from the skills and give
 * those of its present style, then show the points added on top of them.
 */
void StatsWindow::ChangeStyle(Sint32 oldStyle)
{
    Sint32 slot = FrontEnd2_SkaterManager.GetCustomSkaterID();
    SCharacterProgress *pProgress = Career_GetCharacterProgress(GetCustomSkaterIndex(slot));
    Uint8 *oldModifiers = StatModifiers[oldStyle];
    Uint8 *modifiers = StatModifiers[GCareer.CustomSkaterInfo[slot].Style];

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        pProgress->Stats[i] -= oldModifiers[i];
        pProgress->Stats[i] += modifiers[i];
    }

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            Sint32 stat = mpMenuItem[i]->ID;
            if (stat >= 0 && stat < NUMSTATS)
            {
                Sint32 added = GCareer.CustomSkaterInfo[slot].AddedSkill[stat];
                if (added + pProgress->Stats[stat] >= MaxSkillPoints) added = MaxSkillPoints - pProgress->Stats[stat];
                ((StatsMenuItem *)mpMenuItem[i])->setValues(pProgress->Stats[stat], pProgress->Stats[stat] + added);
            }
        }
    }
}

/** Show the points bought as owned, and make them the start of the next purchase. */
void StatsWindow::CommitPurchase()
{
    Sint32 skater = GetCustomSkaterIndex(FrontEnd2_SkaterManager.GetCustomSkaterID());
    SCharacterProgress *pProgress = Career_GetCharacterProgress(skater);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            Sint32 stat = mpMenuItem[i]->ID;
            if (stat >= 0 && stat < NUMSTATS)
            {
                Sint32 skill = pProgress->Stats[stat];
                ((StatsMenuItem *)mpMenuItem[i])->setValues(skill, skill);
            }
        }
    }
    mpLevelUpWindow->SetSkater(skater);
}

/** Build the panel: cash, the price of a point or the free points left, and a frame. */
LevelUpWindow::LevelUpWindow(Font *pTitleFont, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    /** The first two places stay empty. */
    enum { ElementCount = 8 };
    ScreenElement *pElement[ElementCount];
    for (Sint32 i = 0; i < ElementCount; i++)
        pElement[i] = 0;

    mpCashItem = 0;
    mpNextPointItem = 0;
    mpPointsLeft = 0;

    Sint32 y = 23;
    pElement[2] = new TextScreenElement(GameText.pCashTotal, pTitleFont, 13, y, StartAtHome, StartAtHome);
    ScoreScreenElement *pCash = new ScoreScreenElement(0, pFont, 182, y);
    pElement[3] = pCash;
    mpCashItem = pCash;
    y += 12;
    TextScreenElement *pPriceText = new TextScreenElement(GameText.pNextPoint, pTitleFont, 13, y, StartAtHome, StartAtHome);
    pElement[4] = pPriceText;
    mpPriceText = pPriceText;
    ScoreScreenElement *pPrice = new ScoreScreenElement(0, pFont, 182, y);
    pElement[5] = pPrice;
    mpNextPointItem = pPrice;
    TextScreenElement *pPointsLeft = new TextScreenElement("TEMP", pFont, 182, y, StartAtHome, StartAtHome);
    pElement[6] = pPointsLeft;
    mpPointsLeft = pPointsLeft;
    pElement[7] = new SpriteScreenElement("s2win6.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);

    for (Sint32 i = 0; i < ElementCount; i++)
    {
        if (pElement[i] != 0) addItem(pElement[i]);
    }

    SetSkater(FrontEnd2_SkaterManager.GetSkaterID());
}

/** Remember the skills and cash a skater has now, and show them. */
void LevelUpWindow::SetSkater(Sint32 skater)
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(skater);

    for (Sint32 i = 0; i < NUMSTATS; i++)
        mInitialPoints[i] = pProgress->Stats[i];
    mInitialCash = pProgress->Cash;
    refresh();
}

/** Delete the panel with its texts. */
LevelUpWindow::~LevelUpWindow()
{
}

/**
 * Show the skater's cash, with the price of the next point below it. For a built
 * skater whose first points are not settled yet, the free points that are left
 * stand in place of the price.
 */
void LevelUpWindow::refresh()
{
    if (mpCashItem != 0) mpCashItem->setValue(Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Cash);

    if (IsInitialCustomSkaterRevision(FrontEnd2_SkaterManager.GetSkaterID()))
    {
        mpNextPointItem->mHide = 1;
        mpPointsLeft->mHide = 0;
    }
    else
    {
        mpNextPointItem->mHide = 0;
        mpPointsLeft->mHide = 1;
    }

    if (!mpNextPointItem->mHide)
    {
        mpPriceText->setString(GameText.pNextPoint);
        mpNextPointItem->setValue(Career_GetPointCost());
    }

    if (!mpPointsLeft->mHide)
    {
        Sint32 slot = GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID());
        char text[32];

        mpPriceText->setString(GameText.pInitialPointsLeft);
        sprintf(text, "%d", GCareer.CustomSkaterInfo[slot].PointsLeft);
        mpPointsLeft->setString(text);
    }
}

/**
 * Take the points of the skater's old style from the skills and give those of
 * the present style, both in the career and in the skills remembered here.
 * Nothing calls this.
 */
void LevelUpWindow::ChangeStyle(Sint32 oldStyle)
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    Uint8 *oldModifiers = StatModifiers[oldStyle];
    Uint8 *modifiers;

    if (!(Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM))
        modifiers = StatModifiers[Stats[FrontEnd2_SkaterManager.GetSkaterID()].Ability[SkaterStyleSlot]];
    else
        modifiers = StatModifiers[CURRENT_CUSTOM_SKATER.Style];

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        pProgress->Stats[i] -= oldModifiers[i];
        mInitialPoints[i] -= oldModifiers[i];
        pProgress->Stats[i] += modifiers[i];
        mInitialPoints[i] += modifiers[i];
    }
}

/** Test whether points were bought since the skater was set. */
bool LevelUpWindow::PointsChanged()
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    Sint32 oldTotal = 0;
    Sint32 total = 0;

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        oldTotal += mInitialPoints[i];
        total += pProgress->Stats[i];
    }
    return total != oldTotal;
}

/**
 * Return the question to ask before the points are kept: how many of the
 * first points were used and how many will be lost, or what was spent.
 */
char *LevelUpWindow::GetConfirmationMessage()
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    Sint32 oldTotal = 0;
    Sint32 total = 0;

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        oldTotal += mInitialPoints[i];
        total += pProgress->Stats[i];
    }

    if (IsInitialCustomSkaterRevision(FrontEnd2_SkaterManager.GetSkaterID()))
    {
        Sint32 bought = total - oldTotal;
        Sint32 left = FreeSkillPoints - bought;

        if (bought <= 0)
            sprintf(mConfirmationMsg, GameText.pSureYouWantToExit);
        else
            sprintf(mConfirmationMsg, GameText.pUseInitialPoints, bought, bought != 1 ? "s" : "");
        if (left != 0) sprintf(mConfirmationMsg, GameText.pUnusedPointsWillBeLost, mConfirmationMsg, left, left != 1 ? "s" : "");
    }
    else
    {
        sprintf(mConfirmationMsg, GameText.pSpendOnPoints, mInitialCash - pProgress->Cash, total - oldTotal, total - oldTotal == 1 ? "" : "s");
    }
    return mConfirmationMsg;
}
