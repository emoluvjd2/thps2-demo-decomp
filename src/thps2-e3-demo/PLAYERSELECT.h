// The skater selection: the skater on show with name, biography, skills and career, and
// the menu for one skater.
#ifndef PLAYERSELECT_INC_H
#define PLAYERSELECT_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "SCREENTOOLS.h"

struct CareerScreenElement;
struct BioScreenElement;
struct MenuScreenElement;
struct MultiPlayerScreenElement;
struct SkaterScreenElement;

/** The skater selection. */
struct PlayerSelectScreen : ScreenElementList
{
    /** Room for the parts of the screen while it is built. */
    enum { MAX_SCREEN_ELEMENT = 16 };
    /** Build the screen for one game mode. */
    PlayerSelectScreen(Uint32 gameMode);
    /** Release the background and everything the skaters needed. */
    ~PlayerSelectScreen();
    /** Remember whether a skater or its menu is on screen. */
    void SaveState();
    /** Go back to what was on screen last time. */
    void LoadState();
    /** Build the panes for one game mode. */
    void init(Sint32 gameMode);
    /** Show the panes for the state, then draw the screen. */
    void draw();
    /** Show the skater's name, go on loading, and update the panes. */
    void update();
    /** Put the skater that was chosen on show. */
    void refresh();
    /** Handle the buttons while the player goes through the skaters. */
    Sint32 handle_selectplayer_press();
    /** Handle the menu for one skater. */
    Sint32 handle_configplayer_press();
    /** Handle the buttons and return an EResult. */
    Sint32 handlePress();

    /** What the player is doing. */
    enum EState { STATE_SELECTPLAYER = 0, STATE_CONFIGPLAYER = 1 };
    /** What a press did. */
    enum EResult { ResultNone = 0, ResultDone = 1, ResultBack = 2 };

    /** What the player is doing, an EState. */
    Sint32 mState;
    /** Picture behind the panes. */
    Sprite2 *mBackground;
    /** Fonts of the panes. */
    Font mFont1;
    Font mFont2;
    Font mFont3;
    /** Whether the game is for several players. */
    Sint32 mMulti;
    /** Number of players who choose a skater. */
    Sint32 mMaxPlayers;
    /** Panes of the screen. Those a game mode does not show are null. */
    SkaterScreenElement *mpSkaterScreenElement;
    CareerScreenElement *mpCareerScreenElement;
    BioScreenElement *mpBioScreenElement;
    MultiPlayerScreenElement *mpMultiScreenElement;
    MenuScreenElement *mpMenuScreenElement;
    TextScreenElement *mpNameElement;
    /** Moves the panes about to find their places. */
    ScreenLayoutTool *mpLayoutTool;
};

/** Player who chooses a skater, and handles the menus for that skater. */
extern Sint32 GActivePlayer;

/** Number of players of a multiplayer game who have chosen a skater. */
extern Sint32 MultiPlayerListCount;

/** Start with choosing a skater, by the first player. */
void PlayerSelect_ClearState(void);

/** Go through the list of textures; nothing is done with them. */
void PlayerSelect_WalkTextureList(void);

/** Report whether the skater that is chosen was built by the player. */
bool CustomSkaterIsSelected(void);

/** Run the skater selection; return MENU_BACK when the player went back, otherwise 0. */
Sint32 PlayerSelect_Main(Uint32 gameMode);

#endif // PLAYERSELECT_INC_H
