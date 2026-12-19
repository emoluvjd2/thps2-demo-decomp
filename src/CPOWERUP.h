#ifndef THPS2_CPOWERUP_H
#define THPS2_CPOWERUP_H

#include "CBODY.h"

struct CBruce;
struct CGlow;

/** Collectable pickup: a hovering or falling body with an optional glow. */
struct CPowerUp : CBody {
    CGlow *mpGlow;
    unsigned short mGlowRadiusOrg;
    unsigned short mGlowRadiusAmp;
    unsigned char mHasNode;
    unsigned char mIs3d;
    unsigned char mDropping;
    unsigned char mDropForever;
    unsigned char mHoverHeight;
    unsigned short mNodeIndex;
    int mGroundY;
    CVector mOrgPos;
    unsigned short mT;
    unsigned short mMaxWobbleAmplitude;
    unsigned short mWobbleAmplitude;
    unsigned short mWobbleSpeed;
    unsigned short mLifetime;
    unsigned int mTimer;

    /** Initialize a pickup of the given type and add it to PowerUpList. */
    CPowerUp(unsigned short PowerupType, const CVector &Pos, const CVector &Vel,
             unsigned int Flags, int Lifetime);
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
    void SetGravity(int g, int fric);
    /** Associate this pickup with a trigger node. */
    void SetNode(int NodeIndex);
    /** Apply this pickup's effects to a skater. */
    void TakeEffect(CBruce *pMech);
};

#endif // THPS2_CPOWERUP_H
