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
struct myTextEffectInfo
{
    Sint16 waitTime;
    Sint16 bloodOffsetX;
    Sint16 bloodOffsetY;
    Sint16 bloodRotation;
};

/** Falling-character text animation and its shared blood sprite. */
struct FallingTextEffect : TextEffect
{
    enum { FALLING_EFFECT_TABLE_SIZE = 32, FALLING_EFFECT_TABLE_MASK = FALLING_EFFECT_TABLE_SIZE - 1 };

    myTextEffectInfo mTextEffectInfo[FALLING_EFFECT_TABLE_SIZE];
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

    void PostEffect(Sint32 oldX, Sint32 oldY, Sint32 ScreenY, Sint32 index);
    void SetBloodiness(Sint32 bloody);
    /** Called before a text: end its clipping. */
    void RestoreClipRegion();
    /** Called after a text: keep it inside its player's part of the screen. */
    void Clip(Sint32 viewport);
    void bind(Font *pFont);
    void CalculateFade();
    void getColor(Uint8 *pR, Uint8 *pG, Uint8 *pB);
    void getScreenPos(Sint32 *pX, Sint32 *pY);
    Sint32 handleComplete();
    void init();
    void setScale(Sint32 scale);
    void update();
};

/** Scale and color animation used for trick and bail text. */
struct TrickTextEffect : TextEffect
{
    enum State { TRICK_STATE_NONE = 0, TRICK_STATE_GROW, TRICK_STATE_SHRINK, TRICK_STATE_STEADY, TRICK_STATE_VANISH, TRICK_STATE_BAIL, TRICK_STATE_BAIL_DONE, TRICK_STATE_DONE };

    Sint32 mTrickState;
    Sint32 mTrickTime;
    Sint32 mScale;
    Sint32 mBailStartSize;

    TrickTextEffect();
    ~TrickTextEffect();
    void Bail();
    void bind(Font *pFont);
    void getColor(Uint8 *pR, Uint8 *pG, Uint8 *pB);
    Sint32 handleComplete();
    void init();
    void update();
};

#endif // TEXTEFFECTS_INC_H
