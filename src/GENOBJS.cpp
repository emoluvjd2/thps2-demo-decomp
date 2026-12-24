// GENOBJS.cpp -- Level-generator objects: editor input/output models and their
// faces, and rail points, strings and rail info

#include "TYPES.h"
#include "globals.h"
#include "LEVELGEN.h"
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

/** Packed point used by generated model vertices and normals. */
struct ModelPoint
{
    Sint16 vx;
    Sint16 vy;
    Sint16 vz;
    Uint16 pad;
};

/** The editor uses ModelPoint for vertices and normals, with unsigned padding. */
static inline ModelPoint *ModelVertices(SModel *model)
{
    return (ModelPoint *)model->Vertices;
}

/** Face pool used while the editor builds the source models. */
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
 * Sets up the fixed face buffer used by NewModelFace: stores the build mode,
 * which decides whether NewModelFace uses the buffer, and points the buffer at
 * DoubleBuffer[0]'s polygon area with room for
 * (POLYBUFFERSIZE * 2) / sizeof(ModelFace) faces.
 *
 * @param game_build  Whether faces may be drawn from the fixed build buffer.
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
 * Allocates a face entry: in a game build, while the fixed face buffer set up
 * by InitPolyBuf has room, the buffer pointer advances by one entry and that
 * entry is used; otherwise the face comes from Mem_New.
 *
 * @return The new face entry.
 */
ModelFace *EditorInModel::NewModelFace(void)
{
    if (EditorInModel::GameBuild &&
        EditorInModel::pPolyBufEntry < EditorInModel::pMaxBufEntry)
    {
        EditorInModel::pPolyBufEntry++;
        return EditorInModel::pPolyBufEntry;
    }
    return (ModelFace *)Mem_New(sizeof(ModelFace), 0, 1);
}

/**
 * Construct an empty editor input model.
 */
EditorInModel::EditorInModel()
{
}

/**
 * Destroy an editor input model, releasing its face list and rail info.
 */
EditorInModel::~EditorInModel()
{
    KillModelInfo();
}

/**
 * Frees the face list, except faces below the end of the fixed face buffer
 * (pMaxBufEntry), then deletes the rail info and clears the field.
 */
void EditorInModel::KillModelInfo()
{
    ModelFace *face;
    ModelFace *next_face;

    if (Faces != 0)
    {
        do
        {
            face = Faces;
            next_face = face->next;

            if ((Uint32)face < (Uint32)EditorInModel::pMaxBufEntry)
            {
                // Within pre-allocated buffer, don't free
            }
            else
            {
                Mem_Delete(face);
            }
            Faces = next_face;
        } while (next_face != 0);
    }

    if (railInfo != 0)
    {
        delete railInfo;
    }
    railInfo = 0;
}

/**
 * Bind a source model to this editor model.
 *
 * Derives the grid footprint (w, h, l) and bound offsets from the model's
 * bounding box, fetches the piece flags, builds the face list with each
 * face's plane orientation, and allocates an empty RailInfo.
 *
 * @param pModel  Source model data.
 * @param model_index  Editor piece index; also used to look up the piece flags.
 */
void EditorInModel::SetData(SModel *pModel, Sint32 model_index)
{
    mModel = pModel;
    mIndex = model_index;

    Sint16 xmax = ModelMaximum(pModel->Box.vx);
    Sint16 xmin = ModelMinimum(pModel->Box.vx);
    {
        Sint32 cellsize = LevelGenerator::GridCellWidth;
        Sint32 cells = (xmax - xmin) / cellsize;
        Sint32 diff = (xmax - xmin) % cellsize;
        w = cells;
        if (diff > cellsize - 4)
        {
            w++;
        }
    }

    Sint16 ymax = ModelMaximum(mModel->Box.vy);
    Sint16 ymin = ModelMinimum(mModel->Box.vy);
    {
        Sint32 cellsize = LevelGenerator::GridCellHeight;
        Sint32 cells = (ymax - ymin) / cellsize;
        Sint32 diff = (ymax - ymin) % cellsize;
        h = cells;
        if (diff > cellsize - 4)
        {
            h++;
        }
    }

    Sint16 zmax = ModelMaximum(mModel->Box.vz);
    Sint16 zmin = ModelMinimum(mModel->Box.vz);
    {
        Sint32 cellsize = LevelGenerator::GridCellWidth;
        Sint32 cells = (zmax - zmin) / cellsize;
        Sint32 diff = (zmax - zmin) % cellsize;
        l = cells;
        if (diff > cellsize - 4)
        {
            l++;
        }
    }

    xleft = -xmin;
    xright = xmax;
    ztop = zmax;
    zbottom = -zmin;
    yoff = ModelMaximum(mModel->Box.vy);

    this->flags = EditorPieces_GetPieceFlags(mIndex);
    if ((this->flags & PieceUseModelHeight) == 0)
    {
        h = 1;
    }

    Faces = 0;
    ModelFace *last_face = 0;
    SModel *sourceModel = mModel;
    char *pFace = (char *)&sourceModel->Vertices[sourceModel->NumVertices + sourceModel->NumNormals];
    Sint32 NumFaces = sourceModel->NumFaces;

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

        const M3dFaceHeader &header = M3dFace_Header(pFace);
        Uint16 flags = header.flags;
        face->outputSize = sizeof(M3dFaceHeader);
        if ((flags & M3dFace_Textured) != 0)
        {
            face->outputSize = sizeof(M3dTexturedFace);
        }
        if ((flags & M3dFace_GouraudLighting) == M3dFace_GouraudLighting)
        {
            face->outputSize += 2 * sizeof(Uint32);
        }
        if ((flags & M3dFace_TextureWindow) != 0)
        {
            face->outputSize += sizeof(Uint32);
        }

        memcpy(face->vertexNumber, header.vertexIndices,
               sizeof(face->vertexNumber));
        pFace += face->outputSize;

        SVector *point = face->verts;
        ModelPoint *verts = ModelVertices(mModel);
        for (Sint32 i = 0; i < 4; i++)
        {
            Sint32 index = face->vertexNumber[i];
            point[i].vx = verts[index].vx;
            point[i].vz = verts[index].vz;
            point[i].vy = verts[index].vy;
        }

        Sint32 x = point[0].vx;
        Sint32 z = point[0].vz;
        char plane = 3;
        Sint32 d;
        for (Sint32 i = 1; i < 4; i++)
        {
            d = point[i].vx - x;
            if (d < -1 || d > 1)
            {
                plane &= 1;
            }
            d = point[i].vz - z;
            if (d < -1 || d > 1)
            {
                plane &= 2;
            }
        }

        if (plane == 0)
        {
            face->orientation = -1;
        }
        else
        {
            if ((plane & 2) != 0)
            {
                plane = 2;
            }
            else
            {
                plane = 1;
            }

            face->numVerts = 4;
            if (point[3].vx == point[2].vx &&
                point[3].vy == point[2].vy &&
                point[3].vz == point[2].vz)
            {
                face->numVerts = 3;
            }

            for (Sint32 i = 0; i < face->numVerts; i++)
            {
                SVector temp = point[i];
                if (plane != 1)
                {
                    if (plane == 2)
                    {
                        face->orientation = 0;
                        point[i].vx = temp.vz;
                        point[i].vz = temp.vx;
                    }
                }
                else
                {
                    face->orientation = plane;
                    point[i].vz = -temp.vz;
                }
            }

            if (face->numVerts == 4)
            {
                SVector temp = point[3];
                point[3] = point[2];
                point[2] = temp;
            }

            point[face->numVerts] = point[0];
            Sint32 dir =
                (point[1].vx - point[0].vx) * (point[2].vy - point[1].vy) -
                (point[1].vy - point[0].vy) * (point[2].vx - point[1].vx);
            if (dir < 0) { dir = 0; } else { dir = 2; }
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
    }

    RailInfo *railInfo = new RailInfo;
    this->railInfo = railInfo;
}

/**
 * Switches every face that has transparency bits (0xC0) between the
 * semi-transparent mode (on: set bit 6, clear bit 7) and opaque with the STP
 * bit (off: clear bit 6, set bit 7).
 *
 * @param on  Select the semi-transparent state when true.
 */
void EditorInModel::SetTransparency(bool on)
{
    SModel *meshData = mModel;
    Uint16 NumVertices = meshData->NumVertices;
    Uint16 NumNormals = meshData->NumNormals;
    ModelFace *face = Faces;
    Sint32 offset = ModelFaceOffset(NumVertices, NumNormals);
    char *pFace = (char *)meshData + offset;

    while (face != 0)
    {
        Uint16 &flags = M3dFace_Header(pFace).flags;
        Uint16 newFlags;
        if ((flags & M3dFace_TransparencyMask) != 0)
        {
            if (on)
            {
                newFlags = (flags | M3dFace_SemiTransparent) & ~M3dFace_STP;
            }
            else
            {
                newFlags = (flags & ~M3dFace_SemiTransparent) | M3dFace_STP;
            }
            flags = newFlags;
        }
        pFace += face->outputSize;
        face = face->next;
    }
}

/**
 * Initialize EditorOutModel's lighting tables and shared face pool.
 */
void EditorOutModel::Init(void)
{
    {
        Sint32 i = 0;
        Sint32 lightLocationY = -1000;
        Sint32 lightVectorY = 0x1000;
        Sint32 *lightBase = (Sint32 *)LightVect;
        Sint32 *lightVz = lightBase + 2;
        Sint32 *lightVy = lightBase + 1;
        Vector *lightVect = LightVect;
        Sint32 *lightLoc = (Sint32 *)LightLoc;
        Sint32 *lightLocY = lightLoc + 1;

        lightLoc[0] = -2040;
        lightLoc[2] = 2040;
        lightLoc[3] = 2040;
        lightLoc[5] = 2040;
        lightLoc[6] = -2040;
        lightLoc[8] = -2040;
        lightLoc[9] = 2040;
        lightLoc[11] = -2040;

        do
        {
            lightVect->vx = 0;
            *lightVy = lightVectorY;
            *lightVz = 0;
            lightVz += 3;
            lightVy += 3;
            lightVect++;
            *lightLocY = lightLocationY;
            lightLocY += 3;
        } while (++i < 4);
    }

    EditorOutModel::DaMix = 40;
    EditorOutModel::LightIntensity = 0x4b000;
    EditorOutModel::FallOff = 10;

    {
        Sint32 i;

        EditorOutModel::IntensityLookup =
            (Uint8 *)Mem_New(1024, 1, 1);
        for (i = 0; i < 1024; i++)
        {
            Sint32 color =
                (0x3ff - ((0x3ff - i) * EditorOutModel::FallOff) / 10) >> 2;
            if (color < 0)
                color = 0;
            (EditorOutModel::IntensityLookup)[i] = color;
        }
    }

    {
        Sint32 i;

        EditorOutModel::MixLookup =
            (Uint8 *)Mem_New(256, 1, 1);
        for (i = 0; i < 256; i++)
        {
            (EditorOutModel::MixLookup)[i] =
                (Uint8)(((i - 128) * EditorOutModel::DaMix + 0x3200) / 100);
        }
    }

    {
        Sint32 i;
        Sint32 freeArea;
        ModelFace2 *faceBuf;

        EditorOutModel::FaceBuf =
            (ModelFace2 *)Mem_New(40000, 0, 1);
        i = 0;
        freeArea = -9999;
        faceBuf = EditorOutModel::FaceBuf;
        do
        {
            faceBuf->area = freeArea;
            i++;
            faceBuf++;
        } while (i < 2000);
    }

    EditorOutModel::CurrentFace = 0;
}

/**
 * Release EditorOutModel's shared lookup tables and face pool.
 */
void EditorOutModel::Cleanup(void)
{
    Mem_Delete(EditorOutModel::IntensityLookup);
    Mem_Delete(EditorOutModel::MixLookup);
    Mem_Delete(EditorOutModel::FaceBuf);
    EditorOutModel::FaceBuf = 0;
}

/**
 * Finds the next free slot in the 2000-entry face pool, searching round from
 * the current position, and marks it in use: area -8888, alive, orientation -1
 * and no source face or next link.  Free slots have area -9999.
 *
 * @return The face record taken from the pool.
 */
ModelFace2 *EditorOutModel::NewFace(void)
{
    ModelFace2 *face;

    for (Sint32 count = 2000; count != 0; count--)
    {
        if (FaceBuf[CurrentFace].area == -9999)
        {
            break;
        }
        CurrentFace++;
        if (CurrentFace > 1999)
        {
            CurrentFace = 0;
        }
    }

    face = &FaceBuf[CurrentFace++];
    face->alive = true;
    face->orientation = -1;
    face->area = -8888;
    face->next = 0;
    face->sourceFace = 0;
    return face;
}

/**
 * Construct an output-model face list from an editor input model.
 *
 * @param source  Source editor model whose live faces are copied.
 * @param id  Model identifier; not used by this constructor.
 */
EditorOutModel::EditorOutModel(EditorInModel *source, Sint32 id)
{
    EditorInModel *inModel = source;
    ModelFace *source_face;
    ModelFace2 *last_face;
    Sint32 i;

    SourceModel = inModel;

    NumVertices = inModel->mModel->NumVertices;
    NumNormals = inModel->mModel->NumNormals;
    NumFaces = inModel->mModel->NumFaces;

    // Zero 16 neighbor slots
    {
        i = 0;
        EditorOutModel **neighbor_slot = Neighbors;
        do
        {
            *neighbor_slot = 0;
            i++;
            neighbor_slot++;
        } while (i < 16);
    }

    Next = 0;
    Faces = 0;

    source_face = inModel->Faces;
    last_face = 0;
    while (source_face != 0)
    {
        if (source_face->orientation != -1)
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

    FaceRemovalRequest = 1;
    RestoreFacesRequest = false;
    DeleteModelRequest = false;
}

/**
 * Return this output model's face records to the shared pool (marking each
 * one free).
 */
EditorOutModel::~EditorOutModel()
{
    ModelFace2 *faceInit = Faces;
    if (faceInit != 0)
    {
        Sint32 sentinel = -9999;
        ModelFace2 *face;
        do
        {
            Faces->area = sentinel;
            face = Faces->next;
            Faces = face;
        } while (face != 0);
    }
}

/**
 * Walks the Faces linked list and restores the active marker and allocated
 * area sentinel used by the face-removal pass.
 */
void EditorOutModel::RestoreFaces(void)
{
    ModelFace2 *face;

    for (face = this->Faces;
         face != 0;
         face = face->next)
    {
        face->alive = true;
        face->area = -8888;
    }
}

/**
 * Merge the shadowed area of two neighbouring output faces and retire the
 * losers.
 *
 * Runs over every pair of output faces in `this` and `neighbor`. Each face's
 * source orientation is rotated into world space by its model's `Rot`, and the
 * pair is only considered when the two rotated orientations describe opposed
 * co-planar quads (same bit 0 as `orientation`, opposite bit 1). For such a
 * pair both faces are rebuilt as world-space FP rings from the shared
 * FACEREMOVAL point pool, wound CCW when bit 1 of the orientation is clear,
 * and the embedded (overlapping) area is subtracted from both. A face whose
 * remaining area drops below 301 units, or below 1/32 of what it started with,
 * is marked dead.
 *
 * When either model still carries FaceRemovalRequest 2 every face is
 * reprocessed; otherwise only faces that are still alive take part.
 *
 * @param neighbor  Adjacent model whose faces are tested against this one's.
 * @param orientation  Side-orientation mask selected by RemoveAllHiddenFaces.
 */
void EditorOutModel::RemoveSomeHiddenFaces(EditorOutModel *neighbor, Sint32 orientation)
{
    EditorOutModel *model1 = this;
    EditorOutModel *model2 = neighbor;

    if (model1->FaceRemovalRequest == 2 || model2->FaceRemovalRequest == 2)
    {
        ModelFace2 *face1;
        ModelFace2 *face2;

        for (face1 = model1->Faces; face1 != 0; face1 = face1->next)
        {
            for (face2 = model2->Faces; face2 != 0; face2 = face2->next)
            {
                Uint8 facing = orientation;
                ModelFace2 *face[2];
                EditorOutModel *model[2];
                FP *fp_list[2];
                Sint32 orientation[2];
                Sint32 i;
                Sint32 index;
                Sint32 orig_area;
                Sint32 sub_area;

                ResetFPList();

                face[0] = face1;
                face[1] = face2;
                model[0] = model1;
                model[1] = model2;

                for (i = 0; i < 2; i++)
                {
                    orientation[i] = face[i]->sourceFace->orientation;
                    if (!(orientation[i] & 1))
                        orientation[i] = 2 - orientation[i];
                    orientation[i] = (orientation[i] + model[i]->Rot) & 3;
                    if (!(orientation[i] & 1))
                        orientation[i] = 2 - orientation[i];
                    face[i]->orientation = orientation[i];
                }

                if (orientation[1] == facing &&
                    (orientation[0] & 2) != (facing & 2) &&
                    (orientation[0] & 1) == (facing & 1))
                {
                    for (index = 0; index < 2; index++)
                    {
                        FP *fp;
                        FP *last_fp;
                        FP *next;
                        Sint32 i;

                        fp_list[index] = 0;
                        last_fp = 0;

                        for (i = 0; i < face[index]->sourceFace->numVerts; i++)
                        {
                            fp = NewFP();
                            if (last_fp != 0)
                                last_fp->next = fp;
                            else
                                fp_list[index] = fp;
                            last_fp = fp;

                            switch (orientation[index])
                            {
                            case 0:
                                fp->pt.vz = model[index]->X -
                                            face[index]->sourceFace->verts[i].vz;
                                fp->pt.vx = model[index]->Z -
                                            face[index]->sourceFace->verts[i].vx;
                                break;
                            case 1:
                                fp->pt.vx = model[index]->X -
                                            face[index]->sourceFace->verts[i].vx;
                                fp->pt.vz = model[index]->Z +
                                            face[index]->sourceFace->verts[i].vz;
                                break;
                            case 2:
                                fp->pt.vz = model[index]->X +
                                            face[index]->sourceFace->verts[i].vz;
                                fp->pt.vx = model[index]->Z +
                                            face[index]->sourceFace->verts[i].vx;
                                break;
                            case 3:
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

                        if (!(orientation[index] & 2))
                        {
                            last_fp = 0;
                            fp = fp_list[index];
                            do
                            {
                                next = fp->next;
                                if (last_fp != 0)
                                    fp->next = last_fp;
                                last_fp = fp;
                                fp = next;
                            } while (next != fp_list[index]);
                            next->next = last_fp;
                        }

                        if (face[index]->area == -8888)
                            face[index]->area = GetArea(fp_list[index]);
                    }

                    sub_area = GetEmbeddedArea(fp_list[0], fp_list[1]);

                    orig_area = face1->area;
                    face1->area = orig_area - sub_area;
                    if (face1->area < 301 || face1->area <= (orig_area >> 5))
                        face1->alive = false;

                    orig_area = face2->area;
                    face2->area = orig_area - sub_area;
                    if (face2->area < 301 || face2->area <= (orig_area >> 5))
                        face2->alive = false;
                }
            }
        }
    }
    else
    {
        ModelFace2 *face1;
        ModelFace2 *face2;

        for (face1 = model1->Faces; face1 != 0; face1 = face1->next)
        {
            if (!face1->alive)
                continue;

            for (face2 = model2->Faces; face2 != 0; face2 = face2->next)
            {
                if (!face2->alive)
                    continue;

                Uint8 facing = orientation;
                ModelFace2 *face[2];
                EditorOutModel *model[2];
                FP *fp_list[2];
                Sint32 orientation[2];
                Sint32 i;
                Sint32 index;
                Sint32 orig_area;
                Sint32 sub_area;

                ResetFPList();

                face[0] = face1;
                face[1] = face2;
                model[0] = model1;
                model[1] = model2;

                for (i = 0; i < 2; i++)
                {
                    orientation[i] = face[i]->sourceFace->orientation;
                    if (!(orientation[i] & 1))
                        orientation[i] = 2 - orientation[i];
                    orientation[i] = (orientation[i] + model[i]->Rot) & 3;
                    if (!(orientation[i] & 1))
                        orientation[i] = 2 - orientation[i];
                    face[i]->orientation = orientation[i];
                }

                if (orientation[1] == facing &&
                    (orientation[0] & 2) != (facing & 2) &&
                    (orientation[0] & 1) == (facing & 1))
                {
                    for (index = 0; index < 2; index++)
                    {
                        FP *fp;
                        FP *last_fp;
                        FP *next;
                        Sint32 i;

                        fp_list[index] = 0;
                        last_fp = 0;

                        for (i = 0; i < face[index]->sourceFace->numVerts; i++)
                        {
                            fp = NewFP();
                            if (last_fp != 0)
                                last_fp->next = fp;
                            else
                                fp_list[index] = fp;
                            last_fp = fp;

                            switch (orientation[index])
                            {
                            case 0:
                                fp->pt.vz = model[index]->X -
                                            face[index]->sourceFace->verts[i].vz;
                                fp->pt.vx = model[index]->Z -
                                            face[index]->sourceFace->verts[i].vx;
                                break;
                            case 1:
                                fp->pt.vx = model[index]->X -
                                            face[index]->sourceFace->verts[i].vx;
                                fp->pt.vz = model[index]->Z +
                                            face[index]->sourceFace->verts[i].vz;
                                break;
                            case 2:
                                fp->pt.vz = model[index]->X +
                                            face[index]->sourceFace->verts[i].vz;
                                fp->pt.vx = model[index]->Z +
                                            face[index]->sourceFace->verts[i].vx;
                                break;
                            case 3:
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

                        if (!(orientation[index] & 2))
                        {
                            last_fp = 0;
                            fp = fp_list[index];
                            do
                            {
                                next = fp->next;
                                if (last_fp != 0)
                                    fp->next = last_fp;
                                last_fp = fp;
                                fp = next;
                            } while (next != fp_list[index]);
                            next->next = last_fp;
                        }

                        if (face[index]->area == -8888)
                            face[index]->area = GetArea(fp_list[index]);
                    }

                    sub_area = GetEmbeddedArea(fp_list[0], fp_list[1]);

                    orig_area = face1->area;
                    face1->area = orig_area - sub_area;
                    if (face1->area < 301 || face1->area <= (orig_area >> 5))
                        face1->alive = false;

                    orig_area = face2->area;
                    face2->area = orig_area - sub_area;
                    if (face2->area < 301 || face2->area <= (orig_area >> 5))
                        face2->alive = false;
                }
            }
        }
    }
}

/**
 * Removes the faces this model shares with its neighbours that can never be
 * seen (internal faces between connected pieces).  Nothing is done when this
 * model keeps its faces or is a floor piece.  Otherwise, for each
 * neighbour:
 *   - Skip it if it keeps its faces or is a floor piece
 *   - Skip it if neither model requests face removal
 *   - Call RemoveSomeHiddenFaces with a mode (0-3) based on:
 *     - SourceModel::flags bit 3 selects mode pair (0/1 vs 2/3)
 *     - the neighbor index and mFirstEasternNeighbor select within the pair
 */
void EditorOutModel::RemoveAllHiddenFaces(void)
{
    Sint32 i;

    if ((SourceModel->flags & PieceKeepFaces) != 0)
        return;

    // Skip floor pieces (no hidden face removal needed)
    if (IsAFloorPiece(SourceModel->mIndex) != 0)
        return;

    for (i = 0; i < NumNeighbors; i++)
    {
        // Check neighbor eligibility: not flagged, not a floor piece,
        // and at least one of the pair has hidden faces
        if (((Neighbors[i]->SourceModel->flags & PieceKeepFaces) == 0) &&
            (IsAFloorPiece(Neighbors[i]->SourceModel->mIndex) == 0) &&
            ((FaceRemovalRequest != 0 ||
              Neighbors[i]->FaceRemovalRequest != 0)))
        {

            // Select removal mode based on flags bit 3 and neighbor index
            if ((SourceModel->flags & PiecePool) != 0)
            {
                // Mode pair 2/3 (bit 3 set)
                if (i < mFirstEasternNeighbor)
                {
                    RemoveSomeHiddenFaces(Neighbors[i], 3);
                }
                else
                {
                    RemoveSomeHiddenFaces(Neighbors[i], 2);
                }
            }
            else
            {
                // Mode pair 0/1 (bit 3 clear)
                if (i < mFirstEasternNeighbor)
                {
                    RemoveSomeHiddenFaces(Neighbors[i], 1);
                }
                else
                {
                    RemoveSomeHiddenFaces(Neighbors[i], 0);
                }
            }
        }
    }
}

/**
 * Walks the source face list, counting each included face and summing its
 * serialized size; in a game build, faces whose output record is dead are left
 * out. Stores the header, vertex/normal and face total in Size and updates
 * NumFaces.
 *
 * @param game_build  Whether dead faces are omitted from the output.
 * @return Total serialized model size in bytes.
 */
Sint32 EditorOutModel::SetModelDataSize(bool game_build)
{
    ModelFace2 *out_face = Faces;
    Uint16 normalCount = NumNormals;
    ModelFace *source_face = SourceModel->Faces;
    Uint16 vertexCount = NumVertices;
    Sint32 size_of_faces = 0;
    NumFaces = 0;
    Sint32 size_to_faces = ModelFaceOffset(vertexCount, normalCount);

    for (; source_face; source_face = source_face->next)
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
    }

    Size = size_to_faces + size_of_faces;
    return Size;
}

/**
 * Writes this model's mesh into the output PSX buffer and records the
 * destination as TargetModel.
 * Steps:
 *   1. Copy the mesh header and vertex/normal data from the source model
 *   2. Rotate the copied bounding box by the model's quarter-turn rotation (0-3)
 *   3. Rotate every vertex X/Z by the same rotation
 *   4. Rotate every normal X/Z by the same rotation
 *   5. Walk the source faces, checking each against the next output face record:
 *      - A dead face is skipped in a game build, otherwise copied with flag
 *        bits 0x00C0 cleared
 *      - Flag 0x0800 is set on every copied face
 *      - Each of the face's 4 vertex colors (bytes 8-11) sums 4 lights:
 *        delta = ((model pos + vertex) - light pos) >> 1 in X and Z, Y = 0
 *        intensity = (LightIntensity << 8) / |delta|^2, clamped to 1023
 *        contribution = IntensityLookup[intensity]
 *        total = sum of 4 contributions, clamped to 255
 *        color = MixLookup[total]
 *   6. Write the face count into the copied header
 *
 * @param pData  Destination cursor for the generated model and face data.
 * @param game_build  Whether dead faces are omitted instead of marked invisible.
 * @return The model's serialized size, as stored by SetModelDataSize.
 */
Sint32 EditorOutModel::CreateModelData(char *pData, bool game_build)
{
    SModel *pModel;
    Sint32 size_to_faces;
    SModel *outbuf;
    ModelBounds *bounds;
    Sint32 xmax, xmin, zmax, zmin;
    ModelPoint *vertex;
    ModelPoint *normal;
    char *pFace;
    ModelFace *face;
    ModelFace2 *test_face;
    bool copy_it;
    bool make_invisible;
    Uint8 *pColor;
    Sint32 vert;
    Sint32 color;
    Sint32 lt;
    Vector light;
    CVector VSqd;
    Sint32 r_squared;
    Sint32 add_color;

    // 1. Copy mesh header + vertex/normal data
    // Store output buffer pointer in model
    TargetModel = (SModel *)pData;

    size_to_faces = ModelFaceOffset(NumVertices, NumNormals);
    pModel = SourceModel->mModel;
    Mem_Copy(pData, pModel, size_to_faces);

    // 2. Rotate bounding box based on model rotation
    outbuf = TargetModel;
    bounds = (ModelBounds *)&outbuf->Box;

    // Read original bbox values from the copied header
    xmax = bounds->xmax;
    xmin = bounds->xmin;
    zmax = bounds->zmax;
    zmin = bounds->zmin;

    // Face data starts after header + vertices + normals
    pData += size_to_faces;

    switch (Rot)
    {
    case 0:
        // 0°: no rotation, copy as-is
        bounds->xmin = xmin;
        bounds->xmax = xmax;
        bounds->zmin = zmin;
        bounds->zmax = zmax;
        outbuf = TargetModel;
        break;
    case 1:
        // 90° CW: X' = -Z, Z' = X
        bounds->xmin = -zmax;
        bounds->xmax = -zmin;
        bounds->zmin = xmin;
        bounds->zmax = xmax;
        outbuf = TargetModel;
        break;
    case 2:
        // 180°: negate both axes
        bounds->xmin = -xmax;
        bounds->xmax = -xmin;
        bounds->zmin = -zmax;
        bounds->zmax = -zmin;
        outbuf = TargetModel;
        break;
    case 3:
        // 270° CW: X' = Z, Z' = -X
        bounds->xmin = zmin;
        bounds->xmax = zmax;
        bounds->zmin = -xmax;
        bounds->zmax = -xmin;
        outbuf = TargetModel;
        break;
    }
    // 3. Rotate vertex positions (X and Z) based on rotation
    {
        Sint32 i;
        Sint16 x;
        Sint16 z;

        vertex = ModelVertices(outbuf);
        for (i = 0; i < NumVertices; i++)
        {
            x = vertex[i].vx;
            z = vertex[i].vz;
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
    }

    // 4. Rotate normal directions (same logic, starting after vertices)
    {
        Sint32 i;
        Sint16 x;
        Sint16 z;

        normal = vertex + NumVertices;
        for (i = 0; i < NumNormals; i++)
        {
            x = normal[i].vx;
            z = normal[i].vz;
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
    }

    // 5. Walk face list, copy face data with per-vertex lighting
    pFace = (char *)pModel + size_to_faces;
    test_face = Faces;

    for (face = SourceModel->Faces; face != 0;
         face = face->next)
    {
        copy_it = true;
        make_invisible = false;

        // Check whether the next output face record belongs to this face
        if ((test_face != 0) && (test_face->sourceFace == face))
        {
            if (!test_face->alive)
            {
                // Face is hidden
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
            // Copy face data from source
            Mem_Copy(pData, pFace, face->outputSize);
            M3dFaceHeader &header = M3dFace_Header(pData);
            pColor = M3dFace_Intensities(header);

            Uint16 &flags = header.flags;
            if (make_invisible)
                flags &= ~M3dFace_TransparencyMask;
            flags |= M3dFace_Gouraud;

            // --------------------------------------------------------
            // Per-vertex lighting: 4 vertices × 4 lights
            // --------------------------------------------------------
            const Uint8 *indices = header.vertexIndices;
            for (vert = 0; vert < 4; vert++)
            {
                color = 0;
                for (lt = 0; lt < 4; lt++)
                {
                    // Compute delta vector from vertex world-position to light
                    // dX = ((worldX + vertexX) - lightX) >> 1
                    // dZ = ((worldZ + vertexZ) - lightZ) >> 1
                    // dY = 0 (2D distance only)
                    light.vx = (X + vertex[indices[vert]].vx - LightLoc[lt].vx) >> 1;
                    light.vz = (Z + vertex[indices[vert]].vz - LightLoc[lt].vz) >> 1;
                    light.vy = 0;

                    // GTE SQR: square the delta vector components
                    // MAC1 = dX², MAC2 = 0, MAC3 = dZ²
                    gte_ldlvl(&light);
                    gte_sqr0();
                    gte_stlvnl(&VSqd);
                    r_squared = VSqd.vx + VSqd.vy + VSqd.vz;

                    // Compute intensity from distance falloff
                    if (r_squared == 0)
                    {
                        add_color = 0x3ff;
                    }
                    else
                    {
                        add_color =
                            (EditorOutModel::LightIntensity << 8) / r_squared;
                    }
                    if (0x3ff < add_color)
                    {
                        add_color = 0x3ff;
                    }

                    // Accumulate contribution from this light
                    add_color = *(EditorOutModel::IntensityLookup +
                                            add_color);
                    color += add_color;
                }

                // Clamp total intensity to 255
                if (0xff < color)
                {
                    color = 0xff;
                }

                pColor[vert] =
                    *(EditorOutModel::MixLookup + color);
            }

            // Advance face write cursor by face data size
            pData += face->outputSize;
        }

        // Advance source read cursor regardless of whether face was copied
        pFace += face->outputSize;
    }

    // 6. Write face count into output mesh header and return
    TargetModel->NumFaces = NumFaces;
    return Size;
}

/**
 * Restore or hide shared output faces according to their source-face records.
 *
 * @param unhide  False clears hidden flags; true reapplies them selectively.
 * @param wire_model  Wireframe model argument; unused.
 * @param against  Side-orientation mask used when reapplying hidden flags.
 */
void EditorOutModel::UnhideSharedFaces(
    bool unhide,
    EditorOutModel *wire_model,
    Uint8 against)
{
    char *pFaceData;
    ModelFace *face1;
    ModelFace2 *face1_info;

    if ((SourceModel->flags & PiecePool) == 0)
    {
        pFaceData = (char *)&TargetModel->Vertices[
            TargetModel->NumVertices + TargetModel->NumNormals];
        face1 = SourceModel->Faces;
        face1_info = Faces;

        if (!unhide)
        {
            for (Sint32 j = 0; j < NumFaces; j++)
            {
                M3dFaceHeader &header = M3dFace_Header(pFaceData);
                if (face1_info != 0 && face1_info->sourceFace == face1)
                {
                    if (face1_info->alive == 0)
                        header.flags &= ~M3dFace_STP;
                    face1_info = face1_info->next;
                }

                pFaceData += header.bytes;
                face1 = face1->next;
            }
        }
        else
        {
            for (Sint32 j = 0; j < NumFaces; j++)
            {
                M3dFaceHeader &header = M3dFace_Header(pFaceData);
                bool is_hidden_face = false;
                bool is_outer_face = false;

                if (face1_info != 0 && face1_info->sourceFace == face1)
                {
                    is_hidden_face = face1_info->alive == 0;
                    is_outer_face = true;
                }

                if (is_hidden_face &&
                    (face1_info->orientation & 1) == (against & 1) &&
                    (face1_info->orientation & 2) != (against & 2))
                {
                    header.flags |= M3dFace_STP;
                }

                if (is_outer_face)
                    face1_info = face1_info->next;

                pFaceData += header.bytes;
                face1 = face1->next;
            }
        }
    }
}

/**
 * Constructs an unlinked rail point with no model (ModelIndex -1) or material.
 */
RailPoint::RailPoint()
{
    Next = 0;
    ModelIndex = -1;
    Material = 0;
    IsDoubleLink = false;
}

/**
 * Reports whether another rail point lies within six units on every axis.
 *
 * @param point  Candidate point to compare.
 * @return True when all three coordinate differences are within six units.
 */
bool RailPoint::Compare(RailPoint *point)
{
    Sint32 dx = Pos.vx - point->Pos.vx;
    Sint32 dy = Pos.vy - point->Pos.vy;
    Sint32 dz = Pos.vz - point->Pos.vz;

    if (dx >= -6 && dx <= 6 && dy >= -6 && dy <= 6 && dz >= -6 && dz <= 6)
        return 1;
    return 0;
}

/**
 * Construct an empty generated rail string.
 */
RailString::RailString()
{
    PointList = 0;
    Next = 0;
    IsLoop = false;
    NumPoints = 0;
}

/**
 * Destroy each linked RailPoint owned by this generated rail string.
 */
RailString::~RailString()
{
    Sint32 i = 0;
    RailPoint *point = PointList;
    Sint32 count = NumPoints;
    while (i < count)
    {
        RailPoint *next_point = point->Next;
        if (point != 0)
        {
            delete point;
            count = NumPoints;
        }
        i = i + 1;
        point = next_point;
    }
}

/**
 * Appends a point to the end of the string and counts it.  The string's loop
 * flag is set from is_loop, and in a loop the new point links back to the
 * head.
 *
 * @param new_point  Point appended to the linked list.
 * @param is_loop  Whether the new tail links back to the current head.
 */
void RailString::AddPoint(RailPoint *new_point, bool is_loop)
{
    RailPoint *point;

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

    point = PointList;
    while (point->Next != 0)
    {
        point = point->Next;
    }
    point->Next = new_point;
    NumPoints++;
}

/**
 * Ensure a closed rail string uses counter-clockwise winding; an open string
 * is left alone.
 */
void RailString::MakeCCW(void)
{
    SVector center;
    RailPoint *a;
    Sint32 cross;
    RailPoint *last;

    if (IsLoop != 0)
    {
        center.vx = 0;
        center.vz = 0;
        a = PointList;

        do
        {
            center.vx += a->Pos.vx;
            center.vz += a->Pos.vz;
            a = a->Next;
        } while (a != PointList);

        center.vx /= NumPoints;
        center.vz /= NumPoints;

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

        {
            RailPoint *next;

            a = PointList;
            last = 0;
            do
            {
                next = a->Next;
                a->Next = last;
                last = a;
                a = next;
            } while (next != PointList);
            next->Next = last;
        }
    }
}

/**
 * Copies another rail string's points into this string, rotating them in the
 * X/Z plane, adding the offsets and keeping each point's material, then
 * relinks a loop and recounts the points and bounds.
 *
 * @param from  Source rail string to clone.
 * @param xoff  World-space X offset.
 * @param yoff  World-space Y offset.
 * @param zoff  World-space Z offset.
 * @param rot  Quarter-turn rotation applied in the X/Z plane.
 */
void RailString::CopyString(
    RailString *from,
    Sint32 xoff, Sint32 yoff, Sint32 zoff, Sint32 rot)
{
    RailPoint *last_copy = 0;
    RailPoint *source;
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

        // Turn the point by rot quarter turns about the vertical axis.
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
        last_copy = copy;
        copy->Pos.vy = source->Pos.vy;
        copy->Pos.vx += xoff;
        copy->Pos.vy += yoff;
        copy->Pos.vz += zoff;

        copy->Material = source->Material;
        source = source->Next;
    }

    // If circular, link tail to head
    if (IsLoop != 0)
    {
        copy->Next = PointList;
    }

    CountPoints();
}

/**
 * Merge a compatible rail string into this string.
 *
 * Open strings are oriented so matching endpoints can be spliced together.
 * Closed strings are merged by locating the corresponding shared spans,
 * deleting their interiors, and cross-linking the remaining endpoints.  The
 * destination is this rail string.
 *
 * @param string_from  String whose points are merged into the destination.
 * @param debugify     Emit diagnostic messages for invalid or successful merges.
 * @return One when a merge was performed; otherwise zero.
 */
bool RailString::MergeString(
    RailString *string_from,
    bool debugify)
{
    RailPoint *from =
        string_from->PointList;
    RailPoint *to =
        PointList;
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
        return 0;

    if (BoundsMin.vx - 6 > string_from->BoundsMax.vx)
        return 0;
    if (string_from->BoundsMin.vx > BoundsMax.vx + 6)
        return 0;
    if (BoundsMin.vy - 6 > string_from->BoundsMax.vy)
        return 0;
    if (string_from->BoundsMin.vy > BoundsMax.vy + 6)
        return 0;
    if (BoundsMin.vz - 6 > string_from->BoundsMax.vz)
        return 0;
    if (string_from->BoundsMin.vz > BoundsMax.vz + 6)
        return 0;

    if (IsLoop == 0)
    {
        if (string_from->IsLoop != 0)
            return 0;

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
            if (to != 0)
            {
                delete to;
            }

            PointList = from;
            if (from->Compare(to_last) != 0)
            {
                to_last->Next = from->Next;
                PointList = from->Next;
                if (from != 0)
                {
                    delete from;
                }
                IsLoop = true;
            }

            CountPoints();
            return 1;
        }
        else
        {
            if (from->Compare(to_last) != 0)
            {
                to_last->Next = from->Next;
                if (from != 0)
                {
                    delete from;
                }

                if (to->Compare(from_last) != 0)
                {
                    from_last->Next = to->Next;
                    PointList = to->Next;
                    if (to != 0)
                    {
                        delete to;
                    }
                    IsLoop = true;
                }

                CountPoints();
                return 1;
            }

            return 0;
        }
    }

    if (string_from->IsLoop == 0)
        return 0;

    {
        Sint32 j;

        to_first = to_last = 0;
        scanning = false;
        a = to;
        j = 0;
        for (; j < (NumPoints * 2); j++)
        {
            bool is_shared = false;
            {
                Sint32 i;

                b = from;
                for (i = 0; i < string_from->NumPoints; i++)
                {
                    if (a->Compare(b) != 0)
                    {
                        is_shared = true;
                        break;
                    }
                    b = b->Next;
                }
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
    }

    if (to_first == to_last)
        return 0;

    {
        Sint32 j;

        scanning = false;
        b = from;
        from_first = from_last = 0;
        j = 0;

        for (; j < (string_from->NumPoints * 2); j++)
        {
            a = to;
            bool is_shared = false;
            {
                Sint32 i;

                for (i = 0; i < NumPoints; i++)
                {
                    if (b->Compare(a) != 0)
                    {
                        is_shared = true;
                        break;
                    }
                    a = a->Next;
                }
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
    }

    if (from_first == from_last)
        return 0;

    if (to_first == to_last)
    {
        to_last = new RailPoint;
        *to_last = *to_first;
        to_first->Next = to_last;
        to_first->IsDoubleLink = true;
        to_last->IsDoubleLink = true;
    }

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
        if (kill != 0)
        {
            delete kill;
        }
        kill = next;
    }

    kill = from_first->Next;
    while (kill != from_last)
    {
        RailPoint *next = kill->Next;
        if (kill != 0)
        {
            delete kill;
        }
        kill = next;
    }

    to_first->Next = from_last->Next;
    from_first->Next = to_last->Next;

    if (from_last != 0)
    {
        delete from_last;
    }
    if (to_last != 0)
    {
        delete to_last;
    }

    PointList = to_first;
    CountPoints();

    if (debugify)
        printf("\nHeigh ho -- Did Merge: ");
    return 1;
}

/**
 * Split a closed rail loop at the first span bounded by duplicate points.
 * Singleton endpoints are cloned, interior points are destroyed, and the two
 * resulting loops are relinked and recounted independently.
 *
 * @return Newly allocated second loop, or null when no valid split is found.
 */
RailString *RailString::SplitString(void)
{
    RailPoint *a;
    bool scanning;
    RailPoint *first1;
    RailPoint *first2;
    RailPoint *last1;
    RailPoint *last2;
    RailPoint *kill;
    RailString *new_string;

    if (IsLoop == 0)
        return 0;

    {
        Sint32 j;

        scanning = false;
        first1 = 0;
        first2 = 0;
        last1 = 0;
        j = 0;
        last2 = 0;
        a = PointList;

        for (; j < (NumPoints * 2); j++)
        {
            bool is_double = false;
            RailPoint *b =
                PointList;

            if (!a->IsDoubleLink)
            {
                Sint32 i;

                for (i = 0; i < NumPoints; i++)
                {
                    if (a->Compare(b) != 0)
                    {
                        if (a != b)
                        {
                            is_double = true;
                            break;
                        }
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

    kill = first1->Next;
    while (kill != last1)
    {
        RailPoint *next = kill->Next;
        if (kill != 0)
        {
            delete kill;
        }
        kill = next;
    }

    kill = first2->Next;
    while (kill != last2)
    {
        RailPoint *next = kill->Next;
        if (kill != 0)
        {
            delete kill;
        }
        kill = next;
    }

    new_string = new RailString;

    new_string->PointList = first2;
    first2->Next = last1->Next;
    if (last1 != 0)
    {
        delete last1;
    }
    new_string->IsLoop = true;
    new_string->CountPoints();

    PointList = first1;
    first1->Next = last2->Next;
    if (last2 != 0)
    {
        delete last2;
    }
    CountPoints();
    return new_string;
}

/**
 * Recount a rail string's points and rebuild its axis-aligned bounds.
 *
 * @return Number of points encountered before the list ends or wraps to its head.
 */
Sint32 RailString::CountPoints(void)
{
    RailPoint *point = PointList;

    NumPoints = 0;
    BoundsMin.vx = 10000;
    BoundsMin.vy = 10000;
    BoundsMin.vz = 10000;
    BoundsMax.vx = -10000;
    BoundsMax.vy = -10000;
    BoundsMax.vz = -10000;
    do
    {
        if (point == 0)
            break;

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
    } while (point != PointList);
    return NumPoints;
}

/**
 * Construct an empty generated rail collection.
 */
RailInfo::RailInfo()
{
    StringList = 0;
}

/**
 * Destroy the owned rail strings.
 */
RailInfo::~RailInfo()
{
    Clear();
}

/**
 * Allocates and constructs a RailString, records it as CurrentString, and
 * either initializes StringList or appends it to the tail.
 *
 * @return Newly constructed rail string.
 */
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

/**
 * Deletes every rail string in StringList, then clears the list head.
 */
void RailInfo::Clear()
{
    RailString *string = StringList;
    RailString *next_string;

    while (string != 0)
    {
        next_string = string->Next;
        if (string != 0)
        {
            delete string;
        }
        string = next_string;
    }
    StringList = 0;
}

/**
 * Counts the rail strings in StringList.
 *
 * @return Number of rail strings in the collection.
 */
Sint32 RailInfo::CountStrings()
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

/**
 * Walks StringList and recounts each member, returning the combined total.
 *
 * @return Combined number of rail points.
 */
Sint32 RailInfo::CountPoints()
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

/**
 * Merge a candidate rail-string list into this rail collection where possible.
 *
 * @param new_string  First string of the candidate list to merge or append.
 * @param debugify  Whether to print merge and append diagnostics.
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
            RailString *string;
            RailString *prev;
            RailString *head = StringList;
            if (head == 0)
            {
                if (debugify)
                    printf(" Added string\n");
                StringList = merge_list;
                merge_list->Next = 0;
                break;
            }
            else
            {
                string = head;
                prev = 0;
                while (string != 0)
                {
                    if (merge_list->MergeString(
                            string, debugify) != 0)
                    {
                        if (debugify)
                            printf(" Merged string\n");
                        if (prev != 0)
                            prev->Next = string->Next;
                        else
                            StringList = string->Next;
                        string->PointList = 0;
                        if (string != 0)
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
        }
        merge_list = merge_list_next;
    }
}
