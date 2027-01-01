// The skaters built by the player.
#ifndef SCUSTOMSKATER_INC_H
#define SCUSTOMSKATER_INC_H

#include "TYPES.h"
#include "CREATE_COLOR.h"

/** Places of a skater's colors. */
enum ESkaterColor { SKATERCOLOR_CAP, SKATERCOLOR_SHIRT, SKATERCOLOR_SLEEVES, SKATERCOLOR_PANTS };

/** Music a skater built by the player listens to. */
enum EMusic { MUSIC_PUNK, MUSIC_RAP, MUSIC_BRITNEY, MUSIC_TOP40, NUM_MUSIC };

/** Appearance, identity and skills of one skater built by the player. */
struct SCustomInfo
{
    enum { GroupCount = 4, PaletteCount = 9, ColorCount = 4, PartCount = 7 };

    char Name[16];
    char Hometown[16];
    Uint8 Age;
    /** An EMusic. Nothing shows it. */
    Sint8 Music;
    /** Whether the skater is new, so that a change of his style changes his skills. */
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
    /** Which of its models each group of the body has. */
    Sint32 Group[GroupCount];
    /** Texture chosen for each part of the body. */
    Sint32 Parts[PartCount];
    /** Change of the colors of each texture. */
    HSV_VALUE HSV[PaletteCount];
};

#endif // SCUSTOMSKATER_INC_H
