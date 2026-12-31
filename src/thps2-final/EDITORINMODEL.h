#ifndef EDITORINMODEL_INC_H
#define EDITORINMODEL_INC_H

#include "TYPES.h"
#include "EDITORMEMORY.h"
#include "M3DFACE.h"
#include "SMODEL.h"

/**
 * Side an upright face looks to, in the cells of the park. Its lowest bit is set for a face
 * that looks along Z, and the other bit for one that looks to the larger numbers.
 */
enum FaceSide { NoSide = -1, SideLowX = 0, SideLowZ = 1, SideHighX = 2, SideHighZ = 3, SideAlongZ = 1, SideHigh = 2, SideMask = 3 };

/** One upright face of a source model, turned into the plane of its side (44 bytes). */
struct ModelFace
{
    enum { MaxCorners = 4 };

    /** A FaceSide. */
    Sint8 orientation;
    /** Never used. */
    Uint8 mUnused;
    Uint8 numVerts;
    ModelFace *next;
    /** The face in the model. */
    SFace *psxFace;
    /** The corners, with the first one again at the end. */
    SVector verts[MaxCorners + 1];
};

/** Source faces that are allocated together. */
struct ModelFaceBlock
{
    enum { NumFaces = 100 };

    Sint32 current;
    ModelFace mf[NumFaces];
};

/** Return the first of the faces that follow the vertices and normals of a model. */
static inline SFace *FirstFace(SModel *model, Sint32 vertexCount, Sint32 normalCount)
{
    return (SFace *)((char *)model + ModelFaceOffset(vertexCount, normalCount));
}

/** Return the face that follows one of a given size. */
static inline SFace *NextFace(SFace *face, Sint32 bytes)
{
    return (SFace *)((char *)face + bytes);
}

struct RailSet;

/** One source model available to the level editor (36 bytes). */
struct EditorInModel
{
    ModelFace *Faces;
    SModel *mModel;
    Uint8 mIndex;
    Uint8 flags;
    /** Size in squares and slots. */
    Sint8 w;
    Sint8 h;
    Sint8 l;
    /** Slots the model reaches, also when it only takes up one. */
    Sint8 realH;
    Sint16 xleft;
    Sint16 xright;
    Sint16 ztop;
    Sint16 zbottom;
    Sint16 yoff;
    Sint16 railXOff;
    Sint16 railYOff;
    Sint16 railZOff;
    RailSet *railInfo;

    enum { MAX_FACE_BLOCKS = 100 };

    /** Blocks of source faces, and the one that is being filled. */
    static ModelFaceBlock *spFaceBlock[MAX_FACE_BLOCKS];
    static Sint32 sCurrentFaceBlock;
    /** Nothing uses these. */
    static Sint32 sUnused[2];

    /** Make an empty source model. */
    EditorInModel();
    /** Throw its rails away. */
    ~EditorInModel();
    /** Throw its rails away. */
    void KillModelInfo(void);
    /** Take in the model of a piece: its size, its upright faces and an empty set of rails. */
    void SetData(SModel *pModel, Sint32 model_index);
    /** Make the faces that can be see-through so, or solid. */
    void SetTransparency(bool on);

    /** Start without blocks of source faces. */
    static void InitFaceBlocks(bool first);
    /** Give the memory of all the blocks back. */
    static void FreeFaceBlocks(void);
    /** Return the next free source face. */
    static ModelFace *NewModelFace(void);
};

#endif // EDITORINMODEL_INC_H
