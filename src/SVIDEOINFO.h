#ifndef SVIDEOINFO_INC_H
#define SVIDEOINFO_INC_H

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
    int BitsLeft;
    unsigned long NumFrames;
    unsigned long FramesLeft;
    int CurCameraIndex;
    struct CVector CamPos;
    int CamMode;
    int CamXblanks;
    int TabuCam;
    int NoLOS;
    int OldCameraIndex;
    int TrailingCameraType;
    int ReplayHighlight;
    struct SHighlight Highlights[5];
    enum EPhysicsState OldPhysicsState;
    int OldAnim;
    int OldFrame;
    struct SVECTOR Euler;
    struct SVECTOR OldEuler;
    struct CVector OldPos;
    struct CVector OldPos2;
    int OldFlipAngle;
    int FlipAngleDelta;
    int OldXblanks;
    int Yblanks;
    int PlaybackFrozen;
};

#endif // SVIDEOINFO_INC_H
