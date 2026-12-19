// MAINMENU.cpp -- Main-menu screen and its rotating selection wheel.
// Object: MAINMENU.CPP, text 0x80081FF0-0x800829E8

#include "FRONTSCREENS.h"
#include "SCREENTOOLS.h"
#include "IMAGE.h"
#include "PROMPTSCREENELEMENT.h"
#include "SFX.h"
#include "MAIN.h"
#include "PACK.h"
#include "PAD.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "DB.h"
#include "SPOOL.h"
#include "PAL.h"
#include "FRONTEND2.h"

struct TextMenuWrapper;
struct WheelElementList;

/** Main-menu screen and its owned UI resources. */
struct MainMenuScreen : ScreenElementList {
    /** Construct the main-menu screen and its owned resources. */
    MainMenuScreen();
    ~MainMenuScreen();
    /** Begin the preload phase for a selected menu command. */
    void InitEndProcess(int returnValue);
    /** Draw and advance the active preload phase. */
    int EndProcess();
    /** Accept the current wheel selection when input is triggered. */
    bool isDone(int *returnValue);
    /** Draw the menu elements and their full-screen background. */
    void draw();
    /** Update every child element in the main-menu screen. */
    void update();

    FrontPreLoader mFrontPreLoader;
    bool FinishUp;
    Font TheFont;
    TextMenuWrapper *Menu;
    Sprite2 *mBackground;
    WheelElementList *mWheel;
    Font mFont1;
};

/** Rotating menu-wheel element and selection state. */
struct WheelElementList : ScreenElementList {
    /** Construct the rotating wheel at its home and screen coordinates. */
    WheelElementList(int homeX, int homeY, int screenX, int screenY);
    ~WheelElementList();
    /** Advance wheel input and child screen elements. */
    void update();
    /** Draw the wheel and its child screen elements. */
    void draw(int x, int y);

    RotateSprite *Wheel;
    int CurrentRot;
    int TargetRot;
    int NumSlots;
    /** Selected wheel slot. */
    int Slot;
};

/** Remembered wheel slot. */
Uint8 MainMenu_LastSelection = 2;

/**
 * Per-slot wheel rotation (0x1000 is a full turn) and the front-end command
 * the slot selects; -1 marks a slot that cannot be accepted.
 */
int RotMap[7][2] = {
        {0, 39},
        {3437, -1},
        {2902, 40},
        {2356, -1},
        {1775, -1},
        {1252, 34},
        {683, -1},
};

// Functions

/**
 * Run the main-menu frame loop and return the selected front-end command.
 *
 * Address:   0x80081FF0
 * MainMenu_Main(void)
 *
 * @return The front-end command selected from RotMap.
 */
int MainMenu_Main(void)
{
    unsigned int oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    MainMenuScreen *pScreen = new MainMenuScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    int return_value = -1;
    int Finishing = 0;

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

        if (pScreen->EndProcess() != 0)
        {
            break;
        }

        pScreen->draw();
        DrawSync(0);
        Pause(1);

        // Wait for two vertical blanks before presenting the next frame.
        while (Vblanks < GStartTime + 2u)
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
 * Begin the common preload phase for menu commands that require it.
 *
 * Address:   0x800821C0
 * MainMenuScreen::InitEndProcess(int)
 *
 * @param return_value Selected front-end command.
 */
void MainMenuScreen::InitEndProcess(int return_value)
{
    if ((unsigned int)(return_value - 32) < 2 || return_value == 40)
    {
        mFrontPreLoader.BeginLoad(1);
    }
}

/**
 * Draw the loading message and advance the active front-end preload.
 *
 * Address:   0x800821FC
 * MainMenuScreen::EndProcess(void)
 *
 * @return Zero while idle or the current loader-completion state.
 */
int MainMenuScreen::EndProcess()
{
    int result;
    if (!FinishUp)
    {
        result = 0;
    }
    else
    {
        TheFont.draw(256, 129, "loading", 0);
        result = mFrontPreLoader.DoneLoading();
    }
    return result;
}

/**
 * Construct the main-menu screen, fonts, background, wheel, and prompts.
 *
 * Address:   0x80082254
 * MainMenuScreen::MainMenuScreen(void)
 */
MainMenuScreen::MainMenuScreen()
    : ScreenElementList(0, 0, -1, -1)
{
    // Create the full-screen background sprite.
    Sprite2 *flatBit = new Sprite2("s2bgd2.bmp", 1, 0, 0);
    mBackground = flatBit;

    // Create and attach the rotating menu wheel.
    WheelElementList *wheel = new WheelElementList(255, 129, -110, 128);
    mWheel = wheel;
    addItem(wheel);

    // Load and configure the loading-message font.
    Font *fontData1 = FontManager::LoadFont("mainf.fnt");
    TheFont = *fontData1;
    TheFont.JustX = 1;
    TheFont.JustY = 1;
    TheFont.Scale = 0x800;
    TheFont.R = 64;
    TheFont.G = 64;
    TheFont.B = 0xFF;
    FinishUp = false;

    // Load and configure the prompt font.
    Font *fontData2 = FontManager::LoadFont("s2font2.fnt");
    mFont1 = *fontData2;
    mFont1.JustX = 0;
    mFont1.JustY = 3;
    mFont1.setRGB(128, 128, 128);

    // Create the select prompt.
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = 0x1000;

    PromptScreenElement *pPromptElement = new PromptScreenElement(
        "s2prmpt4.bmp", "select",
        &mFont1, 159, 220, -1, 260);
    addItem(pPromptElement);

    // Create the accept prompt.
    pPromptElement = new PromptScreenElement(
        "s2prmpt1.bmp", "accept",
        &mFont1, 272, 220, -1, 260);
    addItem(pPromptElement);
}

/**
 * Release the screen-owned sprite, fonts, preloader, and element list.
 *
 * Address:   0x800824EC
 * MainMenuScreen::~MainMenuScreen()
 */
MainMenuScreen::~MainMenuScreen()
{
    delete mBackground;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
}

/**
 * Draw the menu elements and their full-screen background.
 *
 * Address:   0x800825A0
 * MainMenuScreen::draw(void)
 */
void MainMenuScreen::draw()
{
    ScreenElementList::draw(0, 0);
    Sprite2 *background = mBackground;
    background->draw(0, 0, 1);
}

/**
 * Update every child element in the main-menu screen.
 *
 * Address:   0x800825EC
 * MainMenuScreen::update(void)
 */
void MainMenuScreen::update()
{
    ScreenElementList::update();
}

/**
 * Accept the current wheel selection when X or Start is triggered.
 *
 * Address:   0x8008260C
 * MainMenuScreen::isDone(int *)
 *
 * @param return_value Receives the selected front-end command.
 * @return True when a valid command is accepted, otherwise false.
 */
bool MainMenuScreen::isDone(int *return_value)
{
    SControl *pad = Pad;
    if (pad->X.Triggered == 0)
    {
        if (pad->Start.Triggered == 0)
        {
            return false;
        }
    }
    pad->X.Triggered = 0;
    pad->Start.Triggered = 0;

    WheelElementList *wheel = mWheel;
    int sel = wheel->Slot;
    int key = RotMap[sel][1];
    *return_value = key;

    if (key == -1)
    {
        SFX_PlayX(146, 0x2000, 0);
        return false;
    }

    FinishUp = true;
    SFX_PlayX(145, 0x2000, 0);
    return true;
}

/**
 * Construct the rotating wheel and its overlaid arrow sprite.
 *
 * Address:   0x800826B4
 * WheelElementList::WheelElementList(int, int, int, int)
 *
 * @param homeX  X the wheel eases toward and rests at.
 * @param homeY  Y the wheel eases toward and rests at.
 * @param screenX  X the wheel starts at, or -1 to start at homeX.
 * @param screenY  Y the wheel starts at, or -1 to start at homeY.
 */
WheelElementList::WheelElementList(
    int homeX, int homeY, int screenX, int screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    // Create the rotating wheel sprite.
    RotateSprite *wheelElem = new RotateSprite("s2wheel.bmp", 1, 0, 0);
    Wheel = wheelElem;
    wheelElem->JustX = 1;
    Wheel->JustY = 1;

    // Create the fixed arrow overlay.
    SpriteScreenElement *item =
        new SpriteScreenElement("s2arrow3.bmp", 1, -81, 0, 0, 1, 1);
    addItem(item);

    // Restore the previous selection and its target angle.
    int lastSel = MainMenu_LastSelection;
    NumSlots = 7;
    Slot = lastSel;
    int entry = RotMap[lastSel][0];
    TargetRot = entry;
    CurrentRot = entry;
}

/**
 * Remember the selected slot and release the wheel sprite and element list.
 *
 * Address:   0x8008279C
 * WheelElementList::~WheelElementList()
 */
WheelElementList::~WheelElementList()
{
    MainMenu_LastSelection = Slot;
    delete Wheel;
}

/**
 * Process wheel input and ease the displayed rotation toward its target slot.
 *
 * Address:   0x8008281C
 * WheelElementList::update(void)
 */
void WheelElementList::update()
{
    enum { FullTurn = 4096, FastThreshold = 600, FastStep = 128, SlowStep = 64 };
    SControl *pad = Pad;

    // Advance the wheel when Left is triggered.
    if (pad->Left.Triggered != 0)
    {
        SFX_PlayX(233, 0x2000, 0);
        pad->Left.Triggered = 0;

        int idx = Slot;
        int maxItems = NumSlots;
        idx = idx + 1;
        Slot = idx;
        if (idx >= maxItems)
        {
            Slot = 0;
        }

        int newIdx = Slot;
        int targetRot = RotMap[newIdx][0];
        int curRot = CurrentRot;
        int diff = targetRot - curRot;
        TargetRot = targetRot;
        if (diff > 0)
        {
            TargetRot = targetRot - FullTurn;
        }
    }

    // Re-read the controller before checking Right.
    pad = Pad;

    // Move back around the wheel when Right is triggered.
    if (pad->Right.Triggered != 0)
    {
        SFX_PlayX(233, 0x2000, 0);
        pad->Right.Triggered = 0;

        int idx = Slot;
        idx = idx - 1;
        Slot = idx;
        if (idx < 0)
        {
            int maxItems = NumSlots;
            Slot = maxItems - 1;
        }

        int newIdx = Slot;
        int targetRot = RotMap[newIdx][0];
        int curRot = CurrentRot;
        int diff = targetRot - curRot;
        TargetRot = targetRot;
        if (diff < 0)
        {
            TargetRot = targetRot + FullTurn;
        }
    }

    // Approach the target in two speeds, then snap within a single slow step.
    int target = TargetRot;
    int current = CurrentRot;
    int diff = target - current;

    if (diff < -FastThreshold)
    {
        CurrentRot = current - FastStep;
    }
    else if (diff > FastThreshold)
    {
        CurrentRot = current + FastStep;
    }
    else if (diff < -SlowStep)
    {
        CurrentRot = current - SlowStep;
    }
    else if (diff > SlowStep)
    {
        CurrentRot = current + SlowStep;
    }
    else
    {
        CurrentRot = target;
    }

    // Keep CurrentRot within [0, FullTurn), shifting TargetRot by the same turn.
    current = CurrentRot;
    if (current >= FullTurn)
    {
        int wrapped = current - FullTurn;
        CurrentRot = wrapped;
        int t = TargetRot;
        TargetRot = t - FullTurn;
    }

    current = CurrentRot;
    if (current < 0)
    {
        int wrapped = current + FullTurn;
        CurrentRot = wrapped;
        int t = TargetRot;
        TargetRot = t + FullTurn;
    }

    ScreenElementList::update();
}

/**
 * Draw the arrow elements and the wheel at its current rotation.
 *
 * Address:   0x800829E8
 * WheelElementList::draw(int, int)
 *
 * @param x  X offset added to the wheel's screen position.
 * @param y  Y offset added to the wheel's screen position.
 */
void WheelElementList::draw(int x, int y)
{
    ScreenElementList::draw(x, y);
    RotateSprite *wheel = Wheel;
    int screenX = mScreenX;
    int screenY = mScreenY;
    int rotation = CurrentRot;
    wheel->draw(screenX + x, screenY + y, rotation);
}
