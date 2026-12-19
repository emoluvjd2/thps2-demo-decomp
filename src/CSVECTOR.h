#ifndef CSVECTOR_INC_H
#define CSVECTOR_INC_H

struct CFriction;

/** Packed three-component short vector used for angles and directions. */
struct CSVector {
    short vx;
    short vy;
    short vz;

#ifdef __cplusplus
    /** Leave the components unset. */
    CSVector() {}
    /** Build a vector from three short components. */
    CSVector(short x, short y, short z)
    {
        vx = x;
        vy = y;
        vz = z;
    }
    /** Assign all three short-vector components. */
    void Set(short x, short y, short z)
    {
        vx = x;
        vy = y;
        vz = z;
    }
    /** Keep the low twelve bits of every component (angles 0 to 4095). */
    void Mask();
    /** Clear components between -1 and 1. */
    void KillSmall();
    /** Add another vector component by component. */
    CSVector &operator+=(const CSVector &vector);
    /** Divide every component by an integer. */
    CSVector &operator/=(const int &divisor);
    /** Reduce each component by itself shifted right by its friction shift. */
    CSVector &operator%=(const CFriction &friction);
#endif
};

#endif // CSVECTOR_INC_H
