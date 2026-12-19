// Per-skater dust-cloud manager, defined in DUST.cpp.
#ifndef DUST_INC_H
#define DUST_INC_H

#include "globals.h"
#include "CBIT.h"
#include "CFT4BIT.h"
#include "CFLATBIT.h"

struct SAnimFrame;
struct CBruce;

/** Dust particle stack and terrain-generation state. */
struct Dust : CClass {
    struct CFlatBit *mDustStack[12];
    int mDustCount;
    int mDustType;
    int mCloudsLeftToGenerate;

    /** Initialize an empty dust-particle manager. */
    Dust();
    /** Destroy the manager, deleting its live dust particles. */
    ~Dust();
    /** Reset the pending cloud count and select a dust-generation mode. */
    void Reset(int terrainType, int dustType);
    /** Advance live particles and emit the next terrain-dependent cloud. */
    void Update(CBruce *bruce);
    /** Insert a particle, replacing the dimmest live particle when full. */
    void insert_dust(CFlatBit *dust);
    /** Select particle parameters for a terrain in the current dust mode. */
    void get_terrain_parameters(int terrainType, short *scale,
        unsigned char *tint, short *transDecay, short *scaleDecay,
        Sint32 *numClouds, int *randomOffset);
    /** Select particle parameters for ordinary landing dust. */
    void get_land_terrain_parameters(int terrainType, short *scale,
        unsigned char *tint, short *transDecay, short *scaleDecay,
        Sint32 *numClouds, int *randomOffset);
    /** Select particle parameters for bail dust. */
    void get_bail_terrain_parameters(int terrainType, short *scale,
        unsigned char *tint, short *transDecay, short *scaleDecay,
        Sint32 *numClouds, int *randomOffset);
    /** Select particle parameters for braking dust. */
    void get_brake_terrain_parameters(int terrainType, short *scale,
        unsigned char *tint, short *transDecay, short *scaleDecay,
        Sint32 *numClouds, int *randomOffset);
    /** Apply independent random horizontal offsets to a particle position. */
    void apply_random_offset(CVector &position, int range, int shift);
};

#endif // DUST_INC_H
