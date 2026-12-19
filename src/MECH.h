// Public interface for MECH.cpp.
#ifndef MECH_INC_H
#define MECH_INC_H

struct CBruce;

/** One entry in a skater's trick history: the trick's checksum and count. */
struct SHistory {
    int Checksum;
    unsigned char Count;
};

/** Five one-byte bonuses selected by the active skater board. */
struct BoardStats {
    char ollie;
    char speed;
    char air;
    char balance;
    char turning;
};

/** Active skater used by script and collision systems. */
extern CBruce *pCurrentPlayer; // 0x800D9B08

/** Play the context-sensitive grunt selected from a skater's current state. */
void SFX_Grunt(CBruce *pSkater);

#endif // MECH_INC_H
