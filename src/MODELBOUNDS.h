#ifndef THPS2_MODELBOUNDS_H
#define THPS2_MODELBOUNDS_H

#include "TYPES.h"

/** The signed axis extremes of an SModel bounding box. */
struct ModelBounds
{
    s16 xmax;
    s16 xmin;
    s16 ymax;
    s16 ymin;
    s16 zmax;
    s16 zmin;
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
static inline s16 ModelMinimum(s32 axis)
{
    return axis >> 16;
}

/** Narrow the low half of a model axis to its signed maximum. */
static inline s16 ModelMaximum(s32 axis)
{
    return axis;
}

#endif
