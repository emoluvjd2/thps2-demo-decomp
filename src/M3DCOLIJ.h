// Line-collision queries against items and body spheres, and the collision
// cache and line-query structures they use.
#ifndef M3DCOLIJ_INC_H
#define M3DCOLIJ_INC_H

#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>

struct Item;
struct SLineInfo;

/** Enables baddy collision checks for the active line-query pass. */
extern int BaddyCollisionCheck; // 0x800DC52C

/** Enables camera collision checks for the active line-query pass. */
extern int CameraCollisionCheck; // 0x800DC528

/** Enables bullet collision checks for the active line-query pass. */
extern int BulletCollisionCheck; // 0x800DC530

/** Enables trigger collision checks for the active line-query pass. */
extern int TriggerCollisionCheck; // 0x800DC534

/** Selects the line-of-sight collision-query mode. */
extern int LineOfSightCheck; // 0x800DC538

/** Build the transform, bounds, length, and inquiry stamp for a line query. */
void M3dColij_InitLineInfo(SLineInfo *pInfo);

/** Test the line query pInfo against each item in the list headed by pItem. */
void M3dColij_LineToItem(Item *pItem, SLineInfo *pInfo);

/** Test pInfo against a null-terminated item array through the face cache. */
void M3dColij_LineToItemZoned(Item **ppItem, SLineInfo *pInfo);

/** Return 1 and fill pInfo's hit normal if the query hit an item; otherwise 0. */
int M3dColij_GetLineInfo(SLineInfo *pInfo);

struct CBody;
struct CVector;

/** Reset collision-cache cursors and clear every cached item. */
void M3dColij_FlushCache(void);

/** Test a swept line against the spheres in a body list. */
CBody *M3dColij_LineToSphere(
    const CVector &OldPos, const CVector &NewPos, CVector &ColijPos,
    CBody *pBody, CBody *pIgnore, int ScaleFactor);

/**
 * Line-collision query: the segment with its bounds, length and rotation, and
 * the nearest hit found.
 */
struct SLineInfo {
    Vector StartCoords;
    Vector EndCoords;
    Vector MinCoords;
    Vector MaxCoords;
    int iLo;
    int iHi;
    int jLo;
    int jHi;
    int Distance;
    int Length;
    MATRIX WorldCst;
    Item *pItem;
    Vector Position;
    SVECTOR Normal;
    unsigned int *pFace;
    int Model;
    unsigned char RecordTriggerZoneHits;
    unsigned char DropDown;
    unsigned short Inquiry;
    int tNear;
    unsigned int tNumtrLo;
    int tNumtrHi;
    unsigned int tDenomLo;
    int tDenomHi;
    unsigned int NormalOffset;
};

#endif // M3DCOLIJ_INC_H
