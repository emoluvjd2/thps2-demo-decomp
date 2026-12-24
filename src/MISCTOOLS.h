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
    s32 X;
    s32 V;
    s32 X0;
    s32 X1;
    s32 V0;
    s32 V1;
    s32 A0;
    s32 DerivA;
    s32 T;
    s32 TMax;

    /** Initialize the acceleration coefficients. */
    Slider();
    /** Set the positions and velocities at the start and end of the motion. */
    void SetEndpoints(s32 x0, s32 x1, s32 v0, s32 v1);
    /** Recompute the cubic for these endpoints and start at time zero. */
    void SetDuration(s32 duration);
    /** Sample X and advance, or return true if no samples remain. */
    bool Step();
};

#endif // MISCTOOLS_INC_H
