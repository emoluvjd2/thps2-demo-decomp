// SHELL.cpp -- Front-end shell: controller cheat detector and pause-screen hook

#include "TYPES.h"
#include "SHELL.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "PAD.h"
#include "PHYSICS.h"

/** Rolling state used by the shell's controller-input cheat detector. */
Uint32 CheatCheck = 0;

/** Nonzero while gameplay is executing under the front-end shell. */
Uint8 InShell = 0;

/** Texture page and flat quad for the unused pause overlay. */
static DR_TPAGE tpage;
static POLY_F4 pauseBox;

// Functions

/**
 * Mixes a value into the rolling cheat-detection state.
 *
 * The state is XORed with the value, rotated left one bit, multiplied by 521,
 * and then has arccos of the result added to it.
 *
 * @param n  Button constant to mix into the state.
 */
void frug(Uint32 n) {
    CheatCheck = (((CheatCheck ^ n) << 1) ^ ((CheatCheck ^ n) >> 31)) * 521;
    CheatCheck += arccos(CheatCheck);
}


/**
 * Mixes the constant for the first newly pressed button on pad 0 into the
 * cheat state.
 *
 * Buttons are checked in the order Up, Right, Down, Left, Triangle, Circle,
 * X, Square; at most one is mixed in per call.
 *
 * @return Always 0.
 */
Sint32 Shell_DoCheatProcessing(void) {
    if (Pad[0].Up.Triggered != 0) {
        frug(0x01234567);
        return 0;
    }
    if (Pad[0].Right.Triggered != 0) {
        frug(0xab432901);
        return 0;
    }
    if (Pad[0].Down.Triggered != 0) {
        frug(0x776643d1);
        return 0;
    }
    if (Pad[0].Left.Triggered != 0) {
        frug(0x93fe1682);
        return 0;
    }
    if (Pad[0].Triangle.Triggered != 0) {
        frug(0x31415926);
        return 0;
    }
    if (Pad[0].Circle.Triggered != 0) {
        frug(0xdeadbeef);
        return 0;
    }
    if (Pad[0].X.Triggered != 0) {
        frug(0xb87610db);
        return 0;
    }
    if (Pad[0].Square.Triggered != 0) {
        frug(0x03185332);
        return 0;
    }
    return 0;
}


/**
 * Shell pause-screen hook; does nothing.
 */
void Shell_PauseScreen(void) {
}
