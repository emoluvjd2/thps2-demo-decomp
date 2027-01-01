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
extern Sint32 CameraCollisionCheck;

/** Enables baddy collision checks for the active line-query pass. */
extern Sint32 BaddyCollisionCheck;

/** Enables bullet collision checks for the active line-query pass. */
extern Sint32 BulletCollisionCheck;

/** Enables trigger collision checks for the active line-query pass. */
extern Sint32 TriggerCollisionCheck;

/** Selects the line-of-sight collision-query mode. */
extern Sint32 LineOfSightCheck;

/** Build the transform, bounds, length, and inquiry stamp for a line query. */
void M3dColij_InitLineInfo(SLineInfo *pInfo);

/**
 * Print the bounding box of a line, and how far an item reaches to the left. Nothing calls it;
 * the name is a best guess.
 */
void M3dColij_PrintBounds(Item *pItem, SLineInfo *pInfo);

/** Test the line query pInfo against each item in the list headed by pItem. */
void M3dColij_LineToItem(Item *pItem, SLineInfo *pInfo);

/** Test pInfo against a null-terminated item array through the face cache. */
void M3dColij_LineToItemZoned(Item **ppItem, SLineInfo *pInfo);

/** Return 1 and fill pInfo's hit normal if the query hit an item; otherwise 0. */
Sint32 M3dColij_GetLineInfo(SLineInfo *pInfo);

struct CBody;
struct CVector;

/** Empty the cache of items and faces that lines were tested against last. */
void M3dColij_FlushCache(void);

/** Test a swept line against the spheres in a body list. */
CBody *M3dColij_LineToSphere(const CVector &OldPos, const CVector &NewPos, CVector &ColijPos, CBody *pBody, CBody *pIgnore, Sint32 ScaleFactor);

/**
 * Line-collision query: the segment with its bounds, length and rotation, and
 * the nearest hit found.
 */
struct SLineInfo
{
    Vector StartCoords;
    Vector EndCoords;
    Vector MinCoords;
    Vector MaxCoords;
    /** Nothing uses the next four values. */
    Sint32 iLo;
    Sint32 iHi;
    Sint32 jLo;
    Sint32 jHi;
    Sint32 Distance;
    Sint32 Length;
    MATRIX WorldCst;
    Item *pItem;
    Vector Position;
    SVECTOR Normal;
    Uint32 *pFace;
    Sint32 Model;
    Uint8 RecordTriggerZoneHits;
    Uint8 DropDown;
    Uint16 Inquiry;
    Sint32 tNear;
    /** Nothing uses the values from here on. */
    Uint32 tNumtrLo;
    Sint32 tNumtrHi;
    Uint32 tDenomLo;
    Sint32 tDenomHi;
    Uint32 NormalOffset;
};

#endif // M3DCOLIJ_INC_H
