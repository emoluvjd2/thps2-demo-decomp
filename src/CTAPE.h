#ifndef THPS2_CTAPE_H
#define THPS2_CTAPE_H

#include "TYPES.h"
#include "CVECTOR.h"
#include "CBODY.h"
#include "CGLOW.h"

struct STapeMessage;

/**
 * Collectable tape pickup: a hovering body that reports career progress. The
 * methods are implemented in TAPES.cpp.
 */
struct CTape : CBody
{
    static bool mOkayToDisplayTitle;
    static bool mOkayToDisplayContinueButton;

    /** Construct one tape pickup and attach it to the power-up list. */
    CTape(u16 PowerupType, const CVector &Pos,
          const CVector &Pos2, s32 Size1, s32 Size2,
          const CVector &Vel, u32 Flags, s32 Lifetime);
    /** Detach this tape and destroy its owned glow state. */
    virtual ~CTape();
    /** Report whether the tape title may be drawn this frame. */
    static bool DisplayTitle();
    /** Report whether the continue prompt may be drawn this frame. */
    static bool DisplayContinueButton();
    /** Advance tape animation and progression messaging. */
    void AI(s32 tape_no);
    /** Hide this tape and release its display state. */
    void DontDisplay();
    /** Destroy the glow effect owned by this tape. */
    virtual void DeleteStuff();
    /** Request the shared particle cache for this tape's 2D effect. */
    void CreateBit();
    /** Advance this tape's hover rotation and wobble. */
    void DoPhysics();

    CGlow *mpGlow;
    u16 mGlowRadiusOrg;
    u16 mGlowRadiusAmp;
    STapeMessage *mMessageTable;
    s32 mSessionTapeNum;
    s32 mTapeNum;
    s32 mTextX;
    s32 mTextY;
    s32 mSize;
    s32 mSize1;
    s32 mSize2;
    CVector mVec1;
    CVector mVec2;
    u8 mHasNode;
    u8 mIs3d;
    u8 mDropping;
    u8 mDropForever;
    u8 mHoverHeight;
    u16 mNodeIndex;
    s32 mGroundY;
    CVector mOrgPos;
    u16 mT;
    u16 mMaxWobbleAmplitude;
    u16 mWobbleAmplitude;
    u16 mWobbleSpeed;
    u16 mLifetime;
    u32 mTimer;
};

/** One progression message associated with a tape-count milestone. */
struct STapeMessage
{
    s32 essential;
    char *Line1;
    char *Line2;
    char *Line3;
};

#endif // THPS2_CTAPE_H
