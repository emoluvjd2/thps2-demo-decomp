// Smoke-jet construction, positioning, animation, and damage handling.

#include "SMOKE.h"
#include "CBIT.h"
#include "CSPECIALDISPLAY.h"
#include "SRIBBONPOINT.h"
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

enum
{
    SMOKE_ANGLE_COUNT = 4096,
    SMOKE_ANGLE_MASK = SMOKE_ANGLE_COUNT - 1,
    SMOKE_COLLISION_SCALE = 4096,
};

/** Sine of a smoke angle from the shared sine/cosine table. */
#define Smoke_Sine(angle) \
    (SinCosTable[(angle) & SMOKE_ANGLE_MASK].Sin)

// Functions

/**
 * Initialize a ten-point textured smoke ribbon: place its points along the
 * launch direction, start each point's horizontal and width wobble, and fade
 * both color banks toward the tip of the jet.
 *
 * Address:   0x800256FC
 * CSmokeJet::CSmokeJet(const CVector &, const CSVector &, int,
 *            unsigned short, int, int, int, int, unsigned char, unsigned int)
 *
 * @param BasePos World-space base of the jet.
 * @param Angles Direction used to place the ribbon points.
 * @param Length Jet length in fixed-point world units.
 * @param Duration Ribbon lifetime.
 * @param Damage Damage amount; a value of 1000 or more also damages baddies,
 *        and the amount over 1000 is the damage dealt.
 * @param r Red value at the base of the ribbon.
 * @param g Green value at the base of the ribbon.
 * @param b Blue value at the base of the ribbon.
 * @param ScrollSpeed Texture-scroll increment.
 * @param Checksum Texture checksum.
 */
CSmokeJet::CSmokeJet(
    const CVector &BasePos,
    const CSVector &Angles,
    int Length,
    unsigned short Duration,
    int Damage,
    int r,
    int g,
    int b,
    unsigned char ScrollSpeed,
    unsigned int Checksum)
    : CTexturedRibbon(SMOKE_POINT_COUNT, 0)
{
    mAngles = Angles;
    mLength = Length;
    SetPos(BasePos);

    mLifetime = Duration;
    mDamage = Damage;
    if (mDamage >= 1000) {
        mDamageBaddies = 1;
        mDamage = Damage - 1000;
    }

    mScrollSpeed = ScrollSpeed;
    SetTexture(Checksum);

    {
        int i;

        for (i = 0; i < SMOKE_POINT_COUNT; i++) {
            int scaledr;
            int scaledg;
            int scaledb;
            int *amp;

            amp = &mAmp[i];
            mOrgX[i] = mpPoints[i].Pos.vx;
            mPhase[i] = Rnd(SMOKE_ANGLE_COUNT);
            mFreq[i] = 80;

            if (i != 0) {
                *amp = Length / 80;
            } else {
                *amp = 0;
            }

            mWidthWobble[i].TChange = Rnd(16);
            if (i == 0) {
                mWidthWobble[0].TargetWidth = Rnd(60) + 20;
            } else {
                mWidthWobble[i].TargetWidth =
                    mWidthWobble[i - 1].TargetWidth * 148 / 128;
            }

            scaledr = (SMOKE_LAST_POINT - i) * r / SMOKE_LAST_POINT;
            scaledg = (SMOKE_LAST_POINT - i) * g / SMOKE_LAST_POINT;
            scaledb = (SMOKE_LAST_POINT - i) * b / SMOKE_LAST_POINT;

            mpPoints[i].Width = mWidthWobble[i].TargetWidth;
            mpPoints[i].WidthB = mpPoints[i].Width + 40;
            mpPoints[i].r = scaledr;
            mpPoints[i].g = scaledg;
            mpPoints[i].b = scaledb;

            scaledr = scaledr * 48 / 256;
            scaledg = scaledg * 48 / 256;
            scaledb = scaledb * 48 / 256;

            mpPoints[i].rB = scaledr;
            mpPoints[i].gB = scaledg;
            mpPoints[i].bB = scaledb;
        }
    }
}

/**
 * Destroy a smoke jet.
 *
 * Address:   0x80025A60
 * CSmokeJet::~CSmokeJet()
 */
CSmokeJet::~CSmokeJet()
{
}

/**
 * Reposition all ribbon points from a base position and launch direction.
 *
 * Address:   0x80025AB4
 * CSmokeJet::SetPos(const CVector &)
 *
 * @param Pos World-space base position.
 */
void CSmokeJet::SetPos(const CVector &Pos)
{
    CVector Off;
    CVector pos;

    Utils_GetVecFromMagDir(Off, mLength, mAngles);
    Off /= SMOKE_LAST_POINT;
    pos = Pos;

    for (int i = 0; i < SMOKE_POINT_COUNT; i++)
    {
        mpPoints[i].Pos = pos;
        pos += Off;
    }
}

/**
 * Advance smoke jet animation, lifetime, and collision-driven damage.  A
 * permanent jet is hidden while it is more than 10000 units from the first
 * skater.
 *
 * Address:   0x80025B74
 * CSmokeJet::Move(void)
 */
void CSmokeJet::Move()
{
    if (mLifetime ==
        SMOKE_PERMANENT_LIFETIME) {
        int dx = (mpPoints[0].Pos.vx -
                  MechList->mPos.vx) >> 12;
        if (dx < 0) dx = -dx;

        int dz = (mpPoints[0].Pos.vz -
                  MechList->mPos.vz) >> 12;
        if (dz < 0) dz = -dz;

        int Dist;
        if (dx < dz) {
            Dist = dz + dx / 2;
        } else {
            Dist = dx + dz / 2;
        }

        if (Dist > 10000) {
            mDontDisplay = 1;
            return;
        }
    } else if (mLifetime == 0 ||
               --mLifetime == 0) {
        Die();
    }

    mDontDisplay = 0;
    mU =
        Smoke_Sine(TTime << 4) / 128;
    mV += mScrollSpeed;

    for (int i = 0; i < SMOKE_POINT_COUNT; i++) {
        mpPoints[i].Pos.vx =
            mOrgX[i] +
            ((mAmp[i] *
              Smoke_Sine(mFreq[i] * TTime + mPhase[i])) /
             SMOKE_ANGLE_COUNT << 12);
    }

    mpPoints[0].Width = 20;
    mpPoints[0].WidthB = 60;
    mWidthWobble[0].TargetWidth = Rnd(60) + 20;

    for (int i = 1; i < 10; i++) {
        mpPoints[i].Width +=
            (mWidthWobble[i].TargetWidth -
             mpPoints[i].Width) / 8;
        mpPoints[i].WidthB =
            mpPoints[i].Width + 40;

        if ((TTime & 0xf) == mWidthWobble[i].TChange) {
            mWidthWobble[i].TChange = Rnd(16);
            mWidthWobble[i].TargetWidth =
                mWidthWobble[i - 1].TargetWidth * 148 / 128;
        }
    }

    if ((mDamageTimer == 0 || --mDamageTimer == 0) &&
        mDamage) {
        CVector Start = mpPoints[0].Pos;
        CVector End = mpPoints[SMOKE_LAST_POINT].Pos;
        CVector Unit = End - Start;
        CVector dummy;

        Utils_CalcUnit(Unit, Unit);

        CBody *pBody = M3dColij_LineToSphere(
            Start, End, dummy, MechList, 0, SMOKE_COLLISION_SCALE);
        if (pBody != 0) {
            pBody->Hit(mDamage, Unit, 31);
            mDamageTimer = 15;
        }

        if (mDamageBaddies != 0) {
            CBody *pBody = M3dColij_LineToSphere(
                Start, End, dummy, BaddyList, 0, SMOKE_COLLISION_SCALE);
            if (pBody != 0) {
                pBody->Hit(mDamage, Unit, 31);
                mDamageTimer = 15;
            }
        }
    }
}
