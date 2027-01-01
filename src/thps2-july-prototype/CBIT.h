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
struct CBit
{
    CBit *mPrevious;
    CBit *mNext;
    Sint16 mAge;
    Uint16 mLifetime;
    struct CVector mPos;
    struct CVector mVel;
    struct CVector mAcc;
    struct CFriction mFric;
    Uint8 mDead;
    Uint16 mFrigDeltaZ;
    Uint8 mProtected;
    Uint8 mType;

    /** Give the bit its least friction and count it in. */
    CBit();
    /** Allocate zeroed storage on the small heap and add it to TotalBitUsage. */
    static void *operator new(Uint32 size) throw();
    /** Count the bit out. */
    virtual ~CBit();
    /** Insert this bit at the head of a transient-bit list. */
    void AttachTo(void *p);
    /** Remove this bit from a transient-bit list. */
    void DeleteFrom(void *p);
    /** Mark this bit dead, so that RemoveDeadBits deletes it. */
    void Die();
    /** Assign the bit's world-space position. */
    void SetPos(const CVector &pos);
    /** Move the bit nearer or farther in the ordering table. */
    void SetFrigDeltaZ(Sint32 frig) { mFrigDeltaZ = frig; }
    /** Move the bit for one frame; does nothing here. */
    virtual void Move() {}
    /** Free the storage and take it off TotalBitUsage. */
    static void operator delete(void *p);
};

#endif // THPS2_CBIT_H
