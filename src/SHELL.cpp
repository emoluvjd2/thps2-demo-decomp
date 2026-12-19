// SHELL.cpp -- Front-end shell: controller cheat detector and pause-screen hook
// Object: SHELL.CPP, text 0x80079274-0x800793C8

#include "SHELL.h"

#include "PAD.h"
#include "PHYSICS.h"

/** Rolling state used by the shell's controller-input cheat detector. */
unsigned int CheatCheck = 0;

/** Nonzero while gameplay is executing under the front-end shell. */
unsigned char InShell = 0;

// Functions

/**
 * Mixes a value into the rolling cheat-detection state.
 *
 * The state is XORed with the value, rotated left one bit, multiplied by 521,
 * and then has arccos of the result added to it.
 *
 * Address:   0x80079274
 * frug(unsigned int)
 *
 * @param n  Button constant to mix into the state.
 */
void frug(unsigned int n) {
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
 * Address:   0x800792C4
 * Shell_DoCheatProcessing(void)
 *
 * @return Always 0.
 */
int Shell_DoCheatProcessing(void) {
    if (Pad[0].Up.Triggered != 0) {
        frug(0x01234567U);
        return 0;
    }
    if (Pad[0].Right.Triggered != 0) {
        frug(0xab432901U);
        return 0;
    }
    if (Pad[0].Down.Triggered != 0) {
        frug(0x776643d1U);
        return 0;
    }
    if (Pad[0].Left.Triggered != 0) {
        frug(0x93fe1682U);
        return 0;
    }
    if (Pad[0].Triangle.Triggered != 0) {
        frug(0x31415926U);
        return 0;
    }
    if (Pad[0].Circle.Triggered != 0) {
        frug(0xdeadbeefU);
        return 0;
    }
    if (Pad[0].X.Triggered != 0) {
        frug(0xb87610dbU);
        return 0;
    }
    if (Pad[0].Square.Triggered != 0) {
        frug(0x03185332U);
        return 0;
    }
    return 0;
}


/**
 * Shell pause-screen hook; does nothing.
 *
 * Address:   0x800793C8
 * Shell_PauseScreen(void)
 */
void Shell_PauseScreen(void) {
}
