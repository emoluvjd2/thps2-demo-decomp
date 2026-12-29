#ifndef CITEM_INC_H
#define CITEM_INC_H

#include "TYPES.h"
#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "SLIGHT.h"
#include "M3D.h"

/** Anything that is drawn in the game and has a place in the world. */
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

    /** Make an item with the default scale and light. */
    CItem();
    /** Destroy the item. */
    virtual ~CItem();
    /** Flash the item's color; a negative length fades toward the color. */
    void Flash(Sint32 frames, Uint8 r, Uint8 g,
               Uint8 b);
    /** Advance or finish the active RGB flash. */
    void FlashUpdate();
    /** Resolve and store the model region for an item asset. */
    void InitItem(char *pName);
    /** Show the item in the first player's view. */
    void Show()
    {
        mFlags &= ~ITEMFLAGS_INACTIVE;
    }
    /** Hide the item in both players' views. */
    void Hide()
    {
        mFlags |= ITEMFLAGS_INACTIVEINBOTH;
    }
    /** Allocate the storage and fill it with zeros. */
    static void *operator new(Uint32 size) throw();
    /** Release the storage. */
    static void operator delete(void *storage);
};

#endif // CITEM_INC_H
