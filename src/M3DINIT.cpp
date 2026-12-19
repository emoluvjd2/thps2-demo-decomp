// Renderer initialization and loaded-model runtime fixups.

#include "M3DINIT.h"
// Region and model record types read by the PSX model initializer.

#include "TYPES.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
#include <STDDEF.H>
#include <MEMORY.H>
#include <LIBGTE.H>
#include "SMODEL.h"
#include "M3DFACE.h"
#include "M3D.h"
#include "VERTICES.h"

// Texture-wibble table of 16 amplitude rows of 64 sine samples.
#include "WIBBLETABLES.h"
#include "RCOSSIN.h"

// Fog, default LOD distance, fade colour and vertex-workspace globals, defined
// by M3D.cpp.
#include "DPQGLOBALS.h"
#include "M3DINITSTATE.h"
#include "M3DCOLOURSTATE.h"
#include "PROJECTEDVERTICES.h"
#include "TEXTURE.h"

// Vertex, model, and item flag bits of the serialized PSX model data.
#define M3DINIT_VERTEX_STITCH_SOURCE 0x01
#define M3DINIT_VERTEX_STITCHED 0x02
#define M3DINIT_VERTEX_SPRITE 0x10
#define M3DINIT_RGB_MASK 0xffffff

/** Return the first vertex record following a texture-wibble item header. */
static inline STexWibVertInfo *M3dInit_GetFirstWibVertex(
    STexWibItemInfo *pTexWibItemInfo)
{
    return (STexWibVertInfo *)(pTexWibItemInfo + 1);
}

/** Return the item header that follows an item's last vertex record. */
static inline STexWibItemInfo *M3dInit_GetNextWibItem(
    STexWibVertInfo *pTexWibVertInfo)
{
    return (STexWibItemInfo *)pTexWibVertInfo;
}

struct tag_S_Pal;

/** Return a pointer to the vertex type flags kept in an SVECTOR's pad field. */
static inline Uint16 *M3dInit_GetVertexType(SVECTOR *pVertex)
{
    return (Uint16 *)&pVertex->pad;
}

/** Return the model header that follows the end of a model's face list. */
static inline SModel *M3dInit_GetNextModel(Uint32 *pFace)
{
    return (SModel *)pFace;
}

// Enlarged-head part indices (-1 when no part is enlarged) and head offset.
int GHeadPart = -1;
int GBoardPart = -1;
int GWheel1Part = -1;
int GWheel2Part = -1;
int GHeadUp = 7;

/** Fog maximum from the last M3dInit_SetFoggingParams call. */
int LastDpqMax = 0;

/**
 * Fog minimum from the last M3dInit_SetFoggingParams call; camera points move
 * the fog range out from these two values.
 */
int LastDpqMin = 0;

/** Fog shift from the last M3dInit_SetFoggingParams call. */
int LastDpqShift = 0;

// Functions

/**
 * Initializes the renderer's vertex workspace, display geometry, fog defaults,
 * texture-wibble table and fade colour.
 *
 * WibbleTables receives 16 amplitude rows of 64 sine samples each.
 */
void M3dInit_InitAtStart(void) {
    ProjectedVertices = reinterpret_cast<SProjectedVertex *>(Vertices);
    RotatedVertices =
        reinterpret_cast<SRotatedVertex *>(Vertices + M3dVerticesPerBuffer);
    M3dInit_SetResolution(512, 240);
    M3dInit_SetFoggingParams(0, 6000, 2048);

    int Amp = 0;
    Sint16 *pHalfword = WibbleTables;
    while (Amp < WibbleAmplitudeCount) {
        for (int Angle = 0; Angle < 4096; Angle += 4096 / WibbleSamplesPerCycle) {
            *pHalfword++ = (SinCosTable[Angle].Sin * Amp) >> 4;
        }
        Amp++;
    }

    M3d_FadeColour = 0x80000000;
}

/**
 * Stores the display dimensions and derives the 4.12 fixed-point pixel aspect.
 *
 * @param X Display width in pixels.
 * @param Y Display height in pixels.
 */
void M3dInit_SetResolution(Uint32 X, Uint32 Y) {
    Uint32 widthTimes3 = (X << 1) + X;
    Uint32 heightTimes4 = Y << 2;
    Xres = X;
    Yres = Y;
    if (heightTimes4 < widthTimes3) {
        PixelAspectX = 4096;
        PixelAspectY = (widthTimes3 << 12) / heightTimes4;
    } else {
        PixelAspectY = 4096;
        PixelAspectX = (Y << 14) / widthTimes3;
    }
}

/**
 * Stores the fog endpoints and normalizes the range around 4096 while
 * recording the corresponding binary shift.
 *
 * @param Dummy Unused.
 * @param Min Fog minimum distance.
 * @param Range Fog distance range.
 */
void M3dInit_SetFoggingParams(int Dummy, int Min, unsigned int Range) {
    DpqMin = Min;
    Min += Range;
    DpqMax = Min;
    DpqShift = 0;

    if (Range < 4096) {
        do {
            Range <<= 1;
            DpqShift = DpqShift + 1;
        } while (Range < 4096);
    }

    while (Range > 4096) {
        Range >>= 1;
        DpqShift = DpqShift - 1;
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
 *   - Type bit 0 (0x01): stitch source.  The region stays on the fast path
 *     only while each model's vertex count plus the stitch sources counted so
 *     far is at most 100.
 *   - Type bit 1 (0x02): stitched vertex.  X becomes Y<<3, the byte offset of
 *     the source vertex it copies at runtime, and Y is zeroed.
 *   - Type bit 4 (0x10): sprite vertex; sets model flag 0x100.
 *   - The other vertices of the GHeadPart model are enlarged for the big-head
 *     cheat (x*3, y*2 + GHeadUp*16, z*3, and z -= 240 if GHeadUp is negative).
 * Normals (when NumNormals == NumVertices + NumFaces):
 *   The stitch type bits are copied from each vertex to its normal, and a
 *   stitched normal takes the vertex's X byte offset and a zero Y.
 * Faces (per model):
 *   - The normal index (low halfword of word 3) is shifted left 3 to become a
 *     byte offset into the normal array.
 *   - If bit 6 is clear, bit 7 is toggled.
 *   - If bit 11 (Gouraud) is clear, the colour word is masked to 24 bits.
 *   - Textured faces (bits 0 and 1 set) have the texture pointer and UV words
 *     repacked as UV pairs with the texture's clut and tpage.  Animated faces
 *     (bit 5 set) also take the texture window word; the others have the
 *     texture's base UV added to all four UVs.
 *   - Triangles (bit 4 set) copy vertex index 2 to index 3.
 *   - The top 14 bits of the flag word give the face's length in words.
 * Model flags accumulated from the faces:
 *   0x10: every face carries the non-solid surface flag
 *   0x20: no face has bit 6 or 7 set after the fixup (the renderer skips
 *         such models)
 *   0x40: at least one face has bit 12 set (environment mapping)
 *   0x04: at least one face has bit 2 set (UV coordinates)
 * Items (after all models):
 *   Link the items and record their region. The line pass skips items with
 *   all non-solid faces. The visibility pass culls items with hidden models.
 *
 * @param Region  PSX region index.
 */
void M3dInit_ParsePSX(int Region) {
    SModel *pModel;
    Item *pItem;
    Uint32 *pFace;
    unsigned int Fastable;
    int i;
    int j;
    int NumModels;
    int NumParts;
    int NumItems;
    int NumVertices; // Mesh vertex count
    int NumNormals; // Mesh normal count
    int NumFaces;  // Mesh face count
    int NumStitchVertices;
    Texture *pTex;
    SVECTOR *pVertex;
    SVECTOR *pNormal;
    Uint16 clut;
    Uint16 tpage;
    Uint16 u0v0;
    Uint16 u1v1;
    Uint16 u2v2;
    Uint16 u3v3;
    Uint32 OrOfFlags;
    unsigned int AndOfFUFlags;

    // With a head part set, the board and wheels are parts 0-2 when the head is
    // part 18, otherwise parts 16-18.
    if (GHeadPart != -1) {
        if (GHeadPart == 18) {
            GBoardPart = 0;
            GWheel1Part = 1;
            GWheel2Part = 2;
        } else {
            GBoardPart = 16;
            GWheel1Part = 17;
            GWheel2Part = 18;
        }
    }

    // The model count precedes ppModels; ppModels[0] starts the contiguous mesh data.
    NumStitchVertices = 0;
    Fastable = 1;
    NumParts = 0;
    NumModels = PSXFile_ModelCount(PSXRegion[Region].ppModels);
    i = 0;
    pModel = PSXRegion[Region].ppModels[0];

    if (0 < NumModels) {
        do {
            OrOfFlags = 0;
            AndOfFUFlags = -1;
            NumVertices = pModel->NumVertices;
            NumNormals = pModel->NumNormals;
            NumFaces = pModel->NumFaces;

            if (pModel->NextLOD == 0xffff) {
                NumParts = NumParts + 1;
            }
            j = 0;
            // A zMax of -1 requests the default LOD distance.
            if (pModel->zMax == AndOfFUFlags) {
                pModel->zMax = M3d_DefaultLODDistance;
            }
            pVertex = pModel->Vertices;

            // VERTEX LOOP
            if (NumVertices != 0) {
                int headUp = GHeadUp;
                do {
                    // Head-part enlargement for the big-head cheat.
                    if ((i == GHeadPart) &&
                        ((pVertex->pad & (M3DINIT_VERTEX_STITCHED |
                            M3DINIT_VERTEX_SPRITE)) == 0)) {
                        pVertex->vx = pVertex->vx * 3;
                        pVertex->vy = pVertex->vy * 2;
                        pVertex->vz = pVertex->vz * 3;
                        pVertex->vy = pVertex->vy + headUp * 16;
                        if (headUp < 0) {
                            pVertex->vz = pVertex->vz - 240;
                        }
                    }

                    // Type bit1 (0x02): stitched — X = Y<<3 (byte offset), Y = 0.
                    if ((pVertex->pad & M3DINIT_VERTEX_STITCHED) != 0) {
                        pVertex->vx = pVertex->vy << 3;
                        pVertex->vy = 0;
                    }

                    // Type bit4 (0x10): sprite — flag the mesh.
                    if ((pVertex->pad & M3DINIT_VERTEX_SPRITE) != 0) {
                        pModel->Flags |= SModel_HasSprites;
                    }

                    // Type bit0 (0x01): stitch source — count for fast-path threshold.
                    if ((pVertex->pad & M3DINIT_VERTEX_STITCH_SOURCE) != 0) {
                        NumStitchVertices = NumStitchVertices + 1;
                    }

                    j = j + 1;
                    pVertex++;
                } while (j < NumVertices);
            }

            if (100 < NumVertices + NumStitchVertices) {
                Fastable = 0;
            }

            // NORMAL STITCH PROPAGATION when normals cover vertices and faces.
            if (NumNormals == NumFaces + NumVertices) {
                // Rewind to the vertex start, then finish at the face-data boundary.
                pNormal = pVertex;
                pVertex = pVertex - NumVertices;
                j = 0;
                if (NumVertices != 0) {
                    Uint16 *vT = M3dInit_GetVertexType(pVertex);
                    Sint16 *nY = &pNormal->vy;
                    Uint16 *nT = M3dInit_GetVertexType(pNormal);
                    do {
                        if ((*vT & M3DINIT_VERTEX_STITCH_SOURCE) != 0) {
                            *nT = *nT | M3DINIT_VERTEX_STITCH_SOURCE;
                        }
                        if ((*vT & M3DINIT_VERTEX_STITCHED) != 0) {
                            *nT = *nT | M3DINIT_VERTEX_STITCHED;
                            pNormal->vx = pVertex->vx;
                            *nY = 0;               // zero normal Y
                        }
                        j = j + 1;
                        nT = nT + 4;
                        nY = nY + 4;
                        pNormal++;
                        vT = vT + 4;
                        pVertex++;
                    } while (j < NumVertices);
                }
            }

            // Resolve normal indices and repack inline texture coordinates
            // before the renderer and collision cache start reading faces.
            pFace = M3dFace_First(pVertex, NumNormals);
            j = 0;
            if (NumFaces != 0) {
                do {
                    Uint32 faceWord = pFace[M3dFace_HeaderWord];

                    // Loaded faces address normals by byte offset.
                    M3dFaceHeader &header = M3dFace_Header(pFace);
                    header.normal *= sizeof(SVECTOR);

                    // Toggle STP on faces without semitransparency.
                    if ((faceWord & M3dFace_SemiTransparent) == 0) {
                        pFace[M3dFace_HeaderWord] = faceWord ^ M3dFace_STP;
                        faceWord = pFace[M3dFace_HeaderWord];
                    }

                    if ((faceWord & M3dFace_Gouraud) == 0) {
                        header.color &= M3DINIT_RGB_MASK;
                        faceWord = pFace[M3dFace_HeaderWord];
                    }

                    // The file carries texture data when both bits are set.
                    if ((faceWord & M3dFace_PackedTexture) ==
                        M3dFace_PackedTexture) {
                        u0v0 = pFace[M3dFace_UV01Word];
                        u1v1 = pFace[M3dFace_UV01Word] >> 16;
                        u2v2 = pFace[M3dFace_UV23Word];
                        u3v3 = pFace[M3dFace_UV23Word] >> 16;
                        pTex = (Texture *)pFace[M3dFace_TextureWord];
                        clut = pTex->clut;
                        tpage = pTex->tpage;

                        if ((faceWord & M3dFace_AnimatedTexture) != 0) {
                            pFace[M3dFace_TextureWindowWord] = pTex->TexWin;
                        } else {
                            Uint32 baseUV = 0;
                            memcpy(&baseUV, pTex, sizeof(Uint16));
                            u0v0 = u0v0 + baseUV;
                            u1v1 = u1v1 + baseUV;
                            u2v2 = u2v2 + baseUV;
                            u3v3 = u3v3 + baseUV;
                        }
                        pFace[M3dFace_UV0ClutWord] =
                            u0v0 | (Uint32(clut) << 16);
                        faceWord = pFace[M3dFace_HeaderWord];
                        pFace[M3dFace_UV1TPageWord] =
                            u1v1 | (Uint32(tpage) << 16);
                        pFace[M3dFace_UV23Word] =
                            u2v2 | (Uint32(u3v3) << 16);
                    }

                    OrOfFlags |= faceWord;
                    AndOfFUFlags &= M3dFace_SurfaceFlags(pFace);

                    if ((faceWord & M3dFace_Triangle) != 0) {
                        M3dFace_CloseTriangle(pFace);
                        faceWord = pFace[M3dFace_HeaderWord];
                    }

                    pFace += M3dFace_Words(faceWord);
                    ++j;
                } while (j < NumFaces);
            }

            // Test the surface flags separately from the rendering flags.
            if ((AndOfFUFlags & M3dFace_NonSolid) != 0) {
                pModel->Flags |= SModel_AllFacesNonSolid;
            }
            if ((OrOfFlags & M3dFace_TransparencyMask) == 0) {
                pModel->Flags |= SModel_Hidden;
            }
            if ((OrOfFlags & M3dFace_EnvironmentMapped) != 0) {
                pModel->Flags |= SModel_EnvironmentMapped;
            }
            if ((OrOfFlags & M3dFace_HasUVs) != 0) {
                pModel->Flags |= SModel_HasUVs;
            }
            i = i + 1;
            pModel = M3dInit_GetNextModel(pFace);
        } while (i < NumModels);
    }

    // STORE RESULTS and ITEM SETUP.
    PSXRegion[Region].Fastable = Fastable;
    PSXRegion[Region].NumParts = NumParts;

    i = 0;
    NumItems = PSXFile_ItemCount(PSXRegion[Region].pPSX);
    pItem = PSXFile_Items(PSXRegion[Region].pPSX);
    if (0 < NumItems) {
        do {
            if (i < NumItems - 1) {
                pItem->NextItem = pItem + 1;
            } else {
                pItem->NextItem = 0;
            }
            pItem->Region = Region;
            if ((PSXRegion[pItem->Region].ppModels[pItem->Model]->Flags &
                    SModel_AllFacesNonSolid) != 0) {
                pItem->Flags |= M3dItem_SkipLineCollision;
            }
            if ((PSXRegion[pItem->Region].ppModels[pItem->Model]->Flags &
                    SModel_Hidden) != 0) {
                pItem->Flags |= M3dItem_ForceCull;
            }
            i++;
            pItem++;
        } while (i < NumItems);
    }
}

/**
 * Marks each texture-wibble item whose U or V amplitudes are all small enough
 * to skip, by setting its ZeroUAmplitudes or ZeroVAmplitudes flag.
 *
 * Each item header is followed by four vertex records per face.  A vertex
 * whose amplitude (the upper nibble of its amplitude/phase byte) is six or
 * more clears the matching flag.  A zero ItemOffset ends the table.
 *
 * @param pTexWibItemInfo  First item record of a texture-wibble packet.
 */
void M3dInit_FlagZeroWibbles(STexWibItemInfo *pTexWibItemInfo) {
    for (;;) {
        if (pTexWibItemInfo->ItemOffset == 0) {
            return;
        }

        {
            STexWibVertInfo *pTexWibVertInfo =
                M3dInit_GetFirstWibVertex(pTexWibItemInfo);
            int NumFaces = pTexWibItemInfo->NumFaces;
            int i = 0;
            pTexWibItemInfo->ZeroUAmplitudes = 1;

            pTexWibItemInfo->ZeroVAmplitudes = 1;
            if (NumFaces != 0) {
                do {
                    if ((pTexWibVertInfo->uAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroUAmplitudes = 0;
                    if ((pTexWibVertInfo->vAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroVAmplitudes = 0;
                    pTexWibVertInfo++;
                    if ((pTexWibVertInfo->uAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroUAmplitudes = 0;
                    if ((pTexWibVertInfo->vAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroVAmplitudes = 0;
                    pTexWibVertInfo++;
                    if ((pTexWibVertInfo->uAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroUAmplitudes = 0;
                    if ((pTexWibVertInfo->vAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroVAmplitudes = 0;
                    pTexWibVertInfo++;
                    if ((pTexWibVertInfo->uAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroUAmplitudes = 0;
                    if ((pTexWibVertInfo->vAmpPhase >> 4) >= 6)
                        pTexWibItemInfo->ZeroVAmplitudes = 0;
                    pTexWibVertInfo++;
                    i++;
                } while (i < NumFaces);
            }
            pTexWibItemInfo = M3dInit_GetNextWibItem(pTexWibVertInfo);
        }
    }
}
