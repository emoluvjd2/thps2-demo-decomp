// Header for POWERUP.cpp
#ifndef POWERUP_INC_H
#define POWERUP_INC_H

#include "TYPES.h"

struct CPowerUp;
struct CBody;
struct CVector;

/** All the power-ups in the level. */
extern CBody *PowerUpList;

/** How a power-up starts: it falls to the ground, is thrown up, or falls for good. */
enum PowerUpCreationFlag { PFLAG_DROPONCREATION = 4, PFLAG_HOPUP = 8, PFLAG_DROPFOREVER = 0x10 };

/** Node of a power-up that no trigger node placed. */
enum { PowerUpNoNode = -1 };

/** Make a power-up of the level. */
CPowerUp *PowerUp_Create(Uint16 Type, const CVector &Pos, Uint32 Flags, Sint32 LifeTime, Sint32 Node);

#endif // POWERUP_INC_H
