// The skaters built by the player.
#ifndef SCUSTOMSKATER_INC_H
#define SCUSTOMSKATER_INC_H

#include "TYPES.h"
#include "CREATE_COLOR.h"
#include "SCHARACTERPROGRESS.h"

/** Places of a skater's colors. */
enum ESkaterColor { SKATERCOLOR_CAP, SKATERCOLOR_SHIRT, SKATERCOLOR_SLEEVES, SKATERCOLOR_PANTS };

/** Music a skater built by the player listens to. */
enum EMusic { MUSIC_PUNK, MUSIC_RAP, MUSIC_BRITNEY, MUSIC_TOP40, NUM_MUSIC };

/** Career and identity of one skater built by the player. */
struct SCustomSkater
{
    SCharacterProgress Progress;
    char Name[16];
    char Hometown[16];
    Uint8 Age;
    /** An EMusic. */
    Sint8 Music;
    /** Never used. */
    Uint8 unused;
    /** Whether the skater is new, so that a change of his style changes his skills. */
    Uint8 HasPoints;
    /** Weight in percent. */
    Uint8 Weight;
    /** An ESkatingStyle, which sets the first skills. */
    Sint8 Style;
    /** 0 for the regular stance, 1 for goofy. */
    Sint8 Stance;
};

/** Looks of one skater built by the player. */
struct SCustomLook
{
    enum { GroupCount = 4, PaletteCount = 9, ColorCount = 4, PartCount = 7 };

    Sint32 Group[GroupCount];
    HSV_VALUE HSV[PaletteCount];
    /** Never used. */
    Sint32 unused[2];
    /** Colors of the cap, the shirt, the sleeves and the pants. */
    Sint32 Color[ColorCount];
    /** Texture chosen for each part of the body. */
    Sint32 Part[PartCount];
};

#endif // SCUSTOMSKATER_INC_H
