// Environmental explosion damage and expanding flat-ripple effects.

#include "EXP.h"

#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "SMODEL.h"

#include "ENVIROLIST.h"

#include "CBIT.h"
#include "CFLATRIPPLE.h"
#include "RCOSSIN.h"
#include "BIT.h"
#include "PSXREGION.h"
#include "SHATTER.h"
#include "UTILS.h"

enum ExpRippleConstant {
    ExpModelDestructible = 2,
    ExpAngleMask = 0xFFF,
    ExpFullTurn = 0x1000,
    ExpForceDamage = 0xFFFF
};

// Functions

/**
 * Confirm an item belongs to EnviroList, then shatter its face or full model.
 *
 * @param pItem Environment item receiving the hit.
 * @param pFace Optional face to shatter when the whole model is not destructible.
 * @param Damage Damage applied to the item; ExpForceDamage forces a shatter.
 */
void Exp_HitEnvItem(Item *pItem, unsigned int *pFace, int Damage)
{
    Item *pScan;
    SModel *pModel;

    if (pItem == 0) return;
    pScan = EnviroList;
    if (pScan == 0) return;
loop_search:
    if (pScan == pItem) goto found;
    pScan = pScan->NextItem;
    if (pScan != 0) goto loop_search;
found:
    if (pScan == 0) return;

    {
        pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];

        if ((pModel->Flags & ExpModelDestructible) != 0)
        {
            unsigned char Life;

            // The life value is the high word of the model flags; SModel::Flags
            // is only 16 bits wide, so it is always zero.
            Life = pModel->Flags >> 16;
            if (Life != 0 || Damage == ExpForceDamage)
            {
                if (Damage < Life) return;
                Shatter_Item(pItem, 1, 1);
            }
            return;
        }
        if (pFace == 0) return;
        Shatter_Face(pItem, pFace, 1, 1, 1, 1, 1);
    }
    return;
}

/**
 * Build a flat ripple, seed its segments, and randomize its start angle.
 *
 * @param Pos  Centre of the ripple.
 * @param MaxRadius  Radius at which the ripple expires.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 * @param NumSegs  Number of ring segments.
 * @param GrowRate  Radius added on each update.
 */
CFlatRipple::CFlatRipple(
    const CVector &Pos, int MaxRadius,
    unsigned char r, unsigned char g, unsigned char b,
    int NumSegs, int GrowRate)
    : CPolyLine(NumSegs)
{
    int i;

    mPos = Pos;
    mMaxRadius = MaxRadius;
    mGrowRate = GrowRate;

    mStart = Pos;

    mR = r;
    mG = g;
    mB = b;

    i = 0;
    if (0 < mNumSegs)
    {
        do
        {
            mSegs[i].r = r;
            mSegs[i].g = g;
            mSegs[i].b = b;
            mSegs[i].End = Pos;

            i++;
        } while (i < mNumSegs);
    }

    mAngle = Rnd(ExpFullTurn);
    SetSemiTransparent();
}

/** Destroy the ripple and release its inherited line-segment storage. */
CFlatRipple::~CFlatRipple()
{
}

/** Expand a flat ripple, fade its colour, and rebuild its ring segments. */
void CFlatRipple::Move()
{
    mRadius += mGrowRate;

    if (mRadius >= mMaxRadius)
    {
        mRadius = mMaxRadius;
        Die();
    }

    int intensity = ((mMaxRadius - mRadius) << 8) / mMaxRadius;
    int a = mAngle;
    const SSinCos *initialTrig = &SinCosTable[a & ExpAngleMask];
    int angleStep = ExpFullTurn / mNumSegs;
    mStart.vx =
        mPos.vx +
        (((mRadius * initialTrig->Cos) / ExpFullTurn) << 12);

    int i = 0;
    mStart.vz =
        mPos.vz +
        (((mRadius * initialTrig->Sin) / ExpFullTurn) << 12);

    if (mNumSegs <= 0)
        return;

    do
    {
        mSegs[i].r = (mR * intensity) >> 8;
        mSegs[i].g = (mG * intensity) >> 8;
        mSegs[i].b = (mB * intensity) >> 8;
        a += angleStep;

        if (i == mNumSegs - 1)
        {
            mSegs[i].End = mStart;
        }
        else
        {
            const SSinCos *loopTrig = &SinCosTable[a & ExpAngleMask];
            mSegs[i].End.vx =
                mPos.vx +
                (((mRadius * loopTrig->Cos) / ExpFullTurn) << 12);

            mSegs[i].End.vz =
                mPos.vz +
                (((mRadius * loopTrig->Sin) / ExpFullTurn) << 12);
        }

        i++;
    } while (i < mNumSegs);

    return;
}
