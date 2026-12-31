// RECORDS.cpp -- The gap checklist and the high scores of the options screen.

#include "TYPES.h"
#include "globals.h"
#include "RECORDS.h"
#include "CAREER.h"
#include "EDITORGLOBAL.h"
#include "GLEVEL.h"
#include "LEVELPREVIEW.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MENU.h"
#include "OPTIONS.h"
#include "PAD.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "SPOOLER.h"
#include "STATS.h"
#include "STATSTABLE.h"
#include "TRIG.h"
#include "UTILS.h"
#include <STDIO.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "FRONTTOOLS.h"

/** Letters that fit into a menu item, with the terminator. */
static const Sint32 ItemTextSize = 32;

/** Level shown before the first, and when a window is to be filled again. */
static const Sint32 NoLevelShown = -1;

/** Lines of the high scores: the first one, and the way to the next. */
static const Sint32 FirstScoreY = 88;
static const Sint32 ScoreLineHeight = 16;

/** Take the square brackets out of a gap's name. They are shown only for a gap that was found. */
static void RemoveBrackets(char *pName)
{
    Sint32 length = 0;
    for (Sint32 i = 0; i < strlen(pName); i++)
    {
        if (pName[i] != '[' && pName[i] != ']') pName[length++] = pName[i];
    }
    pName[length] = 0;
}

/** Go a number of levels forward or back, from one end of the list to the other. */
static inline void StepLevel(Sint32 &level, Sint32 step)
{
    level += step;
    if (level > CUSTOMLEVEL)
        level = 0;
    else if (level < 0)
        level = CUSTOMLEVEL;
}

/** Test whether a level is one of the two secret ones and not open yet. */
static bool IsSecretLevel(Sint32 level)
{
    return (level == LEVEL_CHOPPER_DROP && !Career_LevelOpen(LEVEL_CHOPPER_DROP, GAME_SINGLE)) ||
           (level == LEVEL_SKATE_HEAVEN && !Career_LevelOpen(LEVEL_SKATE_HEAVEN, GAME_SINGLE));
}

/**
 * Build the gap checklist. It opens on the level played last, or on the first one
 * after it that has gaps and is not secret.
 *
 * @param pFont  Font of the list.
 * @param homeX  X the window eases toward and rests at.
 * @param homeY  Y the window eases toward and rests at.
 * @param screenX  X the window starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the window starts at, or StartAtHome to start at homeY.
 */
GapChecklistWindow::GapChecklistWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mpFont = pFont;
    mCurrentLevel = NoLevelShown;
    mDesiredLevel = GLevel;
    while (IsSecretLevel(mDesiredLevel) || mDesiredLevel == CUSTOMLEVEL)
    {
        StepLevel(mDesiredLevel, 1);
    }

    mpMenu = 0;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    mPromptFont = *FontManager::GetFont("s2font2.fnt");
    mPromptFont.JustX = JUST_LEFT;
    mPromptFont.JustY = JUST_BASELINE;
    mPromptFont.R = 128;
    mPromptFont.G = 128;
    mPromptFont.B = 128;
    mPromptFont.Shadow = false;
    mPromptFont.SpaceX = 0;

    mTitleFont = *pFont;
    mTitleFont.JustX = JUST_CENTER;
    mTitleFont.Scale = SmallTextScale;
    mTitleFont.setRGB(TitleRed, TitleGreen, TitleBlue);

    mScrollPrompt = new PromptScreenElement("s2prmpt5.bmp", GameText.pScroll, &mPromptFont, 82, PromptY, StartAtHome, HiddenPromptY);
    addItem(mScrollPrompt);
    mChangePrompt = new PromptScreenElement("s2prmpt4.bmp", GameText.pChangeLevel, &mPromptFont, 184, PromptY, StartAtHome, HiddenPromptY);
    addItem(mChangePrompt);
    mBackPrompt = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mPromptFont, 363, PromptY, StartAtHome, HiddenPromptY);
    addItem(mBackPrompt);

    mFoundProps = new TextMenuProperties;
    mFoundProps->TheFont = *pFont;
    mFoundProps->TheFont.R = 128;
    mFoundProps->TheFont.G = 128;
    mFoundProps->TheFont.B = 128;
    mFoundProps->TheFont.Scale = SmallTextScale;
    mFoundProps->TheFont.JustX = JUST_LEFT;
    mFoundProps->BigScale = SmallTextScale;
    mFoundProps->NormalScale = HalfTextScale;

    mHeadingProps = new TextMenuProperties;
    *mHeadingProps = *mFoundProps;
    mHeadingProps->TheFont.JustX = JUST_CENTER;
    mHeadingProps->SelectedR = GoldRed;
    mHeadingProps->SelectedG = GoldGreen;
    mHeadingProps->SelectedB = GoldBlue;
    mHeadingProps->NormalR = GoldRed;
    mHeadingProps->NormalG = GoldGreen;
    mHeadingProps->NormalB = GoldBlue;

    mMissingProps = new TextMenuProperties;
    *mMissingProps = *mFoundProps;
    mMissingProps->SelectedR = DimGoldRed;
    mMissingProps->NormalR = DimGrayLevel;
    mMissingProps->SelectedG = DimGoldGreen;
    mMissingProps->NormalG = DimGrayLevel;
    mMissingProps->SelectedB = DimGoldBlue;
    mMissingProps->NormalB = DimGrayLevel;
    mMissingProps->BigScale = SmallTextScale;
    mMissingProps->NormalScale = HalfTextScale;

    mpLevelName = new NameScreenElement("TEMP", &mTitleFont, true, 140, 56, StartAtHome, StartAtHome);
    addItem(mpLevelName);
    mpGapCount = new NameScreenElement("TEMP", &mTitleFont, true, 140, 70, StartAtHome, StartAtHome);
    addItem(mpGapCount);

    mLeftArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mLeftArrow->JustX = JUST_RIGHT;
    mLeftArrow->removeFromMemory();
    mRightArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mRightArrow->JustX = JUST_LEFT;
    mRightArrow->removeFromMemory();

    mUnused = 0;
    Spooler::SpoolMgr->Reset();
    mpVideoElement = new VideoScreenElement(mDesiredLevel, false, 282, -7, StartAtHome, StartAtHome);
    addItem(mpVideoElement);
    Spooler::SpoolMgr->Spooool();
}

/** Free the list and its entries, and stop loading the level pictures. */
GapChecklistWindow::~GapChecklistWindow()
{
    delete mpMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mFoundProps;
    delete mHeadingProps;
    delete mMissingProps;
    Spooler::SpoolMgr->Reset();
    delete mLeftArrow;
    delete mRightArrow;
}

/**
 * Make the list again when another level is chosen: the gaps of that level under
 * their headings, with the points only for the ones that were found, and the
 * count above it.
 */
void GapChecklistWindow::update()
{
    Spooler::SpoolMgr->Update();
    if (mCurrentLevel != mDesiredLevel)
    {
        if (mpMenu)
        {
            delete mpMenu;
            mpMenu = 0;
        }
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpMenuItem[i])
            {
                delete mpMenuItem[i];
                mpMenuItem[i] = 0;
            }
        }

        mpMenu = new ScrollingMenu2(60, 74, 512, 120, JUST_LEFT, 3, -2, true);
        mpMenu->Overlap = false;

        Sint32 count = 0;
        Sint32 oldLevel = GLevel;
        SGapTrick *pGap = GapTricks = GameGapTricks;
        GLevel = mDesiredLevel;
        Sint32 found = 0;
        Sint32 total = 0;
        char text[256];
        char score[32];
        for (; pGap->Flags; pGap++)
        {
            if (pGap->Type == HeadingId)
            {
                SGapTrick *pNext = pGap + 1;
                if (pNext && Career_GapActive(pNext))
                {
                    mpMenuItem[count] = new TextMenuItem(HeadingId, pGap->Name, *mHeadingProps);
                    count++;
                }
            }
            else if (Career_GapActive(pGap))
            {
                Sint32 got = Career_AnyoneGotGap(pGap);
                strcpy(text, pGap->Name);
                if (got)
                {
                    sprintf(score, "%d", pGap->Score);
                    found++;
                }
                else
                {
                    strcpy(score, "?");
                }
                total++;
                if (strlen(text) >= ItemTextSize) text[ItemTextSize - 1] = 0;

                if (got)
                {
                    ColumnTextMenuItem *pItem = new ColumnTextMenuItem(pGap->Score, text, *mFoundProps, 2, 0, 0);
                    mpMenuItem[count] = pItem;
                    pItem->setText(score, 1, 360, mFoundProps);
                }
                else
                {
                    RemoveBrackets(text);
                    ColumnTextMenuItem *pItem = new ColumnTextMenuItem(pGap->Score, text, *mMissingProps, 2, 0, 0);
                    mpMenuItem[count] = pItem;
                    pItem->setText(score, 1, 360, mMissingProps);
                }
                count++;
            }
        }
        sort();
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpMenuItem[i]) mpMenu->addItem(mpMenuItem[i]);
        }
        GLevel = oldLevel;
        mpMenu->activate();

        sprintf(text, "%s", Levels[mDesiredLevel].pLevelName);
        mTitleFont.getTruncatedString(text, 256);
        mpLevelName->setString(text);
        sprintf(text, GameText.pGapsFound, found, total);
        mpGapCount->setString(text);
        mpVideoElement->SetLevel(mDesiredLevel);
        mCurrentLevel = mDesiredLevel;
    }
    ScreenElementList::update();
}

/**
 * Change the level with left and right, passing the secret levels and the
 * player's park, and scroll and draw the list. R2 makes the list again.
 */
void GapChecklistWindow::draw(Sint32 x, Sint32 y)
{
    Sint32 step = 0;

    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered || Pad[0].Right.Triggered || Pad[1].Right.Triggered || Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered ||
        Pad[1].Down.Triggered)
        SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered)
    {
        step = -1;
        Pad[0].Left.Triggered = 0;
        Pad[1].Left.Triggered = 0;
    }
    else if (Pad[0].Right.Triggered || Pad[1].Right.Triggered)
    {
        step = 1;
        Pad[0].Right.Triggered = 0;
        Pad[1].Right.Triggered = 0;
    }

    do
    {
        StepLevel(mDesiredLevel, step);
    } while (IsSecretLevel(mDesiredLevel) || mDesiredLevel == CUSTOMLEVEL);

    if (Pad[0].RightTwo.Triggered)
    {
        Pad[0].RightTwo.Triggered = 0;
        mCurrentLevel = NoLevelShown;
    }

    if (mpMenu)
    {
        mpMenu->draw();
        mpMenu->processPress(Menu_GetAnyPress());
        mpMenu->update();
    }
    DrawSync(0);

    if (Xblanks % ArrowBlinkPeriod > ArrowBlinkPeriod / 2)
    {
        mLeftArrow->draw(30, 120, 0);
        mRightArrow->draw(462, 120, 0);
    }
    ScreenElementList::draw(x, y);
}

/** The checklist itself takes no buttons. */
Sint32 GapChecklistWindow::handlePress()
{
    return OPTIONS_WAITING;
}

/** Put the entries from first to last in order of their points. */
void GapChecklistWindow::sort_it(Sint32 first, Sint32 last)
{
    if (first >= last) return;

    bool sorted = false;
    while (!sorted)
    {
        for (Sint32 i = first; i <= last - 1; i++)
        {
            VMenuItem *pItem = mpMenuItem[i];
            VMenuItem *pNext = mpMenuItem[i + 1];
            if (pItem->ID > pNext->ID)
            {
                mpMenuItem[i] = pNext;
                mpMenuItem[i + 1] = pItem;
            }
        }
        sorted = true;
        for (Sint32 i = first; i <= last - 1; i++)
        {
            if (mpMenuItem[i]->ID > mpMenuItem[i + 1]->ID) sorted = false;
        }
    }
}

/** Sort the gaps under each heading by their points. */
void GapChecklistWindow::sort()
{
    Sint32 first = 0;
    Sint32 last = -1;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i])
        {
            if (mpMenuItem[i]->ID == HeadingId)
            {
                sort_it(first, last);
                first = i + 1;
            }
            else
            {
                last = i;
            }
        }
    }
    sort_it(first, last);
}

/**
 * Build the high scores. They open on the level played last, or on the next one
 * that is not secret; the player's park is passed while it is empty.
 *
 * @param pFont  Font of the list.
 * @param homeX  X the window eases toward and rests at.
 * @param homeY  Y the window eases toward and rests at.
 * @param screenX  X the window starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the window starts at, or StartAtHome to start at homeY.
 */
HighScoreWindow::HighScoreWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mInitialsFont = *pFont;
    mInitialsFont.JustX = JUST_CENTER;
    mInitialsFont.Scale = SmallTextScale;
    mNameFont = *pFont;
    mNameFont.FixedWidth = 0;
    mNameFont.JustX = JUST_LEFT;
    mNameFont.Scale = SmallTextScale;
    mScoreFont = *pFont;
    mScoreFont.FixedWidth = 1;
    mScoreFont.JustX = JUST_RIGHT;
    mScoreFont.SpaceX = 5;
    mScoreFont.Scale = SmallTextScale;
    mTitleFont = *pFont;
    mTitleFont.JustX = JUST_CENTER;
    mTitleFont.Scale = SmallTextScale;
    mTitleFont.setRGB(TitleRed, TitleGreen, TitleBlue);

    mCurrentLevel = NoLevelShown;
    mDesiredLevel = GLevel;
    while (IsSecretLevel(mDesiredLevel) || (mDesiredLevel == CUSTOMLEVEL && EmptyCustomPark))
    {
        StepLevel(mDesiredLevel, 1);
    }

    for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
    {
        mpInitialsEntry[i] = new InitialsScreenElement(&mInitialsFont, 128, FirstScoreY + i * ScoreLineHeight, StartAtHome, StartAtHome);
        addItem(mpInitialsEntry[i]);
        mpNameEntry[i] = new TextScreenElement("TEST NAME", &mNameFont, 256, FirstScoreY + i * ScoreLineHeight, StartAtHome, StartAtHome);
        addItem(mpNameEntry[i]);
        mpScoreEntry[i] = new TextScreenElement("TEST SCORE", &mScoreFont, 384, FirstScoreY + i * ScoreLineHeight, StartAtHome, StartAtHome);
        addItem(mpScoreEntry[i]);
    }

    mLeftArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mLeftArrow->JustX = JUST_RIGHT;
    mLeftArrow->removeFromMemory();
    mRightArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mRightArrow->JustX = JUST_LEFT;
    mRightArrow->removeFromMemory();

    mPromptFont = *FontManager::GetFont("s2font2.fnt");
    mPromptFont.JustX = JUST_LEFT;
    mPromptFont.JustY = JUST_BASELINE;
    mPromptFont.R = 128;
    mPromptFont.G = 128;
    mPromptFont.B = 128;
    mPromptFont.Shadow = false;
    mPromptFont.SpaceX = 0;

    mChangePrompt = new PromptScreenElement("s2prmpt4.bmp", GameText.pChangeLevel, &mPromptFont, 133, PromptY, StartAtHome, HiddenPromptY);
    addItem(mChangePrompt);
    mBackPrompt = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mPromptFont, 312, PromptY, StartAtHome, HiddenPromptY);
    addItem(mBackPrompt);

    mpLevelName = new NameScreenElement("TEMP", &mTitleFont, true, 140, 56, StartAtHome, StartAtHome);
    addItem(mpLevelName);
    addItem(new NameScreenElement("HIGH SCORES", &mTitleFont, true, 140, 70, StartAtHome, StartAtHome));

    mUnused = 0;
    Spooler::SpoolMgr->Reset();
    mpVideoElement = new VideoScreenElement(mDesiredLevel, false, 282, -7, StartAtHome, StartAtHome);
    addItem(mpVideoElement);
    Spooler::SpoolMgr->Spooool();
}

/** Stop loading the level pictures and free the arrows. */
HighScoreWindow::~HighScoreWindow()
{
    Spooler::SpoolMgr->Reset();
    delete mLeftArrow;
    delete mRightArrow;
}

/**
 * Show the scores of the chosen level. When the level has changed, the lines fly
 * in from both sides by turns.
 */
void HighScoreWindow::update()
{
    char text[32];

    Spooler::SpoolMgr->Update();
    if (mCurrentLevel != mDesiredLevel)
    {
        for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
        {
            if (i & 1)
            {
                mpInitialsEntry[i]->mHomeX = -288;
                mpInitialsEntry[i]->SnapToHomeX();
                mpInitialsEntry[i]->mHomeX = 106;
                mpNameEntry[i]->mHomeX = -192;
                mpNameEntry[i]->SnapToHomeX();
                mpNameEntry[i]->mHomeX = 192;
                mpScoreEntry[i]->mHomeX = -64;
                mpScoreEntry[i]->SnapToHomeX();
                mpScoreEntry[i]->mHomeX = 448;
            }
            else
            {
                mpInitialsEntry[i]->mHomeX = 544;
                mpInitialsEntry[i]->SnapToHomeX();
                mpInitialsEntry[i]->mHomeX = 106;
                mpNameEntry[i]->mHomeX = 576;
                mpNameEntry[i]->SnapToHomeX();
                mpNameEntry[i]->mHomeX = 192;
                mpScoreEntry[i]->mHomeX = 832;
                mpScoreEntry[i]->SnapToHomeX();
                mpScoreEntry[i]->mHomeX = 448;
            }
        }
        sprintf(text, "%s", Levels[mDesiredLevel].pLevelName);
        mTitleFont.getTruncatedString(text, 256);
        mpLevelName->setString(text);
        mpVideoElement->SetLevel(mDesiredLevel);
        mCurrentLevel = mDesiredLevel;
    }

    for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
    {
        mpInitialsEntry[i]->setInitials(GCareer.HighScore[mCurrentLevel][i].Name[0], GCareer.HighScore[mCurrentLevel][i].Name[1], GCareer.HighScore[mCurrentLevel][i].Name[2]);
        sprintf(text, "%s", Stats[GCareer.HighScore[mCurrentLevel][i].Skater].ShortName);
        mpNameEntry[i]->setString(text);
        sprintf(text, "%d", GCareer.HighScore[mCurrentLevel][i].Score);
        mpScoreEntry[i]->setString(text);
    }
    ScreenElementList::update();
}

/**
 * Change the level with left and right, passing the secret levels and an empty
 * park, and draw the scores.
 */
void HighScoreWindow::draw(Sint32 x, Sint32 y)
{
    Sint32 step = 0;

    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered || Pad[0].Right.Triggered || Pad[1].Right.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered)
    {
        step = -1;
        Pad[0].Left.Triggered = 0;
        Pad[1].Left.Triggered = 0;
    }
    else if (Pad[0].Right.Triggered || Pad[1].Right.Triggered)
    {
        step = 1;
        Pad[0].Right.Triggered = 0;
        Pad[1].Right.Triggered = 0;
    }

    do
    {
        StepLevel(mDesiredLevel, step);
    } while (IsSecretLevel(mDesiredLevel) || (mDesiredLevel == CUSTOMLEVEL && EmptyCustomPark));

    if (Xblanks % ArrowBlinkPeriod > ArrowBlinkPeriod / 2)
    {
        mLeftArrow->draw(50, 120, 0);
        mRightArrow->draw(462, 120, 0);
    }
    ScreenElementList::draw(x, y);
}

/** The high scores themselves take no buttons. */
Sint32 HighScoreWindow::handlePress()
{
    return OPTIONS_WAITING;
}
