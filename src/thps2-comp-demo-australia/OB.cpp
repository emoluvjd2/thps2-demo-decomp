// OB.cpp -- Base game objects: CItem, CBody and CSuper, body lists, shadows,
// animation playback and interleaved AI

#include "TYPES.h"
#include "OB.h"
#include "M3D.h"
#include "ANIMFILE.h"

#include "globals.h"
#include "BIT.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CFRICTION.h"
#include "MAIN.h"
#include "PSXREGION.h"
#include "CITEM.h"
#include "CBIT.h"
#include "CQUADBIT.h"
#include "MEM.h"
#include "UTILS.h"
#include "ZEROVECTOR.h"
#include "CSUPER.h"
#include "SKATERANIMS.h"
#include "SPOOL.h"
#include <STRINGS.H>
#include "M3DDEFAULTLIGHT.h"
#include "GSKATER_STATE.h"
#include "CVECTOROPS.h"
#include "MECHLIST.h"
#include "CBRUCE.h"
#include "GPUCODES.h"
#include "ANGLE.h"
#include "TRIGNODE.h"
#include "SUSPENDDISTANCE.h"

/** The moving objects of the level that are active. */
CBody *EnvironmentalObjectList = 0;

/** The bodies that rest because no skater is near. */
CBody *SuspendedList = 0;

/** Shared zero vectors. */
CVector ZeroVector(0, 0, 0);
CSVector ZeroSVector(0, 0, 0);

/** Distance beyond which environmental objects may be suspended. */
Uint32 SuspendDistance = DEFAULT_SUSPEND_DISTANCE;

/**
 * Allocate storage for an item and zero it, rounded up to whole words.
 *
 * @param size  Number of bytes to allocate.
 * @return Newly allocated, zero-filled storage.
 */
void *CItem::operator new(Uint32 size) throw()
{
    void *pnew = Mem_New(size, SMALLHEAP, 1);
    Uint32 *p = (Uint32 *)pnew;
    for (Sint32 i = 0; i < (size + 3) / 4; i++)
        *p++ = 0;
    return pnew;
}

/**
 * Free an item's storage.
 *
 * @param p  Allocation to release.
 */
void CItem::operator delete(void *p)
{
    Mem_Delete(p);
}

/**
 * Initialize an item with the default scale and light.
 */
CItem::CItem()
{
    mScale.Set(ONE, ONE, ONE);
    mpLight = &M3d_DefaultLight;
}

/**
 * Destroy an item; the base owns no resources beyond its storage.
 */
CItem::~CItem()
{
}

/**
 * Look up the item's model region by name and select its first model.
 *
 * @param pName  Name of the model region.
 */
void CItem::InitItem(char *pName)
{
    mRegion = Spool_FindRegion(pName);
    mModel = 0;
}

/** The top byte of mStoredRGB tells about the color the item had before a flash. */
enum { FlashColorSaved = 1 << 24, FlashHadRGB = 1 << 25 };

/**
 * Flash the item's color.  With a positive length the item takes the color
 * at once and fades to neutral gray over that many frames, and the color it
 * had is saved to be restored when the flash ends.  With a negative length it
 * starts at neutral gray and fades toward the color, and has no color of its own
 * when the flash ends.  With zero it simply takes the color.
 *
 * @param frames  Flash length in frames; the sign selects the fade direction.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CItem::Flash(Sint32 frames, Uint8 r, Uint8 g, Uint8 b)
{
    if (frames == 0)
    {
        mFlashTimer = 0;
        mRGB = (b << 16) | (g << 8) | r;
        mFlags |= ITEMFLAGS_RGB;
        return;
    }

    if (frames < 0)
    {
        mFlashTimer = -frames;
        mFlash_dR = (r - 128) / mFlashTimer;
        mFlash_dG = (g - 128) / mFlashTimer;
        mFlash_dB = (b - 128) / mFlashTimer;
        mRGB = NeutralColor;
        mFlags |= ITEMFLAGS_RGB;
        return;
    }

    mFlashTimer = frames + 1;
    mFlash_dR = (128 - r) / frames;
    mFlash_dG = (128 - g) / frames;
    mFlash_dB = (128 - b) / frames;
    if ((mStoredRGB & FlashColorSaved) == 0)
    {
        mStoredRGB = (mRGB & RGBMask) | FlashColorSaved;
        if ((mFlags & ITEMFLAGS_RGB) != 0) mStoredRGB |= FlashHadRGB;
    }
    mRGB = (b << 16) | (g << 8) | r;
    mFlags |= ITEMFLAGS_RGB;
}

/**
 * Advances an active item flash and restores the saved color when it expires.
 */
void CItem::FlashUpdate()
{
    if (mFlashTimer != 0)
    {
        mFlashTimer--;

        Sint32 r = mRGB & 0xff;
        Sint32 g = (mRGB >> 8) & 0xff;
        Sint32 b = (mRGB >> 16) & 0xff;
        r += mFlash_dR;
        g += mFlash_dG;
        b += mFlash_dB;
        mRGB = ((b & 0xff) << 16) | ((g & 0xff) << 8) | (r & 0xff);

        mFlags |= ITEMFLAGS_RGB;
        if (mFlashTimer == 0)
        {
            if ((mStoredRGB & FlashHadRGB) == 0)
                mFlags &= ~ITEMFLAGS_RGB;
            else
                mFlags |= ITEMFLAGS_RGB;
            mRGB = mStoredRGB;
            mStoredRGB = 0;
        }
    }
}

/**
 * Initialize CBody's base item and physical defaults.
 */
CBody::CBody()
{
    mFric.Set(1, 1, 1);
    mAngFric.Set(1, 1, 1);
    // The value for the 30 frames a second of NTSC, converted to the 25 of PAL.
    mPushVal = 10 * 6 / 5;
    mNode = NO_NODE;
    mShadowScale = 50;
    mShadowThreshold = 300;
    mRMinor = 50;
    mCBodyFlags |= CBODY_RADIALSUSPENSION | CBODY_TARGETTABLE;
}

/**
 * Delete the body's shadow quad, if it has one.
 */
CBody::~CBody()
{
    delete mpShadow;
}

/**
 * Insert the body at the head of a doubly linked body list.
 *
 * @param ppList  Head pointer of the list.
 */
void CBody::AttachTo(CBody **ppList)
{
    mNextItem = *ppList;
    mPreviousItem = 0;
    *ppList = this;
    if (mNextItem) mNextItem->mPreviousItem = this;
}

/**
 * Unlink the body from a doubly linked body list.  A suspended body removed
 * from any list other than SuspendedList is first moved back to the list it
 * was suspended from.
 *
 * @param ppList  Head pointer of the list.
 */
void CBody::DeleteFrom(CBody **ppList)
{
    if ((mCBodyFlags & CBODY_SUSPENDED) != 0)
    {
        if (ppList != &SuspendedList)
        {
            UnSuspend();
        }
    }
    if (mNextItem) mNextItem->mPreviousItem = mPreviousItem;
    if (mPreviousItem) mPreviousItem->mNextItem = mNextItem;
    if (*ppList == this) *ppList = (CBody *)mNextItem;
}

/**
 * Read the body's position from packed object data, where it is three 32-bit
 * coordinates in whole units.
 *
 * @param p_info  Cursor into the packed object data.
 * @return Cursor immediately after the consumed position words.
 */
Sint16 *CBody::SquirtPos(Sint16 *p_info)
{
    Sint32 *pPos = (Sint32 *)p_info;
    mPos.vx = mTweenPos.vx = *pPos++ << FRACBITS;
    mPos.vy = mTweenPos.vy = *pPos++ << FRACBITS;
    mPos.vz = mTweenPos.vz = *pPos++ << FRACBITS;
    return (Sint16 *)pPos;
}

/**
 * Read the body's three angles from packed object data.
 *
 * @param p_info  Cursor into the packed object data.
 * @return Cursor immediately after the consumed angle words.
 */
Sint16 *CBody::SquirtAngles(Sint16 *p_info)
{
    mAngles.vx = *p_info++;
    mAngles.vy = *p_info++;
    mAngles.vz = *p_info++;
    return p_info;
}

/**
 * Suspend the body: delete its extra resources and move it from its list to
 * SuspendedList, remembering the list for UnSuspend.
 *
 * @param ppOriginalList  Head pointer of the list the body is on.
 */
void CBody::Suspend(CBody **ppOriginalList)
{
    DeleteStuff();
    mppOriginalList = ppOriginalList;
    DeleteFrom(ppOriginalList);
    AttachTo(&SuspendedList);
    mCBodyFlags |= CBODY_SUSPENDED;
}

/**
 * Move a suspended body from SuspendedList back to the list it was suspended
 * from.  Does nothing for a body that is not suspended.
 */
void CBody::UnSuspend()
{
    if (!(mCBodyFlags & CBODY_SUSPENDED)) return;

    DeleteFrom(&SuspendedList);
    AttachTo(mppOriginalList);
    mCBodyFlags &= ~CBODY_SUSPENDED;
}

/**
 * Turn the body's shadow on; UpdateShadow creates the shadow quad.
 */
void CBody::ShadowOn()
{
    mCBodyFlags |= CBODY_HASSHADOW;
}

/**
 * Turn the body's shadow off and delete its shadow quad.
 */
void CBody::KillShadow()
{
    mCBodyFlags &= ~CBODY_HASSHADOW;
    if (mpShadow)
    {
        delete mpShadow;
        mpShadow = 0;
    }
}

/**
 * Keep the body's shadow up to date.  While the shadow is on, a protected
 * semi-transparent quad with the "Shadow" texture is created if needed,
 * oriented at the shadow position and normal when the normal points up enough,
 * and made fainter as mShadowDist approaches mShadowThreshold.  With the
 * shadow off the quad is deleted.
 */
void CBody::UpdateShadow()
{
    if ((mCBodyFlags & CBODY_HASSHADOW) != 0)
    {
        SVECTOR up;

        if (mpShadow == 0)
        {
            UseCacheForBits = 0;
            mpShadow = new CQuadBit();
            UseCacheForBits = 1;
            mpShadow->SetTexture("Shadow", 0);
            mpShadow->FlagOn(SUBTRACTIVETRANS);
            mpShadow->SetSemiTransparent();
            mpShadow->SetFrigDeltaZ(32);
            mpShadow->mProtected = 1;
        }
        if (mShadowNormal.vy < -128)
        {
            up.vx = mShadowNormal.vx;
            up.vz = mShadowNormal.vz;
            up.vy = mShadowNormal.vy;
            mpShadow->OrientUsing(mShadowPos, up, mShadowScale, mShadowScale, 0);
        }
        Sint32 trans = ((mShadowThreshold - mShadowDist) * 128) / mShadowThreshold;
        if (trans < 0)
        {
            trans = 0;
        }
        trans /= 6;
        mpShadow->SetTransparency(trans);
    }
    else
    {
        KillShadow();
    }
}

/**
 * Mark the body dead, unless it already is.
 */
void CBody::Die()
{
    if (!IsDead())
    {
        mCBodyFlags |= CBODY_ZOMBIE;
    }
}

/**
 * Report whether the body has been marked dead.
 *
 * @return 1 when the dead flag is set, otherwise 0.
 */
Sint32 CBody::IsDead() const
{
    if (mCBodyFlags & CBODY_ZOMBIE) return 1;
    return 0;
}

/**
 * Accept a hit without reacting to it.
 *
 * @param Damage  Damage amount.
 * @param knock  Impact direction.
 * @param whathit  Kind of hit.
 * @return Always 1.
 */
Sint32 CBody::Hit(Sint32 Damage, const CVector &knock, Sint32 whathit)
{
    return 1;
}

/**
 * Initialize CSuper's body base and animation defaults.
 */
CSuper::CSuper()
{
    mExtraFlags = 0;
    mAnimSpeed = AnimationFrameUnit;
    mNumFrames = 1;
    mAnimFinished = 1;
    mUseAnimOrder = 0;
    mFlags |= ITEMFLAGS_ISSUPER;
}

/**
 * Free the pose, joint, decompressed-frame and calculation-order buffers.
 */
CSuper::~CSuper()
{
    if (mpPoseBuffer != 0)
    {
        Mem_Delete(mpPoseBuffer);
    }
    if (mpJoints != 0)
    {
        Mem_Delete(mpJoints);
    }
    if (mpDecompressedFrame != 0)
    {
        Mem_Delete(mpDecompressedFrame);
    }
    if (mpCalculationOrder != 0)
    {
        Mem_Delete(mpCalculationOrder);
    }
}

/**
 * Start playing an animation from one frame toward another. For an index that the
 * region does not have, SKATER_ANIM_FALLBACK is played; both frames are clamped
 * to the animation, and the playback direction follows from their order.
 *
 * @param anim  Animation index.
 * @param from  Initial frame, or END for the last one.
 * @param to  Target frame, or END for the last one.
 * @param to2  Frame to turn back toward on reaching the target, or 0 or less
 *             to finish there.
 */
void CSuper::RunAnim(Sint32 anim, Sint32 from, Sint32 to, Sint32 to2)
{
    mAnim = anim;
    if (mAnim >= PSXRegion[mRegion].pAnimFile[AnimFile_NumAnims]) mAnim = SKATER_ANIM_FALLBACK;

    mNumFrames = AnimFile_PlaybackFrames(PSXRegion[mRegion].pAnimFile, mAnim);
    if (from == END) from = mNumFrames - 1;
    if (to == END) to = mNumFrames - 1;

    if (from < 0) from = 0;
    if (to < 0) to = 0;
    if (from >= mNumFrames) from = mNumFrames - 1;
    if (to >= mNumFrames) to = mNumFrames - 1;

    mAnimMode = ANIM_RUNSTOP;
    mAnimDir = to > from ? 1 : to < from ? -1 : 0;

    mStartFrame = from;
    mFrame = from;
    mTargetFrame = to;
    mTargetFrame2 = to2;
    mFrameFrac = 0;
    mAnimFinished = (mFrame == mTargetFrame);
}

/**
 * Starts a cycled animation and caches the frame count from the active
 * region's animation table.
 *
 * @param anim  Animation index.
 * @param animdir  Initial playback direction.
 */
void CSuper::CycleAnim(Sint32 anim, Sint8 animdir)
{
    mAnim = anim;
    mNumFrames = AnimFile_PlaybackFrames(PSXRegion[mRegion].pAnimFile, mAnim);
    mAnimMode = CYCLE;
    mAnimDir = animdir;
    mFrame = 0;
    mFrameFrac = 0;
    mAnimFinished = 0;
}

/**
 * Advance the active animation by one step of mAnimSpeed scaled by TimeScale.
 * ANIM_RUNSTOP stops at the target, or goes back and forth between the two
 * targets when the second one is above 0. CYCLE loops through all frames
 * and ANIM_PAUSED keeps the current one. ANIM_PINGPONG follows the frame
 * clock between its two endpoints. ANIM_LOOP turns around at the target and
 * swaps the start and target frames.
 */
void CSuper::UpdateFrame()
{
    Sint32 AdjustedSpeed;
    Sint32 f;

    switch (mAnimMode)
    {
    case ANIM_RUNSTOP:
    case ANIM_PAUSED:
        if ((mAnimDir == 1 && mFrame >= mTargetFrame) || (mAnimDir == -1 && mFrame <= mTargetFrame))
        {
            if (mTargetFrame2 > 0)
            {
                Sint32 oldTarget = mTargetFrame;
                mTargetFrame = mTargetFrame2;
                mTargetFrame2 = oldTarget;
                mAnimDir = -mAnimDir;
            }
            else
            {
                mAnimFinished = 1;
            }
        }
        break;
    }

    AdjustedSpeed = (mAnimSpeed * TimeScale) >> TimeScaleShift;
    if (mAnimMode == ANIM_PAUSED || mAnimMode == ANIM_PINGPONG)
    {
        AdjustedSpeed = 0;
    }

    f = (mFrame << 16) | mFrameFrac;
    if (mAnimDir == 1)
    {
        f += AdjustedSpeed;
    }
    if (mAnimDir == -1)
    {
        f -= AdjustedSpeed;
    }
    mFrame = f >> 16;
    mFrameFrac = f;

    switch (mAnimMode)
    {
    case ANIM_RUNSTOP:
        if ((mAnimDir == 1 && mFrame >= mTargetFrame) || (mAnimDir == -1 && mFrame <= mTargetFrame))
        {
            mFrame = mTargetFrame;
        }
        break;

    case ANIM_LOOP:
        if ((mAnimDir == 1 && mFrame >= mTargetFrame) || (mAnimDir == -1 && mFrame <= mTargetFrame))
        {
            mFrame = mTargetFrame;
            mAnimDir = -mAnimDir;
            mTargetFrame = mStartFrame;
            mStartFrame = mFrame;
        }
        break;

    case ANIM_PINGPONG:
    {
        Sint32 dif = mPingPongEnd - mPingPongStart;
        if (dif > 0)
        {
            Sint32 x = ((XFrames - mPingPongFrame) / (2 * AnimationFrameUnit / mAnimSpeed)) % (dif * 2);
            if (x > dif)
            {
                x = dif * 2 - x;
            }
            mFrame = mPingPongStart + x;
        }
        else
        {
            dif = -dif;
            Sint32 x = ((XFrames - mPingPongFrame) / (2 * AnimationFrameUnit / mAnimSpeed)) % (dif * 2);
            if (x > dif)
            {
                x = dif * 2 - x;
            }
            mFrame = mPingPongStart - x;
        }
        break;
    }

    case CYCLE:
        if (mFrame >= mNumFrames)
        {
            mFrame = 0;
        }
        if (mFrame < 0)
        {
            mFrame = mNumFrames - 1;
        }
        break;
    }
}

/**
 * Map one model part to an animation part and make the object use its
 * animation order.
 *
 * @param modelId  Index of the part in the model hierarchy.
 * @param animOrder  Index of the same-named part in the animation hierarchy.
 */
void CSuper::SetAnimOrder(Uint8 modelId, Uint8 animOrder)
{
    mAnimOrder[modelId] = animOrder;
    mUseAnimOrder = 1;
}

/**
 * Build the animation-order table: each model part is mapped, with
 * SetAnimOrder, to the first animation part of the same name.
 *
 * @param pAnimHierarchy  Animation hierarchy names.
 * @param animPartCount  Number of animation hierarchy names.
 * @param pModelHierarchy  Model hierarchy names.
 * @param modelPartCount  Number of model hierarchy names.
 */
void CSuper::CalculateAnimOrder(char **pAnimHierarchy, Sint32 animPartCount, char **pModelHierarchy, Sint32 modelPartCount)
{
    for (Sint32 i = 0; i < modelPartCount; i++)
    {
        for (Sint32 j = 0; j < animPartCount; j++)
        {
            if (strcmp(pModelHierarchy[i], pAnimHierarchy[j]) == 0)
            {
                SetAnimOrder(i, j);
                break;
            }
        }
    }
}

/**
 * Run the body's per-frame update and its AI, advancing its animation first
 * when it has one.  A body whose mAIFrequency is 2 or more runs AI only once
 * every mAIFrequency frames, starting from where its previous AI step left
 * it, and on the frames in between moves its position and angles evenly
 * toward the result.
 */
void CBody::InterleaveAI()
{
    if ((mFlags & ITEMFLAGS_ISSUPER) != 0)
    {
        ((CSuper *)this)->UpdateFrame();
        EveryFrame();
        if (mAIFrequency < 2)
        {
            ((CSuper *)this)->StoreNewFrame();
            AI();
            ((CSuper *)this)->StoreOldFrameAnim();
            return;
        }
    }
    else
    {
        EveryFrame();
        if (mAIFrequency < 2)
        {
            AI();
            return;
        }
    }

    mAICount++;
    if (mAICount >= mAIFrequency)
    {
        mAICount = 0;
        mPos = mNewPos;
        mOldPos = mPos;
        mAngles = mNewAngles;
        mOldAngles = mAngles;

        if ((mFlags & ITEMFLAGS_ISSUPER) != 0)
        {
            ((CSuper *)this)->StoreNewFrame();
            AI();
            ((CSuper *)this)->StoreOldFrameAnim();
        }
        else
        {
            AI();
        }

        mNewPos = mPos;
        mPos = mOldPos;
        mDPos = (mNewPos - mOldPos) / mAIFrequency;

        mNewAngles = mAngles;
        mAngles = mOldAngles;
        mDAngles = mNewAngles - mOldAngles;

        if (mDAngles.vx < -HalfTurn) mDAngles.vx += FullTurn;
        if (mDAngles.vx > HalfTurn) mDAngles.vx -= FullTurn;
        if (mDAngles.vy < -HalfTurn) mDAngles.vy += FullTurn;
        if (mDAngles.vy > HalfTurn) mDAngles.vy -= FullTurn;
        if (mDAngles.vz < -HalfTurn) mDAngles.vz += FullTurn;
        if (mDAngles.vz > HalfTurn) mDAngles.vz -= FullTurn;

        mDAngles /= mAIFrequency;
        return;
    }

    mPos += mDPos;
    mAngles += mDAngles;
    mAngles.Mask();
}

/**
 * Clear every input flag except INPUT_SIGNAL on each body in a list.
 *
 * @param pBody  First body in the list, or null.
 */
void Ob_ClearInputFlags(CBody *pBody)
{
    CBody *pNext;
    if (pBody) pNext = (CBody *)pBody->mNextItem;
    while (pBody)
    {
        pBody->mInputFlags &= CBody::INPUT_SIGNAL;
        pBody = pNext;
        if (pBody) pNext = (CBody *)pBody->mNextItem;
    }
}

/**
 * Update every body in a list.  Each body advances its color flash; a dead
 * body is marked on one pass and deleted on the next.  For a live body the
 * distance to the nearer skater is recorded, then a suspendable body farther
 * away than SuspendDistance is suspended, and any other body runs InterleaveAI
 * and updates its shadow when the shadow is on.
 *
 * @param ppBody  Head pointer of the list; suspended bodies are removed from it.
 */
void Ob_AI(CBody **ppBody)
{
    CBody *pBody = *ppBody;

    while (pBody)
    {
        CBody *pNext = (CBody *)pBody->mNextItem;

        if (pBody->mFlashTimer != 0)
        {
            pBody->FlashUpdate();
        }

        if (pBody->mCBodyFlags & CBody::CBODY_ZOMBIE)
        {
            if (pBody->mCBodyFlags & CBody::CBODY_TIMETODIE)
            {
                delete pBody;
            }
            else
            {
                pBody->mCBodyFlags |= CBody::CBODY_TIMETODIE;
            }
        }
        else
        {
            Uint32 dist = Utils_CrapDist(GSkater[0]->mPos, pBody->mPos);

            if (GNumberOfPlayers == 2)
            {
                Uint32 dist2 = Utils_CrapDist(GSkater[1]->mPos, pBody->mPos);
                if (dist2 < dist)
                {
                    dist = dist2;
                }
            }

            pBody->mPlayerDist = dist;
            if ((pBody->mCBodyFlags & CBody::CBODY_RADIALSUSPENSION) != 0 && dist > SuspendDistance)
            {
                pBody->Suspend(ppBody);
            }
            else
            {
                pBody->InterleaveAI();
                if ((pBody->mCBodyFlags & CBody::CBODY_HASSHADOW) != 0)
                {
                    pBody->UpdateShadow();
                }
            }
        }

        pBody = pNext;
    }
}

/**
 * Run AI for every body in a list without the distance, flash, shadow and
 * interleave handling Ob_AI performs. A dead body is marked on one pass and
 * deleted on the next.
 *
 * @param ppBody  List head pointer to process.
 */
void Ob_QuickAI(CBody **ppBody)
{
    CBody *pBody = *ppBody;
    CBody *pNext;

    if (pBody) pNext = (CBody *)pBody->mNextItem;
    while (pBody)
    {
        if (pBody->mCBodyFlags & CBody::CBODY_ZOMBIE)
        {
            if (pBody->mCBodyFlags & CBody::CBODY_TIMETODIE)
            {
                delete pBody;
            }
            else
            {
                pBody->mCBodyFlags |= CBody::CBODY_TIMETODIE;
            }
        }
        else
        {
            pBody->AI();
        }

        pBody = pNext;
        if (pBody) pNext = (CBody *)pBody->mNextItem;
    }
}

/**
 * Restore nearby suspended bodies to the lists they were suspended from.
 * Each suspended body that allows distance-based suspension is reactivated
 * once it is within SuspendDistance of a skater (either skater in a
 * two-player game).
 */
void Ob_MaybeUnSuspendOrCull(void)
{
    CBody *pBody = SuspendedList;
    CBody *pNext;
    if (pBody) pNext = (CBody *)pBody->mNextItem;
    while (pBody)
    {
        if ((pBody->mCBodyFlags & CBody::CBODY_RADIALSUSPENSION) != 0)
        {
            Uint32 dist = Utils_CrapDist(MechList->mPos, pBody->mPos);
            if (GNumberOfPlayers == 2)
            {
                Uint32 dist2 = Utils_CrapDist(MechList->mNextItem->mPos, pBody->mPos);
                if (dist2 < dist)
                {
                    dist = dist2;
                }
            }
            if (SuspendDistance >= dist)
            {
                pBody->UnSuspend();
            }
        }
        pBody = pNext;
        if (pBody) pNext = (CBody *)pBody->mNextItem;
    }
}
