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
#include "ANGLE.h"

/** Number of camera points in the current level. */
Sint32 CamPtIndex = 0;

/** Bits of a camera mode: the zoom in the low byte, then what kind of camera it is. */
enum {
    CAMERA_ZOOM_SIZE = 0xff,
    CAMERA_ZOOM_COUNT = CAMERA_ZOOM_SIZE + 1,
    CAMERA_ZOOM_FOLLOW = 0x100,
    CAMERA_ZOOM_FIXED = 0x200,
    CAMERA_POS_FIXED = 0x400,
    CAMERA_POS_TRAILING = 0x800,
    CAMERA_ZOOMING_TRIPOD = CAMERA_POS_FIXED | CAMERA_ZOOM_FOLLOW
};

/** Most camera points of a level. */
enum { MAX_CAMPT = 70 };

/** First word of a camera point's node; every other value makes a trailing camera. */
enum { CAMPTNORMAL = 1 };

/** Second word of a camera point's node: where a trailing camera stays. */
enum { CAMPTFOLLOW_CLOSE = 0, CAMPTFOLLOW_CLOSELOW = 1, CAMPTFOLLOW_NORMAL = 2, CAMPTLEAD_CLOSE = 4, CAMPTLEAD_CLOSELOW = 5, CAMPTLEAD_NORMAL = 6 };

/** Farthest distance of a camera point that can take over. */
enum { MAX_CAMPT_DIST = 9000 };

/**
 * Frames without sight of the skater after which another point is looked for, and vertical
 * blanks before the point that was left last can take over again.
 */
enum { NOLOS_SWITCH_VALUE = 10, CAMERA_SWITCH_TIME = 60 };

/** A new camera point gets a zoom from 50 to 90, in steps of ten. */
enum { RandomZooms = 5, FirstRandomZoom = 5, RandomZoomStep = 10 };

/**
 * The zoom that is worked out for a point farther away than LARGE: NEAREST_ZOOM, and one more
 * for each step of the distance that is left to MAXLARGE.
 */
enum { LARGE = 4000, MAXLARGE = 10000, FAR_ZOOM_DIST_PER_STEP = 200, NEAREST_ZOOM = 10 };

/**
 * Field of view of a fixed zoom: this much, and what each step below CAMERA_ZOOM_COUNT adds.
 * No camera point has a fixed zoom.
 */
enum { FixedZoomNarrowest = 300, FixedZoomPerStep = 10 };

/**
 * Where a trailing camera stays, and its field of view. For the normal types it stays
 * where the camera of the game does.
 */
enum {
    MiddleCamDist = 245,
    MiddleCamPitch = 215,
    MiddleCamYOffset = -70,
    MiddleCamTanHalf = 2410,
    LowCamDistBehind = 175,
    LowCamDistInFront = 195,
    LowCamPitch = 50,
    LowCamYOffset = -17,
    LowCamTanHalf = 2930,
    HighCamTanHalf = 3410
};

/** Height above the skater's origin of the spot that has to be in sight. */
enum { SightHeight = 110 };

/** Mode of every camera point. Entry zero also holds the mode that is being chosen. */
Sint32 CamModes[MAX_CAMPT] = {CAMERA_ZOOMING_TRIPOD | 50,
                              CAMERA_ZOOMING_TRIPOD | 80,
                              CAMERA_ZOOMING_TRIPOD | 30,
                              CAMERA_ZOOMING_TRIPOD | 60,
                              CAMERA_ZOOMING_TRIPOD | 50,
                              CAMERA_ZOOMING_TRIPOD | 80,
                              CAMERA_ZOOMING_TRIPOD | 30,
                              CAMERA_POS_TRAILING};

/** Trigger node of every camera point. */
Sint16 CamPtNode[MAX_CAMPT] = {};

/**
 * Clears the camera point count.
 */
void CamPt_Init(void)
{
    CamPtIndex = 0;
}

/**
 * Restores the default trailing-camera distance, pitch and height offset
 * and clears the camera point count.
 */
void CamPt_Cleanup(void)
{
    camDist = DefaultCamDist;
    CamPtIndex = 0;
    camPitch = DefaultCamPitch;
    camYOffset = DefaultCamYOffset;
}

/**
 * Adds a trigger node to the level's camera points. Nothing checks for MAX_CAMPT.
 *
 * @param Node  Index of the camera point's trigger node in OffsetList.
 */
void CamPt_New(Sint32 Node)
{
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
 * tripod camera that zooms and moves the fog with the distance; any other
 * point becomes a trailing camera using the preset distance, pitch and field
 * of view that its parameter selects.
 *
 * @param pSkater  Skater whose replay camera is chosen.
 */
void CamPt_SetClosestCamera(CBruce *pSkater)
{
    enum { MinZoomDist = 450, MaxZoomDist = 2400 };
    // At ten times the zoom in units, the distance zoom gives the field of view of the full screen.
    enum { DistanceZoomScale = 10 * FullViewTanHalf };
    unsigned long ClosestDist = INT_MAX;
    unsigned long ClosestDist2;
    unsigned long Dist;
    Sint32 Index = NoCamPt;
    Sint32 Index2 = NoCamPt;
    CVector CamPos;
    CVector ClosestPos;
    CVector ClosestPos2;
    CVector AdjustedPlayerPos;
    AdjustedPlayerPos = pSkater->mPos;
    AdjustedPlayerPos.vx += pSkater->mUp.vx * SightHeight;
    AdjustedPlayerPos.vy += pSkater->mUp.vy * SightHeight;
    AdjustedPlayerPos.vz += pSkater->mUp.vz * SightHeight;

    SVideoInfo *VInfo;
    if (pSkater == GSkater[0])
    {
        VInfo = &GVInfo1;
    }
    else
    {
        VInfo = &GVInfo2;
    }

    if (Utils_LineOfSight(AdjustedPlayerPos, pSkater->mpCamera->mPos))
    {
        VInfo->NoLOS = 0;
    }
    else if (++VInfo->NoLOS > NOLOS_SWITCH_VALUE)
    {
        VInfo->TabuCam = VInfo->CurCameraIndex;
    }

    for (Sint32 i = 0; i < CamPtIndex; i++)
    {
        if (i != VInfo->TabuCam)
        {
            Trig_GetPosition(CamPos, CamPtNode[i]);
            Dist = Utils_CrapDist(pSkater->mPos, CamPos);
            if (Dist < ClosestDist)
            {
                Index2 = Index;
                ClosestDist2 = ClosestDist;
                ClosestDist = Dist;
                Index = i;
                ClosestPos2 = ClosestPos;
                ClosestPos = CamPos;
            }
        }
    }

    if ((Index != VInfo->CurCameraIndex) && (Index != NoCamPt) && !Utils_LineOfSight(AdjustedPlayerPos, ClosestPos))
    {
        if (Index2 != VInfo->CurCameraIndex)
        {
            if (Index2 != NoCamPt)
            {
                if (!Utils_LineOfSight(AdjustedPlayerPos, ClosestPos2))
                {
                    Index = NoCamPt;
                }
                else
                {
                    Index = Index2;
                    ClosestPos = ClosestPos2;
                    ClosestDist = ClosestDist2;
                }
            }
            else
            {
                Index = NoCamPt;
            }
        }
        else
        {
            Index = NoCamPt;
        }
    }

    if (ClosestDist > MAX_CAMPT_DIST)
    {
        Index = NoCamPt;
    }

    if ((Index != NoCamPt) && (Index != VInfo->CurCameraIndex))
    {
        if ((Index != VInfo->OldCameraIndex) || (Xblanks >= VInfo->CamXblanks + CAMERA_SWITCH_TIME))
        {
            // The node payload holds the camera type and parameter as signed
            // halfwords.
            CVector Dummy;
            Sint16 *pCam = (Sint16 *)Trig_GetPosition(Dummy, CamPtNode[Index]);
            Sint32 Type = pCam[0];
            Sint32 Param = pCam[1];

            CamModes[0] &= ~(CAMERA_POS_FIXED | CAMERA_POS_TRAILING);
            if (Type == CAMPTNORMAL)
            {
                CamModes[0] |= CAMERA_POS_FIXED;
            }
            else
            {
                CamModes[0] |= CAMERA_POS_TRAILING;
            }

            CamModes[Index] = CamModes[0] = (CamModes[0] & ~CAMERA_ZOOM_SIZE) + (Rnd(RandomZooms) + FirstRandomZoom) * RandomZoomStep;

            // A mistake of the original: only entry zero gets the zoom for a large distance, so
            // every other point keeps its random one.
            if (ClosestDist > LARGE)
            {
                Sint32 Val = MAXLARGE - ClosestDist;
                if (Val < 0)
                {
                    Val = 0;
                }
                Val = Val / FAR_ZOOM_DIST_PER_STEP + NEAREST_ZOOM;
                CamModes[0] = (CamModes[0] & ~CAMERA_ZOOM_SIZE) + Val;
            }

            VInfo->CamXblanks = Xblanks;
            VInfo->OldCameraIndex = VInfo->CurCameraIndex;
            VInfo->CurCameraIndex = Index;
            VInfo->CamPos = ClosestPos;

            if (CamModes[Index] & CAMERA_POS_TRAILING)
            {
                pSkater->mpCamera->SetMode(CAMERAMODE_NORMAL);
                pSkater->mpCamera->SetFocus(pSkater);
                pSkater->mpCamera->SetTripod(pSkater);
                VInfo->TrailingCameraType = Param;
            }
            else if (CamModes[Index] & CAMERA_POS_FIXED)
            {
                pSkater->mpCamera->SetMode(CAMERAMODE_NO_BIG_AIR);
                pSkater->mpCamera->SetFocus(pSkater);
                pSkater->mpCamera->SetTripodPosition(ClosestPos);
            }
        }
    }
    // Apply the selected camera even when the index has not changed. Until one has been
    // selected this looks in front of the list, where a 0 stands: a mistake of the original.
    Index = VInfo->CurCameraIndex;

    if (CamModes[Index] & CAMERA_POS_TRAILING)
    {
        pSkater->mpCamera->extra_YRot = 0;

        switch (VInfo->TrailingCameraType)
        {
        case CAMPTFOLLOW_CLOSE:
            camDist = MiddleCamDist;
            camPitch = MiddleCamPitch;
            pCurrentViewport->TanHalf = MiddleCamTanHalf;
            pSkater->mpCamera->extra_YRot = 0;
            camYOffset = MiddleCamYOffset;
            break;
        case CAMPTFOLLOW_CLOSELOW:
            camDist = LowCamDistBehind;
            camPitch = LowCamPitch;
            pCurrentViewport->TanHalf = LowCamTanHalf;
            pSkater->mpCamera->extra_YRot = 0;
            camYOffset = LowCamYOffset;
            break;
        case CAMPTFOLLOW_NORMAL:
            camDist = DefaultCamDist;
            camPitch = DefaultCamPitch;
            pCurrentViewport->TanHalf = HighCamTanHalf;
            pSkater->mpCamera->extra_YRot = 0;
            camYOffset = DefaultCamYOffset;
            break;
        case CAMPTLEAD_CLOSE:
            camDist = MiddleCamDist;
            camPitch = MiddleCamPitch;
            pCurrentViewport->TanHalf = MiddleCamTanHalf;
            camYOffset = MiddleCamYOffset;
            pSkater->mpCamera->extra_YRot = HalfTurn;
            break;
        case CAMPTLEAD_CLOSELOW:
            camDist = LowCamDistInFront;
            camPitch = LowCamPitch;
            pCurrentViewport->TanHalf = LowCamTanHalf;
            camYOffset = LowCamYOffset;
            pSkater->mpCamera->extra_YRot = HalfTurn;
            break;
        case CAMPTLEAD_NORMAL:
            camDist = DefaultCamDist;
            camPitch = DefaultCamPitch;
            pCurrentViewport->TanHalf = HighCamTanHalf;
            camYOffset = DefaultCamYOffset;
            pSkater->mpCamera->extra_YRot = HalfTurn;
            break;
        default: break;
        }
    }
    else if (CamModes[Index] & CAMERA_POS_FIXED)
    {
        if (CamModes[Index] & CAMERA_ZOOM_FIXED)
        {
            pCurrentViewport->TanHalf = (CAMERA_ZOOM_COUNT - (CamModes[Index] & CAMERA_ZOOM_SIZE)) * FixedZoomPerStep + FixedZoomNarrowest;
        }
        else if (CamModes[Index] & CAMERA_ZOOM_FOLLOW)
        {
            Sint32 Dist;
            Sint32 FogDist = Utils_Dist(pSkater->mPos, VInfo->CamPos);
            if (FogDist > MaxZoomDist)
            {
                Dist = MaxZoomDist;
            }
            else
            {
                Dist = FogDist;
            }
            if (Dist < MinZoomDist)
            {
                Dist = MinZoomDist;
            }

            pCurrentViewport->TanHalf = (CamModes[Index] & CAMERA_ZOOM_SIZE) * DistanceZoomScale / Dist;

            // Keep the depth range of the fog and move it with the distance.
            DpqMin = FogDist + LastDpqMin;
            DpqMax = DpqMin + (LastDpqMax - LastDpqMin);
        }
    }
}
