#ifndef THPS2_MODELBOUNDS_H
#define THPS2_MODELBOUNDS_H

#include "TYPES.h"

/** The signed axis extremes of an SModel bounding box. */
struct ModelBounds
{
    Sint16 xmax;
    Sint16 xmin;
    Sint16 ymax;
    Sint16 ymin;
    Sint16 zmax;
    Sint16 zmin;
};

/** Signed halfwords in the order used by the PSX model and ModelBounds. */
enum ModelBoxIndex
{
    ModelXMax, ModelXMin,
    ModelYMax, ModelYMin,
    ModelZMax, ModelZMin
};

// Each axis of SModel::Box packs two signed coordinates into one word.
// The PS1 stores the maximum first, followed by the minimum.

/** Extract the signed minimum from the high half of a model axis. */
static inline Sint16 ModelMinimum(Sint32 axis)
{
    return axis >> 16;
}

/** Narrow the low half of a model axis to its signed maximum. */
static inline Sint16 ModelMaximum(Sint32 axis)
{
    return axis;
}

#endif
