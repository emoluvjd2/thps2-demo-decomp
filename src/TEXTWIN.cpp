// TEXTWIN.cpp -- Linked list of on-screen text windows

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "MEM.h"

/** One linked text window and its line-rendering storage. */
struct CTextWindow : CClass {
    POLY_F4 mPoly;
    s32 mX;
    s32 mY;
    s32 mWidth;
    s32 mHeight;
    void *mpLineData;
    u8 *mpLineFlags;
    u8 mTextR[4];
    u8 mTextG[4];
    u8 mTextB[4];
    char *mpTitle;
    CTextWindow *mpNext;
    CTextWindow *mpPrevious;
    s32 mNumLines;

    /** Unlinks the window and releases its line buffers. */
    ~CTextWindow();
};

/** Head of the list of text windows. */
static CTextWindow *WinList = 0;

// Functions

/**
 * Unlinks the window from the window list and frees its line data and line
 * flags.
 */
CTextWindow::~CTextWindow() {
    if (mpNext != 0) {
        mpNext->mpPrevious = mpPrevious;
    }
    if (mpPrevious != 0) {
        mpPrevious->mpNext = mpNext;
    }
    if (WinList == this) {
        WinList = mpNext;
    }
    Mem_Delete(mpLineData);
    Mem_Delete(mpLineFlags);
}
