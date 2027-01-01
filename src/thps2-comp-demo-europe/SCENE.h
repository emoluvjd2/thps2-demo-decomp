#ifndef THPS2_SCENE_H
#define THPS2_SCENE_H

#include "TYPES.h"

/** Position or direction with 32-bit components. */
struct Vector
{
    Sint32 vx;
    Sint32 vy;
    Sint32 vz;

    /** Assign all three components. */
    void Set(Sint32 _x, Sint32 _y, Sint32 _z)
    {
        vx = _x;
        vy = _y;
        vz = _z;
    }
};

/** Position or set of angles with 16-bit components. */
struct SVector
{
    Sint16 vx;
    Sint16 vy;
    Sint16 vz;
};

/** Rotation and position of one part of an animated model. */
struct SMatrix
{
    Sint16 m[3][3];
    Sint16 t[3];
};

/** A model placed in the world. */
typedef struct Item
{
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
