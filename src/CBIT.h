// Shared transient-particle class declaration.
#ifndef THPS2_CBIT_H
#define THPS2_CBIT_H

#include "TYPES.h"
#include "CVECTOR.h"
#include "CFRICTION.h"

/**
 * Base transient particle: its list links, age and lifetime, and its
 * position, velocity, acceleration and friction.
 */
struct CBit {
    struct CBit *mPrevious;
    struct CBit *mNext;
    Sint16 mAge;
    Uint16 mLifetime;
    struct CVector mTweenPos;
    struct CVector mPos;
    struct CVector mVel;
    struct CVector mAcc;
    struct CFriction mFric;
    Uint8 mDead;
    Uint16 mFrigDeltaZ;
    Uint8 mProtected;
    Uint8 mType;

    /** Construct the base transient-bit state. */
    CBit();
    /** Allocate zero-initialized storage from the transient-bit heap. */
    static void *operator new(Uint32 size) throw();
    /** Destroy the dynamic particle type through the owning allocator. */
    virtual ~CBit();
    /** Insert this bit at the head of a transient-bit list. */
    void AttachTo(void *list);
    /** Remove this bit from a transient-bit list. */
    void DeleteFrom(void *list);
    /** Mark this bit for removal. */
    void Die();
    /** Assign the bit's world-space position. */
    void SetPos(const CVector &position);
    /** Default movement hook for transient bits. */
    virtual void Move() {}
    /** Releases transient-bit storage through the owning allocator. */
    static void operator delete(void *p);
};

#endif // THPS2_CBIT_H
