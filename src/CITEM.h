#ifndef CITEM_INC_H
#define CITEM_INC_H

#include "TYPES.h"
#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "SLIGHT.h"

/**
 * Base class of every renderable gameplay item; the methods are implemented
 * in OB.cpp.
 */
class CItem
{
public:
    u16 mFlags;
    u16 mInquiry;
    CVector mPos;
    CSVector mAngles;
    u16 mModel;
    s8 mDummyFrame;
    u8 mTintIndex;
    u8 mDummyAnim;
    u8 mRegion;
    CItem *mNextItem;
    u32 mRGB;
    CSVector mScale;
    u32 mTRN;
    CItem *mPreviousItem;
    u32 mStoredRGB;
    u8 mPredatorEffectType;
    u8 mPredatorEffectFade;
    u16 mType;
    SLight *mpLight;
    u16 mFlashTimer;
    s16 mFlash_dR;
    s16 mFlash_dG;
    s16 mFlash_dB;

    /** Initialize an empty gameplay item. */
    CItem();
    /** Destroy an item through its dynamic type. */
    virtual ~CItem();
    /** Start an RGB flash for the requested duration. */
    void Flash(s32 frames, u8 r, u8 g,
               u8 b);
    /** Advance or finish the active RGB flash. */
    void FlashUpdate();
    /** Resolve and store the model region for an item asset. */
    void InitItem(char *name);
    /** Allocate and zero-fill gameplay-item storage; null when exhausted. */
    static void *operator new(u32 size) throw();
    /** Release gameplay-item storage. */
    static void operator delete(void *storage);
};

#endif // CITEM_INC_H
