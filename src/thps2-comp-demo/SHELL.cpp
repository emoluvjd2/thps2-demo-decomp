// SHELL.cpp -- Cheat codes entered with the buttons, and a hook for the pause screen

#include "TYPES.h"
#include "SHELL.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "PAD.h"
#include "PHYSICS.h"

/** The buttons pressed so far, mixed into one number.  Nothing compares it with a code. */
Uint32 CheatCheck = 0;

/** Whether the menus are running.  It is only ever cleared, and nothing reads it. */
Uint8 InShell = 0;

/** Nothing uses these two. */
static DR_TPAGE tpage;
static POLY_F4 pauseBox;

/**
 * Mix a button into the number of the buttons pressed so far.
 *
 * @param n  Constant that stands for the button.
 */
void frug(Uint32 n)
{
    CheatCheck ^= n;
    CheatCheck = (CheatCheck << 1) ^ (CheatCheck >> 31);
    CheatCheck *= 521;
    CheatCheck += arccos(CheatCheck);
}

/**
 * Mix the button just pressed on the first pad into the number of the code
 * being entered; no code does anything.
 *
 * @return Always 0.
 */
Sint32 Shell_DoCheatProcessing(void)
{
    if (Pad[0].Up.Triggered != 0)
    {
        frug(0x01234567);
        return 0;
    }
    if (Pad[0].Right.Triggered != 0)
    {
        frug(0xab432901);
        return 0;
    }
    if (Pad[0].Down.Triggered != 0)
    {
        frug(0x776643d1);
        return 0;
    }
    if (Pad[0].Left.Triggered != 0)
    {
        frug(0x93fe1682);
        return 0;
    }
    if (Pad[0].Triangle.Triggered != 0)
    {
        frug(0x31415926);
        return 0;
    }
    if (Pad[0].Circle.Triggered != 0)
    {
        frug(0xdeadbeef);
        return 0;
    }
    if (Pad[0].X.Triggered != 0)
    {
        frug(0xb87610db);
        return 0;
    }
    if (Pad[0].Square.Triggered != 0)
    {
        frug(0x03185332);
        return 0;
    }
    return 0;
}

/**
 * Called for the pause screen; does nothing.
 */
void Shell_PauseScreen(void)
{
}
