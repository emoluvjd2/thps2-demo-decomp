// Falling and trick text effects applied while a font draws text.
#ifndef TEXTEFFECTS_INC_H
#define TEXTEFFECTS_INC_H

#include "TYPES.h"
#include "globals.h"

struct Font;
struct Sprite2;

#include "TEXTEFFECT.h"

/** Scale of a trick's name, and the smaller one where two players share the screen. */
enum { TRICK_DEFAULT_SIZE = 3008, TRICK_DEFAULT_SIZE_2P = 2368 };

/** Per-character timing and blood-sprite motion. */
struct myTextEffectInfo {
    Sint16 waitTime;
    Sint16 bloodOffsetX;
    Sint16 bloodOffsetY;
    Sint16 bloodRotation;
};

/** Falling-character text animation and its shared blood sprite. */
struct FallingTextEffect : TextEffect {
    enum {
        FALLING_EFFECT_TABLE_SIZE = 32,
        FALLING_EFFECT_TABLE_MASK = FALLING_EFFECT_TABLE_SIZE - 1
    };

    myTextEffectInfo mTextEffectInfo[FALLING_EFFECT_TABLE_SIZE];
    Sint32 mOffscreenY;
    Sint32 mCharCount;
    Sint32 mScale;
    Sint32 mFallingCount;
    Sint32 mBloody;
    Sint32 mFrameSize;

    /** Picture of the blood under the falling characters. */
    static Sprite2 *mpBloodSprite;

    /** Build an effect that is off; its letters do not bleed. */
    FallingTextEffect();
    /** Destroy the effect; the picture of the blood stays. */
    ~FallingTextEffect();

    /** Throw away the picture of the blood. */
    static void FreeSprite();
    /** Load the picture of the blood. */
    static void InitSprite();

    /** Draw the blood behind a letter that was drawn. */
    void PostEffect(Sint32 oldX, Sint32 oldY, Sint32 ScreenX, Sint32 ScreenY);
    /** Choose whether the letters bleed; init chooses again at random. */
    void SetBloodiness(Sint32 bloody);
    /** Join the effect with a font that is about to draw. */
    void bind(Font *pFont);
    /** Set the color of the blood, which fades after a while. */
    void drawBloodyFrame(Sint32 x, Sint32 y, Sint32 width);
    /** Give the text its red color. */
    void getColor(Uint8 *pR, Uint8 *pG, Uint8 *pB);
    /** Move the next letter as far as it has fallen. */
    void getScreenPos(Sint32 *pX, Sint32 *pY);
    /** End the effect once every letter has landed; nonzero when it has ended. */
    Sint32 handleComplete();
    /** Start the fall with a wait of its own for each letter. */
    void init();
    /** Set the scale of the text while it falls. */
    void setScale(Sint32 scale);
    /** Go on by one frame. */
    void update();
};

/** Scale and color animation used for trick and bail text. */
struct TrickTextEffect : TextEffect {
    enum State {
        TRICK_STATE_NONE = 0,
        TRICK_STATE_GROW,
        TRICK_STATE_SHRINK,
        TRICK_STATE_STEADY,
        TRICK_STATE_VANISH,
        TRICK_STATE_BAIL,
        TRICK_STATE_BAIL_DONE,
        TRICK_STATE_DONE
    };

    Sint32 mTrickState;
    Sint32 mTrickTime;
    Sint32 mScale;
    Sint32 mBailStartSize;

    /** Build an effect that is off. */
    TrickTextEffect();
    /** Destroy the effect. */
    ~TrickTextEffect();
    /** Start to bring the text to its steady size for a bail. */
    void Bail();
    /** Join the effect with a font and set the scale for this moment. */
    void bind(Font *pFont);
    /** Turn the text of a bail from gray to red. */
    void getColor(Uint8 *pR, Uint8 *pG, Uint8 *pB);
    /** End the effect after a bail; nonzero when it has ended. */
    Sint32 handleComplete();
    /** Start with the text growing. */
    void init();
    /** Go on by one frame. */
    void update();
};

#endif // TEXTEFFECTS_INC_H
