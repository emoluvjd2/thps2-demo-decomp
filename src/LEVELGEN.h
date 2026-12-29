// The grids of the park editor.
#ifndef LEVELGEN_INC_H
#define LEVELGEN_INC_H

#include "TYPES.h"

/**
 * Numbers that stand for no model in a slot of the park, and for no theme: none
 * is chosen, or the present one stays.
 */
enum { NoGridModel = -1, NoTheme = -1 };

/** Squares along each side of the park being edited. */
extern Sint32 GridSize;

/** Squares along each side of the largest park. */
enum { EditorSide = 24 };

/** Pieces that can stand on top of each other in one square. */
enum { NUM_CELL_SLOTS = 5 };

/** One square of the park: the pieces on it, their rotation and the height it reaches. */
struct GridCell {
    Sint16 modelIndex[NUM_CELL_SLOTS];
    Uint8 rot[NUM_CELL_SLOTS];
    Uint8 numUsedSlots;
};

/** The items of the park that reach into one zone. */
struct ZoneCell {
    Uint8 num;
    Uint16 item[48];
};

/** The generated models that stand in one square. */
struct MapCell {
    struct EditorOutModel *modelInSlot[NUM_CELL_SLOTS];
};

#endif // LEVELGEN_INC_H
