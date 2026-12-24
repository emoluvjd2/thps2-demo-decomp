// Falling and trick text effects applied while a font draws text.
#ifndef TEXTEFFECTS_INC_H
#define TEXTEFFECTS_INC_H

#include "TYPES.h"
#include "globals.h"

struct Font;
struct Sprite2;

#include "TEXTEFFECT.h"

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
        CharacterCount = 32,
        CharacterMask = CharacterCount - 1,
        FixedPointShift = 12
    };

    myTextEffectInfo mTextEffectInfo[CharacterCount];
    Sint32 mOffscreenY;
    Sint32 mCharCount;
    Sint32 mScale;
    Sint32 mFallingCount;
    Sint32 mBloody;
    Sint32 mFrameSize;

    static Sprite2 *mpBloodSprite;

    FallingTextEffect();
    ~FallingTextEffect();

    static void FreeSprite();
    static void InitSprite();

    void PostEffect(Sint32 oldX, Sint32 oldY, Sint32 screenX, Sint32 screenY);
    void SetBloodiness(Sint32 bloody);
    void bind(Font *pFont);
    void drawBloodyFrame(Sint32 x, Sint32 y, Sint32 width);
    void getColor(Uint8 *pR, Uint8 *pG,
                  Uint8 *pB);
    void getScreenPos(Sint32 *pX, Sint32 *pY);
    Sint32 handleComplete();
    void init();
    void setScale(Sint32 scale);
    void update();
};

/** Scale and color animation used for trick and bail text. */
struct TrickTextEffect : TextEffect {
    enum State {
        Idle = 0,
        Growing,
        Settling,
        Holding,
        Shrinking,
        Bailing,
        BailComplete,
        Complete
    };

    Sint32 mTrickState;
    Sint32 mTrickTime;
    Sint32 mScale;
    Sint32 mBailStartSize;

    TrickTextEffect();
    ~TrickTextEffect();
    void Bail();
    void bind(Font *);
    void getColor(Uint8 * pR, Uint8 * pG, Uint8 * pB);
    Sint32 handleComplete();
    void init();
    void update();
};

#endif // TEXTEFFECTS_INC_H
