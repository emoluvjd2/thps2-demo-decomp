#ifndef SLINESEG_INC_H
#define SLINESEG_INC_H

#include "globals.h"

/** One coloured endpoint in a rendered polyline. */
struct SLineSeg {
    struct CVector End;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char code;
};

#endif // SLINESEG_INC_H
