#include "TYPES.h"
#include "globals.h"
#include "CITEM.h"
#include "CSUPER.h"
#include "CBRUCE.h"

#ifndef THPS2_CBADDY_H
#define THPS2_CBADDY_H

struct CGPolyLine;
struct CSmokeJet;

/**
 * Base class for scripted environmental actors; the methods are implemented
 * in BADDY.cpp.
 */
struct CBaddy : CSuper {
    u32 mMode;
    u8 mDoScript;
    u8 mReadHooks;
    u8 mApplyGravity;
    u8 mHit;
    u8 mInputSignal;
    u8 mDeathPulseSent;
    u8 mComplexSurfaceInterval;
    u8 mComplexSurfaceTimer;
    u16 mInputFlagsCopy;
    u16 mSubType;
    u16 mVerticalCompliance;
    u32 mSpecificFlags;
    u16 *mpScript;
    u16 *mpScriptLabel[8];
    u16 mBaddyAttributes[6];
    u16 *mpWeaponAttributes;
    u8 mWeapons;
    u8 mAttributesPerWeapon;
    u8 mCollisionOn;
    s16 mGroundToOrigin;
    s16 mOriginToEye;
    s16 mRegister[6];
    u16 mPattern;
    u16 mSubPattern;
    u16 mWaitTimer;
    u32 mDeadChecksum;
    struct CVector mTargetPos;
    u32 mLoopingSound;
    s32 mLoopingSoundUpdate;
    CBruce *mpCreatedByPlayer;

    /** Initialize the common scripted-baddy state. */
    CBaddy();
    /** Consume and resolve the next unsigned script value. */
    u16 GetScriptValue();
    /** Send this baddy's configured death pulse once. */
    void SendDeathPulse();
    /** Advance the script cursor to the matching endif token. */
    void SkipToEndif();
    /** Executes script commands from the supplied command stream. */
    void ParseScript(u16 *pScript);
    /** Enter the scripted baddy's dead state. */
    virtual void Die();
    /** Execute one scripted baddy command. */
    virtual s32 ExecuteCommand(u16 command);
    /** Store one script-visible baddy variable. */
    virtual void SetVariable(u16 variable);
    /** Read one script-visible baddy variable. */
    virtual s16 GetVariable(u16 variable);
    virtual ~CBaddy();
};

/** One rain streak: its velocity and the line drawn for it. */
struct SRainEntry {
    CVector vel;
    CGPolyLine *p_line;
};

/** Script-only actor extension that owns weather and smoke effects. */
struct CScriptOnlyBaddy : CBaddy {
    u16 mWeatherData;
    SRainEntry *mpWeather;
    struct CSmokeJet *mpSmokeJet;
    u32 mLoopingSound;
    s32 mLoopingSoundUpdate;
    s32 mLoopingSoundVol;

    /** Initialize a script-only actor from one trigger record. */
    CScriptOnlyBaddy(s16 *pInfo, s32 nodeIndex);
    /** Advance script-only actor state and effects. */
    virtual void AI();
    /** Execute one script-only command. */
    virtual s32 ExecuteCommand(u16 command);
    /** Assign one script-only variable. */
    virtual void SetVariable(u16 variable);
    virtual ~CScriptOnlyBaddy();
};

#endif // THPS2_CBADDY_H
