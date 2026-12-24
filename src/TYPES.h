// TYPES.h — Sized integer types used throughout the game.
//
// Uint8/Uint16/Uint32 and Sint8/Sint16/Sint32 are the game's own names for its
// fixed-width integers, as MAIN.SYM records them.  u_long is the Psy-Q system
// type from <SYS/TYPES.H>; long and plain char keep their own spelling
// because they are distinct types in C++.
#ifndef SRC_TYPES_H
#define SRC_TYPES_H

#include <SYS/TYPES.H>

typedef unsigned char  Uint8;
typedef signed char    Sint8;
typedef unsigned short Uint16;
typedef signed short   Sint16;
typedef unsigned int   Uint32;
typedef signed int     Sint32;

// The game uses signed words for both fixed-point types and its integer flags.
typedef Sint32 Fixed32;
typedef Sint32 SFixed32;
typedef Sint32 BOOLEAN;

#endif // SRC_TYPES_H
