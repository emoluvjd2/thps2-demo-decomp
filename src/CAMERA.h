// Interface for CAMERA.cpp.
#ifndef CAMERA_INC_H
#define CAMERA_INC_H

#include "TYPES.h"
#include "CVECTOR.h"

/** Height, pitch and viewing distance for a named camera preset. */
struct SPresetCamera {
    Sint16 YOffset;
    Sint16 Pitch;
    Sint16 Dist;
    char *pName;
};

/** Distance, offset and pitch that the camera uses in this frame. */
extern Sint32 Camera_CamDist;
extern CVector Camera_CamOffset;
extern Sint32 Camera_CamPitch;

/** Number of live camera objects. */
extern Sint32 NumCameras;

#endif // CAMERA_INC_H
