// Interface for CAMERA.cpp.
#ifndef CAMERA_INC_H
#define CAMERA_INC_H

#include "CVECTOR.h"

/** A compact camera stick pose with a quaternion, length and offset. */
struct CamPosStruct {
    short mStickO_x;
    short mStickO_y;
    short mStickO_z;
    short mStickO_w;
    short mStickLength;
    short mStickOffset_x;
    short mStickOffset_y;
    short mStickOffset_z;
};

/** Height, pitch and viewing distance for a named camera preset. */
struct SPresetCamera {
    short YOffset;
    short Pitch;
    short Dist;
    char *pName;
};

/** Distance, offset and pitch applied to the active camera. */
extern int Camera_CamDist;
extern CVector Camera_CamOffset;
extern int Camera_CamPitch;

/** Number of live camera objects. */
extern int NumCameras;

#endif // CAMERA_INC_H
