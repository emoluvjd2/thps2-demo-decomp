// DUST.cpp -- Per-skater dust clouds raised by landing, bailing and braking

#include "TYPES.h"
#include "BIT.h"
#include "DUST.h"
#include "M3DFACE.h"
#include "M3DUTILS.h"
#include "PSXREGION.h"
#include "UTILS.h"
#include "CBRUCE.h"
#include <LIMITS.H>

/** Scale up to which a cloud grows. */
enum { MAX_GROW_SIZE = 512 };

/** Speed of the smoke animation of a cloud, in 256ths of a picture per frame. */
enum { DustAnimSpeed = 85 };

/** A cloud before the terrain has its say: tint, its fading and growing, and its distance. */
enum {
    DefaultDustTint = 64,
    DefaultDustFade = 1,
    DefaultDustGrowth = 8,
    DefaultDustOffset = 16
};

/**
 * Initialize an empty dust-particle manager.
 */
Dust::Dust() {
    for (Sint32 i = 0; i < MAX_DUST_CLOUDS; ++i) {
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
 * @param dustType  What raises the dust, one of DustMode.
 */
void Dust::Reset(Sint32 terrainType, Sint32 dustType) {
    mDustType = dustType;
    mCloudsLeftToGenerate = 0;

    Sint16 scale = 0;
    Uint8 tint = DefaultDustTint;
    Sint16 transDecay = DefaultDustFade;
    Sint16 scaleDecay = DefaultDustGrowth;
    Sint32 randomOffset = DefaultDustOffset;
    get_terrain_parameters(
        terrainType, &scale, &tint, &transDecay, &scaleDecay,
        &mCloudsLeftToGenerate, &randomOffset);
}


/**
 * Advance the dust effect by one frame.  Every live particle grows while its
 * scale is below MAX_GROW_SIZE, fades, drifts with the skater's horizontal velocity
 * (half of it outside bail mode) and rises a random amount.  While clouds
 * remain, one new cloud is spawned with the terrain's parameters: on a random
 * part of the skater's model for a bail, which also doubles its size and
 * growth, otherwise scattered around the skater's position by the terrain's
 * range, which a bail does not use.  Once no clouds
 * remain and every particle has faded to black, the particles are deleted.
 *
 * @param pBruce  Skater raising the dust.
 */
void Dust::Update(CBruce *pBruce) {
    for (Sint32 i = 0; i < mDustCount; ++i) {
        if (mDustStack[i]->mScale < MAX_GROW_SIZE)
            mDustStack[i]->mScale += mDustStack[i]->mScaleDecay;
        mDustStack[i]->Fade(0);
        Sint32 shift = mDustType == DUST_BAIL ? 0 : 1;
        mDustStack[i]->mPos.vx += pBruce->mVel.vx >> shift;
        mDustStack[i]->mPos.vz += pBruce->mVel.vz >> shift;
        mDustStack[i]->mPos.vy -= Rnd(3) << FRACBITS;
    }

    // Default parameters for a new cloud
    Sint16 scale = 0;
    Uint8 tint = DefaultDustTint;
    Sint16 transDecay = DefaultDustFade;
    Sint16 scaleDecay = DefaultDustGrowth;
    Sint32 randomOffset = DefaultDustOffset;
    Sint32 dummy;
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
    CFlatBit *pDust = new CFlatBit();
    // Start at the skater's position
    pDust->mPos = pBruce->mPos;
    if (mDustType == DUST_BAIL) {
        CVector tempVector(0, 0, 0);
        apply_random_offset(tempVector, 32, 0);
        // Place the cloud on a random part of the skater's model
        Uint16 numParts = PSXRegion[pBruce->mRegion].NumParts;
        // The Y offset is used but never set, a mistake of the original: a
        // bail cloud starts at whatever height is left in memory.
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
    pDust->mAnimSpeed = DustAnimSpeed;
    pDust->mScale = scale;
    pDust->SetTint(tint, tint, tint);
    pDust->mTransDecay = transDecay;
    pDust->mScaleDecay = scaleDecay;
    insert_dust(pDust);
}


/**
 * Insert a particle, replacing the dimmest live particle when full.
 *
 * @param pDust  New dust particle to add.
 */
void Dust::insert_dust(CFlatBit *pDust) {
    if (mDustCount < MAX_DUST_CLOUDS) {
        mDustStack[mDustCount] = pDust;
        mDustCount++;
        return;
    }

    Sint32 unusedSlot = -1;
    Sint32 dimmestColor = USHRT_MAX;
    for (Sint32 i = 0; i < mDustCount; i++) {
        Uint8 r = mDustStack[i]->mCodeBGR;
        Uint8 g = mDustStack[i]->mCodeBGR >> 8;
        Uint8 b = mDustStack[i]->mCodeBGR >> 16;
        Sint32 newColor = r + g + b;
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
 * @param pTint  Receives the gray tint level.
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
    case DUST_LAND:
        get_land_terrain_parameters(
            terrainType, pScale, pTint, pTransDecay, pScaleDecay,
            pNumClouds, pRandomOffset);
        break;
    case DUST_BAIL:
        get_bail_terrain_parameters(
            terrainType, pScale, pTint, pTransDecay, pScaleDecay,
            pNumClouds, pRandomOffset);
        break;
    case DUST_BRAKE:
        get_brake_terrain_parameters(
            terrainType, pScale, pTint, pTransDecay, pScaleDecay,
            pNumClouds, pRandomOffset);
        break;
    }
}


/**
 * Select landing-dust particle parameters.  Dirt raises dust and water a spray;
 * every other terrain gets zero for every parameter, so no clouds.
 *
 * @param terrainType  Terrain type to look up.
 * @param pScale  Receives the starting particle scale.
 * @param pTint  Receives the gray tint level.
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
    case WaterTerrain:
        *pScale = 1024;
        *pTint = 64;
        *pTransDecay = 8;
        *pScaleDecay = 64;
        *pNumClouds = MAX_DUST_CLOUDS;
        *pRandomOffset = 32;
        break;
    case DirtTerrain:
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
 * Select bail-dust particle parameters.  Dirt, grass and terrain types 2, 8 and
 * 13 raise dust; every other terrain gets zero for every parameter, so no clouds.
 *
 * @param terrainType  Terrain type to look up.
 * @param pScale  Receives the starting particle scale.
 * @param pTint  Receives the gray tint level.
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
    case DirtTerrain:
        *pScale = 128;
        *pTint = 64;
        *pTransDecay = 2;
        *pScaleDecay = 8;
        *pNumClouds = 10;
        *pRandomOffset = 4;
        break;
    case 2:
    case GrassTerrain:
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
 * Select braking-dust particle parameters.  Dirt and terrain types 2, 8 and 13 raise
 * dust; every other terrain gets zero for every parameter, so no clouds.
 *
 * @param terrainType  Terrain type to look up.
 * @param pScale  Receives the starting particle scale.
 * @param pTint  Receives the gray tint level.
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
    case DirtTerrain:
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
 * Add random offsets, each its own, to a position's X and Z.  Each offset is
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
    Sint32 offset = -(span >> 1) + Rnd(span);
    pos.vx += offset << shiftAmount;
    offset = -(span >> 1) + Rnd(span);
    pos.vz += offset << shiftAmount;
}
