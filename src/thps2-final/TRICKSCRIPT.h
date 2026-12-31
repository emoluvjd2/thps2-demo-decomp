// Trick scripts: the commands of tricks.bin and the functions that read them.
#ifndef TRICKSCRIPT_INC_H
#define TRICKSCRIPT_INC_H

#include "TYPES.h"

/**
 * Commands of a trick script. Each is one byte. The operands that follow are
 * 16-bit numbers in any alignment, single bytes, or text ending in a zero.
 */
enum ETrickScriptCommand {
    TRICK_NOP = 0x00,
    TRICK_ANIM = 0x01,
    TRICK_PLAY_FORWARDS = 0x02,
    TRICK_REVERSE = 0x03,
    TRICK_EXIT = 0x07,
    TRICK_SKIP_FRAMES = 0x09,
    TRICK_SET_SCORE = 0x0A,
    TRICK_SET_NAME = 0x0B,
    TRICK_DISPLAY = 0x0C,
    TRICK_WAIT_FRAME = 0x0D,
    TRICK_FREEZE = 0x0E,
    TRICK_VELOCITY = 0x0F,
    TRICK_EXTEND_TO = 0x10,
    TRICK_HOLD_TWEAK = 0x11,
    TRICK_GOTO_HELD = 0x12,
    TRICK_PAUSE_ANIM = 0x13,
    TRICK_CONTINUE_ANIM = 0x14,
    TRICK_GOTO = 0x15,
    TRICK_FRAMEDONE = 0x16,
    TRICK_TWEAK = 0x17,
    TRICK_PINGPONG = 0x18,
    TRICK_SETOFF = 0x19,
    TRICK_WAITRAIL = 0x1A,
    TRICK_RAILFLIP = 0x1B,
    TRICK_LOOP = 0x1C,
    TRICK_ANIMSPEED = 0x1D,
    TRICK_BAIL = 0x1E,
    TRICK_DEBUG = 0x1F,
    TRICK_DONE = 0x20,
    TRICK_TURN = 0x21,
    TRICK_MIRROR = 0x22,
    TRICK_GRINDTWEAK = 0x23,
    TRICK_IFPARALLEL = 0x24,
    TRICK_IFBACKWARDS = 0x25,
    TRICK_IFRIGHTOFRAIL = 0x26,
    TRICK_IFFRONTSIDE = 0x27,
    TRICK_GRINDIFFLIPPED = 0x28,
    TRICK_SPARKS = 0x29,
    TRICK_SETJUMP = 0x2A,
    TRICK_ROTATE = 0x2B,
    TRICK_WAITROTATE = 0x2C,
    TRICK_RAILSLACK = 0x2D,
    TRICK_HEAVYFRICTION = 0x2E,
    TRICK_IFINAIR = 0x2F,
    TRICK_BLOODSPLAT = 0x30,
    TRICK_BAILDONE = 0x31,
    TRICK_BOARDON = 0x32,
    TRICK_BOARDOFF = 0x33,
    TRICK_IFBADLEDGE = 0x34,
    TRICK_FLIPAFTER = 0x35,
    TRICK_PLAYSFX = 0x36,
    TRICK_PLAYSFX2 = 0x37,
    TRICK_PLAYSFX3 = 0x38,
    TRICK_RANDOMGOTO = 0x39,
    TRICK_IFSWITCH = 0x3A,
    TRICK_NOSPIN = 0x3B,
    TRICK_CANSPIN = 0x3C,
    TRICK_GOSUB = 0x3D,
    TRICK_RETURN = 0x3E,
    TRICK_SETRAILBAIL = 0x3F,
    TRICK_SETBAIL = 0x40,
    TRICK_IFLEDGE = 0x41,
    TRICK_MOVESIDEWAYS = 0x42,
    TRICK_IFFLIPPED = 0x43,
    TRICK_GRAVITY = 0x44,
    TRICK_VIBRATE = 0x45,
    TRICK_DUST = 0x46,
    TRICK_IFSPEEDGT = 0x47,
    TRICK_IFFRAME = 0x48,
    TRICK_HANDPLANTCORRECTION = 0x49,
    TRICK_HANDPLANTEND = 0x4A,
    TRICK_IFFORWARDS = 0x4B,
    TRICK_IFPHYSICSSTATE = 0x4C,
    TRICK_ROTATEAFTER = 0x4D,
    TRICK_IFNOLLIE = 0x4E,
    TRICK_LIPSND = 0x4F,
    TRICK_SETLISTNAME = 0x50,
    TRICK_COST = 0x51,
    TRICK_MANUAL = 0x52,
    TRICK_IFMANUALFROMGROUND = 0x53,
    TRICK_MANUALFRICTION = 0x54,
    TRICK_NOLLIEFLAG = 0x55,
    TRICK_ENDONGROUND = 0x56,
    TRICK_CLEARBACKWARDS = 0x57,
    TRICK_SETLISTFLAGS = 0x58,
    TRICK_KEEPMANUAL = 0x59
};

/** Frame number in a script that stands for the target frame. */
enum { ScriptTargetFrame = 10001 };

/** Frames after getting up from a bail in which a skater cannot kick. */
enum { BailLockoutFrames = 4 };

/** Read a byte and move the cursor past it. */
Uint8 GetByte(Uint8 *&p);

/** Read a 16-bit number and move the cursor past it. */
Sint16 GetWord(Uint8 *&p);

/** Return the command that follows the given one. */
Uint8 *Trick_Skip(Uint8 *pTrick);

#endif // TRICKSCRIPT_INC_H
