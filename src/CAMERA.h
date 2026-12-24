// Interface for CAMERA.cpp.
#ifndef CAMERA_INC_H
#define CAMERA_INC_H

#include "TYPES.h"
#include "CVECTOR.h"

/** A compact camera stick pose with a quaternion, length and offset. */
struct CamPosStruct {
    s16 mStickO_x;
    s16 mStickO_y;
    s16 mStickO_z;
    s16 mStickO_w;
    s16 mStickLength;
    s16 mStickOffset_x;
    s16 mStickOffset_y;
    s16 mStickOffset_z;
};

/** Height, pitch and viewing distance for a named camera preset. */
struct SPresetCamera {
    s16 YOffset;
    s16 Pitch;
    s16 Dist;
    char *pName;
};

/** Distance, offset and pitch applied to the active camera. */
extern s32 Camera_CamDist;
extern CVector Camera_CamOffset;
extern s32 Camera_CamPitch;

/** Number of live camera objects. */
extern s32 NumCameras;

#endif // CAMERA_INC_H
