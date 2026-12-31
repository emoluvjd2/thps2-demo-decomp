#ifndef STARTSCREEN_INC_H
#define STARTSCREEN_INC_H

#include "TYPES.h"

/** Screens of the menus that a level can return to. */
enum { START_LEVEL = 1, START_EQUIPMENT = 2, START_AFTER_DEMO = 4, START_GOALS = 6, START_CREDITS = 7 };

/**
 * Front-end screen selected when gameplay returns to the shell, defined by
 * FRONT.cpp.
 */
extern Sint32 StartScreen;

#endif // STARTSCREEN_INC_H
