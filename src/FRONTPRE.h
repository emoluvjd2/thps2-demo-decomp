#ifndef FRONTPRE_H
#define FRONTPRE_H

#include "TYPES.h"
#include "CCLASS.h"

enum { FrontPreFileNameLength = 32 };

/** Loads and fades in the PRE archive needed by a front-end screen. */
struct FrontPreLoader : CClass {
    char mFileName[FrontPreFileNameLength];
    s32 mSpoolID;
    s32 mTimeout;
    s32 mFade;
    s32 mActive;

    FrontPreLoader();
    ~FrontPreLoader();
    s32 BeginLoad(s32 whichScreen);
    s32 DoneLoading();
};

#endif // FRONTPRE_H
