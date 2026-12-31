// The table of movies: what each one is called, when it can be watched and how
// it is stored on the disc.
#ifndef MOVIEDETAILS_INC_H
#define MOVIEDETAILS_INC_H

#include "TYPES.h"

/** What the player has to do before a movie can be watched. */
enum EMovieCondition {
    /** Always open. */
    MOVIE_OPEN = 0,
    /** Win three gold medals with the skater, or with one of the player's own for their movie. */
    MOVIE_SKATER = 1,
    /** Open the level; no movie asks for this. */
    MOVIE_LEVEL = 2,
    /** Never in the list. */
    MOVIE_HIDDEN = 3,
    /** As MOVIE_SKATER, but not in the list before the skater is available. */
    MOVIE_SECRET_SKATER = 4,
    /** Win three gold medals as McSqueeb; not in the list before his costume is unlocked. */
    MOVIE_MCSQUEEB = 5,
    /** Win three medals with any skater. */
    MOVIE_MEDALS = 6
};

/** One movie. Its number is negative and counts down from -1. */
struct SMovieDetails
{
    char *name;
    /** Title in the list of movies, or 0. */
    char *title;
    Uint16 condition;
    Uint16 width;
    Uint16 height;
    Uint16 endframe;
    Uint32 vlcbuffersize;
    Uint32 ringbuffersectors;
    bool is24bit;
    Sint32 startsector;
    Sint32 musicScale;
};

/** The movies, up to one without a name; defined by GAMEFMV.cpp. */
extern SMovieDetails *GameFMV_MovieDetails;

#endif // MOVIEDETAILS_INC_H
