#ifndef BMR_INC_H
#define BMR_INC_H

// Both pointers are defined by BMR.cpp.
/** Compressed background image data. */
extern unsigned short *pCompressedBMR;

/**
 * Background image that Db_DisplayDraw uploads to the frame buffer when the
 * background is enabled.
 */
extern char *pBMR;

#endif // BMR_INC_H
