// MULTISELECT.cpp -- Multiplayer game-mode selection screen.
// Object: MULTISELECT.CPP, text 0x8008984C-0x8008A2B8

#include "SCREENTOOLS.h"
#include "PROMPTSCREENELEMENT.h"
#include "FRONTSCREENS.h"
#include "MENU.h"
#include "IMAGE.h"
#include "SFX.h"
#include "MAIN.h"
#include "PAD.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "MENUINPUT.h"
#include "DB.h"
#include "FRONTEND2.h"

/** Multiplayer-mode selection screen and its owned menu resources. */
struct MultiSelectScreen : ScreenElementList {
    /** Construct the multiplayer-selection screen and its owned resources. */
    MultiSelectScreen();
    /** Release the multiplayer-selection screen's owned resources. */
    ~MultiSelectScreen();
    /** Handle multiplayer-selection confirmation or cancellation input. */
    int handlePress();
    /** Draw the child elements and the background. */
    void draw(int x, int y);
    /** Advance menu input and child screen elements. */
    void update();
    /** Return the currently highlighted multiplayer game mode. */
    int GetGameMode();
    /** Begin the preload phase for a completed selection. */
    void InitEndProcess(int press);
    /** Return whether the active preload phase has completed. */
    int EndProcess();

    Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    VMenuItem *mItem[5];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    FrontPreLoader mFrontPreLoader;
    bool mFinishUp;
};

// Functions

/**
 * Constructs the multiplayer mode selector: background, fonts, section
 * headings, the five mode menu items, arrows and button prompts.
 *
 * Only "trick attack" is selectable; graffiti, tag, contest and horse are
 * listed but cannot be chosen.
 *
 * Address:   0x8008984C
 * MultiSelectScreen::MultiSelectScreen(void)
 */
MultiSelectScreen::MultiSelectScreen() : ScreenElementList(0, 0, -1, -1) {
    {
        Sprite2 *sprite = new Sprite2("s2bgd4.bmp", 1, 64, 64);
        mBackground = sprite;
    }

    mFinishUp = 0;

    mFont1 = *FontManager::GetFont("mainf.fnt");

    mFont1.JustX = 1;
    mFont1.JustY = 3;
    mFont1.R = 64;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = 0xC00;

    mFont2 = *FontManager::GetFont("s2font2.fnt");

    mFont2.JustX = 0;
    mFont2.JustY = 3;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;

    ScreenElement *item[16];

    {
        int i = 0;
        ScreenElement **itemSlot = item;
        do {
            *itemSlot = 0;
            i++;
            itemSlot++;
        } while (i < 16);
    }

    item[0] = new TextScreenElement("splitscreen modes", &mFont1,
                                    0x100, 0x3A, -0x40, 0x3A);
    addItem(item[0]);

    item[1] = new TextScreenElement("multiplayer modes", &mFont1,
                                    0x100, 0x97, 0x240, 0x97);
    addItem(item[1]);

    mMenu = new VerticalMenu2(0, 20, 512, 220, 1, 0, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = mFont1;
    mProps->TheFont.R = 128;
    mProps->TheFont.G = 128;
    mProps->TheFont.B = 128;
    mProps->TheFont.Scale = 0xC00;
    mProps->BigScale = 0xC00;
    mProps->NormalScale = 0xC00;

    mItem[0] = new TextMenuItem(5, "trick attack", *mProps);
    mItem[1] = new TextMenuItem(8, "graffiti", *mProps);
    {
        VMenuItem *menuItem = new TextMenuItem(9, "tag", *mProps);
        mItem[2] = menuItem;
        menuItem->Selectable = 0;
    }
    mItem[3] = new TextMenuItem(10, "contest", *mProps);
    mItem[4] = new TextMenuItem(7, "horse", *mProps);

    mItem[0]->Selectable = 1;
    mItem[1]->Selectable = 0;
    mItem[2]->Selectable = 0;
    mItem[3]->Selectable = 0;
    mItem[4]->Selectable = 0;

    {
        int idx = 0;
        VMenuItem **items = mItem;
        do {
            mMenu->addItem(*items);
            items++;
            idx++;
        } while (idx < 5);
    }

    mpLeftArrow = new Sprite2("s2arrow2.bmp", 1, 0, 0);
    mpRightArrow = new Sprite2("s2arrow1.bmp", 1, 0, 0);

    mMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mMenu->activate();

    mItem[0]->setXY(mItem[0]->X, 68);
    mItem[1]->setXY(mItem[1]->X, 91);
    mItem[2]->setXY(mItem[2]->X, 114);
    mItem[3]->setXY(mItem[3]->X, 161);
    mItem[4]->setXY(mItem[4]->X, 184);

    addItem(new PromptScreenElement(
        "s2prmpt4.bmp", "select", &mFont2, 115, 220, -1, 260));
    addItem(new PromptScreenElement(
        "s2prmpt1.bmp", "accept", &mFont2, 228, 220, -1, 260));
    addItem(new PromptScreenElement(
        "s2prmpt2.bmp", "back", &mFont2, 333, 220, -1, 260));
}

/**
 * Destroys the background, menu, menu properties, arrows and menu items, then
 * the preloader, both fonts and the element list.
 *
 * Address:   0x80089F1C
 * MultiSelectScreen::~MultiSelectScreen()
 */
MultiSelectScreen::~MultiSelectScreen() {
    delete mBackground;
    delete mMenu;
    delete mProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    {
        int i = 0;
        VMenuItem **ptr = mItem;
        do {
            VMenuItem *obj = *ptr;
            delete obj;
            i++;
            ptr++;
        } while (i < 5);
    }
}

/**
 * Draws the child elements, then the full-screen background.
 *
 * Address:   0x8008A0A8
 * MultiSelectScreen::draw(int, int)
 *
 * @param x  Horizontal offset applied to the child elements; the background
 *           is always drawn at the screen origin.
 * @param y  Vertical offset applied to the child elements.
 */
void MultiSelectScreen::draw(int x, int y) {
    ScreenElementList::draw(x, y);
    Sprite2 *background = mBackground;
    background->draw(0, 0, 1);
}

/**
 * Draws the menu, passes the current Menu_GetPress() result to its
 * processPress, updates it, then updates the child elements.
 *
 * Address:   0x8008A0EC
 * MultiSelectScreen::update(void)
 */
void MultiSelectScreen::update() {
    VerticalMenu2 *menu = mMenu;
    menu->draw();
    int press = Menu_GetPress();
    menu = mMenu;
    menu->processPress(press);
    menu = mMenu;
    menu->update();
    ScreenElementList::update();
}

/**
 * Reads the first pad's triggers for the mode screen.
 *
 * Up or Down plays the cursor sound; X plays the accept sound and Triangle
 * the back sound, each consuming its trigger.
 *
 * Address:   0x8008A17C
 * MultiSelectScreen::handlePress(void)
 *
 * @return 1 when X confirms, 2 when Triangle cancels, or 0 otherwise.
 */
int MultiSelectScreen::handlePress() {
    if (Pad[0].Up.Triggered != 0 || Pad[0].Down.Triggered != 0) {
        SFX_PlayX(146, 0x2000, 0);
    }
    if (Pad[0].X.Triggered != 0) {
        SFX_PlayX(145, 0x2000, 0);
        Pad[0].X.Triggered = 0;
        return 1;
    }
    if (Pad[0].Triangle.Triggered != 0) {
        SFX_PlayX(147, 0x2000, 0);
        Pad[0].Triangle.Triggered = 0;
        return 2;
    }
    return 0;
}

/**
 * Returns the game mode of the highlighted menu entry, which is that item's
 * ID: 5 trick attack, 8 graffiti, 9 tag, 10 contest or 7 horse.
 *
 * Address:   0x8008A224
 * MultiSelectScreen::GetGameMode(void)
 *
 * @return Highlighted game mode, or -1 when no entry is highlighted.
 */
int MultiSelectScreen::GetGameMode() {
    return mMenu->getHighlighted();
}

/**
 * Starts the front-end preload when the selection was confirmed, and marks
 * the screen as finishing.
 *
 * Address:   0x8008A248
 * MultiSelectScreen::InitEndProcess(int)
 *
 * @param press  handlePress result: 1 confirmed, 2 backed out.
 */
void MultiSelectScreen::InitEndProcess(int press) {
    int one = 1;
    if (press == one) {
        mFrontPreLoader.BeginLoad(1);
    }
    mFinishUp = one;
}

/**
 * Reports whether the screen has finished closing: false until InitEndProcess
 * has been called, then whether the front-end preloader is done.
 *
 * Address:   0x8008A288
 * MultiSelectScreen::EndProcess(void)
 *
 * @return 0 before InitEndProcess has run; afterwards the preloader's
 *         DoneLoading() result.
 */
int MultiSelectScreen::EndProcess() {
    if (mFinishUp == 0) return 0;
    return mFrontPreLoader.DoneLoading();
}

/**
 * Runs the multiplayer game-mode screen until the player accepts or backs out
 * and the screen's finishing preload completes.
 *
 * The sky is blacked out and the screen's two fonts are loaded for its
 * lifetime, and each frame waits for at least two vertical blanks.
 *
 * Address:   0x8008A2B8
 * MultiSelect_Main(int *)
 *
 * @param pGameMode  Receives the highlighted game mode on accept, or 2 when
 *                   the player backs out.
 * @return `-1` when the player backs out; otherwise `0`.
 */
int MultiSelect_Main(int *pGameMode) {
    unsigned int oldSkyColor;
    MultiSelectScreen *pMultiSelectScreen;
    int press;
    int exitPress;

    oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;

    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");

    // Allocate and construct MultiSelectScreen
    pMultiSelectScreen = new MultiSelectScreen;

    Pad_ClearTriggers(Pad);
    Pad_ClearTriggers(Pad + 1);

    // Frame loop
    while (1) {
        FrontEnd2_UpdateMusicLoop();

        // Record the frame start time.
        GStartTime = Vblanks;

        Db_FlipClear();
        Pad_Update();

        // Handle confirm and back input.
        {
            press = pMultiSelectScreen->handlePress();
            if (press == 1) {
                *pGameMode = pMultiSelectScreen->GetGameMode();
                pMultiSelectScreen->InitEndProcess(1);
                exitPress = 1;
            } else if (press == 2) {
                *pGameMode = press;
                pMultiSelectScreen->InitEndProcess(2);
                exitPress = 2;
            }
        }

        // Leave the loop once the end process has completed.
        if (pMultiSelectScreen->EndProcess() != 0) {
            break;
        }

        // Update the screen.
        pMultiSelectScreen->update();
        // Draw the screen at the origin.
        pMultiSelectScreen->draw(0, 0);

        DrawSync(0);
        Pause(1);

        // Wait until two vertical blanks have passed since the frame started.
        while (Vblanks < GStartTime + 2u)
        {
        }

        Db_DisplayDraw();
        PollHost();
    }

    // Restore sky color
    Db_SkyColor = oldSkyColor;

    // Destroy screen
    delete pMultiSelectScreen;

    // Unload fonts
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");

    // Return -1 if the player backed out, else 0.
    if (exitPress == 2) return -1;
    return 0;
}
