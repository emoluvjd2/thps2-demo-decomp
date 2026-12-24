// BMR.cpp -- Pointers to the full-screen background (BMR) image data.
// Object: bmr.obj

#include "TYPES.h"
#include "BMR.h"
#include "MEM.h"

extern "C"
{
    #include <STDIO.H>
}

/** Compressed background image data. */
Uint16 *pCompressedBMR = 0;

/**
 * Background image that Db_DisplayDraw uploads to the frame buffer when the
 * background is enabled.
 */
char *pBMR = 0;

/**
 * Allocate the background image and report where it went. Nothing calls this,
 * so the linker kept only its two messages. The rest is inferred from them.
 */
void AllocateBMR(Sint32 Size)
{
    printf("\nsize is %d", Size);
    pBMR = (char *)Mem_New(Size, 1, 1);
    printf("\nmemory allocated at: %x", pBMR);
}
