#ifndef CAMERATUNING_INC_H
#define CAMERATUNING_INC_H

#include "TYPES.h"

// Where the camera stands behind the skater, defined by CAMERA.cpp.

/** Distance from the skater, from the camera preset. */
extern Sint32 camDist;
/** Pitch, from the camera preset. */
extern Sint32 camPitch;
/** Height over the skater, from the camera preset; up is negative. */
extern Sint32 camYOffset;

#endif // CAMERATUNING_INC_H
