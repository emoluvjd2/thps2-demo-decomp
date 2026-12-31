#ifndef FRONTTIMERS_INC_H
#define FRONTTIMERS_INC_H

#include "TYPES.h"

/** Meant for how long the title screen waits. It is set for each restart, but nothing reads it. */
extern Sint32 TitleTimeout;

/** What it starts with. */
enum { TITLETIMEOUT_REGULAR = 20 };

/** Frames that left or right has been held in a menu, for its auto-repeat. */
extern Sint32 LeftRightAutoRepeatTimer;

/** Frames before a held direction repeats, and between two of its steps, a power of two. */
enum { AUTOREPEATPAUSE = 15, AUTOREPEATRATE = 4 };

/** Vertical blanks that passed while a file was loading, and while none was. */
extern Sint32 LoadingTime;
extern Sint32 ProcessingTime;

#endif // FRONTTIMERS_INC_H
