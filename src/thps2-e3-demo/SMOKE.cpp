// Smoke-jet construction, positioning, animation, and damage handling.

#include "TYPES.h"
#include "SMOKE.h"
#include "CBIT.h"
#include "CTEXTUREDRIBBON.h"
#include "CSMOKEJET.h"
#include "CBODY.h"
#include "MECHLIST.h"
#include "MAIN.h"
#include "BADDY.h"
#include "BIT.h"
#include "UTILS.h"
#include "RCOSSIN.h"
#include "CVECTOROPS.h"
#include "M3DCOLIJ.h"

struct Texture;

enum {
    /** The smoke hits bodies at their own size. */
    SMOKE_COLLISION_SCALE = 4096,
    /** Added to the damage of a jet that hurts baddies as well as skaters. */
    SMOKE_DAMAGES_BADDIES = 1000,
    /** Frames between two hits of a jet. */
    DAMAGEDELAY = 15,
    /** A jet that never ends is hidden further from the first skater than this. */
    SMOKE_CLIPDIST = 10000,
    /** Every point but the first gets a new width to grow to about once in this many frames. */
    SMOKE_WOBBLE_FRAMES = 16,
    /** Width of a jet where it starts, and how much wider its faint rim is. */
    MINWIDTH = 20,
    FWIDTH = 40,
    /** Random part of the width at the start, from which the widths of the other points follow. */
    SMOKE_START_WIDTH_RANGE = 60,
    /** Width of a point in 128ths of the width of the point before it. */
    SMOKE_WIDENING = 148,
    /** Brightness of the rim in 256ths of that of the middle. */
    SMOKE_RIM_BRIGHTNESS = 48,
    /** Part of a turn that the sway of a point goes on in a frame. */
    SMOKE_SWAY_SPEED = 80,
    /** All points but the first sway by the length of the jet divided by this. */
    SMOKE_SWAY_DIVISOR = 80
};

/**
 * Initialize a ten-point textured smoke ribbon: place its points along the
 * launch direction, start each point's horizontal and width wobble, and fade
 * both color banks toward the tip of the jet.
 *
 * @param BasePos World-space base of the jet.
 * @param Angles Direction used to place the ribbon points.
 * @param Length Jet length in whole world units.
 * @param Duration Ribbon lifetime.
 * @param Damage Damage amount; with SMOKE_DAMAGES_BADDIES added it is dealt to
 *        baddies as well.
 * @param r Red value at the base of the ribbon.
 * @param g Green value at the base of the ribbon.
 * @param b Blue value at the base of the ribbon.
 * @param ScrollSpeed Texture-scroll increment.
 * @param Checksum Texture checksum.
 */
CSmokeJet::CSmokeJet(const CVector &BasePos, const CSVector &Angles, Sint32 Length, Uint16 Duration, Sint32 Damage, Sint32 r, Sint32 g, Sint32 b, Uint8 ScrollSpeed,
                     Uint32 Checksum)
    : CTexturedRibbon(SMOKE_NUMPOINTS, 0)
{
    mAngles = Angles;
    mLength = Length;
    SetPos(BasePos);

    mLifetime = Duration;
    mDamage = Damage;
    if (mDamage >= SMOKE_DAMAGES_BADDIES)
    {
        mDamageBaddies = 1;
        mDamage = Damage - SMOKE_DAMAGES_BADDIES;
    }

    mScrollSpeed = ScrollSpeed;
    SetTexture(Checksum);

    for (Sint32 i = 0; i < SMOKE_NUMPOINTS; i++)
    {
        mOrgX[i] = mpPoints[i].Pos.vx;
        mPhase[i] = Rnd(FullTurn);
        mFreq[i] = SMOKE_SWAY_SPEED;

        mAmp[i] = i == 0 ? 0 : Length / SMOKE_SWAY_DIVISOR;

        mWidthWobble[i].TChange = Rnd(SMOKE_WOBBLE_FRAMES);
        if (i == 0)
        {
            mWidthWobble[0].TargetWidth = Rnd(SMOKE_START_WIDTH_RANGE) + MINWIDTH;
        }
        else
        {
            mWidthWobble[i].TargetWidth = mWidthWobble[i - 1].TargetWidth * SMOKE_WIDENING / 128;
        }

        Sint32 scaledr = (SMOKE_LAST_POINT - i) * r / SMOKE_LAST_POINT;
        Sint32 scaledg = (SMOKE_LAST_POINT - i) * g / SMOKE_LAST_POINT;
        Sint32 scaledb = (SMOKE_LAST_POINT - i) * b / SMOKE_LAST_POINT;

        mpPoints[i].Width = mWidthWobble[i].TargetWidth;
        mpPoints[i].WidthB = mpPoints[i].Width + FWIDTH;
        mpPoints[i].r = scaledr;
        mpPoints[i].g = scaledg;
        mpPoints[i].b = scaledb;

        scaledr = scaledr * SMOKE_RIM_BRIGHTNESS / 256;
        scaledg = scaledg * SMOKE_RIM_BRIGHTNESS / 256;
        scaledb = scaledb * SMOKE_RIM_BRIGHTNESS / 256;

        mpPoints[i].rB = scaledr;
        mpPoints[i].gB = scaledg;
        mpPoints[i].bB = scaledb;
    }
}

/**
 * Destroy a smoke jet.
 */
CSmokeJet::~CSmokeJet()
{
}

/**
 * Reposition all ribbon points from a base position and launch direction. The
 * places around which the points sway stay where they are.
 *
 * @param Pos World-space base position.
 */
void CSmokeJet::SetPos(const CVector &Pos)
{
    CVector Off;

    Utils_GetVecFromMagDir(Off, mLength, mAngles);
    Off /= SMOKE_LAST_POINT;
    CVector pos = Pos;

    for (Sint32 i = 0; i < SMOKE_NUMPOINTS; i++)
    {
        mpPoints[i].Pos = pos;
        pos += Off;
    }
}

/**
 * Advance smoke jet animation, lifetime, and collision-driven damage.  A
 * permanent jet is hidden while it is further than SMOKE_CLIPDIST from
 * the first skater.
 */
void CSmokeJet::Move()
{
    if (mLifetime == SMOKE_PERMANENT_LIFETIME)
    {
        Sint32 dx = (mpPoints[0].Pos.vx - MechList->mPos.vx) >> FRACBITS;
        if (dx < 0) dx = -dx;

        Sint32 dz = (mpPoints[0].Pos.vz - MechList->mPos.vz) >> FRACBITS;
        if (dz < 0) dz = -dz;

        Sint32 Dist;
        if (dx < dz)
        {
            Dist = dz + dx / 2;
        }
        else
        {
            Dist = dx + dz / 2;
        }

        if (Dist > SMOKE_CLIPDIST)
        {
            mDontDisplay = 1;
            return;
        }
    }
    else if (mLifetime == 0 || --mLifetime == 0)
    {
        Die();
    }

    mDontDisplay = 0;
    mU = Sine(TTime << 4) / 128;
    mV += mScrollSpeed;

    for (Sint32 i = 0; i < SMOKE_NUMPOINTS; i++)
    {
        mpPoints[i].Pos.vx = mOrgX[i] + (mAmp[i] * Sine(mFreq[i] * TTime + mPhase[i]) / ONE << FRACBITS);
    }

    mpPoints[0].Width = MINWIDTH;
    mpPoints[0].WidthB = MINWIDTH + FWIDTH;
    mWidthWobble[0].TargetWidth = Rnd(SMOKE_START_WIDTH_RANGE) + MINWIDTH;

    for (Sint32 i = 1; i < SMOKE_NUMPOINTS; i++)
    {
        mpPoints[i].Width += (mWidthWobble[i].TargetWidth - mpPoints[i].Width) / 8;
        mpPoints[i].WidthB = mpPoints[i].Width + FWIDTH;

        if ((TTime & (SMOKE_WOBBLE_FRAMES - 1)) == mWidthWobble[i].TChange)
        {
            mWidthWobble[i].TChange = Rnd(SMOKE_WOBBLE_FRAMES);
            mWidthWobble[i].TargetWidth = mWidthWobble[i - 1].TargetWidth * SMOKE_WIDENING / 128;
        }
    }

    if (mDamageTimer == 0 || --mDamageTimer == 0)
    {
        if (mDamage != 0)
        {
            CVector Start = mpPoints[0].Pos;
            CVector End = mpPoints[SMOKE_LAST_POINT].Pos;
            CVector Unit = End - Start;
            CVector dummy;

            Utils_CalcUnit(Unit, Unit);

            CBody *pBody = M3dColij_LineToSphere(Start, End, dummy, MechList, 0, SMOKE_COLLISION_SCALE);
            if (pBody != 0)
            {
                pBody->Hit(mDamage, Unit, 31);
                mDamageTimer = DAMAGEDELAY;
            }

            if (mDamageBaddies != 0)
            {
                CBody *pBody = M3dColij_LineToSphere(Start, End, dummy, BaddyList, 0, SMOKE_COLLISION_SCALE);
                if (pBody != 0)
                {
                    pBody->Hit(mDamage, Unit, 31);
                    mDamageTimer = DAMAGEDELAY;
                }
            }
        }
    }
}
