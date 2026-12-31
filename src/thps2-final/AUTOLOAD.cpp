// AUTOLOAD.cpp -- The window that loads the newest career when the game is started.
// It can run as a screen of its own, but the main menu shows it in front of its wheel,
// so MAINMENU.cpp includes this file.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "AUTOLOAD.h"
#include "CAREER.h"
#include "CARD.h"
#include "DBAPI.h"
#include "DIALOGBOX.h"
#include "FRONTEND2.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MEM.h"
#include "PAD.h"
#include "FRONTEND2STATE.h"
#include "RELOC.h"
#include "SFX.h"
#include "UTILS.h"
#include "FRONTTOOLS.h"

/** Pictures the name of the file is shown for before it is loaded. */
static const Sint32 LoadDelay = 3;

/** Length of the countdown, in pictures, while the message that loading failed is shown. */
static const Sint32 FailedTime = 45;

static void AutoloadCareer_CleanUp(void);

/** Tell the main program what this code module offers. */
void AutoloadCareer_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = AutoloadCareer_CleanUp;
    pModule->user_functions[0] = AutoloadCareer_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void AutoloadCareer_CleanUp(void)
{
}

/** Run the screen for the main program, which gets its result. */
void AutoloadCareer_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = AutoloadCareer_Main();
}

/** Set up the font and the message box, and wait for the memory card. */
AutoloadCareerScreen::AutoloadCareerScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mScreenStatus = SCREENSTATUS_PROCESSING;
    mState = STATE_SCANNING;
    mDone = MEMRESULT_NONE;

    mFont = *FontManager::GetFont("s2font2.fnt");
    mFont.JustX = JUST_CENTER;
    mFont.JustY = JUST_BASELINE;
    mFont.setRGB(128, 128, 128);
    mFont.Shadow = true;
    mFont.SpaceX = 2;
    mFont.SpaceY = 2;
    mFont.ShadowDx = 2;
    mFont.ShadowDy = 2;
    mFont.Scale = NormalTextScale;

    mpMessage = new TextBox(&mFont, "TEMP", 256, 215);
    mpMessage->Boxed = true;
    mDelay = 0;
    mMessageTime = 0;
}

/** Free the message box. */
AutoloadCareerScreen::~AutoloadCareerScreen()
{
    delete mpMessage;
}

/**
 * Watch the memory card. Once it has been read, load the career saved last;
 * without a card or a career the window is done. A career that cannot be loaded
 * leaves a new one and a message, which X closes before its time is up.
 */
void AutoloadCareerScreen::update()
{
    EMemScreenStatus oldStatus = mScreenStatus;
    mManager.UpdateScreenStatus(&mScreenStatus);

    if (mScreenStatus != SCREENSTATUS_PROCESSING)
    {
        if (mScreenStatus == SCREENSTATUS_IDLE && oldStatus != SCREENSTATUS_IDLE && mManager.GetCardStatus() == MEMCARDSTATUS_OK)
        {
            mManager.BuildFileList(FILETYPE_CAREER);
            if (mManager.FileCount(FILETYPE_CAREER) == 0)
            {
                mDone = MEMRESULT_DONE;
            }
            else
            {
                char message[128];
                mDelay = LoadDelay;
                sprintf(message, GameText.pLoadingFile, mManager.UserFriendlyFileName(mManager.LatestFile()));
                mpMessage->setText(message);
                mState = STATE_LOADING;
            }
        }

        if (mManager.GetCardStatus() != MEMCARDSTATUS_OK && mState != STATE_FAILED) mDone = MEMRESULT_DONE;

        if (!mDone)
        {
            switch (mState)
            {
            case STATE_LOADING:
                if (mDelay <= 0)
                {
                    char *pCareer = (char *)Mem_New(CARD_CAREER_DATA_SIZE, SMALLHEAP, 1);
                    mManager.AddSaveBuffer(pCareer, CARD_CAREER_DATA_SIZE);
                    if (!mManager.Load(mManager.LatestFile(), FILETYPE_CAREER))
                    {
                        mpMessage->setText(GameText.pLoadFailed);
                        mState = STATE_FAILED;
                        mMessageTime = FailedTime;
                        Career_Init();
                    }
                    else
                    {
                        Mem_Copy(&GCareer, pCareer, sizeof(SCareer));
                        Career_PostLoad();
                        mDone = MEMRESULT_DONE;
                    }
                    Mem_Delete(pCareer);
                }
                break;
            case STATE_FAILED:
                if (--mMessageTime < 0) mDone = MEMRESULT_DONE;
                if (Pad[0].X.Triggered || Pad[1].X.Triggered)
                {
                    SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                    Pad[0].X.Triggered = 0;
                    Pad[1].X.Triggered = 0;
                    mDone = MEMRESULT_DONE;
                }
                break;
            }
        }
    }
    ScreenElementList::update();
}

/** Draw the message until the window is done. */
void AutoloadCareerScreen::draw(Sint32 x, Sint32 y)
{
    if (mDone)
    {
        ScreenElementList::draw(x, y);
        return;
    }

    if (mScreenStatus == SCREENSTATUS_PROCESSING)
    {
        mpMessage->setText(GameText.pScanningCard);
        mpMessage->draw();
    }
    switch (mState)
    {
    case STATE_LOADING:
    case STATE_FAILED:
        if (mDelay) mDelay--;
        mpMessage->draw();
        break;
    }
    ScreenElementList::draw(x, y);
}

/** Return MEMRESULT_DONE once the window can be closed, before that MEMRESULT_NONE. */
Sint32 AutoloadCareerScreen::isDone()
{
    if (mDone) return mDone;
    return 0;
}

/**
 * Show the window by itself until it is done or the game is started over.
 * Nothing in the game runs it this way. The window never reports MEMRESULT_BACK.
 *
 * @return 0; MENU_BACK would stand for MEMRESULT_BACK.
 */
Sint32 AutoloadCareer_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("s2tricks.fnt");
    FontManager::LoadFont("s2font2.fnt");
    AutoloadCareerScreen *pScreen = new AutoloadCareerScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    Utils_StopFade();

    Sint32 result;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();

        result = pScreen->isDone();
        if (result == MEMRESULT_DONE || result == MEMRESULT_BACK || SoftReboot()) break;

        pScreen->update();
        pScreen->draw(0, 0);
        DrawSync(0);
        Pause(1);

        // Show each picture for at least two vertical blanks.
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }

        Db_DisplayDraw();
        PollHost();
    }

    Db_SkyColor = oldSkyColor;
    delete pScreen;
    FontManager::UnloadFont("s2tricks.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    if (result == MEMRESULT_BACK) return MENU_BACK;
    return 0;
}
