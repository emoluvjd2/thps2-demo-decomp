// Line-collision queries against items and body spheres, with the face cache.
// Object: M3DCOLIJ.CPP, text 0x8008FFC0-0x800927E4

#include "M3DCOLIJ.h"
#include "M3DCOLIJMASKS.h"
#include "ENVIROLIST.h"
#include "BODYLISTS.h"
#include "SPOOL.h"
#include "SPOOLENV.h"
#include "PROJECTEDVERTICES.h"
#include "SMODEL.h"
#include "PSXREGION.h"
#include "M3D.h"
#include "M3DFACE.h"
#include "SLIGHT.h"
#include "CBODY.h"
#include "CVECTOROPS.h"
#include "M3DASM.h"
#include "TRIG.h"
#include "M3DMATHS.h"
#include "SQUAREDLENGTH.h"
#include "MIPS.h"
#include "SCRATCHPAD.h"
#include <LIMITS.H>
#include <MEMORY.H>
#include <INLINE_C.H>
#include "gte_extensions.h"

/** One cached item's model and contiguous face span. */
struct SColCache {
    Item *pItem;
    SModel *pModel;
    int Faces;
    int FirstFace;
};

/** One cached face's flags and world-space bounding box. */
struct SFaceCache {
    int Flags;
    int XMin;
    int YMin;
    int ZMin;
    int XMax;
    int YMax;
    int ZMax;
};

/** Pass an item's packed angles to the GTE maths routines as an SVECTOR. */
static inline SVECTOR *M3dColij_GteAngles(SVector *angles)
{
    return reinterpret_cast<SVECTOR *>(angles);
}

/** Nearest collision found by a line or sphere query. */
struct SHit {
    Item *pItem;
    unsigned int *pFace;
    CVector Normal;
    CVector PolyCentre;
    int Dist;
};

/** Nearest hit recorded by the most recent line or sphere collision query. */
SHit NearestHit;

/** A line hit stores the model normal address in the first word of SHit::Normal. */
static inline const SVECTOR *LoadLineNormal(const CVector &slot)
{
    const SVECTOR *normal;
    memcpy(&normal, &slot.vx, sizeof(normal));
    return normal;
}

/** Keep the face's normal by address until the closest line hit is known. */
static inline void SaveLineNormal(CVector &slot, const SVECTOR *normal)
{
    memcpy(&slot.vx, &normal, sizeof(normal));
}

/** Collision-query state shared by the line and face cache paths. */
Uint16 Inquiry = USHRT_MAX;
int CameraCollisionCheck = 0;
int BaddyCollisionCheck = 0;
int BulletCollisionCheck = 0;
int TriggerCollisionCheck = 0;
int LineOfSightCheck = 0;
int ItemCacheIndex = 0;
int ItemCacheStart = -1;
int FaceCacheIndex = 0;
int FaceCacheStart = -1;
int BB_Hit = 0;
int BB_Miss = 0;
int BB_PolyHit = 0;
int BB_PolyMiss = 0;
int DebugCol = 0;
Uint32 M3dColij_ZeroMask = 0;
Uint32 M3dColij_OneMask = 0;
Uint32 M3dColij_ZeroOneMask = 0;
CBody *pBodyHit = 0;
int CollidedTriggerModel = 0;

/** Global line-collision query record. */
SLineInfo GColInfo = {0};

void M3dColij_LineToThisItem(Item *pItem, SLineInfo *pInfo);

// Collision transform and caches
MATRIX Tfm = {0};
enum { ItemCacheCapacity = 20, FaceCacheCapacity = 500 };
SColCache ItemCache[ItemCacheCapacity] = {{0}};
SFaceCache FaceCache[FaceCacheCapacity] = {{0}};

// Functions

/**
 * Advance the 16-bit collision inquiry counter.  When it wraps to zero it
 * restarts at 1 and clears the inquiry stamp of every item in EnviroList and
 * EnvironmentalObjectList.
 *
 * Address:   0x8008FFC0
 * NextInquiry(void)
 */
void NextInquiry(void)
{
    Inquiry = Inquiry + 1;
    if (Inquiry == 0)
    {
        Item *pItem = EnviroList;
        Inquiry = 1;
        while (pItem)
        {
            pItem->Inquiry = 0;
            pItem = pItem->NextItem;
        }
        // The scene and gameplay lists share the inquiry and next-link offsets.
        pItem = reinterpret_cast<Item *>(EnvironmentalObjectList);
        while (pItem)
        {
            pItem->Inquiry = 0;
            pItem = pItem->NextItem;
        }
    }
}

// World coordinates and Mips_FixMul use 12 fractional bits. The hit
// fraction has 14, with zero at the start and one at the end.
enum {
    LineFixedBits = 12,
    // The squared length needs an even shift in the range 0 to 30.
    EvenShiftMask = 0x1e,
    LineFractionBits = 14,
    LineFractionOne = 1 << LineFractionBits,
    LineBoundsPadding = 4 << LineFixedBits
};

// Line arithmetic keeps the low word, then reads its sign on the PS1.
// Unsigned operands keep intermediate overflow defined.

/** Add two line quantities with 32-bit wraparound. */
static inline Sint32 LineSum(Uint32 a, Uint32 b)
{
    return a + b;
}

/** Subtract two coordinates or plane distances with 32-bit wraparound. */
static inline Sint32 LineDelta(Uint32 end, Uint32 start)
{
    return end - start;
}

/** Subtract the 20.12 coordinates before rounding down to whole units. */
static inline int WholeLineDelta(int end, int start)
{
    return LineDelta(end, start) >> LineFixedBits;
}

/** Round each endpoint and the item origin separately for the cached face test. */
static inline int CachedLineCoordinate(int point, int origin)
{
    return (point >> LineFixedBits) - (origin >> LineFixedBits);
}

/** Scale the low word as the PS1 does, including negative components. */
static inline Sint32 LineShift(Uint32 value, int bits)
{
    return value << bits;
}

/** Store one axis of the inclusive bounds of a line segment. */
static inline void LineBounds(const int &start, const int &end, int &minimum, int &maximum)
{
    if (start < end)
    {
        minimum = start;
        maximum = end;
    }
    else
    {
        minimum = end;
        maximum = start;
    }
}

/**
 * Builds the collision-segment transform, bounds, length, and inquiry stamp.
 *
 * @param pInfo Collision query initialized in place.
 */
void M3dColij_InitLineInfo(SLineInfo *pInfo)
{
    short *pShort;
    SVECTOR L;
    SVECTOR AbsL;
    Vector *p0;
    Vector *p1;

    pInfo->pItem = 0;
    pInfo->pFace = 0;
    pInfo->Distance = INT_MAX;
    pInfo->tNear = INT_MAX;
    pInfo->Model = -1;
    pInfo->RecordTriggerZoneHits = 0;
    pInfo->DropDown = 0;

    // Length uses signed halfword deltas. Bounds below use the full endpoints.
    L.vx = WholeLineDelta(pInfo->EndCoords.vx, pInfo->StartCoords.vx);
    L.vy = WholeLineDelta(pInfo->EndCoords.vy, pInfo->StartCoords.vy);
    L.vz = WholeLineDelta(pInfo->EndCoords.vz, pInfo->StartCoords.vz);

    // Normalize squared lengths with an even shift so the root scales exactly.
    int lzc;
    int Shift1;
    int Shift2;
    int s1;
    int s2;
    int s1Norm;
    int s2Norm;
    int r1Norm;
    int r2Norm;
    short Cos;
    short Sin;

    // The two signed halfword squares fit separately. Their sum can reach 2^31.
    const Uint32 xSquared = L.vx * L.vx;
    const Uint32 zSquared = L.vz * L.vz;
    s1 = xSquared + zSquared;

    if (s1)
    {
        gte_ldlzc(s1);
        gte_nop();
        gte_nop();
        gte_stlzc(&lzc);
        Shift1 = (lzc - 1) >> 1;

        s1Norm = LineShift(s1, (lzc - 1) & EvenShiftMask);
        r1Norm = M3dMaths_SquareRoot0(s1Norm);

        Sin = LineShift(L.vx, LineFixedBits + Shift1) / r1Norm;
        Cos = LineShift(L.vz, LineFixedBits + Shift1) / r1Norm;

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

        const Uint32 ySquared = L.vy * L.vy;
        s2 = s1 + ySquared;

        gte_ldlzc(s2);
        gte_nop();
        gte_nop();
        gte_stlzc(&lzc);
        Shift2 = (lzc - 1) >> 1;

        s2Norm = LineShift(s2, (lzc - 1) & EvenShiftMask);
        r2Norm = M3dMaths_SquareRoot0(s2Norm);
        pInfo->Length = r2Norm >> Shift2;

        Sin = LineShift(L.vy, LineFixedBits + Shift2) / r2Norm;
        Cos = LineShift(r1Norm, LineFixedBits) / LineShift(r2Norm, Shift1 - Shift2);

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

    LineBounds(p0->vx, p1->vx, pInfo->MinCoords.vx, pInfo->MaxCoords.vx);
    LineBounds(p0->vy, p1->vy, pInfo->MinCoords.vy, pInfo->MaxCoords.vy);
    LineBounds(p0->vz, p1->vz, pInfo->MinCoords.vz, pInfo->MaxCoords.vz);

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

        do
        {
            if (pItem->Inquiry != pInfo->Inquiry)
            {
                pItem->Inquiry = pInfo->Inquiry;
                M3dColij_LineToThisItem(pItem, pInfo);
            }
            pItem = pItem->NextItem;
        } while (pItem);
    }
}

/**
 * Resets the collision-cache cursors and clears every cached item.
 */
void M3dColij_FlushCache(void)
{
    int i;

    ItemCacheIndex = 0;
    ItemCacheStart = -1;
    FaceCacheIndex = 0;
    FaceCacheStart = -1;

    for (i = 0; i < ItemCacheCapacity; ++i)
        ItemCache[i].pItem = 0;
}

/** Return the magnitude of one fixed-point line displacement. */
static inline int LineMagnitude(int value)
{
    const Uint32 mask = value >> 31;
    return (value ^ mask) - mask;
}

/** Round a 20.12 bound down to a whole unit and add the query margin. */
static inline int PaddedBound(int coordinate, int margin)
{
    const Uint32 wholeUnits = coordinate >> LineFixedBits;
    return (wholeUnits << LineFixedBits) + margin;
}

/** Compute the signed plane test with the PSX's 32-bit products and sum. */
static inline Sint32 PlaneDistance(Uint32 nx, Uint32 ny, Uint32 nz,
                                   Uint32 x, Uint32 y, Uint32 z)
{
    return nx * x + ny * y + nz * z;
}

/** Return the unsigned displacement before applying its original sign. */
static inline Uint32 ScaledMagnitude(int magnitude, int t)
{
    return M3dMaths_MulDiv64(magnitude, t, LineFractionOne);
}

/** Wrap the cross product to a signed word before the 64-bit dot product. */
static inline Sint32 CrossComponent(Uint32 ax, Uint32 ay, Uint32 bx, Uint32 by)
{
    return ax * by - ay * bx;
}

/** A point on an edge counts as inside the triangle. */
static inline bool InsideTriangle(long long side0, long long side1, long long side2)
{
    if (side0 < 0 || side1 < 0)
        return false;
    return side2 >= 0;
}

/** A non-solid face still participates in line queries if it is a trigger. */
static inline bool SkipLineFace(Uint32 flags)
{
    return (flags & M3dFace_NonSolid) && !(flags & M3dFace_Trigger);
}

/**
 * Tests a prepared line segment against the faces cached for one item.
 *
 * Broad-phase face bounds and face masks reject irrelevant polygons first.
 * Surviving faces are tested against their plane and then against each signed
 * edge.  The nearest solid hit updates the query, while trigger faces defer a
 * command-point notification until the cache scan is complete.
 *
 * Address: 0x80090498
 * M3dColij_LineToThisItemCached(Item *, SLineInfo *, SColCache *)
 *
 * @param pItem Item whose model owns the cached faces.
 * @param pInfo Prepared line query updated when a nearer face is found.
 * @param pColCache Cache span describing the item's face records.
 */
void M3dColij_LineToThisItemCached(Item *pItem, SLineInfo *pInfo, SColCache *pColCache)
{
    // The cached test retains the original local used by LineToThisItem.
    VECTOR PosnRelStart;
    SModel *pModel;

    int XMin = pInfo->MinCoords.vx;
    int YMin = pInfo->MinCoords.vy;
    int ZMin = pInfo->MinCoords.vz;
    int XMax = pInfo->MaxCoords.vx;
    int YMax = pInfo->MaxCoords.vy;
    int ZMax = pInfo->MaxCoords.vz;

    const SFaceCache *pFaceCache;
    int Faces;
    int NumNormals;
    const SVECTOR *pVerts;
    SVECTOR *Normals;
    Uint32 *pFace;
    int tNear;
    int CollidedTriggerModel;

    XMin = PaddedBound(XMin, -LineBoundsPadding);
    YMin = PaddedBound(YMin, -LineBoundsPadding);
    ZMin = PaddedBound(ZMin, -LineBoundsPadding);
    XMax = PaddedBound(XMax, LineBoundsPadding);
    YMax = PaddedBound(YMax, LineBoundsPadding);
    ZMax = PaddedBound(ZMax, LineBoundsPadding);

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
    CollidedTriggerModel = -1;

    for (int i = 0; i < Faces;
         ++i,
         ++pFaceCache,
         pFace += M3dFace_Words(*pFace))
    {
        // Contact at either end of a padded interval counts as overlap.
        if (pFaceCache->YMin <= YMax && pFaceCache->YMax >= YMin &&
            pFaceCache->XMin <= XMax && pFaceCache->XMax >= XMin &&
            pFaceCache->ZMin <= ZMax && pFaceCache->ZMax >= ZMin)
        {
            // Reject any forbidden bit or any missing required bit.
            const Uint32 &normalAndFlags = pFace[M3dFace_NormalAndFlagsWord];
            if ((normalAndFlags & M3dColij_OneMask) ||
                ~(normalAndFlags | M3dColij_ZeroMask) != 0)
                continue;
            if (SkipLineFace(M3dFace_SurfaceFlags(pFace)))
                continue;

            const M3dFaceHeader &header = M3dFace_Header(pFace);
            const Uint16 FaceFlags = header.flags;
            const Uint8 *pVertexIndex = header.vertexIndices;
            const int normalIndex = M3dFace_NormalIndex(header);
            int Nx = Normals[normalIndex].vx;
            int Ny = Normals[normalIndex].vy;
            int Nz = Normals[normalIndex].vz;

            int x0 = pVerts[pVertexIndex[0]].vx;
            int y0 = pVerts[pVertexIndex[0]].vy;
            int z0 = pVerts[pVertexIndex[0]].vz;

            // Subtract the whole-unit item position from both endpoints.
            int L0x = CachedLineCoordinate(pInfo->StartCoords.vx, pItem->Position.vx);
            int L0y = CachedLineCoordinate(pInfo->StartCoords.vy, pItem->Position.vy);
            int L0z = CachedLineCoordinate(pInfo->StartCoords.vz, pItem->Position.vz);
            int L1x = CachedLineCoordinate(pInfo->EndCoords.vx, pItem->Position.vx);
            int L1y = CachedLineCoordinate(pInfo->EndCoords.vy, pItem->Position.vy);
            int L1z = CachedLineCoordinate(pInfo->EndCoords.vz, pItem->Position.vz);

            int LineLen = pInfo->Length;
            int s0 = PlaneDistance(Nx, Ny, Nz, L0x - x0, L0y - y0, L0z - z0);
            int s1 = PlaneDistance(Nx, Ny, Nz, L1x - x0, L1y - y0, L1z - z0);

            // Accept a front-to-back crossing, including either endpoint. A line
            // that lies in the plane has no single crossing point.
            if (s0 < 0 || s1 > 0 || (s0 == 0 && s1 == 0))
                continue;

            int x1 = pVerts[pVertexIndex[1]].vx;
            int y1 = pVerts[pVertexIndex[1]].vy;
            int z1 = pVerts[pVertexIndex[1]].vz;
            int x2 = pVerts[pVertexIndex[2]].vx;
            int y2 = pVerts[pVertexIndex[2]].vy;
            int z2 = pVerts[pVertexIndex[2]].vz;

            int x3, y3, z3;
            // Test the edges in coordinates relative to the start of the line.
            long long Dx, Dy, Dz;
            int V0x, V0y, V0z;
            int V1x, V1y, V1z;
            int V2x, V2y, V2z;
            int V3x, V3y, V3z;
            long long S0, S1, S2, S3;
            int contained;

            // Only quads have a fourth point to read. Triangles still translate
            // x3, y3 and z3 below but never use the result.
            if (!(FaceFlags & M3dFace_Triangle))
            {
                x3 = pVerts[pVertexIndex[3]].vx;
                y3 = pVerts[pVertexIndex[3]].vy;
                z3 = pVerts[pVertexIndex[3]].vz;
            }

            contained = 0;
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

            // Each signed edge test is D dot (Va cross Vb). Zero includes the edge.
            // Wind triangles 2 -> 0 -> 1 -> 2 and quads 2 -> 0 -> 1 -> 3 -> 2.
            if (FaceFlags & M3dFace_Triangle)
            {
                S0 =
                    Dx * CrossComponent(V2y, V2z, V0y, V0z) +
                    Dy * CrossComponent(V2z, V2x, V0z, V0x) +
                    Dz * CrossComponent(V2x, V2y, V0x, V0y);
                S1 =
                    Dx * CrossComponent(V0y, V0z, V1y, V1z) +
                    Dy * CrossComponent(V0z, V0x, V1z, V1x) +
                    Dz * CrossComponent(V0x, V0y, V1x, V1y);
                S2 =
                    Dx * CrossComponent(V1y, V1z, V2y, V2z) +
                    Dy * CrossComponent(V1z, V1x, V2z, V2x) +
                    Dz * CrossComponent(V1x, V1y, V2x, V2y);

                contained = InsideTriangle(S0, S1, S2);
            }
            else
            {
                S0 =
                    Dx * CrossComponent(V2y, V2z, V0y, V0z) +
                    Dy * CrossComponent(V2z, V2x, V0z, V0x) +
                    Dz * CrossComponent(V2x, V2y, V0x, V0y);
                S1 =
                    Dx * CrossComponent(V0y, V0z, V1y, V1z) +
                    Dy * CrossComponent(V0z, V0x, V1z, V1x) +
                    Dz * CrossComponent(V0x, V0y, V1x, V1y);
                S2 =
                    Dx * CrossComponent(V1y, V1z, V3y, V3z) +
                    Dy * CrossComponent(V1z, V1x, V3z, V3x) +
                    Dz * CrossComponent(V1x, V1y, V3x, V3y);
                S3 =
                    Dx * CrossComponent(V3y, V3z, V2y, V2z) +
                    Dy * CrossComponent(V3z, V3x, V2z, V2x) +
                    Dz * CrossComponent(V3x, V3y, V2x, V2y);

                if (S0 >= 0 && S1 >= 0 && S2 >= 0 && S3 >= 0)
                    contained = 1;
            }

            if (contained)
            {
                // Model records an intersected face even for a trigger or
                // a solid face farther away than the current nearest hit.
                pInfo->Model = pItem->Model;

                // Triggers leave the nearest solid hit unchanged.
                if (header.surfaceFlags & M3dFace_Trigger)
                {
                    if (pInfo->RecordTriggerZoneHits)
                        CollidedTriggerModel = pItem->Model;
                    continue;
                }

                int Qx, Qy, Qz;
                // The distance across the plane can exceed INT_MAX. The PSX
                // divider can lose a carry and return zero even when s0 is positive.
                int t = M3dMaths_MulDiv64(s0, LineFractionOne, LineDelta(s0, s1));

                if (t >= tNear)
                    continue;

                // Keep endpoint differences and hit coordinates in 32-bit words.
                int xd = LineDelta(pInfo->EndCoords.vx, pInfo->StartCoords.vx);
                int yd = LineDelta(pInfo->EndCoords.vy, pInfo->StartCoords.vy);
                int zd = LineDelta(pInfo->EndCoords.vz, pInfo->StartCoords.vz);

                int sxd = xd < 0 ? -1 : 1;
                xd = LineMagnitude(xd);

                int syd = yd < 0 ? -1 : 1;
                yd = LineMagnitude(yd);

                int szd = zd < 0 ? -1 : 1;
                zd = LineMagnitude(zd);

                // Restore each sign after scaling. Unsigned multiplication retains
                // the low word even when the signed magnitude cannot be negated.
                int xd1 = sxd * ScaledMagnitude(xd, t);
                int yd1 = syd * ScaledMagnitude(yd, t);
                int zd1 = szd * ScaledMagnitude(zd, t);

                // Advance the starting point by the three signed displacements.
                Qx = pInfo->StartCoords.vx;
                Qy = pInfo->StartCoords.vy;
                Qz = pInfo->StartCoords.vz;

                Qx = LineSum(Qx, xd1);
                Qy = LineSum(Qy, yd1);
                Qz = LineSum(Qz, zd1);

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
                    Mips_FixMul(LineLen, t) >> (LineFractionBits - LineFixedBits);

                SaveLineNormal(NearestHit.Normal,
                               &Normals[M3dFace_NormalIndex(header)]);
                NearestHit.pFace = pFace;
            }
        }
    }

    if (CollidedTriggerModel != -1)
    {
        int i = Spool_GetEnvIndex(pItem->Region);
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
bool FitFacesAtCacheEnd(int faces)
{
    if (ItemCacheIndex >= ItemCacheCapacity)
        ItemCacheIndex = 0;

    if (ItemCacheIndex == ItemCacheStart)
        return false;

    if (FaceCacheStart < FaceCacheIndex && FaceCacheIndex + faces > FaceCacheCapacity)
        FaceCacheIndex = 0;

    const int nextFace = FaceCacheIndex;

    // The next span may end at the oldest live face but cannot overlap it.
    if (FaceCacheStart >= nextFace && FaceCacheStart < nextFace + faces)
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
    if (ItemCacheStart >= ItemCacheCapacity)
        ItemCacheStart = 0;

    if (ItemCacheStart == ItemCacheIndex)
    {
        ItemCacheStart = -1;
        ItemCacheIndex = 0;
        FaceCacheStart = -1;
        FaceCacheIndex = 0;
        return;
    }

    FaceCacheStart = ItemCache[ItemCacheStart].FirstFace;
}

/**
 * Tests a null-terminated item list using the circular collision-face cache.
 *
 * Address:   0x800919A0
 * M3dColij_LineToItemZoned(Item **, SLineInfo *)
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
            int i;

            (*ppItem)->Inquiry = pInfo->Inquiry;
            pItem = *ppItem;
            for (i = 0; i < ItemCacheCapacity; ++i)
            {
                if (ItemCache[i].pItem == pItem)
                    break;
            }

            if (i != ItemCacheCapacity)
            {
                M3dColij_LineToThisItemCached(
                    pItem, pInfo, &ItemCache[i]);
            }
            else
            {
                SModel *pModel;
                int Faces;
                int ItemX;
                int ItemY;
                int ItemZ;
                int NumFaces;
                int NumNormals;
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

                if (ItemCacheStart == -1)
                    ItemCacheStart = ItemCacheIndex;
                if (FaceCacheStart == -1)
                    FaceCacheStart = FaceCacheIndex;

                {
                    int i;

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

                    for (i = 0; i < NumFaces; ++i)
                    {
                        const M3dFaceHeader &header = M3dFace_Header(pFaceX);
                        const Uint8 *pVertexIndex = header.vertexIndices;
                        pFaceCache->Flags = header.flags;

                        int z0 = pVertices[pVertexIndex[0]].vz;
                        int xmin = pVertices[pVertexIndex[0]].vx;
                        int ymin = pVertices[pVertexIndex[0]].vy;
                        int zmin = z0;
                        int xmax = xmin;
                        int ymax = ymin;
                        int zmax = zmin;

                        int x1 = pVertices[pVertexIndex[1]].vx;
                        int y1 = pVertices[pVertexIndex[1]].vy;
                        int z1 = pVertices[pVertexIndex[1]].vz;

                        int x2 = pVertices[pVertexIndex[2]].vx;
                        int y2 = pVertices[pVertexIndex[2]].vy;
                        int z2 = pVertices[pVertexIndex[2]].vz;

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
                        int x3 = pVertices[pVertexIndex[3]].vx;
                        int y3 = pVertices[pVertexIndex[3]].vy;
                        int z3 = pVertices[pVertexIndex[3]].vz;

                        if (!(header.flags & M3dFace_Triangle))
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

                        xmin = LineSum(xmin, ItemX);
                        ymin = LineSum(ymin, ItemY);
                        zmin = LineSum(zmin, ItemZ);
                        xmax = LineSum(xmax, ItemX);
                        ymax = LineSum(ymax, ItemY);
                        zmax = LineSum(zmax, ItemZ);

                        pFaceCache->XMin = xmin;
                        pFaceCache->YMin = ymin;
                        pFaceCache->ZMin = zmin;
                        pFaceCache->XMax = xmax;
                        pFaceCache->YMax = ymax;
                        pFaceCache->ZMax = zmax;

                        ++pFaceCache;
                        pFaceX += M3dFace_Words(*pFaceX);
                    }
                }

                M3dColij_LineToThisItemCached(
                    pItem, pInfo, &ItemCache[ItemCacheIndex]);

                ++ItemCacheIndex;
                if (ItemCacheIndex == ItemCacheCapacity)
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
 * Address:   0x80091E58
 * M3dColij_GetLineInfo(SLineInfo *)
 *
 * @param pInfo Completed line query whose normal is transformed in place.
 * @return One if the query hit an item; otherwise zero.
 */
int M3dColij_GetLineInfo(SLineInfo *pInfo)
{
    if (pInfo->pItem)
    {
        M3dMaths_RotMatrixYXZ(
            M3dColij_GteAngles(&pInfo->pItem->Angles), &Tfm);
        gte_SetRotMatrix(&Tfm);
        gte_ldv0(LoadLineNormal(NearestHit.Normal));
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
    enum { LineClipMask = 0x060f };
    VECTOR PosnRelStart;
    Uint16 And;
    SModel *pModel;
    SProjectedVertex *pVertices;

    gte_SetColorMatrix(&pInfo->WorldCst);

    pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];

    enum { ScratchVertexCount = ScratchpadBytes / sizeof(SProjectedVertex) };
    if (pModel->NumVertices <= ScratchVertexCount)
        pVertices = reinterpret_cast<SProjectedVertex *>(getScratchAddr(0));
    else
        pVertices = ProjectedVertices;

    if (pItem->Angles.vx == 0 &&
        pItem->Angles.vy == 0 &&
        pItem->Angles.vz == 0 &&
        !(pItem->Flags & M3dItem_Scaled))
    {
        PosnRelStart.vx =
            WholeLineDelta(pItem->Position.vx, pInfo->StartCoords.vx);
        PosnRelStart.vy =
            WholeLineDelta(pItem->Position.vy, pInfo->StartCoords.vy);
        PosnRelStart.vz =
            WholeLineDelta(pItem->Position.vz, pInfo->StartCoords.vz);

        gte_ZeroTransVector();
    }
    else
    {
        if (pInfo->DropDown)
        {
            Tfm.t[0] =
                WholeLineDelta(pItem->Position.vx, pInfo->StartCoords.vx);
            Tfm.t[1] =
                WholeLineDelta(pInfo->StartCoords.vz, pItem->Position.vz);
            Tfm.t[2] =
                WholeLineDelta(pItem->Position.vy, pInfo->StartCoords.vy);
        }
        else
        {
            Tfm.t[0] =
                WholeLineDelta(pItem->Position.vx, pInfo->StartCoords.vx);
            Tfm.t[1] =
                WholeLineDelta(pItem->Position.vy, pInfo->StartCoords.vy);
            Tfm.t[2] =
                WholeLineDelta(pItem->Position.vz, pInfo->StartCoords.vz);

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
                M3dColij_GteAngles(&pItem->Angles), &Tfm);
            if (pItem->Flags & M3dItem_Scaled)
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

    CollidedTriggerModel = -1;
    M3dAsm_LineColijProcessFaces(
        pModel, pVertices, pInfo, pItem);

    if (CollidedTriggerModel != -1)
    {
        int i = Spool_GetEnvIndex(pItem->Region);
        OtherEnvIndex = i ^ 1;
        TriggerCollisionCheck = 0;
        Trig_TriggerCommandPoint(
            EnvModelChecksums[i][CollidedTriggerModel], true);
    }
}

/**
 * Tests a fixed-point line segment against a linked list of body spheres.
 *
 * Address:   0x800922B4
 * M3dColij_LineToSphere(const CVector &, const CVector &, CVector &, CBody *, CBody *, int)
 *
 * @param OldPos Segment start in 20.12 world coordinates.
 * @param NewPos Segment end in 20.12 world coordinates.
 * @param ColijPos Receives the closest collision point.
 * @param pBody First body in the linked collision list.
 * @param pIgnore Body excluded from the query, if any.
 * @param ScaleFactor Fixed-point scale applied to each body's minor radius.
 * @return The closest intersected body, or null when there is no hit.
 */
CBody *M3dColij_LineToSphere(const CVector &OldPos, const CVector &NewPos, CVector &ColijPos, CBody *pBody, CBody *pIgnore, int ScaleFactor)
{
    int Radius;
    int RadiusSquared;
    int Length;
    int DotProd;
    CVector DirectionVec;
    CVector MinCoords;
    CVector MaxCoords;
    CVector SquareVec;
    VECTOR OldToCentre;
    VECTOR NewToCentre;
    SVECTOR DirVecShort;

    NearestHit.Dist = INT_MAX;
    pBodyHit = 0;

    DirectionVec = (NewPos - OldPos) >> LineFixedBits;
    gte_ldlvl(&DirectionVec);
    gte_sqr0();
    gte_stlvnl(&SquareVec);
    Length = M3dMaths_SquareRoot0(
        SumSquaredComponents(SquareVec.vx, SquareVec.vy, SquareVec.vz));

    if (Length == 0)
        return 0;

    DirectionVec = (DirectionVec << LineFixedBits) / Length;
    gte_ldopv1(&DirectionVec);

    int _x = DirectionVec.vx;
    int _y = DirectionVec.vy;
    int _z = DirectionVec.vz;
    DirVecShort.vx = _x;
    DirVecShort.vy = _y;
    DirVecShort.vz = _z;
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

    while (pBody)
    {
        if (!(pBody->mCBodyFlags & CBody::MarkedDead) && pBody != pIgnore)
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
                    (pBody->mPos.vx - OldPos.vx) >> LineFixedBits;
                OldToCentre.vy =
                    (pBody->mPos.vy - OldPos.vy) >> LineFixedBits;
                OldToCentre.vz =
                    (pBody->mPos.vz - OldPos.vz) >> LineFixedBits;

                gte_ldopv2(&OldToCentre);
                gte_op12();
                gte_sqr0();
                gte_stlvnl(&SquareVec);

                RadiusSquared = (Radius >> LineFixedBits) * (Radius >> LineFixedBits);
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
                                goto next_body;
                        }
                        else if (Length < DotProd)
                        {
                            NewToCentre.vx =
                                (pBody->mPos.vx - NewPos.vx) >> LineFixedBits;
                            NewToCentre.vy =
                                (pBody->mPos.vy - NewPos.vy) >> LineFixedBits;
                            NewToCentre.vz =
                                (pBody->mPos.vz - NewPos.vz) >> LineFixedBits;

                            gte_ldlvl(&NewToCentre);
                            gte_sqr0();
                            gte_stlvnl(&SquareVec);

                            if (RadiusSquared <=
                                SquareVec.vx + SquareVec.vy + SquareVec.vz)
                                goto next_body;
                        }

                        NearestHit.Dist = DotProd;
                        pBodyHit = pBody;
                    }
                }
            }
        }

next_body:
        pBody = static_cast<CBody *>(pBody->mNextItem);
    }

    if (pBodyHit)
    {
        gte_ldlvl(&DirectionVec);
        gte_lddp(NearestHit.Dist);
        gte_gpf12();
        gte_stlvnl(&ColijPos);
        ColijPos <<= LineFixedBits;
        ColijPos += OldPos;
    }

    return pBodyHit;
}
