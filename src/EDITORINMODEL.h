#ifndef EDITORINMODEL_INC_H
#define EDITORINMODEL_INC_H

#include "TYPES.h"
#include "globals.h"
#include "SMODEL.h"

/**
 * One source face with its original indices, corner positions and plane
 * orientation. The output size counts bytes in the generated model.
 */
struct ModelFace
{
    char vertexNumber[4];
    SVector verts[5];
    s8 orientation;
    char numVerts;
    u8 outputSize;
    ModelFace *next;
};

struct RailInfo;

/** One source model available to the level editor (68 bytes). */
struct EditorInModel : CClass {
    ModelFace *Faces;
    SModel *mModel;
    u8 mIndex;
    s32 w;
    s32 h;
    s32 l;
    s32 xleft;
    s32 xright;
    s32 ztop;
    s32 zbottom;
    s32 yoff;
    s32 railXOff;
    s32 railYOff;
    s32 railZOff;
    RailInfo *railInfo;
    u8 flags;

    /** Most recently issued entry in the preallocated source-face pool. */
    static ModelFace *pPolyBufEntry;
    /** End of the preallocated source-face pool. */
    static ModelFace *pMaxBufEntry;
    /** Whether source faces come from the preallocated polygon pool. */
    static bool GameBuild;
    /** Prepares the source-face pool for editor or in-game output. */
    static void InitPolyBuf(bool game_build);
    /** Returns one source face from the pool or the heap. */
    static ModelFace *NewModelFace(void);
    /** Constructs an empty source model. */
    EditorInModel();
    /** Releases this source model's faces and rail metadata. */
    ~EditorInModel();
    /** Releases this source model's faces and generated rail metadata. */
    void KillModelInfo(void);
    /** Derives the source model's dimensions, faces and rail metadata. */
    void SetData(SModel *pModel, s32 model_index);
    /** Toggles transparency bits on every face in this source model. */
    void SetTransparency(bool on);
};

#endif // EDITORINMODEL_INC_H
