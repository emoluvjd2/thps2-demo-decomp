#include "TYPES.h"
#include "globals.h"
#include "CBADDY.h"

#ifndef THPS2_CPLATFORM_H
#define THPS2_CPLATFORM_H

struct CBruce;

/**
 * A scripted platform: a baddy that moves, spins and bounces skaters. The
 * methods are implemented in PLATFORM.cpp.
 */
struct CPlatform : CBaddy {
    /** Initialize a scripted platform from one trigger record. */
    CPlatform(s16 *pInfo, s32 nodeIndex);
    virtual ~CPlatform();

    u16 mScaleXTimer;
    u16 mScaleYTimer;
    u16 mScaleZTimer;
    s16 mScaleXAdjust;
    s16 mScaleYAdjust;
    s16 mScaleZAdjust;
    s16 mBruceHealthAdjust;
    u16 mNumBounces;
    u16 mType;
    u16 mWidth;
    u16 mHeight;
    u16 mDepth;
    u16 mDeathTimer;
    struct CSVector mTargetAngles;
    u32 mTrodUpon;
    u32 mNotTrodUponTimer;
    u32 mLoopingSound;
    s32 mLoopingSoundUpdate;
    struct CVector mBoundingBox;

    /** Apply this platform's configured bounce response to a skater. */
    void Bounce(CBruce *pSkater, const CVector &direction);
    /** Advance a loose platform through angular motion and collision bounces. */
    void BouncyAI();
    /** Run one platform AI update. */
    virtual void AI();
    /** Apply one platform hit and report whether it was accepted. */
    virtual s32 Hit(s32 damage, const CVector &knock, s32 whatHit);
    /** Advance this platform's translation and rotation. */
    void DoPhysics();
    /** Update this platform's movement target. */
    void MoveTo(CVector &pos);
    /** No-op pattern hook used when script processing is disabled. */
    void ProcessPattern();
    /** Execute one scripted platform command. */
    virtual s32 ExecuteCommand(u16 command);
    /** Store one script-visible platform variable. */
    virtual void SetVariable(u16 variable);
    /** Read one script-visible platform variable. */
    virtual s16 GetVariable(u16 variable);
};

#endif // THPS2_CPLATFORM_H
