#ifndef BMR_INC_H
#define BMR_INC_H

#include "TYPES.h"

/** Decoded image uploaded by Db_DisplayDraw when the background is enabled. */
extern char *pBMR;

/** Compressed background data. Init_Restart clears both image pointers. */
extern Uint16 *pCompressedBMR;

#endif // BMR_INC_H
