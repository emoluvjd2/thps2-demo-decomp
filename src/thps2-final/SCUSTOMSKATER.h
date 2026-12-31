// The skaters built by the player.
#ifndef SCUSTOMSKATER_INC_H
#define SCUSTOMSKATER_INC_H

#include "TYPES.h"

/** Places of a skater's colors. */
enum ESkaterColor { SKATERCOLOR_CAP, SKATERCOLOR_SHIRT, SKATERCOLOR_SLEEVES, SKATERCOLOR_PANTS };

/** Appearance, identity and skills of one skater built by the player. */
struct SCustomInfo
{
    enum { ColorCount = 4, PartCount = 7 };

    char Name[16];
    char Hometown[16];
    Uint8 Age;
    /** Skill points not yet given out. */
    Sint8 PointsLeft;
    Uint8 HasPoints;
    /** Weight in percent. */
    Uint8 Weight;
    /** An ESkatingStyle, which sets the first skills. */
    Sint8 Style;
    /** 0 for the regular stance, 1 for goofy. */
    Sint8 Stance;
    /** Set once the skater has been built: he can be chosen, and his trick settings are kept. */
    Uint8 IsBuilt;
    Uint8 Colors[ColorCount];
    /** Points added to each skill. */
    Sint32 AddedSkill[10];
    /** Ordinary, kid or big-headed build. */
    Sint32 Build;
    /** Number of the team member that the skater was made from. Nothing reads it. */
    Sint32 SkateTeamNumber;
    /** Never used. */
    Sint32 unused[2];
    /** Texture chosen for each part of the body. */
    Sint32 Parts[PartCount];
};

#endif // SCUSTOMSKATER_INC_H
