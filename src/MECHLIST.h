#ifndef MECHLIST_INC_H
#define MECHLIST_INC_H

#include "TYPES.h"

struct CBody;

/** Head of the active mechanical-object list, defined by MECH.cpp. */
extern CBody *MechList;
/** Number of objects currently linked through MechList. */
extern Sint32 NumMechs;

#endif // MECHLIST_INC_H
