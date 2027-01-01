#ifndef MOVIETRACKS_INC_H
#define MOVIETRACKS_INC_H

#include "TYPES.h"

/**
 * Numbers of movies in the table of GAMEFMV.cpp, counted from one.  The
 * negative number plays that movie; any other asks for the next one in turn.
 * The name MOVIE_BMXDEMO is a best guess; the movie stands for the Mat Hoffman demo.
 */
static const Sint32 MOVIE_ACTIVISIONLOGO = 1;
static const Sint32 MOVIE_LOGO = 2;
static const Sint32 MOVIE_INTRO = 3;
static const Sint32 MOVIE_BMXDEMO = 4;
static const Sint32 MOVIE_BAILS = 17;

#endif // MOVIETRACKS_INC_H
