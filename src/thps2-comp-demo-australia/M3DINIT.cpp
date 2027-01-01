// Renderer initialization and loaded-model runtime fixups.

#include "M3DINIT.h"
#include "DBAPI.h"

#include "TYPES.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "SMODEL.h"
#include "M3DFACE.h"
#include "M3D.h"
#include "VERTICES.h"

// Texture-wibble table of 16 amplitude rows of 64 sine samples.
#include "WIBBLETABLES.h"
#include "RCOSSIN.h"

// Fog, default LOD distance, fade color and vertex-workspace globals, defined
// by M3D.cpp.
#include "DPQGLOBALS.h"
#include "M3DINITSTATE.h"
#include "M3DCOLOURSTATE.h"
#include "PROJECTEDVERTICES.h"
#include "TEXTURE.h"
#include "GPUCODES.h"

/**
 * Parts of the skater that is loaded with the big-head cheat, and how far the
 * head is moved. Nothing uses the board and the wheels once they are set.
 */
Sint32 GHeadPart = NoSkaterPart;
Sint32 GBoardPart = NoSkaterPart;
Sint32 GWheel1Part = NoSkaterPart;
Sint32 GWheel2Part = NoSkaterPart;
Sint32 GHeadUp = 7;

/** The last part of a skater that has all of them. */
enum { LastSkaterPart = 18 };

/** Fog maximum from the last M3dInit_SetFoggingParams call. */
Sint32 LastDpqMax;

/**
 * Fog minimum from the last M3dInit_SetFoggingParams call; camera points move
 * the fog range out from these two values.
 */
Sint32 LastDpqMin;

/** Fog shift from the last M3dInit_SetFoggingParams call. Nothing reads it. */
Sint32 LastDpqShift;

/**
 * Initializes the renderer's vertex workspace, display geometry, fog defaults,
 * texture-wibble table and fade color.
 *
 * WibbleTables receives 16 amplitude rows of 64 sine samples each.
 */
void M3dInit_InitAtStart(void)
{
    ProjectedVertices = (SProjectedVertex *)Vertices;
    RotatedVertices = (SRotatedVertex *)(Vertices + MAXVERTICES);
    M3dInit_SetResolution(SCREENWIDTH, SCREENHEIGHT);
    M3dInit_SetFoggingParams(0, M3dDefaultFogMinimum, M3dDefaultFogRange);

    Sint32 Amp;
    Sint32 Angle;
    Sint16 *pHalfword;
    for (Amp = 0, pHalfword = WibbleTables; Amp < WibbleAmplitudeCount; Amp++)
    {
        for (Angle = 0; Angle < FullTurn; Angle += FullTurn / WibbleSamplesPerCycle)
        {
            *pHalfword++ = (SinCosTable[Angle].Sin * Amp) >> 4;
        }
    }

    M3d_FadeColour = DbBlackSky;
}

/**
 * Stores the display dimensions and derives the 4.12 fixed-point pixel aspect.
 *
 * @param X Display width in pixels.
 * @param Y Display height in pixels.
 */
void M3dInit_SetResolution(Uint32 X, Uint32 Y)
{
    Xres = X;
    Yres = Y;
    // The screen is four units wide for three high.
    if (X * 3 > Y * 4)
    {
        PixelAspectX = ONE;
        PixelAspectY = X * 3 * ONE / (Y * 4);
    }
    else
    {
        PixelAspectY = ONE;
        PixelAspectX = Y * 4 * ONE / (X * 3);
    }
}

/**
 * Stores the ends of the fog and the shift that brings its range to about 4096.
 *
 * @param Dummy Unused.
 * @param Min Fog minimum distance.
 * @param Range Fog distance range.
 */
void M3dInit_SetFoggingParams(Sint32 Dummy, Sint32 Min, Uint32 Range)
{
    DpqMin = Min;
    DpqMax = Min + Range;
    DpqShift = 0;

    while (Range < ONE)
    {
        Range <<= 1;
        DpqShift++;
    }

    while (Range > ONE)
    {
        Range >>= 1;
        DpqShift--;
    }

    LastDpqMax = DpqMax;
    LastDpqMin = DpqMin;
    LastDpqShift = DpqShift;
}

/**
 * Applies the runtime fixups to the models and items of a PSX file that
 * ProcessNewPSX has just loaded into a region.  The vertex and face data are
 * modified in place; the file itself holds the unmodified values.
 *
 * Vertices (per model):
 *   - VERTEXFLAGS_STITCH: shared with other models.  The region stays on the
 *     fast path only while each model's vertex count plus the shared vertices
 *     counted so far is at most MaxFastVertices.
 *   - VERTEXFLAGS_GHOST: X becomes Y times eight, the byte offset of the shared
 *     vertex it stands for, and Y is zeroed.
 *   - VERTEXFLAGS_ALWAYSFACING: a sprite; the model gets
 *     MODELFLAGS_ALWAYSFACING.
 *   - The other vertices of the GHeadPart model are enlarged for the big-head
 *     cheat (x*3, y*2 + GHeadUp*16, z*3, and z -= 240 if GHeadUp is negative).
 * Normals (when NumNormals == NumVertices + NumFaces):
 *   The first two flags are copied from each vertex to its normal, and the
 *   normal of a ghost vertex takes its X byte offset and a zero Y.
 * Faces (per model):
 *   - The normal index becomes a byte offset into the normals.
 *   - A face without FACEFLAGS_TRANSPARENT has FACEFLAGS_TRANSRATELO toggled.
 *     A face that then has neither is not drawn.
 *   - Without FACEFLAGS_VERTEXCOLOURS the color word is masked to 24 bits.
 *   - Faces with FACEFLAGS_PACKEDTEXTURE have the texture pointer and UV words
 *     repacked as UV pairs with the texture's clut and tpage. Those with
 *     FACEFLAGS_TILED take the texture window word. The others have the
 *     texture's base UV added to all four UVs.
 *   - Triangles copy vertex index 2 to index 3.
 * Model flags from the faces:
 *   - MODELFLAGS_NONCOLLIDABLE: every face is FU_NONCOLLIDABLE.
 *   - MODELFLAGS_INVISIBLE: no face is drawn.
 *   - MODELFLAGS_SUBDIVIDABLE and MODELFLAGS_LIT: at least one face is.
 * Items (after all models):
 *   The items are linked and get their region. Those whose model is
 *   non-collidable or invisible get the item flag of that kind.
 *
 * @param Region  PSX region index.
 */
void M3dInit_ParsePSX(Sint32 Region)
{
    SModel *pModel;
    Item *pItem;
    Uint32 *pFace;
    Uint32 Fastable;
    Sint32 i;
    Sint32 j;
    Sint32 NumModels;
    Sint32 NumParts;
    Sint32 NumItems;
    Sint32 NumVertices;
    Sint32 NumNormals;
    Sint32 NumFaces;
    Sint32 NumStitchVertices;
    Texture *pTex;
    SVECTOR *pVertex;
    SVECTOR *pNormal;
    Uint16 clut;
    Uint16 tpage;
    Uint16 u0v0;
    Uint16 u1v1;
    Uint16 u2v2;
    Uint16 u3v3;
    Uint16 baseUV;
    Uint32 OrOfFlags;
    Uint32 AndOfFUFlags;

    // The board and the wheels are the last three parts, or the first three when
    // the head comes last.
    if (GHeadPart != NoSkaterPart)
    {
        if (GHeadPart == LastSkaterPart)
        {
            GBoardPart = 0;
            GWheel1Part = 1;
            GWheel2Part = 2;
        }
        else
        {
            GBoardPart = LastSkaterPart - 2;
            GWheel1Part = LastSkaterPart - 1;
            GWheel2Part = LastSkaterPart;
        }
    }

    // The model count precedes ppModels; ppModels[0] starts the contiguous mesh data.
    NumStitchVertices = 0;
    Fastable = 1;
    NumParts = 0;
    NumModels = PSXFile_ModelCount(PSXRegion[Region].ppModels);
    pModel = PSXRegion[Region].ppModels[0];

    for (i = 0; i < NumModels; i++)
    {
        OrOfFlags = 0;
        AndOfFUFlags = ~0;
        NumVertices = pModel->NumVertices;
        NumNormals = pModel->NumNormals;
        NumFaces = pModel->NumFaces;

        if (pModel->NextLOD == SModel_NoNextLOD)
        {
            NumParts++;
        }
        // A zMax of -1 requests the default LOD distance.
        if (pModel->zMax == SModel_DefaultLODDistance)
        {
            pModel->zMax = M3d_DefaultLODDistance;
        }

        for (j = 0, pVertex = pModel->Vertices; j < NumVertices; j++, pVertex++)
        {
            // Enlarge the head for the big-head cheat.
            if (i == GHeadPart && (pVertex->pad & (VERTEXFLAGS_GHOST | VERTEXFLAGS_ALWAYSFACING)) == 0)
            {
                pVertex->vx *= 3;
                pVertex->vy *= 2;
                pVertex->vz *= 3;
                pVertex->vy += GHeadUp * 16;
                if (GHeadUp < 0)
                {
                    pVertex->vz -= 240;
                }
            }

            // A ghost vertex names the vertex it stands for by byte offset from now on.
            if ((pVertex->pad & VERTEXFLAGS_GHOST) != 0)
            {
                pVertex->vx = pVertex->vy << Vertex_StitchShift;
                pVertex->vy = 0;
            }

            if ((pVertex->pad & VERTEXFLAGS_ALWAYSFACING) != 0)
            {
                pModel->Flags |= MODELFLAGS_ALWAYSFACING;
            }

            // The fast path has room for a limited number of stitches.
            if ((pVertex->pad & VERTEXFLAGS_STITCH) != 0)
            {
                NumStitchVertices++;
            }
        }

        if (NumVertices + NumStitchVertices > MaxFastVertices)
        {
            Fastable = 0;
        }

        // With a normal for each vertex and face, stitch the vertex normals too.
        if (NumNormals == NumFaces + NumVertices)
        {
            pNormal = pVertex;
            pVertex -= NumVertices;
            for (j = 0; j < NumVertices; j++, pNormal++, pVertex++)
            {
                if (pVertex->pad & VERTEXFLAGS_STITCH) pNormal->pad |= VERTEXFLAGS_STITCH;
                if (pVertex->pad & VERTEXFLAGS_GHOST)
                {
                    pNormal->pad |= VERTEXFLAGS_GHOST;
                    pNormal->vx = pVertex->vx;
                    pNormal->vy = 0;
                }
            }
        }

        // Resolve normal indices and repack inline texture coordinates
        // before the renderer and collision cache start reading faces.
        pFace = M3dFace_First(pVertex, NumNormals);
        for (j = 0; j < NumFaces; j++)
        {
            // Loaded faces address normals by byte offset.
            M3dFace_Header(pFace).normal *= sizeof(SVECTOR);

            // Afterward a face with neither of the two flags is one that is not drawn.
            if ((pFace[CFACE_FLAGS] & FACEFLAGS_TRANSPARENT) == 0)
            {
                pFace[CFACE_FLAGS] ^= FACEFLAGS_TRANSRATELO;
            }

            if ((pFace[CFACE_FLAGS] & FACEFLAGS_VERTEXCOLOURS) == 0)
            {
                pFace[CFACE_COLOUR] &= RGBMask;
            }

            // The file carries texture data when both bits are set.
            if ((pFace[CFACE_FLAGS] & FACEFLAGS_PACKEDTEXTURE) == FACEFLAGS_PACKEDTEXTURE)
            {
                u0v0 = pFace[CFACE_UV01];
                u1v1 = pFace[CFACE_UV01] >> 16;
                u2v2 = pFace[CFACE_UV23];
                u3v3 = pFace[CFACE_UV23] >> 16;
                pTex = (Texture *)pFace[CFACE_TEXTURENUM];
                clut = pTex->clut;
                tpage = pTex->tpage;

                if ((pFace[CFACE_FLAGS] & FACEFLAGS_TILED) != 0)
                {
                    pFace[CFACE_TEXWIN] = pTex->TexWin;
                }
                else
                {
                    baseUV = *(Uint16 *)&pTex->u0;
                    u0v0 += baseUV;
                    u1v1 += baseUV;
                    u2v2 += baseUV;
                    u3v3 += baseUV;
                }
                pFace[CFACE_UV0CLUT] = u0v0 | (clut << 16);
                pFace[CFACE_UV1TPAGE] = u1v1 | (tpage << 16);
                pFace[CFACE_UV23] = u2v2 | (u3v3 << 16);
            }

            OrOfFlags |= pFace[CFACE_FLAGS];
            AndOfFUFlags &= M3dFace_SurfaceFlags(pFace);

            if ((pFace[CFACE_FLAGS] & FACEFLAGS_TRIANGLE) != 0)
            {
                // Close the triangle: its last corner goes into the fourth slot too.
                M3dFace_Header(pFace).vertexIndices[3] = M3dFace_Header(pFace).vertexIndices[2];
            }

            pFace += FACELEN(pFace[CFACE_FLAGS]);
        }

        // Test the surface flags separately from the rendering flags.
        if ((AndOfFUFlags & FU_NONCOLLIDABLE) != 0)
        {
            pModel->Flags |= MODELFLAGS_NONCOLLIDABLE;
        }
        if ((OrOfFlags & FACEFLAGS_TRANSPARENCY) == 0)
        {
            pModel->Flags |= MODELFLAGS_INVISIBLE;
        }
        if ((OrOfFlags & FACEFLAGS_SUBDIVIDABLE) != 0)
        {
            pModel->Flags |= MODELFLAGS_SUBDIVIDABLE;
        }
        if ((OrOfFlags & FACEFLAGS_LIT) != 0)
        {
            pModel->Flags |= MODELFLAGS_LIT;
        }
        // The next model follows the last face.
        pModel = (SModel *)pFace;
    }

    PSXRegion[Region].Fastable = Fastable;
    PSXRegion[Region].NumParts = NumParts;

    NumItems = PSXFile_ItemCount(PSXRegion[Region].pPSX);
    pItem = PSXFile_Items(PSXRegion[Region].pPSX);
    for (i = 0; i < NumItems; i++, pItem++)
    {
        if (i < NumItems - 1)
        {
            pItem->NextItem = pItem + 1;
        }
        else
        {
            pItem->NextItem = 0;
        }
        pItem->Region = Region;
        if ((PSXRegion[pItem->Region].ppModels[pItem->Model]->Flags & MODELFLAGS_NONCOLLIDABLE) != 0)
        {
            pItem->Flags |= ITEMFLAGS_NONCOLLIDABLE;
        }
        if ((PSXRegion[pItem->Region].ppModels[pItem->Model]->Flags & MODELFLAGS_INVISIBLE) != 0)
        {
            pItem->Flags |= ITEMFLAGS_INVISIBLE;
        }
    }
}

/** Wibble amplitudes below this are left out. */
enum { SmallestWibble = 6 };

/**
 * Marks each texture-wibble item whose U or V amplitudes are all small enough
 * to skip, by setting its ZeroUAmplitudes or ZeroVAmplitudes flag.
 *
 * Each item header is followed by four vertex records per face.  A vertex
 * whose amplitude (the upper nibble of its amplitude/phase byte) is at
 * least SmallestWibble clears the matching flag.  A zero ItemOffset ends the table.
 *
 * @param pTexWibItemInfo  First item record of a texture-wibble packet.
 */
void M3dInit_FlagZeroWibbles(STexWibItemInfo *pTexWibItemInfo)
{
    while (1)
    {
        if (pTexWibItemInfo->ItemOffset == 0)
        {
            break;
        }

        Sint32 NumFaces = pTexWibItemInfo->NumFaces;
        STexWibVertInfo *pTexWibVertInfo = (STexWibVertInfo *)(pTexWibItemInfo + 1);

        pTexWibItemInfo->ZeroUAmplitudes = 1;
        pTexWibItemInfo->ZeroVAmplitudes = 1;
        for (Sint32 i = 0; i < NumFaces; i++)
        {
            if ((pTexWibVertInfo->uAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroUAmplitudes = 0;
            if ((pTexWibVertInfo->vAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroVAmplitudes = 0;
            pTexWibVertInfo++;
            if ((pTexWibVertInfo->uAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroUAmplitudes = 0;
            if ((pTexWibVertInfo->vAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroVAmplitudes = 0;
            pTexWibVertInfo++;
            if ((pTexWibVertInfo->uAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroUAmplitudes = 0;
            if ((pTexWibVertInfo->vAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroVAmplitudes = 0;
            pTexWibVertInfo++;
            if ((pTexWibVertInfo->uAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroUAmplitudes = 0;
            if ((pTexWibVertInfo->vAmpPhase >> 4) >= SmallestWibble) pTexWibItemInfo->ZeroVAmplitudes = 0;
            pTexWibVertInfo++;
        }
        // The next item follows the last vertex.
        pTexWibItemInfo = (STexWibItemInfo *)pTexWibVertInfo;
    }
}
