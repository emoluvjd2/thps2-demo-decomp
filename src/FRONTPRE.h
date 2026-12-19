#ifndef FRONTPRE_H
#define FRONTPRE_H

#include "globals.h"

enum {
    FrontPreFileNameLength = 32,
    FrontPreInfoCount = 2,
};

/** Maps one front-end screen identifier to its PRE archive filename. */
struct _FrontPreInfo {
    int whichScreen;
    char *pFileName;
};

/** Loads and fades in the PRE archive needed by a front-end screen. */
struct FrontPreLoader : CClass {
    char mFileName[FrontPreFileNameLength];
    int mSpoolID;
    int mTimeout;
    int mFade;
    int mActive;

    FrontPreLoader();
    ~FrontPreLoader();
    int BeginLoad(int whichScreen);
    int DoneLoading();
};

#endif // FRONTPRE_H
