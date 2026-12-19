// TEXTEFFECTS.cpp -- Font text effects: the TextEffect base, falling text and trick text.
// Object: TEXTEFFECTS.CPP, text 0x8006BFBC-0x8006C988

#include "TEXTEFFECTS.h"
#include "MAIN.h"
#include "FRONT.h"
#include "FONTTOOLS.h"
#include "UTILS.h"

#include "IMAGE.h"

// Globals
/** Blood sprite shared by every falling text effect. */
Sprite2 *FallingTextEffect::mpBloodSprite = 0;

// Functions

/**
 * Construct a disabled text effect.
 *
 * Address:   0x8006BFBC
 * TextEffect::TextEffect(void)
 */
TextEffect::TextEffect()
{
    mEnabled = 0;
}

/**
 * Destroy a text effect.
 *
 * Address:   0x8006BFD4
 * TextEffect::~TextEffect()
 */
TextEffect::~TextEffect()
{
}

/**
 * Make this the font's current text effect, if the effect is enabled.
 *
 * Address:   0x8006C004
 * TextEffect::bind(Font *)
 *
 * @param pFont Font about to draw text with this effect.
 */
void TextEffect::bind(Font *pFont)
{
    if (mEnabled != 0)
    {
        pFont->SetTextEffect(this);
    }
}

/**
 * Clear the font's current text effect, if this effect is enabled.
 *
 * Address:   0x8006C038
 * TextEffect::unbind(Font *)
 *
 * @param pFont Font that has finished drawing text with this effect.
 */
void TextEffect::unbind(Font *pFont)
{
    if (mEnabled != 0)
    {
        pFont->SetTextEffect(0);
    }
}

/**
 * Default screen-position hook; base effects leave the coordinates unchanged.
 *
 * Address:   0x8006C068
 * TextEffect::getScreenPos(int *, int *)
 *
 * @param pX Fixed-point screen X of the next character, which an effect may move.
 * @param pY Fixed-point screen Y of the next character, which an effect may move.
 */
void TextEffect::getScreenPos(int *pX, int *pY)
{
}

/**
 * Default color hook; base effects leave the color unchanged.
 *
 * Address:   0x8006C070
 * TextEffect::getColor(unsigned char *, unsigned char *, unsigned char *)
 *
 * @param pR Red component of the text color, which an effect may override.
 * @param pG Green component of the text color, which an effect may override.
 * @param pB Blue component of the text color, which an effect may override.
 */
void TextEffect::getColor(
    unsigned char *pR, unsigned char *pG, unsigned char *pB)
{
}

/**
 * Default post-effect hook; base effects draw nothing.
 *
 * Address:   0x8006C078
 * TextEffect::PostEffect(int, int, int, int)
 */
void TextEffect::PostEffect(int, int, int, int)
{
}

/**
 * Disable a text effect.
 *
 * Address:   0x8006C080
 * TextEffect::disable(void)
 */
void TextEffect::disable()
{
    mEnabled = 0;
}

/**
 * Construct a disabled falling text effect in its ordinary, non-bloody variant.
 *
 * Address:   0x8006C088
 * FallingTextEffect::FallingTextEffect(void)
 */
FallingTextEffect::FallingTextEffect()
{
    mBloody = 0;
}

/**
 * Destroy a falling text effect.
 *
 * Address:   0x8006C0C0
 * FallingTextEffect::~FallingTextEffect()
 */
FallingTextEffect::~FallingTextEffect()
{
}

/**
 * Choose between the bloody and ordinary falling variants.
 *
 * The bloody variant falls at a steady speed with a blood sprite behind each
 * character; init() replaces the choice with a random one.
 *
 * Address:   0x8006C114
 * FallingTextEffect::SetBloodiness(int)
 *
 * @param bloody 1 selects the bloody variant.
 */
void FallingTextEffect::SetBloodiness(int bloody)
{
    mBloody = bloody;
}

/**
 * Enable the effect with a random wait time, blood-sprite X offset and rotation
 * for each character.
 *
 * Characters stop falling at screen Y 0x10E, the bloody variant is picked at
 * random and the blood-sprite fade timer restarts.
 *
 * Address:   0x8006C11C
 * FallingTextEffect::init(void)
 */
void FallingTextEffect::init()
{
    mEnabled = 1;
    int i = 0;
    short *bloodRotation = &mTextEffectInfo[0].bloodRotation;
    short *bloodOffsetY = &mTextEffectInfo[0].bloodOffsetY;
    short *bloodOffsetX = &mTextEffectInfo[0].bloodOffsetX;
    short *waitTime = &mTextEffectInfo[0].waitTime;
    do
    {
        int rx = Rnd(30);
        *waitTime = (short)(rx + 15);
        int ry = Rnd(48);
        *bloodOffsetX = ry;
        *bloodOffsetY = 0;
        int ra = Rnd(256);
        *bloodRotation = (short)((ra - 0x80) & 0xFFF);
        bloodRotation += sizeof(myTextEffectInfo) / sizeof(short);
        bloodOffsetY += sizeof(myTextEffectInfo) / sizeof(short);
        bloodOffsetX += sizeof(myTextEffectInfo) / sizeof(short);
        i++;
        waitTime += sizeof(myTextEffectInfo) / sizeof(short);
    } while (i < CharacterCount);
    mOffscreenY = 270;
    int rv = Rnd(2);
    mBloody = (Uint32)rv < 1;
    mFrameSize = 0;
}

/**
 * Count down every character's wait time and advance the blood-sprite fade timer.
 *
 * Nothing changes while the effect is disabled or the game is paused or frozen.
 *
 * Address:   0x8006C1EC
 * FallingTextEffect::update(void)
 */
void FallingTextEffect::update()
{
    if (mEnabled != 0)
    {
        if (GameFrozen == 0)
        {
            if (GamePaused == 0)
            {
                int i = 0;
                myTextEffectInfo *info = &mTextEffectInfo[0];
                do
                {
                    i++;
                    info->waitTime = info->waitTime - 1;
                    info++;
                } while (i < CharacterCount);
                mFrameSize = mFrameSize + 1;
            }
        }
    }
}

/**
 * Draw the blood sprite behind a bloody character, then clip to the strip it
 * has fallen through.
 *
 * Only on-screen characters of the bloody variant are handled. The sprite is
 * drawn with full-screen clipping; the clipping box is then set to the
 * character's 16-pixel column between its undisplaced and displaced Y, limited
 * to the screen.
 *
 * Address:   0x8006C25C
 * FallingTextEffect::PostEffect(int, int, int, int)
 *
 * @param oldX  Fixed-point glyph X before the effect's displacement.
 * @param oldY  Fixed-point glyph Y before the effect's displacement.
 * @param ScreenX  Fixed-point glyph X after the displacement (unused).
 * @param ScreenY  Fixed-point glyph Y after the displacement.
 */
void FallingTextEffect::PostEffect(int oldX, int oldY, int ScreenX, int ScreenY)
{
    if (mEnabled != 0)
    {
        if (mBloody == 1)
        {
            int clipX = oldX >> 12;
            int clipY = oldY >> 12;
            int x2 = clipX + 16;
            if ((Uint32)x2 < 529)
            {
                SetClippingBox2(0, 0, 512, 240);

                Sprite2 *sprite = mpBloodSprite;
                sprite->Scale = 0x2000;

                sprite->draw(
                    clipX - mTextEffectInfo[
                        mCharCount & CharacterMask].bloodOffsetX,
                    clipY - mTextEffectInfo[
                        mCharCount & CharacterMask].bloodOffsetY,
                    mTextEffectInfo[
                        mCharCount & CharacterMask].bloodRotation);

                int clipW = 16;
                int clipH =
                    (ScreenY - oldY) >> FixedPointShift;
                if (x2 >= 513)
                {
                    clipW = 528 - x2;
                }
                int yh = clipY + clipH;
                if (yh >= 241)
                {
                    int hPlus = clipH + 240;
                    clipH = hPlus - yh;
                }
                SetClippingBox2(clipX, clipY, clipW, clipH);
            }
        }
    }
}

/**
 * Apply the next character's falling displacement to its screen position.
 *
 * The 32-entry motion table is indexed circularly. A character moves only
 * once its wait time has run out: bloody text falls at a steady speed, the
 * ordinary variant accelerates. Characters that reach mOffscreenY are held
 * there; every other character counts as still falling.
 *
 * Address:   0x8006C36C
 * FallingTextEffect::getScreenPos(int *, int *)
 *
 * @param pX Fixed-point screen X of the character; not changed.
 * @param pY Fixed-point screen Y of the character, moved down and clamped at mOffscreenY.
 */
void FallingTextEffect::getScreenPos(int *pX, int *pY)
{
    if (mEnabled == 0)
        return;

    int gravity = -mTextEffectInfo[mCharCount & CharacterMask].waitTime;

    int gravShifted;
    if (mBloody == 1)
    {
        gravShifted = gravity << 13;
    }
    else
    {
        int squaredGravity = gravity * gravity;
        gravShifted = squaredGravity << 12;
    }

    int limit;

    if (mTextEffectInfo[mCharCount & CharacterMask].waitTime < 0)
    {
        int newPos = *pY + gravShifted;
        limit = mOffscreenY << 12;
        if (newPos >= limit)
            goto clamp;
        *pY = newPos;
    }

    mFallingCount = mFallingCount + 1;
    goto done;

clamp:
    *pY = limit;

done:
    mCharCount = mCharCount + 1;
}

/**
 * Tint the text red (255, 50, 50) while the effect is enabled.
 *
 * Address:   0x8006C424
 * FallingTextEffect::getColor(unsigned char *, unsigned char *, unsigned char *)
 *
 * @param pR Receives the red component of the text color.
 * @param pG Receives the green component of the text color.
 * @param pB Receives the blue component of the text color.
 */
void FallingTextEffect::getColor(unsigned char * pR, unsigned char * pG, unsigned char * pB)
{
    if (mEnabled != 0)
    {
        int red = 255;
        *pR = red;
        *pG = 50;
        *pB = 50;
    }
}

/**
 * Set the font scale used while this effect is bound.
 *
 * Address:   0x8006C44C
 * FallingTextEffect::setScale(int)
 *
 * @param scale Fixed-point font scale.
 */
void FallingTextEffect::setScale(int scale)
{
    mScale = scale;
}

/**
 * Attach the effect to a font, apply its scale and restart the per-character counters.
 *
 * Address:   0x8006C454
 * FallingTextEffect::bind(Font *)
 *
 * @param pFont Font about to draw the falling text.
 */
void FallingTextEffect::bind(Font *pFont)
{
    TextEffect::bind(pFont);
    if (mEnabled != 0)
    {
        pFont->Scale = mScale;
        mFallingCount = 0;
        mCharCount = 0;
    }
}

/**
 * Finish the effect after every visible character has landed.
 *
 * Address:   0x8006C4A8
 * FallingTextEffect::handleComplete(void)
 *
 * @return Nonzero when no character drawn since the last bind is still falling.
 */
int FallingTextEffect::handleComplete()
{
    int active = (Uint32)mFallingCount > 0;
    mEnabled = active;
    return active ^ 1;
}

/**
 * Set the shared blood sprite's translucent tint, fading it out after fifty updates.
 *
 * Only the bloody variant does anything. The tint is grey 0x60 until the fade
 * timer passes 50, then drops by 3 per update to black.
 *
 * Address:   0x8006C4C0
 * FallingTextEffect::drawBloodyFrame(int, int, int)
 *
 * @param x  Unused.
 * @param y  Unused.
 * @param width  Unused.
 */
void FallingTextEffect::drawBloodyFrame(int x, int y, int width)
{
    if (mEnabled)
    {
        if (mBloody == 1)
        {
            Sprite2 *sprite = mpBloodSprite;
            sprite->Transparent = true;
            sprite->TransType = 1;

            if (mFrameSize > 50)
            {
                int g = 96 - 3 * (mFrameSize - 50);
                int r = g;
                int b = g;
                if (r < 0) r = 0;
                if (g < 0) g = 0;
                if (b < 0) b = 0;
                sprite->R = r;
                mpBloodSprite->G = g;
                mpBloodSprite->B = b;
            }
            else
            {
                sprite->R = 96;
                mpBloodSprite->G = 96;
                mpBloodSprite->B = 96;
            }
        }
    }
}

/**
 * Load the shared blood sprite from s2blood.bmp as a shaded rotating sprite in
 * 32-by-32 slices.
 *
 * Address:   0x8006C578
 * FallingTextEffect::InitSprite(void)
 */
void FallingTextEffect::InitSprite()
{
    RotateSprite *sprite = new RotateSprite("s2blood.bmp", 1, 32, 32);
    mpBloodSprite = sprite;
    sprite->Shaded = true;
}

/**
 * Delete the shared blood sprite, if it is loaded, and clear the pointer.
 *
 * Address:   0x8006C5C8
 * FallingTextEffect::FreeSprite(void)
 */
void FallingTextEffect::FreeSprite()
{
    if (mpBloodSprite != 0)
    {
        delete mpBloodSprite;
    }
    mpBloodSprite = 0;
}

/**
 * Construct a disabled, idle trick text effect.
 *
 * Address:   0x8006C600
 * TrickTextEffect::TrickTextEffect(void)
 */
TrickTextEffect::TrickTextEffect()
{
    mTrickState = Idle;
}

/**
 * Destroy a trick text effect.
 *
 * Address:   0x8006C638
 * TrickTextEffect::~TrickTextEffect()
 */
TrickTextEffect::~TrickTextEffect()
{
}

/**
 * Attach the effect to a font and set the font scale for the current animation state.
 *
 * Each state interpolates the scale by mTrickTime and passes to the next state
 * when its time is up: growing from 0x3C0 to full size over 5 updates,
 * settling to the steady size over 5, holding for 30, then shrinking to
 * nothing over 10. A bail eases from the scale at the moment of the bail to the
 * steady size over 10. The steady size is smaller with more than one player.
 * The resulting scale is kept in mScale.
 *
 * Address:   0x8006C68C
 * TrickTextEffect::bind(Font *)
 *
 * @param pFont Font whose scale is animated by the current trick state.
 */
void TrickTextEffect::bind(Font *pFont)
{
    TextEffect::bind(pFont);
    if (mEnabled != 0)
    {
        int Steady = 3008;
        if (GNumberOfPlayers > 1)
            Steady = 2368;
        int Grown = Steady;
        if (GNumberOfPlayers == 1)
            Grown = 0x1000;

        switch (mTrickState)
        {
        case Bailing:
        {
            int A = mBailStartSize;
            int B = Steady;
            int Pos = mTrickTime;
            int Duration = 10;
            pFont->Scale = A + ((B - A) * Pos) / Duration;
            if (mTrickTime != Duration)
                goto done;
            mTrickTime = 0;
            mTrickState = BailComplete;
            break;
        }
        case Growing:
        {
            int B = Grown;
            int Pos = mTrickTime;
            int Duration = 5;
            pFont->Scale = 960 + ((B - 960) * Pos) / Duration;
            if (mTrickTime != Duration)
                goto done;
            mTrickTime = 0;
            mTrickState = Settling;
            break;
        }
        case Settling:
        {
            int A = Grown;
            int B = Steady;
            int Pos = mTrickTime;
            int Duration = 5;
            pFont->Scale = A + ((B - A) * Pos) / Duration;
            if (mTrickTime != Duration)
                goto done;
            mTrickTime = 0;
            mTrickState = Holding;
            break;
        }
        case Holding:
            pFont->Scale = Steady;
            if (mTrickTime != 30)
                goto done;
            mTrickTime = 0;
            mTrickState = Shrinking;
            break;
        case Shrinking:
        {
            int A = Steady;
            int Pos = mTrickTime;
            int Duration = 10;
            pFont->Scale = A + ((0 - A) * Pos) / Duration;
            if (mTrickTime != Duration)
                goto done;
            mTrickTime = 0;
            mTrickState = Complete;
            break;
        }
        case Complete:
            pFont->Scale = 0;
            goto done;
        case Idle:
        default:
            goto done;
        }
    done:
        mScale = pFont->Scale;
    }
}

/**
 * Enable the effect and start the trick text grow animation.
 *
 * Address:   0x8006C86C
 * TrickTextEffect::init(void)
 */
void TrickTextEffect::init()
{
    mEnabled = 1;
    mTrickTime = 0;
    mTrickState = Growing;
}

/**
 * Advance the animation timer, unless the effect is disabled or the game is paused or frozen.
 *
 * Address:   0x8006C880
 * TrickTextEffect::update(void)
 */
void TrickTextEffect::update()
{
    if (mEnabled != 0)
    {
        if (GameFrozen == 0)
        {
            if (GamePaused == 0)
            {
                mTrickTime = mTrickTime + 1;
            }
        }
    }
}

/**
 * Fade bailed trick text from grey (128, 128, 128) to red (255, 50, 50) over the ten-update bail.
 *
 * Outside the bail states the color is left unchanged; once the bail is
 * complete the text stays fully red.
 *
 * Address:   0x8006C8D0
 * TrickTextEffect::getColor(unsigned char *, unsigned char *, unsigned char *)
 *
 * @param pR Receives the red component of the text color.
 * @param pG Receives the green component of the text color.
 * @param pB Receives the blue component of the text color.
 */
void TrickTextEffect::getColor(unsigned char * pR, unsigned char * pG, unsigned char * pB)
{
    if (mEnabled == 0)
        return;
    if ((Uint32)(mTrickState - Bailing) >= 2)
        return;
    if (mTrickState == BailComplete)
    {
        mTrickTime = 10;
    }
    int Pos = mTrickTime;
    int mul_r = 127;
    int rnum = Pos * mul_r;
    int divisor = 10;
    int rv = rnum / divisor;
    int mul_g = -78;
    int gnum = Pos * mul_g;
    int gv = gnum / divisor;
    int rbv = rv + 128;
    *pR = rbv;
    int gbv = gv + 128;
    *pG = gbv;
    *pB = gbv;
}

/**
 * Disable the effect once its bail animation has finished.
 *
 * Address:   0x8006C968
 * TrickTextEffect::handleComplete(void)
 *
 * @return Nonzero when the effect is disabled.
 */
int TrickTextEffect::handleComplete()
{
    if (mTrickState == BailComplete)
    {
        mEnabled = 0;
    }
    return (Uint32)mEnabled < 1;
}

/**
 * Begin the bail animation, which moves the font scale from its current value
 * to the steady size.
 *
 * Address:   0x8006C988
 * TrickTextEffect::Bail(void)
 */
void TrickTextEffect::Bail()
{
    mBailStartSize = mScale;
    mTrickState = Bailing;
    mTrickTime = 0;
}
