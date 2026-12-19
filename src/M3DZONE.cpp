// Environment collision-zone setup and grid traversal.

#include "M3DZONE.h"
#include "globals.h"
#include "PSXFILE.h"
#include "PLACEMENT.h"
#include "PSXREGION.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "M3DCOLIJ.h"
#include "M3DCOLIJMASKS.h"
#include "M3DFACE.h"
#include "BODYLISTS.h"
#include "ENVREGIONS.h"
#include "M3DMATHS.h"
#include "SCRATCHPAD.h"

/** Spatial collision grid for one environment. */
struct SZone
{
    unsigned int Flags;
    int xMin;
    int zMin;
    int xMax;
    int zMax;
    int ZoneWidth;
    int ZoneHeight;
    short Width;
    short Height;
    unsigned int Ptr[M3dZoneGridDimension][M3dZoneGridDimension];
};

extern "C"
{
#include <LIBAPI.H>
}

/** Primary collision zone, populated when an environment is loaded. */
SZone Zones[1] = {{0}};

/**
 * Clear one zone's active flag and spatial collision grid.
 *
 * @param EnvIndex Environment slot to clear; only slot zero has a zone, so
 *   higher slots are ignored.
 */
void M3dZone_FreePSX(int EnvIndex)
{
    if (EnvIndex > 0)
    {
        return;
    }

    Zones[EnvIndex].Flags = 0;
    for (int i = 0; i < M3dZoneGridDimension; i++)
    {
        for (int j = 0; j < M3dZoneGridDimension; j++)
        {
            Zones[EnvIndex].Ptr[i][j] = 0;
        }
    }
}

/** Initialize the zone system by clearing the primary zone. */
void M3dZone_Init(void)
{
    M3dZone_FreePSX(0);
}

/**
 * Run the line query on the scratchpad stack, then restore the caller's stack.
 * The hit result is available through pInfo->pItem.
 *
 * @param pInfo Line endpoints and collision-result state.
 * @param CheckEnviroObs Nonzero to test the environmental object list first.
 * @return The scratchpad stack pointer replaced by the restore.
 */
int M3dZone_LineToItem(SLineInfo *pInfo, int CheckEnviroObs)
{
    unsigned int sp = SetSp(
        reinterpret_cast<unsigned long>(getScratchAddr(ScratchpadZoneStack)));
    M3dZone_LineToItemNotSCached(pInfo, CheckEnviroObs);
    return SetSp(sp);
}

/** Zone cells store the address of a null-terminated list of items. */
static inline Item **ZoneItems(Uint32 address)
{
    return reinterpret_cast<Item **>(address);
}

/**
 * Test a line against the environment.  The collision-face masks are set from
 * the active collision check flags, the environmental object list is tested
 * if requested, and the line is clipped to each active zone and tested against
 * the items of every grid cell it crosses.
 *
 * @param pInfo Line endpoints and collision-result state.
 * @param CheckEnviroObs Nonzero to test the environmental object list first.
 * @return 1 if the line hit an item (with the hit normal filled in), else 0.
 */
int M3dZone_LineToItemNotSCached(SLineInfo *pInfo, int CheckEnviroObs)
{
    int x0;
    int x1;
    int z0;
    int z1;
    int xL;
    int xH;
    int zL;
    int zH;
    int X0;
    int X1;
    int Z0;
    int Z1;
    int r0;
    int s0;
    int X;
    int Z;
    int dX;
    int dZ;
    int w;
    int h;
    int l;
    int d;
    int qh;
    int qw;

    M3dColij_OneMask = 0;
    M3dColij_ZeroMask = ~0u;

    // Sight and bullet checks toggle the same exclusion bit.
    if (LineOfSightCheck)
    {
        M3dColij_OneMask = M3dFace_SightExclusion << 16;
    }
    if (BulletCollisionCheck)
    {
        M3dColij_OneMask ^= M3dFace_SightExclusion << 16;
    }
    if (!BaddyCollisionCheck)
    {
        M3dColij_OneMask ^= M3dFace_BaddyOnly << 16;
    }

    // A cleared ZeroMask bit requires the corresponding bit on the face.
    if (CameraCollisionCheck)
    {
        M3dColij_ZeroMask = ~(M3dFace_CameraCollision << 16);
    }
    if (TriggerCollisionCheck)
    {
        M3dColij_ZeroMask ^= M3dFace_Trigger << 16;
    }
    if (CheckEnviroObs)
    {
        M3dColij_LineToItem(
            (Item *)EnvironmentalObjectList, pInfo);
    }

    {
        int EnvIndex;

        for (EnvIndex = 0; EnvIndex <= 0; EnvIndex++)
        {
            if (!Zones[EnvIndex].Flags)
            {
                continue;
            }

            x0 = pInfo->StartCoords.vx;
            x1 = pInfo->EndCoords.vx;
            z0 = pInfo->StartCoords.vz;
            z1 = pInfo->EndCoords.vz;

            xL = Zones[EnvIndex].xMin;
            xH = Zones[EnvIndex].xMax;
            zL = Zones[EnvIndex].zMin;
            zH = Zones[EnvIndex].zMax;
            l = Zones[EnvIndex].ZoneWidth;

            if (((x0 >= xL) || (x1 >= xL)) &&
                ((x0 <= xH) || (x1 <= xH)) &&
                ((z0 >= zL) || (z1 >= zL)) &&
                ((z0 <= zH) || (z1 <= zH)))
            {
                if ((x0 == x1) && (z0 == z1))
                {
                    X = (x0 - xL) / l;
                    Z = (z0 - zL) / l;
                    if (X == Zones[EnvIndex].Width)
                    {
                        X--;
                    }
                    if (Z == Zones[EnvIndex].Height)
                    {
                        Z--;
                    }
                    M3dColij_LineToItemZoned(ZoneItems(Zones[EnvIndex].Ptr[X][Z]), pInfo);
                }
                else
                {
                    if (x0 < xL)
                    {
                        z0 = (z0 < z1)
                                 ? z0 + M3dMaths_MulDiv64(xL - x0, z1 - z0, x1 - x0)
                                 : z1 + M3dMaths_MulDiv64(x1 - xL, z0 - z1, x1 - x0);
                        x0 = xL;
                    }
                    if (x1 < xL)
                    {
                        z1 = (z1 < z0)
                                 ? z1 + M3dMaths_MulDiv64(xL - x1, z0 - z1, x0 - x1)
                                 : z0 + M3dMaths_MulDiv64(x0 - xL, z1 - z0, x0 - x1);
                        x1 = xL;
                    }
                    if (x0 > xH)
                    {
                        z0 = (z1 < z0)
                                 ? z1 + M3dMaths_MulDiv64(xH - x1, z0 - z1, x0 - x1)
                                 : z0 + M3dMaths_MulDiv64(x0 - xH, z1 - z0, x0 - x1);
                        x0 = xH;
                    }
                    if (x1 > xH)
                    {
                        z1 = (z0 < z1)
                                 ? z0 + M3dMaths_MulDiv64(xH - x0, z1 - z0, x1 - x0)
                                 : z1 + M3dMaths_MulDiv64(x1 - xH, z0 - z1, x1 - x0);
                        x1 = xH;
                    }
                    if (z0 < zL)
                    {
                        x0 = (x0 < x1)
                                 ? x0 + M3dMaths_MulDiv64(zL - z0, x1 - x0, z1 - z0)
                                 : x1 + M3dMaths_MulDiv64(z1 - zL, x0 - x1, z1 - z0);
                        z0 = zL;
                    }
                    if (z1 < zL)
                    {
                        x1 = (x1 < x0)
                                 ? x1 + M3dMaths_MulDiv64(zL - z1, x0 - x1, z0 - z1)
                                 : x0 + M3dMaths_MulDiv64(z0 - zL, x1 - x0, z0 - z1);
                        z1 = zL;
                    }
                    if (z0 > zH)
                    {
                        x0 = (x1 < x0)
                                 ? x1 + M3dMaths_MulDiv64(zH - z1, x0 - x1, z0 - z1)
                                 : x0 + M3dMaths_MulDiv64(z0 - zH, x1 - x0, z0 - z1);
                        z0 = zH;
                    }
                    if (z1 > zH)
                    {
                        x1 = (x0 < x1)
                                 ? x0 + M3dMaths_MulDiv64(zH - z0, x1 - x0, z1 - z0)
                                 : x1 + M3dMaths_MulDiv64(z1 - zH, x0 - x1, z1 - z0);
                        z1 = zH;
                    }

                    w = x1 - x0;
                    if (w < 0)
                    {
                        dX = -1;
                        w = -w;
                    }
                    else
                    {
                        dX = 1;
                    }
                    h = z1 - z0;
                    if (h < 0)
                    {
                        dZ = -1;
                        h = -h;
                    }
                    else
                    {
                        dZ = 1;
                    }

                    X0 = (x0 - xL) / l;
                    X1 = (x1 - xL) / l;
                    r0 = (x0 - xL) % l;
                    Z0 = (z0 - zL) / l;
                    Z1 = (z1 - zL) / l;
                    s0 = (z0 - zL) % l;

                    if (X0 == Zones[EnvIndex].Width)
                    {
                        X0--;
                        r0 += l;
                    }
                    if (Z0 == Zones[EnvIndex].Height)
                    {
                        Z0--;
                        s0 += l;
                    }
                    if (X1 == Zones[EnvIndex].Width)
                    {
                        X1--;
                    }
                    if (Z1 == Zones[EnvIndex].Height)
                    {
                        Z1--;
                    }

                    qw = M3dMaths_MulDiv64(w, s0, l);
                    qh = M3dMaths_MulDiv64(h, r0, l);

                    X = X0;
                    Z = Z0;
                    d = ((x0 < x1) ? qh - h : -qh) +
                        ((z0 < z1) ? w - qw : qw);
                    while (((X != X1) || (Z != Z1)) &&
                           (X >= 0) && (X < Zones[EnvIndex].Width) &&
                           (Z >= 0) && (Z < Zones[EnvIndex].Height))
                    {
                        M3dColij_LineToItemZoned(
                            ZoneItems(Zones[EnvIndex].Ptr[X][Z]), pInfo);
                        if (d >= 0)
                        {
                            d -= h;
                            X += dX;
                        }
                        else
                        {
                            d += w;
                            Z += dZ;
                        }
                    }

                    if ((X < 0) || (X >= Zones[EnvIndex].Width) ||
                        (Z < 0) || (Z >= Zones[EnvIndex].Height))
                    {
                        goto next_zone;
                    }
                    M3dColij_LineToItemZoned(ZoneItems(Zones[EnvIndex].Ptr[X][Z]), pInfo);
                }
            }

        next_zone:;
        }
    }

    return M3dColij_GetLineInfo(pInfo);
}

/** Bounds, counts and item indices occupy individual aligned words. */
static inline Sint32 ZoneWord(const void *cursor)
{
    return *static_cast<const Sint32 *>(cursor);
}

/** Read one signed fixed-point bound from the packed collision grid. */
static inline Sint32 ReadZoneBound(Uint8 *&cursor)
{
    Sint32 value = ZoneWord(cursor);
    cursor += sizeof(Sint32);
    return value;
}

/** Read the next halfword of the packed width and height pair. */
static inline Uint16 ReadZoneDimension(Uint8 *&cursor)
{
    const Uint8 *start = cursor;
    cursor += sizeof(Uint16);
    return *reinterpret_cast<const Uint16 *>(start);
}

/**
 * Install a packed collision grid for one environment and mark its zone
 * active.
 *
 * The packet holds the zone's xMin, zMin, xMax and zMax words and its 16-bit
 * grid width and height, then one record per cell, row by row along Z: two
 * words that are not used here, the item count, that many item indices, and
 * the zero word that ends the list.  Each index is replaced in place by a
 * pointer to that item in the environment region's PSX file, and the cell's
 * grid entry points at the resulting list.
 *
 * @param EnvIndex Environment slot receiving the packed grid.
 * @param pPack Packed zone bounds, dimensions, and cell item lists.
 */
void M3dZone_SetZone(int EnvIndex, unsigned int *pPack)
{
    Uint8 *cursor = reinterpret_cast<Uint8 *>(pPack);
    Zones[EnvIndex].xMin = ReadZoneBound(cursor);
    Zones[EnvIndex].zMin = ReadZoneBound(cursor);
    Zones[EnvIndex].xMax = ReadZoneBound(cursor);
    Zones[EnvIndex].zMax = ReadZoneBound(cursor);
    Zones[EnvIndex].Width = ReadZoneDimension(cursor);
    Zones[EnvIndex].Height = ReadZoneDimension(cursor);
    Zones[EnvIndex].Flags = 1;
    Zones[EnvIndex].ZoneWidth =
        (Zones[EnvIndex].xMax - Zones[EnvIndex].xMin) /
        Zones[EnvIndex].Width;

    int Z;
    for (Z = 0; Z < Zones[EnvIndex].Height; Z++)
    {
        int X;
        for (X = 0; X < Zones[EnvIndex].Width; X++)
        {
            int count;
            unsigned int *pPSX;

            cursor += M3dZoneReservedWords * sizeof(Uint32);
            count = ZoneWord(cursor);
            cursor += sizeof(Sint32);
            Zones[EnvIndex].Ptr[X][Z] = reinterpret_cast<Uint32>(cursor);
            pPSX = PSXRegion[EnvRegions[EnvIndex]].pPSX;
            while (count-- > 0)
            {
                // Replace the item index with its address in the loaded file.
                const Uint32 index = ZoneWord(cursor);
                Item *item = PSXFile_Items(pPSX, index);
                new (cursor) Item *(item);
                cursor += sizeof(Item *);
            }
            cursor += sizeof(Item *); // Skip the null terminator.
        }
    }
}
