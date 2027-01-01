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
struct SVideoInfo
{
    EVideoMode VideoMode;
    unsigned long *pBlockStart;
    SVideoHead *pHeader;
    unsigned long *pStreamStart;
    /** Never used. */
    unsigned long *pStreamEnd;
    unsigned long *pStream;
    unsigned long Bits;
    Sint32 BitsLeft;
    unsigned long NumFrames;
    unsigned long FramesLeft;
    Sint32 CurCameraIndex;
    CVector CamPos;
    /** Never used. */
    Sint32 CamMode;
    Sint32 CamXblanks;
    Sint32 TabuCam;
    Sint32 NoLOS;
    Sint32 OldCameraIndex;
    Sint32 TrailingCameraType;
    Sint32 ReplayHighlight;
    SHighlight Highlights[MAX_HIGHLIGHTS];
    EPhysicsState OldPhysicsState;
    Sint32 OldAnim;
    Sint32 OldFrame;
    SVECTOR Euler;
    SVECTOR OldEuler;
    CVector OldPos;
    CVector OldPos2;
    Sint32 OldFlipAngle;
    Sint32 FlipAngleDelta;
    Sint32 OldXblanks;
    Sint32 Yblanks;
    Sint32 PlaybackFrozen;
};

#endif // SVIDEOINFO_INC_H
