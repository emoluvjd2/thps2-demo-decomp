// Per-skater blood-particle manager, defined in BLOOD.cpp.
#ifndef BLOOD_INC_H
#define BLOOD_INC_H

#include "TYPES.h"
#include "globals.h"
#include "CBIT.h"

struct CBruce;

/** Blood particle stack and lifetime state. */
struct Blood : CClass
{
    /** Particles at a time, and the age that a new manager starts from. */
    enum { MAX_BLOOD_SPURTS = 20, MAX_AGE = 128 };

    /** Initialize an empty blood-particle manager. */
    Blood();
    /** Destroy the manager, deleting its live blood particles. */
    ~Blood();
    /** Delete all live blood particles and clear the count and age. */
    void Reset();
    /** Per-frame blood update for a skater; does nothing. */
    void Update(CBruce *pBruce);
    /** The live particles. There never are any. */
    CBit *mBloodStack[MAX_BLOOD_SPURTS];
    Sint32 mBloodCount;
    /** Nothing reads it. */
    Sint32 mAge;
};

#endif // BLOOD_INC_H
