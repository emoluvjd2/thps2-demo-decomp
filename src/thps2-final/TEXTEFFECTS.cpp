// TEXTEFFECTS.cpp -- Font text effects: the TextEffect base, falling text and trick text.

#include "TYPES.h"
#include "DBAPI.h"
#include "TEXTEFFECTS.h"
#include "MAIN.h"
#include "FRONT.h"
#include "FONTTOOLS.h"
#include "UTILS.h"
#include "M3DMATHS.h"

#include "IMAGE.h"
#include "ROTATESPRITE.h"
#include "SVIEWPORT.h"

/** Blood sprite shared by every falling text effect. */
Sprite2 *FallingTextEffect::mpBloodSprite = 0;

/** How falling text moves and bleeds. */
enum {
    /** Letters below this line have left the screen. */
    LANDING_Y = 270,
    /** Width of the strip that the blood of one letter is clipped to. */
    FRAMEWIDTH = 16,
    /** Gray of the blood, the updates until it fades, and what it then loses in each. */
    BLOOD_TRANS_START = 0x60,
    MIN_BLOOD_DELAY = 50,
    BLOOD_STEP = 3
};

/** Scale of the trick text where it starts to grow. */
enum { TRICK_START_SIZE = 960 };

/** Updates that each step of the trick text takes. */
enum { TRICK_GROW_TIME = 5, TRICK_SHRINK_TIME = 5, TRICK_STEADY_TIME = 30, TRICK_VANISH_TIME = 10, TRICK_BAIL_TIME = 10 };

/** Return the value at a step of an even change from A to B over a duration. */
static inline Sint32 Blend(Sint32 A, Sint32 B, Sint32 Pos, Sint32 Duration)
{
    return A + (B - A) * Pos / Duration;
}

/**
 * Construct a disabled text effect.
 */
TextEffect::TextEffect()
{
    mEnabled = 0;
    mStopsWithGame = 1;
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
void TextEffect::getColor(Uint8 *pR, Uint8 *pG, Uint8 *pB)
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
 * Characters stop falling at LANDING_Y, the bloody variant is picked at
 * random and the blood-sprite fade timer restarts.
 */
void FallingTextEffect::init()
{
    mEnabled = 1;
    for (Sint32 i = 0; i < FALLING_EFFECT_TABLE_SIZE; ++i)
    {
        mTextEffectInfo[i].waitTime = Rnd(30) + 15;
        mTextEffectInfo[i].bloodOffsetX = Rnd(48);
        mTextEffectInfo[i].bloodOffsetY = 0;
        mTextEffectInfo[i].bloodRotation = (Rnd(256) - 128) & AngleMask;
    }
    mOffscreenY = LANDING_Y;
    mBloody = Rnd(2) == 0;
    mFrameSize = 0;
}

/**
 * Count down every character's wait time and advance the blood-sprite fade timer.
 *
 * Nothing changes while the effect is disabled, or while the game is paused or
 * frozen for an effect that stops with it.
 */
void FallingTextEffect::update()
{
    if (!mEnabled || (mStopsWithGame && (GameFrozen || GamePaused))) return;

    for (Sint32 i = 0; i < FALLING_EFFECT_TABLE_SIZE; ++i)
        --mTextEffectInfo[i].waitTime;
    ++mFrameSize;
}

/**
 * Put blood behind a bloody character, clipped to the strip it has fallen through.
 *
 * Only characters of the bloody variant between the left and right edges of the
 * screen are handled. The panel is drawn from its last entry to its first, so
 * the box added after the sprite clips it: the character's column, FRAMEWIDTH
 * wide, from its undisplaced to its displaced Y, cut off at the right and lower
 * edges of the screen. The box added before the sprite ends the clipping.
 *
 * @param oldX  Fixed-point glyph X before the effect's displacement.
 * @param oldY  Fixed-point glyph Y before the effect's displacement.
 * @param ScreenY  Fixed-point glyph Y after the displacement.
 * @param index  Position of the character in the text.
 */
void FallingTextEffect::PostEffect(Sint32 oldX, Sint32 oldY, Sint32 ScreenY, Sint32 index)
{
    if (mEnabled == 0) return;

    if (mBloody == 1)
    {
        Sint32 clipX = oldX >> FRACBITS;
        Sint32 clipY = oldY >> FRACBITS;
        if (clipX + FRAMEWIDTH < 0 || clipX + FRAMEWIDTH > SCREENWIDTH + FRAMEWIDTH) return;

        SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);

        mpBloodSprite->Scale = 2 * ONE;
        mpBloodSprite->draw(clipX - mTextEffectInfo[index & FALLING_EFFECT_TABLE_MASK].bloodOffsetX,
                            clipY - mTextEffectInfo[index & FALLING_EFFECT_TABLE_MASK].bloodOffsetY,
                            mTextEffectInfo[index & FALLING_EFFECT_TABLE_MASK].bloodRotation);

        Sint32 clipW = FRAMEWIDTH;
        Sint32 clipH = (ScreenY - oldY) >> FRACBITS;
        if (clipX + clipW > SCREENWIDTH)
        {
            clipW -= clipX + clipW - SCREENWIDTH;
        }
        if (clipY + clipH > SCREENHEIGHT)
        {
            clipH -= clipY + clipH - SCREENHEIGHT;
        }
        SetClippingBox2(clipX, clipY, clipW, clipH, 0);
    }
}

/**
 * End the clipping of a text to a player's part of the screen. This is called
 * before the text is added, as the panel is drawn from its last entry to its first.
 */
void FallingTextEffect::RestoreClipRegion()
{
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
}

/**
 * Keep the text that was just added inside its player's part of the screen. Only
 * the upper player of the two modes that place one above the other needs it.
 *
 * @param viewport  Twice the viewport mode, plus the player's number.
 */
void FallingTextEffect::Clip(Sint32 viewport)
{
    switch (viewport)
    {
    case VIEWPORT_TOP_BOTTOM * 2 + 1: SetClippingBox2(0, 0, SCREENWIDTH, TopViewport.yB, 0); break;
    case VIEWPORT_CORNERS * 2 + 1: SetClippingBox2(0, 0, SCREENWIDTH, TopLeftViewport.yB, 0); break;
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
    if (mEnabled == 0) return;

    Sint32 gravityIdx = -mTextEffectInfo[mCharCount & FALLING_EFFECT_TABLE_MASK].waitTime;

    Sint32 gravShifted;
    if (mBloody == 1)
    {
        gravShifted = gravityIdx << 13;
    }
    else
    {
        gravShifted = (gravityIdx * gravityIdx) << FRACBITS;
    }

    // A character counts as falling until it reaches the off-screen line.
    if (mTextEffectInfo[mCharCount & FALLING_EFFECT_TABLE_MASK].waitTime >= 0)
    {
        mFallingCount++;
    }
    else
    {
        if (*pY + gravShifted < mOffscreenY << FRACBITS)
        {
            *pY += gravShifted;
            mFallingCount++;
        }
        else
        {
            *pY = mOffscreenY << FRACBITS;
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
void FallingTextEffect::getColor(Uint8 *pR, Uint8 *pG, Uint8 *pB)
{
    if (mEnabled != 0)
    {
        *pR = 255;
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
    mEnabled = mFallingCount != 0;
    return !mEnabled;
}

/**
 * Set the shared blood sprite's translucent tint, fading it out after a while.
 *
 * Only the bloody variant does anything. The tint is BLOOD_TRANS_START until the fade
 * timer passes MIN_BLOOD_DELAY, then drops by BLOOD_STEP per update to black.
 */
void FallingTextEffect::CalculateFade()
{
    if (mEnabled)
    {
        if (mBloody == 1)
        {
            mpBloodSprite->Transparent = true;
            mpBloodSprite->TransType = TransAdd;

            if (mFrameSize > MIN_BLOOD_DELAY)
            {
                Sint32 g = BLOOD_TRANS_START - BLOOD_STEP * (mFrameSize - MIN_BLOOD_DELAY);
                Sint32 r = g;
                Sint32 b = g;
                if (r < 0) r = 0;
                if (g < 0) g = 0;
                if (b < 0) b = 0;
                mpBloodSprite->R = r;
                mpBloodSprite->G = g;
                mpBloodSprite->B = b;
            }
            else
            {
                mpBloodSprite->R = BLOOD_TRANS_START;
                mpBloodSprite->G = BLOOD_TRANS_START;
                mpBloodSprite->B = BLOOD_TRANS_START;
            }
        }
    }
}

/**
 * Load the shared blood sprite from s2blood.bmp as a shaded rotating sprite in
 * 32-by-32 slices, keeping only the copy in VRAM.
 */
void FallingTextEffect::InitSprite()
{
    mpBloodSprite = new RotateSprite("s2blood.bmp", 1, 32, 32);
    mpBloodSprite->removeFromMemory();
    mpBloodSprite->Shaded = true;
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
    mTrickState = TRICK_STATE_NONE;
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
 * when its time is up: growing from TRICK_START_SIZE over 5 updates, to full
 * size with one player and to the steady size with more, settling to the steady
 * size over 5, holding for 30, then shrinking to nothing over 10. A bail goes
 * evenly from the scale at the moment of the bail to the steady size over 10. The
 * steady size is smaller with more than one player, except in HORSE. The
 * resulting scale is kept in mScale.
 *
 * @param pFont Font whose scale is animated by the current trick state.
 */
void TrickTextEffect::bind(Font *pFont)
{
    TextEffect::bind(pFont);
    if (mEnabled == 0) return;

    Sint32 Steady = TRICK_DEFAULT_SIZE;
    if (GNumberOfPlayers > 1 && GGame != GAME_HORSE) Steady = TRICK_DEFAULT_SIZE_2P;
    Sint32 Grown = Steady;
    if (GNumberOfPlayers == 1) Grown = ONE;

    switch (mTrickState)
    {
    case TRICK_STATE_BAIL:
        pFont->Scale = Blend(mBailStartSize, Steady, mTrickTime, TRICK_BAIL_TIME);
        if (mTrickTime == TRICK_BAIL_TIME)
        {
            mTrickTime = 0;
            mTrickState = TRICK_STATE_BAIL_DONE;
        }
        break;
    case TRICK_STATE_GROW:
        pFont->Scale = Blend(TRICK_START_SIZE, Grown, mTrickTime, TRICK_GROW_TIME);
        if (mTrickTime == TRICK_GROW_TIME)
        {
            mTrickTime = 0;
            mTrickState = TRICK_STATE_SHRINK;
        }
        break;
    case TRICK_STATE_SHRINK:
        pFont->Scale = Blend(Grown, Steady, mTrickTime, TRICK_SHRINK_TIME);
        if (mTrickTime == TRICK_SHRINK_TIME)
        {
            mTrickTime = 0;
            mTrickState = TRICK_STATE_STEADY;
        }
        break;
    case TRICK_STATE_STEADY:
        pFont->Scale = Steady;
        if (mTrickTime == TRICK_STEADY_TIME)
        {
            mTrickTime = 0;
            mTrickState = TRICK_STATE_VANISH;
        }
        break;
    case TRICK_STATE_VANISH:
        pFont->Scale = Blend(Steady, 0, mTrickTime, TRICK_VANISH_TIME);
        if (mTrickTime == TRICK_VANISH_TIME)
        {
            mTrickTime = 0;
            mTrickState = TRICK_STATE_DONE;
        }
        break;
    case TRICK_STATE_DONE: pFont->Scale = 0; break;
    case TRICK_STATE_NONE:
    default: break;
    }
    mScale = pFont->Scale;
}

/**
 * Enable the effect and start the trick text grow animation.
 */
void TrickTextEffect::init()
{
    mEnabled = 1;
    mTrickTime = 0;
    mTrickState = TRICK_STATE_GROW;
}

/**
 * Advance the animation timer. It stands still while the effect is disabled, or
 * while the game is paused or frozen for an effect that stops with it.
 */
void TrickTextEffect::update()
{
    if (mEnabled && (!mStopsWithGame || (!GameFrozen && !GamePaused)))
    {
        ++mTrickTime;
    }
}

/**
 * Fade bailed trick text from gray (128, 128, 128) to red (255, 50, 50) over the ten-update bail.
 *
 * Outside the bail states the color is left unchanged; once the bail is
 * complete the text stays fully red.
 *
 * @param pR Receives the red component of the text color.
 * @param pG Receives the green component of the text color.
 * @param pB Receives the blue component of the text color.
 */
void TrickTextEffect::getColor(Uint8 *pR, Uint8 *pG, Uint8 *pB)
{
    if (mEnabled == 0) return;
    if (mTrickState != TRICK_STATE_BAIL && mTrickState != TRICK_STATE_BAIL_DONE) return;
    if (mTrickState == TRICK_STATE_BAIL_DONE)
    {
        mTrickTime = TRICK_BAIL_TIME;
    }

    // Green and blue fade alike.
    Sint32 Red = Blend(128, 255, mTrickTime, TRICK_BAIL_TIME);
    Sint32 GreenBlue = Blend(128, 50, mTrickTime, TRICK_BAIL_TIME);
    *pR = Red;
    *pG = GreenBlue;
    *pB = GreenBlue;
}

/**
 * Disable the effect once its bail animation has finished.
 *
 * @return Nonzero when the effect is disabled.
 */
Sint32 TrickTextEffect::handleComplete()
{
    if (mTrickState == TRICK_STATE_BAIL_DONE)
    {
        mEnabled = 0;
    }
    return !mEnabled;
}

/**
 * Begin the bail animation, which moves the font scale from its current value
 * to the steady size.
 */
void TrickTextEffect::Bail()
{
    mBailStartSize = mScale;
    mTrickState = TRICK_STATE_BAIL;
    mTrickTime = 0;
}
