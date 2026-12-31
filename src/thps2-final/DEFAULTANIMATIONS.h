// Shared default-animation table, defined by PHYSICS.cpp.
#ifndef DEFAULTANIMATIONS_INC_H
#define DEFAULTANIMATIONS_INC_H

#include "TYPES.h"

/** What ends a list of animations. */
enum { EndOfAnimations = -1 };

/**
 * The animations every skater needs, then room for the extra ones; each list is
 * ended by EndOfAnimations.
 */
extern Sint16 DefaultAnimations[364];

/** Animations that a skater keeps in the front end: two lists, each ended by EndOfAnimations. */
extern Sint16 FrontEndAnimations[6];

#endif // DEFAULTANIMATIONS_INC_H
