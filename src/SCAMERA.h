#ifndef SCAMERA_INC_H
#define SCAMERA_INC_H

#include "TYPES.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/**
 * Render-camera state shared by the camera and the renderer.
 *
 * The structure is 164 bytes.
 */
struct SCamera
{
    Uint32 Style;
    VECTOR Position;
    VECTOR Focus;
    Sint32 Distance;
    Sint32 Height;
    SVECTOR Angles;
    MATRIX Transform;
    MATRIX Inverse;
    MATRIX View;
    VECTOR Up;
};

/** Two render-camera slots, defined by CAMERA.cpp. */
extern SCamera MikeCamera[2];

#endif // SCAMERA_INC_H
