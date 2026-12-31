// MAINMENU.cpp -- The main menu with its wheel. It is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "MAINMENU.h"
#include "DBAPI.h"
#include "FONTTOOLS.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "FRONTSCREENS.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MEM.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "PAL256.h"
#include "PRE.h"
#include "PREMGR.h"
#include "PROMPTSCREENELEMENT.h"
#include "RELOC.h"
#include "ROTATESPRITE.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "SHELL.h"
#include "SPOOL.h"
#include "UTILS.h"
#include "M3DSCREENELEMENT.h"
#include "SCREENELEMENTS.h"
#include "MENUITEMS.h"
#include "COLORMENUITEM.h"
#include "AUTOLOAD.h"
#include "FRONTTOOLS.h"

/** Frames without a turn of the wheel after which a replay from the disc starts. */
static const Sint32 DEMO_TIMER_MAX = 900;

/** Slots of the wheel. */
enum { SlotCount = 7 };

/** Angle that is farther than any slot can be from where the wheel stands. */
enum { OutOfReach = 10000 };

struct WheelElementList;

/** The main menu: wheel, prompts, background and the window that loads a career. */
struct MainMenuScreen : ScreenElementList
{
    MainMenuScreen();
    ~MainMenuScreen();
    /** Whether a command was chosen, and which. */
    Sint32 isDone(Sint32 *return_value);
    void draw();
    void update();

    Font TheFont;
    /** Whether the window that loads a career is shown. */
    Sint32 mAutoloading;
    /** Never used. */
    Sint32 mUnused;
    Sprite2 *mBackground;
    WheelElementList *mWheel;
    Font mFont1;
    /** Frames left until a replay from the disc starts. */
    Sint32 mDemoTimer;
    AutoloadCareerScreen *mpAutoload;
    enum { PromptCount = 2 };
    PromptScreenElement *mpPrompt[PromptCount];
};

/** The wheel with the seven commands, and the arrow that points at the chosen one. */
struct WheelElementList : ScreenElementList
{
    WheelElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~WheelElementList();
    void update();
    void draw(Sint32 x, Sint32 y);
    /** Read the wheel's palette from video memory. */
    void readPalette();
    /** Light up the colors of the slot at the arrow. */
    void highlightPalette();

    RotateSprite *Wheel;
    Sint32 CurrentRot;
    Sint32 TargetRot;
    Sint32 NumSlots;
    /** Slot that is closest to the arrow. */
    Sint32 Slot;
    /** Whether a pad is missing, so that the slot for two players is dark. */
    bool mPadMissing;
    /** The palette as it was loaded, and as it is shown. */
    Uint16 *mpPalette;
    Uint16 *mpShownPalette;
    /** Slot that the wheel turns to. */
    Sint32 mSelection;
};

/**
 * Wheel rotation for each slot (in the steps of ANGLE.h), and the command the
 * slot stands for on the first and on the second pad.
 */
Sint32 RotMap[SlotCount][3] = {
    {0, MENU_MULTI_SELECT, MENU_MULTI_SELECT},
    {3483, MENU_PRACTICE_MODE, MENU_DISABLED},
    {2905, MENU_SINGLE_SESSION, MENU_DISABLED},
    {2350, MENU_CAREER_MODE, MENU_DISABLED},
    {1811, MENU_OPTIONS, MENU_OPTIONS},
    {1239, MENU_LEVEL_EDITOR, MENU_DISABLED},
    {645, MENU_CREATA_SKATA, MENU_DISABLED},
};

static void MainMenu_CleanUp(void);

/** Tell the main program what this code module offers. */
void MainMenu_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = MainMenu_CleanUp;
    pModule->user_functions[0] = MainMenu_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void MainMenu_CleanUp(void)
{
}

/** Run the main menu for the main program, which gets the chosen command. */
void MainMenu_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = MainMenu_Main();
}

/**
 * Show the main menu until a command is chosen or the game is started over.
 *
 * @return The command chosen from RotMap, MENU_DEMO_MODE when a replay from the
 *         disc is due, or MENU_DISABLED when the game is started over before a
 *         command was tried.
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
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        if (pScreen->isDone(&return_value)) break;
        pScreen->update();
        if (SoftReboot()) break;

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
 * Build the menu: background, wheel, fonts and button prompts. The first time
 * after the start of the game it opens with the window that loads a career.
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

    mFont1 = *FontManager::LoadFont("s2font2.fnt");
    mFont1.JustX = JUST_LEFT;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;

    mpPrompt[0] = new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptSelect, &mFont1, 155, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[0]);
    mpPrompt[1] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont1, 271, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[1]);
    PREMgr->unloadPRE("mainmenu.pre");

    mpAutoload = 0;
    if (FrontEnd2_AutoloadCareer)
    {
        mAutoloading = 1;
        mpAutoload = new AutoloadCareerScreen;
    }
    else
    {
        mAutoloading = 0;
    }
}

/** Free the background, the fonts and the window that loads a career. */
MainMenuScreen::~MainMenuScreen()
{
    delete mBackground;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    if (mpAutoload)
    {
        delete mpAutoload;
        mpAutoload = 0;
    }
}

/** Draw the menu. The prompts are hidden while a career is loaded. */
void MainMenuScreen::draw()
{
    for (Sint32 i = 0; i < PromptCount; i++)
        mpPrompt[i]->mHide = mAutoloading == 1;
    if (mAutoloading == 1) mpAutoload->draw(0, 0);
    ScreenElementList::draw(0, 0);
    mBackground->draw(0, 0, 1);
}

/**
 * Move the wheel, or run the window that loads a career. Turning the wheel
 * starts the wait for a replay from the disc again.
 */
void MainMenuScreen::update()
{
    if (mAutoloading == 1)
    {
        mpAutoload->update();
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }
    else
    {
        mDemoTimer--;
        if (Pad[0].Left.Triggered || Pad[1].Left.Triggered || Pad[0].Right.Triggered || Pad[1].Right.Triggered) mDemoTimer = DEMO_TIMER_MAX;
    }
    ScreenElementList::update();
}

/**
 * Take the command of the slot that the wheel turns to when X or Start is
 * pressed on either pad; X does nothing while L1 is held on the first pad,
 * which is for cheat codes. The slot for two players works while both pads are
 * connected. A command is also given when the wait for a replay from the disc
 * is over.
 */
Sint32 MainMenuScreen::isDone(Sint32 *return_value)
{
    if (mDemoTimer == 0)
    {
        *return_value = MENU_DEMO_MODE;
        return 1;
    }

    if (Pad[0].Type != CTRL_NONE && Pad[1].Type != CTRL_NONE)
    {
        RotMap[0][1] = MENU_MULTI_SELECT;
        RotMap[0][2] = MENU_MULTI_SELECT;
    }
    else
    {
        RotMap[0][1] = MENU_DISABLED;
        RotMap[0][2] = MENU_DISABLED;
    }

    if (mAutoloading == 1)
    {
        if (mpAutoload->isDone())
        {
            delete mpAutoload;
            mpAutoload = 0;
            mAutoloading = 0;
            FrontEnd2_AutoloadCareer = 0;
        }
        return 0;
    }

    for (Sint32 i = 0; i < NUMPADS; i++)
    {
        if ((Pad[i].X.Triggered && !Pad[0].LeftOne.Pressed) || Pad[i].Start.Triggered)
        {
            Pad[i].X.Triggered = 0;
            Pad[i].Start.Triggered = 0;
            Sint32 command = RotMap[mWheel->mSelection][i + 1];
            *return_value = command;
            if (command == MENU_DISABLED)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            }
            else
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                return 1;
            }
        }
    }
    return 0;
}

/** Load the wheel and the arrow, and turn the wheel to the slot chosen last. */
WheelElementList::WheelElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    Wheel = new RotateSprite("s2wheel.bmp", 1, 0, 0);
    Wheel->removeFromMemory();
    Wheel->JustX = JUST_CENTER;
    Wheel->JustY = JUST_CENTER;
    addItem(new SpriteScreenElement("s2arrow3.bmp", 1, -81, 0, 0, JUST_CENTER, JUST_CENTER));

    mSelection = MainMenu_LastSelection;
    NumSlots = SlotCount;
    CurrentRot = TargetRot = RotMap[mSelection][0];
    mPadMissing = false;
    Slot = mSelection;
    readPalette();
    highlightPalette();
}

/** Remember the chosen slot, and free the wheel and its palettes. */
WheelElementList::~WheelElementList()
{
    Mem_Delete(mpPalette);
    Mem_Delete(mpShownPalette);
    MainMenu_LastSelection = mSelection;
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
        CheatCheck1 = 0;
    }

    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered)
    {
        SFX_PlayX(SND_WHEEL2, NormalSoundVolume, 0);
        Pad[0].Left.Triggered = 0;
        Pad[1].Left.Triggered = 0;
        mSelection++;
        if (mSelection >= NumSlots) mSelection = 0;
        TargetRot = RotMap[mSelection][0];
        if (TargetRot - CurrentRot > 0) TargetRot -= FullTurn;
    }

    if (Pad[0].Right.Triggered || Pad[1].Right.Triggered)
    {
        SFX_PlayX(SND_WHEEL2, NormalSoundVolume, 0);
        Pad[0].Right.Triggered = 0;
        Pad[1].Right.Triggered = 0;
        mSelection--;
        if (mSelection < 0) mSelection = NumSlots - 1;
        TargetRot = RotMap[mSelection][0];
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

    // Find the slot at the arrow. The distance is not measured across a full turn, a
    // mistake: on the way from the second slot to the first, the second stays lit
    // until the wheel arrives.
    Sint32 closest;
    Sint32 closestDistance = OutOfReach;
    for (Sint32 i = 0; i < NumSlots; i++)
    {
        Sint32 distance = RotMap[i][0] - CurrentRot;
        if (distance < 0) distance = -distance;
        if (distance < closestDistance)
        {
            closestDistance = distance;
            closest = i;
        }
    }

    bool padMissing = Pad[0].Type == CTRL_NONE || Pad[1].Type == CTRL_NONE;
    if (closest != Slot || mPadMissing != padMissing)
    {
        Slot = closest;
        mPadMissing = padMissing;
        highlightPalette();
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

/** Colors of the wheel's palette, and those that belong to the first slot. */
enum { PaletteSize = 256, FirstSlotColor = 200, ColorsPerSlot = 8 };

/** Largest value of the red, green or blue of a palette color, and the bits it takes. */
enum { PaletteFullColor = 31 };

/** Read the wheel's palette from video memory. */
void WheelElementList::readPalette()
{
    Uint16 clut = Wheel->GetClut();
    Sint32 x = Pal256X;
    Sint32 y = Pal256Y + Get256SlotNumber(clut);
    mpPalette = (Uint16 *)Mem_New(PaletteSize * sizeof(Uint16), BIGHEAP, 1);
    mpShownPalette = (Uint16 *)Mem_New(PaletteSize * sizeof(Uint16), BIGHEAP, 1);

    RECT rect;
    rect.x = x;
    rect.y = y;
    rect.w = PaletteSize;
    rect.h = 1;
    StoreImage(&rect, (unsigned long *)mpPalette);
}

/**
 * Light up the colors of the slot at the arrow: blue in full, twice the green.
 * The slot for two players is half as bright, and never lit, while a pad is
 * missing.
 */
void WheelElementList::highlightPalette()
{
    Mem_Copy(mpShownPalette, mpPalette, PaletteSize * sizeof(Uint16));

    if (Slot != 0 || !mPadMissing)
    {
        Sint32 slot = (NumSlots - Slot) % SlotCount;
        Sint32 firstColor = FirstSlotColor + slot * ColorsPerSlot;
        for (Sint32 i = 0; i < ColorsPerSlot; i++)
        {
            Uint16 color = mpShownPalette[firstColor + i];
            Uint16 transparency = color & PaletteSemiTransparent;
            Uint32 green = color >> 5 & PaletteFullColor;
            green *= 2;
            if (green > PaletteFullColor) green = PaletteFullColor;
            Uint16 red = color & PaletteFullColor;
            mpShownPalette[firstColor + i] = transparency | PaletteFullColor << 10 | green << 5 | red;
        }
    }

    if (mPadMissing)
    {
        for (Sint32 i = FirstSlotColor; i < FirstSlotColor + ColorsPerSlot; i++)
        {
            Uint16 color = mpShownPalette[i];
            Uint16 transparency = color & PaletteSemiTransparent;
            Uint16 blue = (color >> 10 & PaletteFullColor) >> 1;
            Uint16 green = (color >> 5 & PaletteFullColor) >> 1;
            Uint16 red = (color & PaletteFullColor) >> 1;
            mpShownPalette[i] = transparency | blue << 10 | green << 5 | red;
        }
    }

    Uint16 clut = Wheel->GetClut();
    Sint32 x = Pal256X;
    Sint32 y = Pal256Y + Get256SlotNumber(clut);

    RECT rect;
    rect.x = x;
    rect.y = y;
    rect.w = PaletteSize;
    rect.h = 1;
    LoadImage(&rect, (unsigned long *)mpShownPalette);
}

// The rest of the module.
#include "AUTOLOAD.cpp"
#include "FRONTTOOLS.cpp"
