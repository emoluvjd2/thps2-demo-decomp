// Falling and trick text effects applied while a font draws text.
#ifndef TEXTEFFECTS_INC_H
#define TEXTEFFECTS_INC_H

#include "globals.h"

struct Font;
struct Sprite2;

#include "TEXTEFFECT.h"

/** Per-character timing and blood-sprite motion. */
struct myTextEffectInfo {
    short waitTime;
    short bloodOffsetX;
    short bloodOffsetY;
    short bloodRotation;
};

/** Falling-character text animation and its shared blood sprite. */
struct FallingTextEffect : TextEffect {
    enum {
        CharacterCount = 32,
        CharacterMask = CharacterCount - 1,
        FixedPointShift = 12
    };

    myTextEffectInfo mTextEffectInfo[CharacterCount];
    int mOffscreenY;
    int mCharCount;
    int mScale;
    int mFallingCount;
    int mBloody;
    int mFrameSize;

    static Sprite2 *mpBloodSprite;

    FallingTextEffect();
    ~FallingTextEffect();

    static void FreeSprite();
    static void InitSprite();

    void PostEffect(int oldX, int oldY, int screenX, int screenY);
    void SetBloodiness(int bloody);
    void bind(Font *pFont);
    void drawBloodyFrame(int x, int y, int width);
    void getColor(unsigned char *pR, unsigned char *pG,
                  unsigned char *pB);
    void getScreenPos(int *pX, int *pY);
    int handleComplete();
    void init();
    void setScale(int scale);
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

    int mTrickState;
    int mTrickTime;
    int mScale;
    int mBailStartSize;

    TrickTextEffect();
    ~TrickTextEffect();
    void Bail();
    void bind(Font *);
    void getColor(unsigned char * pR, unsigned char * pG, unsigned char * pB);
    int handleComplete();
    void init();
    void update();
};

#endif // TEXTEFFECTS_INC_H
