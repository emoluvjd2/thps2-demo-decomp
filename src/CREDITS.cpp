// CREDITS.cpp -- Credits sequence data: file names, skater lighting and projection settings.
// Object: CREDITS.CPP, text 0x80089824-0x80089824

#include "SLIGHT.h"

/** Credits scroll counters, both starting at 1. */
int SCROLL_COUNT[2] = {1, 1};

/** Filename of the credits music stream. */
static char CreditsMusicFilename[] = "music.txt";

/** Filename of the credits text stream. */
static char CreditsTextFilename[] = "credits.txt";

/** Filename of the credits font. */
static char CreditsFontFilename[] = "credits.fnt";

/**
 * Movie requests in credits order. GameFMV_SetStartTrack decodes a negative
 * request by complementing it. The name is inferred from the THPS1 credits
 * loop, which reads this same sequence. Only the data survives in the demo.
 */
static int CreditsMovieOrder[] = {
    ~5, ~23, ~22, ~3, ~6, ~4, ~9, ~2, ~7, ~8
};

/** Lighting for the skater shown during the credits. */
SLight Skater_CreditLight = {
    {
        {0, 4096, 0},
        {0, -4096, 0},
        {4096, 0, 0},
    },
    0,
    {
        {1020, 704, 3520},
        {644, 704, 3520},
        {416, 704, 3520},
    },
    0,
    {1024, 1024, 1024},
};

/** Projection factor for the credits skater. */
static int Z_OVER_S = 945;

/** Vertical projection factor for the credits skater. */
static int Z_OVER_SY = 945;

/** Horizontal center of the projected credit skater. */
static int SKATER_MID_POS = 0;

/** Vertical position of the credits skater, computed at startup from Z_OVER_SY. */
static int SKATER_Y_POS = Z_OVER_SY * 330;
