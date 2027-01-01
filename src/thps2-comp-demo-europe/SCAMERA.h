#ifndef SCAMERA_INC_H
#define SCAMERA_INC_H

#include "TYPES.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** Where a picture is seen from: filled in by the camera and used by the renderer. */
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

/** The render cameras of the two players, defined by CAMERA.cpp. */
extern SCamera MikeCamera[2];

#endif // SCAMERA_INC_H
