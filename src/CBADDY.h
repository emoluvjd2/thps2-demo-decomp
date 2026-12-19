#include "globals.h"
#include "CITEM.h"
#include "CSUPER.h"

#ifndef THPS2_CBADDY_H
#define THPS2_CBADDY_H

struct CBruce;
struct SRainEntry;
struct CSmokeJet;

/**
 * Base class for scripted environmental actors; the methods are implemented
 * in BADDY.cpp.
 */
struct CBaddy : CSuper {
    Uint32 mMode;
    Uint8 mDoScript;
    Uint8 mReadHooks;
    Uint8 mApplyGravity;
    Uint8 mHit;
    Uint8 mInputSignal;
    Uint8 mDeathPulseSent;
    Uint8 mComplexSurfaceInterval;
    Uint8 mComplexSurfaceTimer;
    Uint16 mInputFlagsCopy;
    Uint16 mSubType;
    Uint16 mVerticalCompliance;
    Uint32 mSpecificFlags;
    Uint16 *mpScript;
    Uint16 *mpScriptLabel[8];
    Uint16 mBaddyAttributes[6];
    Uint16 *mpWeaponAttributes;
    Uint8 mWeapons;
    Uint8 mAttributesPerWeapon;
    Uint8 mCollisionOn;
    Sint16 mGroundToOrigin;
    Sint16 mOriginToEye;
    Sint16 mRegister[6];
    Uint16 mPattern;
    Uint16 mSubPattern;
    Uint16 mWaitTimer;
    Uint32 mDeadChecksum;
    struct CVector mTargetPos;
    Uint32 mLoopingSound;
    int mLoopingSoundUpdate;
    struct CBruce *mpCreatedByPlayer;

    /** Initialize the common scripted-baddy state. */
    CBaddy();
    /** Consume and resolve the next unsigned script value. */
    unsigned short GetScriptValue();
    /** Send this baddy's configured death pulse once. */
    void SendDeathPulse();
    /** Advance the script cursor to the matching endif token. */
    void SkipToEndif();
    /** Executes script commands from the supplied command stream. */
    void ParseScript(unsigned short *pScript);
    /** Enter the scripted baddy's dead state. */
    virtual void Die();
    /** Execute one scripted baddy command. */
    virtual int ExecuteCommand(unsigned short command);
    /** Store one script-visible baddy variable. */
    virtual void SetVariable(unsigned short variable);
    /** Read one script-visible baddy variable. */
    virtual short GetVariable(unsigned short variable);
    virtual ~CBaddy();
};

/** Script-only actor extension that owns weather and smoke effects. */
struct CScriptOnlyBaddy : CBaddy {
    Uint16 mWeatherData;
    struct SRainEntry *mpWeather;
    struct CSmokeJet *mpSmokeJet;
    Uint32 mLoopingSound;
    int mLoopingSoundUpdate;
    int mLoopingSoundVol;

    /** Initialize a script-only actor from one trigger record. */
    CScriptOnlyBaddy(short *pInfo, int nodeIndex);
    /** Advance script-only actor state and effects. */
    virtual void AI();
    /** Execute one script-only command. */
    virtual int ExecuteCommand(unsigned short command);
    /** Assign one script-only variable. */
    virtual void SetVariable(unsigned short variable);
    virtual ~CScriptOnlyBaddy();
};

#endif // THPS2_CBADDY_H
