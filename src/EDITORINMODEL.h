#ifndef EDITORINMODEL_INC_H
#define EDITORINMODEL_INC_H

#include "TYPES.h"
#include "globals.h"
#include "SMODEL.h"

/**
 * Side an upright face looks to, in the cells of the park. Its lowest bit is set for a face
 * that looks along Z, and the other bit for one that looks to the larger numbers.
 */
enum FaceSide
{
    NoSide = -1,
    SideLowX = 0,
    SideLowZ = 1,
    SideHighX = 2,
    SideHighZ = 3,
    SideAlongZ = 1,
    SideHigh = 2,
    SideMask = 3
};

/**
 * One source face with its original indices, corner positions and plane
 * orientation. The output size counts bytes in the generated model.
 */
struct ModelFace
{
    char vertexNumber[4];
    SVector verts[5];
    /** A FaceSide. */
    Sint8 orientation;
    char numVerts;
    Uint8 outputSize;
    ModelFace *next;
};

struct RailInfo;

/** One source model available to the level editor (68 bytes). */
struct EditorInModel : CClass {
    ModelFace *Faces;
    SModel *mModel;
    Uint8 mIndex;
    Sint32 w;
    Sint32 h;
    Sint32 l;
    Sint32 xleft;
    Sint32 xright;
    Sint32 ztop;
    Sint32 zbottom;
    Sint32 yoff;
    Sint32 railXOff;
    Sint32 railYOff;
    Sint32 railZOff;
    RailInfo *railInfo;
    Uint8 flags;

    /** Entry of the preallocated source-face pool that was given out last. */
    static ModelFace *pPolyBufEntry;
    /** End of the preallocated source-face pool. */
    static ModelFace *pMaxBufEntry;
    /** Whether source faces come from the preallocated polygon pool. */
    static bool GameBuild;
    /** Prepares the source-face pool for editor or in-game output. */
    static void InitPolyBuf(bool game_build);
    /** Returns one source face from the pool or the heap. */
    static ModelFace *NewModelFace(void);
    /** Make an empty source model. */
    EditorInModel();
    /** Throw its faces and rails away. */
    ~EditorInModel();
    /** Throw its faces and rails away. */
    void KillModelInfo(void);
    /** Take in the model of a piece: its size, its faces and an empty set of rails. */
    void SetData(SModel *pModel, Sint32 model_index);
    /** Make the faces that can be see-through so, or solid. */
    void SetTransparency(bool on);
};

#endif // EDITORINMODEL_INC_H
