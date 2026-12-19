#ifndef CITEM_INC_H
#define CITEM_INC_H

#include "CVECTOR.h"
#include "CSVECTOR.h"

struct SLight;

/**
 * Base class of every renderable gameplay item; the methods are implemented
 * in OB.cpp.
 */
class CItem
{
public:
    unsigned short mFlags;
    unsigned short mInquiry;
    CVector mPos;
    CSVector mAngles;
    unsigned short mModel;
    signed char mDummyFrame;
    unsigned char mTintIndex;
    unsigned char mDummyAnim;
    unsigned char mRegion;
    CItem *mNextItem;
    unsigned int mRGB;
    CSVector mScale;
    unsigned int mTRN;
    CItem *mPreviousItem;
    unsigned int mStoredRGB;
    unsigned char mPredatorEffectType;
    unsigned char mPredatorEffectFade;
    unsigned short mType;
    SLight *mpLight;
    unsigned short mFlashTimer;
    short mFlash_dR;
    short mFlash_dG;
    short mFlash_dB;

    /** Initialize an empty gameplay item. */
    CItem();
    /** Destroy an item through its dynamic type. */
    virtual ~CItem();
    /** Start an RGB flash for the requested duration. */
    void Flash(int frames, unsigned char r, unsigned char g,
               unsigned char b);
    /** Advance or finish the active RGB flash. */
    void FlashUpdate();
    /** Resolve and store the model region for an item asset. */
    void InitItem(char *name);
    /** Allocate and zero-fill gameplay-item storage; null when exhausted. */
    static void *operator new(unsigned int size) throw();
    /** Release gameplay-item storage. */
    static void operator delete(void *storage);
};

#endif // CITEM_INC_H
