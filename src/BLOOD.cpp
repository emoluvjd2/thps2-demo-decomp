// BLOOD.cpp -- Per-skater blood-particle manager

#include "TYPES.h"
#include "BLOOD.h"
#include "CBRUCE.h"
#include "MODELDATA.h"
#include "BIT.h"
#include "CFLATBIT.h"
#include "M3DUTILS.h"
#include "SKATERHOOKS.h"

/**
 * Initialize an empty blood-particle manager.
 */
Blood::Blood() {
    for (Sint32 i = 0; i < Capacity; ++i) {
        mBloodStack[i] = 0;
    }
    mBloodCount = 0;
    mAge = InitialAge;
}

/**
 * Destroy the manager, deleting its live blood particles.
 */
Blood::~Blood() {
    Reset();
}

/**
 * Delete every live blood particle, empty its slot, and clear the particle
 * count and age.
 */
void Blood::Reset() {
    for (Sint32 i = 0; i < mBloodCount; ++i) {
        delete mBloodStack[i];
        mBloodStack[i] = 0;
    }
    mBloodCount = 0;
    mAge = 0;
}

/**
 * Spray blood from the skater. The demo returns before doing any work.
 *
 * No known build runs the code after the return. Its locals, block structure
 * and animation name are the demo's own. The statements are inferred from
 * Dust::Update and CBruce::BloodSplat, which use the same kinds of locals.
 *
 * @param pBruce  Skater that owns this blood manager.
 */
void Blood::Update(CBruce *pBruce) {
    return;

    // Carry the live blood along with the skater.
    for (Sint32 i = 0; i < mBloodCount; ++i) {
        CBit *pBit = mBloodStack[i];
        pBit->mPos.vx += pBruce->mVel.vx;
        pBit->mPos.vz += pBruce->mVel.vz;
    }

    CSVector traj(-1024, 0, 0);
    CSVector cone(1200, 800, 0);
    CVector SparkPos(0, 0, 0);
    Bit_SetSparkTrajectory(traj);
    Bit_SetSparkTrajectoryCone(cone);

    if (mBloodCount < Capacity) {
        CVector tempVector(0, 0, 0);
        SHook hook;
        hook.Offset.vx = tempVector.vx;
        hook.Offset.vy = tempVector.vy;
        hook.Offset.vz = tempVector.vz;
        hook.Part = SkaterHeadHook;
        M3dUtils_GetDynamicHookPosition(
            (VECTOR *)&SparkPos, pBruce, &hook);

        CFlatBit *pBlood = new CFlatBit();
        pBlood->mPos = SparkPos;
        pBlood->SetAnim("font");
        mBloodStack[mBloodCount++] = pBlood;
    }
}
