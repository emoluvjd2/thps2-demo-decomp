// TEXTWIN.cpp -- Linked list of on-screen text windows
// Object: TEXTWIN.CPP, text 0x8006AA00-0x8006AAB0

#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "MEM.h"

/** One linked text window and its line-rendering storage. */
struct CTextWindow : CClass {
    POLY_F4 mPoly;
    int mX;
    int mY;
    int mWidth;
    int mHeight;
    void *mpLineData;
    unsigned char *mpLineFlags;
    unsigned char mTextR[4];
    unsigned char mTextG[4];
    unsigned char mTextB[4];
    char *mpTitle;
    CTextWindow *mpNext;
    CTextWindow *mpPrevious;
    int mNumLines;

    /** Unlinks the window and releases its line buffers. */
    ~CTextWindow();
};

/** Head of the list of text windows. */
static CTextWindow *WinList = 0;

// Functions

/**
 * Unlinks the window from the window list and frees its line data and line
 * flags.
 *
 * Address:   0x8006AA00
 * CTextWindow::~CTextWindow()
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
