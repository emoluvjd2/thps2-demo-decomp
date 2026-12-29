// The lights on a model.
#ifndef SLIGHT_INC_H
#define SLIGHT_INC_H

#include "TYPES.h"

/** Directions and colors of three lights and the color of the shadow, for the GTE. */
struct SLight {
    Sint16 LightMatrix[3][3];
    Uint16 Pad1;
    Sint16 ColorMatrix[3][3];
    Uint16 Pad2;
    Sint32 BackColor[3];
};

#endif // SLIGHT_INC_H
