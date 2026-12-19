// Model renderer: render setup, item and articulated-model drawing, texture
// wibble and colour pulsing.
// Object: M3D.CPP, text 0x80094AB8-0x80097CD0

#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBGTE.H>
#include "SCRATCHPAD.h"
#include "SMODEL.h"
#include "M3DFACE.h"
#include <INLINE_C.H>
#include "gte_extensions.h"
#include <LIBGPU.H>
#include <MEMORY.H>
#include "PLACEMENT.h"
#include "globals.h"
#include "UTILS.h"
#include "MAIN.h"
#include "DB.h"
#include "ORDERINGTABLE.h"
#include "BADDY.h"
#include "DECOMP.h"
#include "M3D.h"

#include "SCAMERA.h"
#include "TRIG.h"

#include "VERTICES.h"
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "GLEVEL.h"
#include "M3DELIPS.h"
#include "PSXREGION.h"
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "TEXTURE.h"
#include "SANIMFRAME.h"
#include "CBRUCE.h"
#include "M3DSUPER.h"
#include "PDOUBLEBUFFER.h"
#include "CAMERASELECTION.h"
#include "M3DDEFAULTLIGHT.h"
#include "WIBBLETABLES.h"
#include "M3DINITSTATE.h"

// Animation-frame lookup table defined in BIT.cpp.
#include "QUICKANIMLOOKUP.h"
#include "M3DASM.h"
#include "M3DMATHS.h"
#include "SPOOL.h"

/** Pulsing-colour keyframe entry. */
struct SRGBI {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 Interval;
};

/** Four texture-wibble vertices attached to one face. */
struct STexWibFaceInfo {
    STexWibVertInfo p0;
    STexWibVertInfo p1;
    STexWibVertInfo p2;
    STexWibVertInfo p3;
};

/** Only the larger gameplay records carry lighting and blend data. */
static inline const CItem *M3d_GetGameItem(const Item *pItem) {
    return reinterpret_cast<const CItem *>(pItem);
}

// Externals

SLight M3d_DefaultLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {0, 0, ONE},
    },
    0,
    {
        {ONE, 0x0900, 0x0800},
        {0x0800, 0x0d00, 0x0800},
        {512, ONE, 0x0800},
    },
    0,
    {512, 512, 512},
};

/** M3dInit_InitAtStart sets the two buffer pointers into this workspace. */
SVertex Vertices[M3dWorkspaceEntries] = {};

/** Texture-wibble offsets: 64 phase entries per amplitude row. */
Sint16 WibbleTables[WibbleTableSize] = {};

/** Frustum planes rebuilt for the active viewport before rendering. */
SVECTOR FrustumNormals[10] = {};

/** GTE light matrix: frustum normals 0-2 rotated by the camera transform. */
MATRIX FrustumMatrix1 = {};

/** GTE colour matrix: frustum normals 3-5 rotated by the camera transform. */
MATRIX FrustumMatrix2 = {};

/** Wireframe passes selected by the model renderer. */
enum M3dWireframeMode {
    M3dWireframeOff = 0,
    M3dWireframeEdges = 1,
    M3dWireframeFilled = 2,
    M3dWireframeOverlay = 3
};

/** Renderer state and work-buffer pointers. */
int M3d_WireframeMode = M3dWireframeOff;
int M3d_WireframeLast = M3dWireframeOff;
enum EWaterClip { WATER_CLIP_ABOVE = 0, WATER_CLIP_BELOW = 65535 };
EWaterClip WaterClipValue = WATER_CLIP_BELOW;
SVECTOR FarColor = {};
Sint16 M3d_OTPushback = 0;
Sint16 M3d_OTPushback2 = 0;
int M3d_Widescreen = 0;
unsigned int FrameNo = 0;
unsigned int XblanksThen = 0;
Sint16 M3d_DefaultLODDistance = 6000;
int ForceWireFrameColor = 0;
int GModelVideoDisplayed = 0;
SProjectedVertex *ProjectedVertices = 0;
SRotatedVertex *RotatedVertices = 0;
int DpqMax = 0;
int DpqMin = 0;
int DpqShift = 0;
int DpqInterpTime = 0;
int DpqInterpDeltaMin = 0;
int DpqInterpDeltaMax = 0;
unsigned int M3d_FadeColour = 0;
unsigned int *pColourTable = 0;
SViewport *pCurrentViewport = 0;
SCamera *pCurrentCamera = 0;
SVECTOR WaterNormal = {};
unsigned int Xres = 0;
unsigned int Yres = 0;
int PixelAspectX = 0;
int PixelAspectY = 0;
SProjectedVertex *FreeStitchVertex = 0;
unsigned int *CurrentOrderingTable = 0;
unsigned int RefMapClut = 0;
unsigned int RefMapTpage = 0;
unsigned int RefMapU0V0 = 0;
unsigned int XblanksNow = 0;
int SubObjectMasked = 0;
int TestTheWater = 0;
int Fast = 0;
int Dewibble = 0;
int BasePhase = 0;

// Prototypes
void M3d_Line(int x0, int y0, int x1, int y1, int Color, int z);
int Wireframe_ProcessPolys(unsigned int *pFaceX, int Num, int color);
void RenderSuperItem(Item * pItem);
void RenderModel(SModel *pModel);
void RenderModelFast(SModel *pModel, VECTOR *pPosnRelCam);
void RenderBackgroundModel(SModel *pModel);
void RenderModelInSuper(SModel *pModel);
void RenderModelInSuperFast(SModel *pModel);
void RenderModelNonRotated(SModel *pModel, VECTOR *pPosnRelCam);
void RenderBackgroundModelNonRotated(SModel *pModel);
int uWibble(STexWibVertInfo * pTexWibVertInfo);
int vWibble(STexWibVertInfo * pTexWibVertInfo);
void M3d_PreprocessWibblyTextures(int Region);
void M3d_PreprocessPulsingColours(int Region);

// Functions

/** Construct an SDK primitive and advance the graphics command buffer. */
template<class Primitive>
static inline Primitive *BeginPrimitive()
{
    Primitive *packet = new (pPoly) Primitive;
    pPoly += sizeof(Primitive) / sizeof(*pPoly);
    return packet;
}

/** Insert a line or a filled polygon at its ordering table index. */
template<class Primitive>
static inline void SubmitWireframePrimitive(Primitive *packet, unsigned int index) {
    addPrim(pDoubleBuffer->OrderingTable + index, packet);
}

/** Move the packet cursor past the completed draw-area command. */
static inline void AdvancePastDrawArea(DR_AREA *area) {
    pPoly = reinterpret_cast<Uint32 *>(area + 1);
}

/** The wireframe clipper and widescreen borders use the full drawing area. */
enum {
    M3dLastColumn = DbScreenWidth - 1,
    M3dLastRow = DbScreenHeight - 1
};

/**
 * Draw a flat-coloured screen-space line.  The line is clipped to the screen
 * [0,512) x [0,240), then added to the ordering table as a LINE_F2 primitive.
 *
 * Address:   0x80094AB8
 * M3d_Line(int, int, int, int, int, int)
 *
 * @param x0  Start X coordinate.
 * @param y0  Start Y coordinate.
 * @param x1  End X coordinate.
 * @param y1  End Y coordinate.
 * @param Color  GPU command colour for the line.
 * @param z  Ordering-table depth.
 */
void M3d_Line(int x0, int y0, int x1, int y1, int Color, int z) {
    int t;

    if (x0 == x1 && y0 == y1) return;

    if (x1 < x0) {
        t = x0;
        x0 = x1;
        x1 = t;
        t = y0;
        y0 = y1;
        y1 = t;
    }

    if (x1 < 0 || x0 >= DbScreenWidth) return;

    if (x0 < 0) {
        y0 = ((-x0) * (y1 - y0)) / (x1 - x0) + y0;
        x0 = 0;
    }

    if (x1 >= DbScreenWidth) {
        y1 = ((M3dLastColumn - x0) * (y1 - y0)) / (x1 - x0) + y0;
        x1 = M3dLastColumn;
    }

    if (y1 < y0) {
        t = x0;
        x0 = x1;
        x1 = t;
        t = y0;
        y0 = y1;
        y1 = t;
    }

    if (y1 < 0 || y0 >= DbScreenHeight) return;

    if (y0 < 0) {
        x0 = ((-y0) * (x1 - x0)) / (y1 - y0) + x0;
        y0 = 0;
    }

    if (y1 >= DbScreenHeight) {
        x1 = ((M3dLastRow - y0) * (x1 - x0)) / (y1 - y0) + x0;
        y1 = M3dLastRow;
    }

    LINE_F2 *aline = BeginPrimitive<LINE_F2>();
    aline->tag = (sizeof(LINE_F2) / sizeof(Uint32) - 1) << 24;
    // setLineF2 uses opcode 0x40 in the high byte of P_CODE.
    const Uint32 flatLineCommand = 0x40u << 24;
    const Uint32 command = flatLineCommand + Color;
    memcpy(&aline->r0, &command, sizeof(P_CODE));

    setXY2(aline, x0, y0, x1, y1);
    SubmitWireframePrimitive(aline, Db_DepthIndex(z));
}

/** Renderer scratchpad slots in the word units used by getScratchAddr. */
enum M3dScratchSlot {
    M3dScratchDpqMin = 161,
    M3dScratchDpqShift = 165,
    M3dScratchPushback = 173,
    M3dScratchPushback2 = 177,
    M3dScratchMirror = 181,
    M3dScratchFadeColour = 213,
    M3dScratchRefMapClut = 217,
    M3dScratchRefMapTpage = 221,
    M3dScratchItemColour = 249,
    M3dScratchFaceFlags = 253,
    M3dScratchStitchVertex = (ScratchpadBytes - sizeof(SProjectedVertex)) / sizeof(Uint32)
};

/** Access one SDK scratchpad slot at the width used by the polygon renderer. */
template<class T>
static inline T &M3dScratch(M3dScratchSlot slot) {
    return *reinterpret_cast<T *>(getScratchAddr(slot));
}

/** One unit of item pushback corresponds to 32 depth units. */
enum { M3dPushbackScale = 32 };

/** Keep the low product word for the signed winding comparison. */
static inline Sint32 WireframeProduct(Uint32 dx, Uint32 dy) {
    return dx * dy;
}

/** Choose the edge colour for faces drawn in purple highlight mode. */
static inline int WireframeEdgeColor(const M3dFaceHeader &header, int color2) {
    if (color2 == M3dWirePurple) {
        if (header.flags & M3dFace_Pushback) color2 = M3dWireGreen;
        if (header.flags & M3dFace_Pushback2) color2 = M3dWireRed;
    }
    return color2;
}

/**
 * Wireframe fills sample the first depth bias for each pushback flag.
 * When both are set, the two contributions add before the byte stores.
 */
static inline void AddWireframePush(Uint16 flag, int &FaceR, int &FaceG) {
    if (!flag) return;

    int push = M3dScratch<Sint16>(M3dScratchPushback) / M3dPushbackScale;
    if (push < -255) push = -255;
    if (push > 255) push = 255;
    if (push < 0) FaceG -= push;
    else FaceR += push;
}

/**
 * Draw model faces as clipped screen-space wireframe primitives.
 *
 * Address:   0x80094C94
 * Wireframe_ProcessPolys(unsigned int *, int, int)
 *
 * @param pFaceX  First packed face record.
 * @param Num Number of packed faces to process.
 * @param color Base RGB value used for each wireframe edge.
 * @return No result is defined. The six direct callers ignore it.
 */
int Wireframe_ProcessPolys(unsigned int *pFaceX, int Num, int color) {
    if (ForceWireFrameColor) {
        color = ForceWireFrameColor;
    }

    const SProjectedVertex *pVertices = ProjectedVertices;
    int FaceR;
    int FaceG;
    int FaceB;

    for (int i = 0; i < Num; i++, pFaceX += M3dFace_Words(*pFaceX)) {
        const M3dFaceHeader &header = M3dFace_Header(pFaceX);
        const Uint8 *pVertexIndex = header.vertexIndices;

        // Wireframe edges and fills use the first corner's signed depth.
        int x0 = pVertices[pVertexIndex[0]].X;
        int y0 = pVertices[pVertexIndex[0]].Y;
        int z0 = pVertices[pVertexIndex[0]].z;
        int x1 = pVertices[pVertexIndex[1]].X;
        int y1 = pVertices[pVertexIndex[1]].Y;
        int z1 = pVertices[pVertexIndex[0]].z;
        int x2 = pVertices[pVertexIndex[2]].X;
        int y2 = pVertices[pVertexIndex[2]].Y;
        int z2 = pVertices[pVertexIndex[0]].z;

        if (WireframeProduct(x1 - x0, y2 - y0) <
            WireframeProduct(x2 - x0, y1 - y0)) {
            continue;
        }

        int zmax = z0;
        if (z1 > zmax) zmax = z1;
        if (z2 > zmax) zmax = z2;

        if (!(header.flags & M3dFace_Triangle) &&
            (*pFaceX & M3dFace_TransparencyMask)) {
            int x3 = pVertices[pVertexIndex[3]].X;
            int y3 = pVertices[pVertexIndex[3]].Y;
            int z3 = pVertices[pVertexIndex[0]].z;
            if (z3 > zmax) zmax = z3;

            int color2 = WireframeEdgeColor(header, color);

            M3d_Line(x0, y0, x1, y1, color2, zmax);
            M3d_Line(x1, y1, x3, y3, color2, zmax);
            M3d_Line(x2, y2, x3, y3, color2, zmax);
            M3d_Line(x2, y2, x0, y0, color2, zmax);

            if (M3d_WireframeMode == M3dWireframeFilled &&
                !(header.surfaceFlags & M3dFace_NonSolid)) {
                FaceR = 0;
                FaceG = 0;
                FaceB = 0;

                AddWireframePush(header.flags & M3dFace_Pushback, FaceR, FaceG);
                AddWireframePush(header.flags & M3dFace_Pushback2, FaceR, FaceG);

                POLY_F4 *p_poly = BeginPrimitive<POLY_F4>();
                setPolyF4(p_poly);
                setXY4(p_poly, x0, y0, x1, y1, x2, y2, x3, y3);
                setRGB0(p_poly, FaceR, FaceG, FaceB);
                SubmitWireframePrimitive(p_poly, Db_DepthIndex(zmax));
            }
        } else if (*pFaceX & M3dFace_TransparencyMask) {
            int color2 = WireframeEdgeColor(header, color);

            M3d_Line(x0, y0, x1, y1, color2, zmax);
            M3d_Line(x1, y1, x2, y2, color2, zmax);
            M3d_Line(x2, y2, x0, y0, color2, zmax);

            if (M3d_WireframeMode == M3dWireframeFilled &&
                !(header.surfaceFlags & M3dFace_NonSolid)) {
                FaceR = 0;
                FaceG = 0;
                FaceB = 0;

                AddWireframePush(header.flags & M3dFace_Pushback, FaceR, FaceG);
                AddWireframePush(header.flags & M3dFace_Pushback2, FaceR, FaceG);

                POLY_F3 *p_poly = BeginPrimitive<POLY_F3>();
                setPolyF3(p_poly);
                setXY3(p_poly, x0, y0, x1, y1, x2, y2);
                setRGB0(p_poly, FaceR, FaceG, FaceB);
                SubmitWireframePrimitive(p_poly, Db_DepthIndex(zmax));
            }
        }
    }
}

/**
 * Draw the selected wireframe pass and keep normal polygons in overlay mode.
 * Recheck the mode after drawing the edges.
 */
static inline void DrawModelFaces(Uint32 *faces, SVECTOR *normals,
                                  int faceCount, int edgeColor) {
    if (M3d_WireframeMode != M3dWireframeOff) {
        Wireframe_ProcessPolys(faces, faceCount, edgeColor);
        if (M3d_WireframeMode != M3dWireframeOff &&
            M3d_WireframeMode != M3dWireframeOverlay) return;
    }

    M3dAsm_ProcessPolys(faces, normals, faceCount);
}

/**
 * Prepare per-frame rendering state for a camera and viewport: the frame
 * counter, the draw area, the viewport zoom and frustum planes and matrices,
 * the GTE projection, the camera's view matrix, the reflection-map texture,
 * colour pulsing and texture wibble for the active regions, and the water
 * plane.
 *
 * Address:   0x80095220
 * M3d_RenderSetup(SCamera *, SViewport *, unsigned int *)
 *
 * @param pCamera  Camera to render from.
 * @param pVP  Viewport to render into.
 * @param ot Ordering table receiving this frame's primitives.
 */
void M3d_RenderSetup(SCamera * pCamera, SViewport * pVP, unsigned int * ot) {
    XblanksThen = XblanksNow;
    XblanksNow = Xblanks;
    if (XblanksThen != XblanksNow) {
        FrameNo++;
    }

    pCurrentCamera = pCamera;
    pCurrentViewport = pVP;
    pCurrentViewport->Yon = DpqMax;
    CurrentOrderingTable = ot;

    RECT Window;
    setRECT(&Window, 0, pDoubleBuffer->Draw.clip.y, Xres, Yres);
    DR_AREA *pClipArea = reinterpret_cast<DR_AREA *>(pPoly);
    SetDrawArea(pClipArea, &Window);
    AdvancePastDrawArea(pClipArea);
    addPrim(CurrentOrderingTable, pClipArea);

    Uint32 opp;
    Uint32 adj;
    Uint32 hyp;

    pVP->Zoom = (((pVP->xR - pVP->xL) >> 1) << 12) /
                pVP->TanHalf * 4096 / PixelAspectY;
    pVP->xC = (pVP->xL + pVP->xR) >> 1;
    pVP->yC = (pVP->yT + pVP->yB) >> 1;

    FrustumNormals[0].vx = 0;
    FrustumNormals[0].vy = 0;
    FrustumNormals[0].vz = -ONE;
    FrustumNormals[0].pad = pVP->Yon;
    FrustumNormals[1].vx = 0;
    FrustumNormals[1].vy = 0;
    FrustumNormals[1].vz = ONE;
    FrustumNormals[1].pad = -pVP->Hither;

    opp = (pVP->xR - pVP->xL) << 11;
    adj = pVP->Zoom * PixelAspectX;
    hyp = M3dMaths_SquareRoot0((opp >> 12) * (opp >> 12) +
                                    (adj >> 12) * (adj >> 12));
    FrustumNormals[2].vx = 0;
    FrustumNormals[2].vy = adj / hyp;
    FrustumNormals[2].vz = opp / hyp;
    FrustumNormals[2].pad = 0;
    FrustumNormals[3].vx = 0;
    FrustumNormals[3].vy = -FrustumNormals[2].vy;
    FrustumNormals[3].vz = FrustumNormals[2].vz;
    FrustumNormals[3].pad = 0;

    opp = (pVP->xR - pVP->xL) << 11;
    adj = pVP->Zoom * PixelAspectY;
    hyp = M3dMaths_SquareRoot0((opp >> 12) * (opp >> 12) +
                                    (adj >> 12) * (adj >> 12));
    FrustumNormals[4].vx = adj / hyp;
    FrustumNormals[4].vy = 0;
    FrustumNormals[4].vz = opp / hyp;
    FrustumNormals[4].pad = 0;
    FrustumNormals[5].vx = -FrustumNormals[4].vx;
    FrustumNormals[5].vy = 0;
    FrustumNormals[5].vz = FrustumNormals[4].vz;
    FrustumNormals[5].pad = 0;

    opp = (pVP->yB - pVP->yT) >> 1;
    adj = pVP->Zoom;
    hyp = M3dMaths_SquareRoot0(opp * opp + adj * adj);
    FrustumNormals[6].vx = 0;
    FrustumNormals[6].vy = (adj << 12) / hyp;
    FrustumNormals[6].vz = (opp << 12) / hyp;
    FrustumNormals[6].pad = 0;
    FrustumNormals[7].vx = 0;
    FrustumNormals[7].vy = -FrustumNormals[6].vy;
    FrustumNormals[7].vz = FrustumNormals[6].vz;
    FrustumNormals[7].pad = 0;

    opp = (pVP->xR - pVP->xL) >> 1;
    adj = pVP->Zoom;
    hyp = M3dMaths_SquareRoot0(opp * opp + adj * adj);
    FrustumNormals[8].vx = (adj << 12) / hyp;
    FrustumNormals[8].vy = 0;
    FrustumNormals[8].vz = (opp << 12) / hyp;
    FrustumNormals[8].pad = 0;
    FrustumNormals[9].vx = -FrustumNormals[8].vx;
    FrustumNormals[9].vy = 0;
    FrustumNormals[9].vz = FrustumNormals[8].vz;
    FrustumNormals[9].pad = 0;

    gte_SetRotMatrix(&pCamera->Transform);
    for (int i = 0; i < 3; i++) {
        gte_ldv0(&FrustumNormals[i]);
        gte_rtv0();
        gte_stsv(&FrustumMatrix1.m[i]);

        gte_ldv0(&FrustumNormals[i + 3]);
        gte_rtv0();
        gte_stsv(&FrustumMatrix2.m[i]);
    }

    SetGeomScreen(pVP->Zoom);
    SetGeomOffset(pVP->xC, pVP->yC);
    M3dMaths_TransposeMat((Uint16 *)&pCamera->Transform, (Uint16 *)&pCamera->Inverse);
    for (int i = 0; i < 3; i++) {
        pCamera->View.m[0][i] = pCamera->Inverse.m[0][i] * PixelAspectY >> 12;
        pCamera->View.m[1][i] = pCamera->Inverse.m[1][i] * PixelAspectX >> 12;
        pCamera->View.m[2][i] = pCamera->Inverse.m[2][i];
    }

    Texture *pTex = Spool_FindTextureEntry(ReflectionMapTextureChecksum);
    RefMapClut = pTex->clut << 16;
    RefMapTpage = pTex->tpage << 16;
    RefMapU0V0 = pTex->u0 | (pTex->v0 << 8);
    M3d_PreprocessPulsingColours(EnvRegions[0]);
    M3d_PreprocessPulsingColours(EnvRegions[1]);
    M3d_PreprocessPulsingColours(CurrentObjFileRegion);
    M3d_PreprocessPulsingColours(CurrentItemsFileRegion);
    M3d_PreprocessWibblyTextures(CurrentObjFileRegion);
    M3d_PreprocessWibblyTextures(CurrentItemsFileRegion);
    WaterNormal.vx = -pCurrentCamera->Transform.m[1][0];
    WaterNormal.vy = -pCurrentCamera->Transform.m[1][1];
    WaterNormal.vz = -pCurrentCamera->Transform.m[1][2];
    WaterNormal.pad = (CurrentWaterLevel >> 12) - pCurrentCamera->Position.vy;
}

/**
 * Restore the viewport draw area, less the letterbox bars, and draw the
 * widescreen letterbox bars when widescreen is on.
 *
 * Address:   0x800957FC
 * M3d_RenderCleanup(void)
 */
void M3d_RenderCleanup(void) {
    RECT Window;
    setRECT(&Window, pCurrentViewport->xL,
            pCurrentViewport->yT + pDoubleBuffer->Draw.clip.y + M3d_Widescreen,
            pCurrentViewport->xR - pCurrentViewport->xL,
            pCurrentViewport->yB - pCurrentViewport->yT - 2u * M3d_Widescreen);
    DR_AREA *pClipArea = reinterpret_cast<DR_AREA *>(pPoly);
    SetDrawArea(pClipArea, &Window);

    addPrim(&CurrentOrderingTable[DbViewportEntries - 1], pClipArea);
    AdvancePastDrawArea(pClipArea);
    if (M3d_Widescreen != 0) {
        for (int i = 0; i < 2; i++) {
            Uint32 *packet = pPoly;
            POLY_F4 *p_polyF4 = new (packet) POLY_F4;
            pPoly = packet + sizeof(POLY_F4) / sizeof(*packet);

            // Clear RGB to black before setPolyF4 writes the command byte.
            packet[sizeof(p_polyF4->tag) / sizeof(*packet)] = 0;
            setPolyF4(p_polyF4);

            if (i != 0) {
                setXY4(p_polyF4, 0, 0, DbScreenWidth, 0,
                       0, M3d_Widescreen, DbScreenWidth, M3d_Widescreen);
            } else {
                setXY4(p_polyF4, 0, DbScreenHeight, DbScreenWidth, DbScreenHeight,
                       0, DbScreenHeight - M3d_Widescreen,
                       DbScreenWidth, DbScreenHeight - M3d_Widescreen);
            }

            addPrim(&CurrentOrderingTable[DbViewportEntries - 1], p_polyF4);
        }
    }
}

/** Apply the two signed depth overrides used by static model draws. */
static inline void M3d_ApplyPushback(const Item *pItem) {
    if (pItem->Frame != 0) {
        const Sint8 push = pItem->Frame;
        M3dScratch<Sint16>(M3dScratchPushback) = push * M3dPushbackScale;
    }
    if (pItem->Anim != 0) {
        const Sint8 push = pItem->Anim;
        M3dScratch<Sint16>(M3dScratchPushback2) = push * M3dPushbackScale;
    }
}

/** Restore both ordering-table depth biases from the current defaults. */
static inline void M3d_ResetPushback() {
    M3dScratch<Sint16>(M3dScratchPushback) = M3d_OTPushback;
    M3dScratch<Sint16>(M3dScratchPushback2) = M3d_OTPushback2;
}

/**
 * M3dAsm_ProcessPolys keeps the face flags selected by the high halfword
 * and forces on those set in the low halfword. The two shading bits
 * select dynamic lighting, the item's RGB, or both.
 */
enum {
    PreserveFaceFlags = 0xffff0000u,
    ForceLighting = 0x04,
    ForceItemColour = 0x08,
    PreserveLighting = ForceLighting << 16,
    PreserveItemColour = ForceItemColour << 16,
    PreserveTexture = M3dFace_Textured << 16,
    PreserveAnimation = M3dFace_AnimatedTexture << 16
};

/** Store the three colour channels at bits 2, 13 and 24 for the GTE. */
static inline Uint32 PackItemColour(Uint32 rgb)
{
    return ((rgb & 0xff) << 2) |
           ((rgb & 0xff00) << 5) |
           ((rgb & 0xff0000) << 8);
}

/** Scale the model's detail distance to the active viewport zoom. */
static inline int ModelLodDistance(const SModel *model) {
    return model->zMax * pCurrentViewport->Zoom / 191;
}

/**
 * For a negative starting limit the renderer measures distance in 1024ths
 * of DpqMax. It narrows the scaled limit before the multiplication.
 */
static inline int RelativeLodDistance(const SModel *model) {
    const Sint16 scaled = ModelLodDistance(model);
    return -((scaled * DpqMax) >> 10);
}

/**
 * Render an item list, drawing each visible item through the model path or,
 * for articulated items, through RenderSuperItem.
 *
 * Address:   0x800959A8
 * M3d_Render(void *)
 *
 * @param p  Head of the Item list to render.
 */
void M3d_Render(void *p) {
    Item *pItem = static_cast<Item *>(p);
    VECTOR Position;
    VECTOR PosnRelCam;
    MATRIX Transform;
    MATRIX WorldTransform;
    MATRIX TempMatrix;
    SModel *pModel;
    unsigned int GlobalFaceFlags;
    unsigned short yon;

    if (pItem == 0) {
        return;
    }

    gte_SetLightMatrix(&FrustumMatrix1);
    gte_SetColorMatrix(&FrustumMatrix2);
    gte_ldbkdir(
        FrustumNormals[0].pad >> 1,
        FrustumNormals[1].pad >> 1,
        0);

    if (p != BaddyList) {
        M3dAsm_BoundingSpherePreprocessing(
            pItem, Camera_CurrentMikeCamera != 0
                ? M3dItem_HiddenInView2 : M3dItem_HiddenInView1);
    } else {
        M3dAsm_BoundingSpherePreprocessing(pItem, M3dItem_HiddenInView1);
    }

    if (pItem == EnviroList) {
        const int *regions = EnvRegions;
        M3d_PreprocessWibblyTextures(regions[0]);
        M3d_PreprocessWibblyTextures(regions[1]);
    }

    M3dScratch<Uint16>(M3dScratchMirror) = 0;
    M3dScratch<Sint16>(M3dScratchDpqMin) = DpqMin;
    M3dScratch<Sint16>(M3dScratchDpqShift) = DpqShift;
    M3d_ResetPushback();
    M3dScratch<Uint32>(M3dScratchRefMapClut) = RefMapClut;
    M3dScratch<Uint32>(M3dScratchRefMapTpage) = RefMapTpage;
    M3dScratch<Uint32>(M3dScratchFadeColour) = M3d_FadeColour;

    M3d_WireframeLast = M3d_WireframeMode;
    while (pItem != 0) {
        M3d_WireframeMode = M3d_WireframeLast;

        if ((pItem->Flags & M3dItem_Culled) == 0 &&
            PSXRegion[pItem->Region].Usable != 0) {
            GlobalFaceFlags = PreserveFaceFlags;
            if ((pItem->Flags & M3dItem_DynamicLighting) != 0) {
                GlobalFaceFlags =
                    (PreserveFaceFlags & ~PreserveItemColour) | ForceLighting;
                if ((pItem->Flags & M3dItem_UseRGB) != 0) {
                    GlobalFaceFlags =
                        PreserveFaceFlags | ForceLighting | ForceItemColour;
                }
            } else if ((pItem->Flags & M3dItem_UseRGB) != 0) {
                GlobalFaceFlags =
                    (PreserveFaceFlags & ~PreserveLighting) | ForceItemColour;
                M3dScratch<Uint32>(M3dScratchItemColour) = PackItemColour(pItem->RGB);
            }

            if ((pItem->Flags & M3dItem_ReflectionMapping) != 0) {
                GlobalFaceFlags |= M3dFace_InlineTexture;
                GlobalFaceFlags &= ~PreserveTexture;
                GlobalFaceFlags &= ~PreserveAnimation;
            } else {
                GlobalFaceFlags &= ~M3dFace_InlineTexture;
                GlobalFaceFlags |= PreserveTexture;
                GlobalFaceFlags |= PreserveAnimation;
            }

            if ((pItem->Flags & M3dItem_UseTransparency) != 0) {
                unsigned int globalFaceBits =
                    GlobalFaceFlags & ~M3dFace_BlendModeMask;
                unsigned int itemFaceFlags =
                    (M3d_GetGameItem(pItem)->mTRN & M3dFace_BlendModeMask) |
                    M3dFace_SemiTransparent;
                GlobalFaceFlags = globalFaceBits | itemFaceFlags;
            }

            M3dScratch<Uint32>(M3dScratchFaceFlags) = GlobalFaceFlags;
            TestTheWater = (pItem->Flags & M3dItem_TestWater) != 0;

            if ((pItem->Flags & M3dItem_Super) != 0) {
                WaterNormal.pad =
                    (short)(CurrentWaterLevel >> 12) -
                    pCurrentCamera->Position.vy;
                RenderSuperItem(pItem);

                if (TestTheWater != 0) {
                    int tmp = pItem->Flags;
                    int r;
                    int g;
                    int b;

                    pItem->Flags =
                        (tmp | M3dItem_UseRGB) & ~M3dItem_DynamicLighting;
                    if (GLevel == 0) {
                        b = 10;
                        g = 13;
                        r = 8;
                    } else {
                        b = 34;
                        g = 32;
                        r = 32;
                    }

                    GlobalFaceFlags &= ~PreserveLighting;
                    GlobalFaceFlags |= ForceItemColour;
                    pItem->RGB = (b << 16) | (g << 8) | r;
                    WaterClipValue = WATER_CLIP_ABOVE;
                    M3dScratch<Uint32>(M3dScratchItemColour) =
                        PackItemColour(pItem->RGB);
                    M3dScratch<Uint32>(M3dScratchFaceFlags) = GlobalFaceFlags;
                    RenderSuperItem(pItem);
                    WaterClipValue = WATER_CLIP_BELOW;
                    pItem->Flags = tmp;
                }
            } else {
                pModel =
                    PSXRegion[pItem->Region].ppModels[pItem->Model];
                if ((pModel->Flags & SModel_Hidden) == 0) {
                    if ((pModel->Flags & SModel_Video) != 0) {
                        GModelVideoDisplayed = 1;
                    }
                    if ((pModel->Flags & SModel_Wireframe) != 0) {
                        M3d_WireframeMode = M3dWireframeEdges;
                    }

                    gte_SetRotMatrix(&pCurrentCamera->View);
                    gte_ZeroTransVector();

                    PosnRelCam.vx =
                        (pItem->Position.vx >> 12) -
                        pCurrentCamera->Position.vx;
                    PosnRelCam.vy =
                        (pItem->Position.vy >> 12) -
                        pCurrentCamera->Position.vy;
                    PosnRelCam.vz =
                        (pItem->Position.vz >> 12) -
                        pCurrentCamera->Position.vz;
                    gte_ldlv0(&PosnRelCam);
                    gte_rtv0();
                    gte_stlvnl(&Position);

                    if (pModel->zMax < 0) {
                        // Follow the chain using relative limits, even if a later
                        // model switches to an absolute limit.
                        while (RelativeLodDistance(pModel) < Position.vz &&
                               pModel->NextLOD != SModel_NoNextLOD) {
                            pModel =
                                PSXRegion[pItem->Region]
                                    .ppModels[pModel->NextLOD];
                        }

                        if (pModel->zMax < 0) {
                            if (RelativeLodDistance(pModel) < Position.vz &&
                                pModel->NextLOD == SModel_NoNextLOD) {
                                goto next_item;
                            }
                        } else if (ModelLodDistance(pModel) < Position.vz &&
                                   pModel->NextLOD == SModel_NoNextLOD) {
                            goto next_item;
                        }
                    } else {
                        while (ModelLodDistance(pModel) < Position.vz &&
                               pModel->NextLOD != SModel_NoNextLOD) {
                            pModel =
                                PSXRegion[pItem->Region]
                                    .ppModels[pModel->NextLOD];
                        }
                        if (ModelLodDistance(pModel) < Position.vz &&
                            pModel->NextLOD == SModel_NoNextLOD) {
                            goto next_item;
                        }
                    }

                    if (pModel->NumVertices <= 100 &&
                        (pModel->Flags & SModel_HasSprites) == 0 &&
                        (pItem->Flags & (M3dItem_DynamicLighting |
                                         M3dItem_UseRGB)) == 0 &&
                        Position.vz - (pModel->Radius >> 12) >
                            pCurrentViewport->Yon / 10 &&
                        (pItem->Angles.vx |
                         pItem->Angles.vy |
                         pItem->Angles.vz) == 0) {
                        Fast = 1;
                    } else {
                        Fast = 0;
                    }

                    if (pItem->Angles.vx != 0 ||
                        pItem->Angles.vy != 0 ||
                        pItem->Angles.vz != 0) {
                        M3dMaths_RotMatrixYXZ(
                            (SVECTOR *)&pItem->Angles, &WorldTransform);
                        if ((pItem->Flags & M3dItem_Scaled) != 0) {
                            M3dMaths_ScaleMatrix(pItem, &WorldTransform);
                        }
                        M3dMaths_MulRotMatrix(&WorldTransform, &Transform);
                        gte_SetRotMatrix(&Transform);
                    } else {
                        M3dMaths_SetIdentityRotation(&WorldTransform);
                        if ((pItem->Flags & M3dItem_Scaled) != 0) {
                            M3dMaths_ScaleMatrix(pItem, &WorldTransform);
                            M3dMaths_MulRotMatrix(
                                &WorldTransform, &Transform);
                            gte_SetRotMatrix(&Transform);
                        }
                    }

                    pColourTable =
                        PSXRegion[pItem->Region].pColourTable;

                    if ((pModel->Flags & 1) != 0 ||
                        (pItem->Flags & M3dItem_ReflectionMapping) != 0) {
                        M3dAsm_GetReflectionMapping(
                            &WorldTransform,
                            (long *)&Position,
                            (Uint32 *)pModel);
                    } else if ((pModel->Flags & 4) != 0 ||
                               (pItem->Flags & M3dItem_DynamicLighting) != 0) {
                        if (pItem->Angles.vx != 0 ||
                            pItem->Angles.vy != 0 ||
                            pItem->Angles.vz != 0) {
                            gte_SetRotMatrix(
                                &M3d_GetGameItem(pItem)->mpLight->LightMatrix[0][0]);
                            gte_ldclmv(&WorldTransform.m[0][0]);
                            gte_rtir();
                            gte_stclmv(&TempMatrix.m[0][0]);
                            gte_ldclmv(&WorldTransform.m[0][1]);
                            gte_rtir();
                            gte_stclmv(&TempMatrix.m[0][1]);
                            gte_ldclmv(&WorldTransform.m[0][2]);
                            gte_rtir();
                            gte_stclmv(&TempMatrix.m[0][2]);
                            gte_SetLightMatrix(&TempMatrix);
                        } else {
                            gte_SetLightMatrix(
                                &M3d_GetGameItem(pItem)->mpLight->LightMatrix[0][0]);
                        }
                        gte_SetColorMatrix(
                            &M3d_GetGameItem(pItem)->mpLight->ColorMatrix[0][0]);
                        M3dAsm_SetAmbient(M3d_GetGameItem(pItem)->mpLight->BackColor);
                        M3dAsm_GetDynamicLighting(
                            pModel->Vertices +
                                pModel->NumVertices,
                            pModel->NumNormals);
                    }

                    yon = pCurrentViewport->Yon;
                    if ((pItem->Flags & M3dItem_ExtendFarPlane) != 0) {
                        M3dScratch<Sint16>(M3dScratchDpqMin) = SHRT_MAX;
                        M3dScratch<Uint16>(M3dScratchMirror) = 0;
                        pCurrentViewport->Yon = SHRT_MAX;
                    }

                    if (Fast != 0) {
                        if (pItem->Frame != 0 ||
                            pItem->Anim != 0) {
                            M3d_ApplyPushback(pItem);
                            RenderModelFast(
                                pModel, &PosnRelCam);
                            M3d_ResetPushback();
                        } else {
                            RenderModelFast(
                                pModel, &PosnRelCam);
                        }
                    } else if (pItem->Angles.vx == 0 &&
                               pItem->Angles.vy == 0 &&
                               pItem->Angles.vz == 0 &&
                               (pItem->Flags & M3dItem_Scaled) == 0) {
                        if (pItem->Frame != 0 ||
                            pItem->Anim != 0) {
                            M3d_ApplyPushback(pItem);
                            RenderModelNonRotated(
                                pModel, &PosnRelCam);
                            M3d_ResetPushback();
                        } else {
                            RenderModelNonRotated(
                                pModel, &PosnRelCam);
                        }
                    } else {
                        gte_SetTransVector(&Position);
                        if (pItem->Frame != 0 ||
                            pItem->Anim != 0) {
                            M3d_ApplyPushback(pItem);
                            RenderModel(pModel);
                            M3d_ResetPushback();
                        } else {
                            RenderModel(pModel);
                        }
                    }

                    if ((pItem->Flags & M3dItem_ExtendFarPlane) != 0) {
                        M3dScratch<Uint16>(M3dScratchMirror) = 0;
                        M3dScratch<Sint16>(M3dScratchDpqMin) = DpqMin;
                        pCurrentViewport->Yon = yon;
                    }
                }
            }
        }

next_item:
        pItem = pItem->NextItem;
    }

    M3d_WireframeMode = M3d_WireframeLast;
}

/** Read the first two angles of the aligned item as a single word. */
static inline Uint32 PackedAnglesXY(const Item *item) {
    Uint32 xy;
    memcpy(&xy, &item->Angles, sizeof(xy));
    return xy;
}

/**
 * Render a list of background Items, using the non-rotated path for items
 * whose angles are zero.
 *
 * @param p  Head of the Item list to render.
 */
void M3d_RenderBackground(void *p) {
    // Position and PosnRelCam are not used by this function.
    VECTOR Position;
    VECTOR PosnRelCam;
    MATRIX Transform;
    MATRIX WorldTransform;
    Item *pItem = static_cast<Item *>(p);
    SModel *pModel;
    Uint32 GlobalFaceFlags;

    if (pItem != 0) {
        GlobalFaceFlags = PreserveFaceFlags;
        M3dScratch<Sint16>(M3dScratchDpqMin) = SHRT_MAX;
        M3dScratch<Uint16>(M3dScratchMirror) = 0;
        do {
            if (((pItem->Flags & (M3dItem_Culled | M3dItem_HiddenInView1)) == 0) &&
                (PSXRegion[pItem->Region].Usable != 0)) {
                M3dScratch<Uint32>(M3dScratchFaceFlags) = GlobalFaceFlags;

                gte_SetRotMatrix(&pCurrentCamera->View);
                if ((PackedAnglesXY(pItem) != 0) ||
                    (pItem->Angles.vz != 0)) {
                    M3dMaths_RotMatrixYXZ(
                        (SVECTOR *)&pItem->Angles, &WorldTransform);
                    M3dMaths_MulRotMatrix(&WorldTransform, &Transform);
                    gte_SetRotMatrix(&Transform);
                } else {
                    M3dMaths_SetIdentityRotation(&WorldTransform);
                }

                pColourTable = PSXRegion[pItem->Region].pColourTable;
                pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];

                if ((PackedAnglesXY(pItem) == 0) &&
                    (pItem->Angles.vz == 0)) {
                    RenderBackgroundModelNonRotated(pModel);
                } else {
                    RenderBackgroundModel(pModel);
                }
            }
            pItem = pItem->NextItem;
        } while (pItem != 0);
        M3dScratch<Sint16>(M3dScratchDpqMin) = DpqMin;
    }
}

/**
 * Render one articulated CSuper item, including its animation transforms,
 * lighting/reflection state, optional ellipsoid, and projected shadows.
 *
 * Address:   0x800968D8
 * RenderSuperItem(Item *)
 *
 * @param pItem Character item guaranteed valid by M3d_Render.
 */
void RenderSuperItem(Item *pItem) {
    // The high byte of mEllipsoidRGB selects the texture and controls model drawing.
    enum { EllipsoidTextureMask = 0x7f, HideModel = 0x80 };

    CSuper &object = *M3d_GetSuper(pItem);
    unsigned int NumParts;
    unsigned int Rgb;
    VECTOR Position;
    SMatrix *pAnimTransform;
    MATRIX Transform;
    MATRIX SuperTransform;
    MATRIX WorldTransform;
    MATRIX SuperLightTransform;
    int i;
    int Type;
    SModel *pModel;
    SModel **ppModels;
    SAnimFrame *pAnimTex;
    unsigned short Scale;
    short OTPushback;
    unsigned int ItemFlags;
    SMatrix *pFirstTransform;

    ItemFlags = object.mFlags;
    if (PSXRegion[object.mRegion].Fastable == 0 ||
        (ItemFlags & (M3dItem_DynamicLighting | M3dItem_UseRGB |
                      M3dItem_UseTransparency)) != 0) {
        Fast = 0;
    } else {
        Fast = 1;
    }

    /* Mirror the model for this draw, then restore the first column. */
    if ((object.mExtraFlags & CSuper::Mirrored) != 0) {
        M3dScratch<Uint16>(M3dScratchMirror) = 1;
        M3d_MirrorTransform(&object);
    } else {
        M3dScratch<Uint16>(M3dScratchMirror) = 0;
    }

    gte_SetRotMatrix(&pCurrentCamera->View);
    M3dMaths_MulRotMatrix(&object.mTransform, &SuperTransform);

    Position.vx =
        (object.mPos.vx >> 12) - pCurrentCamera->Position.vx;
    Position.vy =
        (object.mPos.vy >> 12) - pCurrentCamera->Position.vy;
    Position.vz =
        (object.mPos.vz >> 12) - pCurrentCamera->Position.vz;
    gte_ldlvl(&Position);
    gte_rtir();
    gte_stlvnl(&SuperTransform.t[0]);

    if ((short)SuperTransform.t[2] < 1000) {
        Dewibble = 1;
        Position.vx =
            (object.mPos.vx >> 8) -
            (pCurrentCamera->Position.vx << 4);
        Position.vy =
            (object.mPos.vy >> 8) -
            (pCurrentCamera->Position.vy << 4);
        Position.vz =
            (object.mPos.vz >> 8) -
            (pCurrentCamera->Position.vz << 4);
        gte_ldlvl(&Position);
        gte_rtir();
        gte_stlvnl(&SuperTransform.t[0]);
    } else {
        Dewibble = 0;
    }

    ppModels = PSXRegion[object.mRegion].ppModels;
    NumParts = PSXRegion[object.mRegion].NumParts;
    if ((ItemFlags & M3dItem_UsePoseBuffer) != 0) {
        pAnimTransform = object.mpPoseBuffer;
    } else {
        pAnimTransform = Decomp_GetAnimTransform(&object);
    }
    pFirstTransform = pAnimTransform;

    SLight *light = object.mpLight;
    gte_SetRotMatrix(&light->LightMatrix[0][0]);
    gte_ldclmv(&object.mTransform.m[0][0]);
    gte_rtir();
    gte_stclmv(&SuperLightTransform.m[0][0]);
    gte_ldclmv(&object.mTransform.m[0][1]);
    gte_rtir();
    gte_stclmv(&SuperLightTransform.m[0][1]);
    gte_ldclmv(&object.mTransform.m[0][2]);
    gte_rtir();
    gte_stclmv(&SuperLightTransform.m[0][2]);

    Type = object.mEllipsoidRGB >> 24;
    if ((Type & EllipsoidTextureMask) != 0) {
        int Lookup = (Type - 1) & EllipsoidTextureMask;
        // The demo checks for a negative index even after masking it.
        if (Lookup < 0) {
            Lookup = 0;
        }
        pAnimTex = QuickAnimLookup[Lookup];
        Rgb = object.mEllipsoidRGB & 0x00ffffff;
        Scale = object.mEllipsoidScale;
        OTPushback = object.mEllipsoidOTPushback;
        pAnimTex += FrameNo % (unsigned int)pAnimTex[-1].pTexture;
    }

    // Stitching starts at the last projected vertex in RAM or scratchpad.
    FreeStitchVertex =
        Fast == 0 ? &ProjectedVertices[M3dVerticesPerBuffer - 1]
                  : &M3dScratch<SProjectedVertex>(M3dScratchStitchVertex);
    pColourTable = PSXRegion[object.mRegion].pColourTable;

    for (i = 0; i < NumParts; i++, pAnimTransform++) {
        pModel = ppModels[i];
        SubObjectMasked =
            (object.mSubObjectDisplayMask & (1 << i)) != 0;
        if (object.mUseAnimOrder != 0) {
            pAnimTransform =
                pFirstTransform + object.mAnimOrder[i];
        }
        if ((pModel->Flags & SModel_Hidden) != 0) {
            SubObjectMasked = 1;
        }

        gte_SetRotMatrix(&object.mTransform);
        gte_ldclmv(&pAnimTransform->m[0][0]);
        gte_rtir();
        gte_stclmv(&WorldTransform.m[0][0]);
        gte_ldclmv(&pAnimTransform->m[0][1]);
        gte_rtir();
        gte_stclmv(&WorldTransform.m[0][1]);
        gte_ldclmv(&pAnimTransform->m[0][2]);
        gte_rtir();
        gte_stclmv(&WorldTransform.m[0][2]);

        if (Dewibble != 0) {
            M3dAsm_SetSuperTransformsDewibbled(
                &SuperTransform, &SuperLightTransform, pAnimTransform);
        } else {
            M3dAsm_SetSuperTransforms(
                &SuperTransform, &SuperLightTransform, pAnimTransform);
        }

        if ((pModel->Flags & 1) != 0 ||
            (object.mFlags & M3dItem_ReflectionMapping) != 0) {
            M3dAsm_GetReflectionMapping(
                &WorldTransform, &SuperTransform.t[0],
                (Uint32 *)pModel);
        } else if ((pModel->Flags & 4) != 0 ||
                   (ItemFlags & M3dItem_DynamicLighting) != 0) {
            light = object.mpLight;
            gte_SetColorMatrix(&light->ColorMatrix[0][0]);
            M3dAsm_SetAmbient(light->BackColor);
            M3dAsm_GetDynamicLighting(
                pModel->Vertices + pModel->NumVertices,
                pModel->NumNormals);
        }

        if ((Type & HideModel) == 0) {
            if (Fast != 0) {
                RenderModelInSuperFast(pModel);
            } else {
                RenderModelInSuper(pModel);
            }
        }

        int DoEllipsoids = Type & EllipsoidTextureMask;
        int DoShadows = object.mShadowLights != 0;
        if (DoEllipsoids != 0 || DoShadows != 0) {
            gte_ldsv(&pAnimTransform->t[0]);
            M3dMaths_TransformLastVec(
                (unsigned short *)&object.mTransform);
            gte_stlvnl(&WorldTransform.t[0]);
            WorldTransform.t[0] >>= 4;
            WorldTransform.t[1] >>= 4;
            WorldTransform.t[2] >>= 4;
            WorldTransform.t[0] += object.mPos.vx >> 12;
            WorldTransform.t[1] += object.mPos.vy >> 12;
            WorldTransform.t[2] += object.mPos.vz >> 12;
        }

        if (DoEllipsoids != 0 &&
            (TestTheWater == 0 ||
             WorldTransform.t[1] <
                 (CurrentWaterLevel >> 12) - 40)) {
            M3dElips_RenderEllipsoid(
                pModel, &WorldTransform, Rgb, Scale, OTPushback,
                pAnimTex->pTexture);
        }

        if (DoShadows != 0) {
            for (int s = 0; s < object.mShadowLights; s++) {
                if (SubObjectMasked == 0) {
                    M3dElips_RenderShadow(
                        pModel, &WorldTransform,
                        &object.mShadowNormal,
                        &object.mShadowPos,
                        &object.mpShadowSource[s],
                        object.mpShadowRGB[s]);
                }
            }
        }
    }

    if ((object.mExtraFlags & CSuper::Mirrored) != 0) {
        M3d_MirrorTransform(&object);
    }
}

// Each transform ANDs the vertex outcodes. Only flags common to every
// vertex can reject the whole model. The full format stores the flags in
// the low byte and their complement in the high byte.
enum {
    M3dOutcodeGteError = 1 << 6,
    M3dModelRejectMask = UCHAR_MAX & ~M3dOutcodeGteError
};

// Fast transforms pack the edge flags into the projected X and Y halves.
// Subtracting the packed viewport bounds lets X borrow from Y at yB.
enum {
    M3dFastLeft = 1 << 13,
    M3dFastRight = 1 << 14,
    M3dFastTop = M3dFastLeft << 16,
    M3dFastBottom = M3dFastRight << 16,
    M3dFastScreenMask = M3dFastLeft | M3dFastRight | M3dFastTop | M3dFastBottom,
    M3dFastYon = 1 << 15  // Inverted sign bit of the 16-bit depth difference.
};

/**
 * Draw an item model through the standard path, using the GTE rotation and
 * translation already loaded by M3d_Render.
 *
 * The vertices are transformed and outcoded (and outcoded against the water
 * plane when TestTheWater is set); the model is not drawn if the combined
 * outcode has any of the rejection bits set.  Otherwise the GTE far colour is set
 * from FarColor and the faces that follow the normals are drawn.  In wireframe
 * mode the faces are drawn as lines instead, or as well in mode 3.
 *
 * Address:   0x80097164
 * void RenderModel(SModel *)
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 */
void RenderModel(SModel *pModel) {
    SVECTOR *pGeom = pModel->Vertices;
    unsigned int Num = pModel->NumVertices;
    unsigned int Outcode;

    Outcode = M3dAsm_TransformAndOutcodeItemVertices(pGeom, Num);

    if (TestTheWater) {
        M3dAsm_OutcodeVerticesInWater(Num, WaterClipValue);
    }

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    Uint32 *pFace = M3dFace_First(pGeom, pModel->NumNormals);

    SetFarColor(FarColor.vx, FarColor.vy, FarColor.vz);

    DrawModelFaces(pFace, pGeom, Num, M3dWireRed);
}

/**
 * Draw a small, unrotated item model through the fast path, which transforms
 * the vertices from the model's camera-relative position and does no water
 * test.
 *
 * Reject the model on a shared screen edge or Yon flag. For the remaining
 * models, set the GTE far colour from FarColor. Wireframe needs the block
 * transform to populate ProjectedVertices with signed depths. Overlay mode
 * draws both the wireframe and the fast polygons.
 *
 * Address:   0x80097240
 * void RenderModelFast(SModel *, VECTOR *)
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 * @param pPosnRelCam  Model position relative to the camera.
 */
void RenderModelFast(SModel *pModel, VECTOR *pPosnRelCam) {
    SVECTOR *pGeom = pModel->Vertices;
    unsigned int NumVerts = pModel->NumVertices;
    unsigned int Outcode = M3dAsm_TransformAndOutcodeVerticesFast(
        pGeom, NumVerts, pPosnRelCam);

    SVECTOR *pVertices = pGeom;
    pGeom += NumVerts;

    if ((Outcode & (M3dFastScreenMask | M3dFastYon)) != 0) return;

    unsigned int Num = pModel->NumFaces;
    Uint32 *pFace = M3dFace_First(pGeom, pModel->NumNormals);

    SetFarColor(FarColor.vx, FarColor.vy, FarColor.vz);

    if (M3d_WireframeMode != M3dWireframeOff) {
        M3dAsm_TransformAndOutcodeBlockVertices(
            pVertices, NumVerts, pPosnRelCam);
        Wireframe_ProcessPolys(pFace, Num, M3dWireGreen);
        if (M3d_WireframeMode != M3dWireframeOff &&
            M3d_WireframeMode != M3dWireframeOverlay) return;
    }

    M3dAsm_ProcessPolysFast(pFace, pGeom, Num);
}

/**
 * Draw a rotated background model, using the GTE rotation loaded by
 * M3d_RenderBackground.
 *
 * The vertices are transformed and outcoded through the background path, with
 * no water test and no far colour; the model is not drawn if the combined
 * outcode has any of the rejection bits set.  In wireframe mode the faces are drawn
 * as lines instead, or as well in mode 3.
 *
 * Address:   0x80097334
 * void RenderBackgroundModel(SModel *)
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 */
void RenderBackgroundModel(SModel *pModel) {
    SVECTOR *pGeom = pModel->Vertices;
    unsigned int Num = pModel->NumVertices;

    unsigned int Outcode =
        M3dAsm_TransformAndOutcodeBackgroundVertices(pGeom, Num);

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    Uint32 *pFace = M3dFace_First(pGeom, pModel->NumNormals);

    DrawModelFaces(pFace, pGeom, Num, M3dWireGreen);
}

/**
 * Draw one part of an articulated model through the standard path, using the
 * part transforms loaded by RenderSuperItem.
 *
 * The vertices are transformed and outcoded (through the dewibbled transform
 * when Dewibble is set, and against the water plane when TestTheWater is set).
 * A part masked by SubObjectMasked, or whose combined outcode has any of the
 * rejection bits set, is not drawn.  In wireframe mode the faces are drawn as lines
 * instead, or as well in mode 3.
 *
 * Address:   0x800973D8
 * void RenderModelInSuper(SModel *)
 *
 * @param pModel  Part model to draw: its vertices, normals and faces.
 */
void RenderModelInSuper(SModel *pModel) {
    SVECTOR *pGeom = pModel->Vertices;
    unsigned int Num = pModel->NumVertices;
    unsigned int Outcode;

    if (Dewibble) {
        Outcode = M3dAsm_TransformAndOutcodeSuperVerticesDewibbled(pGeom, Num);
    } else {
        Outcode = M3dAsm_TransformAndOutcodeSuperVertices(pGeom, Num);
    }

    if (TestTheWater) {
        M3dAsm_OutcodeVerticesInWater(Num, WaterClipValue);
    }

    pGeom += Num;

    if (SubObjectMasked) return;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    Uint32 *pFace = M3dFace_First(pGeom, pModel->NumNormals);

    DrawModelFaces(pFace, pGeom, Num, M3dWirePurple);
}

/**
 * Draw one part of an articulated model through the fast path, with no water
 * test and no wireframe.
 *
 * Both fast transforms return only the common screen-edge flags here.
 * Skip masked parts and parts wholly outside one edge. The fast polygon
 * renderer checks depth per face.
 *
 * Address:   0x800974D4
 * void RenderModelInSuperFast(SModel *)
 *
 * @param pModel  Part model to draw: its vertices, normals and faces.
 */
void RenderModelInSuperFast(SModel *pModel) {
    SVECTOR *pGeom = pModel->Vertices;
    unsigned int Num = pModel->NumVertices;
    unsigned int Outcode;

    if (Dewibble) {
        Outcode = M3dAsm_TransformAndOutcodeSuperVerticesFastDewibbled(
            pGeom, Num);
    } else {
        Outcode = M3dAsm_TransformAndOutcodeSuperVerticesFast(pGeom, Num);
    }

    pGeom += Num;

    if (SubObjectMasked) return;

    if ((Outcode & M3dFastScreenMask) != 0) return;

    Num = pModel->NumFaces;
    Uint32 *pFace = M3dFace_First(pGeom, pModel->NumNormals);

    M3dAsm_ProcessPolysFast(pFace, pGeom, Num);
}

/**
 * Draw an unrotated, unscaled item model like RenderModel, but transforming
 * the vertices through the block path from the model's camera-relative
 * position.
 *
 * Address:   0x80097574
 * void RenderModelNonRotated(SModel *, VECTOR *)
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 * @param pPosnRelCam  Model position relative to the camera.
 */
void RenderModelNonRotated(SModel *pModel, VECTOR *pPosnRelCam) {
    SVECTOR *pGeom = pModel->Vertices;
    unsigned int Num = pModel->NumVertices;
    unsigned int Outcode;

    Outcode = M3dAsm_TransformAndOutcodeBlockVertices(
        pGeom, Num, pPosnRelCam);

    if (TestTheWater) {
        M3dAsm_OutcodeVerticesInWater(Num, WaterClipValue);
    }

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    Uint32 *pFace = M3dFace_First(pGeom, pModel->NumNormals);

    SetFarColor(FarColor.vx, FarColor.vy, FarColor.vz);

    DrawModelFaces(pFace, pGeom, Num, M3dWireYellow);
}

/**
 * Draw an unrotated background model; the same as RenderBackgroundModel apart
 * from the wireframe colour.
 *
 * Address:   0x80097654
 * void RenderBackgroundModelNonRotated(SModel *)
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 */
void RenderBackgroundModelNonRotated(SModel *pModel) {
    SVECTOR *pGeom = pModel->Vertices;
    unsigned int Num = pModel->NumVertices;

    unsigned int Outcode =
        M3dAsm_TransformAndOutcodeBackgroundVertices(pGeom, Num);

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    Uint32 *pFace = M3dFace_First(pGeom, pModel->NumNormals);

    DrawModelFaces(pFace, pGeom, Num, M3dWireDarkRed);
}

/**
 * Rebuild an articulated item's mTransform, the rotation and whole-unit
 * translation used to draw its model.
 *
 * When UseSkaterRotation is set the item is a CBruce and the rotation is
 * its precomputed mRotationMatrix with the second column negated; otherwise
 * the rotation comes from the YXZ Euler angles in mAngles. M3dItem_Scaled
 * enables per-axis scaling. The translation uses whole units from mPos.
 *
 * Address:   0x800976FC
 * void M3d_BuildTransform(CSuper *)
 *
 * @param pSuper  Articulated item whose mTransform is rebuilt.
 */
void M3d_BuildTransform(CSuper *pSuper) {
    if ((pSuper->mExtraFlags & CSuper::UseSkaterRotation) != 0) {
        M3dMaths_CopyMat(
            (Uint16 *)&((CBruce *)pSuper)->mRotationMatrix,
            (Uint16 *)&pSuper->mTransform);
        pSuper->mTransform.m[0][1] = -pSuper->mTransform.m[0][1];
        pSuper->mTransform.m[1][1] = -pSuper->mTransform.m[1][1];
        pSuper->mTransform.m[2][1] = -pSuper->mTransform.m[2][1];
    } else {
        M3dMaths_RotMatrixYXZ(
            (SVECTOR *)&pSuper->mAngles, &pSuper->mTransform);
    }

    if ((pSuper->mFlags & M3dItem_Scaled) != 0) {
        M3dMaths_ScaleMatrix(M3d_GetItem(pSuper), &pSuper->mTransform);
    }

    pSuper->mTransform.t[0] = pSuper->mPos.vx >> 12;
    pSuper->mTransform.t[1] = pSuper->mPos.vy >> 12;
    pSuper->mTransform.t[2] = pSuper->mPos.vz >> 12;
}

/**
 * Return a vertex's texture-wibble offset for its U coordinate at the current
 * BasePhase.  The upper nibble of uAmpPhase selects the amplitude row of
 * WibbleTables. The lower nibble selects one of 16 phase offsets. An amplitude
 * of zero gives no offset.
 *
 * Address:   0x800977B8
 * uWibble(STexWibVertInfo *)
 *
 * @param pTexWibVertInfo  Vertex wibble amplitude and phase.
 * @return Signed U-coordinate offset from the selected wibble table.
 */
int uWibble(STexWibVertInfo * pTexWibVertInfo) {
    Sint16 *pWibbleTable;
    int Amplitude = pTexWibVertInfo->uAmpPhase >> 4;
    int Phase = pTexWibVertInfo->uAmpPhase & 0xF;
    int Index;

    if (Amplitude != 0) {
        Index = (BasePhase + Phase * 4u) & (WibbleSamplesPerCycle - 1);
        pWibbleTable = WibbleTables + Amplitude * WibbleSamplesPerCycle;
        return pWibbleTable[Index];
    }
    return 0;
}

/**
 * Return a vertex's texture-wibble offset for its V coordinate at the current
 * BasePhase.  The upper nibble of vAmpPhase selects the amplitude row of
 * WibbleTables. The lower nibble selects one of 16 phase offsets. An amplitude
 * of zero gives no offset.
 *
 * Address:   0x80097808
 * vWibble(STexWibVertInfo *)
 *
 * @param pTexWibVertInfo  Vertex wibble amplitude and phase.
 * @return Signed V-coordinate offset from the selected wibble table.
 */
int vWibble(STexWibVertInfo * pTexWibVertInfo) {
    Sint16 *pWibbleTable;
    int Amplitude = pTexWibVertInfo->vAmpPhase >> 4;
    int Phase = pTexWibVertInfo->vAmpPhase & 0xF;
    int Index;

    if (Amplitude != 0) {
        Index = (BasePhase + Phase * 4u) & (WibbleSamplesPerCycle - 1);
        pWibbleTable = WibbleTables + Amplitude * WibbleSamplesPerCycle;
        return pWibbleTable[Index];
    }
    return 0;
}

/**
 * Update the texture coordinates of every wibbly-textured face in a region for
 * the current frame. Scroll them by the item's UV velocity, add the per-vertex
 * wibble offsets, shift each quad by its tile size (at most 16 times) until all
 * four coordinates lie in the same 256-texel range, and write the results back
 * into the face.  Culled items are skipped.
 *
 * Address:   0x80097858
 * M3d_PreprocessWibblyTextures(int)
 *
 * @param Region  PSX region index, or -1 for none.
 */
void M3d_PreprocessWibblyTextures(int Region) {
    // UV coordinates carry eight fractional bits until the final write.
    enum {
        FractionBits = 8,
        TexelMask = UCHAR_MAX << FractionBits,
        WrapBit = (UCHAR_MAX + 1) << FractionBits,
        MaxTileShifts = 16
    };

    Uint32 *pData;
    Uint32 *pPSX;
    Uint32 *pFace;
    STexWibItemInfo *pTexWibItemInfo;
    STexWibFaceInfo *pTexWibFaceInfo;
    Item *pItem;
    SModel *pModel;
    int NumFaces;
    int i;
    Sint32 uScroll;
    Sint32 vScroll;
    Sint32 TileWidth;
    Sint32 TileHeight;
    Sint32 u0;
    Sint32 v0;
    Sint32 u1;
    Sint32 v1;
    Sint32 u2;
    Sint32 v2;
    Sint32 u3;
    Sint32 v3;
    Sint32 And;
    Sint32 Or;
    int Count;

    if (Region == -1) {
        return;
    }

    pData = PSXRegion[Region].pTexWibData;
    if (pData == 0) {
        return;
    }

    pPSX = PSXRegion[Region].pPSX;
    while (*pData != 0) {
        pTexWibItemInfo = (STexWibItemInfo *)pData;
        pItem = (Item *)((Uint8 *)pPSX + pTexWibItemInfo->ItemOffset);
        pTexWibFaceInfo = (STexWibFaceInfo *)(pTexWibItemInfo + 1);
        NumFaces = pTexWibItemInfo->NumFaces;

        if ((pItem->Flags & M3dItem_Culled) != 0) {
            pData = (Uint32 *)(pTexWibFaceInfo + NumFaces);
            continue;
        }

        pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
        pFace = reinterpret_cast<Uint32 *>(
            pModel->Vertices + pModel->NumVertices + pModel->NumNormals);

        uScroll = (Sint32)(XblanksNow * pTexWibItemInfo->uVel) >> 4;
        vScroll = (Sint32)(XblanksNow * pTexWibItemInfo->vVel) >> 4;
        BasePhase =
            (Sint32)(XblanksNow * pTexWibItemInfo->Frequency) >> 10;
        int ZeroUAmplitudes = pTexWibItemInfo->ZeroUAmplitudes;
        int ZeroVAmplitudes = pTexWibItemInfo->ZeroVAmplitudes;

        for (i = 0; i < NumFaces;
             i++,
             pFace += M3dFace_Words(*pFace),
             pTexWibFaceInfo++) {
            // The window masks use five bits per axis in units of eight texels.
            const Uint32 window = pFace[M3dFace_TextureWindowWord];
            TileWidth = ((-(window & 0x001F) << 3) & UCHAR_MAX) << FractionBits;
            TileHeight = ((-(window & 0x03E0) >> 2) & UCHAR_MAX) << FractionBits;

            u0 = pTexWibFaceInfo->p0.u << FractionBits;
            v0 = pTexWibFaceInfo->p0.v << FractionBits;
            u1 = pTexWibFaceInfo->p1.u << FractionBits;
            v1 = pTexWibFaceInfo->p1.v << FractionBits;
            u2 = pTexWibFaceInfo->p2.u << FractionBits;
            v2 = pTexWibFaceInfo->p2.v << FractionBits;
            u3 = pTexWibFaceInfo->p3.u << FractionBits;
            v3 = pTexWibFaceInfo->p3.v << FractionBits;

            if (uScroll != 0) {
                u0 += uScroll;
                u1 += uScroll;
                u2 += uScroll;
                u3 += uScroll;
            }

            if (vScroll != 0) {
                v0 += vScroll;
                v1 += vScroll;
                v2 += vScroll;
                v3 += vScroll;
            }

            if (ZeroUAmplitudes == 0) {
                u0 += uWibble(&pTexWibFaceInfo->p0);
                u1 += uWibble(&pTexWibFaceInfo->p1);
                u2 += uWibble(&pTexWibFaceInfo->p2);
                u3 += uWibble(&pTexWibFaceInfo->p3);
            }

            if (ZeroVAmplitudes == 0) {
                v0 += vWibble(&pTexWibFaceInfo->p0);
                v1 += vWibble(&pTexWibFaceInfo->p1);
                v2 += vWibble(&pTexWibFaceInfo->p2);
                v3 += vWibble(&pTexWibFaceInfo->p3);
            }

            And = u0 & u1 & u2 & u3;
            Or = u0 | u1 | u2 | u3;
            Count = 0;
            while (((And ^ Or) & WrapBit) != 0 && Count < MaxTileShifts) {
                u0 += TileWidth;
                u1 += TileWidth;
                u2 += TileWidth;
                u3 += TileWidth;
                And = u0 & u1 & u2 & u3;
                Or = u0 | u1 | u2 | u3;
                Count++;
            }

            And = v0 & v1 & v2 & v3;
            Or = v0 | v1 | v2 | v3;
            Count = 0;
            while (((And ^ Or) & WrapBit) != 0 && Count < MaxTileShifts) {
                v0 += TileHeight;
                v1 += TileHeight;
                v2 += TileHeight;
                v3 += TileHeight;
                And = v0 & v1 & v2 & v3;
                Or = v0 | v1 | v2 | v3;
                Count++;
            }

            u0 = (u0 & TexelMask) >> FractionBits;
            v0 = (v0 & TexelMask) >> FractionBits;
            u1 = (u1 & TexelMask) >> FractionBits;
            v1 = (v1 & TexelMask) >> FractionBits;
            u2 = (u2 & TexelMask) >> FractionBits;
            v2 = (v2 & TexelMask) >> FractionBits;
            u3 = (u3 & TexelMask) >> FractionBits;
            v3 = (v3 & TexelMask) >> FractionBits;

            // Keep the CLUT and texture page in the upper halfwords.
            const Uint32 uv0 = u0 | (v0 << 8);
            const Uint32 uv1 = u1 | (v1 << 8);
            memcpy(&pFace[M3dFace_UV0ClutWord], &uv0, sizeof(Uint16));
            memcpy(&pFace[M3dFace_UV1TPageWord], &uv1, sizeof(Uint16));
            pFace[M3dFace_UV23Word] =
                u2 | (v2 << 8) | (u3 << 16) | (Uint32(v3) << 24);
        }

        pData = (Uint32 *)pTexWibFaceInfo;
    }
}

/**
 * Advance every pulsing colour in a region by the vertical blanks since the
 * last frame, and write each one's colour, interpolated between its current
 * and next keyframes, into the region's colour table.
 *
 * Address:   0x80097CD0
 * M3d_PreprocessPulsingColours(int)
 *
 * @param Region  PSX region index, or -1 for none.
 */
void M3d_PreprocessPulsingColours(int Region) {
    Uint32 *pData;
    Uint32 *pEnd;
    Uint32 dt;
    Uint32 ListLen;
    Uint32 ListPos;
    Uint32 OldListPos;
    int t;
    int rgb0[3];
    int drgb[3];
    SRGBI *RGBs;

    if (Region == -1) {
        return;
    }

    pData = PSXRegion[Region].pColourPulseData;
    if (pData == 0) {
        return;
    }

    pEnd = (Uint32 *)((Uint8 *)pData + pData[-1]);
    pColourTable = PSXRegion[Region].pColourTable;
    if (XblanksNow < XblanksThen) {
        dt = 1;
    } else {
        dt = XblanksNow - XblanksThen;
    }

    /* Each entry is a header word (vertex colour index, list length, list
     * position, time) followed by its list of SRGBI colours. */
    while (pData < pEnd) {
        RGBs = (SRGBI *)(pData + 1);
        ListLen = ((Uint8 *)pData)[1];
        ListPos = ((Uint8 *)pData)[2];
        t = ((Uint8 *)pData)[3];

        t += dt;
        while (t >= RGBs[ListPos].Interval) {
            t -= RGBs[ListPos].Interval;
            ListPos++;
            if (ListPos == ListLen) {
                ListPos = 0;
            }
        }

        ((Uint8 *)pData)[2] = ListPos;
        ((Uint8 *)pData)[3] = t;

        rgb0[0] = RGBs[ListPos].r << 4;
        rgb0[1] = RGBs[ListPos].g << 4;
        rgb0[2] = RGBs[ListPos].b << 4;

        OldListPos = ListPos;
        ListPos++;
        if (ListPos == ListLen) {
            ListPos = 0;
        }

        drgb[0] = (RGBs[ListPos].r << 4) - rgb0[0];
        drgb[1] = (RGBs[ListPos].g << 4) - rgb0[1];
        drgb[2] = (RGBs[ListPos].b << 4) - rgb0[2];

        gte_ldrgb_word(0);
        gte_lddp((t << 12) / RGBs[OldListPos].Interval);
        gte_ldlvnl(&rgb0[0]);
        gte_ldlvl(&drgb[0]);
        gte_gpl12();
        gte_strgb(&pColourTable[*(Uint8 *)pData]);
        pData = pData + 2 + ListLen - 1;
    }
}
