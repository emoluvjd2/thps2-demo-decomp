// TEXTWIN.cpp -- On-screen text windows. The game creates none.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "MEM.h"

/** One linked text window and its line-rendering storage. */
struct CTextWindow : CClass
{
    POLY_F4 mPoly;
    Sint32 mX;
    Sint32 mY;
    Sint32 mWidth;
    Sint32 mHeight;
    void *mpLineData;
    Uint8 *mpLineFlags;
    Uint8 mTextR[4];
    Uint8 mTextG[4];
    Uint8 mTextB[4];
    char *mpTitle;
    CTextWindow *mpNext;
    CTextWindow *mpPrevious;
    Sint32 mNumLines;

    /** Unlinks the window and releases its line buffers. */
    ~CTextWindow();
};

/** Head of the list of text windows. */
static CTextWindow *WinList = 0;

/**
 * Unlinks the window from the window list and frees its line data and line
 * flags.
 */
CTextWindow::~CTextWindow()
{
    if (mpNext != 0)
    {
        mpNext->mpPrevious = mpPrevious;
    }
    if (mpPrevious != 0)
    {
        mpPrevious->mpNext = mpNext;
    }
    if (WinList == this)
    {
        WinList = mpNext;
    }
    Mem_Delete(mpLineData);
    Mem_Delete(mpLineFlags);
}
