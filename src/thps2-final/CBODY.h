#include "TYPES.h"
#include "CFRICTION.h"
#include "CITEM.h"

#ifndef THPS2_CBODY_H
#define THPS2_CBODY_H

struct CVector;

/** Item that can release what it owns before it is destroyed. */
struct CSimpleBody : CItem
{
    /** Release what the item owns; the base owns nothing. */
    virtual void DeleteStuff() {}
};

/**
 * Item with physical motion, friction and shadow state; the
 * methods are implemented in OB.cpp.
 */
struct CBody : CSimpleBody
{
    /**
     * Flags in mCBodyFlags shared by AI, collision tests and object creation.
     */
    enum BodyFlag {
        CBODY_SUSPENDED = 1 << 0,
        CBODY_RADIALSUSPENSION = 1 << 1,
        CBODY_CANBESEEDED = 1 << 2,
        CBODY_HASSHADOW = 1 << 3,
        /** Cleared for a body that only runs a script. Nothing reads it. */
        CBODY_TARGETTABLE = 1 << 4,
        /** Survives the clearing of the body lists. Nothing sets it. */
        CBODY_PROTECTED = 1 << 5,
        CBODY_ZOMBIE = 1 << 6,
        CBODY_TIMETODIE = 1 << 7
    };

    /** Flags in mInputFlags: what reached the body since its last frame. */
    enum InputFlag {
        INPUT_SIGNAL = 1 << 0,
        /** The camera shook. Nothing reads it. */
        INPUT_CAMERASHAKE = 1 << 1
    };

    struct CVector mVel;
    struct CVector mAcc;
    struct CBody **mppOriginalList;
    Uint16 mInputFlags;
    Uint16 mCBodyFlags;
    struct CFriction mFric;
    struct CSVector mAngVel;
    struct CSVector mAngAcc;
    struct CFriction mAngFric;
    struct CSVector mNormal;
    Uint8 mEventFlags;
    Uint32 mEllipsoidRGB;
    Uint16 mEllipsoidScale;
    Sint16 mEllipsoidOTPushback;
    CVector mShadowPos;
    CSVector mShadowNormal;
    struct CQuadBit *mpShadow;
    Uint16 mShadowScale;
    Sint16 mShadowDist;
    Sint16 mShadowThreshold;
    Uint16 mRMinor;
    Uint16 mNode;
    Uint16 mCollision;
    Sint16 mHealth;
    Uint32 mPlayerDist;
    struct CVector mOldPos;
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
    /** Run this body's per-frame behavior and AI. */
    void InterleaveAI();
    /** Configure this body's lighting state; the base does nothing. */
    virtual void DoLightingSetup() {}
    /** Apply a hit and report whether it was accepted. */
    virtual Sint32 Hit(Sint32 Damage, const CVector &knock, Sint32 whathit);
    /** Insert this body at the head of a linked body list. */
    void AttachTo(CBody **ppList);
    /** Remove this body from a linked body list. */
    void DeleteFrom(CBody **ppList);
    /** Decode and store one packed position triple. */
    Sint16 *SquirtPos(Sint16 *p_info);
    /** Decode and store one packed angle triple. */
    Sint16 *SquirtAngles(Sint16 *p_info);
    /** Move this body from its live list to the suspended list. */
    void Suspend(CBody **ppOriginalList);
    /** Restore this body to its saved live list. */
    void UnSuspend();
    /** Enable shadow rendering for this body. */
    void ShadowOn();
    /** Destroy this body's shadow and clear its shadow flag. */
    void KillShadow();
    /** Rebuild or retire this body's shadow and refresh its opacity. */
    void UpdateShadow();
    /** Mark this body as one that only runs a script. */
    void SetScriptOnly() { mCBodyFlags &= ~CBODY_TARGETTABLE; }
    /** Return whether this body has been marked dead. */
    Sint32 IsDead() const;
};

#endif // THPS2_CBODY_H
