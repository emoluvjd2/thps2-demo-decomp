// Scalar motion between two positions with specified endpoint velocities.
#ifndef MISCTOOLS_INC_H
#define MISCTOOLS_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/**
 * Cubic motion over a fixed number of steps. X is the last sampled position.
 * Nothing sets or reads V.
 */
struct Slider : CClass
{
    Sint32 X;
    Sint32 V;
    Sint32 X0;
    Sint32 X1;
    Sint32 V0;
    Sint32 V1;
    Sint32 A0;
    Sint32 DerivA;
    Sint32 T;
    Sint32 TMax;

    /** Initialize the acceleration coefficients. */
    Slider();
    /** Set the positions and velocities at the start and end of the motion. */
    void setStartEnd(Sint32 x0, Sint32 x1, Sint32 v0, Sint32 v1);
    /** Set the number of steps, compute the cubic and start at step zero. */
    void setCycles(Sint32 cycles);
    /** Sample X and advance, or return true if no samples remain. */
    bool Step();
};

#endif // MISCTOOLS_INC_H
