#ifndef FADEPAGE_H
#define FADEPAGE_H

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "IMAGEBASE.h"

/**
 * Packet that sets how a full-screen effect mixes with the picture: its length,
 * and the draw modes of a flash, which adds, and of a fade, which subtracts.
 */
enum {
    FadePageTag = (sizeof(DR_TPAGE) / sizeof(u_long) - 1) << 24,
    FlashAdditiveMode = _get_mode(1, 1, getTPage(Texture4Bit, TransAdd, 0, 0)),
    FadeSubtractiveMode = _get_mode(1, 1, getTPage(Texture4Bit, TransSubtract, 0, 0))
};

#endif
