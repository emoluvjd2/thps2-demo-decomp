#ifndef THPS2_CPOWERUP_H
#define THPS2_CPOWERUP_H

#include "TYPES.h"
#include "CBODY.h"
#include "CGLOW.h"

struct CBruce;

/** Collectable pickup: a hovering or falling body with an optional glow. */
struct CPowerUp : CBody {
    CGlow *mpGlow;
    u16 mGlowRadiusOrg;
    u16 mGlowRadiusAmp;
    u8 mHasNode;
    u8 mIs3d;
    u8 mDropping;
    u8 mDropForever;
    u8 mHoverHeight;
    u16 mNodeIndex;
    s32 mGroundY;
    CVector mOrgPos;
    u16 mT;
    u16 mMaxWobbleAmplitude;
    u16 mWobbleAmplitude;
    u16 mWobbleSpeed;
    u16 mLifetime;
    u32 mTimer;

    /** Initialize a pickup of the given type and add it to PowerUpList. */
    CPowerUp(u16 PowerupType, const CVector &Pos, const CVector &Vel,
             u32 Flags, s32 Lifetime);
    /** Remove this pickup from PowerUpList and release its display resources. */
    virtual ~CPowerUp();
    /** Update visibility, physics and glow animation. */
    virtual void AI();
    /** Age the pickup and destroy it once its lifetime runs out. */
    void CheckAge();
    /** Request deferred creation of pickup particle effects. */
    void CreateBit();
    /** Release the shadow and glow owned by this pickup. */
    virtual void DeleteStuff();
    /** Mark this pickup dead and hide it. */
    virtual void Die();
    /** Advance falling or hover motion and refresh the shadow. */
    void DoPhysics();
    /** Mark this pickup unavailable and release its display resources. */
    void DontDisplay();
    /** Set vertical acceleration and damping. */
    void SetGravity(s32 g, s32 fric);
    /** Associate this pickup with a trigger node. */
    void SetNode(s32 NodeIndex);
    /** Apply this pickup's effects to a skater. */
    void TakeEffect(CBruce *pMech);
};

#endif // THPS2_CPOWERUP_H
