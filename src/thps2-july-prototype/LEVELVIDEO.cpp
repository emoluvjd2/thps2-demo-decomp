// LEVELVIDEO.cpp -- The movie of a level, played in a window of a menu screen.

#include "LEVELPREVIEW.h"
#include "FILEIO.h"
#include "GAMEFMV.h"
#include "MEM.h"
#include "PACK.h"
#include "DB.h"
#include "PDOUBLEBUFFER.h"
#include "SPOOLER.h"
#include "STATS.h"
#include <STDIO.H>

/** Size of a movie, and the frames to wait before it may start and before it is shown. */
enum { LEVEL_MOVIE_WIDTH = 176, LEVEL_MOVIE_HEIGHT = 48, MOVIE_START_DELAY = 32, MOVIE_SHOW_DELAY = 2 };

/**
 * Build the movie window and ask for the still pictures of all levels.
 *
 * Every picture starts as levna.bmp until its own file is loaded; only the
 * chosen level's picture is put into video memory. A place of 176 by 48 there
 * is kept for the movie.
 *
 * @param level  Level shown first.
 * @param showWindow  Draw the frame of the window around the movie.
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
VideoScreenElement::VideoScreenElement(Sint32 level, bool showWindow, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    Uint32 size = FileIO_Open("levna.bmp");
    Uint8 *bmpBuf = (Uint8 *)Mem_New(size, BIGHEAP, 1);
    FileIO_Load(bmpBuf);
    FileIO_Sync();

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
        mVideoSprite[i] = new Sprite2(bmpBuf, 0, 64, 64);

    mVideoSprite[level]->pack();
    Mem_Delete(bmpBuf);

    if (showWindow) addItem(new SpriteScreenElement("s2win5.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));

    mVideoW = LEVEL_MOVIE_WIDTH;
    mVideoH = LEVEL_MOVIE_HEIGHT;
    Pack_NoRight = 1;
    Pack_NoBottom = 1;
    Pack_Pack(PackInPage, LEVEL_MOVIE_WIDTH, LEVEL_MOVIE_HEIGHT, &mVideoVramX, &mVideoVramY, 16, PackAnywhere, 0);
    Pack_NoRight = 0;
    Pack_NoBottom = 0;

    mVideoPoly = (POLY_FT4 *)Mem_New(sizeof(POLY_FT4), BIGHEAP, 1);
    setPolyFT4(mVideoPoly);
    setRGB0(mVideoPoly, 128, 128, 128);
    setUV4(mVideoPoly,
           mVideoVramX & 0x3F,
           mVideoVramY & 0xFF,
           mVideoW + (mVideoVramX & 0x3F),
           mVideoVramY & 0xFF,
           mVideoVramX & 0x3F,
           mVideoH + (mVideoVramY & 0xFF),
           mVideoW + (mVideoVramX & 0x3F),
           mVideoH + (mVideoVramY & 0xFF));
    setSemiTrans(mVideoPoly, 0);
    setShadeTex(mVideoPoly, 0);
    setTPage(mVideoPoly, 2, 0, mVideoVramX, mVideoVramY);

    mLevel = level;
    mNewLevel = NoNewLevel;
    mState = INITIALIZE_VIDEO;
    mCount = MOVIE_START_DELAY;
    mVideoOffsX = 10;
    mVideoOffsY = 19;

    Sint32 order[NUM_LEVEL_VIDEOS];
    Spooler::OrderHelper(order, NUM_LEVEL_VIDEOS, level);

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        char name[16];
        Sint32 num = order[i];
        sprintf(name, "%s", Levels[num].pImageName);
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(name, 0);
    }
}

/**
 * Stop the movie and release the pictures and the movie's place in video memory.
 */
VideoScreenElement::~VideoScreenElement()
{
    DrawSync(0);
    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
        delete mVideoSprite[i];
    Mem_Delete(mVideoPoly);
    Pack_Unpack(mVideoVramX, mVideoVramY);
    GameFMV_StopFMV();
}

/**
 * Draw the movie, or the level's picture before the movie is shown, then the
 * window. What the screen shows there is first copied to the movie's place, so
 * a level without a movie keeps its picture.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void VideoScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 video_x = mScreenX + x + mVideoOffsX;
    Sint32 video_y = mScreenY + y + mVideoOffsY;

    if (mState == PLAYING_VIDEO || mState == STOPPING_VIDEO)
    {
        setXYWH(mVideoPoly, video_x, video_y, mVideoW, mVideoH);
        addPrim(pDoubleBuffer->PanelOT, mVideoPoly);
    }
    else
    {
        mVideoSprite[mLevel]->draw(video_x, video_y, 0);
    }

    if (mState == SWITCHING_TO_VIDEO_DISPLAY && mCount == 0)
    {
        RECT r;
        setRECT(&r, video_x, pDoubleBuffer->Top + video_y, mVideoW, mVideoH);
        MoveImage(&r, mVideoVramX, mVideoVramY);
        mState = PLAYING_VIDEO;
    }

    ScreenElementList::draw(x, y);
}

/**
 * Take over the pictures that have been loaded, then start, play or change the
 * movie. The first movie only starts once every file has been loaded.
 */
void VideoScreenElement::update()
{
    switch (mState)
    {
    case INITIALIZE_VIDEO:
        for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
        {
            if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
            {
                void *data = Spooler::SpoolMgr->GetFile(mSpoolID[i]);
                mVideoSprite[i]->setData(data);
                Mem_Delete(data);
            }
        }
        if (mCount != 0)
        {
            mCount--;
            if (mCount != 0) break;
        }
        if (Spooler::SpoolMgr->IsSetDone()) mState = STARTING_VIDEO;
        break;

    case STARTING_VIDEO:
        if (Levels[mLevel].STR != 0)
        {
            GameFMV_SetStartTrack(Levels[mLevel].STR);
            GameFMV_StartX = mVideoVramX;
            GameFMV_EndX = mVideoVramX + mVideoW;
            GameFMV_StartY = mVideoVramY;
            GameFMV_StartFMV(1);
        }
        mState = SWITCHING_TO_VIDEO_DISPLAY;
        mCount = MOVIE_SHOW_DELAY;
        break;

    case SWITCHING_TO_VIDEO_DISPLAY: mCount--; break;

    case PLAYING_VIDEO:
        GameFMV_SyncFMV(1);
        if (mNewLevel != NoNewLevel) mState = STOPPING_VIDEO;
        break;

    case STOPPING_VIDEO:
        if (Levels[mLevel].STR != 0) GameFMV_StopFMV();
        mVideoSprite[mLevel]->unpack();
        mVideoSprite[mNewLevel]->pack();
        mLevel = mNewLevel;
        mNewLevel = NoNewLevel;
        mState = STARTING_VIDEO;
        break;
    }

    ScreenElementList::update();
}

/**
 * Show another level.
 *
 * @param level Level whose movie comes next.
 */
void VideoScreenElement::SetLevel(Sint32 level)
{
    mNewLevel = level;
}
