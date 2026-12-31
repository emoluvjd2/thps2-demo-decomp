// LEVELGOAL.cpp -- Which levels can be played, and the pictures with their goals.

#include "LEVELPREVIEW.h"
#include "CAREER.h"
#include "DBAPI.h"
#include "FILEIO.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MENU.h"
#include "MEM.h"
#include "PLAYERS.h"
#include "SPOOLER.h"
#include "STATS.h"
#include <STDIO.H>

/** GoalScreenElement::mTargetLevel when there is no level to change to. */
enum { NoTargetLevel = -1 };

/** Growth of the picture of the level before in each frame while it leaves. */
enum { LeavingScaleStep = 400 };

/** The arrows are hidden in the last frames of a blink. */
enum { ArrowHiddenTime = 16 };

/** What Career_LevelNeeds returns for one medal. */
enum { OneMedalNeeded = -1 };

/**
 * Test whether a level can be played in a game mode.
 *
 * The player's own park is open in every mode but the career. A level is only
 * open when all the levels before it are, except the two secret levels for
 * Private Carrera.
 *
 * @param level  Level to test.
 * @param game_mode  Game mode the level would be played in.
 */
bool IsLevelOpen(Sint32 level, Sint32 game_mode)
{
    if (level == CUSTOMLEVEL) return game_mode != GAME_CAREER;

    if ((Stats[Get_Selected_Skater(OnlyPlayer)].Flags & SKATER_PRIVATE_CARRERA) && level >= LEVEL_CHOPPER_DROP) return Career_LevelOpen(level, game_mode) != 0;

    for (Sint32 i = 0; i <= level; i++)
    {
        if (!Career_LevelOpen(i, game_mode)) return false;
    }
    return true;
}

/**
 * Build the pictures with the goals of all levels and ask for their files.
 *
 * Every picture starts as s2levl11.bmp until its own file is loaded, in gray
 * where the level is not open; only the chosen level's picture is put into
 * video memory.
 *
 * @param level  Level shown first.
 * @param gameMode  Game mode the levels would be played in.
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
GoalScreenElement::GoalScreenElement(Sint32 level, Sint32 gameMode, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElement(homeX, homeY, screenX, screenY)
{
    mGameMode = gameMode;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_CENTER;
    mFont2.JustY = JUST_CENTER;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.SpaceY = 0;
    mFont2.Scale = NormalTextScale;

    Uint32 size = FileIO_Open("s2levl11.bmp");
    Uint8 *bmpBuf = (Uint8 *)Mem_New(size, BIGHEAP, 1);
    FileIO_Load(bmpBuf);
    FileIO_Sync();

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        mpSprite[i] = new Sprite2(bmpBuf, 0, 64, 64);
        if (!IsLevelOpen(i, mGameMode)) mpSprite[i]->GrayClut();
        mpSprite[i]->JustX = JUST_CENTER;
        mpSprite[i]->JustY = JUST_CENTER;
    }

    Mem_Delete(bmpBuf);

    mLevel = level;
    mpSprite[mLevel]->pack();
    mW = mpSprite[mLevel]->screenWidth();
    mH = mpSprite[mLevel]->screenHeight();
    mGoalOffsX = mW >> 1;
    mGoalOffsY = mH >> 1;
    mState = STOPPED;
    mTargetLevel = NoTargetLevel;
    mFreeLastCount = 0;

    mpLeftArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpLeftArrow->JustX = JUST_RIGHT;
    mpLeftArrow->JustY = JUST_CENTER;
    mpRightArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpRightArrow->JustX = JUST_LEFT;
    mpRightArrow->JustY = JUST_CENTER;
    mBlinkTime = 0;

    Sint32 order[NUM_LEVEL_VIDEOS];
    Spooler::OrderHelper(order, NUM_LEVEL_VIDEOS, level);

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        char name[16];
        Sint32 num = order[i];
        sprintf(name, "%s", Levels[num].pGoalsImage);
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(name, 0);
    }

    setupMessage();
}

/**
 * Release the pictures and forget the files that were asked for.
 */
GoalScreenElement::~GoalScreenElement()
{
    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
        delete mpSprite[i];
    Spooler::SpoolMgr->Reset();
    delete mpLeftArrow;
    delete mpRightArrow;
}

/**
 * Take over the pictures that have been loaded, and move the picture of the
 * level before away: it grows and slides off ever faster. The text of a level
 * that is not open changes only when that picture has gone.
 */
void GoalScreenElement::update()
{
    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
        {
            void *theData = Spooler::SpoolMgr->GetFile(mSpoolID[i]);
            mpSprite[i]->setData(theData);
            if (!IsLevelOpen(i, mGameMode)) mpSprite[i]->GrayClut();
            Mem_Delete(theData);
        }
    }

    switch (mState)
    {
    case STOPPED:
        if (mTargetLevel != NoTargetLevel)
        {
            mLastLevel = mLevel;
            mLevel = mTargetLevel;
            mTargetLevel = NoTargetLevel;
            mpSprite[mLevel]->pack();
            mLeavingX = 0;
            mLeavingDir = mNextDir;
            mState = SWITCHING;
        }
        break;

    case SWITCHING:
    {
        mpSprite[mLastLevel]->Scale += LeavingScaleStep;

        Sint32 scale_offs = ((mpSprite[mLastLevel]->Scale * mW) >> 13) + (mW >> 1);
        mLeavingX += mLeavingDir;

        if (mLeavingDir > 0)
            mLeavingDir += (mLeavingDir >> 1) + 1;
        else
            mLeavingDir += (mLeavingDir >> 1) - 1;

        if (mLeavingX > scale_offs || mLeavingX < -scale_offs)
        {
            mFreeLastCount = 2;
            mState = WAIT_FOR_UNPACK;
        }
        break;
    }

    case WAIT_FOR_UNPACK:
        if (mFreeLastCount != 0)
        {
            mFreeLastCount--;
            if (mFreeLastCount == 0)
            {
                mpSprite[mLastLevel]->Scale = ONE;
                mpSprite[mLastLevel]->unpack();
                mState = STOPPED;
                setupMessage();
            }
        }
        break;
    }

    if (mBlinkTime == 0) mBlinkTime = ArrowBlinkTime;
    mBlinkTime--;

    ScreenElement::update();
}

/**
 * Write what it takes to open the level that is shown: money or medals in the
 * career, playing the career in the other modes. The player's own park cannot
 * be played in the career at all. An open level has no text.
 */
void GoalScreenElement::setupMessage()
{
    if (!IsLevelOpen(mLevel, mGameMode))
    {
        if (mGameMode == GAME_CAREER)
        {
            Sint32 price = Career_LevelNeeds(mLevel);
            if (mLevel == CUSTOMLEVEL)
            {
                sprintf(mMessage[0], GameText.pCantPlayCustomPark);
                sprintf(mMessage[1], GameText.pInCareerMode);
            }
            else
            {
                if (price >= 0)
                    sprintf(mMessage[0], GameText.pNeedDollars, price);
                else if (price == OneMedalNeeded)
                    sprintf(mMessage[0], GameText.pNeed1Medal);
                else
                    sprintf(mMessage[0], GameText.pNeedMedals, -price);
                sprintf(mMessage[1], GameText.pToUnlockLevel);
            }
        }
        else
        {
            sprintf(mMessage[0], GameText.pPlayCareerMode);
            sprintf(mMessage[1], GameText.pToUnlockLevel);
        }

        mMessageX[0] = mW >> 1;
        mMessageX[1] = mW >> 1;
        mMessageY[0] = (mH >> 1) - (mFont2.height(mMessage[0]) >> 1) - 2;
        mMessageY[1] = (mH >> 1) + (mFont2.height(mMessage[1]) >> 1) + 2;
        mShowMessage = true;
    }
    else
    {
        mShowMessage = false;
    }
}

/**
 * Draw the goals of the level, those of the level before while they fly away,
 * the text of a level that is not open, and the blinking arrows at the sides.
 *
 * The pictures are cut off at the edges of the element.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void GoalScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mShowMessage)
    {
        for (Sint32 i = 0; i < LockedLineCount; i++)
            mFont2.draw(mScreenX + x + mMessageX[i], mScreenY + y + mMessageY[i], mMessage[i], 0);
    }

    if (mBlinkTime >= ArrowHiddenTime)
    {
        mpLeftArrow->draw(mScreenX + x - 5, mScreenY + y + (mH >> 1), 0);
        mpRightArrow->draw(mScreenX + x + mW + 5, mScreenY + y + (mH >> 1), 0);
    }

    SetClippingBox2(0, 0, SCREENWIDTH, DbFrameBufferHeight, 0);
    if (mState == SWITCHING)
    {
        mpSprite[mLastLevel]->draw(mScreenX + x + mGoalOffsX + mLeavingX, mScreenY + y + mGoalOffsY, 0);
    }
    mpSprite[mLevel]->draw(mScreenX + x + mGoalOffsX, mScreenY + y + mGoalOffsY, 0);
    SetClippingBox2(mScreenX + x, mScreenY + y, mW, mH, 0);
}

/**
 * Show another level; nothing happens when it is already shown.
 *
 * @param level  Level whose goals come next.
 * @param dir  Where the present goals fly to: 1 to the right, 0 to the left.
 */
void GoalScreenElement::SetLevel(Sint32 level, Sint32 dir)
{
    if (level != mLevel)
    {
        mNextDir = dir * 2 - 1;
        mTargetLevel = level;
    }
}
