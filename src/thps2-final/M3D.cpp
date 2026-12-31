// Model renderer: render setup, item and articulated-model drawing, texture
// wibble and color pulsing.

#include "TYPES.h"
#include "M3D.h"
#include "PROJECTEDVERTICES.h"
#include "M3DINITSTATE.h"
#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBGTE.H>
#include "SCRATCHPAD.h"
#include "SMODEL.h"
#include "M3DFACE.h"
#include <INLINE_C.H>
#include <GTEMAC.H>
#include "gte_extensions.h"
#include <LIBGPU.H>
#include "globals.h"
#include "UTILS.h"
#include "MAIN.h"
#include "DB.h"
#include "GPUCODES.h"
#include "ORDERINGTABLE.h"
#include "BADDY.h"
#include "FRONTEND2STATE.h"
#include "ICON3D.h"

#include "SCAMERA.h"
#include "TRIG.h"

#include "VERTICES.h"
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "GLEVEL.h"
#include "PSXREGION.h"
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "CBRUCE.h"
#include "M3DSUPER.h"
#include "PDOUBLEBUFFER.h"
#include "CAMERASELECTION.h"
#include "M3DDEFAULTLIGHT.h"
#include "WIBBLETABLES.h"

#include "M3DASM.h"
#include "M3DMATHS.h"
#include "SPOOL.h"
#include "DECOMP.h"
#include "SKATERVAB.h"

/** Rotated screen coordinate with its packed special field. */
struct SRotatedVertex
{
    Sint16 x;
    Sint16 y;
    Uint32 Special;
};

/** One of the colors a pulsing color goes through, and the vertical blanks to the next. */
struct SRGBI
{
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 Interval;
};

/**
 * An entry of a region's color table that pulses: how far it is, and the ListLen
 * colors it goes through.
 */
struct SColourPulseInfo
{
    Uint8 VertexColourIndex;
    Uint8 ListLen;
    Uint8 ListPos;
    Uint8 t;
    SRGBI RGBs[1];
};

/** Four texture-wibble vertices attached to one face. */
struct STexWibFaceInfo
{
    STexWibVertInfo p0;
    STexWibVertInfo p1;
    STexWibVertInfo p2;
    STexWibVertInfo p3;
};

/** Only the larger gameplay records carry lighting and blend data. */
#define M3d_GetGameItem(pItem) ((CItem *)(pItem))

/** Light for the models that have none of their own. */
SLight M3d_DefaultLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {0, 0, ONE},
    },
    0,
    {
        {ONE, 2304, ONE / 2},
        {ONE / 2, 3328, ONE / 2},
        {512, ONE, ONE / 2},
    },
    0,
    {512, 512, 512},
};

/** M3dInit_InitAtStart sets the two buffer pointers into this workspace. */
SVertex Vertices[M3dWorkspaceEntries];

/** Texture-wibble offsets: 64 phase entries per amplitude row. */
Sint16 WibbleTables[WibbleTableSize];

/** Frustum planes rebuilt for the active viewport before rendering. */
SVECTOR FrustumNormals[10];

/** GTE light matrix: frustum normals 0-2 rotated by the camera transform. */
MATRIX FrustumMatrix1;

/** GTE color matrix: frustum normals 3-5 rotated by the camera transform. */
MATRIX FrustumMatrix2;

/** Wireframe mode, and the mode from before the pass that is being drawn. */
Sint32 M3d_WireframeMode = WIREFRAME_NONE;
Sint32 M3d_WireframeLast = WIREFRAME_NONE;

/** Nonzero while a skater's shadow is being drawn. */
Sint32 Patch_Black = 0;

enum {
    /** A character nearer than this is placed with four more bits, so that it does not shake. */
    DewibbleDistance = 1000,
    /** High byte of mEllipsoidRGB: the texture, and whether the model is left out. */
    EllipsoidTextureMask = 0x7f,
    HideModel = 0x80
};

/** Which side of the water a model standing in it is cut off at. */
enum EWaterClip { WATER_CLIP_ABOVE = 0, WATER_CLIP_BELOW = 65535 };
EWaterClip WaterClipValue = WATER_CLIP_BELOW;

/** Color that distant faces fade to. */
SVECTOR FarColor = {};

/** Depth biases for faces that are pushed back in the ordering table. */
Sint16 M3d_OTPushback = 0;
Sint16 M3d_OTPushback2 = 0;
Sint16 M3d_OTPushback3 = 0;

/** Height of the letterbox bars in pixels, or 0. */
Sint32 M3d_Widescreen = 0;

/** Frames drawn, and the vertical blank count at the last frame. */
Uint32 FrameNo = 0;
Uint32 XblanksThen = 0;

Sint16 M3d_DefaultLODDistance = 6000;

/** Edge color for all wireframe faces, or 0. */
Sint32 ForceWireFrameColor = 0;
Uint32 GShadowColor = 0;

/** Nothing uses this one. */
static Sint32 *pRenderModelFlags = &RenderModelFlags;

Sint32 GModelVideoDisplayed = 0;

/** The two halves of the transformed-vertex workspace. */
SProjectedVertex *ProjectedVertices = 0;
SRotatedVertex *RotatedVertices = 0;

/** Distances at which fading ends and starts, and the shift that scales it. */
Sint32 DpqMax = 0;
Sint32 DpqMin = 0;
Sint32 DpqShift = 0;

/** Nothing uses these three. */
Sint32 DpqInterpTime = 0;
Sint32 DpqInterpDeltaMin = 0;
Sint32 DpqInterpDeltaMax = 0;

Uint32 M3d_FadeColour = 0;

/** Color table of the region whose model is being drawn. */
Uint32 *pColourTable = 0;

SViewport *pCurrentViewport = 0;
SCamera *pCurrentCamera = 0;

/** Plane of the water surface in view space. */
SVECTOR WaterNormal = {};

/** Size of the display in pixels, and the correction for its pixels' shape. */
Uint32 Xres = 0;
Uint32 Yres = 0;
Sint32 PixelAspectX = 0;
Sint32 PixelAspectY = 0;

/** Where the next stitched vertex of an articulated model is put. */
SProjectedVertex *FreeStitchVertex = 0;

Uint32 *CurrentOrderingTable = 0;

/** Palette and texture page for reflections. Nothing sets them. */
Uint32 RefMapClut = 0;
Uint32 RefMapTpage = 0;

/** Nothing uses this one. */
Uint32 RefMapU0V0 = 0;

/** Vertical blank count at this frame. */
Uint32 XblanksNow = 0;

/**
 * State of the model being drawn: not shown, checked against the water, fit
 * for the fast path, placed with four more bits because it is close.
 */
Sint32 SubObjectMasked = 0;
Sint32 TestTheWater = 0;
Sint32 Fast = 0;
Sint32 Dewibble = 0;

/** Set to 0 for some models. Nothing reads it. */
Sint32 RenderModelFlags = 0;

/** Phase of the texture wibble for the item being processed. */
Sint32 BasePhase = 0;

// Model passes and texture processing used before their definitions.
void RenderSuperItem(Item *pItem);
void RenderModel(SModel *pModel);
void RenderModelFast(SModel *pModel, VECTOR *pPosnRelCam);
void RenderBackgroundModel(SModel *pModel);
void RenderModelInSuper(SModel *pModel);
void RenderModelInSuperFast(SModel *pModel);
void RenderModelNonRotated(SModel *pModel, VECTOR *pPosnRelCam);
void RenderBackgroundModelNonRotated(SModel *pModel);
void M3d_PreprocessPulsingColours(Sint32 Region);

/** The wireframe clipper and widescreen borders use the full drawing area. */
enum { M3dLastColumn = SCREENWIDTH - 1, M3dLastRow = SCREENHEIGHT - 1 };

/** GPU commands, above the color in a primitive's second word. */
enum { TriangleCommand = PolyF3Code << 24, QuadCommand = PolyF4Code << 24, LineCommand = LineF2Code << 24, PolyLineCommand = LineF4Code << 24 };

/** Ends the points of a line with several edges. */
enum { LineEnd = 0x55555555 };

/**
 * Draw a flat-colored screen-space line.  The line is clipped to the screen
 * [0,512) x [0,240), then added to the ordering table as a LINE_F2 primitive.
 *
 * @param x0  Start X coordinate.
 * @param y0  Start Y coordinate.
 * @param x1  End X coordinate.
 * @param y1  End Y coordinate.
 * @param Color  Color of the line.
 * @param z  Ordering-table depth.
 */
void M3d_Line(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 Color, Sint32 z)
{
    Sint32 t;

    if (x0 == x1 && y0 == y1) return;

    if (x1 < x0)
    {
        t = x0;
        x0 = x1;
        x1 = t;
        t = y0;
        y0 = y1;
        y1 = t;
    }

    if (x1 < 0 || x0 >= SCREENWIDTH) return;

    if (x0 < 0)
    {
        y0 = ((-x0) * (y1 - y0)) / (x1 - x0) + y0;
        x0 = 0;
    }

    if (x1 >= SCREENWIDTH)
    {
        y1 = ((M3dLastColumn - x0) * (y1 - y0)) / (x1 - x0) + y0;
        x1 = M3dLastColumn;
    }

    if (y1 < y0)
    {
        t = x0;
        x0 = x1;
        x1 = t;
        t = y0;
        y0 = y1;
        y1 = t;
    }

    if (y1 < 0 || y0 >= SCREENHEIGHT) return;

    if (y0 < 0)
    {
        x0 = ((-y0) * (x1 - x0)) / (y1 - y0) + x0;
        y0 = 0;
    }

    if (y1 >= SCREENHEIGHT)
    {
        x1 = ((M3dLastRow - y0) * (x1 - x0)) / (y1 - y0) + x0;
        y1 = M3dLastRow;
    }

    LINE_F2 *aline = (LINE_F2 *)pPoly;
    Uint32 *newppoly = (Uint32 *)(aline + 1);
    if ((Sint32)pPoly > (Sint32)PolyBufferEnd) return;
    pPoly = newppoly;

    aline->tag = (sizeof(LINE_F2) / sizeof(Uint32) - 1) << 24;
    setXY2(aline, x0, y0, x1, y1);
    *(Uint32 *)&aline->r0 = Color + LineCommand;
    addPrim(&pDoubleBuffer->OrderingTable[(z >> 2) & (OTSIZE - 1)], aline);
}

/** Add one primitive with three connected edges.  It is not clipped. */
static inline void AddPolyLine(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 x2, Sint32 y2, Sint32 x3, Sint32 y3, Sint32 Color, Sint32 z)
{
    LINE_F4 *aline = (LINE_F4 *)pPoly;
    Uint32 *newppoly = (Uint32 *)(aline + 1);
    if ((Sint32)pPoly > (Sint32)PolyBufferEnd) return;
    pPoly = newppoly;

    aline->tag = (sizeof(LINE_F4) / sizeof(Uint32) - 1) << 24;
    aline->pad = LineEnd;
    setXY4(aline, x0, y0, x1, y1, x2, y2, x3, y3);
    *(Uint32 *)&aline->r0 = Color + PolyLineCommand;
    addPrim(&pDoubleBuffer->OrderingTable[(z >> 2) & (OTSIZE - 1)], aline);
}

/** Draw the outline of a triangle as one primitive. */
static void DrawTriangleOutline(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 x2, Sint32 y2, Sint32 Color, Sint32 z)
{
    AddPolyLine(x0, y0, x1, y1, x2, y2, x0, y0, Color, z);
}

/** Draw a line through four points as one primitive. */
static void DrawPolyLine(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 x2, Sint32 y2, Sint32 x3, Sint32 y3, Sint32 Color, Sint32 z)
{
    AddPolyLine(x0, y0, x1, y1, x2, y2, x3, y3, Color, z);
}

/** Renderer scratchpad slots in the word units used by getScratchAddr. */
enum M3dScratchSlot {
    SCRATCH_DPQMIN = 161,
    SCRATCH_DPQSHIFT = 165,
    SCRATCH_OTPUSHBACK = 173,
    SCRATCH_OTPUSHBACK2 = 177,
    SCRATCH_REFLECTED = 181,
    SCRATCH_OTPUSHBACK3 = 209,
    SCRATCH_FADECOLOUR = 213,
    SCRATCH_REFMAPCLUT = 217,
    SCRATCH_REFMAPTPAGE = 221,
    SCRATCH_TINT = 249,
    SCRATCH_GLOBALFACEFLAGS = 253,
    SCRATCH_STITCHVERTEX = (ScratchpadBytes - sizeof(SProjectedVertex)) / sizeof(Uint32)
};

/** Access one SDK scratchpad slot at the width used by the polygon renderer. */
#define M3dScratch(type, slot) (*(type *)getScratchAddr(slot))

/** One unit of item pushback corresponds to 32 depth units. */
enum { PUSHSCALE = 32 };

/**
 * Draw the edges of a model's faces.  With WIREFRAME_HIDDEN the faces are filled
 * as well, so that they cover what is behind them.
 *
 * @param pFaceX  First packed face record.
 * @param Num Number of packed faces to process.
 * @param color Base RGB value used for each wireframe edge.
 * @return Nothing useful: no value is returned, and the callers ignore it.
 */
Sint32 Wireframe_ProcessPolys(Uint32 *pFaceX, Sint32 Num, Sint32 color)
{
    if (ForceWireFrameColor)
    {
        color = ForceWireFrameColor;
    }

    const SProjectedVertex *pVertices = ProjectedVertices;
    Sint32 FaceR;
    Sint32 FaceG;
    Sint32 FaceB;

    for (Sint32 i = 0; i < Num; i++, pFaceX += FACELEN(*pFaceX))
    {
        const SFace &header = M3dFace_Header(pFaceX);
        const Uint8 *pVertexIndex = header.vertexIndices;

        // A mistake: every corner takes its depth from the first vertex, so zmax
        // is always z0 even when the others are farther from the camera.
        Sint32 x0 = pVertices[pVertexIndex[0]].X;
        Sint32 y0 = pVertices[pVertexIndex[0]].Y;
        Sint32 z0 = pVertices[pVertexIndex[0]].z;

        Sint32 x1 = pVertices[pVertexIndex[1]].X;
        Sint32 y1 = pVertices[pVertexIndex[1]].Y;
        Sint32 z1 = pVertices[pVertexIndex[0]].z;

        Sint32 x2 = pVertices[pVertexIndex[2]].X;
        Sint32 y2 = pVertices[pVertexIndex[2]].Y;
        Sint32 z2 = pVertices[pVertexIndex[0]].z;

        // Leave out faces that are turned away.
        if ((x1 - x0) * (y2 - y0) < (x2 - x0) * (y1 - y0)) continue;

        Sint32 zmax = z0;
        if (z1 > zmax) zmax = z1;
        if (z2 > zmax) zmax = z2;

        // Both triangles and quads need a transparency flag to draw edges or a fill.
        if (!(header.Flags & FACEFLAGS_TRIANGLE))
        {
            if (!(*pFaceX & FACEFLAGS_TRANSPARENCY)) continue;

            Sint32 x3 = pVertices[pVertexIndex[3]].X;
            Sint32 y3 = pVertices[pVertexIndex[3]].Y;
            Sint32 z3 = pVertices[pVertexIndex[0]].z;
            if (z3 > zmax) zmax = z3;

            Sint32 color2 = color;
            if (color2 == M3dWirePurple)
            {
                // The edges of faces that are pushed back have a color of their own.
                if (header.Flags & FACEFLAGS_PRIORITYPUSH) color2 = M3dWireGreen;
                if (header.Flags & FACEFLAGS_PRIORITYPUSH2) color2 = M3dWireRed;
            }

            if (!FrontEnd2_ParkEditorRunning)
            {
                M3d_Line(x0, y0, x1, y1, color2, zmax);
                M3d_Line(x1, y1, x3, y3, color2, zmax);
                M3d_Line(x2, y2, x3, y3, color2, zmax);
                M3d_Line(x2, y2, x0, y0, color2, zmax);
            }
            else
            {
                DrawPolyLine(x0, y0, x1, y1, x3, y3, x2, y2, color2, zmax);
                M3d_Line(x2, y2, x0, y0, color2, zmax);
            }

            if (M3d_WireframeMode == WIREFRAME_HIDDEN && !(header.surfaceFlags & FU_NONCOLLIDABLE))
            {
                FaceR = 0;
                FaceG = 0;
                FaceB = 0;

                // A fill shows the depth bias as red or green. A mistake: both flags read
                // the first of the two biases, and their contributions add up.
                if (header.Flags & FACEFLAGS_PRIORITYPUSH)
                {
                    Sint32 push = M3dScratch(Sint16, SCRATCH_OTPUSHBACK) / PUSHSCALE;
                    if (push < -UCHAR_MAX) push = -UCHAR_MAX;
                    if (push > UCHAR_MAX) push = UCHAR_MAX;
                    if (push < 0)
                        FaceG -= push;
                    else
                        FaceR += push;
                }
                if (header.Flags & FACEFLAGS_PRIORITYPUSH2)
                {
                    Sint32 push = M3dScratch(Sint16, SCRATCH_OTPUSHBACK) / PUSHSCALE;
                    if (push < -UCHAR_MAX) push = -UCHAR_MAX;
                    if (push > UCHAR_MAX) push = UCHAR_MAX;
                    if (push < 0)
                        FaceG -= push;
                    else
                        FaceR += push;
                }

                POLY_F4 *p_poly = (POLY_F4 *)pPoly;
                if ((Uint8 *)p_poly > PolyBufferEnd) break;
                pPoly = (Uint32 *)(p_poly + 1);
                setPolyF4(p_poly);
                setXY4(p_poly, x0, y0, x1, y1, x2, y2, x3, y3);
                setRGB0(p_poly, FaceR, FaceG, FaceB);
                addPrim(&pDoubleBuffer->OrderingTable[(zmax >> 2) & (OTSIZE - 1)], p_poly);
            }
        }
        else
        {
            if (!(*pFaceX & FACEFLAGS_TRANSPARENCY)) continue;

            Sint32 color2 = color;
            if (color2 == M3dWirePurple)
            {
                // The edges of faces that are pushed back have a color of their own.
                if (header.Flags & FACEFLAGS_PRIORITYPUSH) color2 = M3dWireGreen;
                if (header.Flags & FACEFLAGS_PRIORITYPUSH2) color2 = M3dWireRed;
            }

            if (!FrontEnd2_ParkEditorRunning)
            {
                M3d_Line(x0, y0, x1, y1, color2, zmax);
                M3d_Line(x1, y1, x2, y2, color2, zmax);
                M3d_Line(x2, y2, x0, y0, color2, zmax);
            }
            else
            {
                DrawTriangleOutline(x0, y0, x1, y1, x2, y2, color2, zmax);
            }

            if (M3d_WireframeMode == WIREFRAME_HIDDEN && !(header.surfaceFlags & FU_NONCOLLIDABLE))
            {
                FaceR = 0;
                FaceG = 0;
                FaceB = 0;

                // A fill shows the depth bias as red or green. A mistake: both flags read
                // the first of the two biases, and their contributions add up.
                if (header.Flags & FACEFLAGS_PRIORITYPUSH)
                {
                    Sint32 push = M3dScratch(Sint16, SCRATCH_OTPUSHBACK) / PUSHSCALE;
                    if (push < -UCHAR_MAX) push = -UCHAR_MAX;
                    if (push > UCHAR_MAX) push = UCHAR_MAX;
                    if (push < 0)
                        FaceG -= push;
                    else
                        FaceR += push;
                }
                if (header.Flags & FACEFLAGS_PRIORITYPUSH2)
                {
                    Sint32 push = M3dScratch(Sint16, SCRATCH_OTPUSHBACK) / PUSHSCALE;
                    if (push < -UCHAR_MAX) push = -UCHAR_MAX;
                    if (push > UCHAR_MAX) push = UCHAR_MAX;
                    if (push < 0)
                        FaceG -= push;
                    else
                        FaceR += push;
                }

                POLY_F3 *p_poly = (POLY_F3 *)pPoly;
                if ((Uint8 *)p_poly > PolyBufferEnd) break;
                pPoly = (Uint32 *)(p_poly + 1);
                setPolyF3(p_poly);
                setXY3(p_poly, x0, y0, x1, y1, x2, y2);
                setRGB0(p_poly, FaceR, FaceG, FaceB);
                addPrim(&pDoubleBuffer->OrderingTable[(zmax >> 2) & (OTSIZE - 1)], p_poly);
            }
        }
    }
}

/** Copy both screen coordinates of a vertex to a corner of a primitive. */
static inline void SetCorner(Sint16 &x, const SProjectedVertex &vertex)
{
    *(Uint32 *)&x = *(const Uint32 *)&vertex.X;
}

/**
 * Draw the faces of a skater's shadow in the shadow color, whatever way they
 * are turned.
 *
 * @param pFaceX  First packed face record.
 * @param Num  Number of packed faces to process.
 * @param color  Not used.
 */
static void Black_ProcessPolys(Uint32 *pFaceX, Sint32 Num, Sint32 color)
{
    const SProjectedVertex *pVertices = ProjectedVertices;
    Uint32 TriangleColor = GShadowColor + TriangleCommand;
    Uint32 QuadColor = GShadowColor + QuadCommand;

    for (Sint32 i = 0; i < Num; i++, pFaceX += FACELEN(*pFaceX))
    {
        Uint32 Indices = pFaceX[CFACE_VERTEXNUMS];
        Uint32 Index3 = Indices >> 24;
        Uint32 Index2 = (Indices >> 16) & 0xff;
        Uint32 Index1 = (Indices >> 8) & 0xff;
        Uint32 Index0 = Indices & 0xff;

        Sint32 z0 = pVertices[Index0].z;
        Sint32 z1 = pVertices[Index1].z;
        Sint32 z2 = pVertices[Index2].z;

        Sint32 zmax = z0;
        if (z1 > zmax) zmax = z1;
        if (z2 > zmax) zmax = z2;

        if (!(M3dFace_Header(pFaceX).Flags & FACEFLAGS_TRIANGLE))
        {
            Sint32 z3 = pVertices[Index3].z;
            if (z3 > zmax) zmax = z3;

            Uint32 *OTPos = &pDoubleBuffer->OrderingTable[(zmax >> 2) & (OTSIZE - 1)];
            if ((Uint8 *)pPoly > PolyBufferEnd) return;
            POLY_F4 *p_poly = (POLY_F4 *)pPoly;
            pPoly = (Uint32 *)(p_poly + 1);

            p_poly->tag = (sizeof(POLY_F4) / sizeof(Uint32) - 1) << 24;
            *(Uint32 *)&p_poly->r0 = QuadColor;
            SetCorner(p_poly->x0, pVertices[Index0]);
            SetCorner(p_poly->x1, pVertices[Index1]);
            SetCorner(p_poly->x2, pVertices[Index2]);
            SetCorner(p_poly->x3, pVertices[Index3]);
            addPrim(OTPos, p_poly);
        }
        else
        {
            Uint32 *OTPos = &pDoubleBuffer->OrderingTable[(zmax >> 2) & (OTSIZE - 1)];
            if ((Uint8 *)pPoly > PolyBufferEnd) return;
            POLY_F3 *p_poly = (POLY_F3 *)pPoly;
            pPoly = (Uint32 *)(p_poly + 1);

            p_poly->tag = (sizeof(POLY_F3) / sizeof(Uint32) - 1) << 24;
            *(Uint32 *)&p_poly->r0 = TriangleColor;
            SetCorner(p_poly->x0, pVertices[Index0]);
            SetCorner(p_poly->x1, pVertices[Index1]);
            SetCorner(p_poly->x2, pVertices[Index2]);
            addPrim(OTPos, p_poly);
        }
    }
}

/**
 * Set up the GTE projection of a viewport and the view matrix of a camera:
 * the viewport's zoom and center, the frustum planes in view and world space,
 * and the camera's inverse and view transforms.
 *
 * @param pCamera  Camera to render from.
 * @param pVP  Viewport to render into.
 */
static inline void SetupProjection(SCamera *pCamera, SViewport *pVP)
{
    Uint32 opp;
    Uint32 adj;
    Uint32 hyp;

    pVP->Zoom = (((pVP->xR - pVP->xL) >> 1) << FRACBITS) / pVP->TanHalf * ONE / PixelAspectY;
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

    opp = (pVP->xR - pVP->xL) << (FRACBITS - 1);
    adj = pVP->Zoom * PixelAspectX;
    hyp = M3dMaths_SquareRoot0((opp >> FRACBITS) * (opp >> FRACBITS) + (adj >> FRACBITS) * (adj >> FRACBITS));
    FrustumNormals[2].vx = 0;
    FrustumNormals[2].vy = adj / hyp;
    FrustumNormals[2].vz = opp / hyp;
    FrustumNormals[2].pad = 0;
    FrustumNormals[3].vx = 0;
    FrustumNormals[3].vy = -FrustumNormals[2].vy;
    FrustumNormals[3].vz = FrustumNormals[2].vz;
    FrustumNormals[3].pad = 0;

    opp = (pVP->xR - pVP->xL) << (FRACBITS - 1);
    adj = pVP->Zoom * PixelAspectY;
    hyp = M3dMaths_SquareRoot0((opp >> FRACBITS) * (opp >> FRACBITS) + (adj >> FRACBITS) * (adj >> FRACBITS));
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
    FrustumNormals[6].vy = (adj * ONE) / hyp;
    FrustumNormals[6].vz = (opp * ONE) / hyp;
    FrustumNormals[6].pad = 0;
    FrustumNormals[7].vx = 0;
    FrustumNormals[7].vy = -FrustumNormals[6].vy;
    FrustumNormals[7].vz = FrustumNormals[6].vz;
    FrustumNormals[7].pad = 0;

    opp = (pVP->xR - pVP->xL) >> 1;
    adj = pVP->Zoom;
    hyp = M3dMaths_SquareRoot0(opp * opp + adj * adj);
    FrustumNormals[8].vx = (adj * ONE) / hyp;
    FrustumNormals[8].vy = 0;
    FrustumNormals[8].vz = (opp * ONE) / hyp;
    FrustumNormals[8].pad = 0;
    FrustumNormals[9].vx = -FrustumNormals[8].vx;
    FrustumNormals[9].vy = 0;
    FrustumNormals[9].vz = FrustumNormals[8].vz;
    FrustumNormals[9].pad = 0;

    gte_SetRotMatrix(&pCamera->Transform);
    for (Sint32 i = 0; i < 3; i++)
    {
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
    for (Sint32 i = 0; i < 3; i++)
    {
        pCamera->View.m[0][i] = pCamera->Inverse.m[0][i] * PixelAspectY >> FRACBITS;
        pCamera->View.m[1][i] = pCamera->Inverse.m[1][i] * PixelAspectX >> FRACBITS;
        pCamera->View.m[2][i] = pCamera->Inverse.m[2][i];
    }
}

/**
 * Prepare per-frame rendering state for a camera and viewport: the frame
 * counter, the draw area, the viewport zoom and frustum planes and matrices,
 * the GTE projection, the camera's view matrix, color pulsing
 * and texture wibble for the active regions, and the water plane.
 *
 * @param pCamera  Camera to render from.
 * @param pVP  Viewport to render into.
 * @param ot Ordering table receiving this frame's primitives.
 */
void M3d_RenderSetup(SCamera *pCamera, SViewport *pVP, Uint32 *ot)
{
    XblanksThen = XblanksNow;
    XblanksNow = Xblanks;
    if (XblanksThen != XblanksNow)
    {
        FrameNo++;
    }

    pCurrentCamera = pCamera;
    pCurrentViewport = pVP;
    pCurrentViewport->Yon = DpqMax;
    CurrentOrderingTable = ot;

    RECT Window;
    setRECT(&Window, 0, pDoubleBuffer->Draw.clip.y, Xres, Yres);
    DR_AREA *pClipArea = (DR_AREA *)pPoly;
    SetDrawArea(pClipArea, &Window);
    pPoly = (Uint32 *)(pClipArea + 1);
    addPrim(CurrentOrderingTable, pClipArea);

    SetupProjection(pCamera, pVP);

    M3d_PreprocessPulsingColours(EnvRegions[0]);
    M3d_PreprocessPulsingColours(EnvRegions[1]);
    M3d_PreprocessPulsingColours(CurrentObjFileRegion);
    M3d_PreprocessPulsingColours(CurrentItemsFileRegion);
    M3d_PreprocessWibblyTextures(CurrentObjFileRegion);
    M3d_PreprocessWibblyTextures(CurrentItemsFileRegion);
    WaterNormal.vx = -pCurrentCamera->Transform.m[1][0];
    WaterNormal.vy = -pCurrentCamera->Transform.m[1][1];
    WaterNormal.vz = -pCurrentCamera->Transform.m[1][2];
    WaterNormal.pad = (CurrentWaterLevel >> FRACBITS) - pCurrentCamera->Position.vy;
}

/**
 * Point the renderer at another camera within the current viewport, for a
 * model drawn over the frame.
 *
 * @param pCamera  Camera to render from.
 */
void M3d_RenderSetupCamera(SCamera *pCamera)
{
    SViewport *pVP = pCurrentViewport;

    pVP->Yon = DpqMax;
    pCurrentCamera = pCamera;
    SetupProjection(pCamera, pVP);
}

/**
 * Restore the viewport draw area, less the letterbox bars, and draw the
 * widescreen letterbox bars when widescreen is on.
 */
void M3d_RenderCleanup(void)
{
    RECT Window;
    setRECT(&Window,
            pCurrentViewport->xL,
            pCurrentViewport->yT + pDoubleBuffer->Draw.clip.y + M3d_Widescreen,
            pCurrentViewport->xR - pCurrentViewport->xL,
            pCurrentViewport->yB - pCurrentViewport->yT - 2 * M3d_Widescreen);
    DR_AREA *pClipArea = (DR_AREA *)pPoly;
    SetDrawArea(pClipArea, &Window);

    addPrim(&CurrentOrderingTable[OTSIZE - 1], pClipArea);
    pPoly = (Uint32 *)(pClipArea + 1);
    if (M3d_Widescreen != 0)
    {
        for (Sint32 i = 0; i < 2; i++)
        {
            POLY_F4 *p_polyF4 = (POLY_F4 *)pPoly;
            pPoly = (Uint32 *)(p_polyF4 + 1);

            // The bars are black.
            *(Uint32 *)&p_polyF4->r0 = 0;
            setPolyF4(p_polyF4);

            if (i != 0)
            {
                setXY4(p_polyF4, 0, 0, SCREENWIDTH, 0, 0, M3d_Widescreen, SCREENWIDTH, M3d_Widescreen);
            }
            else
            {
                setXY4(p_polyF4, 0, SCREENHEIGHT, SCREENWIDTH, SCREENHEIGHT, 0, SCREENHEIGHT - M3d_Widescreen, SCREENWIDTH, SCREENHEIGHT - M3d_Widescreen);
            }

            addPrim(&CurrentOrderingTable[OTSIZE - 1], p_polyF4);
        }
    }
}

/**
 * M3dAsm_ProcessPolys keeps the face flags selected by the high halfword
 * and forces on those set in the low halfword. The two shading bits
 * select dynamic lighting, the item's RGB, or both.
 */
enum {
    PreserveFaceFlags = 0xffff0000,
    ForceLighting = FACEFLAGS_LIT,
    ForceItemColor = FACEFLAGS_GOURAUD,
    PreserveLighting = ForceLighting << 16,
    PreserveItemColor = ForceItemColor << 16,
    PreserveTexture = FACEFLAGS_TEXTURED << 16,
    PreserveTextureWindow = FACEFLAGS_TILED << 16
};

/** Store the three color channels at bits 2, 13 and 24 for the GTE. */
#define PackItemColor(rgb) ((((rgb) & 0xff) << 2) | (((rgb) & 0xff00) << 5) | (((rgb) & 0xff0000) << 8))

/** Zoom at which the detail distance of a model holds as it is. */
enum { DEFZOOM = 191 };

/** Scale the model's detail distance to the active viewport zoom. */
#define ModelLodDistance(model) ((model)->zMax * pCurrentViewport->Zoom / DEFZOOM)

/**
 * For a negative starting limit the renderer measures distance in 1024ths
 * of DpqMax. It narrows the scaled limit before the multiplication.
 */
#define RelativeLodDistance(model) (-(((Sint16)ModelLodDistance(model) * DpqMax) >> 10))

/**
 * Render an item list, drawing each visible item through the model path or,
 * for articulated items, through RenderSuperItem.
 *
 * @param p  Head of the Item list to render.
 */
void M3d_Render(void *p)
{
    Item *pItem = (Item *)p;
    VECTOR Position;
    VECTOR PosnRelCam;
    MATRIX Transform;
    MATRIX WorldTransform;
    MATRIX TempMatrix;
    SModel *pModel;
    Uint32 GlobalFaceFlags;
    Uint16 yon;

    if (pItem == 0)
    {
        return;
    }

    gte_SetLightMatrix(&FrustumMatrix1);
    gte_SetColorMatrix(&FrustumMatrix2);
    gte_ldbkdir(FrustumNormals[0].pad >> 1, FrustumNormals[1].pad >> 1, 0);

    if (p != BaddyList)
    {
        M3dAsm_BoundingSpherePreprocessing(pItem, Camera_CurrentMikeCamera != 0 ? ITEMFLAGS_INACTIVE2 : ITEMFLAGS_INACTIVE);
    }
    else
    {
        M3dAsm_BoundingSpherePreprocessing(pItem, ITEMFLAGS_INACTIVE);
    }

    if (pItem == EnviroList)
    {
        M3d_PreprocessWibblyTextures(EnvRegions[0]);
        M3d_PreprocessWibblyTextures(EnvRegions[1]);
    }

    M3dScratch(Sint16, SCRATCH_DPQMIN) = DpqMin;
    M3dScratch(Sint16, SCRATCH_DPQSHIFT) = DpqShift;
    M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = M3d_OTPushback;
    M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = M3d_OTPushback2;
    M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = M3d_OTPushback3;
    M3dScratch(Uint16, SCRATCH_REFLECTED) = 0;
    M3dScratch(Uint32, SCRATCH_REFMAPCLUT) = RefMapClut;
    M3dScratch(Uint32, SCRATCH_REFMAPTPAGE) = RefMapTpage;
    M3dScratch(Uint32, SCRATCH_FADECOLOUR) = M3d_FadeColour;

    M3d_WireframeLast = M3d_WireframeMode;
    for (; pItem != 0; pItem = pItem->NextItem)
    {
        M3d_WireframeMode = M3d_WireframeLast;

        if ((pItem->Flags & ITEMFLAGS_CULL) != 0)
        {
            continue;
        }
        if (PSXRegion[pItem->Region].Usable == RegionEmpty)
        {
            continue;
        }

        GlobalFaceFlags = PreserveFaceFlags;
        if ((pItem->Flags & ITEMFLAGS_LIT) != 0)
        {
            if ((pItem->Flags & ITEMFLAGS_RGB) != 0)
            {
                GlobalFaceFlags = PreserveFaceFlags | ForceLighting | ForceItemColor;
            }
            else
            {
                GlobalFaceFlags = (PreserveFaceFlags & ~PreserveItemColor) | ForceLighting;
            }
        }
        else if ((pItem->Flags & ITEMFLAGS_RGB) != 0)
        {
            GlobalFaceFlags = (PreserveFaceFlags & ~PreserveLighting) | ForceItemColor;
            M3dScratch(Uint32, SCRATCH_TINT) = PackItemColor(pItem->RGB);
        }

        GlobalFaceFlags &= ~FACEFLAGS_RELATIVEUVS;
        GlobalFaceFlags |= PreserveTexture;
        GlobalFaceFlags |= PreserveTextureWindow;

        if ((pItem->Flags & ITEMFLAGS_TRN) != 0)
        {
            GlobalFaceFlags = (GlobalFaceFlags & ~FACEFLAGS_TRANSRATE) | FACEFLAGS_TRANSPARENT | (M3d_GetGameItem(pItem)->mTRN & FACEFLAGS_TRANSRATE);
        }

        M3dScratch(Uint32, SCRATCH_GLOBALFACEFLAGS) = GlobalFaceFlags;
        TestTheWater = (pItem->Flags & ITEMFLAGS_INWATER) != 0;

        if ((pItem->Flags & ITEMFLAGS_ISSUPER) != 0)
        {
            WaterNormal.pad = (CurrentWaterLevel >> FRACBITS) - pCurrentCamera->Position.vy;
            RenderSuperItem(pItem);

            if (TestTheWater != 0)
            {
                Sint32 tmp = pItem->Flags;
                Sint32 r;
                Sint32 g;
                Sint32 b;

                // Once more for the part below the surface, in the dark color of the water.
                pItem->Flags |= ITEMFLAGS_RGB;
                pItem->Flags &= ~ITEMFLAGS_LIT;
                if (GLevel == LEVEL_HANGAR)
                {
                    b = 10;
                    g = 13;
                    r = 8;
                }
                else
                {
                    b = 34;
                    g = 32;
                    r = 32;
                }

                pItem->RGB = (b << 16) | (g << 8) | r;
                WaterClipValue = WATER_CLIP_ABOVE;
                GlobalFaceFlags &= ~PreserveLighting;
                GlobalFaceFlags |= ForceItemColor;
                M3dScratch(Uint32, SCRATCH_TINT) = PackItemColor(pItem->RGB);
                M3dScratch(Uint32, SCRATCH_GLOBALFACEFLAGS) = GlobalFaceFlags;
                RenderSuperItem(pItem);
                WaterClipValue = WATER_CLIP_BELOW;
                pItem->Flags = tmp;
            }
        }
        else
        {
            pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
            if ((pModel->Flags & MODELFLAGS_INVISIBLE) == 0)
            {
                if ((pModel->Flags & MODELFLAGS_VIDEO) != 0)
                {
                    GModelVideoDisplayed = 1;
                }
                if ((pModel->Flags & MODELFLAGS_WIREFRAME) != 0)
                {
                    M3d_WireframeMode = WIREFRAME_JUST;
                }

                gte_SetRotMatrix(&pCurrentCamera->View);
                m3d_ZeroTransVector();

                PosnRelCam.vx = (pItem->Position.vx >> FRACBITS) - pCurrentCamera->Position.vx;
                PosnRelCam.vy = (pItem->Position.vy >> FRACBITS) - pCurrentCamera->Position.vy;
                PosnRelCam.vz = (pItem->Position.vz >> FRACBITS) - pCurrentCamera->Position.vz;
                gte_ldlv0(&PosnRelCam);
                gte_rtv0();
                gte_stlvnl(&Position);

                if (pModel->zMax < 0)
                {
                    // Follow the chain using relative limits, even if a later
                    // model switches to an absolute limit.
                    while (RelativeLodDistance(pModel) < Position.vz && pModel->NextLOD != SModel_NoNextLOD)
                    {
                        pModel = PSXRegion[pItem->Region].ppModels[pModel->NextLOD];
                    }

                    if (pModel->zMax < 0)
                    {
                        if (RelativeLodDistance(pModel) < Position.vz && pModel->NextLOD == SModel_NoNextLOD)
                        {
                            continue;
                        }
                    }
                    else if (ModelLodDistance(pModel) < Position.vz && pModel->NextLOD == SModel_NoNextLOD)
                    {
                        continue;
                    }
                }
                else
                {
                    while (ModelLodDistance(pModel) < Position.vz && pModel->NextLOD != SModel_NoNextLOD)
                    {
                        pModel = PSXRegion[pItem->Region].ppModels[pModel->NextLOD];
                    }
                    if (ModelLodDistance(pModel) < Position.vz && pModel->NextLOD == SModel_NoNextLOD)
                    {
                        continue;
                    }
                }

                if (pModel->NumVertices <= MaxFastVertices && (pModel->Flags & MODELFLAGS_ALWAYSFACING) == 0 &&
                    (pItem->Flags & (ITEMFLAGS_LIT | ITEMFLAGS_RGB | ITEMFLAGS_SCALED)) == 0 && Position.vz - (pModel->Radius >> FRACBITS) > pCurrentViewport->Yon / 10 &&
                    (pItem->Angles.vx | pItem->Angles.vy | pItem->Angles.vz) == 0)
                {
                    Fast = 1;
                }
                else
                {
                    Fast = 0;
                }

                if (pItem->Angles.vx != 0 || pItem->Angles.vy != 0 || pItem->Angles.vz != 0)
                {
                    if (M3d_RotateZXY != 0)
                    {
                        RotMatrixZXY(M3dMaths_GteAngles(pItem->Angles), &WorldTransform);
                    }
                    else
                    {
                        M3dMaths_RotMatrixYXZ(M3dMaths_GteAngles(pItem->Angles), &WorldTransform);
                    }
                    if ((pItem->Flags & ITEMFLAGS_SCALED) != 0)
                    {
                        M3dMaths_ScaleMatrix(pItem, &WorldTransform);
                    }
                    M3dMaths_MulRotMatrix(&WorldTransform, &Transform);
                    gte_SetRotMatrix(&Transform);
                }
                else
                {
                    M3dMaths_SetIdentityRotation(&WorldTransform);
                    if ((pItem->Flags & ITEMFLAGS_SCALED) != 0)
                    {
                        M3dMaths_ScaleMatrix(pItem, &WorldTransform);
                        M3dMaths_MulRotMatrix(&WorldTransform, &Transform);
                        gte_SetRotMatrix(&Transform);
                    }
                }

                pColourTable = PSXRegion[pItem->Region].pColourTable;

                if ((pModel->Flags & MODELFLAGS_LIT) != 0 || (pItem->Flags & ITEMFLAGS_LIT) != 0)
                {
                    if (pItem->Angles.vx != 0 || pItem->Angles.vy != 0 || pItem->Angles.vz != 0)
                    {
                        gte_MulMatrix0(&M3d_GetGameItem(pItem)->mpLight->LightMatrix[0][0], &WorldTransform, &TempMatrix);
                        gte_SetLightMatrix(&TempMatrix);
                    }
                    else
                    {
                        gte_SetLightMatrix(&M3d_GetGameItem(pItem)->mpLight->LightMatrix[0][0]);
                    }
                    gte_SetColorMatrix(&M3d_GetGameItem(pItem)->mpLight->ColorMatrix[0][0]);
                    M3dAsm_SetAmbient(M3d_GetGameItem(pItem)->mpLight->BackColor);
                    M3dAsm_GetDynamicLighting(pModel->Vertices + pModel->NumVertices, pModel->NumNormals);
                }

                yon = pCurrentViewport->Yon;
                if ((pItem->Flags & ITEMFLAGS_IGNOREDPQ) != 0)
                {
                    M3dScratch(Sint16, SCRATCH_DPQMIN) = SHRT_MAX;
                    M3dScratch(Uint16, SCRATCH_REFLECTED) = 0;
                    pCurrentViewport->Yon = SHRT_MAX;
                }

                if (Fast != 0)
                {
                    if (pItem->Frame != 0 || pItem->TintIndex != 0 || pItem->Anim != 0)
                    {
                        if (pItem->Frame != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = (Sint8)pItem->Frame * PUSHSCALE;
                        if (pItem->Anim != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = (Sint8)pItem->Anim * PUSHSCALE;
                        if (pItem->TintIndex != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = (Sint8)pItem->TintIndex * PUSHSCALE;
                        RenderModelFast(pModel, &PosnRelCam);
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = M3d_OTPushback;
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = M3d_OTPushback2;
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = M3d_OTPushback3;
                    }
                    else
                    {
                        RenderModelFast(pModel, &PosnRelCam);
                    }
                }
                else if (pItem->Angles.vx == 0 && pItem->Angles.vy == 0 && pItem->Angles.vz == 0 && (pItem->Flags & ITEMFLAGS_SCALED) == 0)
                {
                    if (pItem->Frame != 0 || pItem->TintIndex != 0 || pItem->Anim != 0)
                    {
                        if (pItem->Frame != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = (Sint8)pItem->Frame * PUSHSCALE;
                        if (pItem->Anim != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = (Sint8)pItem->Anim * PUSHSCALE;
                        if (pItem->TintIndex != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = (Sint8)pItem->TintIndex * PUSHSCALE;
                        RenderModelNonRotated(pModel, &PosnRelCam);
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = M3d_OTPushback;
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = M3d_OTPushback2;
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = M3d_OTPushback3;
                    }
                    else
                    {
                        RenderModelNonRotated(pModel, &PosnRelCam);
                    }
                }
                else
                {
                    gte_SetTransVector(&Position);
                    if (pItem->Frame != 0 || pItem->TintIndex != 0 || pItem->Anim != 0)
                    {
                        if (pItem->Frame != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = (Sint8)pItem->Frame * PUSHSCALE;
                        if (pItem->Anim != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = (Sint8)pItem->Anim * PUSHSCALE;
                        if (pItem->TintIndex != 0) M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = (Sint8)pItem->TintIndex * PUSHSCALE;
                        RenderModel(pModel);
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = M3d_OTPushback;
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = M3d_OTPushback2;
                        M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = M3d_OTPushback3;
                    }
                    else
                    {
                        RenderModel(pModel);
                    }
                }

                if ((pItem->Flags & ITEMFLAGS_IGNOREDPQ) != 0)
                {
                    M3dScratch(Sint16, SCRATCH_DPQMIN) = DpqMin;
                    M3dScratch(Uint16, SCRATCH_REFLECTED) = 0;
                    pCurrentViewport->Yon = yon;
                }
            }
        }
    }

    M3d_WireframeMode = M3d_WireframeLast;
}

static void RenderSuperItemShadow(Item *pItem);

/**
 * Render the articulated items of a list for the shadow picture: only their
 * models are drawn, without lighting.
 *
 * @param p  Head of the item list to render.
 */
void M3d_RenderSuperQuick(CItem *p)
{
    Item *pItem = (Item *)p;
    // None of these is used.
    VECTOR Position;
    VECTOR PosnRelCam;
    MATRIX Transform;
    MATRIX WorldTransform;
    MATRIX TempMatrix;

    if (pItem == 0)
    {
        return;
    }

    gte_SetLightMatrix(&FrustumMatrix1);
    gte_SetColorMatrix(&FrustumMatrix2);
    gte_ldbkdir(FrustumNormals[0].pad >> 1, FrustumNormals[1].pad >> 1, 0);

    M3dAsm_BoundingSpherePreprocessing(pItem, Camera_CurrentMikeCamera != 0 ? ITEMFLAGS_INACTIVE2 : ITEMFLAGS_INACTIVE);

    M3dScratch(Uint16, SCRATCH_REFLECTED) = 0;
    M3dScratch(Sint16, SCRATCH_DPQMIN) = DpqMin;
    M3dScratch(Sint16, SCRATCH_DPQSHIFT) = DpqShift;
    M3dScratch(Sint16, SCRATCH_OTPUSHBACK) = M3d_OTPushback;
    M3dScratch(Sint16, SCRATCH_OTPUSHBACK2) = M3d_OTPushback2;
    M3dScratch(Sint16, SCRATCH_OTPUSHBACK3) = M3d_OTPushback3;
    M3dScratch(Uint32, SCRATCH_REFMAPCLUT) = RefMapClut;
    M3dScratch(Uint32, SCRATCH_REFMAPTPAGE) = RefMapTpage;
    M3dScratch(Uint32, SCRATCH_FADECOLOUR) = M3d_FadeColour;

    for (; pItem != 0; pItem = pItem->NextItem)
    {
        if ((pItem->Flags & ITEMFLAGS_CULL) == 0)
        {
            TestTheWater = (pItem->Flags & ITEMFLAGS_INWATER) != 0;
            WaterNormal.pad = (CurrentWaterLevel >> FRACBITS) - pCurrentCamera->Position.vy;
            RenderSuperItemShadow(pItem);
        }
    }
    M3d_WireframeMode = M3d_WireframeLast;
}

/**
 * Render the models of one articulated item for the shadow picture, with its
 * animation transforms but without lighting.
 *
 * @param pItem Character item guaranteed valid by M3d_RenderSuperQuick.
 */
static void RenderSuperItemShadow(Item *pItem)
{
    CSuper &object = *M3d_GetSuper(pItem);
    Uint32 NumParts;
    VECTOR Position;
    SMatrix *pAnimTransform;
    MATRIX Transform; // not used
    MATRIX SuperTransform;
    MATRIX WorldTransform;
    MATRIX SuperLightTransform;
    Sint32 i;
    Sint32 Type;
    SModel *pModel;
    SModel **ppModels;
    Uint32 ItemFlags;
    SMatrix *pFirstTransform;

    ItemFlags = object.mFlags;
    if (PSXRegion[object.mRegion].Fastable == 0 || (ItemFlags & (ITEMFLAGS_LIT | ITEMFLAGS_RGB | ITEMFLAGS_TRN)) != 0)
    {
        Fast = 0;
    }
    else
    {
        Fast = 1;
    }

    /* Mirror the model for this draw, then restore the first column. */
    if ((object.mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0)
    {
        M3dScratch(Uint16, SCRATCH_REFLECTED) = 1;
        object.mTransform.m[0][0] = -object.mTransform.m[0][0];
        object.mTransform.m[1][0] = -object.mTransform.m[1][0];
        object.mTransform.m[2][0] = -object.mTransform.m[2][0];
    }
    else
    {
        M3dScratch(Uint16, SCRATCH_REFLECTED) = 0;
    }

    gte_SetRotMatrix(&pCurrentCamera->View);
    M3dMaths_MulRotMatrix(&object.mTransform, &SuperTransform);

    Position.vx = (object.mPos.vx >> FRACBITS) - pCurrentCamera->Position.vx;
    Position.vy = (object.mPos.vy >> FRACBITS) - pCurrentCamera->Position.vy;
    Position.vz = (object.mPos.vz >> FRACBITS) - pCurrentCamera->Position.vz;
    gte_ldlvl(&Position);
    gte_rtir();
    gte_stlvnl(&SuperTransform.t[0]);

    Dewibble = 0;

    ppModels = PSXRegion[object.mRegion].ppModels;
    NumParts = PSXRegion[object.mRegion].NumParts;
    if ((ItemFlags & ITEMFLAGS_POSED) != 0)
    {
        pAnimTransform = object.mpPoseBuffer;
    }
    else
    {
        pAnimTransform = Decomp_GetAnimTransform(&object);
    }
    pFirstTransform = pAnimTransform;

    SLight *light = object.mpLight;
    gte_MulMatrix0(&light->LightMatrix[0][0], &object.mTransform, &SuperLightTransform);

    Type = object.mEllipsoidRGB >> 24;
    Sint32 DoEllipsoids = Type & EllipsoidTextureMask;

    if (DoEllipsoids != 0)
    {
        // A best guess at what is left of choosing the texture of the
        // reflections.  Nothing uses the number any more.
        Sint32 Lookup = (Type - 1) & EllipsoidTextureMask;
        if (Lookup < 0)
        {
            Lookup = 0;
        }
    }

    // Stitching starts at the last projected vertex in RAM or scratchpad.
    FreeStitchVertex = Fast == 0 ? &ProjectedVertices[MAXVERTICES - 1] : &M3dScratch(SProjectedVertex, SCRATCH_STITCHVERTEX);
    pColourTable = PSXRegion[object.mRegion].pColourTable;

    for (i = 0; i < NumParts; i++, pAnimTransform++)
    {
        pModel = ppModels[i];
        SubObjectMasked = (object.mSubObjectDisplayMask & (1 << i)) != 0;
        if (object.mUseAnimOrder != 0)
        {
            pAnimTransform = pFirstTransform + object.mAnimOrder[i];
        }
        if ((pModel->Flags & MODELFLAGS_INVISIBLE) != 0)
        {
            SubObjectMasked = 1;
        }

        gte_MulMatrix0(&object.mTransform, pAnimTransform, &WorldTransform);

        // Never true: it was set to 0 above.
        if (Dewibble != 0)
        {
            M3dAsm_SetSuperTransformsDewibbled(&SuperTransform, &SuperLightTransform, pAnimTransform);
        }
        else
        {
            M3dAsm_SetSuperTransforms(&SuperTransform, &SuperLightTransform, pAnimTransform);
        }

        if ((Type & HideModel) == 0)
        {
            if (Fast != 0)
            {
                RenderModelInSuperFast(pModel);
            }
            else
            {
                RenderModelInSuper(pModel);
            }
        }
    }

    if ((object.mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0)
    {
        object.mTransform.m[0][0] = -object.mTransform.m[0][0];
        object.mTransform.m[1][0] = -object.mTransform.m[1][0];
        object.mTransform.m[2][0] = -object.mTransform.m[2][0];
    }
}

/**
 * Render a list of background Items, using the non-rotated path for items
 * whose angles are zero.
 *
 * @param p  Head of the Item list to render.
 */
void M3d_RenderBackground(void *p)
{
    Item *pItem = (Item *)p;
    VECTOR Position;   // not used
    VECTOR PosnRelCam; // not used
    MATRIX Transform;
    MATRIX WorldTransform;
    SModel *pModel;
    Uint32 GlobalFaceFlags;

    if (pItem != 0)
    {
        GlobalFaceFlags = PreserveFaceFlags;
        M3dScratch(Sint16, SCRATCH_DPQMIN) = SHRT_MAX;
        M3dScratch(Uint16, SCRATCH_REFLECTED) = 0;
        for (; pItem != 0; pItem = pItem->NextItem)
        {
            if (((pItem->Flags & (ITEMFLAGS_CULL | ITEMFLAGS_INACTIVE)) == 0) && (PSXRegion[pItem->Region].Usable != RegionEmpty))
            {
                M3dScratch(Uint32, SCRATCH_GLOBALFACEFLAGS) = GlobalFaceFlags;

                gte_SetRotMatrix(&pCurrentCamera->View);
                if (pItem->Angles.vx != 0 || pItem->Angles.vy != 0 || pItem->Angles.vz != 0)
                {
                    M3dMaths_RotMatrixYXZ(M3dMaths_GteAngles(pItem->Angles), &WorldTransform);
                    M3dMaths_MulRotMatrix(&WorldTransform, &Transform);
                    gte_SetRotMatrix(&Transform);
                }
                else
                {
                    M3dMaths_SetIdentityRotation(&WorldTransform);
                }

                pColourTable = PSXRegion[pItem->Region].pColourTable;
                pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];

                if (pItem->Angles.vx == 0 && pItem->Angles.vy == 0 && pItem->Angles.vz == 0)
                {
                    RenderBackgroundModelNonRotated(pModel);
                }
                else
                {
                    RenderBackgroundModel(pModel);
                }
            }
        }
        M3dScratch(Sint16, SCRATCH_DPQMIN) = DpqMin;
    }
}

/**
 * Render one articulated CSuper item with its animation transforms and
 * lighting.
 *
 * @param pItem Character item guaranteed valid by M3d_Render.
 */
void RenderSuperItem(Item *pItem)
{
    CSuper &object = *M3d_GetSuper(pItem);
    Uint32 NumParts;
    VECTOR Position;
    SMatrix *pAnimTransform;
    MATRIX Transform; // not used
    MATRIX SuperTransform;
    MATRIX WorldTransform;
    MATRIX SuperLightTransform;
    Sint32 i;
    Sint32 Type;
    SModel *pModel;
    SModel **ppModels;
    Uint32 ItemFlags;
    SMatrix *pFirstTransform;

    ItemFlags = object.mFlags;
    if (PSXRegion[object.mRegion].Fastable == 0 || (ItemFlags & (ITEMFLAGS_LIT | ITEMFLAGS_RGB | ITEMFLAGS_TRN)) != 0)
    {
        Fast = 0;
    }
    else
    {
        Fast = 1;
    }

    /* Mirror the model for this draw, then restore the first column. */
    if ((object.mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0)
    {
        M3dScratch(Uint16, SCRATCH_REFLECTED) = 1;
        object.mTransform.m[0][0] = -object.mTransform.m[0][0];
        object.mTransform.m[1][0] = -object.mTransform.m[1][0];
        object.mTransform.m[2][0] = -object.mTransform.m[2][0];
    }
    else
    {
        M3dScratch(Uint16, SCRATCH_REFLECTED) = 0;
    }

    gte_SetRotMatrix(&pCurrentCamera->View);
    M3dMaths_MulRotMatrix(&object.mTransform, &SuperTransform);

    Position.vx = (object.mPos.vx >> FRACBITS) - pCurrentCamera->Position.vx;
    Position.vy = (object.mPos.vy >> FRACBITS) - pCurrentCamera->Position.vy;
    Position.vz = (object.mPos.vz >> FRACBITS) - pCurrentCamera->Position.vz;
    gte_ldlvl(&Position);
    gte_rtir();
    gte_stlvnl(&SuperTransform.t[0]);

    if ((Sint16)SuperTransform.t[2] < DewibbleDistance)
    {
        Dewibble = 1;
        Position.vx = (object.mPos.vx >> 8) - (pCurrentCamera->Position.vx << 4);
        Position.vy = (object.mPos.vy >> 8) - (pCurrentCamera->Position.vy << 4);
        Position.vz = (object.mPos.vz >> 8) - (pCurrentCamera->Position.vz << 4);
        gte_ldlvl(&Position);
        gte_rtir();
        gte_stlvnl(&SuperTransform.t[0]);
    }
    else
    {
        Dewibble = 0;
    }

    ppModels = PSXRegion[object.mRegion].ppModels;
    NumParts = PSXRegion[object.mRegion].NumParts;
    if ((ItemFlags & ITEMFLAGS_POSED) != 0)
    {
        pAnimTransform = object.mpPoseBuffer;
    }
    else
    {
        pAnimTransform = Decomp_GetAnimTransform(&object);
    }
    pFirstTransform = pAnimTransform;

    SLight *light = object.mpLight;
    gte_MulMatrix0(&light->LightMatrix[0][0], &object.mTransform, &SuperLightTransform);

    Type = object.mEllipsoidRGB >> 24;
    if ((Type & EllipsoidTextureMask) != 0)
    {
        // A best guess at what is left of choosing the texture of the
        // reflections.  Nothing uses the number any more.
        Sint32 Lookup = (Type - 1) & EllipsoidTextureMask;
        if (Lookup < 0)
        {
            Lookup = 0;
        }
    }

    // Stitching starts at the last projected vertex in RAM or scratchpad.
    FreeStitchVertex = Fast == 0 ? &ProjectedVertices[MAXVERTICES - 1] : &M3dScratch(SProjectedVertex, SCRATCH_STITCHVERTEX);
    pColourTable = PSXRegion[object.mRegion].pColourTable;

    for (i = 0; i < NumParts; i++, pAnimTransform++)
    {
        pModel = ppModels[i];
        SubObjectMasked = (object.mSubObjectDisplayMask & (1 << i)) != 0;
        if (object.mUseAnimOrder != 0)
        {
            pAnimTransform = pFirstTransform + object.mAnimOrder[i];
        }
        if ((pModel->Flags & MODELFLAGS_INVISIBLE) != 0)
        {
            SubObjectMasked = 1;
        }

        gte_MulMatrix0(&object.mTransform, pAnimTransform, &WorldTransform);

        if (Dewibble != 0)
        {
            M3dAsm_SetSuperTransformsDewibbled(&SuperTransform, &SuperLightTransform, pAnimTransform);
        }
        else
        {
            M3dAsm_SetSuperTransforms(&SuperTransform, &SuperLightTransform, pAnimTransform);
        }

        if ((pModel->Flags & MODELFLAGS_LIT) != 0 || (ItemFlags & ITEMFLAGS_LIT) != 0)
        {
            gte_SetColorMatrix(&object.mpLight->ColorMatrix[0][0]);
            M3dAsm_SetAmbient(object.mpLight->BackColor);
            M3dAsm_GetDynamicLighting(pModel->Vertices + pModel->NumVertices, pModel->NumNormals);
        }

        if ((Type & HideModel) == 0)
        {
            if (Fast != 0)
            {
                RenderModelInSuperFast(pModel);
            }
            else
            {
                RenderModelInSuper(pModel);
            }
        }

        Sint32 DoEllipsoids = Type & EllipsoidTextureMask;
        Sint32 DoShadows = object.mShadowLights != 0;
        if (DoEllipsoids != 0 || DoShadows != 0)
        {
            gte_ldsv(&pAnimTransform->t[0]);
            M3dMaths_TransformLastVec((Uint16 *)&object.mTransform);
            gte_stlvnl(&WorldTransform.t[0]);
            WorldTransform.t[0] >>= 4;
            WorldTransform.t[1] >>= 4;
            WorldTransform.t[2] >>= 4;
            WorldTransform.t[0] += object.mPos.vx >> FRACBITS;
            WorldTransform.t[1] += object.mPos.vy >> FRACBITS;
            WorldTransform.t[2] += object.mPos.vz >> FRACBITS;
        }

        if (DoEllipsoids != 0 && (TestTheWater == 0 || WorldTransform.t[1] < (CurrentWaterLevel >> FRACBITS) - 40))
        {
            // A best guess at what is left of drawing the reflecting ellipsoid.
        }

        if (DoShadows != 0)
        {
            for (Sint32 s = 0; s < object.mShadowLights; s++)
            {
                if (SubObjectMasked == 0)
                {
                    // A best guess at what is left of drawing a shadow per light.
                }
            }
        }
    }

    if ((object.mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0)
    {
        object.mTransform.m[0][0] = -object.mTransform.m[0][0];
        object.mTransform.m[1][0] = -object.mTransform.m[1][0];
        object.mTransform.m[2][0] = -object.mTransform.m[2][0];
    }
}

// Each transform ANDs the vertex outcodes. Only flags common to every
// vertex can reject the whole model. The full format stores the flags in
// the low byte and their complement in the high byte.
enum { M3dOutcodeGteError = 1 << 6, M3dModelRejectMask = UCHAR_MAX & ~M3dOutcodeGteError };

// Fast transforms pack the edge flags into the projected X and Y halves.
// Subtracting the packed viewport bounds lets X borrow from Y at yB.
enum {
    M3dFastLeft = 1 << 13,
    M3dFastRight = 1 << 14,
    M3dFastTop = M3dFastLeft << 16,
    M3dFastBottom = M3dFastRight << 16,
    M3dFastScreenMask = M3dFastLeft | M3dFastRight | M3dFastTop | M3dFastBottom,
    M3dFastYon = 1 << 15 // Inverted sign bit of the 16-bit depth difference.
};

/**
 * Draw an item model through the standard path, using the GTE rotation and
 * translation already loaded by M3d_Render.
 *
 * The vertices are transformed and outcoded (and outcoded against the water
 * plane when TestTheWater is set); the model is not drawn if the combined
 * outcode has any of the rejection bits set.  Otherwise the GTE far color is set
 * from FarColor and the faces that follow the normals are drawn.  In wireframe
 * mode the faces are drawn as lines instead, or as well with WIREFRAME_TEXTURED.
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 */
void RenderModel(SModel *pModel)
{
    Uint32 Outcode;
    Uint32 *pFace;
    Uint32 Num;
    SVECTOR *pGeom;

    pGeom = pModel->Vertices;
    Num = pModel->NumVertices;
    Outcode = M3dAsm_TransformAndOutcodeItemVertices(pGeom, Num);

    if (TestTheWater)
    {
        M3dAsm_OutcodeVerticesInWater(Num, WaterClipValue);
    }

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    pFace = M3dFace_First(pGeom, pModel->NumNormals);

    gte_SetFarColor(FarColor.vx, FarColor.vy, FarColor.vz);

    if (M3d_WireframeMode != WIREFRAME_NONE) Wireframe_ProcessPolys(pFace, Num, M3dWireRed);
    if (M3d_WireframeMode != WIREFRAME_NONE && M3d_WireframeMode != WIREFRAME_TEXTURED) return;

    M3dAsm_ProcessPolys(pFace, pGeom, Num);
}

/**
 * Draw a small, unrotated item model through the fast path, which transforms
 * the vertices from the model's camera-relative position and does no water
 * test.
 *
 * Reject the model on a shared screen edge or Yon flag. For the remaining
 * models, set the GTE far color from FarColor. The wireframe needs the block
 * transform to fill ProjectedVertices with signed depths. WIREFRAME_TEXTURED
 * draws both the wireframe and the fast polygons.
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 * @param pPosnRelCam  Model position relative to the camera.
 */
void RenderModelFast(SModel *pModel, VECTOR *pPosnRelCam)
{
    Uint32 Outcode;
    Uint32 *pFace;
    Uint32 Num;
    Uint32 NumVerts;
    SVECTOR *pGeom;

    pGeom = pModel->Vertices;
    NumVerts = pModel->NumVertices;
    Outcode = M3dAsm_TransformAndOutcodeVerticesFast(pGeom, NumVerts, pPosnRelCam);

    pGeom += NumVerts;

    if ((Outcode & (M3dFastScreenMask | M3dFastYon)) != 0) return;

    Num = pModel->NumFaces;
    pFace = M3dFace_First(pGeom, pModel->NumNormals);

    gte_SetFarColor(FarColor.vx, FarColor.vy, FarColor.vz);

    if (M3d_WireframeMode != WIREFRAME_NONE)
    {
        M3dAsm_TransformAndOutcodeBlockVertices(pModel->Vertices, NumVerts, pPosnRelCam);
        Wireframe_ProcessPolys(pFace, Num, M3dWireGreen);
    }
    if (M3d_WireframeMode != WIREFRAME_NONE && M3d_WireframeMode != WIREFRAME_TEXTURED) return;

    M3dAsm_ProcessPolysFast(pFace, pGeom, Num);
}

/**
 * Draw a rotated background model, using the GTE rotation loaded by
 * M3d_RenderBackground.
 *
 * The vertices are transformed and outcoded through the background path, with
 * no water test and no far color; the model is not drawn if the combined
 * outcode has any of the rejection bits set.  In wireframe mode the faces are drawn
 * as lines instead, or as well with WIREFRAME_TEXTURED.
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 */
void RenderBackgroundModel(SModel *pModel)
{
    Uint32 Outcode;
    Uint32 *pFace;
    Uint32 Num;
    SVECTOR *pGeom;

    pGeom = pModel->Vertices;
    Num = pModel->NumVertices;
    Outcode = M3dAsm_TransformAndOutcodeBackgroundVertices(pGeom, Num);

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    pFace = M3dFace_First(pGeom, pModel->NumNormals);

    if (M3d_WireframeMode != WIREFRAME_NONE) Wireframe_ProcessPolys(pFace, Num, M3dWireGreen);
    if (M3d_WireframeMode != WIREFRAME_NONE && M3d_WireframeMode != WIREFRAME_TEXTURED) return;

    M3dAsm_ProcessPolys(pFace, pGeom, Num);
}

/**
 * Draw one part of an articulated model through the standard path, using the
 * part transforms loaded by RenderSuperItem or RenderSuperItemShadow. While a
 * shadow is being drawn, the faces are drawn in the shadow color.
 *
 * The vertices are transformed and outcoded (through the dewibbled transform
 * when Dewibble is set, and against the water plane when TestTheWater is set).
 * A part masked by SubObjectMasked, or whose combined outcode has any of the
 * rejection bits set, is not drawn.  In wireframe mode the faces are drawn as lines
 * instead, or as well with WIREFRAME_TEXTURED.
 *
 * @param pModel  Part model to draw: its vertices, normals and faces.
 */
void RenderModelInSuper(SModel *pModel)
{
    Uint32 Outcode;
    Uint32 *pFace;
    Uint32 Num;
    SVECTOR *pGeom;

    pGeom = pModel->Vertices;
    Num = pModel->NumVertices;

    if (Dewibble)
    {
        Outcode = M3dAsm_TransformAndOutcodeSuperVerticesDewibbled(pGeom, Num);
    }
    else
    {
        Outcode = M3dAsm_TransformAndOutcodeSuperVertices(pGeom, Num);
    }

    if (TestTheWater)
    {
        M3dAsm_OutcodeVerticesInWater(Num, WaterClipValue);
    }

    pGeom += Num;

    if (SubObjectMasked) return;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    pFace = M3dFace_First(pGeom, pModel->NumNormals);

    if (M3d_WireframeMode != WIREFRAME_NONE) Wireframe_ProcessPolys(pFace, Num, M3dWirePurple);
    if (M3d_WireframeMode != WIREFRAME_NONE && M3d_WireframeMode != WIREFRAME_TEXTURED) return;

    if (Patch_Black)
    {
        Black_ProcessPolys(pFace, Num, M3dWirePurple);
    }
    else
    {
        M3dAsm_ProcessPolys(pFace, pGeom, Num);
    }
}

/**
 * Draw one part of an articulated model through the fast path, with no water
 * test and no wireframe. While a shadow is being drawn, the faces are drawn in
 * the shadow color.
 *
 * Both fast transforms return only the common screen-edge flags here.
 * Skip masked parts and parts wholly outside one edge. The fast polygon
 * renderer checks depth per face.
 *
 * @param pModel  Part model to draw: its vertices, normals and faces.
 */
void RenderModelInSuperFast(SModel *pModel)
{
    Uint32 Outcode;
    Uint32 *pFace;
    Uint32 Num;
    SVECTOR *pGeom;

    pGeom = pModel->Vertices;
    Num = pModel->NumVertices;

    if (Dewibble)
    {
        Outcode = M3dAsm_TransformAndOutcodeSuperVerticesFastDewibbled(pGeom, Num);
    }
    else
    {
        Outcode = M3dAsm_TransformAndOutcodeSuperVerticesFast(pGeom, Num);
    }

    pGeom += Num;

    if (SubObjectMasked) return;

    if ((Outcode & M3dFastScreenMask) != 0) return;

    Num = pModel->NumFaces;
    pFace = M3dFace_First(pGeom, pModel->NumNormals);

    if (Patch_Black)
    {
        Black_ProcessPolys(pFace, Num, M3dWirePurple);
    }
    else
    {
        M3dAsm_ProcessPolysFast(pFace, pGeom, Num);
    }
}

/**
 * Draw an unrotated, unscaled item model like RenderModel, but transforming
 * the vertices through the block path from the model's camera-relative
 * position.
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 * @param pPosnRelCam  Model position relative to the camera.
 */
void RenderModelNonRotated(SModel *pModel, VECTOR *pPosnRelCam)
{
    Uint32 Outcode;
    Uint32 *pFace;
    Uint32 Num;
    SVECTOR *pGeom;

    RenderModelFlags = 0;
    pGeom = pModel->Vertices;
    Num = pModel->NumVertices;
    Outcode = M3dAsm_TransformAndOutcodeBlockVertices(pGeom, Num, pPosnRelCam);

    if (TestTheWater)
    {
        M3dAsm_OutcodeVerticesInWater(Num, WaterClipValue);
    }

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    pFace = M3dFace_First(pGeom, pModel->NumNormals);

    gte_SetFarColor(FarColor.vx, FarColor.vy, FarColor.vz);

    if (M3d_WireframeMode != WIREFRAME_NONE) Wireframe_ProcessPolys(pFace, Num, M3dWireYellow);
    if (M3d_WireframeMode != WIREFRAME_NONE && M3d_WireframeMode != WIREFRAME_TEXTURED) return;

    M3dAsm_ProcessPolys(pFace, pGeom, Num);
}

/**
 * Draw an unrotated background model; the same as RenderBackgroundModel apart
 * from the wireframe color.
 *
 * @param pModel  Model to draw: its vertices, normals and faces.
 */
void RenderBackgroundModelNonRotated(SModel *pModel)
{
    Uint32 Outcode;
    Uint32 *pFace;
    Uint32 Num;
    SVECTOR *pGeom;

    pGeom = pModel->Vertices;
    Num = pModel->NumVertices;
    Outcode = M3dAsm_TransformAndOutcodeBackgroundVertices(pGeom, Num);

    pGeom += Num;

    if ((Outcode & M3dModelRejectMask) != 0) return;

    Num = pModel->NumFaces;
    pFace = M3dFace_First(pGeom, pModel->NumNormals);

    if (M3d_WireframeMode != WIREFRAME_NONE) Wireframe_ProcessPolys(pFace, Num, M3dWireDarkRed);
    if (M3d_WireframeMode != WIREFRAME_NONE && M3d_WireframeMode != WIREFRAME_TEXTURED) return;

    M3dAsm_ProcessPolys(pFace, pGeom, Num);
}

/**
 * Rebuild an articulated item's mTransform, the rotation and whole-unit
 * translation used to draw its model.
 *
 * When EXTRAFLAGS_USEMATRIX is set the item is a CBruce and the rotation is
 * its precomputed mRotationMatrix with the second column negated; otherwise
 * the rotation comes from the YXZ Euler angles in mAngles. ITEMFLAGS_SCALED
 * enables per-axis scaling. The translation uses whole units from mPos.
 *
 * @param pSuper  Articulated item whose mTransform is rebuilt.
 */
void M3d_BuildTransform(CSuper *pSuper)
{
    if ((pSuper->mExtraFlags & CSuper::EXTRAFLAGS_USEMATRIX) != 0)
    {
        M3dMaths_CopyMat((Uint16 *)&((CBruce *)pSuper)->mRotationMatrix, (Uint16 *)&pSuper->mTransform);
        pSuper->mTransform.m[0][1] = -pSuper->mTransform.m[0][1];
        pSuper->mTransform.m[1][1] = -pSuper->mTransform.m[1][1];
        pSuper->mTransform.m[2][1] = -pSuper->mTransform.m[2][1];
    }
    else
    {
        M3dMaths_RotMatrixYXZ(M3dMaths_GteAngles(pSuper->mAngles), &pSuper->mTransform);
    }

    if ((pSuper->mFlags & ITEMFLAGS_SCALED) != 0)
    {
        M3dMaths_ScaleMatrix(M3d_GetItem(pSuper), &pSuper->mTransform);
    }

    pSuper->mTransform.t[0] = pSuper->mPos.vx >> FRACBITS;
    pSuper->mTransform.t[1] = pSuper->mPos.vy >> FRACBITS;
    pSuper->mTransform.t[2] = pSuper->mPos.vz >> FRACBITS;
}

/** Four phase bits select evenly spaced offsets into one wibble cycle. */
enum { WibblePhaseBits = 4, WibblePhaseCount = 1 << WibblePhaseBits };
static const Uint32 WibblePhaseStep = WibbleSamplesPerCycle / WibblePhaseCount;

/**
 * Return a vertex's texture-wibble offset for its U coordinate at the current
 * BasePhase.  The upper nibble of uAmpPhase selects the amplitude row of
 * WibbleTables. The lower nibble selects one of 16 phase offsets. An amplitude
 * of zero gives no offset.
 *
 * @param pTexWibVertInfo  Vertex wibble amplitude and phase.
 * @return Signed U-coordinate offset from the selected wibble table.
 */
Sint32 uWibble(STexWibVertInfo *pTexWibVertInfo)
{
    Sint16 *pWibbleTable;
    Sint32 Amplitude = pTexWibVertInfo->uAmpPhase >> WibblePhaseBits;
    Sint32 Phase = pTexWibVertInfo->uAmpPhase & (WibblePhaseCount - 1);
    Sint32 Index;

    if (Amplitude != 0)
    {
        Index = (BasePhase + Phase * WibblePhaseStep) & (WibbleSamplesPerCycle - 1);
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
 * @param pTexWibVertInfo  Vertex wibble amplitude and phase.
 * @return Signed V-coordinate offset from the selected wibble table.
 */
Sint32 vWibble(STexWibVertInfo *pTexWibVertInfo)
{
    Sint16 *pWibbleTable;
    Sint32 Amplitude = pTexWibVertInfo->vAmpPhase >> WibblePhaseBits;
    Sint32 Phase = pTexWibVertInfo->vAmpPhase & (WibblePhaseCount - 1);
    Sint32 Index;

    if (Amplitude != 0)
    {
        Index = (BasePhase + Phase * WibblePhaseStep) & (WibbleSamplesPerCycle - 1);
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
 * @param Region  PSX region index, or NoPSXRegion or NoRegion.
 */
void M3d_PreprocessWibblyTextures(Sint32 Region)
{
    // UV coordinates carry eight fractional bits until the final write.
    enum { FractionBits = 8, TexelMask = UCHAR_MAX << FractionBits, WrapBit = (UCHAR_MAX + 1) << FractionBits, MaxTileShifts = 16 };

    Uint32 *pData;
    Uint32 *pPSX;
    Uint32 *pFace;
    STexWibItemInfo *pTexWibItemInfo;
    STexWibFaceInfo *pTexWibFaceInfo;
    Item *pItem;
    SModel *pModel;
    Sint32 NumFaces;
    Sint32 i;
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
    Sint32 Count;

    if (Region == NoRegion || Region == NoPSXRegion)
    {
        return;
    }

    pData = PSXRegion[Region].pTexWibData;
    if (pData == 0)
    {
        return;
    }

    pPSX = PSXRegion[Region].pPSX;
    while (*pData != 0)
    {
        pTexWibItemInfo = (STexWibItemInfo *)pData;
        pItem = (Item *)((Uint8 *)pPSX + pTexWibItemInfo->ItemOffset);
        pTexWibFaceInfo = (STexWibFaceInfo *)(pTexWibItemInfo + 1);
        NumFaces = pTexWibItemInfo->NumFaces;

        if ((pItem->Flags & ITEMFLAGS_CULL) != 0)
        {
            pData = (Uint32 *)(pTexWibFaceInfo + NumFaces);
            continue;
        }

        pModel = PSXRegion[pItem->Region].ppModels[pItem->Model];
        pFace = (Uint32 *)(pModel->Vertices + pModel->NumVertices + pModel->NumNormals);

        uScroll = (Sint32)(XblanksNow * pTexWibItemInfo->uVel) >> 4;
        vScroll = (Sint32)(XblanksNow * pTexWibItemInfo->vVel) >> 4;
        BasePhase = (Sint32)(XblanksNow * pTexWibItemInfo->Frequency) >> 10;
        Sint32 ZeroUAmplitudes = pTexWibItemInfo->ZeroUAmplitudes;
        Sint32 ZeroVAmplitudes = pTexWibItemInfo->ZeroVAmplitudes;

        for (i = 0; i < NumFaces; i++, pFace += FACELEN(*pFace), pTexWibFaceInfo++)
        {
            // The window masks use five bits per axis in units of eight texels.
            TileWidth = ((-(pFace[CFACE_TEXWIN] & 0x001F) << 3) & UCHAR_MAX) << FractionBits;
            TileHeight = ((-(pFace[CFACE_TEXWIN] & 0x03E0) >> 2) & UCHAR_MAX) << FractionBits;

            u0 = pTexWibFaceInfo->p0.u << FractionBits;
            v0 = pTexWibFaceInfo->p0.v << FractionBits;
            u1 = pTexWibFaceInfo->p1.u << FractionBits;
            v1 = pTexWibFaceInfo->p1.v << FractionBits;
            u2 = pTexWibFaceInfo->p2.u << FractionBits;
            v2 = pTexWibFaceInfo->p2.v << FractionBits;
            u3 = pTexWibFaceInfo->p3.u << FractionBits;
            v3 = pTexWibFaceInfo->p3.v << FractionBits;

            if (uScroll != 0)
            {
                u0 += uScroll;
                u1 += uScroll;
                u2 += uScroll;
                u3 += uScroll;
            }

            if (vScroll != 0)
            {
                v0 += vScroll;
                v1 += vScroll;
                v2 += vScroll;
                v3 += vScroll;
            }

            if (ZeroUAmplitudes == 0)
            {
                u0 += uWibble(&pTexWibFaceInfo->p0);
                u1 += uWibble(&pTexWibFaceInfo->p1);
                u2 += uWibble(&pTexWibFaceInfo->p2);
                u3 += uWibble(&pTexWibFaceInfo->p3);
            }

            if (ZeroVAmplitudes == 0)
            {
                v0 += vWibble(&pTexWibFaceInfo->p0);
                v1 += vWibble(&pTexWibFaceInfo->p1);
                v2 += vWibble(&pTexWibFaceInfo->p2);
                v3 += vWibble(&pTexWibFaceInfo->p3);
            }

            And = u0 & u1 & u2 & u3;
            Or = u0 | u1 | u2 | u3;
            Count = 0;
            while (((And ^ Or) & WrapBit) != 0 && Count < MaxTileShifts)
            {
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
            while (((And ^ Or) & WrapBit) != 0 && Count < MaxTileShifts)
            {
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
            *(Uint16 *)&pFace[CFACE_UV0CLUT] = u0 | (v0 << 8);
            *(Uint16 *)&pFace[CFACE_UV1TPAGE] = u1 | (v1 << 8);
            pFace[CFACE_UV23] = u2 | (v2 << 8) | (u3 << 16) | (v3 << 24);
        }

        pData = (Uint32 *)pTexWibFaceInfo;
    }
}

/**
 * Advance every pulsing color in a region by the vertical blanks since the
 * last frame, and write each one's color, interpolated between its current
 * and next keyframes, into the region's color table.
 *
 * @param Region  PSX region index, or NoPSXRegion or NoRegion.
 */
void M3d_PreprocessPulsingColours(Sint32 Region)
{
    Uint32 *pData;
    Uint32 *pEnd;
    Uint32 dt;
    Uint32 ListLen;
    Uint32 ListPos;
    Uint32 OldListPos;
    Sint32 t;
    Sint32 rgb0[3];
    Sint32 drgb[3];
    SRGBI *RGBs;
    SColourPulseInfo *pColourPulseInfo;

    if (Region == NoRegion || Region == NoPSXRegion)
    {
        return;
    }

    pData = PSXRegion[Region].pColourPulseData;
    if (pData == 0)
    {
        return;
    }

    pEnd = (Uint32 *)((Uint8 *)pData + pData[-1]);
    pColourTable = PSXRegion[Region].pColourTable;
    if (XblanksNow < XblanksThen)
    {
        dt = 1;
    }
    else
    {
        dt = XblanksNow - XblanksThen;
    }

    while (pData < pEnd)
    {
        pColourPulseInfo = (SColourPulseInfo *)pData;
        RGBs = pColourPulseInfo->RGBs;
        ListLen = pColourPulseInfo->ListLen;
        ListPos = pColourPulseInfo->ListPos;
        t = pColourPulseInfo->t;

        t += dt;
        while (t >= RGBs[ListPos].Interval)
        {
            t -= RGBs[ListPos].Interval;
            ListPos++;
            if (ListPos == ListLen)
            {
                ListPos = 0;
            }
        }

        pColourPulseInfo->ListPos = ListPos;
        pColourPulseInfo->t = t;

        rgb0[0] = RGBs[ListPos].r << 4;
        rgb0[1] = RGBs[ListPos].g << 4;
        rgb0[2] = RGBs[ListPos].b << 4;

        OldListPos = ListPos;
        ListPos++;
        if (ListPos == ListLen)
        {
            ListPos = 0;
        }

        drgb[0] = (RGBs[ListPos].r << 4) - rgb0[0];
        drgb[1] = (RGBs[ListPos].g << 4) - rgb0[1];
        drgb[2] = (RGBs[ListPos].b << 4) - rgb0[2];

        m3d_ldrgb(0);
        gte_lddp((t << FRACBITS) / RGBs[OldListPos].Interval);
        gte_ldlvnl(&rgb0[0]);
        gte_ldlvl(&drgb[0]);
        gte_gpl12();
        gte_strgb(&pColourTable[pColourPulseInfo->VertexColourIndex]);

        // The structure has room for the first color only.
        pData = (Uint32 *)(pColourPulseInfo + 1) + ListLen - 1;
    }
}
