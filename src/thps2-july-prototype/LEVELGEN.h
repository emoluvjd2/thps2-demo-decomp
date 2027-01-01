// The grids of the park editor.
#ifndef LEVELGEN_INC_H
#define LEVELGEN_INC_H

#include "TYPES.h"

/**
 * Numbers that stand for no model in a slot of the park, for no gap, and for no
 * theme or size: none is chosen, or the present one stays.
 */
enum { NoGridModel = -1, NoGap = -1, NoTheme = -1, NoParkSize = -1 };

/** Pieces that can stand on top of each other in one square. */
enum { NUM_CELL_SLOTS = 5 };

/** One square of the park: the pieces on it, their rotation and the height it reaches. */
struct GridCell
{
    Sint16 modelIndex[NUM_CELL_SLOTS];
    Uint8 rot[NUM_CELL_SLOTS];
    Uint8 numUsedSlots;
};

/** The items of the park that reach into one zone. */
struct ZoneCell
{
    enum { MAX_ITEMS_IN_ZONE = 96 };

    Uint8 num;
    Uint16 item[MAX_ITEMS_IN_ZONE];
};

/** The generated models that stand in one square. */
struct MapCell
{
    struct EditorOutModel *modelInSlot[NUM_CELL_SLOTS];
};

/** The rounds in which rails are merged: first the loops, then the others. */
enum MergePass { COMBINE_TYPE_LOOP, COMBINE_TYPE_NONLOOP };

#endif // LEVELGEN_INC_H
