// GENOBJS.cpp -- What the park generator works with: source models and the
// models made of them, the grids that show gaps, pungee pits, and rails

#include "DOUBLEBUFFER.h"
#include "EDITORMEMORY.h"
#include "EDITORGLOBAL.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "EDITORPIECES.h"
#include "FACEREMOVAL.h"
#include "GAPPIECE.h"
#include "LEVELGENERATOR.h"
#include "LEVELEDITOR.h"
#include "LOADINGSCREEN.h"
#include "M3D.h"
#include "M3DFACE.h"
#include "M3DMATHS.h"
#include "M3DINITSTATE.h"
#include "MAIN.h"
#include "MEM.h"
#include "MODELBOUNDS.h"
#include "PUNGEETRIGGER.h"
#include "RAILSET.h"
#include "RAILSTRING.h"
#include "SMODEL.h"
#include "TYPES.h"
#include "UTILS.h"
#include <INLINE_C.H>
#include <LIBGTE.H>

/** Areas that mark an entry of the output-face pool. */
enum { FACE_IS_DEAD = -9999, FACE_AREA_NOT_SET = -8888 };

/** A model that is short of a whole cell by fewer units than this still fills it. */
enum { CellTolerance = 4 };

/** Bits of the upright planes that all corners of a face are in. */
enum { PlaneOfSameZ = 1, PlaneOfSameX = 2 };

/** Sizes of the lighting tables, and the level of a color that mixing leaves as it is. */
enum { LIGHTBITS = 10, LIGHT_VALUE_CAP = 1 << LIGHTBITS, COLOR_LEVELS = 256, NEUTRAL_LEVEL = 128 };

/** A face with less area left than this is hidden. */
enum { SmallestFaceArea = 301 };

/**
 * Start without blocks of source faces.
 *
 * @param first  True when the generator starts, false when it loads another set
 *               of models. Nothing depends on it.
 */
void EditorInModel::InitFaceBlocks(bool first)
{
    for (Sint32 i = 0; i < MAX_FACE_BLOCKS; i++)
    {
        spFaceBlock[i] = 0;
    }
    sCurrentFaceBlock = 0;
}

/** Give the memory of all the blocks of source faces back. */
void EditorInModel::FreeFaceBlocks(void)
{
    for (Sint32 i = 0; i < sCurrentFaceBlock; i++)
    {
        Mem_Delete(spFaceBlock[i]);
        spFaceBlock[i] = 0;
    }
    if (spFaceBlock[sCurrentFaceBlock] != 0)
    {
        Mem_Delete(spFaceBlock[sCurrentFaceBlock]);
        spFaceBlock[sCurrentFaceBlock] = 0;
    }
    sCurrentFaceBlock = 0;
}

/** Return the next free source face, from a new block if there is none yet. */
ModelFace *EditorInModel::NewModelFace(void)
{
    if (spFaceBlock[sCurrentFaceBlock] == 0)
    {
        spFaceBlock[sCurrentFaceBlock] = (ModelFaceBlock *)Mem_New(sizeof(ModelFaceBlock), SMALLHEAP, 1);
        spFaceBlock[sCurrentFaceBlock]->current = 0;
    }

    ModelFace *face = &spFaceBlock[sCurrentFaceBlock]->mf[spFaceBlock[sCurrentFaceBlock]->current];
    spFaceBlock[sCurrentFaceBlock]->current++;
    if (spFaceBlock[sCurrentFaceBlock]->current >= ModelFaceBlock::NumFaces)
    {
        sCurrentFaceBlock++;
    }
    return face;
}

/** Make an empty source model. */
EditorInModel::EditorInModel()
{
}

/** Throw the rails of the source model away. */
EditorInModel::~EditorInModel()
{
    KillModelInfo();
}

/** Throw the rails of the source model away.  Its faces stay in their blocks. */
void EditorInModel::KillModelInfo()
{
    delete railInfo;
    railInfo = 0;
}

/**
 * Take in the model of a piece.
 *
 * Derives the size in squares and slots and the distances from the origin to
 * the sides from the model's bounding box, fetches the piece flags, makes a
 * list of the faces that stand upright and parallel to a side, turned into
 * the plane of that side, and allocates an empty set of rails.  A piece that
 * does not raise the floor takes one slot, and pieces that keep all their faces
 * get no list.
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
    if (h <= 0)
    {
        h = 1;
    }
    realH = (ymax - ymin + LevelGenerator::GridCellHeight - CellTolerance) / LevelGenerator::GridCellHeight;
    if (realH < 0)
    {
        realH = 0;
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

    Faces = 0;
    ModelFace *last_face = 0;
    Sint32 NumVertices = mModel->NumVertices;
    Sint32 NumNormals = mModel->NumNormals;
    Sint32 NumFaces = mModel->NumFaces;
    SFace *pFace = FirstFace(mModel, NumVertices, NumNormals);
    bool needs_faces = true;
    if (flags & PIECEFLAG_NOFACEREMOVAL)
    {
        needs_faces = false;
    }

    for (Sint32 j = 0; j < NumFaces && needs_faces; j++)
    {
        Uint8 *indices = pFace->vertexIndices;
        Sint32 bytes = pFace->bytes;
        SFace *psxFace = pFace;
        pFace = NextFace(pFace, bytes);

        SVector point[ModelFace::MaxCorners + 1];
        SVECTOR *verts = mModel->Vertices;
        for (Sint32 i = 0; i < ModelFace::MaxCorners; i++)
        {
            Sint32 index = indices[i];
            point[i].vx = verts[index].vx;
            point[i].vz = verts[index].vz;
            point[i].vy = verts[index].vy;
        }

        // PlaneOfSameX stays while all corners have the same X, give or take one unit, and
        // PlaneOfSameZ while they have the same Z.
        char plane = PlaneOfSameX | PlaneOfSameZ;
        Sint32 x = point[0].vx;
        Sint32 z = point[0].vz;
        for (Sint32 i = 1; i < ModelFace::MaxCorners; i++)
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

        Sint32 orientation;
        if (plane == 0)
        {
            orientation = NoSide;
        }
        else
        {
            if ((plane & PlaneOfSameX) != 0)
            {
                plane = PlaneOfSameX;
            }
            else
            {
                plane = PlaneOfSameZ;
            }

            // A triangle repeats its third corner.
            Sint32 numVerts = 4;
            if (point[3].vx == point[2].vx && point[3].vy == point[2].vy && point[3].vz == point[2].vz)
            {
                numVerts = 3;
            }

            for (Sint32 i = 0; i < numVerts; i++)
            {
                SVector temp = point[i];
                switch (plane)
                {
                case PlaneOfSameX:
                    orientation = SideLowX;
                    point[i].vx = temp.vz;
                    point[i].vz = temp.vx;
                    break;
                case PlaneOfSameZ:
                    orientation = SideLowZ;
                    point[i].vz = -temp.vz;
                    break;
                }
            }

            // The corners of the model are in the order of a strip.
            if (numVerts == 4)
            {
                SVector temp = point[3];
                point[3] = point[2];
                point[2] = temp;
            }

            point[numVerts] = point[0];
            Sint32 dir = (point[1].vx - point[0].vx) * (point[2].vy - point[1].vy) - (point[1].vy - point[0].vy) * (point[2].vx - point[1].vx);
            if (dir < 0)
            {
                dir = 0;
            }
            else
            {
                dir = SideHigh;
            }
            orientation |= dir;

            for (Sint32 i = 0; i < numVerts; i++)
            {
                if (dir == 0)
                {
                    point[i].vx = -point[i].vx;
                    point[i].vz = -point[i].vz;
                }
            }

            ModelFace *face = NewModelFace();
            face->orientation = orientation;
            face->numVerts = numVerts;
            face->psxFace = psxFace;
            face->next = 0;
            for (Sint32 i = 0; i < ModelFace::MaxCorners + 1; i++)
            {
                face->verts[i] = point[i];
            }

            if (last_face == 0)
            {
                Faces = face;
            }
            else
            {
                last_face->next = face;
            }
            last_face = face;
        }
    }

    railInfo = new RailSet;
}

/**
 * Make the faces of the piece that have either transparency bit see-through,
 * or solid.
 *
 * @param on  Whether they become see-through.
 */
void EditorInModel::SetTransparency(bool on)
{
    Sint32 NumFaces = mModel->NumFaces;
    Sint32 NumVertices = mModel->NumVertices;
    Sint32 NumNormals = mModel->NumNormals;
    SFace *pFace = FirstFace(mModel, NumVertices, NumNormals);

    for (Sint32 i = 0; i < NumFaces; i++)
    {
        Sint32 bytes = pFace->bytes;
        if ((pFace->Flags & FACEFLAGS_TRANSPARENCY) != 0)
        {
            if (on)
            {
                pFace->Flags |= FACEFLAGS_TRANSPARENT;
                pFace->Flags &= ~FACEFLAGS_TRANSRATELO;
            }
            else
            {
                pFace->Flags &= ~FACEFLAGS_TRANSPARENT;
                pFace->Flags |= FACEFLAGS_TRANSRATELO;
            }
        }
        pFace = NextFace(pFace, bytes);
    }
}

/**
 * Hang the lights of the park's theme and size over it, make the lighting
 * tables, and allocate the pool of output faces.
 */
void EditorOutModel::Init(void)
{
    Sint32 index = GenerateThemeNumber * NUM_PARK_SIZES + GridSizeIndex;

    NumLights = TheLightInfo[index].numLights;
    DaMix = TheLightInfo[index].mix;
    LightIntensity = TheLightInfo[index].intensity;
    FallOff = TheLightInfo[index].falloff;

    for (Sint32 i = 0; i < NumLights; i++)
    {
        LightLoc[i].vx = (-(GridSizeX >> 1) + TheLightInfo[index].lightLoc[i].x) * LevelGenerator::GridCellWidth;
        LightLoc[i].vz = ((GridSizeZ >> 1) - TheLightInfo[index].lightLoc[i].z) * LevelGenerator::GridCellWidth;
        LightLoc[i].vy = -1000;
        LightVect[i].vx = 0;
        LightVect[i].vy = ONE;
        LightVect[i].vz = 0;
    }

    SetupLightingTables();

    FaceBuf = (ModelFace2 *)Mem_New(NumPoolFaces * sizeof(ModelFace2), SMALLHEAP, 1);
    for (Sint32 i = 0; i < NumPoolFaces; i++)
    {
        FaceBuf[i].area = FACE_IS_DEAD;
    }
    CurrentFace = 0;
    NumUsedFaces = 0;
}

/**
 * Make the table that turns an intensity into light, weaker by the fall-off,
 * and the one that mixes light into the color of a corner.
 */
void EditorOutModel::SetupLightingTables(void)
{
    if (IntensityLookup)
    {
        Mem_Delete(IntensityLookup);
    }
    IntensityLookup = (Uint8 *)Mem_New(LIGHT_VALUE_CAP, BIGHEAP, 1);
    for (Sint32 i = 0; i < LIGHT_VALUE_CAP; i++)
    {
        Sint32 color = (LIGHT_VALUE_CAP - 1) - (((LIGHT_VALUE_CAP - 1) - i) * FallOff) / 10;
        color /= 4;
        if (color < 0)
        {
            color = 0;
        }
        IntensityLookup[i] = color;
    }

    if (MixLookup)
    {
        Mem_Delete(MixLookup);
    }
    MixLookup = (Uint8 *)Mem_New(COLOR_LEVELS, BIGHEAP, 1);
    for (Sint32 i = 0; i < COLOR_LEVELS; i++)
    {
        MixLookup[i] = ((i - NEUTRAL_LEVEL) * DaMix + NEUTRAL_LEVEL * 100) / 100;
    }
}

/** Give the memory of the lighting tables and the pool of output faces back. */
void EditorOutModel::Cleanup(void)
{
    Mem_Delete(IntensityLookup);
    IntensityLookup = 0;
    Mem_Delete(MixLookup);
    MixLookup = 0;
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

    NumUsedFaces++;
    ModelFace2 *face = &FaceBuf[CurrentFace++];
    face->alive = true;
    face->orientation = NoSide;
    face->area = FACE_AREA_NOT_SET;
    face->next = 0;
    face->sourceFace = 0;
    return face;
}

/**
 * Return how many output faces are left, not counting NumSpareFaces that are
 * held back, or 0 while those are being used.
 */
Sint32 EditorOutModel::GetNumAvailableFaces(void)
{
    Sint32 num = NumPoolFaces - NumSpareFaces - NumUsedFaces;
    if (num < 0 && num > -NumSpareFaces)
    {
        num = 0;
    }
    return num;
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
        source_face = source_face->next;
    }

    RealHCell = source->realH;
    if (IsAFloorPiece(source->mIndex))
    {
        IsFloor = true;
    }
    else
    {
        IsFloor = false;
    }
    TargetModel = 0;
    FaceRemovalRequest = CompareVisibleFaces;
    RestoreFacesRequest = false;
    DeleteModelRequest = false;
    mpGapPiece = 0;
}

/** Give the faces of the model back to the pool. */
EditorOutModel::~EditorOutModel()
{
    while (Faces != 0)
    {
        Faces->area = FACE_IS_DEAD;
        Faces = Faces->next;
        NumUsedFaces--;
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
static inline void RemoveSharedArea(EditorOutModel *model1, EditorOutModel *model2, ModelFace2 *face1, ModelFace2 *face2, Uint8 facing)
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
        if (!(orientation[i] & SideAlongZ)) orientation[i] = SideHighX - orientation[i];
        orientation[i] = (orientation[i] + model[i]->Rot) & SideMask;
        if (!(orientation[i] & SideAlongZ)) orientation[i] = SideHighX - orientation[i];
        face[i]->orientation = orientation[i];
    }

    if (orientation[1] != facing || (orientation[0] & SideHigh) == (facing & SideHigh) || (orientation[0] & SideAlongZ) != (facing & SideAlongZ)) return;

    for (Sint32 index = 0; index < 2; index++)
    {
        FP *fp;
        FP *last_fp;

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
                fp->pt.vz = model[index]->X - face[index]->sourceFace->verts[i].vz;
                fp->pt.vx = model[index]->Z - face[index]->sourceFace->verts[i].vx;
                break;
            case SideLowZ:
                fp->pt.vx = model[index]->X - face[index]->sourceFace->verts[i].vx;
                fp->pt.vz = model[index]->Z + face[index]->sourceFace->verts[i].vz;
                break;
            case SideHighX:
                fp->pt.vz = model[index]->X + face[index]->sourceFace->verts[i].vz;
                fp->pt.vx = model[index]->Z + face[index]->sourceFace->verts[i].vx;
                break;
            case SideHighZ:
                fp->pt.vx = model[index]->X + face[index]->sourceFace->verts[i].vx;
                fp->pt.vz = model[index]->Z - face[index]->sourceFace->verts[i].vz;
                break;
            }

            fp->pt.vy = model[index]->Y + face[index]->sourceFace->verts[i].vy;
        }

        fp->next = fp_list[index];

        if (!(orientation[index] & SideHigh))
        {
            last_fp = 0;
            fp = fp_list[index];
            do
            {
                FP *next = fp->next;
                if (last_fp != 0) fp->next = last_fp;
                last_fp = fp;
                fp = next;
            } while (fp != fp_list[index]);
            fp->next = last_fp;
        }

        if (face[index]->area == FACE_AREA_NOT_SET) face[index]->area = GetArea(fp_list[index]);
    }

    sub_area = GetEmbeddedArea(fp_list[0], fp_list[1]);

    orig_area = face1->area;
    face1->area = orig_area - sub_area;
    if (face1->area < SmallestFaceArea || face1->area <= (orig_area >> 5)) face1->alive = false;

    orig_area = face2->area;
    face2->area = orig_area - sub_area;
    if (face2->area < SmallestFaceArea || face2->area <= (orig_area >> 5)) face2->alive = false;
}

/**
 * Hide the faces of this model and a neighbor that cover each other.
 *
 * When one of the two models asks for it (CompareAllFaces), all faces are
 * compared, and those that are still visible are measured again; otherwise only
 * the faces that are still visible are compared.
 *
 * @param neighbor  Model next to this one.
 * @param orientation  Side that the faces of the neighbor must look to.
 */
void EditorOutModel::RemoveSomeHiddenFaces(EditorOutModel *neighbor, Sint32 orientation)
{
    if (FaceRemovalRequest == CompareAllFaces || neighbor->FaceRemovalRequest == CompareAllFaces)
    {
        ModelFace2 *faceA;
        ModelFace2 *faceB;

        for (faceB = neighbor->Faces; faceB != 0; faceB = faceB->next)
        {
            if (faceB->alive) faceB->area = FACE_AREA_NOT_SET;
        }

        for (faceA = Faces; faceA != 0; faceA = faceA->next)
        {
            if (faceA->alive) faceA->area = FACE_AREA_NOT_SET;

            for (faceB = neighbor->Faces; faceB != 0; faceB = faceB->next)
            {
                RemoveSharedArea(this, neighbor, faceA, faceB, orientation);
            }
        }
    }
    else
    {
        ModelFace2 *faceA;
        ModelFace2 *faceB;

        for (faceA = Faces; faceA != 0; faceA = faceA->next)
        {
            if (!faceA->alive) continue;

            for (faceB = neighbor->Faces; faceB != 0; faceB = faceB->next)
            {
                if (!faceB->alive) continue;

                RemoveSharedArea(this, neighbor, faceA, faceB, orientation);
            }
        }
    }
}

/**
 * Hide the faces that this model and the models next to it cover from each
 * other. Models that keep their faces and floor pieces are left alone, and a
 * pair is only looked at when one of the two asks for it.
 *
 * The neighbors in front of mFirstEasternNeighbor touch the side toward the
 * higher rows of squares, the others the side toward the higher columns. The
 * faces of pools look inward, so the opposite sides of them are compared.
 */
void EditorOutModel::RemoveAllHiddenFaces(void)
{
    if ((SourceModel->flags & PIECEFLAG_NOFACEREMOVAL) != 0) return;
    if (IsAFloorPiece(SourceModel->mIndex)) return;

    for (Sint32 i = 0; i < NumNeighbors; i++)
    {
        if ((Neighbors[i]->SourceModel->flags & PIECEFLAG_NOFACEREMOVAL) == 0 && !IsAFloorPiece(Neighbors[i]->SourceModel->mIndex) &&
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
    SModel *pModel = SourceModel->mModel;
    Sint32 num_faces = pModel->NumFaces;
    SFace *pFace = FirstFace(pModel, NumVertices, NumNormals);

    for (Sint32 i = 0; i < num_faces; i++)
    {
        Sint32 bytes = pFace->bytes;
        bool copy_it = true;
        if (game_build && source_face && source_face->psxFace == pFace)
        {
            copy_it = out_face->alive;
            source_face = source_face->next;
            out_face = out_face->next;
        }
        if (copy_it)
        {
            size_of_faces += bytes;
            NumFaces++;
        }
        pFace = NextFace(pFace, bytes);
    }

    Size = size_to_faces + size_of_faces;
    return Size;
}

/**
 * Write the generated model: a copy of the piece, turned the way it stands in
 * the park.
 *
 * Hidden faces are left out in a level to skate in, and invisible in the
 * editor.  Kinds of ground that depend on the theme are exchanged.  Every corner
 * is lit by the lights over the park: the light of each one falls off with the
 * square of its distance in X and Z.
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

    SVECTOR *vertex = TargetModel->Vertices;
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

    SVECTOR *normal = vertex + NumVertices;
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

    SFace *pFace = (SFace *)((char *)pModel + size_to_faces);
    ModelFace *face = SourceModel->Faces;
    ModelFace2 *test_face = Faces;
    Sint32 num_faces = SourceModel->mModel->NumFaces;
    for (Sint32 j = 0; j < num_faces; j++)
    {
        bool copy_it = true;
        bool make_invisible = false;
        Sint32 bytes = pFace->bytes;

        if (face != 0 && face->psxFace == pFace)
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
            face = face->next;
            test_face = test_face->next;
        }

        if (copy_it)
        {
            Mem_Copy(pData, pFace, bytes);
            if (make_invisible)
            {
                M3dFace_Header(pData).Flags &= ~FACEFLAGS_TRANSPARENCY;
            }
            M3dFace_Header(pData).Flags |= FACEFLAGS_VERTEXCOLOURS;

            Uint16 *pSurfaceFlags = &M3dFace_Header(pData).surfaceFlags;
            Sint32 terrain = (*pSurfaceFlags & FU_TERRAIN) >> FU_TERRAINSHIFT;
            // These six numbers stand for the materials of the theme. EditorSwapTerrain has a row for each, in this order.
            bool swap_terrain = true;
            switch (terrain)
            {
            case 1: terrain = EditorSwapTerrain[0][GenerateThemeNumber]; break;
            case 4: terrain = EditorSwapTerrain[1][GenerateThemeNumber]; break;
            case 8: terrain = EditorSwapTerrain[2][GenerateThemeNumber]; break;
            case 6: terrain = EditorSwapTerrain[3][GenerateThemeNumber]; break;
            case 5: terrain = EditorSwapTerrain[4][GenerateThemeNumber]; break;
            case 14: terrain = EditorSwapTerrain[5][GenerateThemeNumber]; break;
            default: swap_terrain = false; break;
            }
            if (swap_terrain)
            {
                *pSurfaceFlags = (*pSurfaceFlags & ~FU_TERRAIN) | (terrain << FU_TERRAINSHIFT);
            }

            Uint8 *indices = M3dFace_Header(pData).vertexIndices;
            Uint8 *pColor = M3dFace_Intensities(M3dFace_Header(pData));
            Sint32 num_corners = 4;
            if (M3dFace_Header(pData).Flags & FACEFLAGS_TRIANGLE)
            {
                num_corners = 3;
            }
            for (Sint32 vert = 0; vert < num_corners; vert++)
            {
                Sint32 color = 0;
                Sint32 index = indices[vert];
                for (Sint32 lt = 0; lt < NumLights; lt++)
                {
                    Vector light;
                    Vector VSqd;

                    light.vx = X + vertex[index].vx - LightLoc[lt].vx;
                    light.vz = Z + vertex[index].vz - LightLoc[lt].vz;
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
                        add_color = (LightIntensity << LIGHTBITS) / r_squared;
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

            pData += bytes;
        }
        pFace = NextFace(pFace, bytes);
    }

    TargetModel->NumFaces = NumFaces;
    if (SourceModel->flags & PIECEFLAG_POOLPIECE)
    {
        TargetModel->Flags |= MODELFLAGS_VIDEO;
    }
    if (SourceModel->flags & PIECEFLAG_GAMEINVISIBLE)
    {
        TargetModel->Flags |= MODELFLAGS_INVISIBLE;
    }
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
void EditorOutModel::UnhideSharedFaces(bool unhide, EditorOutModel *wire_model, Uint8 against)
{
    if ((SourceModel->flags & PIECEFLAG_POOLPIECE) != 0) return;

    ModelFace *source_face = SourceModel->Faces;
    ModelFace2 *out_face = Faces;
    SFace *pFace = FirstFace(TargetModel, TargetModel->NumVertices, TargetModel->NumNormals);
    SModel *pModel = SourceModel->mModel;
    SFace *pSourceFace = FirstFace(pModel, pModel->NumVertices, pModel->NumNormals);
    Sint32 num_faces = pModel->NumFaces;

    if (!unhide)
    {
        for (Sint32 i = 0; i < num_faces; i++)
        {
            if (source_face != 0 && source_face->psxFace == pSourceFace)
            {
                if (!out_face->alive)
                {
                    pFace->Flags &= ~FACEFLAGS_TRANSRATELO;
                }
                out_face = out_face->next;
                source_face = source_face->next;
            }
            pFace = NextFace(pFace, pFace->bytes);
            pSourceFace = NextFace(pSourceFace, pSourceFace->bytes);
        }
    }
    else
    {
        for (Sint32 i = 0; i < num_faces; i++)
        {
            bool is_hidden_face = false;
            bool is_outer_face = false;
            if (source_face != 0 && source_face->psxFace == pSourceFace)
            {
                is_outer_face = true;
                is_hidden_face = !out_face->alive;
            }
            if (is_hidden_face && (out_face->orientation & SideAlongZ) == (against & SideAlongZ) && (out_face->orientation & SideHigh) != (against & SideHigh))
            {
                pFace->Flags |= FACEFLAGS_TRANSRATELO;
            }
            if (is_outer_face)
            {
                out_face = out_face->next;
                source_face = source_face->next;
            }
            pFace = NextFace(pFace, pFace->bytes);
            pSourceFace = NextFace(pSourceFace, pSourceFace->bytes);
        }
    }
}

/**
 * Give the whole model one blue color, or its own colors back.
 *
 * @param on  Whether the model is lit up.
 * @param brightness  Amount of blue; the red and green are a quarter of it.
 */
void EditorOutModel::SetHighlight(bool on, Sint32 brightness)
{
    if (on)
    {
        TargetItem->Flags = ITEMFLAGS_RGB;
        TargetItem->RGB = (brightness << 16) + ((brightness >> 2) << 8) + (brightness >> 2);
    }
    else
    {
        TargetItem->Flags = 0;
        TargetItem->RGB = 0;
    }
}

/** The grid of a gap has this many squares along each side, with a face for each side of a square. */
enum {
    WIDTH_IN_SQUARES = 6,
    GAP_GRID_POINTS = WIDTH_IN_SQUARES + 1,
    GAP_GRID_FACES = WIDTH_IN_SQUARES * WIDTH_IN_SQUARES * 2,
    GAP_GRID_HEIGHT = 4080,
    /** The grid begins this far below the bottom of the model. */
    GAP_GRID_BELOW = 16
};

/** Color of the lines of gaps and pungee pits. */
enum { GridColorRedGreen = 0x8080, GridColorBlue = 0xff };

/** An untextured face as a row of halfwords, two values to each where they are bytes. */
struct PackedFlatFace
{
    Sint16 flags;
    Sint16 bytes;
    Sint16 corners01;
    Sint16 corners23;
    Sint16 redGreen;
    Sint16 blueCode;
    Sint16 normal;
    Sint16 surfaceFlags;
};

/** Start a gap piece that has no place yet. */
GapPiece::GapPiece()
{
    mpModel = 0;
    mpOppositeGap = 0;
    mIsStart = false;
    mpNext = 0;
    TargetModel = 0;
    TargetItem = 0;
    mActive = true;
    mIsShown = false;
}

/** The generated model stays in the level. */
GapPiece::~GapPiece()
{
}

/**
 * Find the ends of the line of the gap: along one side of the model, longer
 * on both sides by some squares, just below the bottom of the model.
 *
 * @param side  The side of the model, a GapSide.
 * @param extend_left  Squares that are added at one end.
 * @param extend_right  Squares that are added at the other end.
 */
void GapPiece::SetDimensions(Sint32 side, Sint32 extend_left, Sint32 extend_right)
{
    mY = -mpModel->YCell * LevelGenerator::GridCellHeight + GAP_GRID_BELOW;
    mFacing = side;

    Sint32 x = ((-GridSizeX >> 1) + mpModel->XCell) * LevelGenerator::GridCellWidth;
    Sint32 z = ((GridSizeZ >> 1) - mpModel->ZCell) * LevelGenerator::GridCellWidth;
    Sint32 width = mpModel->WCell * LevelGenerator::GridCellWidth;
    Sint32 length = mpModel->LCell * LevelGenerator::GridCellWidth;
    extend_left *= LevelGenerator::GridCellWidth;
    extend_right *= LevelGenerator::GridCellWidth;

    switch (side)
    {
    case GapAtHighX:
        mX0 = x + width;
        mZ0 = z - length - extend_left;
        mX1 = x + width;
        mZ1 = z + extend_right;
        break;
    case GapAtHighZ:
        mX0 = x - extend_right;
        mZ0 = z;
        mX1 = x + width + extend_left;
        mZ1 = z;
        break;
    case GapAtLowX:
        mX0 = x;
        mZ0 = z - length - extend_right;
        mX1 = x;
        mZ1 = z + extend_left;
        break;
    case GapAtLowZ:
        mX0 = x - extend_left;
        mZ0 = z - length;
        mX1 = x + width + extend_right;
        mZ1 = z - length;
        break;
    }
    mW = mX1 - mX0;
    mL = mZ1 - mZ0;
}

/** Find out where the parts of the model go, and return its size. */
Sint32 GapPiece::GetModelDataSize(void)
{
    mSizeToVerts = ModelFaceOffset(0, 0);
    mNumNormals = GAP_GRID_FACES;
    mNumVerts = GAP_GRID_POINTS * GAP_GRID_POINTS;
    mSizeToFace = (mNumVerts + mNumNormals) * sizeof(SVECTOR);
    mDataSize = mSizeToVerts + mSizeToFace + GAP_GRID_FACES * sizeof(PackedFlatFace);
    return mDataSize;
}

/**
 * Write the model: an upright grid drawn as lines, hidden until it is asked for.
 *
 * @param pData  Where the model goes.
 * @return Number of bytes written.
 */
Sint32 GapPiece::CreateModelData(char *pData)
{
    SModel *pModel = (SModel *)pData;
    SVECTOR *pVertices = (SVECTOR *)(pData + mSizeToVerts);

    TargetModel = pModel;
    pModel->Flags = MODELFLAGS_WIREFRAME | MODELFLAGS_NONCOLLIDABLE | MODELFLAGS_NEWBOX;
    if (!mActive || !mIsShown)
    {
        pModel->Flags = MODELFLAGS_WIREFRAME | MODELFLAGS_INVISIBLE | MODELFLAGS_NONCOLLIDABLE | MODELFLAGS_NEWBOX;
    }
    pModel->NumVertices = mNumVerts;
    pModel->NumNormals = mNumNormals;
    pModel->NumFaces = mNumNormals;
    pModel->zMax = M3d_DefaultLODDistance;
    pModel->NextLOD = SModel_NoNextLOD;
    BuildModelPoints();

    Sint32 pointsPerRow = GAP_GRID_POINTS;
    PackedFlatFace *pFace = (PackedFlatFace *)(pVertices + mNumVerts + mNumNormals);
    for (Sint32 row = 0; row < WIDTH_IN_SQUARES; row++)
    {
        for (Sint32 column = 0; column < WIDTH_IN_SQUARES; column++)
        {
            Uint8 topLeft = row * pointsPerRow + column;
            Uint8 topRight = topLeft + 1;
            Uint8 bottomLeft = topLeft + pointsPerRow;
            Uint8 bottomRight = bottomLeft + 1;

            pFace->flags = FACEFLAGS_TRANSRATELO;
            pFace->bytes = sizeof(PackedFlatFace);
            pFace->corners01 = (topRight << 8) + topLeft;
            pFace->corners23 = (bottomRight << 8) + bottomLeft;
            pFace->redGreen = GridColorRedGreen;
            pFace->blueCode = GridColorBlue;
            // A mistake of the original: this is the normal of another square. Those of all
            // squares are equal, so it does not show.
            pFace->normal = row * column * 2 * sizeof(SVECTOR) + sizeof(SVECTOR);
            if (mActive)
            {
                pFace->surfaceFlags = FU_TRIGGERZONE;
            }
            else
            {
                pFace->surfaceFlags = 0;
            }
            pFace++;

            pFace->flags = FACEFLAGS_TRANSRATELO;
            pFace->bytes = sizeof(PackedFlatFace);
            pFace->corners01 = (topLeft << 8) + topRight;
            pFace->corners23 = (bottomLeft << 8) + bottomRight;
            pFace->redGreen = GridColorRedGreen;
            pFace->blueCode = GridColorBlue;
            pFace->normal = row * column * 2 * sizeof(SVECTOR);
            if (mActive)
            {
                pFace->surfaceFlags = FU_TRIGGERZONE;
            }
            else
            {
                pFace->surfaceFlags = 0;
            }
            pFace++;
        }
    }
    return mDataSize;
}

/** Place the points and the normals of the grid, its bounds and its item. */
void GapPiece::BuildModelPoints(void)
{
    SModel *pModel = TargetModel;
    SVECTOR *pVertex = (SVECTOR *)((char *)pModel + mSizeToVerts);
    ModelBounds *bounds = Model_Bounds(pModel);

    Sint32 xCenter = (mX0 + mX1) >> 1;
    Sint32 zCenter = (mZ0 + mZ1) >> 1;
    Sint32 x0 = mX0 - xCenter;
    Sint32 x1 = mX1 - xCenter;
    Sint32 z0 = mZ0 - zCenter;
    Sint32 z1 = mZ1 - zCenter;

    bounds->xmax = x0 > x1 ? x0 : x1;
    bounds->xmin = x0 < x1 ? x0 : x1;
    bounds->ymax = 0;
    bounds->ymin = -GAP_GRID_HEIGHT;
    bounds->zmax = z0 > z1 ? z0 : z1;
    bounds->zmin = z0 < z1 ? z0 : z1;
    pModel->Radius = (bounds->xmax + bounds->zmax + GAP_GRID_HEIGHT) << FRACBITS;

    Sint32 xStep = (x1 - x0) / WIDTH_IN_SQUARES;
    Sint32 zStep = (z1 - z0) / WIDTH_IN_SQUARES;
    Sint32 y = 0;
    for (Sint32 row = 0; row < GAP_GRID_POINTS; row++)
    {
        Sint32 x = x0;
        Sint32 z = z0;
        for (Sint32 column = 0; column < GAP_GRID_POINTS; column++)
        {
            pVertex->vx = x;
            pVertex->vy = y;
            pVertex->vz = z;
            pVertex->pad = 0;
            x += xStep;
            z += zStep;
            pVertex++;
        }
        y -= GAP_GRID_HEIGHT / WIDTH_IN_SQUARES;
    }

    Sint32 xNormal;
    Sint32 zNormal;
    switch (mFacing)
    {
    case GapAtHighX:
    case GapAtLowX:
        xNormal = ONE;
        zNormal = 0;
        break;
    case GapAtHighZ:
    case GapAtLowZ:
        xNormal = 0;
        zNormal = -ONE;
        break;
    }
    for (Sint32 i = 0; i < mNumNormals; i += 2)
    {
        pVertex[i].vx = xNormal;
        pVertex[i].vy = 0;
        pVertex[i].vz = zNormal;
        pVertex[i].pad = 0;
        pVertex[i + 1].vx = -xNormal;
        pVertex[i + 1].vy = 0;
        pVertex[i + 1].vz = -zNormal;
        pVertex[i + 1].pad = 0;
    }

    // Half of each sum, as a fixed-point number.
    TargetItem->Position.vx = (mX0 + mX1) << (FRACBITS - 1);
    TargetItem->Position.vz = (mZ0 + mZ1) << (FRACBITS - 1);
    TargetItem->Position.vy = mY << FRACBITS;
}

/** Say whether the gap has both of its sides. */
void GapPiece::SetState(bool isActive)
{
    mActive = isActive;
}

/** Show or hide the grid.  Without its other side it stays hidden. */
void GapPiece::SetVisibility(bool visible)
{
    if (visible != mIsShown)
    {
        mIsShown = visible;
        if (visible && mActive)
        {
            TargetModel->Flags &= ~MODELFLAGS_INVISIBLE;
        }
        else
        {
            TargetModel->Flags |= MODELFLAGS_INVISIBLE;
        }
    }
}

/** The area of a pungee pit is one face: its corners and the normal that follows them. */
enum { PungeeVertices = 4, PungeeNormals = 1 };

/** Make the trigger of one pungee pit.  GeneratePungees places it. */
PungeeTrigger::PungeeTrigger()
{
}

/** The generated model stays in the level. */
PungeeTrigger::~PungeeTrigger()
{
}

/** Find out where the parts of the model go, and return its size. */
Sint32 PungeeTrigger::GetModelDataSize(void)
{
    mVertexOffset = ModelFaceOffset(0, 0);
    mFaceOffset = (PungeeVertices + PungeeNormals) * sizeof(SVECTOR);
    mSize = mVertexOffset + mFaceOffset + sizeof(PackedFlatFace);
    return mSize;
}

/**
 * Write the model: a hidden square at the bottom of the pit, two squares wide.
 *
 * @param pData  Where the model goes.
 * @return Number of bytes written.
 */
Sint32 PungeeTrigger::CreateModelData(char *pData)
{
    SModel *pModel = (SModel *)pData;
    SVECTOR *pVertex = (SVECTOR *)(pData + mVertexOffset);
    pModel->Flags = MODELFLAGS_INVISIBLE | MODELFLAGS_NONCOLLIDABLE | MODELFLAGS_NEWBOX;
    pModel->NumVertices = PungeeVertices;
    pModel->NumNormals = PungeeNormals;
    pModel->NumFaces = 1;
    pModel->zMax = M3d_DefaultLODDistance;
    pModel->NextLOD = SModel_NoNextLOD;

    Sint16 *pBox = (Sint16 *)&pModel->Box;
    Sint32 width = LevelGenerator::GridCellWidth;
    Sint32 height = LevelGenerator::GridCellHeight;
    pBox[ModelXMax] = width;
    pBox[ModelXMin] = -width;
    pBox[ModelYMax] = height;
    pBox[ModelYMin] = height;
    pBox[ModelZMax] = width;
    pBox[ModelZMin] = -width;
    pModel->Radius = (pBox[ModelXMax] + pBox[ModelZMax] + pBox[ModelYMax]) << FRACBITS;

    pVertex[0].vx = -width;
    pVertex[0].vy = height;
    pVertex[0].vz = width;
    pVertex[0].pad = 0;
    pVertex[1].vx = width;
    pVertex[1].vy = height;
    pVertex[1].vz = width;
    pVertex[1].pad = 0;
    pVertex[2].vx = -width;
    pVertex[2].vy = height;
    pVertex[2].vz = -width;
    pVertex[2].pad = 0;
    pVertex[3].vx = width;
    pVertex[3].vy = height;
    pVertex[3].vz = -width;
    pVertex[3].pad = 0;
    pVertex[PungeeVertices].vx = 0;
    pVertex[PungeeVertices].vy = -ONE;
    pVertex[PungeeVertices].vz = 0;
    pVertex[PungeeVertices].pad = 0;

    PackedFlatFace *pFace = (PackedFlatFace *)&pVertex[PungeeVertices + PungeeNormals];
    pFace->flags = FACEFLAGS_TRANSRATELO;
    pFace->bytes = sizeof(PackedFlatFace);
    pFace->corners01 = (1 << 8) + 0;
    pFace->corners23 = (3 << 8) + 2;
    pFace->redGreen = GridColorRedGreen;
    pFace->blueCode = GridColorBlue;
    pFace->normal = 0;
    pFace->surfaceFlags = FU_TRIGGERZONE;
    return mSize;
}

/** Points of rails that are no further apart than this on any axis are the same. */
static const Sint32 RAILPOINT_MARGIN = 6;

/** Make a rail point that is in no string and belongs to no model. */
RailPoint::RailPoint()
{
    Next = 0;
    ModelIndex = NoModel;
    Material = 0;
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

    if (dx >= -RAILPOINT_MARGIN && dx <= RAILPOINT_MARGIN && dy >= -RAILPOINT_MARGIN && dy <= RAILPOINT_MARGIN && dz >= -RAILPOINT_MARGIN && dz <= RAILPOINT_MARGIN) return true;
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

/** Throw the points of the string away. */
RailString::~RailString()
{
    RailPoint *point = PointList;
    while (point != 0)
    {
        RailPoint *next_point = point->Next;
        delete point;
        point = next_point;
        if (point == PointList)
        {
            break;
        }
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
    if (!IsLoop) return;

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
        cross = (a->Pos.vx - center.vx) * (b->Pos.vz - a->Pos.vz) - (a->Pos.vz - center.vz) * (b->Pos.vx - a->Pos.vx);
        if (cross > 0) return;
        a = b;
    } while (cross == 0);

    ReverseString();
}

/** Turn the order of the points around. */
void RailString::ReverseString(void)
{
    RailPoint *last = 0;
    RailPoint *point = PointList;
    while (point != 0)
    {
        RailPoint *next = point->Next;
        point->Next = last;
        last = point;
        point = next;
        if (point == PointList)
        {
            break;
        }
    }
    if (IsLoop)
    {
        PointList->Next = last;
    }
    else
    {
        PointList = last;
    }
}

/**
 * Copy the rail of a piece to where the piece stands in the park.
 *
 * @param from  Rail of the piece.
 * @param xoff  X of the place where the piece stands.
 * @param yoff  Its Y.
 * @param zoff  Its Z.
 * @param rot  Quarter turns of the piece.
 * @param out_model_index  Number in the park of the model with the rail.
 */
void RailString::CopyString(RailString *from, Sint32 xoff, Sint32 yoff, Sint32 zoff, Sint32 rot, Sint32 out_model_index)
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
        copy->ModelIndex = out_model_index;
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

/** Rails are joined where they turn by less than 60 or 45 degrees; these are the cosines. */
enum { HalfCosine = ONE / 2, ObtuseCosine = 2896 };

/**
 * Combine two strings of the same kind where they touch.
 *
 * @param string_from   String that loses its points to this one.
 * @param combine_type  Kind of strings that are combined.
 * @return Whether they were combined; never if one of them is a loop and the
 *         other is not.
 */
bool RailString::AttemptCombineString(RailString *string_from, Uint8 combine_type)
{
    RailPoint *from_points = string_from->PointList;
    RailPoint *points = PointList;
    if (from_points == 0 || points == 0) return false;

    if (BoundsMin.vx - RAILPOINT_MARGIN > string_from->BoundsMax.vx) return false;
    if (string_from->BoundsMin.vx > BoundsMax.vx + RAILPOINT_MARGIN) return false;
    if (BoundsMin.vy - RAILPOINT_MARGIN > string_from->BoundsMax.vy) return false;
    if (string_from->BoundsMin.vy > BoundsMax.vy + RAILPOINT_MARGIN) return false;
    if (BoundsMin.vz - RAILPOINT_MARGIN > string_from->BoundsMax.vz) return false;
    if (string_from->BoundsMin.vz > BoundsMax.vz + RAILPOINT_MARGIN) return false;

    bool combined = false;
    switch (combine_type)
    {
    case COMBINE_TYPE_LOOP:
        if (IsLoop && string_from->IsLoop)
        {
            combined = AttemptCombineLoops(string_from);
        }
        break;
    case COMBINE_TYPE_NONLOOP:
        if (!IsLoop && !string_from->IsLoop)
        {
            combined = AttemptCombineNonLoops(string_from);
        }
        break;
    }
    return combined;
}

/** Say whether two rails turn less than a limit where they meet, seen from above. */
bool DoVectorTest(RailPoint *a, RailPoint *b, RailPoint *c, Sint32 min_cosine);

/**
 * Join two strings that are not loops where an end of one touches an end of
 * the other, unless they turn back or make a sharp corner there.  When the
 * other ends touch too, the string becomes a loop.
 *
 * @param string_from  String that loses its points to this one.
 * @return Whether they were joined.
 */
bool RailString::AttemptCombineNonLoops(RailString *string_from)
{
    RailPoint *from_first = string_from->PointList;
    RailPoint *to_first = PointList;

    RailPoint *before_from_last = 0;
    RailPoint *from_last = from_first;
    while (from_last->Next != 0)
    {
        before_from_last = from_last;
        from_last = from_last->Next;
    }

    RailPoint *to_last = to_first;
    RailPoint *before_to_last = 0;
    while (to_last->Next != 0)
    {
        before_to_last = to_last;
        to_last = to_last->Next;
    }

    if (from_first->Compare(to_first) || from_last->Compare(to_last))
    {
        from_last = from_first;
        before_from_last = from_last->Next;
        string_from->ReverseString();
        from_first = string_from->PointList;
    }

    if (to_first->Compare(from_last))
    {
        if (before_from_last->Compare(to_first->Next)) return false;
        if (!DoVectorTest(before_from_last, from_last, to_first->Next, HalfCosine)) return false;

        from_last->Next = to_first->Next;
        from_last->Material = to_first->Material;
        from_last->ModelIndex = to_first->ModelIndex;
        delete to_first;
        PointList = from_first;
        if (from_first->Compare(to_last))
        {
            to_last->Next = from_first->Next;
            to_last->Material = from_first->Material;
            to_last->ModelIndex = from_first->ModelIndex;
            PointList = from_first->Next;
            delete from_first;
            IsLoop = true;
        }
        CountPoints();
        string_from->PointList = 0;
        return true;
    }

    if (from_first->Compare(to_last))
    {
        if (before_to_last->Compare(from_first->Next)) return false;
        if (!DoVectorTest(before_to_last, to_last, from_first->Next, HalfCosine)) return false;

        to_last->Next = from_first->Next;
        to_last->Material = from_first->Material;
        to_last->ModelIndex = from_first->ModelIndex;
        delete from_first;
        if (to_first->Compare(from_last))
        {
            from_last->Next = to_first->Next;
            from_last->Material = to_first->Material;
            from_last->ModelIndex = to_first->ModelIndex;
            PointList = to_first->Next;
            delete to_first;
            IsLoop = true;
        }
        CountPoints();
        string_from->PointList = 0;
        return true;
    }
    return false;
}

/** How far the search for a shared part of a string is. */
enum SharedPartSearch { SearchNotShared, SearchFirst, SearchLast, SearchDone };

/** How far the search for the same part in the other string is. */
enum SharedRunSearch { RunNotFound, RunStarted, RunFound, RunBroken };

/**
 * Find the part of two loops that is in both.  It runs in one direction in
 * the first loop and in the other in the second loop.
 *
 * @param a  Point of the first loop, with its shared points marked.
 * @param b  Point of the second loop, with its shared points marked.
 * @param num_a  Number of points in the first loop.
 * @param num_b  Number of points in the second loop.
 * @param a_first  Set to the point of the first loop where the part begins.
 * @param a_last  Set to the point of the first loop where the part ends.
 * @param b_first  Set to the point of the second loop where the part begins.
 * @param b_last  Set to the point of the second loop where the part ends.
 * @return Whether there is such a part.
 */
bool FindSharedPart(RailPoint *a, RailPoint *b, Sint32 num_a, Sint32 num_b, RailPoint **a_first, RailPoint **a_last, RailPoint **b_first, RailPoint **b_last)
{
    Sint32 state = SearchNotShared;
    for (Sint32 i = 0; i < num_a * 2; i++)
    {
        switch (state)
        {
        case SearchNotShared:
            if (!a->IsDoubleLink)
            {
                state = SearchFirst;
            }
            break;
        case SearchFirst:
            if (a->IsDoubleLink && a->Next->IsDoubleLink)
            {
                *a_first = a;
                state = SearchLast;
            }
            break;
        case SearchLast:
            if (!a->IsDoubleLink)
            {
                state = SearchDone;
            }
            else
            {
                *a_last = a;
            }
            break;
        }
        if (state == SearchDone)
        {
            break;
        }
        a = a->Next;
    }
    if (state != SearchDone)
    {
        return false;
    }

    RailPoint *point = b;
    Sint32 b_state = RunNotFound;
    for (Sint32 i = 0; i < num_b * 2; i++)
    {
        switch (b_state)
        {
        case RunNotFound:
            if (point->Compare(*a_last))
            {
                *b_first = point;
                b_state = RunStarted;
            }
            break;
        case RunStarted:
            if (!point->IsDoubleLink)
            {
                b_state = RunBroken;
            }
            else if (point->Compare(*a_first))
            {
                *b_last = point;
                b_state = RunFound;
            }
            break;
        }
        if (b_state == RunFound || b_state == RunBroken)
        {
            break;
        }
        point = point->Next;
    }
    return b_state == RunFound;
}

/**
 * Make one loop of two that share a side: the points between the ends of that
 * side go, and the rest of each loop goes on in the other.
 *
 * @param string_from  Loop that loses its points to this one.
 * @return Whether they were combined.
 */
bool RailString::AttemptCombineLoops(RailString *string_from)
{
    RailPoint *from_points = string_from->PointList;
    RailPoint *to_points = PointList;

    RailPoint *b = from_points;
    for (Sint32 i = 0; i < string_from->NumPoints; i++)
    {
        b->IsDoubleLink = false;
        b = b->Next;
    }

    RailPoint *a = to_points;
    for (Sint32 j = 0; j < NumPoints; j++)
    {
        a->IsDoubleLink = false;
        b = from_points;
        for (Sint32 i = 0; i < string_from->NumPoints; i++)
        {
            if (a->Compare(b))
            {
                a->IsDoubleLink = true;
                b->IsDoubleLink = true;
            }
            b = b->Next;
        }
        a = a->Next;
    }

    RailPoint *to_first = 0;
    RailPoint *to_last = 0;
    RailPoint *from_first = 0;
    RailPoint *from_last = 0;
    if (!FindSharedPart(to_points, from_points, NumPoints, string_from->NumPoints, &to_first, &to_last, &from_first, &from_last) &&
        !FindSharedPart(from_points, to_points, string_from->NumPoints, NumPoints, &from_first, &from_last, &to_first, &to_last))
    {
        return false;
    }

    RailPoint *kill = to_first->Next;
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
    to_first->Material = from_last->Material;
    to_first->ModelIndex = from_last->ModelIndex;
    from_first->Next = to_last->Next;
    from_first->Material = to_last->Material;
    from_first->ModelIndex = to_last->ModelIndex;
    delete from_last;
    delete to_last;

    PointList = to_first;
    CountPoints();
    string_from->PointList = 0;
    return true;
}

/**
 * Join this string to the part of another string that goes on straight from
 * one of its ends.
 *
 * @param string_from  String that loses that part.
 * @param ppNewString  Set to what is left of the other string behind the part, if anything.
 * @return Whether they were joined.
 */
bool RailString::AttemptCreateStraightRun(RailString *string_from, RailString **ppNewString)
{
    if (BoundsMin.vx - RAILPOINT_MARGIN > string_from->BoundsMax.vx) return false;
    if (string_from->BoundsMin.vx > BoundsMax.vx + RAILPOINT_MARGIN) return false;
    if (BoundsMin.vy - RAILPOINT_MARGIN > string_from->BoundsMax.vy) return false;
    if (string_from->BoundsMin.vy > BoundsMax.vy + RAILPOINT_MARGIN) return false;
    if (BoundsMin.vz - RAILPOINT_MARGIN > string_from->BoundsMax.vz) return false;
    if (string_from->BoundsMin.vz > BoundsMax.vz + RAILPOINT_MARGIN) return false;

    RailString *shared = GetSharedObtuseSegments(string_from);
    if (shared != 0)
    {
        string_from->KillSegments(shared, ppNewString);
        CountPoints();
        bool combined = AttemptCombineNonLoops(shared);
        delete shared;
        if (combined) return true;
    }
    return false;
}

/**
 * Split a closed rail loop at the first span that it runs along twice.
 * The points between the ends of the span are thrown away, and what is on
 * each side of it becomes a loop of its own.
 *
 * @return Newly allocated second loop, or null when no valid split is found.
 */
RailString *RailString::SplitLoop(void)
{
    if (!IsLoop) return 0;

    bool scanning = false;
    RailPoint *first1 = 0;
    RailPoint *first2 = 0;
    RailPoint *last1 = 0;
    RailPoint *last2 = 0;
    RailPoint *a = PointList;
    for (Sint32 j = 0; j < NumPoints * 2; j++)
    {
        bool is_double = false;
        RailPoint *b = PointList;
        for (Sint32 i = 0; i < NumPoints; i++)
        {
            if (a->Compare(b) && a != b)
            {
                is_double = true;
                break;
            }
            b = b->Next;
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

    if (first1 == 0) return 0;
    if (last1 == 0) return 0;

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

/**
 * Where the search for the bounds starts, further from the middle of the park than its rails.
 * Only the longest park reaches 10,200 units; its bounds can come out too large, but never
 * too small.
 */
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
        if (point->Pos.vx < BoundsMin.vx) BoundsMin.vx = point->Pos.vx;
        if (point->Pos.vx > BoundsMax.vx) BoundsMax.vx = point->Pos.vx;

        if (point->Pos.vy < BoundsMin.vy) BoundsMin.vy = point->Pos.vy;
        if (point->Pos.vy > BoundsMax.vy) BoundsMax.vy = point->Pos.vy;

        if (point->Pos.vz < BoundsMin.vz) BoundsMin.vz = point->Pos.vz;
        if (point->Pos.vz > BoundsMax.vz) BoundsMax.vz = point->Pos.vz;

        NumPoints++;
        point = point->Next;
        if (point == PointList) break;
    }
    return NumPoints;
}

/**
 * Take the part of this string that is also in another one out of it.  A loop
 * is open after that, and an open string can fall into two.  The points where
 * the part begins and ends stay as the ends of what is left.
 *
 * @param shared  String with the points to look for.
 * @param ppNewString  Set to the string behind the part, or to null.
 * @return Always true.
 */
bool RailString::KillSegments(RailString *shared, RailString **ppNewString)
{
    *ppNewString = 0;

    RailPoint *point = PointList;
    for (;;)
    {
        point->IsDoubleLink = false;
        for (RailPoint *other = shared->PointList; other != 0; other = other->Next)
        {
            if (point->Compare(other))
            {
                point->IsDoubleLink = true;
                break;
            }
        }
        point = point->Next;
        if (point == 0 || point == PointList)
        {
            break;
        }
    }

    Sint32 state = SearchNotShared;
    Sint32 count;
    if (IsLoop)
    {
        count = NumPoints * 2;
    }
    else
    {
        state = SearchFirst;
        count = NumPoints;
    }

    RailPoint *first = 0;
    RailPoint *last = 0;
    point = PointList;
    while (count > 0)
    {
        switch (state)
        {
        case SearchNotShared:
            if (!point->IsDoubleLink)
            {
                state = SearchFirst;
            }
            break;
        case SearchFirst:
            if (point->IsDoubleLink)
            {
                first = point;
                state = SearchLast;
            }
            break;
        case SearchLast:
            if (!point->IsDoubleLink)
            {
                state = SearchDone;
            }
            else
            {
                last = point;
            }
            break;
        }
        point = point->Next;
        count--;
    }

    point = first->Next;
    while (point != last)
    {
        RailPoint *next = point->Next;
        delete point;
        point = next;
    }
    first->Next = 0;

    if (IsLoop)
    {
        IsLoop = false;
        PointList = last;
    }
    else
    {
        if (PointList->Next == 0)
        {
            delete PointList;
            PointList = last;
        }
        if (last->Next == 0)
        {
            delete last;
        }
        else if (PointList != last)
        {
            *ppNewString = new RailString;
            (*ppNewString)->PointList = last;
            (*ppNewString)->CountPoints();
        }
    }
    CountPoints();
    return true;
}

/**
 * Say whether two rails turn less than a limit where they meet, seen from above.
 *
 * @param a  Where the first rail comes from.
 * @param b  Where the rails meet.
 * @param c  Where the second rail goes.
 * @param min_cosine  Cosine of the largest turn.
 * @return Whether the turn is smaller.
 */
bool DoVectorTest(RailPoint *a, RailPoint *b, RailPoint *c, Sint32 min_cosine)
{
    Vector first;
    Vector second;

    first.vx = b->Pos.vx - a->Pos.vx;
    first.vz = b->Pos.vz - a->Pos.vz;
    second.vx = c->Pos.vx - b->Pos.vx;
    second.vz = c->Pos.vz - b->Pos.vz;

    Sint32 first_length = M3dMaths_SquareRoot0(first.vx * first.vx + first.vz * first.vz);
    first.vx = (first.vx << FRACBITS) / first_length;
    first.vz = (first.vz << FRACBITS) / first_length;
    Sint32 second_length = M3dMaths_SquareRoot0(second.vx * second.vx + second.vz * second.vz);
    second.vx = (second.vx << FRACBITS) / second_length;
    second.vz = (second.vz << FRACBITS) / second_length;
    return (first.vx * second.vx + first.vz * second.vz) >> FRACBITS > min_cosine;
}

/**
 * Copy the part of another string that begins at one end of this string and goes
 * on in nearly the same direction.
 *
 * @param other_string  String that is followed.
 * @return New string with the points, or null if there are none.
 */
RailString *RailString::GetSharedObtuseSegments(RailString *other_string)
{
    if (IsLoop) return 0;

    RailPoint *before_last = PointList;
    while (before_last->Next->Next != 0)
    {
        before_last = before_last->Next;
    }

    RailString *shared = new RailString;
    RailPoint *before;
    RailPoint *end;
    RailPoint *from_point;
    RailPoint *point = other_string->PointList;
    while (point != 0)
    {
        if (PointList->Compare(point))
        {
            before = PointList->Next;
            end = PointList;
            from_point = point;
            shared->PointList = new RailPoint;
            *shared->PointList = *from_point;
            shared->PointList->Next = 0;
            break;
        }
        if (before_last->Next->Compare(point))
        {
            before = before_last;
            end = before_last->Next;
            from_point = point;
            shared->PointList = new RailPoint;
            *shared->PointList = *from_point;
            shared->PointList->Next = 0;
            break;
        }
        point = point->Next;
        if (point == other_string->PointList)
        {
            break;
        }
    }

    if (shared->PointList == 0)
    {
        delete shared;
        return 0;
    }

    while (true)
    {
        RailPoint *neighbors[2];
        RailPoint *previous = other_string->PointList;
        while (previous != 0)
        {
            if (previous->Next == from_point)
            {
                break;
            }
            previous = previous->Next;
        }
        // The other string is not cut where it goes on straight itself.
        neighbors[0] = previous;
        neighbors[1] = from_point->Next;
        if (neighbors[0] != 0 && neighbors[1] != 0 && DoVectorTest(neighbors[0], from_point, neighbors[1], ObtuseCosine))
        {
            break;
        }

        Sint32 i;
        for (i = 0; i < 2; i++)
        {
            if (neighbors[i] != 0 && DoVectorTest(before, end, neighbors[i], ObtuseCosine))
            {
                break;
            }
        }
        if (i == 2)
        {
            break;
        }

        RailPoint *new_point = new RailPoint;
        before = end;
        *new_point = *neighbors[i];
        new_point->Next = 0;
        end = new_point;
        from_point = neighbors[i];
        shared->AddPoint(new_point, false);
    }

    if (shared->PointList->Next == 0)
    {
        delete shared;
        return 0;
    }
    shared->CountPoints();
    return shared;
}

/** Make an empty set of rails. */
RailSet::RailSet()
{
    StringList = 0;
}

/** Throw the rails of the set away. */
RailSet::~RailSet()
{
    Clear();
}

/** Put an empty string at the end of the set and return it. */
RailString *RailSet::NewString()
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
void RailSet::Clear()
{
    RailString *string = StringList;
    while (string != 0)
    {
        RailString *next_string = string->Next;
        delete string;
        string = next_string;
    }
    StringList = 0;
}

/** Return the number of strings in the set.  Nothing calls it. */
Sint32 RailSet::CountStrings()
{
    RailString *string = StringList;
    Sint32 count = 0;
    while (string != 0)
    {
        string = string->Next;
        count++;
    }
    return count;
}

/** Count the points of all strings and find their bounds, and return the total. */
Sint32 RailSet::CountPoints()
{
    RailString *string = StringList;
    Sint32 count = 0;
    while (string != 0)
    {
        count += string->CountPoints();
        string = string->Next;
    }
    return count;
}

/** Vertical blanks, one second, after which the loading bar counts the merging of rails as slow. */
static const Sint32 SlowMergeTime = 60;

/**
 * Move the strings of another set into this one.  Each string is first merged
 * with the strings here as often as possible, and goes to the end of the list
 * when it touches none of them any more.
 *
 * @param merge_set     Set that is empty afterward.
 * @param combine_type  Kind of strings that are merged.
 */
void RailSet::MergeAdd(RailSet *merge_set, Uint8 combine_type)
{
    while (merge_set->StringList != 0)
    {
        bool repeat_merge = true;
        while (repeat_merge)
        {
            if (StringList == 0)
            {
                StringList = merge_set->PopString();
                break;
            }

            RailString *string = StringList;
            RailString *prev = 0;
            while (true)
            {
                Uint8 result = merge_set->MergeString(string, combine_type);
                if (result != COMBINE_NOTHING)
                {
                    if (result == COMBINE_SUCCESS || result == COMBINE_ADDED_SEGMENTS)
                    {
                        if (prev != 0)
                        {
                            prev->Next = string->Next;
                        }
                        else
                        {
                            StringList = string->Next;
                        }
                    }
                    switch (result)
                    {
                    case COMBINE_SUCCESS: delete string; break;
                    case COMBINE_ADDED_SEGMENTS: merge_set->AddString(string); break;
                    case COMBINE_DELETED_SEGMENTS: break;
                    }
                    break;
                }

                prev = string;
                if (string->Next == 0)
                {
                    string->Next = merge_set->PopString();
                    repeat_merge = false;
                    break;
                }
                string = string->Next;
            }
        }
        LoadingScreen_UpdateProgressForRailGeneration(Vblanks > StartTime + SlowMergeTime);
    }
}

/**
 * Merge a string with the first string of this set.  When that makes the
 * first string touch itself, its second loop goes to the end of the set.
 *
 * @param string  String of another set.
 * @param combine_type  Kind of strings that are merged.
 * @return What happened, a MergeResult.
 */
Uint8 RailSet::MergeString(RailString *string, Uint8 combine_type)
{
    Uint8 result = COMBINE_NOTHING;

    if (StringList->AttemptCombineString(string, combine_type))
    {
        RailString *branch = StringList->SplitLoop();
        if (branch != 0)
        {
            AddString(branch);
        }
        result = COMBINE_SUCCESS;
    }
    else if (combine_type == COMBINE_TYPE_NONLOOP && (!StringList->IsLoop || !string->IsLoop))
    {
        RailString *rest = 0;
        if (StringList->AttemptCreateStraightRun(string, &rest))
        {
            result = COMBINE_DELETED_SEGMENTS;
        }
        else if (string->AttemptCreateStraightRun(StringList, &rest))
        {
            result = COMBINE_ADDED_SEGMENTS;
        }
        if (rest != 0)
        {
            AddString(rest);
        }
    }
    return result;
}

/** Take the first string out of the set and return it. */
RailString *RailSet::PopString()
{
    RailString *string = StringList;
    StringList = string->Next;
    string->Next = 0;
    return string;
}

/** Put a string at the end of the set. */
void RailSet::AddString(RailString *string)
{
    string->Next = 0;
    if (StringList == 0)
    {
        StringList = string;
        return;
    }

    RailString *last = StringList;
    while (last->Next != 0)
    {
        last = last->Next;
    }
    last->Next = string;
}

/** Allocate cleared memory for an object of the editor. */
void *operator new(Uint32 size) throw()
{
    void *pNew = Mem_New(size, SMALLHEAP, 1);
    Uint32 *p = (Uint32 *)pNew;
    Uint32 words = (size + 3) >> 2;
    for (Sint32 i = 0; i < words; i++)
    {
        *p++ = 0;
    }
    return pNew;
}

/** Free the memory of an object of the editor. */
void operator delete(void *pObject)
{
    Mem_Delete(pObject);
}
