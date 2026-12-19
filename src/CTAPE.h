#include "CVECTOR.h"
#include "CBODY.h"

#ifndef THPS2_CTAPE_H
#define THPS2_CTAPE_H

struct CGlow;

/** One progression message associated with a tape-count milestone. */
struct STapeMessage
{
    int essential;
    char *Line1;
    char *Line2;
    char *Line3;
};

/**
 * Collectable tape pickup: a hovering body that reports career progress. The
 * methods are implemented in TAPES.cpp.
 */
struct CTape : CBody
{
    static bool mOkayToDisplayTitle;
    static bool mOkayToDisplayContinueButton;

    /** Construct one tape pickup and attach it to the power-up list. */
    CTape(unsigned short PowerupType, const CVector &Pos,
          const CVector &Pos2, int Size1, int Size2,
          const CVector &Vel, unsigned int Flags, int Lifetime);
    /** Detach this tape and destroy its owned glow state. */
    virtual ~CTape();
    /** Report whether the tape title may be drawn this frame. */
    static bool DisplayTitle();
    /** Report whether the continue prompt may be drawn this frame. */
    static bool DisplayContinueButton();
    /** Advance tape animation and progression messaging. */
    void AI(int tape_no);
    /** Hide this tape and release its display state. */
    void DontDisplay();
    /** Destroy the glow effect owned by this tape. */
    virtual void DeleteStuff();
    /** Request the shared particle cache for this tape's 2D effect. */
    void CreateBit();
    /** Advance this tape's hover rotation and wobble. */
    void DoPhysics();

    CGlow *mpGlow;
    unsigned short mGlowRadiusOrg;
    unsigned short mGlowRadiusAmp;
    STapeMessage *mMessageTable;
    int mSessionTapeNum;
    int mTapeNum;
    int mTextX;
    int mTextY;
    int mSize;
    int mSize1;
    int mSize2;
    CVector mVec1;
    CVector mVec2;
    unsigned char mHasNode;
    unsigned char mIs3d;
    unsigned char mDropping;
    unsigned char mDropForever;
    unsigned char mHoverHeight;
    unsigned short mNodeIndex;
    int mGroundY;
    CVector mOrgPos;
    unsigned short mT;
    unsigned short mMaxWobbleAmplitude;
    unsigned short mWobbleAmplitude;
    unsigned short mWobbleSpeed;
    unsigned short mLifetime;
    unsigned int mTimer;
};

#endif // THPS2_CTAPE_H
