// Skater animation numbers.
#ifndef SKATERANIMS_INC_H
#define SKATERANIMS_INC_H

/**
 * Animations of the skaters. The physics code starts some of them, and the trick, grind and bail
 * scripts play the others. A few are only loaded with the rest, by DefaultAnimations.
 * The first game is Tony Hawk's Pro Skater.
 *
 * BS and FS stand for backside and frontside, as in the names of the tricks: he comes to the rail
 * with his back or with his face to it.
 */
enum {
    SKATER_ANIM_IDLE = 0,                       // Rolls along standing upright.
    SKATER_ANIM_KICK_OFF = 1,                   // Starts to push; SKATER_ANIM_KICK_TO_IDLE follows.
    SKATER_ANIM_KICK_LOOP = 2,                  // Pushes again. The physics code would treat it as a push, but never starts it.
    SKATER_ANIM_KICK_TO_IDLE = 3,               // Pushes with one foot, then stands upright again.
    SKATER_ANIM_OLLIE = 4,                      // Takes off for a jump with the tail.
    SKATER_ANIM_LAND = 5,                       // Lands standing upright.
    SKATER_ANIM_TURN_LEFT = 6,                  // Leans into a left turn, upright. A mirrored skater swaps left and right, here and below.
    SKATER_ANIM_TURN_RIGHT = 7,                 // Leans into a right turn, upright.
    SKATER_ANIM_CROUCH = 8,                     // Crouches, ready to jump.
    SKATER_ANIM_CROUCH_TURN_LEFT = 9,           // Leans into a left turn, crouched.
    SKATER_ANIM_CROUCH_TURN_RIGHT = 10,         // Leans into a right turn, crouched.
    SKATER_ANIM_UNUSED_FLAIL = 11,              // Throws up his arms and catches his balance. Never started; it ends like the next one, so the name is a best guess.
    SKATER_ANIM_FLAIL_HIT_BACK = 12,            // Turns away after riding straight into a wall.
    SKATER_ANIM_NOLLIE = 13,                    // Takes off for a jump with the nose.
    SKATER_ANIM_IN_AIR_IDLE = 14,               // In the air after a jump, and after rolling off the ground or a wall.
    SKATER_ANIM_IN_AIR_LOOK_BACK = 16,          // Looks back over the tail in the air, at the end of a fakie nosegrind or 5-0.
    SKATER_ANIM_BOARDSLIDE_START_OLD = 17,      // Gets onto the rail for a boardslide in the first game; nothing plays it here.
    SKATER_ANIM_LAND_TO_CROUCHED = 25,          // Lands and crouches.
    SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE = 26,   // Rolls off the ground while crouched.
    SKATER_ANIM_IDLE_TO_IN_AIR_IDLE = 27,       // Rolls off the ground while standing upright.
    SKATER_ANIM_UNUSED_NOSE_HOLD_FOOT_OFF = 33, // Holds the nose in the air and stretches his back foot down off the board. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_HANDPLANT = 34,                 // Handplant.
    SKATER_ANIM_WALLRIDE_LEFT = 35,             // Rides along a wall on his left.
    SKATER_ANIM_WALLRIDE_RIGHT = 36,            // Rides along a wall on his right.
    SKATER_ANIM_FS_BOARDSLIDE_TURN_OLD = 37,    // Turns his back to the way he moves, in the first game's FS Boardslide; nothing plays it here.
    SKATER_ANIM_FS_BOARDSLIDE_OLD = 38,         // FS Boardslide of the first game, repeating; nothing plays it here.
    SKATER_ANIM_BS_BOARDSLIDE_OLD = 39,         // BS Boardslide of the first game, repeating; nothing plays it here.
    ANIM_MANUAL = 40,                           // Balances on the back wheels.
    ANIM_NOSEBALANCE = 41,                      // Balances on the front wheels.
    SKATER_ANIM_50_50 = 42,                     // 50-50 grind: both trucks on the rail, repeating.
    SKATER_ANIM_RAIL_BAIL = 44,                 // Bail from a rail: comes down with the rail between his legs and drops off to the side.
    SKATER_ANIM_FASTPLANT = 45,                 // Fastplant of the first game: pushes off the ground with his back foot while holding the board; nothing plays it here.
    SKATER_ANIM_FALLBACK = 46,                  // The bail in which the head hits the ground.
    SKATER_ANIM_UNUSED_STEP_ON_BOARD = 47,      // Steps onto the board and crouches. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_BLUNT = 48,                     // Blunt, a lip trick that was cut; nothing plays it here.
    SKATER_ANIM_BRAKE_OLD = 49,                 // Brakes while standing, at low speed.
    SKATER_ANIM_FACESMASH = 54,                 // Bail: slides along the ground.
    SKATER_ANIM_GETUP = 55,                     // Bail: rolls over and ends on his feet.
    SKATER_ANIM_FALL_HEADFIRST = 56,            // Bail: falls head first, rolls over his back and ends on his hands and knees.
    SKATER_ANIM_BS_CROOKED = 57,                // BS Crooked: gets onto the rail and grinds on the front truck, the board turned to one side; also the FS Overcrook.
    SKATER_ANIM_BS_SMITH = 58,                  // BS Smith: gets onto the rail and grinds on the back truck, the nose hanging beside it; also the FS Feeble.
    SKATER_ANIM_HARDFLIP = 63,                  // Hardflip. DoHandPlantPhysics treats it like a handplant: in the first game this number was one.
    SKATER_ANIM_5_0_START = 65,                 // Tips onto the back truck for a 5-0, before ANIM_MANUAL; played backward to end it.
    SKATER_ANIM_NOSEGRIND_START = 66,           // Tips onto the front truck for a nosegrind, before ANIM_NOSEBALANCE; played backward to end it.
    SKATER_ANIM_UNUSED_FALL_FORWARD = 67,       // Slips off the board and falls forward. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_50_50_START = 68,               // Gets onto the rail for a 50-50 grind and stands up, before SKATER_ANIM_50_50.
    SKATER_ANIM_LONG_FALL = 69,                 // Bail: tips head down while he is still in the air after the first fall, before SKATER_ANIM_FALL_HEADFIRST.
    SKATER_ANIM_UNUSED_CROUCH_LOOK_BACK = 70,   // Looks back over the tail, crouched. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_FS_CROOKED = 71,                // FS Crooked: like SKATER_ANIM_BS_CROOKED with the board turned to the other side; also the BS Overcrook.
    SKATER_ANIM_FS_SMITH = 72,                  // FS Smith: like SKATER_ANIM_BS_SMITH with the nose on the other side; also the BS Feeble.
    SKATER_ANIM_BS_NOSESLIDE = 99,              // BS Noseslide: slides with the nose of the board on the rail or ledge.
    SKATER_ANIM_BS_TAILSLIDE = 100,             // BS Tailslide: slides with the tail of the board on the rail or ledge.
    SKATER_ANIM_FS_BLUNTSLIDE = 101,            // FS Bluntslide: slides on the tail, the board standing up against the rail.
    SKATER_ANIM_BS_BLUNTSLIDE = 102,            // BS Bluntslide: the other side of SKATER_ANIM_FS_BLUNTSLIDE.
    SKATER_ANIM_BS_NOSEBLUNTSLIDE = 103,        // BS Nosebluntslide: slides on the nose, the board standing up against the rail.
    SKATER_ANIM_FS_NOSEBLUNTSLIDE = 104,        // FS Nosebluntslide: the other side of SKATER_ANIM_BS_NOSEBLUNTSLIDE.
    SKATER_ANIM_ROCK_N_ROLL = 123,              // Rock n Roll, a lip trick: the front of the board goes over the edge and back; no trick plays it here.
    SKATER_ANIM_BS_AXLE_STALL = 124,            // BS Axle Stall, a lip trick: both trucks on the edge; no trick plays it here.
    SKATER_ANIM_EGGPLANT = 125,                 // Eggplant, a lip trick: a one-handed handplant on the edge; no trick plays it here.
    SKATER_ANIM_GYMNAST_PLANT = 126,            // Gymnast Plant, a lip trick: a one-handed handplant with the legs apart; no trick plays it here.
    SKATER_ANIM_BS_BOARDSLIDE = 128,            // BS Boardslide: slides with the board across the rail, facing the way he moves; also the FS Lipslide.
    SKATER_ANIM_FS_BOARDSLIDE = 129,            // FS Boardslide: slides with the board across the rail, his back to the way he moves; also the BS Lipslide.
    SKATER_ANIM_CESS_SLIDE = 130,               // Sliding half turn on the ground.
    SKATER_ANIM_BRAKE_SLIDE = 131,              // Brakes by sliding.
    SKATER_ANIM_FS_NOSESLIDE = 132,             // FS Noseslide: the other side of SKATER_ANIM_BS_NOSESLIDE.
    SKATER_ANIM_FS_TAILSLIDE = 133,             // FS Tailslide: the other side of SKATER_ANIM_BS_TAILSLIDE.
    SKATER_ANIM_UNUSED_LAND_ON_FEET = 135,      // Loses the board in the air, lands on his feet and steps back on. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_ROLL_AND_GETUP = 136,           // Rolls over on the ground, then gets up onto the board; nothing plays it.
    SKATER_ANIM_MANUAL_BAIL = 137,              // Bail from a manual, also from some failed tricks in the air: the board shoots out in front and he falls on his back.
    SKATER_ANIM_BONELESS = 145                  // Boneless: plants a foot on the ground and jumps off it.
};

/** Frame of SKATER_ANIM_FACESMASH from which the board is back under the skater. */
enum { BailSlideBoardFrame = 112 };

/** Frame of SKATER_ANIM_CESS_SLIDE from which the half turn counts and his mirror flag changes. */
enum { CessTurnFrame = 16 };

/** The crouch holds by playing back and forth between these two frames. */
enum { CrouchLoopStart = 19, CrouchLoopEnd = 26 };

#endif // SKATERANIMS_INC_H
