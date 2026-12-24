// Scalar motion between two positions with specified endpoint velocities.
#ifndef MISCTOOLS_INC_H
#define MISCTOOLS_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/**
 * Cubic motion over a fixed number of steps. X is the last sampled position.
 * V is present in the demo layout but is not updated by the recovered methods.
 */
struct Slider : CClass {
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
    void SetEndpoints(Sint32 x0, Sint32 x1, Sint32 v0, Sint32 v1);
    /** Recompute the cubic for these endpoints and start at time zero. */
    void SetDuration(Sint32 duration);
    /** Sample X and advance, or return true if no samples remain. */
    bool Step();
};

#endif // MISCTOOLS_INC_H
