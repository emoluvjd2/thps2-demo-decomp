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
    void SetData(SModel *pModel, Sint32 model_index);
    /** Toggles transparency bits on every face in this source model. */
    void SetTransparency(bool on);
};

#endif // EDITORINMODEL_INC_H
