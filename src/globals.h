// globals.h — Core game types: the sized integer types, CClass, the
// game-space vector classes, and the plain scene-value records shared by
// level and gameplay code.

#ifndef SRC_GLOBALS_H
#define SRC_GLOBALS_H

#include "TYPES.h"
#include "CCLASS.h"

struct CFriction;

#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "CFRICTION.h"

/** Plain 32-bit scene vector, a separate type from the CVector class. */
struct Vector {
    int vx;
    int vy;
    int vz;

#ifdef __cplusplus
    /** Assign all three fixed-point components. */
    void Set(int _x, int _y, int _z)
    {
        vx = _x;
        vy = _y;
        vz = _z;
    }
#endif
};

/** Plain 16-bit scene vector, distinct from CSVector and SDK SVECTOR. */
struct SVector {
    short vx;
    short vy;
    short vz;
};

/** Environment item record shared by scene, collision, and spool code. */
struct Item {
    unsigned short Flags;
    unsigned short Inquiry;
    Vector Position;
    SVector Angles;
    unsigned short Model;
    unsigned char Frame;
    unsigned char TintIndex;
    unsigned char Anim;
    unsigned char Region;
    Item *NextItem;
    unsigned int RGB;
};

/** Compact per-part hook offset stored in region data. */
struct SHook {
    SVector Offset;
    unsigned short Part;
};

/** Packed per-part animation transform with a 16-bit translation. */
struct SMatrix {
    /** A rotation row or the translation vector, in animation-file order. */
    typedef short Row[3];
    Row m[3];
    Row t;
};

#endif // SRC_GLOBALS_H
