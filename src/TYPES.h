// TYPES.h — Sized integer types used throughout the game.
//
// u8/u16/u32 and s8/s16/s32 name the fixed-width integers the source is
// written in.  MAIN.SYM records the game's own names for the same types as
// Uint8/Uint16/Uint32 and Sint8/Sint16/Sint32.  u_long is the Psy-Q system
// type from <SYS/TYPES.H>; long and plain char keep their own spelling
// because they are distinct types in C++.

#ifndef SRC_TYPES_H
#define SRC_TYPES_H

#include <SYS/TYPES.H>

typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef signed short   s16;
typedef unsigned int   u32;
typedef signed int     s32;

// The game uses signed words for both fixed-point types and its integer flags.
typedef s32 Fixed32;
typedef s32 SFixed32;
typedef s32 BOOLEAN;

#endif // SRC_TYPES_H
