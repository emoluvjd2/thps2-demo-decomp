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
    u16 mInputFlags;
    u16 mCBodyFlags;
    struct CVector mVel;
    struct CVector mAcc;
    struct CFriction mFric;
    struct CSVector mAngVel;
    struct CSVector mAngAcc;
    struct CFriction mAngFric;
    struct CSVector mNormal;
    u8 mEventFlags;
    u32 mEllipsoidRGB;
    u16 mEllipsoidScale;
    s16 mEllipsoidOTPushback;
    struct CVector mShadowPos;
    struct CSVector mShadowNormal;
    struct CQuadBit *mpShadow;
    u16 mShadowScale;
    s16 mShadowDist;
    s16 mShadowThreshold;
    s32 mPushVal;
    u16 mRMinor;
    u16 mNode;
    u16 mCollision;
    s16 mHealth;
    u32 mPlayerDist;
    u8 mAIFrequency;
    u8 mAICount;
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
    virtual s32 Hit(s32 damage, const CVector &knock, s32 whatHit);
    /** Release body-owned resources; the base owns none. */
    virtual void DeleteStuff() {}
    /** Insert this body at the head of a linked body list. */
    void AttachTo(CBody **list);
    /** Remove this body from a linked body list. */
    void DeleteFrom(CBody **list);
    /** Decode and store one packed position triple. */
    s16 *SquirtPos(s16 *info);
    /** Decode and store one packed angle triple. */
    s16 *SquirtAngles(s16 *info);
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
    s32 IsDead() const;
};

#endif // THPS2_CBODY_H
