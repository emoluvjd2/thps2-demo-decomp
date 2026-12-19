// SHATTER.cpp -- Breaking model faces into textured chunks and glass shards
// Object: SHATTER.CPP, text 0x80030F94-0x80032888

#include "SHATTER.h"

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "globals.h"

// Globals
#include "CAMERASELECTION.h"
#include "LOWMEMORY.h"
#include "REPLAYSOUNDLOCKOUT.h"
#include "BIT.h"

#include "SFX.h"
#include "UTILS.h"
#include "M3DZONE.h"
#include "M3DCOLIJ.h"
#include "SMODEL.h"
#include "M3DFACE.h"
#include "PSXREGION.h"
#include <INLINE_C.H>
#include "TEXTURE.h"
#include "CBIT.h"
#include "CCHUNKBIT.h"
#include "CGLASSBIT.h"
#include "SCAMERA.h"
#include "CNONRENDEREDBIT.h"
#include "CRIBBON.h"
#include "CSMOKETRAIL.h"
#include "M3DMATHS.h"
#include "M3DASM.h"
#include "CVECTOROPS.h"
#include "GLEVEL.h"

// Types

struct tag_S_Pal;

/** Textured shatter chunk with angular velocity and an optional smoke trail. */
struct CShatterBit : public CChunkBit {
    struct CSVector mAngVel;
    struct CSmokeTrail *mpSmokeTrail;

    /** Build a spinning chunk from three corners around its centre. */
    CShatterBit(const CSVector &a, const CSVector &b, const CSVector &c,
                const CVector &pos, int Smoke);
    /** Delete the chunk's smoke trail. */
    virtual ~CShatterBit();
    /** Move, spin and age the chunk. */
    virtual void Move();
    /** Place the chunk and launch it away from the shatter centre. */
    void SetPos(const CVector & pos);
};

// Externals

// Globals
static CSVector *pNormal = 0;
static int ShatterSound = 0;

/**
 * Centre of the face being shattered, position of the glass sound to play,
 * and the CLUT, texture page and average colour of the face.
 */
static CVector ShatterCentre;
static CVector ShatterSoundPos;
static int VRAMClut;
static int VRAMTPage;
static Uint8 AverageR;
static Uint8 AverageG;
static Uint8 AverageB;

// Prototypes
static void Split(const CVector &a, const CVector &b, const CVector &c,
                  int au, int av, int bu, int bv, int cu, int cv,
                  unsigned int TextureWindow, int n);
static void TransformVertex(CVector &a, SVECTOR *pVertices, unsigned char *pVertexNums, int Vertex);
static void CalcRGB(int IsGouraud, unsigned int ColourInfo, int NumVertices, unsigned int * pColourTable);
void Shatter_Glass(int n, const CVector &p0, const CVector &p1, const CVector &p2,
                   const CVector &Normal, Uint8 r, Uint8 g, Uint8 b);

// Functions

/**
 * Build a shatter chunk from three corners around its centre.  The chunk
 * spins about X or Y at a random speed, lives 45 to 74 frames, is placed and
 * launched by SetPos, and half the time trails dark smoke.
 *
 * Address: 0x80030F94
 *
 * @param a First chunk vertex relative to its centre.
 * @param b Second chunk vertex relative to its centre.
 * @param c Third chunk vertex relative to its centre.
 * @param pos World-space chunk centre.
 * @param Smoke Unused; a random choice decides the smoke trail.
 */
CShatterBit::CShatterBit(const CSVector &a, const CSVector &b,
                         const CSVector &c, const CVector &pos, int Smoke)
    : CChunkBit(a, b, c)
{
    if (Rnd(2) != 0) {
        mAngVel.Set(Rnd(160) + 80, 0, 0);
    } else {
        mAngVel.Set(0, Rnd(160) + 80, 0);
    }
    mLifetime = (unsigned short)(Rnd(30) + 45);
    this->SetPos(pos);
    CalculateWorldCoords();
    if (Rnd(2) != 0) {
        CSmokeTrail *Smoke = new CSmokeTrail(mPos, 4, 128, 128, 128);
        mpSmokeTrail = Smoke;
        Smoke->mProtected = 1;
        mpSmokeTrail->SetScale(1200);
        mpSmokeTrail->SetTint(32, 32, 32);
    }
}

/**
 * Delete the chunk's smoke trail, if it has one.
 *
 * Address:   0x8003109C
 * CShatterBit::~CShatterBit()
 */
CShatterBit::~CShatterBit()
{
    CSmokeTrail *child = mpSmokeTrail;
    if (child != 0) {
        delete child;
    }
}

/**
 * Place the chunk and launch it.  The velocity points away from ShatterCentre
 * at a random speed, plus a random push along the face normal and a random
 * upward kick; one chunk in twenty moves twice as fast, and no chunk starts
 * moving down.  A chunk exactly at the shatter centre dies.
 *
 * Address:   0x80031110
 * CShatterBit::SetPos(const CVector &)
 *
 * @param pos  World position of the chunk's centre.
 */
void CShatterBit::SetPos(const CVector & pos)
{
    CBit::SetPos(pos);

    CVector d = pos - ShatterCentre;
    int Len = d.Length();
    if (Len != 0) {
        int Norm;
        mVel = ((Norm = Rnd(48)) * d) / Len;
    } else {
        Die();
    }

    int wobble = Rnd(45);
    CSVector *pn = pNormal;
    mVel.vx += wobble * pn->vx;
    mVel.vy += wobble * pn->vy;
    mVel.vz += wobble * pn->vz;

    int falloff = Rnd(175) << 12;
    mVel.vy -= falloff;

    if (Rnd(20) == 0) {
        int shift = 1;
        mVel <<= shift;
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
 *
 * Address:   0x8003128C
 * CShatterBit::Move(void)
 */
void CShatterBit::Move()
{
    CVector *pos = &mPos;
    *pos += mVel;
    // Apply the fixed gravity increment before rotating the shard.
    int gravity = mVel.vy;
    gravity += 20500;
    mVel.vy = gravity;
    mAngles += mAngVel;
    CSmokeTrail *ribbon = mpSmokeTrail;
    if (ribbon != 0) {
        ribbon->SetPos(*pos);
    }
    CalculateWorldCoords();
    Uint16 life = this->mLifetime;
    if (life != 0) {
        life = life - 1;
        this->mLifetime = life;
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
 * Address: 0x8003131C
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
                  int au, int av, int bu, int bv, int cu, int cv,
                  unsigned int TextureWindow, int n) {
    if (LowMemory != 0) {
        return;
    }

    if (n != 0) {
        CVector p;
        int pu;
        int pv;
        int MaxLen;
        int Side;
        int Len;
        int Gamma;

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
        return;
    }

    CVector sa = a >> 12;
    CVector sb = b >> 12;
    CVector sc = c >> 12;
    CVector Centre;
    CSVector OffA;
    CSVector OffB;
    CSVector OffC;

    Centre.vx = (sa.vx + sb.vx + sc.vx) / 3;
    Centre.vy = (sa.vy + sb.vy + sc.vy) / 3;
    Centre.vz = (sa.vz + sb.vz + sc.vz) / 3;

    OffA.vx = (Sint16)(sa.vx - Centre.vx);
    OffA.vy = (Sint16)(sa.vy - Centre.vy);
    OffA.vz = (Sint16)(sa.vz - Centre.vz);
    OffB.vx = (Sint16)(sb.vx - Centre.vx);
    OffB.vy = (Sint16)(sb.vy - Centre.vy);
    OffB.vz = (Sint16)(sb.vz - Centre.vz);
    OffC.vx = (Sint16)(sc.vx - Centre.vx);
    OffC.vy = (Sint16)(sc.vy - Centre.vy);
    OffC.vz = (Sint16)(sc.vz - Centre.vz);

    OffA += (Rnd(100) * *pNormal) >> 12;
    OffB += (Rnd(100) * *pNormal) >> 12;
    OffC += (Rnd(100) * *pNormal) >> 12;
    Centre <<= 12;

    UseCacheForBits = 0;
    CShatterBit *pBit = new CShatterBit(OffA, OffB, OffC, Centre, 0);
    UseCacheForBits = 1;
    pBit->SetRGB(AverageR, AverageG, AverageB);
    pBit->SetUVs(
        VRAMClut, VRAMTPage,
        au, av, bu, bv, cu, cv);
    pBit->mTexWin = TextureWindow;
}

/**
 * Transform one of a face's vertices by the current GTE rotation and
 * translation into a fixed-point world position.
 *
 * Address:   0x80031AD0
 * TransformVertex(CVector &, SVECTOR *, unsigned char *, int)
 *
 * @param a Receives the fixed-point world position.
 * @param pVertices Model vertex table.
 * @param pVertexNums Face-local vertex indices.
 * @param Vertex Index within the face's vertex-index list.
 */
static void TransformVertex(CVector &a, SVECTOR *pVertices, unsigned char *pVertexNums, int Vertex)
{
    SVECTOR *vertex = pVertices + pVertexNums[Vertex];
    gte_ldv0(vertex);
    gte_mvmva(1, 0, 0, 0, 0);
    gte_stlvnl(&a);
    // Promote the transformed coordinate into fixed-point space.
    int shiftValue = 12;
    int shift = shiftValue;
    a <<= shift;
}

/**
 * Set AverageR, AverageG and AverageB to a face's colour: its flat colour, or
 * the average of the colour-table entries of its three or four vertices.
 *
 * Address:   0x80031B2C
 * CalcRGB(int, unsigned int, int, unsigned int *)
 *
 * @param IsGouraud Nonzero when ColourInfo contains palette indices.
 * @param ColourInfo Packed colour or four colour-table indices.
 * @param NumVertices Three for triangles, four for quads.
 * @param pColourTable Region colour table used by Gouraud faces.
 */
static void CalcRGB(int IsGouraud, unsigned int ColourInfo, int NumVertices, unsigned int * pColourTable) {
    if (IsGouraud != 0) {
        unsigned int Col0 = pColourTable[ColourInfo & 0xff];
        unsigned int Col1 = pColourTable[(ColourInfo >> 8) & 0xff];
        unsigned int Col2 = pColourTable[(ColourInfo >> 16) & 0xff];

        int TotalRed = (Col0 & 0xff) + (Col1 & 0xff) + (Col2 & 0xff);
        int TotalGreen = ((Col0 >> 8) & 0xff) + ((Col1 >> 8) & 0xff) + ((Col2 >> 8) & 0xff);
        int TotalBlue = ((Col0 >> 16) & 0xff) + ((Col1 >> 16) & 0xff) + ((Col2 >> 16) & 0xff);

        if (NumVertices == 4) {
            unsigned int Col3 = pColourTable[ColourInfo >> 24];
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
 * Shatter one face of an item's model.  Untextured faces, and faces flagged
 * as glass, burst into glass shards; other textured faces split into
 * textured chunks, a quad as two triangles.  The face's average colour and
 * centre are worked out first, and nothing is spawned when memory is low.
 *
 * Address:   0x80031CA4
 * Shatter_Face(Item *, unsigned int *, int, int, int, int, int)
 *
 * @param pItem  Item whose model contains the face.
 * @param pFace  Face packet in the item's model.
 * @param NumSplits  Number of times each triangle is split into chunks.
 * @param MakeFlash  Unused.
 * @param UseFlags  Nonzero to handle only faces marked as shatterable.
 * @param ModifyFlags  Nonzero to mark the face shattered and clear its
 *                     shatterable flag and face flags 0x80 and 0x100.
 * @param TryToShatter  Nonzero to spawn the pieces; zero only updates flags.
 * @return 0 when the face is not shatterable, 2 when glass shards were
 *         created, otherwise 1.
 */
int Shatter_Face(Item * pItem, unsigned int * pFace, int NumSplits, int MakeFlash, int UseFlags, int ModifyFlags, int TryToShatter) {
    SModel *pModel;
    SVECTOR *pVertices, *pNormals;
    unsigned char *pVertexNums;
    Texture *pTexture;
    MATRIX Transform;
    CVector a, b, c;
    int retval;

    /* A face packet holds 16-bit flags and length, four vertex numbers, a
     * colour word, the normal offset, 16-bit shatter flags, then either an
     * embedded Texture or a pointer to one. */
    pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
    pVertices = pModel->Vertices;
    pNormals = pVertices + pModel->NumVertices;
    M3dFaceHeader &header = M3dFace_Header(pFace);
    pVertexNums = header.vertexIndices;

    Uint16 &flags = header.flags;
    Uint16 &surface = header.surfaceFlags;

    if (UseFlags) {
        if (!(surface & M3dFace_Shatterable)) {
            return 0;
        }

        if (ModifyFlags) {
            surface |= M3dFace_NonSolid;
            surface &= ~M3dFace_Shatterable;
            flags &= ~M3dFace_STP;
            flags &= ~0x100;

            if (!TryToShatter) {
                if ((flags & M3dFace_SemiTransparent) ||
                    !(flags & M3dFace_Textured)) {
                    flags &= ~M3dFace_SemiTransparent;
                }
            }
        }
    }

    if (!TryToShatter) {
        return 1;
    }

    if (flags & M3dFace_Textured) {
        pTexture = reinterpret_cast<Texture *>(pFace + M3dFace_TextureWord);
        if (!(flags & M3dFace_InlineTexture)) {
            pTexture = reinterpret_cast<Texture *>(pFace[M3dFace_TextureWord]);
        }
        int clut = pTexture->clut;
        int tpage = pTexture->tpage;
        VRAMClut = clut;
        VRAMTPage = tpage;
    }

    pNormal = reinterpret_cast<CSVector *>(pNormals + M3dFace_NormalIndex(header));

    M3dMaths_RotMatrixYXZ(
        (SVECTOR *)&pItem->Angles, &Transform);
    SetRotMatrix(&Transform);
    M3dAsm_SetTransVector(&pItem->Position);

    TransformVertex(a, pVertices, pVertexNums, 0);
    TransformVertex(b, pVertices, pVertexNums, 1);
    TransformVertex(c, pVertices, pVertexNums, 2);

    retval = 1;

    if (flags & M3dFace_Triangle) {
        CalcRGB(flags & M3dFace_Gouraud, header.color, 3,
                PSXRegion[pItem->Region].pColourTable);
        ShatterCentre.vx = (((a.vx >> 12) + (b.vx >> 12) + (c.vx >> 12)) / 3) << 12;
        ShatterCentre.vy = (((a.vy >> 12) + (b.vy >> 12) + (c.vy >> 12)) / 3) << 12;
        ShatterCentre.vz = (((a.vz >> 12) + (b.vz >> 12) + (c.vz >> 12)) / 3) << 12;

        if ((flags & M3dFace_SemiTransparent) ||
            !(flags & M3dFace_Textured)) {
            if (!LowMemory) {
                CVector norm;
                int nx = pNormal->vx;
                int ny = pNormal->vy;
                int nz = pNormal->vz;
                norm.vx = nx;
                norm.vy = ny;
                norm.vz = nz;
                Shatter_Glass(15, a, b, c, norm, AverageR, AverageG, AverageB);
                retval = 2;
            }
            if (ModifyFlags) {
                flags &= ~M3dFace_SemiTransparent;
            }
        } else {
            unsigned int TextureWindow = 0;
            if (flags & M3dFace_AnimatedTexture) {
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
        CalcRGB(flags & M3dFace_Gouraud, header.color, 4,
                PSXRegion[pItem->Region].pColourTable);
        ShatterCentre.vx = (((a.vx >> 12) + (b.vx >> 12) + (c.vx >> 12) + (d.vx >> 12)) >> 2) << 12;
        ShatterCentre.vy = (((a.vy >> 12) + (b.vy >> 12) + (c.vy >> 12) + (d.vy >> 12)) >> 2) << 12;
        ShatterCentre.vz = (((a.vz >> 12) + (b.vz >> 12) + (c.vz >> 12) + (d.vz >> 12)) >> 2) << 12;

        if ((flags & M3dFace_SemiTransparent) ||
            !(flags & M3dFace_Textured)) {
            if (!LowMemory) {
                CVector norm;
                int nx = pNormal->vx;
                int ny = pNormal->vy;
                int nz = pNormal->vz;
                norm.vx = nx;
                norm.vy = ny;
                norm.vz = nz;
                Shatter_Glass(30, a, b, c, norm, AverageR, AverageB, AverageB);
                retval = 2;
            }
            if (ModifyFlags) {
                flags &= ~M3dFace_SemiTransparent;
            }
        } else {
            unsigned int TextureWindow = 0;
            if (flags & M3dFace_AnimatedTexture) {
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
 * Shatter the faces of an item's model.  Each face is split once with a
 * one-in-five chance.  After six faces have been handled without glass, the
 * remaining faces only have their flags updated.  With ModifyFlags, an item
 * that had any face handled gets item flag 1.
 *
 * Address:   0x800322BC
 * Shatter_Item(Item *, int, int)
 *
 * @param pItem  Item to shatter.
 * @param UseFlags Nonzero to require the face's shatter-eligibility bit.
 * @param ModifyFlags Nonzero to record the shattering in the face and item
 *                    flags.
 * @return 1 when any face was handled, otherwise 0.
 */
int Shatter_Item(Item * pItem, int UseFlags, int ModifyFlags) {
    int num;
    int i;
    int Shattered;
    int comeback;
    SModel *pModel;
    unsigned int *pFace;
    int NumFaces;

    num = 0;
    i = 0;
    Shattered = 0;
    pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
    NumFaces = pModel->NumFaces;
    SVECTOR *normals = pModel->Vertices + pModel->NumVertices;
    pFace = M3dFace_First(normals, pModel->NumNormals);

    if (NumFaces != 0)
    {
        do
        {
            comeback = Shatter_Face(pItem, pFace, Rnd(5) == 0, 0, UseFlags, ModifyFlags, num < 6);
            if (comeback != 0)
            {
                Shattered = 1;
                if (comeback == 1)
                    num++;
            }
            i++;
            pFace += M3dFace_Words(*pFace);
        } while (i < NumFaces);
    }
    if ((ModifyFlags != 0) && (Shattered != 0))
        pItem->Flags |= 1;
    return Shattered;
}

/**
 * Distribute glass shards across a triangle and retain the nearest shatter
 * position for the frame-level glass sound.
 *
 * Address: 0x800323F4
 *
 * @param n Number of glass shards to create.
 * @param p0 First triangle vertex.
 * @param p1 Second triangle vertex.
 * @param p2 Third triangle vertex.
 * @param Normal Triangle normal used to bias shard velocity.
 * @param r Red shard colour component.
 * @param g Green shard colour component.
 * @param b Blue shard colour component.
 */
void Shatter_Glass(int n, const CVector &p0, const CVector &p1, const CVector &p2,
                   const CVector &Normal, Uint8 r, Uint8 g, Uint8 b) {
    CVector middle = (p1 + p2) >> 1;

    SLineInfo ColInfo;
    ColInfo.StartCoords.vx = middle.vx + Normal.vx * 500;
    ColInfo.StartCoords.vy = middle.vy + Normal.vy * 500;
    ColInfo.StartCoords.vz = middle.vz + Normal.vz * 500;
    ColInfo.EndCoords.vx = ColInfo.StartCoords.vx;
    ColInfo.EndCoords.vy = ColInfo.StartCoords.vy + (3000 << 12);
    ColInfo.EndCoords.vz = ColInfo.StartCoords.vz;

    int GroundY;
    M3dColij_InitLineInfo(&ColInfo);
    M3dZone_LineToItem(&ColInfo, 1);
    GroundY = 0x7fffffff;
    if (ColInfo.pItem != 0) {
        GroundY = ColInfo.Position.vy;
    }

    CVector u = (p2 - p0) >> 12;
    CVector v = (p1 - p0) >> 12;

    for (int i = 0; i < n; i++) {
        int alpha = Rnd(0x1000);
        int beta = Rnd(0x1000);
        CVector p = ((alpha * u) + (beta * v)) >> 12;
        p = (p << 12) + p0;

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
        CVector CamPos;
        CamPos.vx = MikeCamera[Camera_CurrentMikeCamera].Position.vx;
        CamPos.vy = MikeCamera[Camera_CurrentMikeCamera].Position.vy;
        CamPos.vz = MikeCamera[Camera_CurrentMikeCamera].Position.vz;
        int shift = 12;
        CamPos <<= shift;
        unsigned int centreDistance = Utils_CrapDist(CamPos, middle);
        unsigned int previousDistance = Utils_CrapDist(CamPos, ShatterSoundPos);
        if (centreDistance < previousDistance) {
            ShatterSoundPos = middle;
        }
    }
}

/**
 * Play the glass-shatter sound if any glass shattered since the last call (a
 * different sample on levels 1 and 4), then clear the request.
 *
 * Address:   0x80032838
 * Shatter_MaybeMakeGlassShatterSound(void)
 */
void Shatter_MaybeMakeGlassShatterSound(void) {
    if (ShatterSound) {
        int level = GLevel;
        int sound = 58;
        if (level != 1 && level != 4) {
            sound = 42;
        }
        SFX_PlayX(sound, 0x2000, 0);
    }
    ShatterSound = 0;
}
