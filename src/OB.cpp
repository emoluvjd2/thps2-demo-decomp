// OB.cpp -- Base game objects: CItem, CBody and CSuper, body lists, shadows,
// animation playback and interleaved AI
// Object: OB.CPP, text 0x800441BC-0x80045704

#include "OB.h"
#include "M3D.h"
#include "ANIMFILE.h"

#include "globals.h"
#include "MODELJOINTS.h"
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
#include "SPOOL.h"
#include <STRINGS.H>
#include "M3DDEFAULTLIGHT.h"
#include "GSKATER_STATE.h"
#include "CVECTOROPS.h"
#include "MECHLIST.h"

// Forward declarations
struct CBody;
struct CSuper;
struct EditorOutModel;
struct EditorInModel;
struct LevelGenerator;
struct CBruce;
struct CBaddy;
struct SModel;
struct SHook;
struct CPowerUp;
struct SLight;

// Globals

// Externals

// Globals

/** Active and suspended environmental-object list heads. */
CBody *EnvironmentalObjectList = 0;
CBody *SuspendedList = 0;

/** Shared zero vectors. */
CVector ZeroVector(0, 0, 0);
CSVector ZeroSVector(0, 0, 0);

/** Distance beyond which environmental objects may be suspended. */
unsigned int SuspendDistance = 13000;

// Functions

/**
 * Allocate storage for an item and zero it, rounded up to whole words.
 *
 * Address: 0x800441BC
 *
 * @param size  Number of bytes to allocate.
 * @return Newly allocated, zero-filled storage.
 */
void *CItem::operator new(unsigned int size) throw()
{
    void *pnew = Mem_New(size, 0, 1);
    unsigned int *p = (unsigned int *)pnew;
    unsigned int words = (size + 3) >> 2;
    int i = 0;
    while (i < words) {
        *p = 0;
        i++;
        p++;
    }
    return pnew;
}

/**
 * Free an item's storage.
 *
 * Address:   0x80044218
 * CItem::operator delete(void *)
 *
 * @param p  Allocation to release.
 */
void CItem::operator delete(void *p)
{
    Mem_Delete(p);
}

/**
 * Initialize an item with the default scale and light.
 *
 * Address: 0x80044238
 */
CItem::CItem()
{
    CSVector *scale = &mScale;
    scale->vx = 0x1000;
    scale->vy = 0x1000;
    scale->vz = 0x1000;
    mpLight = &M3d_DefaultLight;
}

/**
 * Destroy an item; the base owns no resources beyond its storage.
 *
 * Address:   0x80044268
 * CItem::~CItem()
 */
CItem::~CItem()
{
}

/**
 * Look up the item's model region by name and select its first model.
 *
 * Address: 0x80044298
 *
 * @param pName  Name of the model region.
 */
void CItem::InitItem(char *pName)
{
    mRegion = Spool_FindRegion(pName);
    mModel = 0;
}

/** The top byte of mStoredRGB tracks the colour override before a flash. */
enum {
    FlashColorSaved = 1 << 24,
    FlashHadRGB = 1 << 25
};

/**
 * Flash the item's colour.  With a positive length the item takes the colour
 * at once and fades to neutral grey over that many frames, and the colour it
 * had is saved to be restored when the flash ends.  With a negative length it
 * starts at neutral grey and fades toward the colour.  With zero it simply
 * takes the colour.
 *
 * Address:   0x800442C8
 * CItem::Flash(int, unsigned char, unsigned char, unsigned char)
 *
 * @param frames  Flash length in frames; the sign selects the fade direction.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CItem::Flash(int frames, unsigned char r, unsigned char g, unsigned char b)
{
    if (frames == 0)
    {
        mFlashTimer = 0;
        mRGB = (b << 16) | (g << 8) | r;
        mFlags |= M3dItem_UseRGB;
        return;
    }

    if (frames < 0)
    {
        mFlashTimer = -frames;
        mFlash_dR = (r - 128) / mFlashTimer;
        mFlash_dG = (g - 128) / mFlashTimer;
        mFlash_dB = (b - 128) / mFlashTimer;
        mRGB = 0x808080;
        mFlags |= M3dItem_UseRGB;
        return;
    }

    mFlashTimer = frames + 1;
    mFlash_dR = (128 - r) / frames;
    mFlash_dG = (128 - g) / frames;
    mFlash_dB = (128 - b) / frames;
    if ((mStoredRGB & FlashColorSaved) == 0)
    {
        const unsigned int saved = (mRGB & 0xffffff) | FlashColorSaved;
        mStoredRGB = saved;
        if ((mFlags & M3dItem_UseRGB) != 0)
        {
            mStoredRGB = saved | FlashHadRGB;
        }
    }
    mRGB = (b << 16) | (g << 8) | r;
    mFlags |= M3dItem_UseRGB;
}

/**
 * Advances an active item flash and restores the saved color when it expires.
 *
 * Address:   0x80044408
 * CItem::FlashUpdate(void)
 */
void CItem::FlashUpdate()
{
    if (mFlashTimer != 0)
    {
        mFlashTimer--;

        unsigned int color = mRGB;
        int r = color & 0xff;
        int g = (color >> 8) & 0xff;
        int b = (color >> 16) & 0xff;
        r += mFlash_dR;
        g += mFlash_dG;
        b += mFlash_dB;
        mRGB = ((b & 0xff) << 16) | ((g & 0xff) << 8) | (r & 0xff);

        mFlags |= M3dItem_UseRGB;
        if (mFlashTimer == 0)
        {
            if ((mStoredRGB & FlashHadRGB) == 0)
                mFlags &= ~M3dItem_UseRGB;
            else
                mFlags |= M3dItem_UseRGB;
            mRGB = mStoredRGB;
            mStoredRGB = 0;
        }
    }
}

/**
 * Initialize CBody's base item and physical defaults.
 *
 * Address:   0x800444B4
 * CBody::(void)
 */
CBody::CBody() {
    mFric.Set(1, 1, 1);
    mAngFric.Set(1, 1, 1);
    mPushVal = 10;
    mNode = 0xFFFF;
    mShadowScale = 50;
    mShadowThreshold = 300;
    mRMinor = 50;
    mCBodyFlags = mCBodyFlags | 0x12;
}

/**
 * Delete the body's shadow quad, if it has one.
 *
 * Address:   0x8004453C
 * CBody::~CBody()
 */
CBody::~CBody() {
    CQuadBit *shadow = mpShadow;
    if (shadow != 0) {
        delete shadow;
    }
}

/**
 * Insert the body at the head of a doubly linked body ppList.
 *
 * Address: 0x800445B4
 *
 * @param ppList  Head pointer of the ppList.
 */
void CBody::AttachTo(CBody **ppList) {
    CBody *oldHead = *ppList;
    mPreviousItem = 0;
    mNextItem = oldHead;
    *ppList = this;
    CBody *next = (CBody *)mNextItem;
    if (next) {
        next->mPreviousItem = this;
    }
}

/**
 * Unlink the body from a doubly linked body list.  A suspended body removed
 * from any list other than SuspendedList is first moved back to the list it
 * was suspended from.
 *
 * Address: 0x800445E0
 *
 * @param ppList  Head pointer of the list.
 */
void CBody::DeleteFrom(CBody **ppList) {
    if ((mCBodyFlags & Suspended) != 0) {
        if (ppList != &SuspendedList) {
            UnSuspend();
        }
    }
    CBody *next = (CBody *)mNextItem;
    if (next) {
        next->mPreviousItem = mPreviousItem;
    }
    CBody *prev = (CBody *)mPreviousItem;
    if (prev) {
        prev->mNextItem = mNextItem;
    }
    if (*ppList == this) {
        *ppList = (CBody *)mNextItem;
    }
}

/**
 * Copy three word-aligned, whole-unit coordinates to both body positions.
 * Unsigned scaling gives the low 32 bits of each 20.12 result.
 *
 * Address: 0x80044684
 *
 * @param p_info  Cursor into the packed object data.
 * @return Cursor immediately after the consumed position words.
 */
short *CBody::SquirtPos(short *p_info) {
    const Uint32 *position = reinterpret_cast<const Uint32 *>(p_info);
    mPos.vx = mTweenPos.vx = position[0] * ONE;
    mPos.vy = mTweenPos.vy = position[1] * ONE;
    mPos.vz = mTweenPos.vz = position[2] * ONE;
    return p_info + 3 * sizeof(*position) / sizeof(*p_info);
}

/**
 * Read the body's three angles from packed object data.
 *
 * Address: 0x800446C4
 *
 * @param p_info  Cursor into the packed object data.
 * @return Cursor immediately after the consumed angle words.
 */
short *CBody::SquirtAngles(short *p_info) {
    mAngles.vx = *p_info++;
    mAngles.vy = *p_info++;
    mAngles.vz = *p_info;
    return p_info + 1;
}

/**
 * Suspend the body: delete its extra resources and move it from its list to
 * SuspendedList, remembering the list for UnSuspend.
 *
 * Address: 0x800446EC
 *
 * @param ppOriginalList  Head pointer of the list the body is on.
 */
void CBody::Suspend(CBody **ppOriginalList) {
    DeleteStuff();
    mppOriginalList = ppOriginalList;
    DeleteFrom(ppOriginalList);
    AttachTo(&SuspendedList);
    mCBodyFlags |= Suspended;
}

/**
 * Move a suspended body from SuspendedList back to the list it was suspended
 * from.  Does nothing for a body that is not suspended.
 *
 * Address: 0x80044754
 */
void CBody::UnSuspend() {
    if (((mCBodyFlags ^ Suspended) & Suspended) == 0) {
        DeleteFrom(&SuspendedList);
        CBody **savedList = mppOriginalList;
        AttachTo(savedList);
        mCBodyFlags &= ~Suspended;
    }
}

/**
 * Turn the body's shadow on; UpdateShadow creates the shadow quad.
 *
 * Address: 0x800447B4
 */
void CBody::ShadowOn() {
    mCBodyFlags |= ShadowEnabled;
}

/**
 * Turn the body's shadow off and delete its shadow quad.
 *
 * Address: 0x800447C8
 */
void CBody::KillShadow() {
    mCBodyFlags &= ~ShadowEnabled;
    CQuadBit *shadow = mpShadow;
    if (shadow) {
        delete shadow;
        mpShadow = 0;
    }
}

/**
 * Keep the body's shadow up to date.  While the shadow is on, a protected
 * semi-transparent quad with the "Shadow" texture is created if needed,
 * oriented at the shadow position and normal when the normal points up enough,
 * and made fainter as mShadowDist approaches mShadowThreshold.  With the
 * shadow off the quad is deleted.
 *
 * Address:   0x80044818
 * CBody::UpdateShadow(void)
 */
void CBody::UpdateShadow() {
    SVECTOR up;

    if ((mCBodyFlags & ShadowEnabled) != 0) {
        if (mpShadow == 0) {
            UseCacheForBits = 0;
            CQuadBit *shadow = new CQuadBit();
            mpShadow = shadow;
            UseCacheForBits = 1;
            shadow->SetTexture(
                "Shadow", 0);
            mpShadow->FlagOn(4);
            mpShadow
                ->SetSemiTransparent();
            mpShadow->mFrigDeltaZ = 32;
            mpShadow->mProtected = 1;
        }
        if (mShadowNormal.vy < -128) {
            up.vx = mShadowNormal.vx;
            up.vz = mShadowNormal.vz;
            up.vy = mShadowNormal.vy;
            mpShadow->OrientUsing(
                mShadowPos, up,
                mShadowScale, mShadowScale, 0);
        }
        int trans = ((mShadowThreshold - mShadowDist) * 128) / mShadowThreshold;
        if (trans < 0) {
            trans = 0;
        }
        trans /= 6;
        mpShadow
            ->SetTransparency(trans);
    } else {
        KillShadow();
    }
}

/**
 * Mark the body dead, unless it already is.
 *
 * Address: 0x80044974
 */
void CBody::Die() {
    if (!IsDead()) {
        mCBodyFlags |= MarkedDead;
    }
}

/**
 * Report whether the body has been marked dead.
 *
 * Address: 0x800449B0
 *
 * @return 1 when the dead flag is set, otherwise 0.
 */
int CBody::IsDead() const {
    const Uint32 dead = mCBodyFlags & MarkedDead;
    return dead != 0;
}

/**
 * Accept a hit without reacting to it.
 *
 * Address: 0x800449C4
 *
 * @param Damage  Damage amount.
 * @param knock  Impact direction.
 * @param whathit  Kind of hit.
 * @return Always 1.
 */
int CBody::Hit(int Damage, const CVector &knock, int whathit) {
    return 1;
}

/**
 * Initialize CSuper's body base and animation defaults.
 *
 * Address:   0x800449CC
 * CSuper::(void)
 */
CSuper::CSuper() {
    mExtraFlags = 0;
    mAnimSpeed = AnimationFrameUnit;
    mNumFrames = 1;
    mAnimFinished = 1;
    mUseAnimOrder = 0;
    mFlags = mFlags | 2;
}

/**
 * Free the pose, joint, decompressed-frame and calculation-order buffers.
 *
 * Address:   0x80044A28
 * CSuper::~CSuper()
 */
CSuper::~CSuper() {
    if (mpPoseBuffer != 0) {
        Mem_Delete(mpPoseBuffer);
    }
    if (mpJoints != 0) {
        Mem_Delete(mpJoints);
    }
    if (mpDecompressedFrame != 0) {
        Mem_Delete(mpDecompressedFrame);
    }
    if (mpCalculationOrder != 0) {
        Mem_Delete(mpCalculationOrder);
    }
}

/**
 * Start playing an animation from one frame toward another.  An index past
 * the region's animation count selects animation 46; both frames are clamped
 * to the animation, and the playback direction follows from their order.
 *
 * Address:   0x80044AD8
 * CSuper::RunAnim(int, int, int, int)
 *
 * @param anim  Animation index.
 * @param from  Initial frame, or -1 to select the final frame.
 * @param to  Target frame, or -1 to select the final frame.
 * @param to2  Frame to turn back toward on reaching the target, or 0 or less
 *             to finish there.
 */
void CSuper::RunAnim(int anim, int from, int to, int to2) {
    mAnim = anim;
    if (mAnim >= PSXRegion[mRegion].pAnimFile[AnimFile_NumAnims])
        mAnim = 46;

    mNumFrames = AnimFile_PlaybackFrames(PSXRegion[mRegion].pAnimFile, mAnim);
    if (from == -1)
        from = mNumFrames - 1;
    if (to == -1)
        to = mNumFrames - 1;

    if (from < 0)
        from = 0;
    if (to < 0)
        to = 0;
    if (from >= mNumFrames)
        from = mNumFrames - 1;
    if (to >= mNumFrames)
        to = mNumFrames - 1;

    mAnimMode = AnimRunToTarget;
    if (to <= from) {
        if (to < from) {
            mAnimDir = -1;
        } else {
            mAnimDir = 0;
        }
    } else {
        mAnimDir = 1;
    }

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
 * Address: 0x80044BF4
 *
 * @param anim  Animation index.
 * @param animdir  Initial playback direction.
 */
void CSuper::CycleAnim(int anim, signed char animdir) {
    mAnim = anim;
    mNumFrames = AnimFile_PlaybackFrames(PSXRegion[mRegion].pAnimFile, mAnim);
    mAnimMode = AnimCycle;
    mAnimDir = animdir;
    mFrame = 0;
    mFrameFrac = 0;
    mAnimFinished = 0;
}

/**
 * Advance the active animation by one step of mAnimSpeed scaled by TimeScale.
 * AnimRunToTarget stops or reverses at the target. A positive second
 * target tells it where to go next. AnimCycle loops through all frames
 * and AnimHold keeps the current one. AnimPingPong follows the frame
 * clock between its two endpoints. AnimBounce reverses playback and
 * swaps the start and target frames.
 *
 * Address:   0x80044C40
 * CSuper::UpdateFrame(void)
 */
void CSuper::UpdateFrame() {
    // Keep the stored target byte when swapping endpoints. Comparisons use signed frames.
    Uint8 target;
    bool beforeTarget;
    int speed;
    int AdjustedSpeed;
    int f;
    int frame;

    if (mAnimMode == AnimRunToTarget || mAnimMode == AnimHold) {
        if ((mAnimDir == 1 &&
             (target = mTargetFrame,
              mFrame >= mTargetFrame)) ||
            (mAnimDir == -1 &&
             (target = mTargetFrame,
              mFrame <= mTargetFrame))) {
            if (mTargetFrame2 > 0) {
                mTargetFrame = mTargetFrame2;
                mTargetFrame2 = target;
                mAnimDir = -mAnimDir;
            } else {
                mAnimFinished = 1;
            }
        }
    }

    // Scale the 16.16 playback rate with the signed low word of the product.
    speed = mAnimSpeed;
    const Sint32 scaled = Uint32(speed) * TimeScale;
    AdjustedSpeed = scaled >> 8;
    const unsigned int mode = mAnimMode;
    const Uint8 rawDirection = mAnimDir;
    if (mode == AnimHold || mode == AnimPingPong) {
        AdjustedSpeed = 0;
    }

    const int dir = Sint8(rawDirection);
    f = (Uint32(mFrame) << 16) | mFrameFrac;
    if (dir == 1) {
        f = Uint32(f) + AdjustedSpeed;
    }
    if (dir == -1) {
        f = Uint32(f) - AdjustedSpeed;
    }

    frame = f >> 16;
    mFrame = frame;
    mFrameFrac = f;

    switch (mAnimMode) {
    case AnimRunToTarget:
        if (dir != 1 ||
            (beforeTarget = frame < mTargetFrame,
             target = mTargetFrame, beforeTarget)) {
            if (dir != -1) {
                return;
            }
            beforeTarget = mTargetFrame < frame;
            target = mTargetFrame;
            if (beforeTarget) {
                return;
            }
        }
        mFrame = Sint8(target);
        return;

    case AnimBounce:
        if (dir != 1 ||
            (beforeTarget = frame < mTargetFrame,
             target = mTargetFrame, beforeTarget)) {
            if (dir != -1) {
                return;
            }
            beforeTarget = mTargetFrame < frame;
            target = mTargetFrame;
            if (beforeTarget) {
                return;
            }
        }
        {
            Uint8 oldDirection = mAnimDir;
            Uint8 oldStart = mStartFrame;
            mFrame = Sint8(target);
            mStartFrame = Sint8(target);
            mAnimDir = -oldDirection;
            mTargetFrame = oldStart;
        }
        return;

    case AnimPingPong: {
        int dif = mPingPongEnd - mPingPongStart;
        if (dif > 0) {
            int width = dif * 2;
            int x =
                ((XFrames - mPingPongFrame) /
                 (2 * AnimationFrameUnit / speed)) % width;
            if (dif < x) {
                x = width - x;
            }
            mFrame = mPingPongStart + x;
        } else {
            int width;
            int x;
            dif = -dif;
            width = dif * 2;
            x = ((XFrames - mPingPongFrame) /
                 (2 * AnimationFrameUnit / speed)) % width;
            if (dif < x) {
                x = width - x;
            }
            mFrame = mPingPongStart - x;
        }
        return;
    }

    case AnimCycle:
        if (mNumFrames <= frame) {
            mFrame = 0;
        }
        if (mFrame < 0) {
            mFrame = mNumFrames - 1;
        }
        return;
    }
}

/**
 * Map one model part to an animation part and make the object use its
 * animation order.
 *
 * Address: 0x80044F24
 *
 * @param modelId  Index of the part in the model hierarchy.
 * @param animOrder  Index of the same-named part in the animation hierarchy.
 */
void CSuper::SetAnimOrder(Uint8 modelId, Uint8 animOrder) {
    mAnimOrder[modelId] = animOrder;
    mUseAnimOrder = 1;
}

/**
 * Build the animation-order table: each model part is mapped, with
 * SetAnimOrder, to the first animation part of the same name.
 *
 * Address:   0x80044F3C
 * CSuper::CalculateAnimOrder(char **, int, char **, int)
 *
 * @param pAnimHierarchy  Animation hierarchy names.
 * @param animPartCount  Number of animation hierarchy names.
 * @param pModelHierarchy  Model hierarchy names.
 * @param modelPartCount  Number of model hierarchy names.
 */
void CSuper::CalculateAnimOrder(
    char **pAnimHierarchy, int animPartCount,
    char **pModelHierarchy, int modelPartCount) {
    int i;

    for (i = 0; i < modelPartCount; i++) {
        int j;

        for (j = 0; j < animPartCount; j++) {
            if (strcmp(pModelHierarchy[i], pAnimHierarchy[j]) == 0) {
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
 *
 * Address:   0x80045014
 * CBody::InterleaveAI(void)
 */
void CBody::InterleaveAI() {
    if ((mFlags & 2) != 0) {
        ((CSuper *)this)->UpdateFrame();
        EveryFrame();
        if (mAIFrequency < 2) {
            ((CSuper *)this)->mNewFrame = ((CSuper *)this)->mFrame;
            AI();
            ((CSuper *)this)->mOldFrame = ((CSuper *)this)->mFrame;
            ((CSuper *)this)->mOldAnim = ((CSuper *)this)->mAnim;
            ((CSuper *)this)->mOldAnimDir = ((CSuper *)this)->mAnimDir;
            return;
        }
    } else {
        EveryFrame();
        if (mAIFrequency < 2) {
            AI();
            return;
        }
    }

    int cnt = mAICount + 1;
    mAICount = cnt;
    if ((Uint8)cnt >= mAIFrequency) {
        mAICount = 0;
        mPos = mNewPos;
        mOldPos = mPos;
        mAngles = mNewAngles;
        mOldAngles = mAngles;

        if ((mFlags & 2) != 0) {
            ((CSuper *)this)->mNewFrame = ((CSuper *)this)->mFrame;
            AI();
            ((CSuper *)this)->mOldFrame = ((CSuper *)this)->mFrame;
            ((CSuper *)this)->mOldAnim = ((CSuper *)this)->mAnim;
            ((CSuper *)this)->mOldAnimDir = ((CSuper *)this)->mAnimDir;
        } else {
            AI();
        }

        mNewPos = mPos;
        mPos = mOldPos;
        mDPos = (mNewPos - mOldPos) / mAIFrequency;

        mNewAngles = mAngles;
        mAngles = mOldAngles;
        mDAngles = mNewAngles - mOldAngles;

        if (mDAngles.vx < -0x800) mDAngles.vx += 0x1000;
        if (mDAngles.vx > 0x800) mDAngles.vx -= 0x1000;
        if (mDAngles.vy < -0x800) mDAngles.vy += 0x1000;
        if (mDAngles.vy > 0x800) mDAngles.vy -= 0x1000;
        if (mDAngles.vz < -0x800) mDAngles.vz += 0x1000;
        if (mDAngles.vz > 0x800) mDAngles.vz -= 0x1000;

        mDAngles /= mAIFrequency;
        return;
    }

    mPos += mDPos;
    mAngles += mDAngles;
    mAngles.Mask();
}

/**
 * Clear every input flag except bit 0 on each body in a list.
 *
 * Address: 0x80045394
 *
 * @param pBody  First body in the list, or null.
 */
void Ob_ClearInputFlags(CBody *pBody) {
    CBody *pNext;
    if (!pBody) return;
    pNext = (CBody *)pBody->mNextItem;
    while (true) {
        pBody->mInputFlags &= 1;
        pBody = pNext;
        if (!pBody) return;
        pNext = (CBody *)pBody->mNextItem;
    }
}

/**
 * Update every body in a list.  Each body advances its colour flash; a dead
 * body is marked on one pass and deleted on the next.  For a live body the
 * distance to the nearer skater is recorded, then a suspendable body farther
 * away than SuspendDistance is suspended, and any other body runs InterleaveAI
 * and updates its shadow when the shadow is on.
 *
 * Address:   0x800453CC
 * Ob_AI(CBody **)
 *
 * @param ppBody  Head pointer of the list; suspended bodies are removed from it.
 */
void Ob_AI(CBody ** ppBody) {
    CBody *pBody = *ppBody;

    while (pBody) {
        CBody *pNext = (CBody *)pBody->mNextItem;

        if (pBody->mFlashTimer != 0) {
            pBody->FlashUpdate();
        }

        unsigned short flags = pBody->mCBodyFlags;
        if ((flags & CBody::MarkedDead) != 0) {
            if ((flags & CBody::PendingDeletion) != 0) {
                delete pBody;
            }
            else {
                pBody->mCBodyFlags = flags | CBody::PendingDeletion;
            }
        }
        else {
            unsigned int dist = Utils_CrapDist(
                ((CBody *)GSkater[0])->mPos, pBody->mPos);

            if (GNumberOfPlayers == 2) {
                unsigned int dist2 = Utils_CrapDist(
                    ((CBody *)GSkater[1])->mPos, pBody->mPos);
                if (dist2 < dist) {
                    dist = dist2;
                }
            }

            pBody->mPlayerDist = dist;
            if ((pBody->mCBodyFlags & CBody::SuspendByDistance) != 0 && dist > SuspendDistance) {
                pBody->Suspend(ppBody);
            }
            else {
                pBody->InterleaveAI();
                if ((pBody->mCBodyFlags & CBody::ShadowEnabled) != 0) {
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
 * Address:   0x80045540
 * Ob_QuickAI(CBody **)
 *
 * @param ppBody  List head pointer to process.
 */
void Ob_QuickAI(CBody ** ppBody) {
    CBody *pBody = *ppBody;
    CBody *pNext;
    unsigned short flags;

    if (!pBody) goto end;
    pNext = (CBody *)pBody->mNextItem;

top:
    flags = pBody->mCBodyFlags;

    if (flags & CBody::MarkedDead) {
        if (flags & CBody::PendingDeletion) {
            delete pBody;
        } else {
            pBody->mCBodyFlags = flags | CBody::PendingDeletion;
        }
    } else {
        pBody->AI();
    }

    pBody = pNext;
    if (!pNext) goto end;
    pNext = (CBody *)pNext->mNextItem;
    goto top;

end:
    ;
}

/**
 * Restore nearby suspended bodies to the lists they were suspended from.
 * Each suspended body that allows distance-based suspension is reactivated
 * once it is within SuspendDistance of a skater (either skater in a
 * two-player game).
 *
 * Address:   0x800455EC
 * Ob_MaybeUnSuspendOrCull(void)
 */
void Ob_MaybeUnSuspendOrCull(void)
{
    CBody *pBody = SuspendedList;
    if (!pBody) return;
    CBody *pNext = (CBody *)pBody->mNextItem;
    for (;;) {
        if ((pBody->mCBodyFlags & CBody::SuspendByDistance) != 0) {
            unsigned int dist = Utils_CrapDist(MechList->mPos, pBody->mPos);
            if (GNumberOfPlayers == 2) {
                unsigned int dist2 = Utils_CrapDist(
                    (MechList->mNextItem)->mPos, pBody->mPos);
                if (dist2 < dist) {
                    dist = dist2;
                }
            }
            if (SuspendDistance >= dist) {
                pBody->UnSuspend();
            }
        }
        if (!pNext) return;
        pBody = pNext;
        pNext = (CBody *)pNext->mNextItem;
    }
}
