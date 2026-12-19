// BLOOD.cpp -- Per-skater blood-particle manager
// Object: BLOOD.CPP, text 0x8006B56C-0x8006B680

#include "BIT.h"
#include "BLOOD.h"

// Functions

/**
 * Initialize an empty blood-particle manager.
 *
 * Address:   0x8006B56C
 * Blood::Blood(void)
 */
Blood::Blood() {
    int i = 0;
    CBit **ptr = mBloodStack;
    do {
        *ptr = 0;
        i++;
        ptr++;
    } while (i < Blood::Capacity);
    mBloodCount = 0;
    mAge = Blood::InitialAge;
}


/**
 * Destroy the manager, deleting its live blood particles.
 *
 * Address:   0x8006B5A4
 * Blood::~Blood()
 */
Blood::~Blood() {
    Reset();
}


/**
 * Delete every live blood particle, empty its slot, and clear the particle
 * count and age.
 *
 * Address:   0x8006B5F4
 * Blood::Reset(void)
 */
void Blood::Reset() {
    int i = 0;
    if (0 < mBloodCount) {
        CBit **p = mBloodStack;
        do {
            CBit *bit = *p;
            if (bit != 0) {
                delete bit;
            }
            *p++ = 0;
            i++;
        } while (i < mBloodCount);
    }
    mBloodCount = 0;
    mAge = 0;
}


/**
 * Per-frame blood update for a skater. It does nothing: the spark vectors and
 * hook it declares are never used, and it returns immediately.
 *
 * Address:   0x8006B680
 * Blood::Update(CBruce *)
 *
 * @param pBruce  Skater that owns this blood manager.
 */
void Blood::Update(CBruce *pBruce) {
    CSVector traj;
    CSVector cone;
    CVector SparkPos;
    CVector tempVector;
    SHook hook;
    return;
}
