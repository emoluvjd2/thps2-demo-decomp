#ifndef FRONTPRE_H
#define FRONTPRE_H

#include "TYPES.h"
#include "CCLASS.h"

/** Longest file name with its end. */
enum { FrontPreFileNameLength = 32 };

/** Loads and fades in the PRE archive needed by a front-end screen. */
struct FrontPreLoader : CClass
{
    char mFileName[FrontPreFileNameLength];
    Sint32 mSpoolID;
    Sint32 mTimeout;
    Sint32 mFade;
    Sint32 mActive;

    /** Build a loader that has nothing to load. */
    FrontPreLoader();
    /** Destroy the loader. */
    ~FrontPreLoader();
    /** Ask for the file of a screen; returns 1 once a file is asked for. */
    Sint32 BeginLoad(Sint32 whichScreen);
    /** Go on loading for one frame, with a fade over the picture; returns 1 at the end. */
    Sint32 DoneLoading();
};

#endif // FRONTPRE_H
