#ifndef FRONTPRE_H
#define FRONTPRE_H

#include "TYPES.h"
#include "CCLASS.h"

enum { FrontPreFileNameLength = 32 };

/** Loads and fades in the PRE archive needed by a front-end screen. */
struct FrontPreLoader : CClass {
    char mFileName[FrontPreFileNameLength];
    Sint32 mSpoolID;
    Sint32 mTimeout;
    Sint32 mFade;
    Sint32 mActive;

    FrontPreLoader();
    ~FrontPreLoader();
    Sint32 BeginLoad(Sint32 whichScreen);
    Sint32 DoneLoading();
};

#endif // FRONTPRE_H
