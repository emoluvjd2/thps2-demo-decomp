#ifndef FRONTSPLASH_INC_H
#define FRONTSPLASH_INC_H

#include "TYPES.h"
#include "FRONT.h"
#include "PAD.h"
#include "UTILS.h"

/** Consume Start and X on both pads so they cannot dismiss the next screen. */
static inline void Front_ClearSplashTriggers()
{
    Pad[0].Start.Triggered = 0;
    Pad[0].X.Triggered = 0;
    Pad[1].Start.Triggered = 0;
    Pad[1].X.Triggered = 0;
}

/** Hold the picture for up to the given number of frames or until either player skips it. */
static inline void Front_ShowTimedScreen(char *name, Sint32 frames)
{
    Front_DisplayScreen(name);
    Pad_Update();
    Front_ClearSplashTriggers();

    for (Sint32 i = 0; i < frames; ++i)
    {
        Pause(1);
        Pad_Update();
        if (Pad[0].Start.Triggered || Pad[0].X.Triggered ||
            Pad[1].Start.Triggered || Pad[1].X.Triggered)
        {
            break;
        }
    }
    Front_ClearSplashTriggers();
}

/** A zero timeout leaves the picture on screen without polling the pads. */
#define FRONT_SHOW_SPLASH(image, frames)                              \
    if (const Sint32 splashFrames = (frames))                            \
        Front_ShowTimedScreen((image), splashFrames);                 \
    else                                                              \
        Front_DisplayScreen((image))

#endif // FRONTSPLASH_INC_H
