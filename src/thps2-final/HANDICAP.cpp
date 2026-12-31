// HANDICAP.cpp -- The screen where two players make their skaters stronger or
// weaker before a game. It is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "HANDICAP.h"
#include "CAREER.h"
#include "DBAPI.h"
#include "FONTTOOLS.h"
#include "FRONTEND2.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MEM.h"
#include "MENU.h"
#include "PAD.h"
#include "FRONTEND2STATE.h"
#include "PLAYERS.h"
#include "PROMPTSCREENELEMENT.h"
#include "RELOC.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "UTILS.h"
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "FRONTTOOLS.h"

/** What a press did on the handicap screen. */
enum { HANDICAP_WAITING = 0, HANDICAP_DONE = 1, HANDICAP_BACK = 2 };

/** Most points that are added to a skater's stats, or taken away. */
static const Sint32 MaxHandicap = 5;

/** Distance between the two players' halves of the screen. */
static const Sint32 HalfWidth = SCREENWIDTH / 2;

/** Vertical blanks from one flash of the waiting note to the next. */
static const Sint32 NoteBlinkPeriod = 60;

/** One player's half of the screen: portrait, name and handicap. */
struct HandicapPlayerElement : ScreenElementList
{
    HandicapPlayerElement(Sint32 player, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~HandicapPlayerElement();
    /** Handle X and Triangle of the player's pad. */
    Sint32 handlePress();
    void update();
    void draw(Sint32 x, Sint32 y);

    Font mFont1;
    Font mFont2;
    Sprite2 *mpLights;
    Sprite2 *mpGrayLights;
    LightBar *mpLightBar;
    /** The bar and portrait shown once the player is ready. */
    LightBar *mpGrayLightBar;
    SpriteScreenElement *mpPortrait;
    Sprite2 *mpGrayPortrait;
    /** Whether the player waits for the other one. */
    Sint32 mReady;
    Sint32 mPlayer;
};

/** The handicap screen with both halves. */
struct HandicapScreen : ScreenElementList
{
    HandicapScreen();
    ~HandicapScreen();
    void draw(Sint32 x, Sint32 y);
    /** Handle the buttons of both players. */
    Sint32 handlePress();

    Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
    HandicapPlayerElement *mpPlayer[2];
};

static void Handicap_CleanUp(void);

/** Tell the main program what this code module offers. */
void Handicap_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = Handicap_CleanUp;
    pModule->user_functions[0] = Handicap_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void Handicap_CleanUp(void)
{
}

/** Run the handicap screen for the main program, which gets its result. */
void Handicap_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = Handicap_Main();
}

/**
 * Build one player's half: the portrait and the bar of lights, each in color
 * and in gray, and the names of the player and the skater.
 */
HandicapPlayerElement::HandicapPlayerElement(Sint32 player, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mReady = 0;
    mPlayer = player;

    mFont1 = *FontManager::GetFont("s2font1.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.R = 128;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.Scale = NormalTextScale;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_CENTER;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.Scale = NormalTextScale;

    mpLights = new Sprite2("s2dots.bmp", 1, 0, 0);
    mpLights->removeFromMemory();
    mpGrayLights = new Sprite2("s2dots.bmp", 1, 0, 0);
    mpGrayLights->GrayClut();
    mpGrayLights->removeFromMemory();
    mpLightBar = new LightBar(0, mpLights, GCareer.Options.Handicap[mPlayer], 2 * MaxHandicap);
    mpGrayLightBar = new LightBar(0, mpGrayLights, GCareer.Options.Handicap[mPlayer], 2 * MaxHandicap);

    mpPortrait = new SpriteScreenElement(FrontEnd2_SkaterManager.GetPortraitName(mPlayer), 0, 80, StartAtHome, StartAtHome, JUST_CENTER, JUST_CENTER);
    addItem(mpPortrait);
    mpGrayPortrait = new Sprite2(FrontEnd2_SkaterManager.GetPortraitName(mPlayer), 1, 0, 0);
    mpGrayPortrait->JustX = JUST_CENTER;
    mpGrayPortrait->JustY = JUST_CENTER;
    mpGrayPortrait->GrayClut();
    mpGrayPortrait->removeFromMemory();

    char name[64];
    FrontEnd2_SkaterManager.GetSkaterName(mPlayer, name);
    mFont1.getTruncatedString(name, 240);
    if (mPlayer == 0)
    {
        addItem(new TextScreenElement(GameText.pPlayer1, &mFont1, 0, 118, -HalfWidth / 2, StartAtHome));
        addItem(new TextScreenElement(name, &mFont1, 0, 132, -HalfWidth / 2, StartAtHome));
    }
    else
    {
        addItem(new TextScreenElement(GameText.pPlayer2, &mFont1, 0, 118, HalfWidth / 2, StartAtHome));
        addItem(new TextScreenElement(name, &mFont1, 0, 132, HalfWidth / 2, StartAtHome));
    }
}

/** Free the pictures and the bars. */
HandicapPlayerElement::~HandicapPlayerElement()
{
    delete mpLights;
    delete mpGrayLights;
    delete mpLightBar;
    delete mpGrayLightBar;
    delete mpGrayPortrait;
}

/**
 * Handle the buttons of the player's pad: X makes the player ready, Triangle
 * takes that back or, when the player is not ready, leaves the screen.
 */
Sint32 HandicapPlayerElement::handlePress()
{
    if (Pad[mPlayer].X.Triggered)
    {
        Pad[mPlayer].X.Triggered = 0;
        mReady = 1;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
    }
    if (Pad[mPlayer].Triangle.Triggered)
    {
        Pad[mPlayer].Triangle.Triggered = 0;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        if (!mReady) return HANDICAP_BACK;
        mReady = 0;
    }
    return mReady ? HANDICAP_DONE : HANDICAP_WAITING;
}

/** Change the handicap with Left and Right until the player is ready, and show it on the bars. */
void HandicapPlayerElement::update()
{
    if (!mReady)
    {
        Sint32 &handicap = GCareer.Options.Handicap[mPlayer];
        if (Pad[mPlayer].Left.Triggered)
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            Pad[mPlayer].Left.Triggered = 0;
            handicap--;
        }
        if (Pad[mPlayer].Right.Triggered)
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            Pad[mPlayer].Right.Triggered = 0;
            handicap++;
        }
        Utils_LimitRange(handicap, -MaxHandicap, MaxHandicap);
    }
    mpLightBar->setValues(GCareer.Options.Handicap[mPlayer] + MaxHandicap, GCareer.Options.Handicap[mPlayer] + MaxHandicap);
    mpGrayLightBar->setValues(GCareer.Options.Handicap[mPlayer] + MaxHandicap, GCareer.Options.Handicap[mPlayer] + MaxHandicap);
    ScreenElementList::update();
}

/**
 * Draw the bar, the portrait and what the handicap does to the stats. A player
 * who is ready is shown in gray, under a blinking note that the other player
 * is waited for.
 */
void HandicapPlayerElement::draw(Sint32 x, Sint32 y)
{
    if (mReady)
    {
        mpGrayLightBar->draw(mPlayer * HalfWidth + 68, 138);
        mpPortrait->mHide = 1;
        mpGrayPortrait->draw(mScreenX, mScreenY + 80, 0);
    }
    else
    {
        mpLightBar->draw(mPlayer * HalfWidth + 68, 138);
        mpPortrait->mHide = 0;
    }

    char amount[32];
    char stats[32];
    Sint32 handicap = GCareer.Options.Handicap[mPlayer];
    if (handicap == 0)
    {
        sprintf(amount, GameText.pNoChange);
        sprintf(stats, GameText.pToStats);
    }
    else if (handicap < 0)
    {
        sprintf(amount, GameText.pSubtractN, -handicap);
        sprintf(stats, GameText.pFromStats);
    }
    else
    {
        sprintf(amount, GameText.pAddN, handicap);
        sprintf(stats, GameText.pToStats);
    }

    if (mReady)
    {
        if (Xblanks % NoteBlinkPeriod > NoteBlinkPeriod / 2)
        {
            mFont2.setRGB(96, 18, 15);
            mFont2.draw(mPlayer * HalfWidth + HalfWidth / 2, 182, GameText.pWaitingFor, 0);
            mFont2.draw(mPlayer * HalfWidth + HalfWidth / 2, 193, GameText.pOtherPlayer, 0);
        }
        mFont2.setRGB(64, 64, 64);
        mFont1.setRGB(64, 64, 64);
    }
    else
    {
        mFont2.setRGB(128, 128, 128);
        mFont1.setRGB(128, 128, 128);
    }
    mFont2.draw(mPlayer * HalfWidth + HalfWidth / 2, 160, amount, 0);
    mFont2.draw(mPlayer * HalfWidth + HalfWidth / 2, 171, stats, 0);
    ScreenElementList::draw(x, y);
}

/** Build the screen: background, fonts, button prompts, both halves and the title. */
HandicapScreen::HandicapScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mBackground->removeFromMemory();

    mFont1 = *FontManager::GetFont("s2font1.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.R = TitleRed;
    mFont1.G = TitleGreen;
    mFont1.B = TitleBlue;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.Scale = NormalTextScale;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.Scale = NormalTextScale;

    addItem(new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptChange, &mFont2, 110, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 226, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 335, PromptY, StartAtHome, HiddenPromptY));

    mpPlayer[0] = new HandicapPlayerElement(0, HalfWidth / 2, 0, StartAtHome, StartAtHome);
    addItem(mpPlayer[0]);
    mpPlayer[1] = new HandicapPlayerElement(1, HalfWidth + HalfWidth / 2, 0, StartAtHome, StartAtHome);
    addItem(mpPlayer[1]);
    addItem(new TextScreenElement(GameText.pHandicap, &mFont1, HalfWidth, 80, StartAtHome, 0));
}

/** Free the background. */
HandicapScreen::~HandicapScreen()
{
    delete mBackground;
}

/** Draw both halves, the prompts and the title, and the background behind them. */
void HandicapScreen::draw(Sint32 x, Sint32 y)
{
    ScreenElementList::draw(x, y);
    mBackground->draw(0, 0, 1);
}

/**
 * Handle the buttons of both players. The screen is done when both are ready;
 * it is left when either goes back or the second pad is pulled out.
 */
Sint32 HandicapScreen::handlePress()
{
    if (Pad[1].Type == CTRL_NONE) return HANDICAP_BACK;

    Sint32 result[2];
    for (Sint32 i = 0; i < 2; i++)
        result[i] = mpPlayer[i]->handlePress();
    if (result[0] == HANDICAP_BACK || result[1] == HANDICAP_BACK) return HANDICAP_BACK;
    if (result[0] == HANDICAP_DONE && result[1] == HANDICAP_DONE) return HANDICAP_DONE;
    return HANDICAP_WAITING;
}

/**
 * Show the handicap screen until both players are ready or one goes back, or
 * the game is started over. Returns MENU_BACK when a player went back, otherwise 0.
 */
Sint32 Handicap_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    HandicapScreen *pScreen = new HandicapScreen;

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

        result = pScreen->handlePress();
        if (result == HANDICAP_DONE || result == HANDICAP_BACK || SoftReboot()) break;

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
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    SuperMem_CheckForLeaks();

    if (result == HANDICAP_BACK) return MENU_BACK;
    return 0;
}

// The rest of the module.
#include "FRONTTOOLS.cpp"
