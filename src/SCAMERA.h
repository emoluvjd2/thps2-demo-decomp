#ifndef SCAMERA_INC_H
#define SCAMERA_INC_H

#include <SYS/TYPES.H>
#include <LIBGTE.H>

/**
 * Render-camera state shared by the camera and the renderer.
 *
 * The structure is 164 bytes.
 */
struct SCamera
{
    unsigned int Style;
    VECTOR Position;
    VECTOR Focus;
    int Distance;
    int Height;
    SVECTOR Angles;
    MATRIX Transform;
    MATRIX Inverse;
    MATRIX View;
    VECTOR Up;
};

/** Two render-camera slots, defined by CAMERA.cpp. */
extern SCamera MikeCamera[2];

#endif // SCAMERA_INC_H
