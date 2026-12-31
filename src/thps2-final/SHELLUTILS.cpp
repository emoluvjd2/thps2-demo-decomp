// SHELLUTILS.cpp -- State of the ordering table that menus are drawn into.

#include "SHELLUTILS.h"
#include "DB.h"

/** Entry of the ordering table for the next primitive of a menu. */
Sint32 OT_entry = OTSIZE;

/** Nothing uses this one. */
static Sint32 OT_half = 0;
