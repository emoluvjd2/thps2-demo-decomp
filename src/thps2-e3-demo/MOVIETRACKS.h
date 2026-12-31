#ifndef MOVIETRACKS_INC_H
#define MOVIETRACKS_INC_H

#include "TYPES.h"

/**
 * Numbers of movies in the table of GAMEFMV.cpp, counted from one.  The
 * negative number plays that movie; any other asks for the next one in turn.
 */
static const Sint32 MOVIE_ACTIVISIONLOGO = 1;
static const Sint32 MOVIE_LOGO = 2;
static const Sint32 MOVIE_INTRO = 15;

/**
 * The movie of the falls and that of the first skater. These two are still
 * counted with the eight music videos that have left the table, so they play
 * other movies than they name: a mistake of the original.
 */
static const Sint32 MOVIE_BAILS = 11;
static const Sint32 MOVIE_FIRST_SKATER = 12;

#endif // MOVIETRACKS_INC_H
