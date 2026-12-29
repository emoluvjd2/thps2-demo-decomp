#ifndef THPS2_CTAPE_H
#define THPS2_CTAPE_H

#include "TYPES.h"
#include "CVECTOR.h"
#include "CBODY.h"
#include "CGLOW.h"

struct STapeMessage;

/**
 * Collectable tape, letter or medal: a body that turns and bobs. The tapes won
 * in a session also show their messages.
 */
struct CTape : CBody
{
    static Sint32 mOkayToDisplayTitle;
    static Sint32 mOkayToDisplayContinueButton;

    /** Construct one tape pickup and attach it to the power-up list. */
    CTape(Uint16 PowerupType, const CVector &Pos,
          const CVector &Pos2, Sint32 Size1, Sint32 Size2,
          const CVector &Vel, Uint32 Flags, Sint32 Lifetime);
    /** Detach this tape and destroy its owned glow state. */
    virtual ~CTape();
    /** Report whether the tape title may be drawn this frame. */
    static bool DisplayTitle();
    /** Report whether the continue prompt may be drawn this frame. */
    static bool DisplayContinueButton();
    /** Move the tape to its second place and show its message. */
    void AI(Sint32 tape_no);
    /** Hide this tape from both players and destroy its glow. */
    void DontDisplay();
    /** Destroy the glow effect owned by this tape. */
    virtual void DeleteStuff();
    /** Request the shared particle cache for this tape's 2D effect. */
    void CreateBit();
    /** Advance this tape's hover rotation and wobble. */
    void DoPhysics();

    CGlow *mpGlow;
    Uint16 mGlowRadiusOrg;
    Uint16 mGlowRadiusAmp;
    STapeMessage *mMessageTable;
    Sint32 mSessionTapeNum;
    Sint32 mTapeNum;
    Sint32 mTextX;
    Sint32 mTextY;
    Sint32 mSize;
    Sint32 mSize1;
    Sint32 mSize2;
    CVector mVec1;
    CVector mVec2;
    Uint8 mHasNode;
    Uint8 mIs3d;
    Uint8 mDropping;
    Uint8 mDropForever;
    Uint8 mHoverHeight;
    Uint16 mNodeIndex;
    Sint32 mGroundY;
    CVector mOrgPos;
    Uint16 mT;
    Uint16 mMaxWobbleAmplitude;
    Uint16 mWobbleAmplitude;
    Uint16 mWobbleSpeed;
    Uint16 mLifetime;
    Uint32 mTimer;
};

/** Message for one more tape. An essential one is shown even if it is not the last of the session. */
struct STapeMessage
{
    Sint32 essential;
    char *Line1;
    char *Line2;
    char *Line3;
};

#endif // THPS2_CTAPE_H
