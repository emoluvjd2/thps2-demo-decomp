#ifndef EDITORINMODEL_INC_H
#define EDITORINMODEL_INC_H

#include "globals.h"

/**
 * One source face with its original indices, corner positions and plane
 * orientation. The output size counts bytes in the generated model.
 */
struct ModelFace
{
    char vertexNumber[4];
    SVector verts[5];
    signed char orientation;
    char numVerts;
    Uint8 outputSize;
    ModelFace *next;
};

struct SModel;
struct RailInfo;

/** One source model available to the level editor (68 bytes). */
struct EditorInModel : CClass {
    ModelFace *Faces;
    SModel *mModel;
    unsigned char mIndex;
    int w;
    int h;
    int l;
    int xleft;
    int xright;
    int ztop;
    int zbottom;
    int yoff;
    int railXOff;
    int railYOff;
    int railZOff;
    RailInfo *railInfo;
    unsigned char flags;

    /** Whether source faces come from the preallocated polygon pool. */
    static int GameBuild;
    /** End of the preallocated source-face pool. */
    static ModelFace *pMaxBufEntry;
    /** Most recently issued entry in the preallocated source-face pool. */
    static ModelFace *pPolyBufEntry;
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
    void SetData(SModel *pModel, int model_index);
    /** Toggles transparency bits on every face in this source model. */
    void SetTransparency(bool on);
};

#endif // EDITORINMODEL_INC_H
