// Line-collision queries against items and body spheres, and the collision
// cache and line-query structures they use.
#ifndef M3DCOLIJ_INC_H
#define M3DCOLIJ_INC_H

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>

struct Item;
struct SLineInfo;

/** Enables camera collision checks for the active line-query pass. */
extern s32 CameraCollisionCheck;

/** Enables baddy collision checks for the active line-query pass. */
extern s32 BaddyCollisionCheck;

/** Enables bullet collision checks for the active line-query pass. */
extern s32 BulletCollisionCheck;

/** Enables trigger collision checks for the active line-query pass. */
extern s32 TriggerCollisionCheck;

/** Selects the line-of-sight collision-query mode. */
extern s32 LineOfSightCheck;

/** Build the transform, bounds, length, and inquiry stamp for a line query. */
void M3dColij_InitLineInfo(SLineInfo *pInfo);

/** Test the line query pInfo against each item in the list headed by pItem. */
void M3dColij_LineToItem(Item *pItem, SLineInfo *pInfo);

/** Test pInfo against a null-terminated item array through the face cache. */
void M3dColij_LineToItemZoned(Item **ppItem, SLineInfo *pInfo);

/** Return 1 and fill pInfo's hit normal if the query hit an item; otherwise 0. */
s32 M3dColij_GetLineInfo(SLineInfo *pInfo);

struct CBody;
struct CVector;

/** Reset collision-cache cursors and clear every cached item. */
void M3dColij_FlushCache(void);

/** Test a swept line against the spheres in a body list. */
CBody *M3dColij_LineToSphere(
    const CVector &OldPos, const CVector &NewPos, CVector &ColijPos,
    CBody *pBody, CBody *pIgnore, s32 ScaleFactor);

/**
 * Line-collision query: the segment with its bounds, length and rotation, and
 * the nearest hit found.
 */
struct SLineInfo {
    Vector StartCoords;
    Vector EndCoords;
    Vector MinCoords;
    Vector MaxCoords;
    s32 iLo;
    s32 iHi;
    s32 jLo;
    s32 jHi;
    s32 Distance;
    s32 Length;
    MATRIX WorldCst;
    Item *pItem;
    Vector Position;
    SVECTOR Normal;
    u32 *pFace;
    s32 Model;
    u8 RecordTriggerZoneHits;
    u8 DropDown;
    u16 Inquiry;
    s32 tNear;
    u32 tNumtrLo;
    s32 tNumtrHi;
    u32 tDenomLo;
    s32 tDenomHi;
    u32 NormalOffset;
};

#endif // M3DCOLIJ_INC_H
