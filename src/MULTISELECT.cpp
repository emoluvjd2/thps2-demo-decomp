// MULTISELECT.cpp -- Multiplayer game-mode selection screen.

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "FRONTPRE.h"
#include "PROMPTSCREENELEMENT.h"
#include "FRONTSCREENS.h"
#include "MENU.h"
#include "IMAGE.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "MAIN.h"
#include "PAD.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "MENUINPUT.h"
#include "DBAPI.h"
#include "FRONTEND2.h"

/** What the player did on the screen. */
enum EMultiSelectResult {
    RESULT_NONE = 0,
    RESULT_ACCEPT = 1,
    RESULT_BACK = 2
};

/** The menu with the two-player games. */
struct MultiSelectScreen : ScreenElementList {
    MultiSelectScreen();
    ~MultiSelectScreen();
    /** Handle the first pad; returns one of the results above. */
    Sint32 handlePress();
    void draw(Sint32 x, Sint32 y);
    void update();
    /** Game mode of the chosen line. */
    Sint32 GetGameMode();
    /** Start loading what the choice needs. */
    void InitEndProcess(Sint32 press);
    /** Return whether the screen can be left. */
    Sint32 EndProcess();

    /** Games on the menu. */
    enum { ModeCount = 5 };

    Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    VMenuItem *mItem[ModeCount];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    FrontPreLoader mFrontPreLoader;
    bool mFinishUp;
};

/**
 * Constructs the multiplayer mode selector: background, fonts, section
 * headings, the five mode menu items, arrows and button prompts.
 *
 * Only "trick attack" is selectable; graffiti, tag, contest and horse are
 * listed but cannot be chosen. Tag is closed twice.
 */
MultiSelectScreen::MultiSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome) {
    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);

    mFinishUp = false;

    mFont1 = *FontManager::GetFont("mainf.fnt");

    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.R = 64;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = SmallTextScale;

    mFont2 = *FontManager::GetFont("s2font2.fnt");

    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;

    ScreenElement *item[16];
    ScreenElement *pElement;

    for (Sint32 i = 0; i < 16; i++)
        item[i] = 0;

    item[0] = new TextScreenElement("splitscreen modes", &mFont1,
                                    256, 58, -64, 58);
    addItem(item[0]);

    item[1] = new TextScreenElement("multiplayer modes", &mFont1,
                                    256, 151, 576, 151);
    addItem(item[1]);

    mMenu = new VerticalMenu2(0, 20, SCREENWIDTH, 220, JUST_CENTER, JUST_TOP, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = mFont1;
    mProps->TheFont.R = 128;
    mProps->TheFont.G = 128;
    mProps->TheFont.B = 128;
    mProps->TheFont.Scale = SmallTextScale;
    mProps->BigScale = SmallTextScale;
    mProps->NormalScale = SmallTextScale;

    mItem[0] = new TextMenuItem(GAME_TRICK, "trick attack", *mProps);
    mItem[1] = new TextMenuItem(GAME_GRAFFITI, "graffiti", *mProps);
    mItem[2] = new TextMenuItem(GAME_TAG, "tag", *mProps);
    mItem[2]->Selectable = 0;
    mItem[3] = new TextMenuItem(GAME_CONTEST, "contest", *mProps);
    mItem[4] = new TextMenuItem(GAME_HORSE, "horse", *mProps);

    mItem[0]->Selectable = 1;
    mItem[1]->Selectable = 0;
    mItem[2]->Selectable = 0;
    mItem[3]->Selectable = 0;
    mItem[4]->Selectable = 0;

    for (Sint32 i = 0; i < ModeCount; i++)
        mMenu->addItem(mItem[i]);

    mpLeftArrow = new Sprite2("s2arrow2.bmp", 1, 0, 0);
    mpRightArrow = new Sprite2("s2arrow1.bmp", 1, 0, 0);

    mMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mMenu->activate();

    mItem[0]->setXY(mItem[0]->X, 68);
    mItem[1]->setXY(mItem[1]->X, 91);
    mItem[2]->setXY(mItem[2]->X, 114);
    mItem[3]->setXY(mItem[3]->X, 161);
    mItem[4]->setXY(mItem[4]->X, 184);

    pElement = new PromptScreenElement(
        "s2prmpt4.bmp", "select", &mFont2, 115, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement(
        "s2prmpt1.bmp", "accept", &mFont2, 228, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement(
        "s2prmpt2.bmp", "back", &mFont2, 333, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
}

/**
 * Destroys the background, menu, menu properties, arrows and menu items, then
 * the preloader, both fonts and the element list.
 */
MultiSelectScreen::~MultiSelectScreen() {
    delete mBackground;
    delete mMenu;
    delete mProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    for (Sint32 i = 0; i < ModeCount; i++)
        delete mItem[i];
}

/**
 * Draws the child elements, then the full-screen background.
 *
 * @param x  Horizontal offset applied to the child elements; the background
 *           is always drawn at the screen origin.
 * @param y  Vertical offset applied to the child elements.
 */
void MultiSelectScreen::draw(Sint32 x, Sint32 y) {
    ScreenElementList::draw(x, y);
    mBackground->draw(0, 0, 1);
}

/** Draws the menu, lets the player move in it, and updates the rest of the screen. */
void MultiSelectScreen::update() {
    mMenu->draw();
    mMenu->processPress(Menu_GetPress());
    mMenu->update();
    ScreenElementList::update();
}

/**
 * Reads the first pad's triggers for the mode screen.
 *
 * Up or Down plays the sound of a refused choice; X plays the accept sound and Triangle
 * the back sound, each consuming its trigger.
 *
 * @return What the player did: accepted with X, went back with Triangle, or neither.
 */
Sint32 MultiSelectScreen::handlePress() {
    if (Pad[0].Up.Triggered != 0 || Pad[0].Down.Triggered != 0) {
        SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
    }
    if (Pad[0].X.Triggered != 0) {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        return RESULT_ACCEPT;
    }
    if (Pad[0].Triangle.Triggered != 0) {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        return RESULT_BACK;
    }
    return RESULT_NONE;
}

/**
 * Returns the game mode of the highlighted menu entry, which is that item's ID.
 *
 * @return Highlighted game mode, or NoMenuItem when no entry is highlighted.
 */
Sint32 MultiSelectScreen::GetGameMode() {
    return mMenu->getHighlighted();
}

/**
 * Starts the front-end preload when the selection was confirmed, and marks
 * the screen as finishing.
 *
 * @param press  What the player did, as handlePress returned it.
 */
void MultiSelectScreen::InitEndProcess(Sint32 press) {
    if (press == RESULT_ACCEPT)
        mFrontPreLoader.BeginLoad(SKATER_SELECT);
    mFinishUp = true;
}

/**
 * Tells whether the screen can be left: only after InitEndProcess, and when the
 * preloader is done.
 */
Sint32 MultiSelectScreen::EndProcess() {
    if (!mFinishUp)
        return 0;
    return mFrontPreLoader.DoneLoading();
}

/**
 * Runs the multiplayer game-mode screen until the player accepts or backs out
 * and the screen's finishing preload completes.
 *
 * The sky is blacked out and the screen's two fonts are loaded for its
 * lifetime, and each frame waits for at least two vertical blanks.
 *
 * @param pGameMode  Receives the highlighted game mode on accept, or
 *                   GAME_PRACTICE when the player backs out.
 * @return MENU_BACK when the player backs out; otherwise 0.
 */
Sint32 MultiSelect_Main(Sint32 *pGameMode) {
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;

    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");

    MultiSelectScreen *pMultiSelectScreen = new MultiSelectScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 press;
    Sint32 exitPress;
    while (true) {
        FrontEnd2_UpdateMusicLoop();

        GStartTime = Vblanks;

        Db_FlipClear();
        Pad_Update();

        press = pMultiSelectScreen->handlePress();
        if (press == RESULT_ACCEPT) {
            *pGameMode = pMultiSelectScreen->GetGameMode();
            pMultiSelectScreen->InitEndProcess(RESULT_ACCEPT);
            exitPress = RESULT_ACCEPT;
        } else if (press == RESULT_BACK) {
            *pGameMode = GAME_PRACTICE;
            pMultiSelectScreen->InitEndProcess(RESULT_BACK);
            exitPress = RESULT_BACK;
        }

        // Leave the loop once the end process has completed.
        if (pMultiSelectScreen->EndProcess() != 0) {
            break;
        }

        pMultiSelectScreen->update();
        pMultiSelectScreen->draw(0, 0);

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
    delete pMultiSelectScreen;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");

    if (exitPress == RESULT_BACK)
        return MENU_BACK;
    return 0;
}
