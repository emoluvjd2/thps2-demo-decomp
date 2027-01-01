// Skater animation numbers.
#ifndef SKATERANIMS_INC_H
#define SKATERANIMS_INC_H

/**
 * Skater animations, by their number in the game's animation file. The physics
 * code starts some of them; most are started by the trick scripts, which know
 * them by number, and are only listed here to be loaded or looked for. The
 * file has more, for tricks that the code never names.
 *
 * BS and FS stand for backside and frontside, as in the names of the tricks: he
 * comes to the rail with his back or with his face to it. The first game is Tony
 * Hawk's Pro Skater.
 */
enum {
    SKATER_ANIM_IDLE = 0,                     // Rolls along or stands, upright.
    SKATER_ANIM_KICK_OFF = 1,                 // Starts to push; SKATER_ANIM_KICK_TO_IDLE follows.
    SKATER_ANIM_KICK_LOOP = 2,                // Pushes again. The physics code would treat it as a push, but never starts it.
    SKATER_ANIM_KICK_TO_IDLE = 3,             // Pushes with one foot, then stands upright again.
    SKATER_ANIM_OLLIE = 4,                    // Ollie: jumps and takes the board up with him.
    SKATER_ANIM_LAND = 5,                     // Lands and stands upright.
    SKATER_ANIM_TURN_LEFT = 6,                // Leans into a left turn, upright. A mirrored skater swaps left and right, here and below.
    SKATER_ANIM_TURN_RIGHT = 7,               // Leans into a right turn, upright.
    SKATER_ANIM_CROUCH = 8,                   // Crouches, ready to jump.
    SKATER_ANIM_CROUCH_TURN_LEFT = 9,         // Leans into a left turn, crouched.
    SKATER_ANIM_CROUCH_TURN_RIGHT = 10,       // Leans into a right turn, crouched.
    SKATER_ANIM_UNUSED_FLAIL = 11,            // Throws up his arms and catches his balance. Never started; it ends like the next one, so the name is a best guess.
    SKATER_ANIM_FLAIL_HIT_BACK = 12,          // Fights for his balance as he turns away after riding straight into a wall.
    SKATER_ANIM_IN_AIR_IDLE = 14,             // In the air, when he does no trick.
    SKATER_ANIM_IN_AIR_LOOK_BACK = 16,        // In the air, looks back over the tail of the board. Nothing plays it.
    SKATER_ANIM_BOARDSLIDE_START_OLD = 17,    // Gets onto the rail for a boardslide in the first game. Nothing plays it here.
    SKATER_ANIM_LAND_TO_CROUCHED = 25,        // Lands and stays crouched.
    SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE = 26, // Leaves the ground without a jump, from a crouch.
    SKATER_ANIM_IDLE_TO_IN_AIR_IDLE = 27,     // Leaves the ground without a jump, from standing upright.
    SKATER_ANIM_HANDPLANT = 34,               // Handplant: stands on one hand at the top of a ramp.
    SKATER_ANIM_WALLRIDE_LEFT = 35,           // Rides along a wall on his left.
    SKATER_ANIM_WALLRIDE_RIGHT = 36,          // Rides along a wall on his right.
    SKATER_ANIM_FS_BOARDSLIDE_TURN_OLD = 37,  // Turns his back to the way he moves, for the FS Boardslide of the first game. Nothing plays it here.
    SKATER_ANIM_FS_BOARDSLIDE_OLD = 38,       // FS Boardslide of the first game. Nothing plays it here; SKATER_ANIM_FS_BOARDSLIDE is the new one.
    SKATER_ANIM_BS_BOARDSLIDE_OLD = 39,       // BS Boardslide of the first game. Nothing plays it here; SKATER_ANIM_BS_BOARDSLIDE is the new one.
    ANIM_MANUAL = 40,                         // Balances on the back wheels.
    ANIM_NOSEBALANCE = 41,                    // Balances on the front wheels.
    SKATER_ANIM_50_50 = 42,                   // 50-50: grinds with both trucks on the rail.
    SKATER_ANIM_RAIL_BAIL = 44,               // Bail from a rail: comes down with the rail between his legs and drops off to the side.
    SKATER_ANIM_FALLBACK = 46,                // Bail: falls and hits the ground with his head.
    SKATER_ANIM_UNUSED_STEP_ON_BOARD = 47,    // Steps onto the board and crouches. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_BLUNT = 48,                   // Blunt, a lip trick that the game no longer has. Nothing plays it.
    SKATER_ANIM_BRAKE_OLD = 49,               // Brakes at low speed, standing.
    SKATER_ANIM_FACESMASH = 54,               // Bail: falls and slides along the ground.
    SKATER_ANIM_GETUP = 55,                   // Rolls over after a slow fall. The getting up itself is SKATER_ANIM_GETUP_FROM_ROLL.
    SKATER_ANIM_FALL_HEADFIRST = 56,          // Bail: falls head first, rolls over his back and ends on his hands and knees.
    SKATER_ANIM_BS_CROOKED = 57,              // BS Crooked: gets onto the rail and grinds on the front truck, the board turned to one side. Also the FS Overcrook.
    SKATER_ANIM_BS_SMITH = 58,                // BS Smith: gets onto the rail and grinds on the back truck, the nose hanging beside it. Also the FS Feeble.
    SKATER_ANIM_5_0_START = 65,               // Tips back onto the back truck for a 5-0; ANIM_MANUAL follows. Played backward, it ends the grind.
    SKATER_ANIM_NOSEGRIND_START = 66,         // Tips forward onto the front truck for a nosegrind; ANIM_NOSEBALANCE follows. Played backward, it ends the grind.
    SKATER_ANIM_UNUSED_FALL_FORWARD = 67,     // Slips off the board and falls forward. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_50_50_START = 68,             // Gets onto the rail for a 50-50; SKATER_ANIM_50_50 follows.
    SKATER_ANIM_LONG_FALL = 69,               // Bail that goes on through the air: tips head down until he lands; SKATER_ANIM_FALL_HEADFIRST follows.
    SKATER_ANIM_UNUSED_CROUCH_LOOK_BACK = 70, // Looks back over the tail, crouched. Nothing plays it, and what it was for is not known.
    SKATER_ANIM_FS_CROOKED = 71,              // FS Crooked: like SKATER_ANIM_BS_CROOKED with the board turned to the other side. Also the BS Overcrook.
    SKATER_ANIM_FS_SMITH = 72,                // FS Smith: like SKATER_ANIM_BS_SMITH with the nose on the other side. Also the BS Feeble.
    SKATER_ANIM_GET_OFF_BOARD = 93,           // Steps off the board at the end of a run.
    SKATER_ANIM_GET_ON_BOARD = 94,            // Gets on the board at the start of a run and pushes off.
    SKATER_ANIM_OFF_BOARD = 95,               // Stands beside his board after the run.
    SKATER_ANIM_BS_NOSESLIDE = 99,            // BS Noseslide: slides with the nose of the board on the rail.
    SKATER_ANIM_BS_TAILSLIDE = 100,           // BS Tailslide: slides with the tail of the board on the rail.
    SKATER_ANIM_FS_BLUNTSLIDE = 101,          // FS Bluntslide: slides on the tail, the board standing up against the rail.
    SKATER_ANIM_BS_BLUNTSLIDE = 102,          // BS Bluntslide: the same from the other side.
    SKATER_ANIM_BS_NOSEBLUNTSLIDE = 103,      // BS Nosebluntslide: slides on the nose, the board standing up against the rail.
    SKATER_ANIM_FS_NOSEBLUNTSLIDE = 104,      // FS Nosebluntslide: the same from the other side.
    SKATER_ANIM_ROCK_N_ROLL = 123,            // Rock n Roll, a lip trick: takes the front of the board over the edge and back.
    SKATER_ANIM_BS_AXLE_STALL = 124,          // BS Axle Stall, a lip trick: stands on the edge with both trucks.
    SKATER_ANIM_EGGPLANT = 125,               // Eggplant, a lip trick: a one-handed handplant on the edge.
    SKATER_ANIM_GYMNAST_PLANT = 126,          // Gymnast Plant, a lip trick: a one-handed handplant with the legs apart.
    SKATER_ANIM_BS_BOARDSLIDE = 128,          // BS Boardslide: slides with the board across the rail, facing the way he moves. Also the FS Lipslide.
    SKATER_ANIM_FS_BOARDSLIDE = 129,          // FS Boardslide: slides with the board across the rail, his back to the way he moves. Also the BS Lipslide.
    SKATER_ANIM_CESS_SLIDE = 130,             // Turns halfway round on the ground, sliding.
    SKATER_ANIM_BRAKE_SLIDE = 131,            // Brakes at higher speed or from a crouch, sliding.
    SKATER_ANIM_FS_NOSESLIDE = 132,           // FS Noseslide: SKATER_ANIM_BS_NOSESLIDE from the other side.
    SKATER_ANIM_FS_TAILSLIDE = 133,           // FS Tailslide: SKATER_ANIM_BS_TAILSLIDE from the other side.
    SKATER_ANIM_ROLL_AND_GETUP = 136,         // Rolls over on the ground. Nothing plays it, and the getting up after the roll is gone.
    SKATER_ANIM_MANUAL_BAIL = 137,            // Bail from a manual or a failed trick in the air: the board shoots out in front and he falls on his back.
    SKATER_ANIM_KNEE_SLIDE = 138,             // Bail on a ramp: loses the board and slides down on his knees.
    SKATER_ANIM_BS_HURRICANE = 139,           // BS Hurricane, a grind. Also the second half of the FS Overturn.
    SKATER_ANIM_FS_HURRICANE = 140,           // FS Hurricane, a grind. Also the second half of the BS Overturn.
    SKATER_ANIM_BONELESS = 145,               // Boneless: jumps higher by pushing off the ground with one foot.
    SKATER_ANIM_BS_DISASTER = 147,            // BS Disaster, a lip trick.
    SKATER_ANIM_FS_NOSEPICK = 148,            // FS Nosepick, a lip trick.
    SKATER_ANIM_NOSESTALL = 149,              // Nosestall, a lip trick.
    SKATER_ANIM_180_ROCK_N_ROLL = 151,        // 180 Rock n Roll, a lip trick: turns round to come back down, after SKATER_ANIM_ROCK_N_ROLL.
    SKATER_ANIM_MUTE_INVERT = 152,            // Mute Invert, a lip trick.
    SKATER_ANIM_NOLLIE_STANCE = 162,          // Moves his feet for a nollie, or back, upright.
    SKATER_ANIM_CROUCHED_NOLLIE_STANCE = 163, // Moves his feet for a nollie, or back, crouched.
    SKATER_ANIM_ONE_FOOT_INVERT = 168,        // One Foot Invert, a lip trick.
    SKATER_ANIM_NOLLIE = 175,                 // Nollie: jumps like an ollie, but off the nose of the board.
    SKATER_ANIM_FALL_ON_BACK = 177,           // Bail: falls flat on his back. Nothing plays it.
    SKATER_ANIM_HO_HO_HANDPLANT = 181,        // Ho Ho Handplant, a special lip trick.
    SKATER_ANIM_FACESMASH_ROLL = 203,         // Follows SKATER_ANIM_FACESMASH when he is fast or was still in the air: rolls over along the ground.
    SKATER_ANIM_GETUP_FROM_ROLL = 204,        // Gets up after rolling on the ground, and back onto the board.
    SKATER_ANIM_OTHER_GETUP = 205,            // Going by its number, one more way of getting up. It is only listed to be loaded. The name is a best guess.
    SKATER_ANIM_GETUP_FROM_KNEES = 206,       // Gets up after SKATER_ANIM_KNEE_SLIDE, and back onto the board.
    SKATER_ANIM_GETUP_FROM_ALL_FOURS = 207    // Gets up from his hands and knees after SKATER_ANIM_FALL_HEADFIRST or SKATER_ANIM_FALLBACK, and back onto the board.
};

/** First frame of a bail at which the board is gone, and of the ways to get up at which it is back. */
enum {
    ManualBailBoardFrame = 22,       // Gone, in SKATER_ANIM_MANUAL_BAIL.
    GetupFromRollBoardFrame = 38,    // Back, in SKATER_ANIM_GETUP_FROM_ROLL.
    GetupFromKneesBoardFrame = 36,   // Back, in SKATER_ANIM_GETUP_FROM_KNEES.
    GetupFromAllFoursBoardFrame = 26 // Back, in SKATER_ANIM_GETUP_FROM_ALL_FOURS.
};

/** Frame of SKATER_ANIM_CESS_SLIDE from which the half turn counts and his mirror flag changes. */
enum { CessTurnFrame = 16 };

/** The crouch holds by playing back and forth between these two frames. */
enum { CrouchLoopStart = 19, CrouchLoopEnd = 26 };

#endif // SKATERANIMS_INC_H
