// TYPES.h — Sized integer types used throughout the game.
//
// Uint8/Uint16/Uint32 and Sint8/Sint16/Sint32 name the fixed-width integers
// the game's record layouts are written in.  u_char, u_short, u_int, u_long
// and ushort are the Psy-Q system types from <SYS/TYPES.H>.

#ifndef SRC_TYPES_H
#define SRC_TYPES_H

#include <SYS/TYPES.H>

typedef unsigned char  Uint8;
typedef signed char    Sint8;
typedef unsigned short Uint16;
typedef signed short   Sint16;
typedef unsigned int   Uint32;
typedef signed int     Sint32;

#endif // SRC_TYPES_H
