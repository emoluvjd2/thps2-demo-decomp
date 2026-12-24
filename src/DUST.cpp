// DUST.cpp -- Per-skater dust clouds raised by landing, bailing and braking

#include "TYPES.h"
#include "BIT.h"
#include "DUST.h"
#include "M3DUTILS.h"
#include "PSXREGION.h"
#include "UTILS.h"
#include "CBRUCE.h"
#include <LIMITS.H>

/** Mode selected when a skater starts raising dust. */
enum DustMode { LandingDust, BailDust, BrakeDust };

/**
 * Initialize an empty dust-particle manager.
 */
Dust::Dust() {
    for (Sint32 i = 0; i < 12; ++i) {
        mDustStack[i] = 0;
    }
    mDustCount = 0;
    mCloudsLeftToGenerate = 0;
}


/**
 * Destroy the manager, deleting its live dust particles and clearing the
 * particle count.
 */
Dust::~Dust() {
    for (Sint32 i = 0; i < mDustCount; ++i) {
        delete mDustStack[i];
        mDustStack[i] = 0;
    }
    mDustCount = 0;
}


/**
 * Start a dust effect: select the dust mode and set the number of clouds to
 * generate from that mode's parameters for the terrain.
 *
 * @param terrainType  Terrain type under the skater.
 * @param dustType  Dust mode: 0 landing, 1 bail, 2 braking.
 */
void Dust::Reset(Sint32 terrainType, Sint32 dustType) {
    Sint16 scale;
    Uint8 tint = 64;
    Sint16 transDecay = 1;
    Sint16 scaleDecay = 8;
    Sint32 randomOffset = 16;
    mDustType = dustType;
    mCloudsLeftToGenerate = 0;
    scale = 0;
    get_terrain_parameters(
        terrainType, &scale, &tint, &transDecay, &scaleDecay,
        &mCloudsLeftToGenerate, &randomOffset);
}


/**
 * Advance the dust effect by one frame.  Every live particle grows while its
 * scale is below 512, fades, drifts with the skater's horizontal velocity
 * (half of it outside bail mode) and rises a random amount.  While clouds
 * remain, one new cloud is spawned with the terrain's parameters: on a random
 * part of the skater's model for a bail, which also doubles its size and
 * growth, otherwise scattered around the skater's position.  Once no clouds
 * remain and every particle has faded to black, the particles are deleted.
 *
 * @param pBruce  Skater raising the dust.
 */
void Dust::Update(CBruce *pBruce) {
    for (Sint32 i = 0; i < mDustCount; ++i) {
        if (mDustStack[i]->mScale < 512)
            mDustStack[i]->mScale += mDustStack[i]->mScaleDecay;
        mDustStack[i]->Fade(0);
        const Sint32 shift = mDustType != BailDust;
        mDustStack[i]->mPos.vx += pBruce->mVel.vx >> shift;
        mDustStack[i]->mPos.vz += pBruce->mVel.vz >> shift;
        mDustStack[i]->mPos.vy -= Rnd(3) << 12;
    }

    // Default parameters for a new cloud
    Sint16 scale = 0;
    Uint8 tint = 64;
    Sint16 transDecay = 1;
    Sint16 scaleDecay = 8;
    Sint32 randomOffset = 16;
    Sint32 dummy;
    CFlatBit *pDust;
    if (mCloudsLeftToGenerate <= 0) {
        // Wait for the last clouds to fade.
        Sint32 done = 1;
        for (Sint32 i = 0; i < mDustCount; ++i) {
            if (mDustStack[i]->mCodeBGR != 0) {
                done = 0;
            }
        }
        if (done) {
            for (Sint32 i = 0; i < mDustCount; ++i) {
                delete mDustStack[i];
                mDustStack[i] = 0;
            }
            mDustCount = 0;
        }
        return;
    }

    // Spawn new particle
    mCloudsLeftToGenerate--;
    get_terrain_parameters(
        pBruce->mTerrain, &scale, &tint, &transDecay,
        &scaleDecay, &dummy, &randomOffset);
    pDust = new CFlatBit();
    // Start at the skater's position
    pDust->mPos = pBruce->mPos;
    if (mDustType == BailDust) {
        CVector tempVector(0, 0, 0);
        apply_random_offset(tempVector, 32, 0);
        // Place the cloud on a random part of the skater's model
        Uint16 numParts = PSXRegion[pBruce->mRegion].NumParts;
        // The demo sets only X and Z. The hook transform also reads Y,
        // so the previous stack contents can move a bail cloud.
        SHook hook;
        hook.Offset.vx = tempVector.vx;
        hook.Offset.vz = tempVector.vz;
        hook.Part = Rnd(numParts);
        M3dUtils_GetDynamicHookPosition(
            (VECTOR *)&pDust->mPos, pBruce, &hook);

        // Bail clouds start and grow at twice the usual scale.
        scale *= 2;
        scaleDecay *= 2;
    } else {
        apply_random_offset(pDust->mPos, randomOffset, 12);
    }
    pDust->SetAnim("smoke");
    pDust->SetSemiTransparent();
    pDust->ChooseRandomFrame();
    pDust->mAnimSpeed = 85;
    pDust->mScale = scale;
    pDust->SetTint(tint, tint, tint);
    pDust->mTransDecay = transDecay;
    pDust->mScaleDecay = scaleDecay;
    insert_dust(pDust);
}


/** Read a colour byte from the particle command word. */
static inline Uint8 DustChannel(const Uint32 &color, Sint32 channel)
{
    return ((const Uint8 *)&color)[channel];
}

/**
 * Insert a particle, replacing the dimmest live particle when full.
 *
 * @param pDust  New dust particle to add.
 */
void Dust::insert_dust(CFlatBit *pDust) {
    if (mDustCount < 12) {
        mDustStack[mDustCount] = pDust;
        mDustCount++;
        return;
    }

    Sint32 unusedSlot = -1;
    Sint32 dimmestColor = USHRT_MAX;
    for (Sint32 i = 0; i < mDustCount; i++) {
        const Uint32 &color = mDustStack[i]->mCodeBGR;
        Sint32 newColor = DustChannel(color, 0) + DustChannel(color, 1) +
                       DustChannel(color, 2);
        if (newColor < dimmestColor) {
            dimmestColor = newColor;
            unusedSlot = i;
        }
    }

    delete mDustStack[unusedSlot];
    mDustStack[unusedSlot] = pDust;
}


/**
 * Look up the particle parameters for a terrain type in the current dust mode
 * (landing, bail or braking).  Nothing is written for any other mode.
 *
 * @param terrainType  Terrain type to look up.
 * @param pScale  Receives the starting particle scale.
 * @param pTint  Receives the grey tint level.
 * @param pTransDecay  Receives the per-frame tint fade.
 * @param pScaleDecay  Receives the per-frame scale growth.
 * @param pNumClouds  Receives the number of clouds to generate.
 * @param pRandomOffset  Receives the scatter range for new clouds.
 */
void Dust::get_terrain_parameters(
    Sint32 terrainType, Sint16 *pScale, Uint8 *pTint,
    Sint16 *pTransDecay, Sint16 *pScaleDecay, Sint32 *pNumClouds,
    int *pRandomOffset) {
    switch (mDustType) {
    case LandingDust:
        get_land_terrain_parameters(
            terrainType, pScale, pTint, pTransDecay, pScaleDecay,
            pNumClouds, pRandomOffset);
        break;
    case BailDust:
        get_bail_terrain_parameters(
            terrainType, pScale, pTint, pTransDecay, pScaleDecay,
            pNumClouds, pRandomOffset);
        break;
    case BrakeDust:
        get_brake_terrain_parameters(
            terrainType, pScale, pTint, pTransDecay, pScaleDecay,
            pNumClouds, pRandomOffset);
        break;
    }
}


/**
 * Select landing-dust particle parameters.  Terrain types 3 and 6 raise dust;
 * every other terrain gets zero for every parameter, so no clouds.
 *
 * @param terrainType  Terrain type to look up.
 * @param pScale  Receives the starting particle scale.
 * @param pTint  Receives the grey tint level.
 * @param pTransDecay  Receives the per-frame tint fade.
 * @param pScaleDecay  Receives the per-frame scale growth.
 * @param pNumClouds  Receives the number of clouds to generate.
 * @param pRandomOffset  Receives the scatter range for new clouds.
 */
void Dust::get_land_terrain_parameters(
    Sint32 terrainType, Sint16 *pScale, Uint8 *pTint,
    Sint16 *pTransDecay, Sint16 *pScaleDecay, Sint32 *pNumClouds,
    int *pRandomOffset)
{
    switch (terrainType) {
    case 6:
        *pScale = 1024;
        *pTint = 64;
        *pTransDecay = 8;
        *pScaleDecay = 64;
        *pNumClouds = 12;
        *pRandomOffset = 32;
        break;
    case 3:
        *pScale = 256;
        *pTint = 64;
        *pTransDecay = 1;
        *pScaleDecay = 8;
        *pNumClouds = 8;
        *pRandomOffset = 16;
        break;
    default:
        *pScale = 0;
        *pTint = 0;
        *pTransDecay = 0;
        *pScaleDecay = 0;
        *pNumClouds = 0;
        *pRandomOffset = 0;
        break;
    }
}


/**
 * Select bail-dust particle parameters.  Terrain types 2, 3, 5, 8 and 13 raise
 * dust; every other terrain gets zero for every parameter, so no clouds.
 *
 * @param terrainType  Terrain type to look up.
 * @param pScale  Receives the starting particle scale.
 * @param pTint  Receives the grey tint level.
 * @param pTransDecay  Receives the per-frame tint fade.
 * @param pScaleDecay  Receives the per-frame scale growth.
 * @param pNumClouds  Receives the number of clouds to generate.
 * @param pRandomOffset  Receives the scatter range for new clouds.
 */
void Dust::get_bail_terrain_parameters(
    Sint32 terrainType, Sint16 *pScale, Uint8 *pTint,
    Sint16 *pTransDecay, Sint16 *pScaleDecay, Sint32 *pNumClouds,
    int *pRandomOffset) {
    switch (terrainType) {
    case 3:
        *pScale = 128;
        *pTint = 64;
        *pTransDecay = 2;
        *pScaleDecay = 8;
        *pNumClouds = 10;
        *pRandomOffset = 4;
        break;
    case 2:
    case 5:
    case 8:
    case 13:
        *pScale = 64;
        *pTint = 64;
        *pTransDecay = 2;
        *pScaleDecay = 8;
        *pNumClouds = 10;
        *pRandomOffset = 0;
        break;
    default:
        *pScale = 0;
        *pTint = 0;
        *pTransDecay = 0;
        *pScaleDecay = 0;
        *pNumClouds = 0;
        *pRandomOffset = 0;
        break;
    }
}


/**
 * Select braking-dust particle parameters.  Terrain types 2, 3, 8 and 13 raise
 * dust; every other terrain gets zero for every parameter, so no clouds.
 *
 * @param terrainType  Terrain type to look up.
 * @param pScale  Receives the starting particle scale.
 * @param pTint  Receives the grey tint level.
 * @param pTransDecay  Receives the per-frame tint fade.
 * @param pScaleDecay  Receives the per-frame scale growth.
 * @param pNumClouds  Receives the number of clouds to generate.
 * @param pRandomOffset  Receives the scatter range for new clouds.
 */
void Dust::get_brake_terrain_parameters(
    Sint32 terrainType, Sint16 *pScale, Uint8 *pTint,
    Sint16 *pTransDecay, Sint16 *pScaleDecay, Sint32 *pNumClouds,
    int *pRandomOffset) {
    switch (terrainType) {
    case 2:
    case 8:
    case 13:
        *pScale = 64;
        *pTint = 64;
        *pTransDecay = 2;
        *pScaleDecay = 8;
        *pNumClouds = 6;
        *pRandomOffset = 6;
        break;
    case 3:
        *pScale = 64;
        *pTint = 64;
        *pTransDecay = 2;
        *pScaleDecay = 8;
        *pNumClouds = 10;
        *pRandomOffset = 12;
        break;
    default:
        *pScale = 0;
        *pTint = 0;
        *pTransDecay = 0;
        *pScaleDecay = 0;
        *pNumClouds = 0;
        *pRandomOffset = 0;
        break;
    }
}


/**
 * Add independent random offsets to a position's X and Z.  Each offset is
 * drawn from [-2 * randomRange, 2 * randomRange) and then shifted left by
 * shiftAmount.
 *
 * @param pos  Position to scatter in place.
 * @param randomRange  Scatter size; offsets span four times this value.
 * @param shiftAmount  Left shift applied to each offset (12 converts whole
 *                     units to fixed point).
 */
void Dust::apply_random_offset(
    CVector &pos, Sint32 randomRange, Sint32 shiftAmount) {
    const Sint32 span = 4 * randomRange;
    // Shift unsigned values to preserve the low word for negative offsets.
    Sint32 offset = -(span >> 1) + Rnd(span);
    pos.vx += offset << shiftAmount;
    offset = -(span >> 1) + Rnd(span);
    pos.vz += offset << shiftAmount;
}
