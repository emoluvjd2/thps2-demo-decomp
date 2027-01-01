// MAINMENU.cpp -- The main menu with its wheel.

#include "TYPES.h"
#include "globals.h"
#include "FRONTSCREENS.h"
#include "SCREENTOOLS.h"
#include "FRONTPRE.h"
#include "IMAGE.h"
#include "ROTATESPRITE.h"
#include "PROMPTSCREENELEMENT.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "MAIN.h"
#include "PACK.h"
#include "PAD.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "DBAPI.h"
#include "SPOOL.h"
#include "PAL.h"
#include "FRONTEND2.h"
#include "ANGLE.h"
#include "FRONTEND2STATE.h"
#include "LOCALTXT.h"
#include "PRE.h"
#include "PREMGR.h"
#include "RELOC.h"
#include "MAINMENU.h"
#include "FONTTOOLS.h"
#include "MEM.h"
#include "PAL256.h"
#include "SHELL.h"
#include "SCREENELEMENTS.h"
#include "COLORMENUITEM.h"

struct TextMenuWrapper;
struct WheelElementList;

/** The main menu: wheel, prompts and background. */
struct MainMenuScreen : ScreenElementList
{
    MainMenuScreen();
    ~MainMenuScreen();
    /** Start loading what the chosen command needs. */
    void InitEndProcess(Sint32 return_value);
    /** Go on loading; return whether the menu can be left. */
    Sint32 EndProcess();
    /** Whether a command was chosen, and which. */
    bool isDone(Sint32 *return_value);
    void draw();
    void update();

    FrontPreLoader mFrontPreLoader;
    /** Whether a command was chosen, so that the menu closes when loading is done. */
    bool FinishUp;
    Font TheFont;
    /** Never used. */
    TextMenuWrapper *Menu;
    Sprite2 *mBackground;
    WheelElementList *mWheel;
    Font mFont1;
    /** Frames until a replay from the disc starts. */
    Sint32 mDemoTimer;
    /** Moves the parts of the menu about to find their places. */
};

/** The wheel with the seven commands, and the arrow that points at the chosen one. */
struct WheelElementList : ScreenElementList
{
    WheelElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~WheelElementList();
    void update();
    void draw(Sint32 x, Sint32 y);

    RotateSprite *Wheel;
    Sint32 CurrentRot;
    Sint32 TargetRot;
    Sint32 NumSlots;
    /** Slot that the wheel turns to. */
    Sint32 Slot;
};

/** Slots of the wheel. */
enum { SlotCount = 7 };

/**
 * Wheel rotation for each slot (in the steps of ANGLE.h), and the command the
 * slot stands for.
 */
Sint32 RotMap[SlotCount][2] = {
    {0, MENU_MULTI_SELECT},
    {3483, MENU_PRACTICE_MODE},
    {2905, MENU_SINGLE_SESSION},
    {2350, MENU_CAREER_MODE},
    {1811, MENU_OPTIONS},
    {1239, MENU_LEVEL_EDITOR},
    {645, MENU_CREATA_SKATA},
};

/** Frames without a turn of the wheel after which a replay from the disc starts. */
static const Sint32 DEMO_TIMER_MAX = 900;

static void MainMenu_CleanUp(void);

/** Tell the main program what this code module offers. */
void MainMenu_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = MainMenu_CleanUp;
    pModule->user_functions[0] = MainMenu_DoMainMenu;
}

/** Nothing has to be cleaned up when the module leaves memory. */
static void MainMenu_CleanUp(void)
{
}

/** Run the main menu for the main program, which gets the chosen command. */
void MainMenu_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = MainMenu_Main();
}

/**
 * Show the main menu until a command is chosen and what it needs is loaded.
 *
 * @return The command chosen from RotMap.
 */
Sint32 MainMenu_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    MainMenuScreen *pScreen = new MainMenuScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 return_value = MENU_DISABLED;
    Sint32 Finishing = 0;

    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        if (Finishing != 0)
        {
            Pad_ClearTriggers(&Pad[0]);
            Pad_ClearTriggers(&Pad[1]);
        }

        if (pScreen->isDone(&return_value))
        {
            Finishing = 1;
            pScreen->InitEndProcess(return_value);
        }

        pScreen->update();

        if (pScreen->EndProcess() != 0 || SoftReboot())
        {
            break;
        }

        pScreen->draw();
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

    return return_value;
}

/**
 * Start loading the skater selection for the commands that lead there.
 *
 * @param return_value Command that was chosen.
 */
void MainMenuScreen::InitEndProcess(Sint32 return_value)
{
    if (return_value == MENU_PRACTICE_MODE || return_value == MENU_SINGLE_SESSION)
    {
        mFrontPreLoader.BeginLoad(SKATER_SELECT);
    }
}

/**
 * Go on loading once a command was chosen, and say so on the screen.
 *
 * @return Whether the menu can be left: not before a command was chosen.
 */
Sint32 MainMenuScreen::EndProcess()
{
    if (FinishUp)
    {
        TheFont.draw(256, 129, GameText.pLoadingLevel, 0);
        return mFrontPreLoader.DoneLoading();
    }
    return 0;
}

/**
 * Build the menu: background, wheel, fonts and button prompts.
 */
MainMenuScreen::MainMenuScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    PREMgr->loadPRE("mainmenu.pre");
    mDemoTimer = DEMO_TIMER_MAX;
    mBackground = new Sprite2("s2bgd2.bmp", 1, 0, 0);
    mBackground->removeFromMemory();

    mWheel = new WheelElementList(255, 129, -110, 128);
    addItem(mWheel);

    TheFont = *FontManager::LoadFont("mainf.fnt");
    TheFont.JustX = JUST_CENTER;
    TheFont.JustY = JUST_CENTER;
    TheFont.Scale = HalfTextScale;
    TheFont.R = 64;
    TheFont.G = 64;
    TheFont.B = 255;
    FinishUp = false;

    mFont1 = *FontManager::LoadFont("s2font2.fnt");
    mFont1.JustX = JUST_LEFT;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);

    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;

    PromptScreenElement *pPromptElement = new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptSelect, &mFont1, 159, PromptY, StartAtHome, HiddenPromptY);
    addItem(pPromptElement);

    pPromptElement = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont1, 272, PromptY, StartAtHome, HiddenPromptY);
    addItem(pPromptElement);
    PREMgr->unloadPRE("mainmenu.pre");
}

/** Free the background and the fonts. */
MainMenuScreen::~MainMenuScreen()
{
    delete mBackground;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
}

/** Draw the menu. */
void MainMenuScreen::draw()
{
    ScreenElementList::draw(0, 0);
    mBackground->draw(0, 0, 1);
}

/**
 * Move the wheel. Turning it starts the wait for a replay from the disc again.
 */
void MainMenuScreen::update()
{
    mDemoTimer--;
    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered || Pad[0].Right.Triggered || Pad[1].Right.Triggered) mDemoTimer = DEMO_TIMER_MAX;
    ScreenElementList::update();
}

/**
 * Take the command of the slot that the wheel turns to when X or Start is
 * pressed on either pad. X does not count while L1 is held on the first pad.
 *
 * @param return_value Receives the command, also when it is MENU_DISABLED.
 * @return Whether a command that can be used was chosen.
 */
bool MainMenuScreen::isDone(Sint32 *return_value)
{
    if (mDemoTimer == 0)
    {
        *return_value = MENU_DEMO_MODE;
        FinishUp = true;
        return true;
    }

    if (((Pad[0].X.Triggered || Pad[1].X.Triggered) && !Pad[0].LeftOne.Pressed) || Pad[0].Start.Triggered || Pad[1].Start.Triggered)
    {
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        Pad[0].Start.Triggered = 0;
        Pad[1].Start.Triggered = 0;
        *return_value = RotMap[mWheel->Slot][1];
        if (*return_value == MENU_DISABLED)
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
        else
        {
            FinishUp = true;
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            return true;
        }
    }
    return false;
}

/**
 * Load the wheel and the arrow, and turn the wheel to the slot chosen last.
 *
 * @param homeX  X the wheel eases toward and rests at.
 * @param homeY  Y the wheel eases toward and rests at.
 * @param screenX  X the wheel starts at, or StartAtHome.
 * @param screenY  Y the wheel starts at, or StartAtHome.
 */
WheelElementList::WheelElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    Wheel = new RotateSprite("s2wheel.bmp", 1, 0, 0);
    Wheel->removeFromMemory();
    Wheel->JustX = JUST_CENTER;
    Wheel->JustY = JUST_CENTER;

    SpriteScreenElement *item = new SpriteScreenElement("s2arrow3.bmp", 1, -81, 0, 0, JUST_CENTER, JUST_CENTER);
    addItem(item);

    Slot = MainMenu_LastSelection;
    NumSlots = SlotCount;
    CurrentRot = TargetRot = RotMap[Slot][0];
}

/** Remember the chosen slot, and free the wheel. */
WheelElementList::~WheelElementList()
{
    MainMenu_LastSelection = Slot;
    delete Wheel;
}

/**
 * Turn the wheel by one slot for each press of Left or Right on either pad, fast
 * at first and slowly near the end. While L1 is held on the first pad the
 * buttons enter a cheat code instead; a complete one sets the wheel back by half
 * a turn, which it then makes again.
 */
void WheelElementList::update()
{
    // The wheel turns in large steps while more than about fifty degrees are left, then in small ones.
    enum { FIFTY_DEGREES = 600, FAST_WHEEL_INCREMENT = 128, WHEEL_INCREMENT = 64 };

    if (Pad[0].LeftOne.Pressed)
    {
        if (Shell_DoCheatProcessing(0)) CurrentRot = TargetRot - HalfTurn;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }
    else
    {
        CheatCheck = 0;
    }

    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered)
    {
        SFX_PlayX(SND_WHEEL2, NormalSoundVolume, 0);
        Pad[0].Left.Triggered = 0;
        Pad[1].Left.Triggered = 0;

        Slot++;
        if (Slot >= NumSlots) Slot = 0;

        TargetRot = RotMap[Slot][0];
        if (TargetRot - CurrentRot > 0) TargetRot -= FullTurn;
    }

    if (Pad[0].Right.Triggered || Pad[1].Right.Triggered)
    {
        SFX_PlayX(SND_WHEEL2, NormalSoundVolume, 0);
        Pad[0].Right.Triggered = 0;
        Pad[1].Right.Triggered = 0;

        Slot--;
        if (Slot < 0) Slot = NumSlots - 1;

        TargetRot = RotMap[Slot][0];
        if (TargetRot - CurrentRot < 0) TargetRot += FullTurn;
    }

    Sint32 diff = TargetRot - CurrentRot;
    if (diff < -FIFTY_DEGREES)
        CurrentRot -= FAST_WHEEL_INCREMENT;
    else if (diff > FIFTY_DEGREES)
        CurrentRot += FAST_WHEEL_INCREMENT;
    else if (diff < -WHEEL_INCREMENT)
        CurrentRot -= WHEEL_INCREMENT;
    else if (diff > WHEEL_INCREMENT)
        CurrentRot += WHEEL_INCREMENT;
    else
        CurrentRot = TargetRot;

    // Keep the rotation within one turn.
    if (CurrentRot >= FullTurn)
    {
        CurrentRot -= FullTurn;
        TargetRot -= FullTurn;
    }
    if (CurrentRot < 0)
    {
        CurrentRot += FullTurn;
        TargetRot += FullTurn;
    }

    ScreenElementList::update();
}

/**
 * Draw the arrow, and the wheel as far as it has turned.
 *
 * @param x X offset added to the wheel's screen position.
 * @param y Y offset added to the wheel's screen position.
 */
void WheelElementList::draw(Sint32 x, Sint32 y)
{
    ScreenElementList::draw(x, y);
    Wheel->draw(mScreenX + x, mScreenY + y, CurrentRot);
}
