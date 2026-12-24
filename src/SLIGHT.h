// Fixed-function lighting descriptor shared by the model renderers.
#ifndef SLIGHT_INC_H
#define SLIGHT_INC_H

#include "TYPES.h"

/**
 * Direction, colour, and ambient terms consumed by the PSX GTE lighting path.
 */
struct SLight {
    Sint16 LightMatrix[3][3];
    Uint16 Pad1;
    Sint16 ColorMatrix[3][3];
    Uint16 Pad2;
    Sint32 BackColor[3];
};

#endif // SLIGHT_INC_H
