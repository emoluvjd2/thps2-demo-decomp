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
    s16 waitTime;
    s16 bloodOffsetX;
    s16 bloodOffsetY;
    s16 bloodRotation;
};

/** Falling-character text animation and its shared blood sprite. */
struct FallingTextEffect : TextEffect {
    enum {
        CharacterCount = 32,
        CharacterMask = CharacterCount - 1,
        FixedPointShift = 12
    };

    myTextEffectInfo mTextEffectInfo[CharacterCount];
    s32 mOffscreenY;
    s32 mCharCount;
    s32 mScale;
    s32 mFallingCount;
    s32 mBloody;
    s32 mFrameSize;

    static Sprite2 *mpBloodSprite;

    FallingTextEffect();
    ~FallingTextEffect();

    static void FreeSprite();
    static void InitSprite();

    void PostEffect(s32 oldX, s32 oldY, s32 screenX, s32 screenY);
    void SetBloodiness(s32 bloody);
    void bind(Font *pFont);
    void drawBloodyFrame(s32 x, s32 y, s32 width);
    void getColor(u8 *pR, u8 *pG,
                  u8 *pB);
    void getScreenPos(s32 *pX, s32 *pY);
    s32 handleComplete();
    void init();
    void setScale(s32 scale);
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

    s32 mTrickState;
    s32 mTrickTime;
    s32 mScale;
    s32 mBailStartSize;

    TrickTextEffect();
    ~TrickTextEffect();
    void Bail();
    void bind(Font *);
    void getColor(u8 * pR, u8 * pG, u8 * pB);
    s32 handleComplete();
    void init();
    void update();
};

#endif // TEXTEFFECTS_INC_H
