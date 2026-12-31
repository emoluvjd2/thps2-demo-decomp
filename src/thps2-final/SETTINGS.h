// Windows of the options screen: movies, sound levels, memory card, controls
// and cheats.
#ifndef SETTINGS_INC_H
#define SETTINGS_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "STATS.h"
/** The list of movies. */
struct CinematicsWindow : ScreenElementList
{
    /** Build the list of the movies that can be shown. */
    CinematicsWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Free the list and its entries. */
    ~CinematicsWindow();
    /** Move what the window holds. */
    void update();
    /** Scroll and draw the list. */
    void draw(Sint32 x, Sint32 y);
    /** Play the highlighted movie or leave the list; return an OPTIONS_ value. */
    Sint32 handlePress();
    /** Test whether the player has earned a movie. */
    bool movie_unlocked(Uint16 condition, Sint32 movie);

    Sint32 mUnused;
    ScrollingMenu2 *mpMenu;
    VMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpProps;
};

/** Bars for the loudness of the sound effects and of the music. */
struct SoundLevelsWindow : ScreenElementList
{
    /** Build the menu and the two bars, and start a song to listen to. */
    SoundLevelsWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Free the menu and the bars, stop the song and start the menu music again. */
    ~SoundLevelsWindow();
    /** Change the highlighted level with left and right and use both levels at once. */
    void update();
    /** Draw the menu and the two bars. */
    void draw(Sint32 x, Sint32 y);
    /** Leave the window on X or Triangle; return an OPTIONS_ value. */
    Sint32 handlePress();
    /** Test whether left and right change the highlighted entry. */
    bool ShowsChangePrompt();
    /** Test whether X takes the highlighted entry. */
    bool ShowsAcceptPrompt();

    enum { SOUND_VOLUME = 0, MUSIC_VOLUME = 1, SOUND_DONE = -1 };

    Sint32 mUnused;
    VerticalMenu2 *mpMenu;
    VMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpProps;
    Sprite2 *mpDotsSprite;
    LightBar *mpSoundLevel;
    LightBar *mpMusicLevel;
};

/** The memory card screen for loading or saving a career. */
struct LoadCareerWindow : ScreenElementList
{
    /** Open the memory card screen, to load a career or to save it. */
    LoadCareerWindow(Sint32 loading, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Nothing to free. */
    ~LoadCareerWindow();
    /** Move what the window holds. */
    void update();
    /** Draw the memory card screen. */
    void draw(Sint32 x, Sint32 y);
    /** Run the memory card screen; return an OPTIONS_ value. */
    Sint32 handlePress();

    bool mLoading;
};

/** The memory card screen for loading a replay. */
struct LoadReplayWindow : ScreenElementList
{
    /** Open the memory card screen. */
    LoadReplayWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Nothing to free. */
    ~LoadReplayWindow();
    /** Move what the window holds. */
    void update();
    /** Draw the memory card screen. */
    void draw(Sint32 x, Sint32 y);
    /** Run the memory card screen; return an OPTIONS_ value. */
    Sint32 handlePress();
};

/** What the shoulder buttons of one controller do, and its two switches. */
struct PlayerControlsWindow : ScreenElementList
{
    /** Build the menu with the settings of one player's controller. */
    PlayerControlsWindow(Sint32 player, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Keep the settings and free the menu. */
    ~PlayerControlsWindow();
    /** Move what the window holds. */
    void update();
    /** Write what the buttons do and draw the menu. */
    void draw(Sint32 x, Sint32 y);
    /** Change the highlighted button or leave the window; return an OPTIONS_ value. */
    Sint32 handlePress();
    /** Test whether no other button does the same as this one. */
    bool IsUnique(VMenuItem *pItem);
    /** Change the other buttons until each one does something else. */
    void RemoveDuplicates();
    /** Test whether left and right change the highlighted entry. */
    bool ShowsChangePrompt();
    /** Test whether X takes the highlighted entry. */
    bool ShowsAcceptPrompt();

    /** Entries of the menu; the shoulder buttons come first. */
    enum { CONTROL_L1 = 0, CONTROL_L2 = 1, CONTROL_R1 = 2, CONTROL_R2 = 3, CONTROL_AUTO_KICK = 4, CONTROL_VIBRATION = 7, CONTROL_RESET = 8, CONTROL_BACK = 9 };

    enum { ButtonCount = 4 };

    Sint32 mPlayer;
    /** Button changed last. */
    Sint32 mLastButton;
    Sint32 mUnused;
    VerticalMenu2 *mMenu;
    VMenuItem *mItem[MaxMenuItems];
    TextMenuProperties *mProps;
    TextMenuProperties *mTitleProps;
    VMenuItem *mAutoKick;
    VMenuItem *mVibration;
    /** The entries of the shoulder buttons, by button. */
    TextMenuItem *mButton[ButtonCount];
};

#endif // SETTINGS_INC_H
