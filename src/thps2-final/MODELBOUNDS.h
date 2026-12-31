#ifndef THPS2_MODELBOUNDS_H
#define THPS2_MODELBOUNDS_H

#include "TYPES.h"

/** Index of each extreme when the bounding box of an SModel is taken as six numbers. */
enum ModelBoxIndex { ModelXMax, ModelXMin, ModelYMax, ModelYMin, ModelZMax, ModelZMin };

/** The bounding box of an SModel as its six extremes. */
struct ModelBounds
{
    Sint16 xmax;
    Sint16 xmin;
    Sint16 ymax;
    Sint16 ymin;
    Sint16 zmax;
    Sint16 zmin;
};

/** The bounding box of an SModel by the names of its extremes. */
#define Model_Bounds(model) ((ModelBounds *)&(model)->Box)

#endif // THPS2_MODELBOUNDS_H
