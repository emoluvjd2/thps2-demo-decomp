#ifndef SFXREVERBTIMER_INC_H
#define SFXREVERBTIMER_INC_H

/** Pending stereo depth change applied by Utils_VblankProcessing. */
enum {
    SFX_REVERB_DELAY_TICKS = 240,
    SFX_REVERB_DELAYED_DEPTH = 32
};

/** Enabled vertical blank updates remaining before the depth change. */
extern unsigned int SFX_ReverbDepthSetTimer;

#endif // SFXREVERBTIMER_INC_H
