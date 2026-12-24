/*
 * Hand-written M3dAsm assembly routines used by the renderer and collision
 * code.  The routines with C linkage are declared in M3DASM_FLAT.h.
 */
#ifndef THPS2_M3DASM_H
#define THPS2_M3DASM_H

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "globals.h"
#include "SMODEL.h"

struct SClipLineBuf;
struct SLineInfo;
struct SProjectedVertex;

#include "M3DASM_FLAT.h"

/** Clip a line through the M3D scratch workspace. */
Sint32 M3dAsm_ClipLine(SClipLineBuf *buffer);

/** Load the current GTE background colour. */
void M3dAsm_SetAmbient(Sint32 *backColor);

/** Light a run of model normals with the current GTE state. */
void M3dAsm_GetDynamicLighting(SVECTOR *normals, Sint32 normalCount);

/** Build reflection-map coordinates for a model. */
void M3dAsm_GetReflectionMapping(
    MATRIX *matrix, long *position, Uint32 *model);

/** Prepare one item for a line-collision query. */
void M3dAsm_LineColijPreprocessItems(
    Item *item, Sint32 dummy, SLineInfo *info, Uint16 inquiry);

/** Prepare a zoned item list for a line-collision query. */
void M3dAsm_LineColijPreprocessItemsZoned(
    Item **items, Sint32 dummy, SLineInfo *info, Uint16 inquiry);

/** Transform and outcode a model's line-collision vertices. */
Uint16 M3dAsm_LineColijProcessVertices(
    SModel *model, SProjectedVertex *vertices,
    Sint32 length, VECTOR *relativeStart);

/** Test a model's faces against the prepared collision line. */
void M3dAsm_LineColijProcessFaces(
    SModel *model, SProjectedVertex *vertices,
    SLineInfo *info, Item *item);

/** Load one packed animation transform into the GTE. */
void M3dAsm_NewSetRotTransMatrix(SMatrix *matrix);

/** Process a model's projected face packets. */
void M3dAsm_ProcessPolys(
    Uint32 *faces, SVECTOR *normals, Sint32 faceCount);

/** Process the fast-path projected face packets. */
void M3dAsm_ProcessPolysFast(
    Uint32 *faces, SVECTOR *normals, Sint32 faceCount);

/** Load an articulated-model transform into the GTE. */
void M3dAsm_SetSuperTransforms(
    MATRIX *superTransform, MATRIX *superLightTransform,
    SMatrix *animTransform);

/** Load a dewibbled articulated-model transform into the GTE. */
void M3dAsm_SetSuperTransformsDewibbled(
    MATRIX *superTransform, MATRIX *superLightTransform,
    SMatrix *animTransform);

/** Load a fixed-point scene translation into the GTE. */
void M3dAsm_SetTransVector(Vector *translation);

/** Transform and outcode background vertices. */
Uint32 M3dAsm_TransformAndOutcodeBackgroundVertices(
    SVECTOR *vertices, Sint32 count);

/** Transform and outcode a translated block of vertices. */
Uint32 M3dAsm_TransformAndOutcodeBlockVertices(
    SVECTOR *vertices, Sint32 count, VECTOR *translation);

/** Transform and outcode an item's vertices. */
Uint32 M3dAsm_TransformAndOutcodeItemVertices(
    SVECTOR *vertices, Sint32 count);

/** Transform and outcode articulated-model vertices. */
Uint32 M3dAsm_TransformAndOutcodeSuperVertices(
    SVECTOR *vertices, Sint32 count);

/** Transform and outcode dewibbled articulated-model vertices. */
Uint32 M3dAsm_TransformAndOutcodeSuperVerticesDewibbled(
    SVECTOR *vertices, Sint32 count);

/** Transform and outcode articulated-model vertices through the fast path. */
Uint32 M3dAsm_TransformAndOutcodeSuperVerticesFast(
    SVECTOR *vertices, Sint32 count);

/** Transform and outcode dewibbled vertices through the fast path. */
Uint32 M3dAsm_TransformAndOutcodeSuperVerticesFastDewibbled(
    SVECTOR *vertices, Sint32 count);

/** Transform and outcode translated vertices through the fast path. */
Uint32 M3dAsm_TransformAndOutcodeVerticesFast(
    SVECTOR *vertices, Sint32 count, VECTOR *translation);

/** Transform a packed vector through animation and model matrices. */
void M3dAsm_TransformTwice(
    SVector *vector, SMatrix *first, MATRIX *second);

#endif // THPS2_M3DASM_H
