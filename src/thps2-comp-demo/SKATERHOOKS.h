#ifndef SKATER_HOOKS_H
#define SKATER_HOOKS_H

#include "TYPES.h"

/** The parts of a skater that can bleed: his head, and his pelvis when a car hits him. */
const Sint32 SKATER_HEAD_BLOOD_HOOK = 0;
const Sint32 SKATER_PELVIS_BLOOD_HOOK = 1;

/** Most drops of blood for a head injury, and for any injury in a replay. */
const Sint32 DefaultBloodSplatLimit = 50;

#endif // SKATER_HOOKS_H
