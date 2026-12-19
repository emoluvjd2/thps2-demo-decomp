// BMR.cpp -- Pointers to the full-screen background (BMR) image data.
// Object: bmr.obj

#include "BMR.h"

/** Compressed background image data. */
unsigned short *pCompressedBMR = 0;

/**
 * Background image that Db_DisplayDraw uploads to the frame buffer when the
 * background is enabled.
 */
char *pBMR = 0;
