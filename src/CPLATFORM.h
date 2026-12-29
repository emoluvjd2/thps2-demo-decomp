#include "TYPES.h"
#include "globals.h"
#include "CBADDY.h"

#ifndef THPS2_CPLATFORM_H
#define THPS2_CPLATFORM_H

struct CBruce;

/** Places in mBaddyAttributes that a platform uses. */
enum PlatformAttribute {
    PlatformSpeed = 0,
    /** Whether hits can destroy it. */
    PlatformBreakable = 1,
    PlatformMovement = 2
};

/** Bits of CBaddy::mSpecificFlags for a platform. */
enum PlatformStateFlag {
    PLATFORM_FLAG_HAS_TARGET_POSITION = 1 << 0,
    /** The script gave it a box. Nothing tests this. */
    PLATFORM_FLAG_BOUNDING_BOX_CHECK = 1 << 2,
    /** Can be knocked over. */
    PLATFORM_FLAG_IS_BOUNCY = 1 << 4,
    /** Was knocked over and has not come to rest. */
    PLATFORM_FLAG_IS_BOUNCING = 1 << 5
};

/** Values of CPlatform::mType. The names are a best guess from the sounds of the things. */
enum BounceKind {
    BounceWoodHorse = 1,
    BounceCone = 2,
    BounceTrashCan = 3,
    BounceChair = 4,
    BounceBox = 5
};

/**
 * A piece of scenery with a script: a platform that moves and turns, or a thing
 * that a skater can knock over. The methods are implemented in PLATFORM.cpp.
 */
struct CPlatform : CBaddy {
    /** Make a platform from its node of the level's script. */
    CPlatform(Sint16 *p_info, Sint32 node_index);
    /** Detach the platform and stop its looping sound. */
    virtual ~CPlatform();

    /** Frames left of a change of size on each axis, and what each frame adds. */
    Uint16 mScaleXTimer;
    Uint16 mScaleYTimer;
    Uint16 mScaleZTimer;
    Sint16 mScaleXAdjust;
    Sint16 mScaleYAdjust;
    Sint16 mScaleZAdjust;
    /** Nothing reads it: the skaters have no health to lose. */
    Sint16 mBruceHealthAdjust;
    Uint16 mNumBounces;
    /**
     * Kind of bounce, one of BounceKind, which sets the sounds of a thing and how it turns. Zero is
     * none, and PLATFORM stands here until the script sets a kind.
     */
    Uint16 mType;
    Uint16 mWidth;
    Uint16 mHeight;
    Uint16 mDepth;
    Uint16 mDeathTimer;
    CSVector mTargetAngles;
    /** Meant to be set while a skater stands on it. Nothing sets it, so the timer counts every frame. */
    Uint32 mTrodUpon;
    Uint32 mNotTrodUponTimer;
    Uint32 mLoopingSound;
    Sint32 mLoopingSoundUpdate;
    /** Half of the size on each axis. Nothing reads it. */
    CVector mBoundingBox;

    /** Set the speed of the moves that the script asks for. */
    void SetMoveSpeed(Uint16 speed) { mBaddyAttributes[PlatformSpeed] = speed; }
    /** Knock a thing over in the direction of the skater who hit it. */
    void Bounce(CBruce *pSkater, const CVector &Direction);
    /** Move a thing that was knocked over: tumble, fall and bounce. */
    void BouncyAI();
    /** Run one platform AI update. */
    virtual void AI();
    /** Take health from a platform that can break. Always returns 1. */
    virtual Sint32 Hit(Sint32 damage, const CVector &knock, Sint32 whathit);
    /** Move and turn the platform by its speeds. */
    void DoPhysics();
    /** Set the target the platform moves to. */
    void MoveTo(CVector &pos);
    /** Called for a platform whose script is switched off; does nothing. */
    void ProcessPattern();
    /** Execute one scripted platform command. */
    virtual Sint32 ExecuteCommand(Uint16 command);
    /** Store one script-visible platform variable. */
    virtual void SetVariable(Uint16 variable);
    /** Read one script-visible platform variable. */
    virtual Sint16 GetVariable(Uint16 variable);
};

#endif // THPS2_CPLATFORM_H
