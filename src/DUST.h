// Per-skater dust-cloud manager, defined in DUST.cpp.
#ifndef DUST_INC_H
#define DUST_INC_H

#include "TYPES.h"
#include "globals.h"
#include "CBIT.h"
#include "CFT4BIT.h"
#include "CFLATBIT.h"

struct CBruce;

/** Dust particle stack and terrain-generation state. */
struct Dust : CClass {
    struct CFlatBit *mDustStack[12];
    s32 mDustCount;
    s32 mDustType;
    s32 mCloudsLeftToGenerate;

    /** Initialize an empty dust-particle manager. */
    Dust();
    /** Destroy the manager, deleting its live dust particles. */
    ~Dust();
    /** Reset the pending cloud count and select a dust-generation mode. */
    void Reset(s32 terrainType, s32 dustType);
    /** Advance live particles and emit the next terrain-dependent cloud. */
    void Update(CBruce *bruce);
    /** Insert a particle, replacing the dimmest live particle when full. */
    void insert_dust(CFlatBit *dust);
    /**
     * Select particle parameters for a terrain in the current dust mode.
     * The demo's symbol name shows that numClouds and randomOffset were
     * declared with two different names for the same integer type.
     */
    void get_terrain_parameters(s32 terrainType, s16 *scale,
        u8 *tint, s16 *transDecay, s16 *scaleDecay,
        s32 *numClouds, int *randomOffset);
    /** Select particle parameters for ordinary landing dust. */
    void get_land_terrain_parameters(s32 terrainType, s16 *scale,
        u8 *tint, s16 *transDecay, s16 *scaleDecay,
        s32 *numClouds, int *randomOffset);
    /** Select particle parameters for bail dust. */
    void get_bail_terrain_parameters(s32 terrainType, s16 *scale,
        u8 *tint, s16 *transDecay, s16 *scaleDecay,
        s32 *numClouds, int *randomOffset);
    /** Select particle parameters for braking dust. */
    void get_brake_terrain_parameters(s32 terrainType, s16 *scale,
        u8 *tint, s16 *transDecay, s16 *scaleDecay,
        s32 *numClouds, int *randomOffset);
    /** Apply independent random horizontal offsets to a particle position. */
    void apply_random_offset(CVector &position, s32 range, s32 shift);
};

#endif // DUST_INC_H
