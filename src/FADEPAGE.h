#ifndef FADEPAGE_H
#define FADEPAGE_H

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

/**
 * Full-screen effects draw over the display area with dithering enabled.
 * Start each draw-mode packet with the payload length and a cleared link.
 */
enum {
    FadePageTag = (sizeof(DR_TPAGE) / sizeof(u_long) - 1) << 24,
    FlashAdditiveMode = _get_mode(1, 1, getTPage(0, 1, 0, 0)),
    FadeSubtractiveMode = _get_mode(1, 1, getTPage(0, 2, 0, 0))
};

#endif
