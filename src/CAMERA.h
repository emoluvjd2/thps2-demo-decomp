// Interface for CAMERA.cpp.
#ifndef CAMERA_INC_H
#define CAMERA_INC_H

#include "TYPES.h"
#include "CVECTOR.h"

/** A compact camera stick pose with a quaternion, length and offset. */
struct CamPosStruct {
    Sint16 mStickO_x;
    Sint16 mStickO_y;
    Sint16 mStickO_z;
    Sint16 mStickO_w;
    Sint16 mStickLength;
    Sint16 mStickOffset_x;
    Sint16 mStickOffset_y;
    Sint16 mStickOffset_z;
};

/** Height, pitch and viewing distance for a named camera preset. */
struct SPresetCamera {
    Sint16 YOffset;
    Sint16 Pitch;
    Sint16 Dist;
    char *pName;
};

/** Distance, offset and pitch applied to the active camera. */
extern Sint32 Camera_CamDist;
extern CVector Camera_CamOffset;
extern Sint32 Camera_CamPitch;

/** Number of live camera objects. */
extern Sint32 NumCameras;

#endif // CAMERA_INC_H
