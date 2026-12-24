// TEXTEFFECTS.cpp -- Font text effects: the TextEffect base, falling text and trick text.

#include "TYPES.h"
#include "TEXTEFFECTS.h"
#include "MAIN.h"
#include "FRONT.h"
#include "FONTTOOLS.h"
#include "UTILS.h"

#include "IMAGE.h"
#include "ROTATESPRITE.h"

// Globals
/** Blood sprite shared by every falling text effect. */
Sprite2 *FallingTextEffect::mpBloodSprite = 0;

// Functions

/**
 * Construct a disabled text effect.
 */
TextEffect::TextEffect()
{
    mEnabled = 0;
}

/**
 * Destroy a text effect.
 */
TextEffect::~TextEffect()
{
}

/**
 * Make this the font's current text effect, if the effect is enabled.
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
 * @param pX Fixed-point screen X of the next character, which an effect may move.
 * @param pY Fixed-point screen Y of the next character, which an effect may move.
 */
void TextEffect::getScreenPos(Sint32 *pX, Sint32 *pY)
{
}

/**
 * Default color hook; base effects leave the color unchanged.
 *
 * @param pR Red component of the text color, which an effect may override.
 * @param pG Green component of the text color, which an effect may override.
 * @param pB Blue component of the text color, which an effect may override.
 */
void TextEffect::getColor(
    Uint8 *pR, Uint8 *pG, Uint8 *pB)
{
}

/**
 * Default post-effect hook; base effects draw nothing.
 */
void TextEffect::PostEffect(Sint32, Sint32, Sint32, Sint32)
{
}

/**
 * Disable a text effect.
 */
void TextEffect::disable()
{
    mEnabled = 0;
}

/**
 * Construct a disabled falling text effect in its ordinary, non-bloody variant.
 */
FallingTextEffect::FallingTextEffect()
{
    mBloody = 0;
}

/**
 * Destroy a falling text effect.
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
 * @param bloody 1 selects the bloody variant.
 */
void FallingTextEffect::SetBloodiness(Sint32 bloody)
{
    mBloody = bloody;
}

/**
 * Enable the effect with a random wait time, blood-sprite X offset and rotation
 * for each character.
 *
 * Characters stop falling at screen Y 270, the bloody variant is picked at
 * random and the blood-sprite fade timer restarts.
 */
void FallingTextEffect::init()
{
    mEnabled = 1;
    for (Sint32 i = 0; i < CharacterCount; ++i)
    {
        mTextEffectInfo[i].waitTime = Rnd(30) + 15;
        mTextEffectInfo[i].bloodOffsetX = Rnd(48);
        mTextEffectInfo[i].bloodOffsetY = 0;
        mTextEffectInfo[i].bloodRotation = (Rnd(256) - 128) & 0xFFF;
    }
    mOffscreenY = 270;
    mBloody = Rnd(2) == 0;
    mFrameSize = 0;
}

/**
 * Count down every character's wait time and advance the blood-sprite fade timer.
 *
 * Nothing changes while the effect is disabled or the game is paused or frozen.
 */
void FallingTextEffect::update()
{
    if (mEnabled && !GameFrozen && !GamePaused)
    {
        for (Sint32 i = 0; i < CharacterCount; ++i)
            --mTextEffectInfo[i].waitTime;
        ++mFrameSize;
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
 * @param oldX  Fixed-point glyph X before the effect's displacement.
 * @param oldY  Fixed-point glyph Y before the effect's displacement.
 * @param ScreenX  Fixed-point glyph X after the displacement (unused).
 * @param ScreenY  Fixed-point glyph Y after the displacement.
 */
void FallingTextEffect::PostEffect(Sint32 oldX, Sint32 oldY, Sint32 ScreenX, Sint32 ScreenY)
{
    if (mEnabled != 0)
    {
        if (mBloody == 1)
        {
            Sint32 clipX = oldX >> 12;
            Sint32 clipY = oldY >> 12;
            Sint32 x2 = clipX + 16;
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

                Sint32 clipW = 16;
                Sint32 clipH =
                    (ScreenY - oldY) >> FixedPointShift;
                if (x2 >= 513)
                {
                    clipW = 528 - x2;
                }
                Sint32 yh = clipY + clipH;
                if (yh >= 241)
                {
                    Sint32 hPlus = clipH + 240;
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
 * @param pX Fixed-point screen X of the character; not changed.
 * @param pY Fixed-point screen Y of the character, moved down and clamped at mOffscreenY.
 */
void FallingTextEffect::getScreenPos(Sint32 *pX, Sint32 *pY)
{
    if (mEnabled == 0)
        return;

    Sint32 gravity = -mTextEffectInfo[mCharCount & CharacterMask].waitTime;

    Sint32 gravShifted;
    if (mBloody == 1)
    {
        gravShifted = gravity << 13;
    }
    else
    {
        gravShifted = (gravity * gravity) << 12;
    }

    // A character counts as falling until it reaches the off-screen line.
    if (mTextEffectInfo[mCharCount & CharacterMask].waitTime >= 0)
    {
        mFallingCount++;
    }
    else
    {
        Sint32 newPos = *pY + gravShifted;
        Sint32 limit = mOffscreenY << 12;
        if (newPos < limit)
        {
            *pY = newPos;
            mFallingCount++;
        }
        else
        {
            *pY = limit;
        }
    }
    mCharCount++;
}

/**
 * Tint the text red (255, 50, 50) while the effect is enabled.
 *
 * @param pR Receives the red component of the text color.
 * @param pG Receives the green component of the text color.
 * @param pB Receives the blue component of the text color.
 */
void FallingTextEffect::getColor(Uint8 * pR, Uint8 * pG, Uint8 * pB)
{
    if (mEnabled != 0)
    {
        Sint32 red = 255;
        *pR = red;
        *pG = 50;
        *pB = 50;
    }
}

/**
 * Set the font scale used while this effect is bound.
 *
 * @param scale Fixed-point font scale.
 */
void FallingTextEffect::setScale(Sint32 scale)
{
    mScale = scale;
}

/**
 * Attach the effect to a font, apply its scale and restart the per-character counters.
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
 * @return Nonzero when no character drawn since the last bind is still falling.
 */
Sint32 FallingTextEffect::handleComplete()
{
    Sint32 active = (Uint32)mFallingCount > 0;
    mEnabled = active;
    return active ^ 1;
}

/**
 * Set the shared blood sprite's translucent tint, fading it out after fifty updates.
 *
 * Only the bloody variant does anything. The tint is grey 0x60 until the fade
 * timer passes 50, then drops by 3 per update to black.
 *
 * @param x  Unused.
 * @param y  Unused.
 * @param width  Unused.
 */
void FallingTextEffect::drawBloodyFrame(Sint32 x, Sint32 y, Sint32 width)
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
                Sint32 g = 96 - 3 * (mFrameSize - 50);
                Sint32 r = g;
                Sint32 b = g;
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
 */
void FallingTextEffect::InitSprite()
{
    RotateSprite *sprite = new RotateSprite("s2blood.bmp", 1, 32, 32);
    mpBloodSprite = sprite;
    sprite->Shaded = true;
}

/**
 * Delete the shared blood sprite, if it is loaded, and clear the pointer.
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
 */
TrickTextEffect::TrickTextEffect()
{
    mTrickState = Idle;
}

/**
 * Destroy a trick text effect.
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
 * @param pFont Font whose scale is animated by the current trick state.
 */
void TrickTextEffect::bind(Font *pFont)
{
    TextEffect::bind(pFont);
    if (mEnabled != 0)
    {
        Sint32 Steady = 3008;
        if (GNumberOfPlayers > 1)
            Steady = 2368;
        Sint32 Grown = Steady;
        if (GNumberOfPlayers == 1)
            Grown = 0x1000;

        switch (mTrickState)
        {
        case Bailing:
        {
            Sint32 A = mBailStartSize;
            Sint32 B = Steady;
            Sint32 Pos = mTrickTime;
            Sint32 Duration = 10;
            pFont->Scale = A + ((B - A) * Pos) / Duration;
            if (mTrickTime == Duration)
            {
                mTrickTime = 0;
                mTrickState = BailComplete;
            }
            break;
        }
        case Growing:
        {
            Sint32 B = Grown;
            Sint32 Pos = mTrickTime;
            Sint32 Duration = 5;
            pFont->Scale = 960 + ((B - 960) * Pos) / Duration;
            if (mTrickTime == Duration)
            {
                mTrickTime = 0;
                mTrickState = Settling;
            }
            break;
        }
        case Settling:
        {
            Sint32 A = Grown;
            Sint32 B = Steady;
            Sint32 Pos = mTrickTime;
            Sint32 Duration = 5;
            pFont->Scale = A + ((B - A) * Pos) / Duration;
            if (mTrickTime == Duration)
            {
                mTrickTime = 0;
                mTrickState = Holding;
            }
            break;
        }
        case Holding:
            pFont->Scale = Steady;
            if (mTrickTime == 30)
            {
                mTrickTime = 0;
                mTrickState = Shrinking;
            }
            break;
        case Shrinking:
        {
            Sint32 A = Steady;
            Sint32 Pos = mTrickTime;
            Sint32 Duration = 10;
            pFont->Scale = A + ((0 - A) * Pos) / Duration;
            if (mTrickTime == Duration)
            {
                mTrickTime = 0;
                mTrickState = Complete;
            }
            break;
        }
        case Complete:
            pFont->Scale = 0;
            break;
        case Idle:
        default:
            break;
        }
        mScale = pFont->Scale;
    }
}

/**
 * Enable the effect and start the trick text grow animation.
 */
void TrickTextEffect::init()
{
    mEnabled = 1;
    mTrickTime = 0;
    mTrickState = Growing;
}

/**
 * Advance the animation timer, unless the effect is disabled or the game is paused or frozen.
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
 * @param pR Receives the red component of the text color.
 * @param pG Receives the green component of the text color.
 * @param pB Receives the blue component of the text color.
 */
void TrickTextEffect::getColor(Uint8 * pR, Uint8 * pG, Uint8 * pB)
{
    if (mEnabled == 0)
        return;
    if (mTrickState != Bailing && mTrickState != BailComplete)
        return;
    if (mTrickState == BailComplete)
    {
        mTrickTime = 10;
    }
    Sint32 Pos = mTrickTime;
    Sint32 mul_r = 127;
    Sint32 rnum = Pos * mul_r;
    Sint32 divisor = 10;
    Sint32 rv = rnum / divisor;
    Sint32 mul_g = -78;
    Sint32 gnum = Pos * mul_g;
    Sint32 gv = gnum / divisor;
    Sint32 rbv = rv + 128;
    *pR = rbv;
    Sint32 gbv = gv + 128;
    *pG = gbv;
    *pB = gbv;
}

/**
 * Disable the effect once its bail animation has finished.
 *
 * @return Nonzero when the effect is disabled.
 */
Sint32 TrickTextEffect::handleComplete()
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
 */
void TrickTextEffect::Bail()
{
    mBailStartSize = mScale;
    mTrickState = Bailing;
    mTrickTime = 0;
}
