#ifndef THPS2_CPOWERUP_H
#define THPS2_CPOWERUP_H

#include "TYPES.h"
#include "CBODY.h"
#include "CGLOW.h"

struct CBruce;

/** Collectable pickup: a hovering or falling body with an optional glow. */
struct CPowerUp : CBody {
    CGlow *mpGlow;
    Uint16 mGlowRadiusOrg;
    Uint16 mGlowRadiusAmp;
    Uint8 mHasNode;
    Uint8 mIs3d;
    Uint8 mDropping;
    Uint8 mDropForever;
    Uint8 mHoverHeight;
    Uint16 mNodeIndex;
    Sint32 mGroundY;
    CVector mOrgPos;
    Uint16 mT;
    Uint16 mMaxWobbleAmplitude;
    Uint16 mWobbleAmplitude;
    Uint16 mWobbleSpeed;
    Uint16 mLifetime;
    Uint32 mTimer;

    /** Initialize a pickup of the given type and add it to PowerUpList. */
    CPowerUp(Uint16 PowerupType, const CVector &Pos, const CVector &Vel,
             Uint32 Flags, Sint32 Lifetime);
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
    void SetGravity(Sint32 g, Sint32 fric);
    /** Associate this pickup with a trigger node. */
    void SetNode(Sint32 NodeIndex);
    /** Apply this pickup's effects to a skater. */
    void TakeEffect(CBruce *pMech);
};

#endif // THPS2_CPOWERUP_H
