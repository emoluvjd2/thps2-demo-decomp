#ifndef THPS2_SCENE_H
#define THPS2_SCENE_H

#include "TYPES.h"

/** Plain 32-bit scene vector, a separate type from the CVector class. */
typedef struct Vector {
    Sint32 vx;
    Sint32 vy;
    Sint32 vz;

#ifdef __cplusplus
    /** Assign all three fixed-point components. */
    void Set(Sint32 _x, Sint32 _y, Sint32 _z)
    {
        vx = _x;
        vy = _y;
        vz = _z;
    }
#endif
} Vector;

/** Plain 16-bit scene vector, distinct from CSVector and SDK SVECTOR. */
typedef struct SVector {
    Sint16 vx;
    Sint16 vy;
    Sint16 vz;
} SVector;

/** Packed per-part animation transform with a 16-bit translation. */
typedef struct SMatrix {
    Sint16 m[3][3];
    Sint16 t[3];
} SMatrix;

/** Environment item record shared by scene, collision, and spool code. */
typedef struct Item {
    Uint16 Flags;
    Uint16 Inquiry;
    Vector Position;
    SVector Angles;
    Uint16 Model;
    Uint8 Frame;
    Uint8 TintIndex;
    Uint8 Anim;
    Uint8 Region;
    Item *NextItem;
    Uint32 RGB;
} SItem;

#endif // THPS2_SCENE_H
