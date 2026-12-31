#ifndef EPHYSICSSTATE_INC_H
#define EPHYSICSSTATE_INC_H

/** Movement state of a skater's physics simulation. */
enum EPhysicsState {
    PHYSICS_ON_GROUND = 0,
    PHYSICS_IN_AIR = 1,
    PHYSICS_ON_INVISIBLE = 2,
    PHYSICS_IN_AIR_STICK_TO = 3,
    PHYSICS_ON_RAIL = 4,
    PHYSICS_IN_WALLRIDE = 5,
    PHYSICS_IN_FOOTPLANT = 6,
    PHYSICS_STOPPED = 7,
    PHYSICS_IN_HANDPLANT = 8,
    PHYSICS_MANUAL = 9
};

#endif // EPHYSICSSTATE_INC_H
