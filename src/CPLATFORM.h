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
    CPlatform(Sint16 *pInfo, Sint32 nodeIndex);
    virtual ~CPlatform();

    Uint16 mScaleXTimer;
    Uint16 mScaleYTimer;
    Uint16 mScaleZTimer;
    Sint16 mScaleXAdjust;
    Sint16 mScaleYAdjust;
    Sint16 mScaleZAdjust;
    Sint16 mBruceHealthAdjust;
    Uint16 mNumBounces;
    Uint16 mType;
    Uint16 mWidth;
    Uint16 mHeight;
    Uint16 mDepth;
    Uint16 mDeathTimer;
    struct CSVector mTargetAngles;
    Uint32 mTrodUpon;
    Uint32 mNotTrodUponTimer;
    Uint32 mLoopingSound;
    Sint32 mLoopingSoundUpdate;
    struct CVector mBoundingBox;

    /** Apply this platform's configured bounce response to a skater. */
    void Bounce(CBruce *pSkater, const CVector &direction);
    /** Advance a loose platform through angular motion and collision bounces. */
    void BouncyAI();
    /** Run one platform AI update. */
    virtual void AI();
    /** Apply one platform hit and report whether it was accepted. */
    virtual Sint32 Hit(Sint32 damage, const CVector &knock, Sint32 whatHit);
    /** Advance this platform's translation and rotation. */
    void DoPhysics();
    /** Update this platform's movement target. */
    void MoveTo(CVector &pos);
    /** No-op pattern hook used when script processing is disabled. */
    void ProcessPattern();
    /** Execute one scripted platform command. */
    virtual Sint32 ExecuteCommand(Uint16 command);
    /** Store one script-visible platform variable. */
    virtual void SetVariable(Uint16 variable);
    /** Read one script-visible platform variable. */
    virtual Sint16 GetVariable(Uint16 variable);
};

#endif // THPS2_CPLATFORM_H
