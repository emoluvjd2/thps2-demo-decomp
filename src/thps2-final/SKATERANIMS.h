// Skater animation numbers.
#ifndef SKATERANIMS_INC_H
#define SKATERANIMS_INC_H

/**
 * Skater animations that the physics code selects by number, named after
 * how it uses them. Trick scripts play the others.
 */
enum {
    /** Rolling upright, and pushing off. */
    SKATER_ANIM_IDLE = 0,
    SKATER_ANIM_KICK_OFF = 1,
    SKATER_ANIM_KICK_TO_IDLE = 3,
    /** Take-off and landing. */
    SKATER_ANIM_OLLIE = 4,
    SKATER_ANIM_LAND = 5,
    /** Leaning into a turn, to the left when mAnimLeanAngle is negative; a mirrored skater swaps them. */
    SKATER_ANIM_TURN_LEFT = 6,
    SKATER_ANIM_TURN_RIGHT = 7,
    SKATER_ANIM_CROUCH = 8,
    SKATER_ANIM_CROUCH_TURN_LEFT = 9,
    SKATER_ANIM_CROUCH_TURN_RIGHT = 10,
    /** Turning away after riding straight into a wall. */
    SKATER_ANIM_FLAIL_HIT_BACK = 12,
    SKATER_ANIM_GET_OFF_BOARD = 93,
    SKATER_ANIM_GET_ON_BOARD = 94,
    SKATER_ANIM_OFF_BOARD = 95,
    SKATER_ANIM_NOLLIE = 175,
    /** In the air after a jump, and after rolling off the ground or a wall. */
    SKATER_ANIM_IN_AIR_IDLE = 14,
    SKATER_ANIM_LAND_TO_CROUCHED = 25,
    SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE = 26,
    SKATER_ANIM_IDLE_TO_IN_AIR_IDLE = 27,
    SKATER_ANIM_HANDPLANT = 34,
    /** Wall rides, by the wall's side before mirroring. */
    SKATER_ANIM_WALLRIDE_LEFT = 35,
    SKATER_ANIM_WALLRIDE_RIGHT = 36,
    /** Balancing on the back wheels, and on the front wheels. */
    ANIM_MANUAL = 40,
    ANIM_NOSEBALANCE = 41,
    /** The bail in which the head hits the ground. */
    SKATER_ANIM_FALLBACK = 46,
    /** Braking: standing at low speed, otherwise sliding. */
    SKATER_ANIM_BRAKE_OLD = 49,
    SKATER_ANIM_BRAKE_SLIDE = 131,
    /** Bails from before they had scripts: sliding, and a roll that ends on the feet. */
    SKATER_ANIM_FACESMASH = 54,
    SKATER_ANIM_GETUP = 55,
    /** Sliding half turn on the ground. */
    SKATER_ANIM_CESS_SLIDE = 130,
    SKATER_ANIM_BONELESS = 145,
    /** Shifting to and from a nollie stance. */
    SKATER_ANIM_NOLLIE_STANCE = 162,
    SKATER_ANIM_CROUCHED_NOLLIE_STANCE = 163,
    SKATER_ANIM_NO_COMPLY = 216,
    /** Pushes like SKATER_ANIM_KICK_TO_IDLE; the physics code never starts it. */
    SKATER_ANIM_KICK_LOOP = 2
};

/** The crouch holds by playing back and forth between these two frames. */
enum { CrouchLoopStart = 19, CrouchLoopEnd = 26 };

#endif // SKATERANIMS_INC_H
