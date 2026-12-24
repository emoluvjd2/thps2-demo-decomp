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
    Uint16 mFlags;
    Uint16 mInquiry;
    CVector mPos;
    CSVector mAngles;
    Uint16 mModel;
    Sint8 mDummyFrame;
    Uint8 mTintIndex;
    Uint8 mDummyAnim;
    Uint8 mRegion;
    CItem *mNextItem;
    Uint32 mRGB;
    CSVector mScale;
    Uint32 mTRN;
    CItem *mPreviousItem;
    Uint32 mStoredRGB;
    Uint8 mPredatorEffectType;
    Uint8 mPredatorEffectFade;
    Uint16 mType;
    SLight *mpLight;
    Uint16 mFlashTimer;
    Sint16 mFlash_dR;
    Sint16 mFlash_dG;
    Sint16 mFlash_dB;

    /** Initialize an empty gameplay item. */
    CItem();
    /** Destroy an item through its dynamic type. */
    virtual ~CItem();
    /** Start an RGB flash for the requested duration. */
    void Flash(Sint32 frames, Uint8 r, Uint8 g,
               Uint8 b);
    /** Advance or finish the active RGB flash. */
    void FlashUpdate();
    /** Resolve and store the model region for an item asset. */
    void InitItem(char *name);
    /** Allocate and zero-fill gameplay-item storage; null when exhausted. */
    static void *operator new(Uint32 size) throw();
    /** Release gameplay-item storage. */
    static void operator delete(void *storage);
};

#endif // CITEM_INC_H
