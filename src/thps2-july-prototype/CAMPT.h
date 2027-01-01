#ifndef CAMPT_INC_H
#define CAMPT_INC_H

#include "TYPES.h"

struct CBruce;

/** Indexes of a camera point that stand for none: now, and before that. */
enum { NoCamPt = -1, NoOldCamPt = -2 };

/** Distance, pitch and height of a trailing camera when no camera point changed them. */
enum { DefaultCamDist = 290, DefaultCamPitch = 150, DefaultCamYOffset = -108 };

/** Initialize the camera-point table for one level. */
void CamPt_Init(void);

/** Restore camera-point defaults and clear the active table. */
void CamPt_Cleanup(void);

/** Append one trigger node to the active camera-point table. */
void CamPt_New(Sint32 Node);

/** Select the closest usable camera point for one skater. */
void CamPt_SetClosestCamera(CBruce *pSkater);

#endif // CAMPT_INC_H
