// Header for POWERUP.cpp
#ifndef POWERUP_INC_H
#define POWERUP_INC_H

struct CPowerUp;
struct CBody;
struct CVector;

/** Head of the intrusive list containing every active power-up body. */
extern CBody *PowerUpList; // 0x800D94DC

/** Flags accepted by the CPowerUp constructor. */
enum PowerUpCreationFlag {
    PowerUpDropToGround = 4,
    PowerUpUseDropVelocity = 8,
    PowerUpDropForever = 0x10
};

/** Allocate and construct one world power-up. */
CPowerUp *PowerUp_Create(
    unsigned short Type, const CVector &Pos, unsigned int Flags,
    int LifeTime, CVector &Vel);

#endif // POWERUP_INC_H
