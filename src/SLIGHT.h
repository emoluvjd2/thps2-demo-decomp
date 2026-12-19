// Fixed-function lighting descriptor shared by the model renderers.
#ifndef SLIGHT_INC_H
#define SLIGHT_INC_H

/**
 * Direction, colour, and ambient terms consumed by the PSX GTE lighting path.
 */
struct SLight {
    short LightMatrix[3][3];
    unsigned short Pad1;
    short ColorMatrix[3][3];
    unsigned short Pad2;
    int BackColor[3];
};

#endif // SLIGHT_INC_H
