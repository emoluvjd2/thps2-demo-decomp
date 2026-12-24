// CAMPT.cpp -- Camera points: the replay cameras placed in a level, and the
// choice of which one watches a skater.

#include "TYPES.h"
#include <LIMITS.H>
#include "CAMERATUNING.h"

#include "globals.h"
#include "CAMPT.h"

#include "SVIDEOINFO.h"

#include "SVIEWPORT.h"

#include "CCAMERA.h"
#include "CBRUCE.h"

#include "TRIG.h"
#include "UTILS.h"
#include "GSKATER_STATE.h"
#include "DPQGLOBALS.h"
#include "VIDEOINFO.h"

// Globals
// Number of camera points in the current level.
Sint32 CamPtIndex = 0;

/** The low byte stores the zoom setting independently of the camera flags. */
enum {
    ZoomMask = 0xff,
    DistanceZoom = 0x100,
    FixedZoom = 0x200,
    TripodCamera = 0x400,
    TrailingCamera = 0x800,
    ZoomingTripod = TripodCamera | DistanceZoom
};

// Entry zero is also the working mode when selecting a new point.
Sint32 CamModes[70] = {
    ZoomingTripod | 50, ZoomingTripod | 80, ZoomingTripod | 30, ZoomingTripod | 60,
    ZoomingTripod | 50, ZoomingTripod | 80, ZoomingTripod | 30, TrailingCamera
};
Sint16 CamPtNode[70] = {};

// Functions

/**
 * Clears the camera point count.
 */
void CamPt_Init(void) {
    CamPtIndex = 0;
}

/**
 * Restores the default trailing-camera distance, pitch and height offset
 * and clears the camera point count.
 */
void CamPt_Cleanup(void) {
    // Restore the camera defaults and clear the camera-point count.
    camDist = 290;
    CamPtIndex = 0;
    camPitch = 150;
    camYOffset = -108;
}

/**
 * Adds a trigger node to the level's camera points.
 *
 * @param Node  Index of the camera point's trigger node in OffsetList.
 */
void CamPt_New(Sint32 Node) {
    CVector Dummy;
    Trig_GetPosition(Dummy, Node);
    CamPtNode[CamPtIndex++] = Node;
}

/**
 * Chooses the replay camera for a skater from the level's camera points and
 * applies its settings for this frame.  The nearest point within 9000 units
 * that can see the skater takes over (or, if it cannot, the point that was
 * nearest before it in list order), a camera that has lost sight of the
 * skater for more than ten frames is passed over, and switching back to the
 * last camera waits 60 vertical blanks.  A type 1 point becomes a fixed
 * tripod camera that can zoom and move the fog with distance; any other
 * point becomes a trailing camera using the preset distance, pitch and field
 * of view that its parameter selects.
 *
 * @param pSkater  Skater whose replay camera is chosen.
 */
void CamPt_SetClosestCamera(CBruce *pSkater) {
    enum { HalfTurn = 2048, MinZoomDist = 450, MaxZoomDist = 2400 };
    // The distance zoom uses ten times the full-screen TanHalf of 3413.
    enum { DistanceZoomScale = 10 * 3413 };
    unsigned long ClosestDist = INT_MAX;
    unsigned long ClosestDist2;
    Sint32 Index = -1;
    Sint32 Index2 = -1;
    CVector CamPos;
    CVector ClosestPos;
    CVector ClosestPos2;
    CVector AdjustedPlayerPos;
    CVector Dummy;
    AdjustedPlayerPos = pSkater->mPos;
    AdjustedPlayerPos.vx += pSkater->mUp.vx * 110;
    AdjustedPlayerPos.vy += pSkater->mUp.vy * 110;
    AdjustedPlayerPos.vz += pSkater->mUp.vz * 110;

    SVideoInfo *VInfo;
    if (pSkater == GSkater[0]) {
        VInfo = &GVInfo1;
    } else {
        VInfo = &GVInfo2;
    }

    if (Utils_LineOfSight(AdjustedPlayerPos, pSkater->mpCamera->mPos)) {
        VInfo->NoLOS = 0;
    } else {
        ++VInfo->NoLOS;
        if (VInfo->NoLOS >= 11) {
            VInfo->TabuCam = VInfo->CurCameraIndex;
        }
    }

    Sint32 i = 0;
    if (CamPtIndex > 0) {
        const Sint16 *pNode = CamPtNode;
        do {
            if (i != VInfo->TabuCam) {
                Trig_GetPosition(CamPos, *pNode);
                unsigned long Dist = Utils_CrapDist(pSkater->mPos, CamPos);
                if (Dist < ClosestDist) {
                    Index2 = Index;
                    ClosestDist2 = ClosestDist;
                    ClosestDist = Dist;
                    Index = i;
                    ClosestPos2 = ClosestPos;
                    ClosestPos = CamPos;
                }
            }
            ++pNode;
        } while (++i < CamPtIndex);
    }

    if ((Index != VInfo->CurCameraIndex) && (Index != -1) &&
        !Utils_LineOfSight(AdjustedPlayerPos, ClosestPos)) {
        if (Index2 != VInfo->CurCameraIndex) {
            if (Index2 != -1) {
                if (!Utils_LineOfSight(AdjustedPlayerPos, ClosestPos2)) {
                    Index = -1;
                } else {
                    Index = Index2;
                    ClosestPos = ClosestPos2;
                    ClosestDist = ClosestDist2;
                }
            } else {
                Index = -1;
            }
        } else {
            Index = -1;
        }
    }

    if (ClosestDist >= 9001) {
        Index = -1;
    }

    if ((Index != -1) && (Index != VInfo->CurCameraIndex) &&
        ((Index != VInfo->OldCameraIndex) ||
         (Xblanks >= VInfo->CamXblanks + 60))) {
        // The node payload holds the camera type and parameter as signed
        // halfwords.
        const Sint16 *pCam = (const Sint16 *)Trig_GetPosition(Dummy, CamPtNode[Index]);
        Sint32 Type = pCam[0];
        Sint32 Param = pCam[1];

        CamModes[0] &= ~(TripodCamera | TrailingCamera);
        if (Type == 1) {
            CamModes[0] |= TripodCamera;
        } else {
            CamModes[0] |= TrailingCamera;
        }

        CamModes[Index] = CamModes[0] =
            (CamModes[0] & ~ZoomMask) + (Rnd(5) + 5) * 10;

        if (ClosestDist > 4000) {
            Sint32 Val = 10000 - ClosestDist;
            if (Val < 0) {
                Val = 0;
            }
            Val = Val / 200 + 10;
            CamModes[0] = (CamModes[0] & ~ZoomMask) + Val;
        }

        Uint32 CurrentXblanks = Xblanks;
        Sint32 OldCameraIndex = VInfo->CurCameraIndex;
        VInfo->CurCameraIndex = Index;
        VInfo->CamXblanks = CurrentXblanks;
        VInfo->OldCameraIndex = OldCameraIndex;
        VInfo->CamPos = ClosestPos;

        Sint32 Mode = CamModes[Index];
        if (Mode & TrailingCamera) {
            pSkater->mpCamera->SetMode(CAMERAMODE_NORMAL);
            pSkater->mpCamera->SetFocus(pSkater);
            pSkater->mpCamera->SetTripod(pSkater);
            VInfo->TrailingCameraType = Param;
        } else if (Mode & TripodCamera) {
            pSkater->mpCamera->SetMode(CAMERAMODE_NO_BIG_AIR);
            pSkater->mpCamera->SetFocus(pSkater);
            pSkater->mpCamera->SetTripodPosition(ClosestPos);
        }
    }
    // Apply the selected camera even when the index has not changed.
    {
        Index = VInfo->CurCameraIndex;
        Sint32 Mode = CamModes[Index];

        if (Mode & TrailingCamera) {
            pSkater->mpCamera->extra_YRot = 0;

            switch (VInfo->TrailingCameraType) {
                case 0:
                    camDist = 245;
                    camPitch = 215;
                    pCurrentViewport->TanHalf = 2410;
                    pSkater->mpCamera->extra_YRot = 0;
                    camYOffset = -70;
                    break;
                case 1:
                    camDist = 175;
                    camPitch = 50;
                    pCurrentViewport->TanHalf = 2930;
                    pSkater->mpCamera->extra_YRot = 0;
                    camYOffset = -17;
                    break;
                case 2:
                    camDist = 290;
                    camPitch = 150;
                    pCurrentViewport->TanHalf = 3410;
                    pSkater->mpCamera->extra_YRot = 0;
                    camYOffset = -108;
                    break;
                case 4:
                    camDist = 245;
                    camPitch = 215;
                    pCurrentViewport->TanHalf = 2410;
                    camYOffset = -70;
                    pSkater->mpCamera->extra_YRot = HalfTurn;
                    break;
                case 5:
                    camDist = 195;
                    camPitch = 50;
                    pCurrentViewport->TanHalf = 2930;
                    camYOffset = -17;
                    pSkater->mpCamera->extra_YRot = HalfTurn;
                    break;
                case 6:
                    camDist = 290;
                    camPitch = 150;
                    pCurrentViewport->TanHalf = 3410;
                    camYOffset = -108;
                    pSkater->mpCamera->extra_YRot = HalfTurn;
                    break;
                default:
                    break;
            }
        } else if (Mode & TripodCamera) {
            if (Mode & FixedZoom) {
                pCurrentViewport->TanHalf =
                    (256 - (Mode & ZoomMask)) * 10 + 300;
            } else if (Mode & DistanceZoom) {
                Sint32 FogDist = Utils_Dist(pSkater->mPos, VInfo->CamPos);
                Sint32 Dist;
                if (FogDist > MaxZoomDist) {
                    Dist = MaxZoomDist;
                } else {
                    Dist = FogDist;
                }
                if (Dist < MinZoomDist) {
                    Dist = MinZoomDist;
                }

                Sint32 DpqRange = LastDpqMax - LastDpqMin;
                DpqMin = FogDist + LastDpqMin;
                DpqMax = DpqMin + DpqRange;
                pCurrentViewport->TanHalf =
                    (CamModes[Index] & ZoomMask) * DistanceZoomScale / Dist;
            }
        }
    }
}
