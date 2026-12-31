#ifndef CAMERAAPI_H
#define CAMERAAPI_H

#include "TYPES.h"

/** Seed the camera module's deterministic random state. */
void Camera_InitialRand(Sint32 a);
/** Random number below n, from the camera's own sequence. */
Sint32 Camera_Rnd(Sint32 n);

#endif // CAMERAAPI_H
