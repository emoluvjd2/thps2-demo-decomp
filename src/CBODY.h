#include "TYPES.h"
#include "CFRICTION.h"
#include "CITEM.h"

#ifndef THPS2_CBODY_H
#define THPS2_CBODY_H

struct CVector;

/**
 * Item with physical motion, friction, shadow and AI-cadence state; the
 * methods are implemented in OB.cpp.
 */
struct CBody : CItem {
    /** Flags in mCBodyFlags shared by AI, collision tests and object creation. */
    enum BodyFlag {
        Suspended = 1 << 0,
        SuspendByDistance = 1 << 1,
        SeedableBody = 1 << 2,
        ShadowEnabled = 1 << 3,
        MarkedDead = 1 << 6,
        PendingDeletion = 1 << 7
    };

    struct CBody **mppOriginalList;
    Uint16 mInputFlags;
    Uint16 mCBodyFlags;
    struct CVector mVel;
    struct CVector mAcc;
    struct CFriction mFric;
    struct CSVector mAngVel;
    struct CSVector mAngAcc;
    struct CFriction mAngFric;
    struct CSVector mNormal;
    Uint8 mEventFlags;
    Uint32 mEllipsoidRGB;
    Uint16 mEllipsoidScale;
    Sint16 mEllipsoidOTPushback;
    struct CVector mShadowPos;
    struct CSVector mShadowNormal;
    struct CQuadBit *mpShadow;
    Uint16 mShadowScale;
    Sint16 mShadowDist;
    Sint16 mShadowThreshold;
    Sint32 mPushVal;
    Uint16 mRMinor;
    Uint16 mNode;
    Uint16 mCollision;
    Sint16 mHealth;
    Uint32 mPlayerDist;
    Uint8 mAIFrequency;
    Uint8 mAICount;
    struct CVector mOldPos;
    struct CVector mTweenPos;
    struct CVector mNewPos;
    struct CVector mDPos;
    struct CSVector mOldAngles;
    struct CSVector mNewAngles;
    struct CSVector mDAngles;
    /** Initialize a body with the default item and physics state. */
    CBody();
    /** Destroy this body's shadow before the item base is torn down. */
    virtual ~CBody();
    /** Mark this body dead. */
    virtual void Die();
    /** Run the base body's AI behavior; the base does nothing. */
    virtual void AI() {}
    /** Run this body's per-frame behavior; the base does nothing. */
    virtual void EveryFrame() {}
    /** Interleave expensive AI samples across frames. */
    void InterleaveAI();
    /** Configure this body's lighting state; the base does nothing. */
    virtual void DoLightingSetup() {}
    /** Apply a hit and report whether it was accepted. */
    virtual Sint32 Hit(Sint32 damage, const CVector &knock, Sint32 whatHit);
    /** Release body-owned resources; the base owns none. */
    virtual void DeleteStuff() {}
    /** Insert this body at the head of a linked body list. */
    void AttachTo(CBody **list);
    /** Remove this body from a linked body list. */
    void DeleteFrom(CBody **list);
    /** Decode and store one packed position triple. */
    Sint16 *SquirtPos(Sint16 *info);
    /** Decode and store one packed angle triple. */
    Sint16 *SquirtAngles(Sint16 *info);
    /** Move this body from its live list to the suspended list. */
    void Suspend(CBody **originalList);
    /** Restore this body to its saved live list. */
    void UnSuspend();
    /** Enable shadow rendering for this body. */
    void ShadowOn();
    /** Destroy this body's shadow and clear its shadow flag. */
    void KillShadow();
    /** Rebuild or retire this body's shadow and refresh its opacity. */
    void UpdateShadow();
    /** Return whether this body has been marked dead. */
    Sint32 IsDead() const;
};

#endif // THPS2_CBODY_H
