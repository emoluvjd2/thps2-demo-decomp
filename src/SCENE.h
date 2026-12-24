#ifndef THPS2_SCENE_H
#define THPS2_SCENE_H

#include "TYPES.h"

/** Plain 32-bit scene vector, a separate type from the CVector class. */
typedef struct Vector {
    s32 vx;
    s32 vy;
    s32 vz;

#ifdef __cplusplus
    /** Assign all three fixed-point components. */
    void Set(s32 _x, s32 _y, s32 _z)
    {
        vx = _x;
        vy = _y;
        vz = _z;
    }
#endif
} Vector;

/** Plain 16-bit scene vector, distinct from CSVector and SDK SVECTOR. */
typedef struct SVector {
    s16 vx;
    s16 vy;
    s16 vz;
} SVector;

/** Packed per-part animation transform with a 16-bit translation. */
typedef struct SMatrix {
    s16 m[3][3];
    s16 t[3];
} SMatrix;

/** Environment item record shared by scene, collision, and spool code. */
typedef struct Item {
    u16 Flags;
    u16 Inquiry;
    Vector Position;
    SVector Angles;
    u16 Model;
    u8 Frame;
    u8 TintIndex;
    u8 Anim;
    u8 Region;
    Item *NextItem;
    u32 RGB;
} SItem;

#endif // THPS2_SCENE_H
