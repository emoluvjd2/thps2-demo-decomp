// Header for POWERUP.cpp
#ifndef POWERUP_INC_H
#define POWERUP_INC_H

#include "TYPES.h"

struct CPowerUp;
struct CBody;
struct CVector;

/** Head of the intrusive list containing every active power-up body. */
extern CBody *PowerUpList;

/** Flags accepted by the CPowerUp constructor. */
enum PowerUpCreationFlag {
    PowerUpDropToGround = 4,
    PowerUpUseDropVelocity = 8,
    PowerUpDropForever = 0x10
};

/** Allocate and construct one world power-up. */
CPowerUp *PowerUp_Create(
    Uint16 Type, const CVector &Pos, Uint32 Flags,
    Sint32 LifeTime, CVector &Vel);

#endif // POWERUP_INC_H
