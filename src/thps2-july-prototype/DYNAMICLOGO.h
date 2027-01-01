// Company logos on billboards, which change with the skater.
#ifndef DYNAMICLOGO_INC_H
#define DYNAMICLOGO_INC_H

#include "TYPES.h"

/**
 * Find the next logo of a size in a list that ends in a null and is gone
 * through in a circle.  The current logo is tried last, so it is returned when
 * it is the only one of that size.  Returns null without a current logo, or
 * when no logo has the size.
 */
char **DynamicLogo_FindNext(char **pCurrent, char **pStart, Sint32 size);

/** Replace the level's billboards by the logos of the skaters in the game. */
void DynamicLogo_Replace(void);

#endif // DYNAMICLOGO_INC_H
