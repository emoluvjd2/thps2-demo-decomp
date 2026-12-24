#ifndef SVIDEOINFO_INC_H
#define SVIDEOINFO_INC_H

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "globals.h"
#include "EPHYSICSSTATE.h"
#include "VIDEO.h"

/**
 * Replay stream state for one skater: the packed bit stream being recorded
 * or played back, the replay camera selection, the highlight table, and the
 * previous-frame skater state that the stream stores as deltas.
 */
struct SVideoInfo {
    enum EVideoMode VideoMode;
    unsigned long *pBlockStart;
    unsigned long *pStreamStart;
    unsigned long *pStreamEnd;
    unsigned long *pStream;
    unsigned long Bits;
    s32 BitsLeft;
    unsigned long NumFrames;
    unsigned long FramesLeft;
    s32 CurCameraIndex;
    struct CVector CamPos;
    s32 CamMode;
    s32 CamXblanks;
    s32 TabuCam;
    s32 NoLOS;
    s32 OldCameraIndex;
    s32 TrailingCameraType;
    s32 ReplayHighlight;
    struct SHighlight Highlights[5];
    enum EPhysicsState OldPhysicsState;
    s32 OldAnim;
    s32 OldFrame;
    struct SVECTOR Euler;
    struct SVECTOR OldEuler;
    struct CVector OldPos;
    struct CVector OldPos2;
    s32 OldFlipAngle;
    s32 FlipAngleDelta;
    s32 OldXblanks;
    s32 Yblanks;
    s32 PlaybackFrozen;
};

#endif // SVIDEOINFO_INC_H
