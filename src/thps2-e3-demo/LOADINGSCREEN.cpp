// LOADINGSCREEN.cpp -- The picture, text and progress bar shown while a level loads.

#include "TYPES.h"
#include <STDLIB.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "LOADINGSCREEN.h"
#include "DBAPI.h"
#include "MAIN.h"
#include "MEM.h"
#include "RFRONT.h"
#include "UTILS.h"

/**
 * Four colors, each as red, green and blue: a dark and a light one, and both again
 * a little brighter. Nothing uses them. That they are for the bar is a best guess.
 */
Sint32 LoadingBar_DarkR = 40;
Sint32 LoadingBar_DarkG = 39;
Sint32 LoadingBar_DarkB = 44;
Sint32 LoadingBar_LightR = 184;
Sint32 LoadingBar_LightG = 172;
Sint32 LoadingBar_LightB = 184;
Sint32 LoadingBar_DarkEdgeR = 57;
Sint32 LoadingBar_DarkEdgeG = 56;
Sint32 LoadingBar_DarkEdgeB = 56;
Sint32 LoadingBar_LightEdgeR = 206;
Sint32 LoadingBar_LightEdgeG = 204;
Sint32 LoadingBar_LightEdgeB = 214;

/** Copies of two of the values above, also not used. */
Sint32 LoadingBar_FirstB = LoadingBar_DarkEdgeB;
Sint32 LoadingBar_LastB = LoadingBar_LightEdgeB;

/** Nothing uses these two. */
Sint32 LoadingBar_FirstUnused = 0;
Sint32 LoadingBar_LastUnused = 0;

/** When loading started, in vertical blanks. */
Uint32 StartVblanks = 0;
/** How far loading has got, and the whole, in blanks. */
Uint32 TotalProgress = 0;
Uint32 TotalSize = 0;
/** Whether the progress bar is being drawn. */
Sint32 GaugeOn = 0;

/** Nothing uses this one. */
Sint32 LoadingBar_Unused = 0;

/** Place of the bar on the screen. */
Sint32 LoadingBar_X;
Sint32 LoadingBar_Y;
Sint32 LoadingBar_W;
Sint32 LoadingBar_H;

/** Clear the bar's place and start filling it over a number of seconds. The name is a best guess. */
void LoadingScreen_StartGauge(Sint32 seconds, Sint32 y, Sint32 width, Sint32 height)
{
    RECT rect;

    GaugeOn = 1;
    LoadingBar_W = width;
    LoadingBar_X = SCREENWIDTH / 2 - width / 2;
    LoadingBar_Y = y;
    LoadingBar_H = height;
    TotalProgress = 0;
    TotalSize = seconds * FramesPerSecond;
    StartVblanks = Vblanks;
    rect.x = LoadingBar_X;
    rect.y = LoadingBar_Y;
    rect.w = LoadingBar_W;
    rect.h = LoadingBar_H;
    ClearImage(&rect, 0, 0, 0);
}

/** Stop the progress bar where it stands. */
void LoadingScreen_GaugeOff(void)
{
    GaugeOn = 0;
}

/**
 * Draw the progress bar for the time that has gone by. It is full after the time
 * that LoadingScreen_StartGauge was given, also when loading takes longer. The
 * blue bar is for a time of zero, which no screen asks for.
 */
void LoadingScreen_UpdateProgress(void)
{
    RECT rect;

    if (BackOut || !GaugeOn) return;
    TotalProgress = Vblanks - StartVblanks;
    if (TotalProgress > TotalSize) TotalProgress = TotalSize;
    rect.x = LoadingBar_X;
    rect.y = LoadingBar_Y;
    rect.w = 0; // Set again below in both cases.
    rect.h = LoadingBar_H;
    if (TotalSize == 0 || TotalProgress > TotalSize)
    {
        rect.w = LoadingBar_W;
        ClearImage(&rect, 0, 0, 255);
    }
    else
    {
        rect.w = LoadingBar_W * TotalProgress / TotalSize;
        ClearImage(&rect, 150, 0, 0);
    }
}

/** Copy the picture without its progress bar over the one with it. */
void LoadingScreen_RemoveBar(void)
{
    RECT rect;

    rect.x = LoadingBar_X;
    rect.y = LoadingBar_Y + DbFrameBufferHeight;
    rect.w = LoadingBar_W;
    rect.h = LoadingBar_H;
    unsigned long *image = (unsigned long *)Mem_New(rect.w * rect.h * 2, SMALLHEAP, 1);
    DrawSync(0);
    StoreImage(&rect, image);
    DrawSync(0);
    rect.y -= DbFrameBufferHeight;
    LoadImage(&rect, image);
    DrawSync(0);
    Mem_Delete(image);
}
