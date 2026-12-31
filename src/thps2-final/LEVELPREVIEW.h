// The movie and the goals of a level, as the level selection and the movie menu
// show them.
#ifndef LEVELPREVIEW_INC_H
#define LEVELPREVIEW_INC_H

#include "TYPES.h"
#include "GLEVEL.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "SCREENTOOLS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

/** Levels that can be shown, the player's own park included. */
const Sint32 NUM_LEVEL_VIDEOS = CUSTOMLEVEL + 1;

/** The movie of a level in a window, or a still picture before it is shown. */
struct VideoScreenElement : ScreenElementList
{
    VideoScreenElement(Sint32 level, bool showWindow, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~VideoScreenElement();
    /** Show another level. */
    void SetLevel(Sint32 level);
    /** Draw the movie or the still picture, then the window. */
    void draw(Sint32 x, Sint32 y);
    /** Take over loaded pictures and start, play or change the movie. */
    void update();

    /** What happens to the movie. */
    enum {
        /** The still pictures are being loaded. */
        INITIALIZE_VIDEO = 0,
        STARTING_VIDEO = 1,
        /** The first frame is being decoded. */
        SWITCHING_TO_VIDEO_DISPLAY = 2,
        PLAYING_VIDEO = 3,
        /** Another level's movie comes next. */
        STOPPING_VIDEO = 4
    };

    /** Stands for no level to change to. */
    enum { NoNewLevel = -1 };

    Sint32 mLevel;
    /** Level to change to, or NoNewLevel. */
    Sint32 mNewLevel;
    Sint32 mState;
    /** Frames to wait before the movie may start, then before it is shown. */
    Sint32 mCount;
    /** Place of the movie in video memory. */
    Sint32 mVideoVramX;
    Sint32 mVideoVramY;
    Sint32 mVideoW;
    Sint32 mVideoH;
    POLY_FT4 *mVideoPoly;
    /** Still picture of each level, and its number at the spooler. */
    Sprite2 *mVideoSprite[NUM_LEVEL_VIDEOS];
    Sint32 mSpoolID[NUM_LEVEL_VIDEOS];
    /** Place of the movie in the window. */
    Sint32 mVideoOffsX;
    Sint32 mVideoOffsY;
};

/** The list of a level's goals, or what it takes to open the level. */
struct GoalScreenElement : ScreenElement
{
    GoalScreenElement(Sint32 level, Sint32 gameMode, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~GoalScreenElement();
    /** Show the goals of another level; the present list flies off to a side. */
    void SetLevel(Sint32 level, Sint32 dir);
    /** Draw the goals, or what it takes to open the level. */
    void draw(Sint32 x, Sint32 y);
    /** Take over loaded pictures and move the lists. */
    void update();
    /** Write what it takes to open the level, if it is not open. */
    void setupMessage();

    enum { LockedLineCount = 2, LockedLineLength = 32 };

    /** What the list shows. */
    enum {
        STOPPED = 0,
        /** The list of the level before is flying away. */
        SWITCHING = 1,
        /** It has gone; its place in video memory is given back soon. */
        WAIT_FOR_UNPACK = 2
    };

    Sint32 mGameMode;
    Font mFont2;
    bool mShowMessage;
    char mMessage[LockedLineCount][LockedLineLength];
    Sint32 mMessageX[LockedLineCount];
    Sint32 mMessageY[LockedLineCount];
    Sint32 mW;
    Sint32 mH;
    Sint32 mState;
    Sint32 mLevel;
    Sint32 mLastLevel;
    /** Level to change to, or -1. */
    Sint32 mTargetLevel;
    Sint32 mFreeLastCount;
    /** One picture for each of the NUM_LEVEL_VIDEOS levels; the other places are not used. */
    Sprite2 *mpSprite[15];
    Sint32 mSpoolID[NUM_LEVEL_VIDEOS];
    Sint32 mGoalOffsX;
    Sint32 mGoalOffsY;
    /** How far the list that leaves has come, and its speed. */
    Sint32 mLeavingX;
    Sint32 mLeavingDir;
    /** Speed that the next list to leave starts with: 1 to the right, -1 to the left. */
    Sint32 mNextDir;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    Sint32 mBlinkTime;
};

/** Test whether a level can be played in a game mode. */
bool IsLevelOpen(Sint32 level, Sint32 game_mode);

#endif // LEVELPREVIEW_INC_H
