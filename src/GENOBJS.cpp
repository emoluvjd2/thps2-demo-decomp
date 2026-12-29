// GENOBJS.cpp -- What the park generator works with: source models and the
// models made of them, and rails

#include "TYPES.h"
#include "globals.h"
#include "DOUBLEBUFFER.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "RAILSTRING.h"
#include "RAILINFO.h"
#include "LEVELGENERATOR.h"
#include "EDITORPIECES.h"
#include "FACEREMOVAL.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <MEMORY.H>
#include "SMODEL.h"
#include "MODELBOUNDS.h"
#include "M3DFACE.h"
#include "POLYBUFFERSIZE.h"
#include "MEM.h"
#include <STDIO.H>
#include <INLINE_C.H>
#include "DB.h"

/** A vertex or a normal of a model. */
struct ModelPoint
{
    Sint16 vx;
    Sint16 vy;
    Sint16 vz;
    Uint16 pad;
};

/** Return the vertices of a model, which its normals follow. */
#define ModelVertices(model) ((ModelPoint *)(model)->Vertices)

/** Number of entries in the pool of output faces. */
enum { NumPoolFaces = 2000 };

/** What stands in place of the area of a face that is not used, or not measured yet. */
enum { FACE_IS_DEAD = -9999, FACE_AREA_NOT_SET = -8888 };

/** A model that is short of a whole cell by fewer units than this still fills it. */
enum { CellTolerance = 4 };

/** Bits of the upright planes that all corners of a face are in. */
enum { PlaneOfSameZ = 1, PlaneOfSameX = 2 };

/** Entries of the table that turns an intensity into light. */
enum { LIGHT_VALUE_CAP = 1024 };

/** Levels of a color, and the one that mixing leaves as it is. */
enum { COLOR_LEVELS = 256, NEUTRAL_LEVEL = 128 };

/** A face with less area left than this is hidden. */
enum { SmallestFaceArea = 301 };

/** Buffer that source faces come from in a level to skate in, and whether it is one. */
ModelFace *EditorInModel::pPolyBufEntry;
ModelFace *EditorInModel::pMaxBufEntry;
bool EditorInModel::GameBuild;

/** Shared face pool and lighting state for generated models. */
ModelFace2 *EditorOutModel::FaceBuf;
Sint32 EditorOutModel::CurrentFace;
Sint32 EditorOutModel::DaMix;
Sint32 EditorOutModel::LightIntensity;
Sint32 EditorOutModel::FallOff;
Uint8 *EditorOutModel::IntensityLookup;
Uint8 *EditorOutModel::MixLookup;
Vector EditorOutModel::LightLoc[4];
Vector EditorOutModel::LightVect[4];

// Functions

/**
 * Take the memory of the two polygon buffers for source faces.
 *
 * @param game_build  Whether the level is one to skate in; only then
 *                    NewModelFace uses the buffer.
 */
void EditorInModel::InitPolyBuf(bool game_build)
{
    EditorInModel::GameBuild = game_build;
    Sint32 buf_size = POLYBUFFERSIZE;
    Sint32 num_entries = (buf_size << 1) / sizeof(ModelFace);
    EditorInModel::pPolyBufEntry =
        (ModelFace *)DoubleBuffer[0].Polys;
    EditorInModel::pMaxBufEntry =
        EditorInModel::pPolyBufEntry + num_entries;
}

/**
 * Return a new source face: in a level to skate in the next one of the buffer
 * while it has room, otherwise one from the heap.
 *
 * A mistake of the original: the first face of the buffer is never used, and the
 * last one lies behind its end, where KillModelInfo takes it for one from the
 * heap.
 */
ModelFace *EditorInModel::NewModelFace(void)
{
    if (EditorInModel::GameBuild &&
        EditorInModel::pPolyBufEntry < EditorInModel::pMaxBufEntry)
    {
        EditorInModel::pPolyBufEntry++;
        return EditorInModel::pPolyBufEntry;
    }
    return (ModelFace *)Mem_New(sizeof(ModelFace), SMALLHEAP, 1);
}

/** Make an empty source model. */
EditorInModel::EditorInModel()
{
}

/** Throw the faces and the rails of the source model away. */
EditorInModel::~EditorInModel()
{
    KillModelInfo();
}

/**
 * Throw the faces and the rails of the source model away. Faces in the buffer
 * are only dropped from the list.
 */
void EditorInModel::KillModelInfo()
{
    while (Faces != 0)
    {
        ModelFace *next_face = Faces->next;
        if (Faces >= pMaxBufEntry)
        {
            Mem_Delete(Faces);
        }
        Faces = next_face;
    }

    delete railInfo;
    railInfo = 0;
}

/**
 * Take in the model of a piece.
 *
 * Derives the size in squares and slots and the distances from the origin to
 * the sides from the model's bounding box, fetches the piece flags, makes a
 * list of all faces, in which those that stand upright and parallel to a side
 * are turned into the plane of that side, and allocates an empty set of rails.
 * A piece that does not raise the floor takes one slot.
 *
 * @param pModel  Model in the file of the theme.
 * @param model_index  Number of the piece in the theme.
 */
void EditorInModel::SetData(SModel *pModel, Sint32 model_index)
{
    mModel = pModel;
    mIndex = model_index;

    Sint16 xmax = Model_Bounds(pModel)->xmax;
    Sint16 xmin = Model_Bounds(pModel)->xmin;
    w = (xmax - xmin) / LevelGenerator::GridCellWidth;
    if ((xmax - xmin) % LevelGenerator::GridCellWidth > LevelGenerator::GridCellWidth - CellTolerance)
    {
        w++;
    }

    Sint16 ymax = Model_Bounds(mModel)->ymax;
    Sint16 ymin = Model_Bounds(mModel)->ymin;
    h = (ymax - ymin) / LevelGenerator::GridCellHeight;
    if ((ymax - ymin) % LevelGenerator::GridCellHeight > LevelGenerator::GridCellHeight - CellTolerance)
    {
        h++;
    }

    Sint16 zmax = Model_Bounds(mModel)->zmax;
    Sint16 zmin = Model_Bounds(mModel)->zmin;
    l = (zmax - zmin) / LevelGenerator::GridCellWidth;
    if ((zmax - zmin) % LevelGenerator::GridCellWidth > LevelGenerator::GridCellWidth - CellTolerance)
    {
        l++;
    }

    xleft = -xmin;
    xright = xmax;
    ztop = zmax;
    zbottom = -zmin;
    yoff = Model_Bounds(mModel)->ymax;

    flags = EditorPieces_GetPieceFlags(mIndex);
    if ((flags & PIECEFLAG_RISERPIECE) == 0)
    {
        h = 1;
    }

    Sint32 NumVertices, NumNormals, NumFaces;
    char *pFace;
    ModelFace *last_face;

    Faces = 0;
    last_face = 0;
    NumVertices = mModel->NumVertices;
    NumNormals = mModel->NumNormals;
    NumFaces = mModel->NumFaces;
    pFace = (char *)mModel + ModelFaceOffset(NumVertices, NumNormals);

    for (Sint32 j = 0; j < NumFaces; j++)
    {
        ModelFace *face = NewModelFace();
        face->next = 0;
        if (last_face == 0)
        {
            Faces = face;
        }
        else
        {
            last_face->next = face;
        }
        last_face = face;

        Uint16 flags = M3dFace_Header(pFace).Flags;
        face->outputSize = sizeof(SFace);
        if ((flags & FACEFLAGS_TEXTURED) != 0)
        {
            face->outputSize = sizeof(M3dTexturedFace);
        }
        if ((flags & FACEFLAGS_GOURAUDLIT) == FACEFLAGS_GOURAUDLIT)
        {
            face->outputSize += 2 * sizeof(Uint32);
        }
        if ((flags & FACEFLAGS_TILED) != 0)
        {
            face->outputSize += sizeof(Uint32);
        }

        // The numbers of the four corners make one word.
        *(Uint32 *)face->vertexNumber = ((Uint32 *)pFace)[CFACE_VERTEXNUMS];
        pFace += face->outputSize;

        ModelPoint *verts = ModelVertices(mModel);
        SVector *point = face->verts;
        for (Sint32 i = 0; i < 4; i++)
        {
            Sint32 index = face->vertexNumber[i];
            point[i].vx = verts[index].vx;
            point[i].vz = verts[index].vz;
            point[i].vy = verts[index].vy;
        }

        // PlaneOfSameX stays while all corners have the same X, give or take one unit, and
        // PlaneOfSameZ while they have the same Z.
        char plane = PlaneOfSameX | PlaneOfSameZ;
        Sint32 x = point[0].vx;
        Sint32 z = point[0].vz;
        for (Sint32 i = 1; i < 4; i++)
        {
            Sint32 diff = point[i].vx - x;
            if (diff < -1 || diff > 1)
            {
                plane &= PlaneOfSameZ;
            }
            diff = point[i].vz - z;
            if (diff < -1 || diff > 1)
            {
                plane &= PlaneOfSameX;
            }
        }

        if (plane == 0)
        {
            face->orientation = NoSide;
            continue;
        }

        if ((plane & PlaneOfSameX) != 0)
        {
            plane = PlaneOfSameX;
        }
        else
        {
            plane = PlaneOfSameZ;
        }

        // A triangle repeats its third corner.
        face->numVerts = 4;
        if (point[3].vx == point[2].vx &&
            point[3].vy == point[2].vy &&
            point[3].vz == point[2].vz)
        {
            face->numVerts = 3;
        }

        SVector temp;
        for (Sint32 i = 0; i < face->numVerts; i++)
        {
            temp = point[i];
            switch (plane)
            {
            case PlaneOfSameX:
                face->orientation = SideLowX;
                point[i].vx = temp.vz;
                point[i].vz = temp.vx;
                break;
            case PlaneOfSameZ:
                face->orientation = SideLowZ;
                point[i].vz = -temp.vz;
                break;
            }
        }

        // The corners of the model are in the order of a strip.
        if (face->numVerts == 4)
        {
            temp = point[3];
            point[3] = point[2];
            point[2] = temp;
        }

        point[face->numVerts] = point[0];
        Sint32 dir =
            (point[1].vx - point[0].vx) * (point[2].vy - point[1].vy) -
            (point[1].vy - point[0].vy) * (point[2].vx - point[1].vx);
        if (dir < 0)
        {
            dir = 0;
        }
        else
        {
            dir = SideHigh;
        }
        face->orientation |= dir;

        for (Sint32 i = 0; i < face->numVerts; i++)
        {
            if (dir == 0)
            {
                point[i].vx = -point[i].vx;
                point[i].vz = -point[i].vz;
            }
        }
    }

    railInfo = new RailInfo;
}

/**
 * Make the faces of the piece that have either transparency bit see-through,
 * or solid.
 *
 * @param on  Whether they become see-through.
 */
void EditorInModel::SetTransparency(bool on)
{
    Sint32 NumVertices = mModel->NumVertices;
    Sint32 NumNormals = mModel->NumNormals;
    char *pFace = (char *)mModel + ModelFaceOffset(NumVertices, NumNormals);

    ModelFace *face = Faces;
    while (face != 0)
    {
        SFace *pHeader = &M3dFace_Header(pFace);
        if ((pHeader->Flags & FACEFLAGS_TRANSPARENCY) != 0)
        {
            if (on)
            {
                pHeader->Flags |= FACEFLAGS_TRANSPARENT;
                pHeader->Flags &= ~FACEFLAGS_TRANSRATELO;
            }
            else
            {
                pHeader->Flags &= ~FACEFLAGS_TRANSPARENT;
                pHeader->Flags |= FACEFLAGS_TRANSRATELO;
            }
        }
        pFace += face->outputSize;
        face = face->next;
    }
}

/**
 * Hang the four lights over the park, make the table that turns an intensity
 * into light and the one that mixes light into the color of a corner, and
 * allocate the pool of output faces.
 */
void EditorOutModel::Init(void)
{
    LightLoc[0].vx = -2040;
    LightLoc[0].vz = 2040;
    LightLoc[1].vx = 2040;
    LightLoc[1].vz = 2040;
    LightLoc[2].vx = -2040;
    LightLoc[2].vz = -2040;
    LightLoc[3].vx = 2040;
    LightLoc[3].vz = -2040;
    for (Sint32 i = 0; i < 4; i++)
    {
        LightLoc[i].vy = -1000;
        LightVect[i].vx = 0;
        LightVect[i].vy = ONE;
        LightVect[i].vz = 0;
    }

    DaMix = 40;
    LightIntensity = 307200;
    FallOff = 10;

    IntensityLookup = (Uint8 *)Mem_New(LIGHT_VALUE_CAP, BIGHEAP, 1);
    for (Sint32 i = 0; i < LIGHT_VALUE_CAP; i++)
    {
        Sint32 color = ((LIGHT_VALUE_CAP - 1) - (((LIGHT_VALUE_CAP - 1) - i) * FallOff) / 10) >> 2;
        if (color < 0)
        {
            color = 0;
        }
        IntensityLookup[i] = color;
    }

    MixLookup = (Uint8 *)Mem_New(COLOR_LEVELS, BIGHEAP, 1);
    for (Sint32 i = 0; i < COLOR_LEVELS; i++)
    {
        MixLookup[i] = ((i - NEUTRAL_LEVEL) * DaMix + NEUTRAL_LEVEL * 100) / 100;
    }

    FaceBuf = (ModelFace2 *)Mem_New(NumPoolFaces * sizeof(ModelFace2), SMALLHEAP, 1);
    for (Sint32 i = 0; i < NumPoolFaces; i++)
    {
        FaceBuf[i].area = FACE_IS_DEAD;
    }

    CurrentFace = 0;
}

/** Give the memory of the lighting tables and the pool of output faces back. */
void EditorOutModel::Cleanup(void)
{
    Mem_Delete(IntensityLookup);
    Mem_Delete(MixLookup);
    Mem_Delete(FaceBuf);
    FaceBuf = 0;
}

/**
 * Take a face from the pool, looking onward from the one taken last.  It is
 * visible, not measured, and belongs to no face of a piece yet.  When none is
 * free, one that is in use is taken.  A mistake of the original: once the last
 * face of the pool has been taken, the search begins behind the end of the pool.
 *
 * @return The face.
 */
ModelFace2 *EditorOutModel::NewFace(void)
{
    Sint32 count = NumPoolFaces;
    while (count != 0)
    {
        if (FaceBuf[CurrentFace].area == FACE_IS_DEAD)
        {
            break;
        }
        CurrentFace++;
        if (CurrentFace >= NumPoolFaces)
        {
            CurrentFace = 0;
        }
        count--;
    }

    ModelFace2 *face = &FaceBuf[CurrentFace++];
    face->alive = true;
    face->orientation = NoSide;
    face->area = FACE_AREA_NOT_SET;
    face->next = 0;
    face->sourceFace = 0;
    return face;
}

/**
 * Make a model for a piece that stands in the park, with an output face for
 * each upright face of the piece.
 *
 * @param source  The piece.
 * @param id  Number of the square; not used.
 */
EditorOutModel::EditorOutModel(EditorInModel *source, Sint32 id)
{
    SourceModel = source;

    NumVertices = source->mModel->NumVertices;
    NumNormals = source->mModel->NumNormals;
    NumFaces = source->mModel->NumFaces;

    for (Sint32 i = 0; i < MaxNeighbors; i++)
    {
        Neighbors[i] = 0;
    }

    Next = 0;
    Faces = 0;

    ModelFace *source_face = source->Faces;
    ModelFace2 *last_face = 0;
    while (source_face != 0)
    {
        if (source_face->orientation != NoSide)
        {
            ModelFace2 *face = NewFace();
            face->sourceFace = source_face;
            if (last_face != 0)
            {
                last_face->next = face;
            }
            else
            {
                Faces = face;
            }
            last_face = face;
        }
        source_face = source_face->next;
    }

    FaceRemovalRequest = CompareVisibleFaces;
    RestoreFacesRequest = false;
    DeleteModelRequest = false;
}

/** Give the faces of the model back to the pool. */
EditorOutModel::~EditorOutModel()
{
    while (Faces != 0)
    {
        Faces->area = FACE_IS_DEAD;
        Faces = Faces->next;
    }
}

/** Bring all the faces back, as if none had been hidden or measured. */
void EditorOutModel::RestoreFaces(void)
{
    ModelFace2 *face = Faces;
    while (face != 0)
    {
        face->alive = true;
        face->area = FACE_AREA_NOT_SET;
        face = face->next;
    }
}

/**
 * Subtract the area that two faces of neighboring models share from both.
 *
 * The orientation of each face is turned into the park with the rotation of
 * its model. Only faces that look at each other are compared: the second one
 * to the given side, the first one the opposite way. Both are rebuilt as rings
 * of points in the park, all in the same direction, from the shared pool of
 * points. A face with less than SmallestFaceArea left, or no more than 1/32 of what
 * it had, is hidden.
 *
 * @param model1  Model of the first face.
 * @param model2  Model of the second face.
 * @param face1  Face of the first model.
 * @param face2  Face of the second model.
 * @param facing  Side that the second face must look to.
 */
static inline void RemoveSharedArea(
    EditorOutModel *model1, EditorOutModel *model2, ModelFace2 *face1, ModelFace2 *face2, Uint8 facing)
{
    ModelFace2 *face[2];
    EditorOutModel *model[2];
    FP *fp_list[2];
    Sint32 orientation[2];
    Sint32 sub_area;
    Sint32 orig_area;

    ResetFPList();

    face[0] = face1;
    face[1] = face2;
    model[0] = model1;
    model[1] = model2;

    for (Sint32 i = 0; i < 2; i++)
    {
        orientation[i] = face[i]->sourceFace->orientation;
        if (!(orientation[i] & SideAlongZ))
            orientation[i] = SideHighX - orientation[i];
        orientation[i] = (orientation[i] + model[i]->Rot) & SideMask;
        if (!(orientation[i] & SideAlongZ))
            orientation[i] = SideHighX - orientation[i];
        face[i]->orientation = orientation[i];
    }

    if (orientation[1] != facing ||
        (orientation[0] & SideHigh) == (facing & SideHigh) ||
        (orientation[0] & SideAlongZ) != (facing & SideAlongZ))
        return;

    for (Sint32 index = 0; index < 2; index++)
    {
        FP *last_fp;
        FP *fp;

        fp_list[index] = 0;
        last_fp = 0;

        for (Sint32 i = 0; i < face[index]->sourceFace->numVerts; i++)
        {
            fp = NewFP();
            if (last_fp != 0)
                last_fp->next = fp;
            else
                fp_list[index] = fp;
            last_fp = fp;

            switch (orientation[index])
            {
            case SideLowX:
                fp->pt.vz = model[index]->X -
                            face[index]->sourceFace->verts[i].vz;
                fp->pt.vx = model[index]->Z -
                            face[index]->sourceFace->verts[i].vx;
                break;
            case SideLowZ:
                fp->pt.vx = model[index]->X -
                            face[index]->sourceFace->verts[i].vx;
                fp->pt.vz = model[index]->Z +
                            face[index]->sourceFace->verts[i].vz;
                break;
            case SideHighX:
                fp->pt.vz = model[index]->X +
                            face[index]->sourceFace->verts[i].vz;
                fp->pt.vx = model[index]->Z +
                            face[index]->sourceFace->verts[i].vx;
                break;
            case SideHighZ:
                fp->pt.vx = model[index]->X +
                            face[index]->sourceFace->verts[i].vx;
                fp->pt.vz = model[index]->Z -
                            face[index]->sourceFace->verts[i].vz;
                break;
            }

            fp->pt.vy = model[index]->Y +
                        face[index]->sourceFace->verts[i].vy;
        }

        fp->next = fp_list[index];

        if (!(orientation[index] & SideHigh))
        {
            last_fp = 0;
            fp = fp_list[index];
            do
            {
                FP *next = fp->next;
                if (last_fp != 0)
                    fp->next = last_fp;
                last_fp = fp;
                fp = next;
            } while (fp != fp_list[index]);
            fp->next = last_fp;
        }

        if (face[index]->area == FACE_AREA_NOT_SET)
            face[index]->area = GetArea(fp_list[index]);
    }

    sub_area = GetEmbeddedArea(fp_list[0], fp_list[1]);

    orig_area = face1->area;
    face1->area = orig_area - sub_area;
    if (face1->area < SmallestFaceArea || face1->area <= (orig_area >> 5))
        face1->alive = false;

    orig_area = face2->area;
    face2->area = orig_area - sub_area;
    if (face2->area < SmallestFaceArea || face2->area <= (orig_area >> 5))
        face2->alive = false;
}

/**
 * Hide the faces of this model and a neighbor that cover each other.
 *
 * When one of the two models asks for it (CompareAllFaces),
 * all faces are compared; otherwise only the faces that are still visible are
 * compared.
 *
 * @param neighbor  Model next to this one.
 * @param orientation  Side that the faces of the neighbor must look to.
 */
void EditorOutModel::RemoveSomeHiddenFaces(EditorOutModel *neighbor, Sint32 orientation)
{
    if (FaceRemovalRequest == CompareAllFaces || neighbor->FaceRemovalRequest == CompareAllFaces)
    {
        ModelFace2 *faceA = Faces;
        while (faceA != 0)
        {
            ModelFace2 *faceB = neighbor->Faces;
            while (faceB != 0)
            {
                RemoveSharedArea(this, neighbor, faceA, faceB, orientation);
                faceB = faceB->next;
            }
            faceA = faceA->next;
        }
    }
    else
    {
        ModelFace2 *faceA = Faces;
        while (faceA != 0)
        {
            if (faceA->alive)
            {
                ModelFace2 *faceB = neighbor->Faces;
                while (faceB != 0)
                {
                    if (faceB->alive)
                    {
                        RemoveSharedArea(this, neighbor, faceA, faceB, orientation);
                    }
                    faceB = faceB->next;
                }
            }
            faceA = faceA->next;
        }
    }
}

/**
 * Hide the faces that this model and the models next to it cover from each
 * other.  Models that keep their faces and floor pieces are left alone, and a
 * pair is only looked at when one of the two asks for it.
 *
 * The neighbors in front of mFirstEasternNeighbor touch the side toward the
 * higher rows of squares, the others the side toward the higher columns. The
 * faces of pools look inward, so the opposite sides of them are compared.
 */
void EditorOutModel::RemoveAllHiddenFaces(void)
{
    if ((SourceModel->flags & PIECEFLAG_NOFACEREMOVAL) != 0)
        return;
    if (IsAFloorPiece(SourceModel->mIndex))
        return;

    for (Sint32 i = 0; i < NumNeighbors; i++)
    {
        if ((Neighbors[i]->SourceModel->flags & PIECEFLAG_NOFACEREMOVAL) == 0 &&
            !IsAFloorPiece(Neighbors[i]->SourceModel->mIndex) &&
            (FaceRemovalRequest != CompareNoFaces || Neighbors[i]->FaceRemovalRequest != CompareNoFaces))
        {
            if ((SourceModel->flags & PIECEFLAG_POOLPIECE) != 0)
            {
                if (i < mFirstEasternNeighbor)
                    RemoveSomeHiddenFaces(Neighbors[i], SideHighZ);
                else
                    RemoveSomeHiddenFaces(Neighbors[i], SideHighX);
            }
            else
            {
                if (i < mFirstEasternNeighbor)
                    RemoveSomeHiddenFaces(Neighbors[i], SideLowZ);
                else
                    RemoveSomeHiddenFaces(Neighbors[i], SideLowX);
            }
        }
    }
}

/**
 * Count the faces and the bytes of the generated model.
 *
 * @param game_build  Whether hidden faces are left out, as in a level to skate in.
 * @return Size of the model in bytes.
 */
Sint32 EditorOutModel::SetModelDataSize(bool game_build)
{
    Sint32 size_to_faces = ModelFaceOffset(NumVertices, NumNormals);
    ModelFace *source_face = SourceModel->Faces;
    ModelFace2 *out_face = Faces;
    Sint32 size_of_faces = 0;

    NumFaces = 0;
    while (source_face != 0)
    {
        bool copy_it = true;
        if (game_build && out_face && out_face->sourceFace == source_face)
        {
            copy_it = out_face->alive != 0;
            out_face = out_face->next;
        }
        if (copy_it)
        {
            size_of_faces += source_face->outputSize;
            ++NumFaces;
        }
        source_face = source_face->next;
    }

    Size = size_to_faces + size_of_faces;
    return Size;
}

/**
 * Write the generated model: a copy of the piece, turned the way it stands in
 * the park, and record it as TargetModel.
 *
 * Hidden faces are left out in a level to skate in, and invisible in the
 * editor.  Every corner is lit by the four lights over the park: the light of
 * each one falls off with the square of its distance in X and Z.
 *
 * @param pData  Where the model goes.
 * @param game_build  Whether hidden faces are left out.
 * @return Size of the model in bytes, as SetModelDataSize found it.
 */
Sint32 EditorOutModel::CreateModelData(char *pData, bool game_build)
{
    TargetModel = (SModel *)pData;
    SModel *pModel = SourceModel->mModel;
    Sint32 size_to_faces = ModelFaceOffset(NumVertices, NumNormals);
    Mem_Copy(pData, pModel, size_to_faces);
    pData += size_to_faces;

    ModelBounds *bounds = Model_Bounds(TargetModel);
    Sint32 xmax = bounds->xmax;
    Sint32 xmin = bounds->xmin;
    Sint32 zmax = bounds->zmax;
    Sint32 zmin = bounds->zmin;
    switch (Rot)
    {
    case 0:
        bounds->xmin = xmin;
        bounds->xmax = xmax;
        bounds->zmin = zmin;
        bounds->zmax = zmax;
        break;
    case 1:
        bounds->xmin = -zmax;
        bounds->xmax = -zmin;
        bounds->zmin = xmin;
        bounds->zmax = xmax;
        break;
    case 2:
        bounds->xmin = -xmax;
        bounds->xmax = -xmin;
        bounds->zmin = -zmax;
        bounds->zmax = -zmin;
        break;
    case 3:
        bounds->xmin = zmin;
        bounds->xmax = zmax;
        bounds->zmin = -xmax;
        bounds->zmax = -xmin;
        break;
    }

    ModelPoint *vertex = ModelVertices(TargetModel);
    for (Sint32 i = 0; i < NumVertices; i++)
    {
        Sint16 x = vertex[i].vx;
        Sint16 z = vertex[i].vz;
        switch (Rot)
        {
        case 0:
            vertex[i].vx = x;
            vertex[i].vz = z;
            break;
        case 1:
            vertex[i].vx = -z;
            vertex[i].vz = x;
            break;
        case 2:
            vertex[i].vx = -x;
            vertex[i].vz = -z;
            break;
        case 3:
            vertex[i].vx = z;
            vertex[i].vz = -x;
            break;
        }
    }

    ModelPoint *normal = vertex + NumVertices;
    for (Sint32 i = 0; i < NumNormals; i++)
    {
        Sint16 x = normal[i].vx;
        Sint16 z = normal[i].vz;
        switch (Rot)
        {
        case 0:
            normal[i].vx = x;
            normal[i].vz = z;
            break;
        case 1:
            normal[i].vx = -z;
            normal[i].vz = x;
            break;
        case 2:
            normal[i].vx = -x;
            normal[i].vz = -z;
            break;
        case 3:
            normal[i].vx = z;
            normal[i].vz = -x;
            break;
        }
    }

    char *pFace = (char *)pModel + size_to_faces;
    ModelFace *face = SourceModel->Faces;
    ModelFace2 *test_face = Faces;
    while (face != 0)
    {
        bool copy_it = true;
        bool make_invisible = false;

        if (test_face != 0 && test_face->sourceFace == face)
        {
            if (!test_face->alive)
            {
                if (game_build)
                {
                    copy_it = false;
                }
                else
                {
                    make_invisible = true;
                }
            }
            test_face = test_face->next;
        }

        if (copy_it)
        {
            Mem_Copy(pData, pFace, face->outputSize);
            Uint8 *pColor = M3dFace_Intensities(M3dFace_Header(pData));
            if (make_invisible)
            {
                M3dFace_Header(pData).Flags &= ~FACEFLAGS_TRANSPARENCY;
            }
            M3dFace_Header(pData).Flags |= FACEFLAGS_VERTEXCOLOURS;

            Uint8 *indices = M3dFace_Header(pData).vertexIndices;
            for (Sint32 vert = 0; vert < 4; vert++)
            {
                Sint32 color = 0;
                for (Sint32 lt = 0; lt < 4; lt++)
                {
                    Vector light;
                    CVector VSqd;

                    light.vx = (X + vertex[indices[vert]].vx - LightLoc[lt].vx) >> 1;
                    light.vz = (Z + vertex[indices[vert]].vz - LightLoc[lt].vz) >> 1;
                    light.vy = 0;
                    gte_ldlvl(&light);
                    gte_sqr0();
                    gte_stlvnl(&VSqd);

                    Sint32 r_squared = VSqd.vx + VSqd.vy + VSqd.vz;
                    Sint32 add_color;
                    if (r_squared == 0)
                    {
                        add_color = LIGHT_VALUE_CAP - 1;
                    }
                    else
                    {
                        add_color = (LightIntensity << 8) / r_squared;
                    }
                    if (add_color > LIGHT_VALUE_CAP - 1)
                    {
                        add_color = LIGHT_VALUE_CAP - 1;
                    }
                    add_color = IntensityLookup[add_color];
                    color += add_color;
                }

                if (color > COLOR_LEVELS - 1)
                {
                    color = COLOR_LEVELS - 1;
                }
                pColor[vert] = MixLookup[color];
            }

            pData += face->outputSize;
        }
        pFace += face->outputSize;
        face = face->next;
    }

    TargetModel->NumFaces = NumFaces;
    return Size;
}

/**
 * Show the hidden faces on one side of the model, or make all hidden faces
 * invisible again.  Pools are left alone.
 *
 * @param unhide  Whether the faces are shown.
 * @param wire_model  Model that is shown as a wireframe; not used.
 * @param against  Side opposite the one whose faces are shown.
 */
void EditorOutModel::UnhideSharedFaces(
    bool unhide,
    EditorOutModel *wire_model,
    Uint8 against)
{
    if ((SourceModel->flags & PIECEFLAG_POOLPIECE) != 0)
        return;

    char *pFaceData = (char *)&TargetModel->Vertices[
        TargetModel->NumVertices + TargetModel->NumNormals];
    ModelFace *face1 = SourceModel->Faces;
    ModelFace2 *face1_info = Faces;

    if (!unhide)
    {
        for (Sint32 j = 0; j < NumFaces; j++)
        {
            if (face1_info != 0 && face1_info->sourceFace == face1)
            {
                if (!face1_info->alive)
                    M3dFace_Header(pFaceData).Flags &= ~FACEFLAGS_TRANSRATELO;
                face1_info = face1_info->next;
            }

            pFaceData += M3dFace_Header(pFaceData).bytes;
            face1 = face1->next;
        }
    }
    else
    {
        for (Sint32 j = 0; j < NumFaces; j++)
        {
            bool is_hidden_face = false;
            bool is_outer_face = false;

            if (face1_info != 0 && face1_info->sourceFace == face1)
            {
                is_hidden_face = face1_info->alive == 0;
                is_outer_face = true;
            }

            if (is_hidden_face &&
                (face1_info->orientation & SideAlongZ) == (against & SideAlongZ) &&
                (face1_info->orientation & SideHigh) != (against & SideHigh))
            {
                M3dFace_Header(pFaceData).Flags |= FACEFLAGS_TRANSRATELO;
            }

            if (is_outer_face)
                face1_info = face1_info->next;

            pFaceData += M3dFace_Header(pFaceData).bytes;
            face1 = face1->next;
        }
    }
}

/** Points of rails that are no further apart than this on any axis are the same. */
static const Sint32 RAILPOINT_MARGIN = 6;

/** Make a rail point that is in no string and belongs to no model. */
RailPoint::RailPoint()
{
    Next = 0;
    ModelIndex = NoModel;
    Material = 0;
    IsDoubleLink = false;
}

/**
 * Return whether another point is at the same place, or within
 * RAILPOINT_MARGIN of it on every axis.
 */
bool RailPoint::Compare(RailPoint *point)
{
    Sint32 dx = Pos.vx - point->Pos.vx;
    Sint32 dy = Pos.vy - point->Pos.vy;
    Sint32 dz = Pos.vz - point->Pos.vz;

    if (dx >= -RAILPOINT_MARGIN && dx <= RAILPOINT_MARGIN &&
        dy >= -RAILPOINT_MARGIN && dy <= RAILPOINT_MARGIN &&
        dz >= -RAILPOINT_MARGIN && dz <= RAILPOINT_MARGIN)
        return true;
    return false;
}

/** Make an empty rail string. */
RailString::RailString()
{
    PointList = 0;
    Next = 0;
    IsLoop = false;
    NumPoints = 0;
}

/** Throw the points of the string away, as many as it has counted. */
RailString::~RailString()
{
    RailPoint *point = PointList;
    for (Sint32 i = 0; i < NumPoints; i++)
    {
        RailPoint *next_point = point->Next;
        delete point;
        point = next_point;
    }
}

/**
 * Put a point at the end of the string.
 *
 * @param new_point  The point.
 * @param is_loop  Whether it is the last point of a loop, which goes on at the
 *                 first one.
 */
void RailString::AddPoint(RailPoint *new_point, bool is_loop)
{
    IsLoop = is_loop;
    if (is_loop)
    {
        new_point->Next = PointList;
    }
    else
    {
        new_point->Next = 0;
    }

    if (PointList == 0)
    {
        PointList = new_point;
        NumPoints = 1;
        return;
    }

    RailPoint *point = PointList;
    while (point->Next != 0)
    {
        point = point->Next;
    }
    point->Next = new_point;
    NumPoints++;
}

/** Make a loop run counterclockwise.  An open string is left alone. */
void RailString::MakeCCW(void)
{
    if (!IsLoop)
        return;

    SVector center;
    center.vx = 0;
    center.vz = 0;
    RailPoint *a = PointList;
    do
    {
        center.vx += a->Pos.vx;
        center.vz += a->Pos.vz;
        a = a->Next;
    } while (a != PointList);

    center.vx /= NumPoints;
    center.vz /= NumPoints;

    Sint32 cross;
    a = PointList;
    do
    {
        RailPoint *b = a->Next;
        cross = (a->Pos.vx - center.vx) * (b->Pos.vz - a->Pos.vz) -
                (a->Pos.vz - center.vz) * (b->Pos.vx - a->Pos.vx);
        if (cross > 0)
            return;
        a = b;
    } while (cross == 0);

    // Turn the order of the points around.
    a = PointList;
    RailPoint *last = 0;
    do
    {
        RailPoint *next = a->Next;
        a->Next = last;
        last = a;
        a = next;
    } while (a != PointList);
    a->Next = last;
}

/**
 * Copy the rail of a piece to where the piece stands in the park.
 *
 * @param from  Rail of the piece.
 * @param xoff  X of the place where the piece stands.
 * @param yoff  Its Y.
 * @param zoff  Its Z.
 * @param rot  Quarter turns of the piece.
 */
void RailString::CopyString(
    RailString *from,
    Sint32 xoff, Sint32 yoff, Sint32 zoff, Sint32 rot)
{
    RailPoint *source;
    RailPoint *last_copy = 0;
    RailPoint *copy;

    IsLoop = from->IsLoop;
    source = from->PointList;

    for (Sint32 i = 0; i < from->NumPoints; i++)
    {
        copy = new RailPoint;

        copy->Next = 0;
        if (i == 0)
        {
            PointList = copy;
        }
        else
        {
            last_copy->Next = copy;
        }

        // Turn the point with the piece.
        switch (rot)
        {
        case 0:
            copy->Pos.vx = source->Pos.vx;
            copy->Pos.vz = source->Pos.vz;
            break;
        case 1:
            copy->Pos.vx = -source->Pos.vz;
            copy->Pos.vz = source->Pos.vx;
            break;
        case 2:
            copy->Pos.vx = -source->Pos.vx;
            copy->Pos.vz = -source->Pos.vz;
            break;
        case 3:
            copy->Pos.vx = source->Pos.vz;
            copy->Pos.vz = -source->Pos.vx;
            break;
        }
        copy->Pos.vy = source->Pos.vy;
        copy->Pos.vx += xoff;
        copy->Pos.vy += yoff;
        copy->Pos.vz += zoff;

        copy->Material = source->Material;
        source = source->Next;
        last_copy = copy;
    }

    // The end of a loop goes on at its first point.
    if (IsLoop)
    {
        copy->Next = PointList;
    }

    CountPoints();
}

/**
 * Join another string to this one where they touch.
 *
 * Two strings that are not loops are joined where an end of one touches an end
 * of the other; when the other ends touch too, the string becomes a loop. Two
 * loops that share a side become one: the points between the ends of that side
 * go, and the rest of each loop goes on in the other. A loop and a string that
 * is none are never joined.
 *
 * @param string_from  String that loses its points to this one.
 * @param debugify  Whether to print what the strings lack, and when loops are joined.
 * @return Whether they were joined.
 */
bool RailString::MergeString(
    RailString *string_from,
    bool debugify)
{
    RailPoint *from = string_from->PointList;
    RailPoint *to = PointList;
    RailPoint *a;
    RailPoint *b;
    RailPoint *to_first;
    RailPoint *to_last;
    RailPoint *from_first;
    RailPoint *from_last;
    bool scanning;
    RailPoint *kill;

    if (debugify)
    {
        if (from == 0)
            printf("From empty\n");
        if (to == 0)
            printf("To empty\n");
        if (string_from->IsLoop == 0)
            printf("from not loop\n");
        if (IsLoop == 0)
            printf("To not loop\n");
    }

    if (from == 0 || to == 0)
        return false;

    if (BoundsMin.vx - RAILPOINT_MARGIN > string_from->BoundsMax.vx)
        return false;
    if (string_from->BoundsMin.vx > BoundsMax.vx + RAILPOINT_MARGIN)
        return false;
    if (BoundsMin.vy - RAILPOINT_MARGIN > string_from->BoundsMax.vy)
        return false;
    if (string_from->BoundsMin.vy > BoundsMax.vy + RAILPOINT_MARGIN)
        return false;
    if (BoundsMin.vz - RAILPOINT_MARGIN > string_from->BoundsMax.vz)
        return false;
    if (string_from->BoundsMin.vz > BoundsMax.vz + RAILPOINT_MARGIN)
        return false;

    if (IsLoop == 0)
    {
        if (string_from->IsLoop != 0)
            return false;

        RailPoint *from_last;
        RailPoint *to_last;

        from_last = from;
        while (from_last->Next != 0)
            from_last = from_last->Next;

        to_last = to;
        while (to_last->Next != 0)
            to_last = to_last->Next;

        if (from->Compare(to) != 0 ||
            from_last->Compare(to_last) != 0)
        {
            RailPoint *prev = 0;

            from_last = from;
            while (from != 0)
            {
                RailPoint *next = from->Next;
                from->Next = prev;
                prev = from;
                from = next;
            }
            from = prev;
        }

        if (to->Compare(from_last) != 0)
        {
            from_last->Next = to->Next;
            delete to;

            PointList = from;
            if (from->Compare(to_last) != 0)
            {
                to_last->Next = from->Next;
                PointList = from->Next;
                delete from;
                IsLoop = true;
            }

            CountPoints();
            return true;
        }
        else
        {
            if (from->Compare(to_last) != 0)
            {
                to_last->Next = from->Next;
                delete from;

                if (to->Compare(from_last) != 0)
                {
                    from_last->Next = to->Next;
                    PointList = to->Next;
                    delete to;
                    IsLoop = true;
                }

                CountPoints();
                return true;
            }

            return false;
        }
    }

    if (string_from->IsLoop == 0)
        return false;

    // Find the first and the last point of this loop that are also in the other one.
    // The search starts to count at a point that is not shared.
    to_first = to_last = 0;
    scanning = false;
    a = to;
    for (Sint32 j = 0; j < NumPoints * 2; j++)
    {
        bool is_shared = false;
        b = from;
        for (Sint32 i = 0; i < string_from->NumPoints; i++)
        {
            if (a->Compare(b))
            {
                is_shared = true;
                break;
            }
            b = b->Next;
        }

        if (is_shared)
        {
            if (scanning)
            {
                if (to_first == 0)
                    to_first = a;
                to_last = a;
            }
        }
        else
        {
            scanning = (to_last == 0);
        }

        a = a->Next;
    }

    if (to_first == to_last)
        return false;

    // The same in the other loop, which runs the opposite way along the shared part.
    from_first = from_last = 0;
    scanning = false;
    b = from;
    for (Sint32 j = 0; j < string_from->NumPoints * 2; j++)
    {
        bool is_shared = false;
        a = to;
        for (Sint32 i = 0; i < NumPoints; i++)
        {
            if (b->Compare(a))
            {
                is_shared = true;
                break;
            }
            a = a->Next;
        }

        if (is_shared)
        {
            if (scanning)
            {
                if (from_first == 0)
                {
                    from_first = b;
                    to_last = a;
                }
                from_last = b;
                to_first = a;
            }
        }
        else
        {
            scanning = (from_last == 0);
        }

        b = b->Next;
    }

    if (from_first == from_last)
        return false;

    if (to_first == to_last)
    {
        to_last = new RailPoint;
        *to_last = *to_first;
        to_first->Next = to_last;
        to_first->IsDoubleLink = true;
        to_last->IsDoubleLink = true;
    }

    // This is never so: the same test has already ended the function above.
    if (from_first == from_last)
    {
        from_last = new RailPoint;
        *from_last = *from_first;
        from_first->Next = from_last;
        from_first->IsDoubleLink = true;
        from_last->IsDoubleLink = true;
    }

    kill = to_first->Next;
    while (kill != to_last)
    {
        RailPoint *next = kill->Next;
        delete kill;
        kill = next;
    }

    kill = from_first->Next;
    while (kill != from_last)
    {
        RailPoint *next = kill->Next;
        delete kill;
        kill = next;
    }

    to_first->Next = from_last->Next;
    from_first->Next = to_last->Next;

    delete from_last;
    delete to_last;

    PointList = to_first;
    CountPoints();

    if (debugify)
        printf("\nHeigh ho -- Did Merge: ");
    return true;
}

/**
 * Split a closed rail loop at the first span that it runs along twice.
 * The points between the ends of the span are thrown away, and what is on
 * each side of it becomes a loop of its own.  Points marked as doubled by
 * MergeString do not count.
 *
 * @return Newly allocated second loop, or null when no valid split is found.
 */
RailString *RailString::SplitString(void)
{
    if (IsLoop == 0)
        return 0;

    // Find the points of the loop that lie on another point of it.  The search
    // starts to count at a point that does not.
    RailPoint *a = PointList;
    bool scanning = false;
    RailPoint *first1 = 0;
    RailPoint *first2 = 0;
    RailPoint *last1 = 0;
    RailPoint *last2 = 0;
    for (Sint32 j = 0; j < NumPoints * 2; j++)
    {
        bool is_double = false;
        RailPoint *b = PointList;

        if (!a->IsDoubleLink)
        {
            for (Sint32 i = 0; i < NumPoints; i++)
            {
                if (a->Compare(b) && a != b)
                {
                    is_double = true;
                    break;
                }
                b = b->Next;
            }
        }

        if (is_double)
        {
            if (scanning)
            {
                if (first1 == 0)
                {
                    first1 = a;
                    last2 = b;
                }
                last1 = a;
                first2 = b;
            }
        }
        else
        {
            scanning = (last1 == 0);
        }

        a = a->Next;
    }

    if (first1 == 0)
        return 0;
    if (last1 == 0)
        return 0;

    if (first1 == last1)
    {
        last1 = new RailPoint;
        *last1 = *first1;
        first1->Next = last1;
    }
    if (first2 == last2)
    {
        last2 = new RailPoint;
        *last2 = *first2;
        first2->Next = last2;
    }

    RailPoint *kill = first1->Next;
    while (kill != last1)
    {
        RailPoint *next = kill->Next;
        delete kill;
        kill = next;
    }

    kill = first2->Next;
    while (kill != last2)
    {
        RailPoint *next = kill->Next;
        delete kill;
        kill = next;
    }

    RailString *new_string = new RailString;
    new_string->PointList = first2;
    first2->Next = last1->Next;
    delete last1;
    new_string->IsLoop = true;
    new_string->CountPoints();

    PointList = first1;
    first1->Next = last2->Next;
    delete last2;
    CountPoints();
    return new_string;
}

/** Where the search for the bounds starts, further from the middle of the park than its rails. */
static const Sint32 BoundsStart = 10000;

/**
 * Count the points of the string and find its bounds.
 *
 * @return Number of points.
 */
Sint32 RailString::CountPoints(void)
{
    RailPoint *point = PointList;

    NumPoints = 0;
    BoundsMin.vx = BoundsStart;
    BoundsMin.vy = BoundsStart;
    BoundsMin.vz = BoundsStart;
    BoundsMax.vx = -BoundsStart;
    BoundsMax.vy = -BoundsStart;
    BoundsMax.vz = -BoundsStart;
    while (point != 0)
    {
        if (point->Pos.vx < BoundsMin.vx)
            BoundsMin.vx = point->Pos.vx;
        if (point->Pos.vx > BoundsMax.vx)
            BoundsMax.vx = point->Pos.vx;

        if (point->Pos.vy < BoundsMin.vy)
            BoundsMin.vy = point->Pos.vy;
        if (point->Pos.vy > BoundsMax.vy)
            BoundsMax.vy = point->Pos.vy;

        if (point->Pos.vz < BoundsMin.vz)
            BoundsMin.vz = point->Pos.vz;
        if (point->Pos.vz > BoundsMax.vz)
            BoundsMax.vz = point->Pos.vz;

        NumPoints++;
        point = point->Next;
        if (point == PointList)
            break;
    }
    return NumPoints;
}

/** Make an empty set of rails. */
RailInfo::RailInfo()
{
    StringList = 0;
}

/** Throw the rails of the set away. */
RailInfo::~RailInfo()
{
    Clear();
}

/** Put an empty string at the end of the set and return it. */
RailString *RailInfo::NewString()
{
    CurrentString = new RailString;
    if (StringList == 0)
    {
        StringList = CurrentString;
        return CurrentString;
    }

    RailString *string = StringList;
    while (string->Next != 0)
    {
        string = string->Next;
    }
    return string->Next = CurrentString;
}

/** Throw every string away. */
void RailInfo::Clear()
{
    RailString *string = StringList;
    RailString *next_string;
    while (string != 0)
    {
        next_string = string->Next;
        delete string;
        string = next_string;
    }
    StringList = 0;
}

/** Return the number of strings in the set. */
Sint32 RailInfo::CountStrings()
{
    Sint32 count = 0;
    RailString *string = StringList;
    while (string != 0)
    {
        string = string->Next;
        count++;
    }
    return count;
}

/** Count the points of all strings and find their bounds, and return the total. */
Sint32 RailInfo::CountPoints()
{
    Sint32 count = 0;
    RailString *string = StringList;
    while (string != 0)
    {
        count += string->CountPoints();
        string = string->Next;
    }
    return count;
}

/**
 * Put a string into the set.  It is first merged with the strings here as often
 * as possible, and goes to the end of the list when it touches none of them any
 * more.  A loop that a merge splits off is put into the set in the same way.
 *
 * @param new_string  The string.
 * @param debugify  Whether to print what is done.
 */
void RailInfo::MergeAdd(RailString *new_string, bool debugify)
{
    RailString *merge_list = new_string;

    merge_list->Next = 0;
    while (merge_list != 0)
    {
        RailString *merge_list_next = merge_list->Next;
        bool repeat_merge = true;
        while (repeat_merge)
        {
            if (StringList == 0)
            {
                if (debugify)
                    printf(" Added string\n");
                StringList = merge_list;
                merge_list->Next = 0;
                break;
            }

            RailString *string = StringList;
            RailString *prev = 0;
            while (string != 0)
            {
                if (merge_list->MergeString(string, debugify))
                {
                    if (debugify)
                        printf(" Merged string\n");
                    if (prev != 0)
                        prev->Next = string->Next;
                    else
                        StringList = string->Next;
                    // A mistake of the original: the string has no points any more but still
                    // counts them, so deleting it follows a null pointer.
                    string->PointList = 0;
                    delete string;
                    RailString *branch = merge_list->SplitString();
                    if (branch != 0)
                    {
                        branch->Next = merge_list_next;
                        merge_list_next = branch;
                    }
                    break;
                }

                prev = string;
                if (string->Next == 0)
                {
                    if (debugify)
                        printf(" Added string\n");
                    repeat_merge = false;
                    string->Next = merge_list;
                    merge_list->Next = 0;
                    break;
                }
                string = string->Next;
            }
        }
        merge_list = merge_list_next;
    }
}
