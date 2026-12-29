/*
 * Hand-written assembly routines used by the renderer and collision
 * code. The routines with C linkage are declared in M3DASM_FLAT.h.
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

/**
 * Project a line onto the screen and clip it to the view. Return its depth for
 * the ordering table, or -1 when nothing of it can be seen.
 */
Sint32 M3dAsm_ClipLine(SClipLineBuf *pBuf);

/** Set the light that reaches every surface. */
void M3dAsm_SetAmbient(Sint32 *pColour);

/** Light the normals of a model and store the light with its vertices. */
void M3dAsm_GetDynamicLighting(SVECTOR *pNormals, Sint32 NumNormals);

/** Work out where a shiny model mirrors its surroundings. */
void M3dAsm_GetReflectionMapping(
    MATRIX *pTfm, long *pCameraPos, Uint32 *pModel);

/** Mark the items of a list that a line cannot hit. The routine does not read foo. */
void M3dAsm_LineColijPreprocessItems(
    Item *pItem, Sint32 foo, SLineInfo *pInfo, Uint16 Inquiry);

/** Mark the items of a zone that a line cannot hit. The routine does not read foo. */
void M3dAsm_LineColijPreprocessItemsZoned(
    Item **ppItem, Sint32 foo, SLineInfo *pInfo, Uint16 Inquiry);

/** Transform the vertices of a model to the line; return their outcodes ANDed. */
Uint16 M3dAsm_LineColijProcessVertices(
    SModel *pModel, SProjectedVertex *pTfmdVertices,
    Sint32 Length, VECTOR *pPosnRelStart);

/** Find the nearest face of a model that a line hits. */
void M3dAsm_LineColijProcessFaces(
    SModel *pModel, SProjectedVertex *pVertices,
    SLineInfo *pInfo, Item *pItem);

/** Load the matrix of an animation frame into the GTE. */
void M3dAsm_NewSetRotTransMatrix(SMatrix *pTransform);

/** Draw the faces of a model whose vertices have been transformed. */
void M3dAsm_ProcessPolys(
    Uint32 *pFace, SVECTOR *Normals, Sint32 NumFaces);

/** Draw the faces of a model that is far away. */
void M3dAsm_ProcessPolysFast(
    Uint32 *pFace, SVECTOR *Normals, Sint32 NumFaces);

/** Load the matrices for one part of an articulated model. */
void M3dAsm_SetSuperTransforms(
    MATRIX *CinvM, MATRIX *LM,
    SMatrix *A);

/** The same with the fraction bits of the position, so that small parts do not shake. */
void M3dAsm_SetSuperTransformsDewibbled(
    MATRIX *CinvM, MATRIX *LM,
    SMatrix *A);

/** Load a translation with 12 fraction bits into the GTE. */
void M3dAsm_SetTransVector(Vector *pV);

/**
 * Transform the vertices of a background. Like the routines below, it returns
 * the outcodes of all vertices ANDed together.
 */
Uint32 M3dAsm_TransformAndOutcodeBackgroundVertices(
    SVECTOR *pIn, Sint32 NumVerts);

/** Transform the vertices of an item that is not turned. */
Uint32 M3dAsm_TransformAndOutcodeBlockVertices(
    SVECTOR *pIn, Sint32 NumVerts, VECTOR *pPosnRelCam);

/** Transform the vertices of an item. */
Uint32 M3dAsm_TransformAndOutcodeItemVertices(
    SVECTOR *pIn, Sint32 NumVerts);

/** Transform the vertices of one part of an articulated model. */
Uint32 M3dAsm_TransformAndOutcodeSuperVertices(
    SVECTOR *pIn, Sint32 NumVerts);

/** The same for a part that would shake without its fraction bits. */
Uint32 M3dAsm_TransformAndOutcodeSuperVerticesDewibbled(
    SVECTOR *pIn, Sint32 NumVerts);

/** Transform the vertices of a part of a model that is far away. */
Uint32 M3dAsm_TransformAndOutcodeSuperVerticesFast(
    SVECTOR *pIn, Sint32 NumVerts);

/** The same for a part that would shake without its fraction bits. */
Uint32 M3dAsm_TransformAndOutcodeSuperVerticesFastDewibbled(
    SVECTOR *pIn, Sint32 NumVerts);

/** Transform the vertices of an item that is far away and not turned. */
Uint32 M3dAsm_TransformAndOutcodeVerticesFast(
    SVECTOR *pIn, Sint32 NumVerts, VECTOR *pPosnRelCam);

/** Transform a vector by the matrix of an animation frame, then by the model's. */
void M3dAsm_TransformTwice(
    SVector *pV, SMatrix *pM1, MATRIX *pM2);

#endif // THPS2_M3DASM_H
