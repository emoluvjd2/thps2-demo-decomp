// Line-collision queries against items and body spheres, with the face cache.

#include "TYPES.h"
#include "M3DCOLIJ.h"
#include "M3DCOLIJMASKS.h"
#include "ENVIROLIST.h"
#include "BODYLISTS.h"
#include "SPOOL.h"
#include "SPOOLENV.h"
#include "PROJECTEDVERTICES.h"
#include "PSXREGION.h"
#include "M3D.h"
#include "M3DFACE.h"
#include "CBODY.h"
#include "CVECTOROPS.h"
#include "M3DASM.h"
#include "TRIG.h"
#include "M3DMATHS.h"
#include "M3DSUPER.h"
#include "MIPS.h"
#include "UTILS.h"
#include "SCRATCHPAD.h"
#include <LIMITS.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <INLINE_C.H>
#include "gte_extensions.h"

/** One cached item's model and contiguous face span. */
struct SColCache {
    Item *pItem;
    SModel *pModel;
    Sint32 Faces;
    Sint32 FirstFace;
};

/** One cached face's flags and world-space bounding box. */
struct SFaceCache {
    Sint32 Flags;
    Sint32 XMin;
    Sint32 YMin;
    Sint32 ZMin;
    Sint32 XMax;
    Sint32 YMax;
    Sint32 ZMax;
};

/**
 * Nearest collision found by a line or sphere query. Nothing uses PolyCentre.
 * A line hit keeps the address of the face's normal in the first word of Normal.
 */
struct SHit {
    Item *pItem;
    Uint32 *pFace;
    CVector Normal;
    CVector PolyCentre;
    Sint32 Dist;
};

/** Nearest hit recorded by the most recent line or sphere collision query. */
SHit NearestHit;

/** Stamp of the last query; an item with the same stamp has been tested. */
Uint16 Inquiry = USHRT_MAX;

/** Which faces the next query tests. */
Sint32 CameraCollisionCheck = 0;
Sint32 BaddyCollisionCheck = 0;
Sint32 BulletCollisionCheck = 0;
Sint32 TriggerCollisionCheck = 0;
Sint32 LineOfSightCheck = 0;

/** Start of a cache without entries, and number of a model when the line has hit none. */
enum { EmptyCache = -1, NoCollidedModel = -1 };

/**
 * Next free entry and oldest used entry of the two caches; a start of EmptyCache is an empty
 * one.
 */
Sint32 ItemCacheIndex = 0;
Sint32 ItemCacheStart = EmptyCache;
Sint32 FaceCacheIndex = 0;
Sint32 FaceCacheStart = EmptyCache;

/** Hit counts of the bounding-box tests and a debugging switch. Nothing uses them. */
Sint32 BB_Hit = 0;
Sint32 BB_Miss = 0;
Sint32 BB_PolyHit = 0;
Sint32 BB_PolyMiss = 0;
Sint32 DebugCol = 0;

/** Face bits the query requires, as zeros, and forbids, as ones. Nothing uses the third mask. */
Uint32 M3dColij_ZeroMask;
Uint32 M3dColij_OneMask;
Uint32 M3dColij_ZeroOneMask;

/** Body hit by the last sphere query. */
CBody *pBodyHit;

/** Model of the trigger face a line went through, or NoCollidedModel. */
Sint32 CollidedTriggerModel;

/** A line query for the whole game. Nothing uses it. */
SLineInfo GColInfo;

void M3dColij_LineToThisItem(Item *pItem, SLineInfo *pInfo);

/** Collision transform and the two fixed-size caches. */
MATRIX Tfm;
enum { ITEMCACHESIZE = 20, FACECACHESIZE = 500 };
SColCache ItemCache[ITEMCACHESIZE];
SFaceCache FaceCache[FACECACHESIZE];

/**
 * Advance the 16-bit collision inquiry counter.  When it wraps to zero it
 * restarts at 1 and clears the inquiry stamp of every item in EnviroList and
 * EnvironmentalObjectList.
 */
void NextInquiry(void)
{
    Inquiry++;
    if (Inquiry == 0)
    {
        Item *pItem = EnviroList;
        Inquiry = 1;
        while (pItem)
        {
            pItem->Inquiry = 0;
            pItem = pItem->NextItem;
        }
        // A body starts with an item, so both lists are walked the same way.
        pItem = M3d_GetItem(EnvironmentalObjectList);
        while (pItem)
        {
            pItem->Inquiry = 0;
            pItem = pItem->NextItem;
        }
    }
}

/**
 * World coordinates and Mips_FixMul use 12 fractional bits. The hit
 * fraction has 14, with zero at the start and one at the end.
 */
enum {
    // The squared length needs an even shift in the range 0 to 30.
    EvenShiftMask = 0x1e,
    LineFractionBits = 14,
    LineFractionOne = 1 << LineFractionBits,
    LineBoundsPadding = 4 << FRACBITS
};

/**
 * Builds the collision-segment transform, bounds, length, and inquiry stamp.
 *
 * @param pInfo Collision query initialized in place.
 */
void M3dColij_InitLineInfo(SLineInfo *pInfo)
{
    Sint16 *pShort;
    SVECTOR L;
    SVECTOR AbsL;    // not used
    Vector *p0;
    Vector *p1;

    pInfo->pItem = 0;
    pInfo->pFace = 0;
    pInfo->Distance = INT_MAX;
    pInfo->tNear = INT_MAX;
    pInfo->Model = NoCollidedModel;
    pInfo->RecordTriggerZoneHits = 0;
    pInfo->DropDown = 0;

    // Length uses signed halfword deltas. Bounds below use the full endpoints.
    L.vx = (pInfo->EndCoords.vx - pInfo->StartCoords.vx) >> FRACBITS;
    L.vy = (pInfo->EndCoords.vy - pInfo->StartCoords.vy) >> FRACBITS;
    L.vz = (pInfo->EndCoords.vz - pInfo->StartCoords.vz) >> FRACBITS;

    // Normalize squared lengths with an even shift so the root scales exactly.
    Sint32 lzc;
    Sint32 Shift1;
    Sint32 Shift2;
    Sint32 s1;
    Sint32 s2;
    Sint32 s1Norm;
    Sint32 s2Norm;
    Sint32 r1Norm;
    Sint32 r2Norm;
    Sint16 Cos;
    Sint16 Sin;

    s1 = L.vx * L.vx + L.vz * L.vz;

    if (s1)
    {
        gte_ldlzc(s1);
        gte_nop();
        gte_nop();
        gte_stlzc(&lzc);
        Shift1 = (lzc - 1) >> 1;

        s1Norm = s1 << ((lzc - 1) & EvenShiftMask);
        r1Norm = M3dMaths_SquareRoot0(s1Norm);

        Sin = (L.vx << (FRACBITS + Shift1)) / r1Norm;
        Cos = (L.vz << (FRACBITS + Shift1)) / r1Norm;

        pShort = &Tfm.m[0][0];
        *pShort++ = Cos;
        *pShort++ = 0;
        *pShort++ = -Sin;
        *pShort++ = 0;
        *pShort++ = ONE;
        *pShort++ = 0;
        *pShort++ = Sin;
        *pShort++ = 0;
        *pShort = Cos;

        s2 = s1 + L.vy * L.vy;

        gte_ldlzc(s2);
        gte_nop();
        gte_nop();
        gte_stlzc(&lzc);
        Shift2 = (lzc - 1) >> 1;

        s2Norm = s2 << ((lzc - 1) & EvenShiftMask);
        r2Norm = M3dMaths_SquareRoot0(s2Norm);
        pInfo->Length = r2Norm >> Shift2;

        Sin = (L.vy << (FRACBITS + Shift2)) / r2Norm;
        Cos = (r1Norm << FRACBITS) / (r2Norm << (Shift1 - Shift2));

        pInfo->WorldCst.m[0][0] = ONE;
        pInfo->WorldCst.m[0][1] = 0;
        pInfo->WorldCst.m[0][2] = 0;
        pInfo->WorldCst.m[1][0] = 0;
        pInfo->WorldCst.m[1][1] = Cos;
        pInfo->WorldCst.m[1][2] = -Sin;
        pInfo->WorldCst.m[2][0] = 0;
        pInfo->WorldCst.m[2][1] = Sin;
        pInfo->WorldCst.m[2][2] = Cos;

        MulMatrix(&pInfo->WorldCst, &Tfm);
    }
    else
    {
        if (L.vy < 0)
        {
            Sin = -ONE;
            pInfo->Length = -L.vy;
        }
        else
        {
            Sin = ONE;
            pInfo->Length = L.vy;
            pInfo->DropDown = 1;
        }

        pInfo->WorldCst.m[0][0] = ONE;
        pInfo->WorldCst.m[0][1] = 0;
        pInfo->WorldCst.m[0][2] = 0;
        pInfo->WorldCst.m[1][0] = 0;
        pInfo->WorldCst.m[1][1] = 0;
        pInfo->WorldCst.m[1][2] = -Sin;
        pInfo->WorldCst.m[2][0] = 0;
        pInfo->WorldCst.m[2][1] = Sin;
        pInfo->WorldCst.m[2][2] = 0;
    }

    gte_SetRotMatrix(&pInfo->WorldCst);

    p0 = &pInfo->StartCoords;
    p1 = &pInfo->EndCoords;

    // Store the inclusive bounds of the segment.
    if (p0->vx < p1->vx)
    {
        pInfo->MinCoords.vx = p0->vx;
        pInfo->MaxCoords.vx = p1->vx;
    }
    else
    {
        pInfo->MinCoords.vx = p1->vx;
        pInfo->MaxCoords.vx = p0->vx;
    }

    if (p0->vy < p1->vy)
    {
        pInfo->MinCoords.vy = p0->vy;
        pInfo->MaxCoords.vy = p1->vy;
    }
    else
    {
        pInfo->MinCoords.vy = p1->vy;
        pInfo->MaxCoords.vy = p0->vy;
    }

    if (p0->vz < p1->vz)
    {
        pInfo->MinCoords.vz = p0->vz;
        pInfo->MaxCoords.vz = p1->vz;
    }
    else
    {
        pInfo->MinCoords.vz = p1->vz;
        pInfo->MaxCoords.vz = p0->vz;
    }

    NextInquiry();
    pInfo->Inquiry = Inquiry;
}

/**
 * Drives a prepared line collision query across an item chain.
 *
 * The line's world-constant matrix is loaded into COP2 and the item list is
 * preprocessed once for the current inquiry. Items with a stale inquiry stamp
 * are then tested individually.
 *
 * @param pItem First item in the linked list.
 * @param pInfo Prepared line query and collision result.
 */
void M3dColij_LineToItem(Item *pItem, SLineInfo *pInfo)
{
    if (pItem && pInfo->Length)
    {
        gte_SetRotMatrix(&pInfo->WorldCst);
        M3dAsm_LineColijPreprocessItems(
            pItem, 0, pInfo, pInfo->Inquiry);

        for (; pItem; pItem = pItem->NextItem)
        {
            if (pItem->Inquiry != pInfo->Inquiry)
            {
                pItem->Inquiry = pInfo->Inquiry;
                M3dColij_LineToThisItem(pItem, pInfo);
            }
        }
    }
}

/**
 * Resets the collision-cache cursors and clears every cached item.
 */
void M3dColij_FlushCache(void)
{
    ItemCacheIndex = 0;
    ItemCacheStart = EmptyCache;
    FaceCacheIndex = 0;
    FaceCacheStart = EmptyCache;

    for (Sint32 i = 0; i < ITEMCACHESIZE; ++i)
        ItemCache[i].pItem = 0;
}

/**
 * Tests a prepared line segment against the faces cached for one item.
 *
 * Broad-phase face bounds and face masks reject irrelevant polygons first.
 * Surviving faces are tested against their plane and then against each signed
 * edge.  The nearest solid hit updates the query, while trigger faces defer a
 * command-point notification until the cache scan is complete.
 *
 * @param pItem Item whose model owns the cached faces.
 * @param pInfo Prepared line query updated when a nearer face is found.
 * @param pColCache Cache span describing the item's face records.
 */
void M3dColij_LineToThisItemCached(Item *pItem, SLineInfo *pInfo, SColCache *pColCache)
{
    VECTOR PosnRelStart;    // not used
    SModel *pModel;

    Sint32 XMin = pInfo->MinCoords.vx;
    Sint32 YMin = pInfo->MinCoords.vy;
    Sint32 ZMin = pInfo->MinCoords.vz;
    Sint32 XMax = pInfo->MaxCoords.vx;
    Sint32 YMax = pInfo->MaxCoords.vy;
    Sint32 ZMax = pInfo->MaxCoords.vz;

    const SFaceCache *pFaceCache;
    Sint32 Faces;
    Sint32 NumNormals;
    const SVECTOR *pVerts;
    SVECTOR *Normals;
    Uint32 *pFace;
    Sint32 tNear;
    Sint32 CollidedTriggerModel;

    XMin = ((XMin >> FRACBITS) << FRACBITS) - LineBoundsPadding;
    YMin = ((YMin >> FRACBITS) << FRACBITS) - LineBoundsPadding;
    ZMin = ((ZMin >> FRACBITS) << FRACBITS) - LineBoundsPadding;
    XMax = ((XMax >> FRACBITS) << FRACBITS) + LineBoundsPadding;
    YMax = ((YMax >> FRACBITS) << FRACBITS) + LineBoundsPadding;
    ZMax = ((ZMax >> FRACBITS) << FRACBITS) + LineBoundsPadding;

    pFaceCache = &FaceCache[pColCache->FirstFace];
    Faces = pColCache->Faces;

    // The cache supplies the bounds. Read vertices and face flags from the
    // current model, and return the model's own face pointer on a hit.
    pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
    NumNormals = pModel->NumNormals;
    pVerts = pModel->Vertices;
    Normals = pModel->Vertices + pModel->NumVertices;
    pFace = M3dFace_First(Normals, NumNormals);
    tNear = pInfo->tNear;
    CollidedTriggerModel = NoCollidedModel;

    for (Sint32 i = 0; i < Faces;
         ++i,
         ++pFaceCache,
         pFace += FACELEN(*pFace))
    {
        // Contact at either end of a padded interval counts as overlap.
        if (pFaceCache->YMin <= YMax && pFaceCache->YMax >= YMin &&
            pFaceCache->XMin <= XMax && pFaceCache->XMax >= XMin &&
            pFaceCache->ZMin <= ZMax && pFaceCache->ZMax >= ZMin)
        {
            // Reject any forbidden bit or any missing required bit.
            if ((pFace[CFACE_NORMAL] & M3dColij_OneMask) ||
                ~(pFace[CFACE_NORMAL] | M3dColij_ZeroMask))
                continue;
            // Nothing is left of the two bits when the face is non-solid and is
            // not a trigger. Such a face does not stop the line.
            if (((M3dFace_SurfaceFlags(pFace) & (FU_NONCOLLIDABLE | FU_TRIGGERZONE)) ^
                 FU_NONCOLLIDABLE) == 0)
                continue;

            const SFace &header = M3dFace_Header(pFace);
            const Uint16 FaceFlags = header.Flags;
            const Uint8 *pVertexIndex = header.vertexIndices;
            Sint32 Nx = Normals[M3dFace_NormalIndex(header)].vx;
            Sint32 Ny = Normals[M3dFace_NormalIndex(header)].vy;
            Sint32 Nz = Normals[M3dFace_NormalIndex(header)].vz;

            Sint32 x0 = pVerts[pVertexIndex[0]].vx;
            Sint32 y0 = pVerts[pVertexIndex[0]].vy;
            Sint32 z0 = pVerts[pVertexIndex[0]].vz;

            // Subtract the whole-unit item position from both endpoints.
            Sint32 L0x = (pInfo->StartCoords.vx >> FRACBITS) - (pItem->Position.vx >> FRACBITS);
            Sint32 L0y = (pInfo->StartCoords.vy >> FRACBITS) - (pItem->Position.vy >> FRACBITS);
            Sint32 L0z = (pInfo->StartCoords.vz >> FRACBITS) - (pItem->Position.vz >> FRACBITS);
            Sint32 L1x = (pInfo->EndCoords.vx >> FRACBITS) - (pItem->Position.vx >> FRACBITS);
            Sint32 L1y = (pInfo->EndCoords.vy >> FRACBITS) - (pItem->Position.vy >> FRACBITS);
            Sint32 L1z = (pInfo->EndCoords.vz >> FRACBITS) - (pItem->Position.vz >> FRACBITS);

            Sint32 LineLen = pInfo->Length;
            Sint32 s0 = Nx * (L0x - x0) + Ny * (L0y - y0) + Nz * (L0z - z0);
            Sint32 s1 = Nx * (L1x - x0) + Ny * (L1y - y0) + Nz * (L1z - z0);

            // Accept a front-to-back crossing, including either endpoint. A line
            // that lies in the plane has no single crossing point.
            if (s0 < 0 || s1 > 0 || (s0 == 0 && s1 == 0))
                continue;

            Sint32 x1 = pVerts[pVertexIndex[1]].vx;
            Sint32 y1 = pVerts[pVertexIndex[1]].vy;
            Sint32 z1 = pVerts[pVertexIndex[1]].vz;
            Sint32 x2 = pVerts[pVertexIndex[2]].vx;
            Sint32 y2 = pVerts[pVertexIndex[2]].vy;
            Sint32 z2 = pVerts[pVertexIndex[2]].vz;

            Sint32 x3, y3, z3;
            // Test the edges in coordinates relative to the start of the line.
            long long Dx, Dy, Dz;
            Sint32 V0x, V0y, V0z;
            Sint32 V1x, V1y, V1z;
            Sint32 V2x, V2y, V2z;
            Sint32 V3x, V3y, V3z;
            long long S0, S1, S2, S3;
            Sint32 contained;

            // Only quads have a fourth point to read. Triangles still translate
            // x3, y3 and z3 below but never use the result.
            if (!(FaceFlags & FACEFLAGS_TRIANGLE))
            {
                x3 = pVerts[pVertexIndex[3]].vx;
                y3 = pVerts[pVertexIndex[3]].vy;
                z3 = pVerts[pVertexIndex[3]].vz;
            }

            Dx = L1x - L0x;
            Dy = L1y - L0y;
            Dz = L1z - L0z;

            V0x = x0 - L0x;
            V0y = y0 - L0y;
            V0z = z0 - L0z;

            V1x = x1 - L0x;
            V1y = y1 - L0y;
            V1z = z1 - L0z;

            V2x = x2 - L0x;
            V2y = y2 - L0y;
            V2z = z2 - L0z;

            V3x = x3 - L0x;
            V3y = y3 - L0y;
            V3z = z3 - L0z;
            contained = 0;

            // Each signed edge test is D dot (Va cross Vb). Zero includes the edge.
            // Wind triangles 2 -> 0 -> 1 -> 2 and quads 2 -> 0 -> 1 -> 3 -> 2.
            if (FaceFlags & FACEFLAGS_TRIANGLE)
            {
                S0 =
                    Dx * (V2y * V0z - V2z * V0y) +
                    Dy * (V2z * V0x - V2x * V0z) +
                    Dz * (V2x * V0y - V2y * V0x);
                S1 =
                    Dx * (V0y * V1z - V0z * V1y) +
                    Dy * (V0z * V1x - V0x * V1z) +
                    Dz * (V0x * V1y - V0y * V1x);
                S2 =
                    Dx * (V1y * V2z - V1z * V2y) +
                    Dy * (V1z * V2x - V1x * V2z) +
                    Dz * (V1x * V2y - V1y * V2x);

                if (S0 >= 0 && S1 >= 0 && S2 >= 0)
                    contained = 1;
            }
            else
            {
                S0 =
                    Dx * (V2y * V0z - V2z * V0y) +
                    Dy * (V2z * V0x - V2x * V0z) +
                    Dz * (V2x * V0y - V2y * V0x);
                S1 =
                    Dx * (V0y * V1z - V0z * V1y) +
                    Dy * (V0z * V1x - V0x * V1z) +
                    Dz * (V0x * V1y - V0y * V1x);
                S2 =
                    Dx * (V1y * V3z - V1z * V3y) +
                    Dy * (V1z * V3x - V1x * V3z) +
                    Dz * (V1x * V3y - V1y * V3x);
                S3 =
                    Dx * (V3y * V2z - V3z * V2y) +
                    Dy * (V3z * V2x - V3x * V2z) +
                    Dz * (V3x * V2y - V3y * V2x);

                if (S0 >= 0 && S1 >= 0 && S2 >= 0 && S3 >= 0)
                    contained = 1;
            }

            if (contained)
            {
                // Model records an intersected face even for a trigger or
                // a solid face farther away than the current nearest hit.
                pInfo->Model = pItem->Model;

                // Triggers leave the nearest solid hit unchanged.
                if (header.surfaceFlags & FU_TRIGGERZONE)
                {
                    if (pInfo->RecordTriggerZoneHits)
                        CollidedTriggerModel = pItem->Model;
                    continue;
                }

                Sint32 Qx, Qy, Qz;
                // How far along the line the plane is crossed.
                Sint32 t = M3dMaths_MulDiv64(s0, LineFractionOne, s0 - s1);

                if (t >= tNear)
                    continue;

                // Take the same fraction of the line along each axis. Only
                // positive numbers can be scaled, so put the signs aside.
                Sint32 xd = pInfo->EndCoords.vx - pInfo->StartCoords.vx;
                Sint32 yd = pInfo->EndCoords.vy - pInfo->StartCoords.vy;
                Sint32 zd = pInfo->EndCoords.vz - pInfo->StartCoords.vz;

                Sint32 sxd = xd < 0 ? -1 : 1;
                xd = Abs(xd);

                Sint32 syd = yd < 0 ? -1 : 1;
                yd = Abs(yd);

                Sint32 szd = zd < 0 ? -1 : 1;
                zd = Abs(zd);

                Sint32 xd1 = sxd * M3dMaths_MulDiv64(xd, t, LineFractionOne);
                Sint32 yd1 = syd * M3dMaths_MulDiv64(yd, t, LineFractionOne);
                Sint32 zd1 = szd * M3dMaths_MulDiv64(zd, t, LineFractionOne);

                Qx = pInfo->StartCoords.vx + xd1;
                Qy = pInfo->StartCoords.vy + yd1;
                Qz = pInfo->StartCoords.vz + zd1;

                tNear = t;
                pInfo->tNear = t;
                pInfo->Position.vx = Qx;
                pInfo->Position.vy = Qy;
                pInfo->Position.vz = Qz;
                pInfo->pItem = pItem;
                pInfo->pFace = pFace;
                pInfo->Model = pItem->Model;
                // Mips_FixMul removes 12 of the fraction bits.
                pInfo->Distance =
                    Mips_FixMul(LineLen, t) >> (LineFractionBits - FRACBITS);

                // Only the address of the normal is kept until the query is done.
                // The loader has shifted its index left by three.
                *(SVECTOR **)&NearestHit.Normal = &Normals[M3dFace_NormalIndex(header)];
                NearestHit.pFace = pFace;
            }
        }
    }

    if (CollidedTriggerModel != NoCollidedModel)
    {
        Sint32 i = Spool_GetEnvIndex(pItem->Region);
        OtherEnvIndex = i ^ 1;
        TriggerCollisionCheck = 0;
        Trig_TriggerCommandPoint(
            EnvModelChecksums[i][CollidedTriggerModel], true);
    }
}

/**
 * Checks whether a face span fits at the circular cache tail.
 *
 * @param faces Number of face records to append.
 * @return True when the span can be added without overlapping live data.
 */
bool FitFacesAtCacheEnd(Sint32 faces)
{
    if (ItemCacheIndex >= ITEMCACHESIZE)
        ItemCacheIndex = 0;

    if (ItemCacheIndex == ItemCacheStart)
        return false;

    if (FaceCacheStart < FaceCacheIndex && FaceCacheIndex + faces > FACECACHESIZE)
        FaceCacheIndex = 0;

    // The next span may end at the oldest live face but cannot overlap it.
    if (FaceCacheIndex <= FaceCacheStart && FaceCacheIndex + faces > FaceCacheStart)
        return false;

    return true;
}

/**
 * Removes the oldest item and its face span from the circular cache.
 */
void RemoveFacesFromCache(void)
{
    ItemCache[ItemCacheStart].pItem = 0;
    ItemCacheStart++;
    if (ItemCacheStart >= ITEMCACHESIZE)
        ItemCacheStart = 0;

    if (ItemCacheStart == ItemCacheIndex)
    {
        ItemCacheStart = EmptyCache;
        ItemCacheIndex = 0;
        FaceCacheStart = EmptyCache;
        FaceCacheIndex = 0;
        return;
    }

    FaceCacheStart = ItemCache[ItemCacheStart].FirstFace;
}

/**
 * Tests a null-terminated item list using the circular collision-face cache.
 *
 * @param ppItem Null-terminated array of environment item pointers.
 * @param pInfo Prepared line query updated with the nearest collision.
 */
void M3dColij_LineToItemZoned(Item **ppItem, SLineInfo *pInfo)
{
    if (!ppItem)
        return;

    if (pInfo->Length == 0)
        return;

    gte_SetRotMatrix(&pInfo->WorldCst);
    M3dAsm_LineColijPreprocessItemsZoned(
        ppItem, 0, pInfo, pInfo->Inquiry);

    for (; *ppItem; ++ppItem)
    {
        if ((*ppItem)->Inquiry != pInfo->Inquiry)
        {
            Item *pItem;
            Sint32 i;

            (*ppItem)->Inquiry = pInfo->Inquiry;
            pItem = *ppItem;
            for (i = 0; i < ITEMCACHESIZE; ++i)
            {
                if (ItemCache[i].pItem == pItem)
                    break;
            }

            if (i != ITEMCACHESIZE)
            {
                M3dColij_LineToThisItemCached(
                    pItem, pInfo, &ItemCache[i]);
            }
            else
            {
                SModel *pModel;
                Sint32 Faces;
                Sint32 ItemX;
                Sint32 ItemY;
                Sint32 ItemZ;
                Sint32 NumFaces;
                Sint32 NumNormals;
                SVECTOR *Normals;
                const SVECTOR *pVertices;
                Uint32 *pFaceX;
                SFaceCache *pFaceCache;

                pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
                Faces = pModel->NumFaces;

                while (!FitFacesAtCacheEnd(Faces))
                    RemoveFacesFromCache();

                ItemCache[ItemCacheIndex].pItem = pItem;
                ItemCache[ItemCacheIndex].pModel = pModel;
                ItemCache[ItemCacheIndex].Faces = Faces;
                ItemCache[ItemCacheIndex].FirstFace = FaceCacheIndex;

                if (ItemCacheStart == EmptyCache)
                    ItemCacheStart = ItemCacheIndex;
                if (FaceCacheStart == EmptyCache)
                    FaceCacheStart = FaceCacheIndex;

                pFaceCache = &FaceCache[FaceCacheIndex];
                FaceCacheIndex += Faces;

                ItemX = pItem->Position.vx;
                ItemY = pItem->Position.vy;
                ItemZ = pItem->Position.vz;

                NumFaces = pModel->NumFaces;
                pVertices = pModel->Vertices;
                Normals = pModel->Vertices + pModel->NumVertices;
                NumNormals = pModel->NumNormals;
                pFaceX = M3dFace_First(Normals, NumNormals);

                for (Sint32 i = 0; i < NumFaces; i++)
                {
                    const SFace &header = M3dFace_Header(pFaceX);
                    const Uint8 *pVertexIndex = header.vertexIndices;
                    pFaceCache->Flags = header.Flags;

                    Sint32 z0 = pVertices[pVertexIndex[0]].vz;
                    Sint32 xmin = pVertices[pVertexIndex[0]].vx;
                    Sint32 ymin = pVertices[pVertexIndex[0]].vy;
                    Sint32 zmin = z0;
                    Sint32 xmax = xmin;
                    Sint32 ymax = ymin;
                    Sint32 zmax = zmin;

                    Sint32 x1 = pVertices[pVertexIndex[1]].vx;
                    Sint32 y1 = pVertices[pVertexIndex[1]].vy;
                    Sint32 z1 = pVertices[pVertexIndex[1]].vz;

                    Sint32 x2 = pVertices[pVertexIndex[2]].vx;
                    Sint32 y2 = pVertices[pVertexIndex[2]].vy;
                    Sint32 z2 = pVertices[pVertexIndex[2]].vz;

                    if (x1 > xmax) xmax = x1;
                    if (x2 > xmax) xmax = x2;
                    if (y1 > ymax) ymax = y1;
                    if (y2 > ymax) ymax = y2;
                    if (z1 > zmax) zmax = z1;
                    if (z2 > zmax) zmax = z2;

                    if (x1 < xmin) xmin = x1;
                    if (x2 < xmin) xmin = x2;
                    if (y1 < ymin) ymin = y1;
                    if (y2 < ymin) ymin = y2;
                    if (z1 < zmin) zmin = z1;
                    if (z2 < zmin) zmin = z2;

                    // The loader repeats index 2 in slot 3 on triangles.
                    // Only a quad can extend the bounds with this vertex.
                    Sint32 x3 = pVertices[pVertexIndex[3]].vx;
                    Sint32 y3 = pVertices[pVertexIndex[3]].vy;
                    Sint32 z3 = pVertices[pVertexIndex[3]].vz;

                    if (!(header.Flags & FACEFLAGS_TRIANGLE))
                    {
                        if (x3 > xmax) xmax = x3;
                        if (y3 > ymax) ymax = y3;
                        if (z3 > zmax) zmax = z3;
                        if (x3 < xmin) xmin = x3;
                        if (y3 < ymin) ymin = y3;
                        if (z3 < zmin) zmin = z3;
                    }

                    xmin *= ONE;
                    ymin *= ONE;
                    zmin *= ONE;
                    xmax *= ONE;
                    ymax *= ONE;
                    zmax *= ONE;

                    xmin += ItemX;
                    ymin += ItemY;
                    zmin += ItemZ;
                    xmax += ItemX;
                    ymax += ItemY;
                    zmax += ItemZ;

                    pFaceCache->XMin = xmin;
                    pFaceCache->YMin = ymin;
                    pFaceCache->ZMin = zmin;
                    pFaceCache->XMax = xmax;
                    pFaceCache->YMax = ymax;
                    pFaceCache->ZMax = zmax;

                    ++pFaceCache;
                    pFaceX += FACELEN(*pFaceX);
                }

                M3dColij_LineToThisItemCached(
                    pItem, pInfo, &ItemCache[ItemCacheIndex]);

                ++ItemCacheIndex;
                if (ItemCacheIndex == ITEMCACHESIZE)
                    ItemCacheIndex = 0;
            }
        }
    }
}

/**
 * Fills in the surface normal of a completed line query.  When the query
 * hit an item, the nearest hit face's model-space normal is rotated by that
 * item's orientation and stored in the query.
 *
 * @param pInfo Completed line query whose normal is transformed in place.
 * @return One if the query hit an item; otherwise zero.
 */
Sint32 M3dColij_GetLineInfo(SLineInfo *pInfo)
{
    if (pInfo->pItem)
    {
        M3dMaths_RotMatrixYXZ(
            M3dMaths_GteAngles(pInfo->pItem->Angles), &Tfm);
        gte_SetRotMatrix(&Tfm);
        gte_ldv0(*(SVECTOR **)&NearestHit.Normal);
        gte_rtv0();
        gte_stsv(&pInfo->Normal);
        return 1;
    }

    return 0;
}

/**
 * Tests one environment item against a prepared collision segment.
 *
 * @param pItem Environment item and model instance to test.
 * @param pInfo Prepared line query updated when the model has a nearer hit.
 */
void M3dColij_LineToThisItem(Item *pItem, SLineInfo *pInfo)
{
    // The bits for all sides of the line: before its start, past its end, and
    // either way beside it in two directions. The line misses a model whose
    // vertices all have one of them.
    enum { LineClipMask = 0x060f };
    VECTOR PosnRelStart;
    Uint16 And;
    SModel *pModel;
    SProjectedVertex *pVertices;

    gte_SetColorMatrix(&pInfo->WorldCst);

    pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];

    enum { ScratchVertexCount = ScratchpadBytes / sizeof(SProjectedVertex) };
    if (pModel->NumVertices <= ScratchVertexCount)
        pVertices = (SProjectedVertex *)getScratchAddr(0);
    else
        pVertices = ProjectedVertices;

    if (pItem->Angles.vx == 0 &&
        pItem->Angles.vy == 0 &&
        pItem->Angles.vz == 0 &&
        !(pItem->Flags & ITEMFLAGS_SCALED))
    {
        PosnRelStart.vx =
            (pItem->Position.vx - pInfo->StartCoords.vx) >> FRACBITS;
        PosnRelStart.vy =
            (pItem->Position.vy - pInfo->StartCoords.vy) >> FRACBITS;
        PosnRelStart.vz =
            (pItem->Position.vz - pInfo->StartCoords.vz) >> FRACBITS;

        m3d_ZeroTransVector();
    }
    else
    {
        if (pInfo->DropDown)
        {
            Tfm.t[0] =
                (pItem->Position.vx - pInfo->StartCoords.vx) >> FRACBITS;
            Tfm.t[1] =
                (pInfo->StartCoords.vz - pItem->Position.vz) >> FRACBITS;
            Tfm.t[2] =
                (pItem->Position.vy - pInfo->StartCoords.vy) >> FRACBITS;
        }
        else
        {
            Tfm.t[0] =
                (pItem->Position.vx - pInfo->StartCoords.vx) >> FRACBITS;
            Tfm.t[1] =
                (pItem->Position.vy - pInfo->StartCoords.vy) >> FRACBITS;
            Tfm.t[2] =
                (pItem->Position.vz - pInfo->StartCoords.vz) >> FRACBITS;

            gte_ldlv0(&Tfm.t[0]);
            gte_lcv0();
            gte_stlvnl(&Tfm.t[0]);
        }

        gte_SetTransMatrix(&Tfm);

        PosnRelStart.vx = 0;
        PosnRelStart.vy = 0;
        PosnRelStart.vz = 0;

        if (pItem->Angles.vx || pItem->Angles.vy || pItem->Angles.vz)
        {
            M3dMaths_RotMatrixYXZ(
                M3dMaths_GteAngles(pItem->Angles), &Tfm);
            if (pItem->Flags & ITEMFLAGS_SCALED)
                M3dMaths_ScaleMatrix(pItem, &Tfm);
            M3dMaths_MulLcmMatrix(&Tfm, &Tfm);
            gte_SetColorMatrix(&Tfm);
        }
        else
        {
            M3dMaths_SetIdentityRotation(&Tfm);
            M3dMaths_ScaleMatrix(pItem, &Tfm);
            M3dMaths_MulLcmMatrix(&Tfm, &Tfm);
            gte_SetColorMatrix(&Tfm);
        }
    }

    And = M3dAsm_LineColijProcessVertices(
        pModel, pVertices, pInfo->Length, &PosnRelStart);

    if (And & LineClipMask)
        return;

    CollidedTriggerModel = NoCollidedModel;
    M3dAsm_LineColijProcessFaces(
        pModel, pVertices, pInfo, pItem);

    if (CollidedTriggerModel != NoCollidedModel)
    {
        Sint32 i = Spool_GetEnvIndex(pItem->Region);
        OtherEnvIndex = i ^ 1;
        TriggerCollisionCheck = 0;
        Trig_TriggerCommandPoint(
            EnvModelChecksums[i][CollidedTriggerModel], true);
    }
}

/**
 * Tests a fixed-point line segment against a linked list of body spheres.
 *
 * @param OldPos Segment start in 20.12 world coordinates.
 * @param NewPos Segment end in 20.12 world coordinates.
 * @param ColijPos Receives the point of the line nearest to the center of the body
 *                 that is hit; left as it is when none is.
 * @param pBody First body in the linked collision list.
 * @param pIgnore Body excluded from the query, if any.
 * @param ScaleFactor Fixed-point scale applied to each body's minor radius.
 * @return The closest intersected body, or null when there is no hit.
 */
CBody *M3dColij_LineToSphere(const CVector &OldPos, const CVector &NewPos, CVector &ColijPos, CBody *pBody, CBody *pIgnore, Sint32 ScaleFactor)
{
    Sint32 Radius;
    Sint32 RadiusSquared;
    Sint32 Length;
    Sint32 DotProd;
    CVector DirectionVec;
    CVector MinCoords;
    CVector MaxCoords;
    CVector SquareVec;
    VECTOR OldToCentre;
    VECTOR NewToCentre;
    SVECTOR DirVecShort;

    NearestHit.Dist = INT_MAX;
    pBodyHit = 0;

    DirectionVec = (NewPos - OldPos) >> FRACBITS;
    gte_ldlvl(&DirectionVec);
    gte_sqr0();
    gte_stlvnl(&SquareVec);
    Length = M3dMaths_SquareRoot0(
        SquareVec.vx + SquareVec.vy + SquareVec.vz);

    if (Length == 0)
        return 0;

    DirectionVec = (DirectionVec << FRACBITS) / Length;
    gte_ldopv1(&DirectionVec);

    COPYVEC(DirVecShort, DirectionVec);
    gte_ldsvllrow0(&DirVecShort);

    if (OldPos.vx < NewPos.vx)
    {
        MinCoords.vx = OldPos.vx;
        MaxCoords.vx = NewPos.vx;
    }
    else
    {
        MinCoords.vx = NewPos.vx;
        MaxCoords.vx = OldPos.vx;
    }

    if (OldPos.vy < NewPos.vy)
    {
        MinCoords.vy = OldPos.vy;
        MaxCoords.vy = NewPos.vy;
    }
    else
    {
        MinCoords.vy = NewPos.vy;
        MaxCoords.vy = OldPos.vy;
    }

    if (OldPos.vz < NewPos.vz)
    {
        MinCoords.vz = OldPos.vz;
        MaxCoords.vz = NewPos.vz;
    }
    else
    {
        MinCoords.vz = NewPos.vz;
        MaxCoords.vz = OldPos.vz;
    }

    for (; pBody; pBody = (CBody *)pBody->mNextItem)
    {
        if (!(pBody->mCBodyFlags & CBody::CBODY_ZOMBIE) && pBody != pIgnore)
        {
            Radius = pBody->mRMinor * ScaleFactor;

            if (MinCoords.vx <= pBody->mPos.vx + Radius &&
                pBody->mPos.vx - Radius <= MaxCoords.vx &&
                MinCoords.vy <= pBody->mPos.vy + Radius &&
                pBody->mPos.vy - Radius <= MaxCoords.vy &&
                MinCoords.vz <= pBody->mPos.vz + Radius &&
                pBody->mPos.vz - Radius <= MaxCoords.vz)
            {
                OldToCentre.vx =
                    (pBody->mPos.vx - OldPos.vx) >> FRACBITS;
                OldToCentre.vy =
                    (pBody->mPos.vy - OldPos.vy) >> FRACBITS;
                OldToCentre.vz =
                    (pBody->mPos.vz - OldPos.vz) >> FRACBITS;

                gte_ldopv2(&OldToCentre);
                gte_op12();
                gte_sqr0();
                gte_stlvnl(&SquareVec);

                RadiusSquared = (Radius >> FRACBITS) * (Radius >> FRACBITS);
                if (SquareVec.vx + SquareVec.vy + SquareVec.vz <
                    RadiusSquared)
                {
                    gte_ldlv0(&OldToCentre);
                    gte_llv0();
                    gte_stlvnl0(&DotProd);

                    if (DotProd < NearestHit.Dist)
                    {
                        if (DotProd < 0)
                        {
                            gte_ldlvl(&OldToCentre);
                            gte_sqr0();
                            gte_stlvnl(&SquareVec);

                            if (RadiusSquared <=
                                SquareVec.vx + SquareVec.vy + SquareVec.vz)
                                continue;
                        }
                        else if (Length < DotProd)
                        {
                            NewToCentre.vx =
                                (pBody->mPos.vx - NewPos.vx) >> FRACBITS;
                            NewToCentre.vy =
                                (pBody->mPos.vy - NewPos.vy) >> FRACBITS;
                            NewToCentre.vz =
                                (pBody->mPos.vz - NewPos.vz) >> FRACBITS;

                            gte_ldlvl(&NewToCentre);
                            gte_sqr0();
                            gte_stlvnl(&SquareVec);

                            if (RadiusSquared <=
                                SquareVec.vx + SquareVec.vy + SquareVec.vz)
                                continue;
                        }

                        NearestHit.Dist = DotProd;
                        pBodyHit = pBody;
                    }
                }
            }
        }
    }

    if (pBodyHit)
    {
        gte_ldlvl(&DirectionVec);
        gte_lddp(NearestHit.Dist);
        gte_gpf12();
        gte_stlvnl(&ColijPos);
        ColijPos <<= FRACBITS;
        ColijPos += OldPos;
    }

    return pBodyHit;
}
