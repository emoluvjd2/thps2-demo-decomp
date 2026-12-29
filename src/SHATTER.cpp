// SHATTER.cpp -- Breaking model faces into textured chunks and glass shards

#include "TYPES.h"
#include "SHATTER.h"

#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "globals.h"

#include "CAMERASELECTION.h"
#include "MEM.h"
#include "REPLAYSOUNDLOCKOUT.h"
#include "BIT.h"

#include "SFX.h"
#include "UTILS.h"
#include "M3D.h"
#include "M3DZONE.h"
#include "M3DCOLIJ.h"
#include "M3DFACE.h"
#include "PSXREGION.h"
#include <INLINE_C.H>
#include "TEXTURE.h"
#include "CBIT.h"
#include "CCHUNKBIT.h"
#include "CGLASSBIT.h"
#include "SCAMERA.h"
#include "CSMOKETRAIL.h"
#include "M3DMATHS.h"
#include "M3DASM.h"
#include "CVECTOROPS.h"
#include "GLEVEL.h"
#include "ANGLE.h"

/** Pieces of glass from a triangle and from a quad, and how far down their ground is looked for. */
enum { GLASS_TRIANGLE_NUMBITS = 15, GLASS_NUMBITS = 30, DROPDOWNDIST = 3000 };

/** Added to the downward speed of a chunk each frame. */
enum { GRAV = 20500 };

/** Faces of an item that may break into chunks. */
enum { MaxChunkFaces = 6 };

/** Textured chunk with angular velocity and an optional smoke trail. */
struct CShatterBit : public CChunkBit {
    CSVector mAngVel;
    CSmokeTrail *mpSmokeTrail;

    /** Build a spinning chunk from three corners around its center. */
    CShatterBit(const CSVector &a, const CSVector &b, const CSVector &c,
                const CVector &pos, Sint32 Smoke);
    /** Delete the chunk's smoke trail. */
    virtual ~CShatterBit();
    /** Move, spin and age the chunk. */
    virtual void Move();
    /** Place the chunk and launch it away from the shatter center. */
    void SetPos(const CVector & pos);
};

/**
 * Normal and center of the face being shattered, its CLUT, texture page and
 * average color, whether glass broke, and the middle of the glass nearest to
 * the camera.
 */
static CSVector *pNormal = 0;
static Sint32 ShatterSound = 0;
static CVector ShatterCentre;
static CVector ShatterSoundPos;
static Sint32 VRAMClut;
static Sint32 VRAMTPage;
static Uint8 AverageR;
static Uint8 AverageG;
static Uint8 AverageB;

static void Split(const CVector &a, const CVector &b, const CVector &c,
                  Sint32 au, Sint32 av, Sint32 bu, Sint32 bv, Sint32 cu, Sint32 cv,
                  Uint32 TextureWindow, Sint32 n);
static void TransformVertex(CVector &a, SVECTOR *pVertices, Uint8 *pVertexNums, Sint32 Vertex);
static void CalcRGB(Sint32 IsGouraud, Uint32 ColourInfo, Sint32 NumVertices, Uint32 * pColourTable);
void Shatter_Glass(Sint32 n, const CVector &p0, const CVector &p1, const CVector &p2,
                   const CVector &Normal, Uint8 r, Uint8 g, Uint8 b);

/**
 * Build a shatter chunk from three corners around its center.  The chunk
 * spins about X or Y at a random speed, lives 45 to 74 frames, is placed and
 * launched by SetPos, and half the time trails dark smoke.
 *
 * @param a First chunk vertex relative to its center.
 * @param b Second chunk vertex relative to its center.
 * @param c Third chunk vertex relative to its center.
 * @param pos World-space chunk center.
 * @param Smoke Unused; a random choice decides the smoke trail.
 */
CShatterBit::CShatterBit(const CSVector &a, const CSVector &b,
                         const CSVector &c, const CVector &pos, Sint32 Smoke)
    : CChunkBit(a, b, c)
{
    if (Rnd(2) != 0) {
        mAngVel.Set(Rnd(160) + 80, 0, 0);
    } else {
        mAngVel.Set(0, Rnd(160) + 80, 0);
    }
    mLifetime = Rnd(30) + 45;
    SetPos(pos);
    CalculateWorldCoords();
    if (Rnd(2) != 0) {
        mpSmokeTrail = new CSmokeTrail(mPos, 4, 128, 128, 128);
        mpSmokeTrail->mProtected = 1;
        mpSmokeTrail->SetScale(1200);
        mpSmokeTrail->SetTint(32, 32, 32);
    }
}

/**
 * Delete the chunk's smoke trail, if it has one.
 */
CShatterBit::~CShatterBit()
{
    delete mpSmokeTrail;
}

/**
 * Place the chunk and launch it.  The velocity points away from ShatterCentre
 * at a random speed, plus a random push along the face normal and a random
 * upward kick; one chunk in twenty moves twice as fast, and no chunk starts
 * moving down.  A chunk exactly at the shatter center dies.
 *
 * @param pos  World position of the chunk's center.
 */
void CShatterBit::SetPos(const CVector & pos)
{
    CBit::SetPos(pos);

    CVector d = pos - ShatterCentre;
    Sint32 Len = d.Length();
    if (Len != 0) {
        mVel = (Rnd(48) * d) / Len;
    } else {
        Die();
    }

    Sint32 Norm = Rnd(45);
    mVel.vx += Norm * pNormal->vx;
    mVel.vy += Norm * pNormal->vy;
    mVel.vz += Norm * pNormal->vz;

    mVel.vy -= Rnd(175) << FRACBITS;

    if (Rnd(20) == 0) {
        mVel <<= 1;
    }

    if (mVel.vy > 0) {
        mVel.vy = 0;
    }

    if (mpSmokeTrail != 0) {
        mpSmokeTrail->SetPos(mPos);
    }
}

/**
 * Move the chunk by its velocity, add gravity, spin it by its angular
 * velocity, bring its smoke trail along and recalculate its world
 * coordinates.  The chunk dies when its lifetime runs out.
 */
void CShatterBit::Move()
{
    mPos += mVel;
    mVel.vy += GRAV;
    mAngles += mAngVel;
    if (mpSmokeTrail != 0) {
        mpSmokeTrail->SetPos(mPos);
    }
    CalculateWorldCoords();
    if (mLifetime != 0) {
        mLifetime--;
    } else {
        Die();
    }
}

/**
 * Recursively split a textured triangle into shatter chunks.  While n is
 * nonzero the longest edge is cut at a random eighth and both halves are
 * split again with n - 1; at zero one chunk is spawned for the triangle, its
 * corners pushed a random distance along the face normal.  Does nothing when
 * memory is low.
 *
 * @param a  First corner, in world space.
 * @param b  Second corner, in world space.
 * @param c  Third corner, in world space.
 * @param au  Texture U of the first corner.
 * @param av  Texture V of the first corner.
 * @param bu  Texture U of the second corner.
 * @param bv  Texture V of the second corner.
 * @param cu  Texture U of the third corner.
 * @param cv  Texture V of the third corner.
 * @param TextureWindow  Texture window given to each chunk.
 * @param n  Number of further splits.
 */
static void Split(const CVector &a, const CVector &b, const CVector &c,
                  Sint32 au, Sint32 av, Sint32 bu, Sint32 bv, Sint32 cu, Sint32 cv,
                  Uint32 TextureWindow, Sint32 n) {
    if (LowMemory != 0) {
        return;
    }

    if (n != 0) {
        CVector p;
        Sint32 pu;
        Sint32 pv;
        Sint32 MaxLen;
        Sint32 Side;
        Sint32 Len;
        Sint32 Gamma;

        p = b - c;
        MaxLen = p.Length();
        Side = 0;

        p = a - c;
        Len = p.Length();
        if (MaxLen < Len) {
            MaxLen = Len;
            Side = 1;
        }

        p = a - b;
        Len = p.Length();
        if (MaxLen < Len)
            Side = 2;

        Gamma = Rnd(9);
        switch (Side) {
        case 0:
            p = b + (((c - b) * Gamma) >> 3);
            pu = bu + (((cu - bu) * Gamma) >> 3);
            pv = bv + (((cv - bv) * Gamma) >> 3);
            Split(a, b, p, au, av, bu, bv, pu, pv, TextureWindow, n - 1);
            Split(a, c, p, au, av, cu, cv, pu, pv, TextureWindow, n - 1);
            break;

        case 1:
            p = a + (((c - a) * Gamma) >> 3);
            pu = au + (((cu - au) * Gamma) >> 3);
            pv = av + (((cv - av) * Gamma) >> 3);
            Split(b, a, p, bu, bv, au, av, pu, pv, TextureWindow, n - 1);
            Split(b, c, p, bu, bv, cu, cv, pu, pv, TextureWindow, n - 1);
            break;

        case 2:
            p = a + (((b - a) * Gamma) >> 3);
            pu = au + (((bu - au) * Gamma) >> 3);
            pv = av + (((bv - av) * Gamma) >> 3);
            Split(c, a, p, cu, cv, au, av, pu, pv, TextureWindow, n - 1);
            Split(c, b, p, cu, cv, bu, bv, pu, pv, TextureWindow, n - 1);
            break;
        }
    } else {
        CVector sa = a >> FRACBITS;
        CVector sb = b >> FRACBITS;
        CVector sc = c >> FRACBITS;
        CVector Centre;
        CSVector OffA;
        CSVector OffB;
        CSVector OffC;

        Centre.vx = (sa.vx + sb.vx + sc.vx) / 3;
        Centre.vy = (sa.vy + sb.vy + sc.vy) / 3;
        Centre.vz = (sa.vz + sb.vz + sc.vz) / 3;

        OffA.vx = sa.vx - Centre.vx;
        OffA.vy = sa.vy - Centre.vy;
        OffA.vz = sa.vz - Centre.vz;
        OffB.vx = sb.vx - Centre.vx;
        OffB.vy = sb.vy - Centre.vy;
        OffB.vz = sb.vz - Centre.vz;
        OffC.vx = sc.vx - Centre.vx;
        OffC.vy = sc.vy - Centre.vy;
        OffC.vz = sc.vz - Centre.vz;

        OffA += (Rnd(100) * *pNormal) >> FRACBITS;
        OffB += (Rnd(100) * *pNormal) >> FRACBITS;
        OffC += (Rnd(100) * *pNormal) >> FRACBITS;
        Centre <<= FRACBITS;

        UseCacheForBits = 0;
        CShatterBit *pBit = new CShatterBit(OffA, OffB, OffC, Centre, 0);
        UseCacheForBits = 1;
        pBit->SetRGB(AverageR, AverageG, AverageB);
        pBit->SetUVs(
            VRAMClut, VRAMTPage,
            au, av, bu, bv, cu, cv);
        pBit->SetTexWin(TextureWindow);
    }
}

/**
 * Work out where a corner of a face is in the world, from the matrix and the
 * position of the item in the GTE.
 *
 * @param a Gets the position.
 * @param pVertices Vertices of the model.
 * @param pVertexNums Numbers of the vertices of the face.
 * @param Vertex Which corner.
 */
static void TransformVertex(CVector &a, SVECTOR *pVertices, Uint8 *pVertexNums, Sint32 Vertex)
{
    gte_ldv0(&pVertices[pVertexNums[Vertex]]);
    gte_mvmva(1, 0, 0, 0, 0);
    gte_stlvnl(&a);
    a <<= FRACBITS;
}

/**
 * Set AverageR, AverageG and AverageB to the color of a face: its one color, or
 * the average of the colors of its three or four corners.
 *
 * @param IsGouraud Nonzero when every corner has a color of its own.
 * @param ColourInfo The color, or the numbers of the colors of the corners.
 * @param NumVertices Three for a triangle, four for a quad.
 * @param pColourTable Colors of the region.
 */
static void CalcRGB(Sint32 IsGouraud, Uint32 ColourInfo, Sint32 NumVertices, Uint32 * pColourTable) {
    if (IsGouraud != 0) {
        Uint32 Col0 = pColourTable[ColourInfo & 0xff];
        Uint32 Col1 = pColourTable[(ColourInfo >> 8) & 0xff];
        Uint32 Col2 = pColourTable[(ColourInfo >> 16) & 0xff];

        Sint32 TotalRed = (Col0 & 0xff) + (Col1 & 0xff) + (Col2 & 0xff);
        Sint32 TotalGreen = ((Col0 >> 8) & 0xff) + ((Col1 >> 8) & 0xff) + ((Col2 >> 8) & 0xff);
        Sint32 TotalBlue = ((Col0 >> 16) & 0xff) + ((Col1 >> 16) & 0xff) + ((Col2 >> 16) & 0xff);

        if (NumVertices == 4) {
            Uint32 Col3 = pColourTable[ColourInfo >> 24];
            TotalRed += Col3 & 0xff;
            TotalGreen += (Col3 >> 8) & 0xff;
            TotalBlue += (Col3 >> 16) & 0xff;
            AverageR = TotalRed / 4;
            AverageG = TotalGreen / 4;
            AverageB = TotalBlue / 4;
        } else {
            AverageR = TotalRed / 3;
            AverageG = TotalGreen / 3;
            AverageB = TotalBlue / 3;
        }
    } else {
        AverageR = ColourInfo;
        AverageG = ColourInfo >> 8;
        AverageB = ColourInfo >> 16;
    }
}

/**
 * Shatter one face of an item's model.  Untextured and transparent faces burst
 * into glass shards; the others split into textured chunks, a quad as two
 * triangles.  The face's average color and center are worked out first, and
 * nothing is spawned when memory is low.
 *
 * @param pItem  Item whose model contains the face.
 * @param pFace  Face packet in the item's model.
 * @param NumSplits  Number of times each triangle is split into chunks.
 * @param MakeFlash  Unused.
 * @param UseFlags  Nonzero to handle only faces marked as shatterable.
 * @param ModifyFlags  Nonzero to change the face as well. Together with UseFlags it
 *                     is no longer solid or shatterable and loses its kind of
 *                     blending; a face that breaks as glass always loses its
 *                     transparency.
 * @param TryToShatter  Nonzero to spawn the pieces; zero only updates flags.
 * @return FaceNotShattered when UseFlags is set and the face is not marked,
 *         FaceShatteredAsGlass when it broke into glass, otherwise
 *         FaceShattered, even when there was no memory for the pieces.
 */
Sint32 Shatter_Face(Item * pItem, Uint32 * pFace, Sint32 NumSplits, Sint32 MakeFlash, Sint32 UseFlags, Sint32 ModifyFlags, Sint32 TryToShatter) {
    SModel *pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
    SVECTOR *pVertices = pModel->Vertices;
    SVECTOR *pNormals = pVertices + pModel->NumVertices;
    SFace &header = M3dFace_Header(pFace);
    Uint8 *pVertexNums = header.vertexIndices;

    if (UseFlags) {
        if (!(header.surfaceFlags & FU_SHATTERABLE)) {
            return FaceNotShattered;
        }

        if (ModifyFlags) {
            header.surfaceFlags |= FU_NONCOLLIDABLE;
            header.surfaceFlags &= ~FU_SHATTERABLE;
            header.Flags &= ~FACEFLAGS_TRANSRATELO;
            header.Flags &= ~FACEFLAGS_TRANSRATEHI;

            if (!TryToShatter) {
                if ((header.Flags & FACEFLAGS_TRANSPARENT) ||
                    !(header.Flags & FACEFLAGS_TEXTURED)) {
                    header.Flags &= ~FACEFLAGS_TRANSPARENT;
                }
            }
        }
    }

    if (!TryToShatter) {
        return FaceShattered;
    }

    Texture *pTexture;
    // The texture is in the face itself, or the face has a pointer to it.
    if (header.Flags & FACEFLAGS_TEXTURED) {
        pTexture = (Texture *)(pFace + CFACE_TEXTURENUM);
        if (!(header.Flags & FACEFLAGS_RELATIVEUVS)) {
            pTexture = (Texture *)pFace[CFACE_TEXTURENUM];
        }
        VRAMClut = pTexture->clut;
        VRAMTPage = pTexture->tpage;
    }

    pNormal = (CSVector *)(pNormals + M3dFace_NormalIndex(header));

    MATRIX Transform;
    M3dMaths_RotMatrixYXZ(M3dMaths_GteAngles(pItem->Angles), &Transform);
    SetRotMatrix(&Transform);
    M3dAsm_SetTransVector(&pItem->Position);

    CVector a, b, c;
    TransformVertex(a, pVertices, pVertexNums, 0);
    TransformVertex(b, pVertices, pVertexNums, 1);
    TransformVertex(c, pVertices, pVertexNums, 2);

    Sint32 retval = FaceShattered;

    if (header.Flags & FACEFLAGS_TRIANGLE) {
        CalcRGB(header.Flags & FACEFLAGS_VERTEXCOLOURS, header.color, 3,
                PSXRegion[pItem->Region].pColourTable);
        ShatterCentre.vx = (((a.vx >> FRACBITS) + (b.vx >> FRACBITS) +
                             (c.vx >> FRACBITS)) / 3) << FRACBITS;
        ShatterCentre.vy = (((a.vy >> FRACBITS) + (b.vy >> FRACBITS) +
                             (c.vy >> FRACBITS)) / 3) << FRACBITS;
        ShatterCentre.vz = (((a.vz >> FRACBITS) + (b.vz >> FRACBITS) +
                             (c.vz >> FRACBITS)) / 3) << FRACBITS;

        if ((header.Flags & FACEFLAGS_TRANSPARENT) ||
            !(header.Flags & FACEFLAGS_TEXTURED)) {
            if (!LowMemory) {
                CVector norm(pNormal->vx, pNormal->vy, pNormal->vz);
                Shatter_Glass(GLASS_TRIANGLE_NUMBITS, a, b, c, norm, AverageR, AverageG, AverageB);
                retval = FaceShatteredAsGlass;
            }
            if (ModifyFlags) {
                header.Flags &= ~FACEFLAGS_TRANSPARENT;
            }
        } else {
            Uint32 TextureWindow = 0;
            if (header.Flags & FACEFLAGS_TILED) {
                TextureWindow = pTexture->TexWin;
            }
            if (!LowMemory) {
                Split(a, b, c,
                      pTexture->u0, pTexture->v0,
                      pTexture->u1, pTexture->v1,
                      pTexture->u2, pTexture->v2,
                      TextureWindow, NumSplits);
            }
        }
    } else {
        CVector d;
        TransformVertex(d, pVertices, pVertexNums, 3);
        CalcRGB(header.Flags & FACEFLAGS_VERTEXCOLOURS, header.color, 4,
                PSXRegion[pItem->Region].pColourTable);
        ShatterCentre.vx = (((a.vx >> FRACBITS) + (b.vx >> FRACBITS) +
                             (c.vx >> FRACBITS) + (d.vx >> FRACBITS)) >> 2) << FRACBITS;
        ShatterCentre.vy = (((a.vy >> FRACBITS) + (b.vy >> FRACBITS) +
                             (c.vy >> FRACBITS) + (d.vy >> FRACBITS)) >> 2) << FRACBITS;
        ShatterCentre.vz = (((a.vz >> FRACBITS) + (b.vz >> FRACBITS) +
                             (c.vz >> FRACBITS) + (d.vz >> FRACBITS)) >> 2) << FRACBITS;

        if ((header.Flags & FACEFLAGS_TRANSPARENT) ||
            !(header.Flags & FACEFLAGS_TEXTURED)) {
            if (!LowMemory) {
                CVector norm(pNormal->vx, pNormal->vy, pNormal->vz);
                // The glass of a quad gets the blue part of its color as the green one too,
                // a mistake of the original.
                Shatter_Glass(GLASS_NUMBITS, a, b, c, norm, AverageR, AverageB, AverageB);
                retval = FaceShatteredAsGlass;
            }
            if (ModifyFlags) {
                header.Flags &= ~FACEFLAGS_TRANSPARENT;
            }
        } else {
            Uint32 TextureWindow = 0;
            if (header.Flags & FACEFLAGS_TILED) {
                TextureWindow = pTexture->TexWin;
            }
            if (!LowMemory) {
                Split(a, b, c,
                      pTexture->u0, pTexture->v0,
                      pTexture->u1, pTexture->v1,
                      pTexture->u2, pTexture->v2,
                      TextureWindow, NumSplits);
                Split(b, c, d,
                      pTexture->u1, pTexture->v1,
                      pTexture->u2, pTexture->v2,
                      pTexture->u3, pTexture->v3,
                      TextureWindow, NumSplits);
            }
        }
    }
    return retval;
}

/**
 * Shatter the faces of an item's model. One face in five is split once. After
 * MaxChunkFaces faces have broken into chunks, the rest, glass as well, only have
 * their flags changed.
 *
 * @param pItem Item to shatter.
 * @param UseFlags Nonzero to break only faces that are marked as shatterable.
 * @param ModifyFlags Nonzero to change the broken faces, as Shatter_Face does, and hide
 *                    the item.
 * @return 1 when any face was broken, otherwise 0.
 */
Sint32 Shatter_Item(Item * pItem, Sint32 UseFlags, Sint32 ModifyFlags) {
    SModel *pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
    Sint32 NumFaces = pModel->NumFaces;
    Uint32 *pFace = (Uint32 *)(pModel->Vertices + pModel->NumVertices + pModel->NumNormals);
    Sint32 Shattered = 0;
    Sint32 num = 0;

    for (Sint32 i = 0; i < NumFaces; i++)
    {
        Sint32 comeback = Shatter_Face(pItem, pFace, Rnd(5) == 0, 0, UseFlags, ModifyFlags, num < MaxChunkFaces);
        if (comeback != FaceNotShattered)
        {
            Shattered = 1;
            if (comeback == FaceShattered)
                num++;
        }
        pFace += FACELEN(*pFace);
    }
    if ((ModifyFlags != 0) && (Shattered != 0))
        pItem->Flags |= ITEMFLAGS_INACTIVE;
    return Shattered;
}

/**
 * Throw glass shards out of the area that two sides of a face span.  They bounce on
 * the ground below its middle.  No shards are made while a replay is set up without
 * sound.  The middle nearest to the camera is remembered for the sound, but the
 * sound is played without a position.
 *
 * @param n Number of shards.
 * @param p0 First corner; the shards fill the parallelogram that starts here.
 * @param p1 Second corner.
 * @param p2 Third corner.
 * @param Normal Direction in which the shards fly off.
 * @param r Red part of the color of the shards.
 * @param g Green part.
 * @param b Blue part.
 */
void Shatter_Glass(Sint32 n, const CVector &p0, const CVector &p1, const CVector &p2,
                   const CVector &Normal, Uint8 r, Uint8 g, Uint8 b) {
    CVector middle = (p1 + p2) >> 1;

    SLineInfo ColInfo;
    ColInfo.StartCoords.vx = middle.vx + Normal.vx * 500;
    ColInfo.StartCoords.vy = middle.vy + Normal.vy * 500;
    ColInfo.StartCoords.vz = middle.vz + Normal.vz * 500;
    ColInfo.EndCoords.vx = ColInfo.StartCoords.vx;
    ColInfo.EndCoords.vy = ColInfo.StartCoords.vy + (DROPDOWNDIST << FRACBITS);
    ColInfo.EndCoords.vz = ColInfo.StartCoords.vz;

    M3dColij_InitLineInfo(&ColInfo);
    M3dZone_LineToItem(&ColInfo, 1);
    Sint32 GroundY = INT_MAX;
    if (ColInfo.pItem != 0) {
        GroundY = ColInfo.Position.vy;
    }

    CVector u = (p2 - p0) >> FRACBITS;
    CVector v = (p1 - p0) >> FRACBITS;

    for (Sint32 i = 0; i < n; i++) {
        Sint32 alpha = Rnd(ONE);
        Sint32 beta = Rnd(ONE);
        CVector p = ((alpha * u) + (beta * v)) >> FRACBITS;
        p = (p << FRACBITS) + p0;

        CVector a = p - middle;
        Utils_CalcUnit(a, a);
        a = (a * Rnd(40)) + (Normal * Rnd(40));

        if (ReplaySoundLockout == 0) {
            new CGlassBit(p, a, GroundY, r, g, b, 100, 100, 100);
        }
    }

    if (ShatterSound == 0) {
        ShatterSoundPos = middle;
        ShatterSound = 1;
    } else {
        CVector CamPos(MikeCamera[Camera_CurrentMikeCamera].Position.vx,
                       MikeCamera[Camera_CurrentMikeCamera].Position.vy,
                       MikeCamera[Camera_CurrentMikeCamera].Position.vz);
        CamPos <<= FRACBITS;
        if (Utils_CrapDist(CamPos, middle) < Utils_CrapDist(CamPos, ShatterSoundPos)) {
            ShatterSoundPos = middle;
        }
    }
}

/**
 * Play the sound of breaking glass if any glass broke since the last call.
 * Levels 1 and 4 use another sound than the rest.
 */
void Shatter_MaybeMakeGlassShatterSound(void) {
    if (ShatterSound) {
        SFX_PlayX(GLevel != 1 && GLevel != 4 ? SND_GLASS1 : SND_GLASS2, NormalSoundVolume, 0);
    }
    ShatterSound = 0;
}
