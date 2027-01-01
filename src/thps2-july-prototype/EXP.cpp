// Damage to the environment, and flat ripples that grow.

#include "TYPES.h"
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

/**
 * Shatter an item of the environment list whose model can be shattered, or else one of its
 * faces. Only a command of the level's triggers calls this, with ExpForceDamage and no face.
 *
 * @param pItem Environment item receiving the hit.
 * @param pFace Optional face to shatter when the whole model is not destructible.
 * @param Damage Damage applied to the item; ExpForceDamage forces a shatter.
 */
void Exp_HitEnvItem(Item *pItem, Uint32 *pFace, Sint32 Damage)
{
    Item *pScan;
    SModel *pModel;

    if (pItem == 0) return;
    for (pScan = EnviroList; pScan != 0; pScan = pScan->NextItem)
    {
        if (pScan == pItem) break;
    }
    if (pScan == 0) return;

    pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];

    if ((pModel->Flags & MODELFLAGS_SHATTERABLE) != 0)
    {
        // A mistake of the original: Flags has only 16 bits, so the life is always zero, and
        // no damage but ExpForceDamage shatters the item.
        Uint8 Life = pModel->Flags >> 16;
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

/**
 * Build a flat ripple, seed its segments, and randomize its start angle.
 *
 * @param Pos  Center of the ripple.
 * @param MaxRadius  Radius at which the ripple expires.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 * @param NumSegs  Number of ring segments.
 * @param GrowRate  Radius added on each frame.
 */
CFlatRipple::CFlatRipple(const CVector &Pos, Sint32 MaxRadius, Uint8 r, Uint8 g, Uint8 b, Sint32 NumSegs, Sint32 GrowRate) : CPolyLine(NumSegs)
{
    mPos = Pos;
    mMaxRadius = MaxRadius;
    mGrowRate = GrowRate;

    mStart = Pos;

    mR = r;
    mG = g;
    mB = b;

    for (Sint32 i = 0; i < mNumSegs; i++)
    {
        mSegs[i].r = r;
        mSegs[i].g = g;
        mSegs[i].b = b;
        mSegs[i].End = Pos;
    }

    mAngle = Rnd(FullTurn);
    SetSemiTransparent();
}

/** Destroy the ripple and release its inherited line-segment storage. */
CFlatRipple::~CFlatRipple()
{
}

/** Expand a flat ripple, fade its color, and rebuild its ring segments. */
void CFlatRipple::Move()
{
    mRadius += mGrowRate;

    if (mRadius >= mMaxRadius)
    {
        mRadius = mMaxRadius;
        Die();
    }

    Sint32 intensity = ((mMaxRadius - mRadius) << 8) / mMaxRadius;
    Sint32 a = mAngle;
    Sint32 angleStep = FullTurn / mNumSegs;
    mStart.vx = mPos.vx + (((mRadius * Cosine(a)) / ONE) << FRACBITS);
    mStart.vz = mPos.vz + (((mRadius * Sine(a)) / ONE) << FRACBITS);

    for (Sint32 i = 0; i < mNumSegs; i++)
    {
        mSegs[i].r = (mR * intensity) >> 8;
        mSegs[i].g = (mG * intensity) >> 8;
        mSegs[i].b = (mB * intensity) >> 8;
        a += angleStep;

        if (i == mNumSegs - 1)
        {
            // The last segment closes the ring.
            mSegs[i].End = mStart;
        }
        else
        {
            mSegs[i].End.vx = mPos.vx + (((mRadius * Cosine(a)) / ONE) << FRACBITS);
            mSegs[i].End.vz = mPos.vz + (((mRadius * Sine(a)) / ONE) << FRACBITS);
        }
    }
}
