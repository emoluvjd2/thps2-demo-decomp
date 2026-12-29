// Per-skater dust-cloud manager, defined in DUST.cpp.
#ifndef DUST_INC_H
#define DUST_INC_H

#include "TYPES.h"
#include "globals.h"
#include "CBIT.h"
#include "CFT4BIT.h"
#include "CFLATBIT.h"

struct CBruce;

/** What raises the dust. */
enum DustMode { DUST_LAND, DUST_BAIL, DUST_BRAKE };

/** The dust clouds in the air and those still to come. */
struct Dust : CClass {
    enum { MAX_DUST_CLOUDS = 12 };

    CFlatBit *mDustStack[MAX_DUST_CLOUDS];
    Sint32 mDustCount;
    Sint32 mDustType;
    Sint32 mCloudsLeftToGenerate;

    /** Initialize an empty dust-particle manager. */
    Dust();
    /** Destroy the manager, deleting its live dust particles. */
    ~Dust();
    /** Start the dust of a landing, a bail or a brake on a kind of terrain. */
    void Reset(Sint32 terrainType, Sint32 dustType);
    /** Advance live particles and emit the next terrain-dependent cloud. */
    void Update(CBruce *pBruce);
    /** Insert a particle, replacing the dimmest live particle when full. */
    void insert_dust(CFlatBit *pDust);
    /** Select particle parameters for a terrain in the current dust mode. */
    void get_terrain_parameters(Sint32 terrainType, Sint16 *pScale,
        Uint8 *pTint, Sint16 *pTransDecay, Sint16 *pScaleDecay,
        Sint32 *pNumClouds, int *pRandomOffset);
    /** Select particle parameters for ordinary landing dust. */
    void get_land_terrain_parameters(Sint32 terrainType, Sint16 *pScale,
        Uint8 *pTint, Sint16 *pTransDecay, Sint16 *pScaleDecay,
        Sint32 *pNumClouds, int *pRandomOffset);
    /** Select particle parameters for bail dust. */
    void get_bail_terrain_parameters(Sint32 terrainType, Sint16 *pScale,
        Uint8 *pTint, Sint16 *pTransDecay, Sint16 *pScaleDecay,
        Sint32 *pNumClouds, int *pRandomOffset);
    /** Select particle parameters for braking dust. */
    void get_brake_terrain_parameters(Sint32 terrainType, Sint16 *pScale,
        Uint8 *pTint, Sint16 *pTransDecay, Sint16 *pScaleDecay,
        Sint32 *pNumClouds, int *pRandomOffset);
    /** Apply independent random horizontal offsets to a particle position. */
    void apply_random_offset(CVector &pos, Sint32 randomRange, Sint32 shiftAmount);
};

#endif // DUST_INC_H
