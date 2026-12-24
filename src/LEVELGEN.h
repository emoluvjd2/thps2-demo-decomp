// Interface for LEVELGEN.cpp.
#ifndef LEVELGEN_INC_H
#define LEVELGEN_INC_H

#include "TYPES.h"
#include "globals.h"
#include "PSXREGION.h"

// Globals
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "M3DCOLOURSTATE.h"
#include "TRIGSTATE.h"
#include "TRANSPARENTPALFOREDITOR.h"

/** Number of cells along each side of the shared editor grid. */
extern Sint32 GridSize;

/** Editor maps share a square footprint and five vertical piece slots. */
enum EditorGridLayout
{
    EditorSide = 24,
    EditorSlots = 5
};

/** One five-slot cell in the editor's compact piece grid. */
struct GridCell {
    Sint16 modelIndex[EditorSlots];
    Uint8 rot[EditorSlots];
    Uint8 numUsedSlots;
};

/** One generated-level zone and its indexed item list. */
struct ZoneCell {
    Uint8 num;
    Uint16 item[48];
};

/** One five-slot cell in the generated model occupancy map. */
struct MapCell {
    struct EditorOutModel *modelInSlot[EditorSlots];
};

#endif // LEVELGEN_INC_H
