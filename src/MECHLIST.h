#ifndef MECHLIST_INC_H
#define MECHLIST_INC_H

#include "TYPES.h"

struct CBody;

/** First skater in the list of skaters, defined by MECH.cpp. */
extern CBody *MechList;
/** Number of skaters in MechList. */
extern Sint32 NumMechs;

#endif // MECHLIST_INC_H
