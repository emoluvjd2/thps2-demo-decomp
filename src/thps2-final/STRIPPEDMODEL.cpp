// STRIPPEDMODEL.cpp -- The model of a built skater without the parts that are covered.

#include "STRIPPEDMODEL.h"
#include "CSUPER.h"
#include "CUSTOMSKATER.h"
#include "DECOMP.h"
#include "M3DASM.h"
#include "M3DFACE.h"
#include "MEM.h"
#include <STDLIB.H>

/** Vertices closer than this on each axis are joined. */
enum { CLOSE_ENOUGH = 10 };

/**
 * Copy the visible models of one region to another and correct the numbers of
 * their shared vertices.
 */
StrippedModel::StrippedModel(SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, PART_MAP *pPartMap)
{
    STITCH_LOG log[CustomSkaterPartDatabase::MaxParts];

    log_stitches(pSourceRegion, log);
    copy_visible_models(pSourceRegion, pBuildRegion, pPartMap);
    reorder_stitches(pSourceRegion, pBuildRegion, log, pPartMap);
    check_stitches();
}

/** Destroy the object; the models stay in their region. */
StrippedModel::~StrippedModel()
{
}

/** Record for every model how many shared vertices the models before it have. */
void StrippedModel::log_stitches(SPSXRegion *pRegion, STITCH_LOG *pStitchLog)
{
    Sint32 total = 0;

    for (Sint32 i = 0; i < pRegion->NumParts; i++)
    {
        SModel *model = pRegion->ppModels[i];
        pStitchLog[i].firstStitchIndex = total;
        total += get_stitch_count(model);
    }
}

/** Free the models of the target region and give it copies of the source models that are not hidden. */
void StrippedModel::copy_visible_models(SPSXRegion *pSrcRegion, SPSXRegion *pDestRegion, PART_MAP *pPartMap)
{
    pDestRegion->NumParts = 0;
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        if (pDestRegion->ppModels[i] != 0)
        {
            Mem_Delete(pDestRegion->ppModels[i]);
            pDestRegion->ppModels[i] = 0;
        }
    }

    for (Sint32 i = 0; i < pSrcRegion->NumParts; i++)
    {
        SModel *model = pSrcRegion->ppModels[i];
        if (!(model->Flags & MODELFLAGS_INVISIBLE))
        {
            Sint32 index = source_to_build_index(i, pPartMap);
            Sint32 size = get_model_size(model);
            pDestRegion->ppModels[index] = (SModel *)Mem_New(size, SMALLHEAP, 1);
            Mem_Copy(pDestRegion->ppModels[index], model, size);
            pDestRegion->NumParts++;
        }
    }
}

/** Correct the numbers of the shared vertices, which count through all models of a region. */
void StrippedModel::reorder_stitches(SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, STITCH_LOG *pSourceStitchLog, PART_MAP *pPartMap)
{
    STITCH_LOG new_log[CustomSkaterPartDatabase::MaxParts];

    log_stitches(pBuildRegion, new_log);
    for (Sint32 i = 0; i < pBuildRegion->NumParts; i++)
    {
        SModel *model = pBuildRegion->ppModels[i];
        SVECTOR *vertex = model->Vertices;
        SVECTOR *normal = vertex + model->NumVertices;

        for (Sint32 j = 0; j < model->NumVertices; j++)
        {
            if (vertex->pad & VERTEXFLAGS_GHOST)
            {
                // The owner is the last model that begins at or before the number. A
                // model without a place in the skater is passed over for the next one.
                Sint32 number = vertex->vx >> Vertex_StitchShift;
                Sint32 owner = 0;
                for (Sint32 k = 0; k < pSourceRegion->NumParts; k++)
                {
                    if (in_build_model(owner, pPartMap) && number < pSourceStitchLog[k].firstStitchIndex) break;
                    owner = k;
                }

                Sint32 moved = new_log[source_to_build_index(owner, pPartMap)].firstStitchIndex - pSourceStitchLog[owner].firstStitchIndex;
                vertex->vx += moved << Vertex_StitchShift;
                normal->vx += moved << Vertex_StitchShift;
            }
            vertex++;
            normal++;
        }
    }
}

/** Meant to check the shared vertices; does nothing. */
void StrippedModel::check_stitches()
{
}

/** Return the number of vertices of a model that other models use. */
Sint32 StrippedModel::get_stitch_count(SModel *pModel)
{
    SVECTOR *vertex = pModel->Vertices;
    Sint32 num = 0;

    for (Sint32 i = 0; i < pModel->NumVertices; i++)
    {
        if (vertex->pad & VERTEXFLAGS_STITCH) num++;
        vertex++;
    }
    return num;
}

/** Return the size of a model with its vertices, normals and faces, in bytes. */
Sint32 StrippedModel::get_model_size(SModel *pModel)
{
    SVECTOR *normals = pModel->Vertices + pModel->NumVertices;
    Uint32 *face = M3dFace_First(normals, pModel->NumNormals);

    for (Sint32 i = 0; i < pModel->NumFaces; i++)
        face += FACELEN(face[CFACE_FLAGS]);
    return (Uint8 *)face - (Uint8 *)pModel;
}

/** Return the place of a source model in the built skater, or NoSkaterModel. */
Sint32 StrippedModel::source_to_build_index(Sint32 sourceIndex, PART_MAP *pPartMap)
{
    for (Sint32 i = 0; i < CustomSkaterPartDatabase::MaxParts; i++)
    {
        if (pPartMap[i].sourceIndex == sourceIndex) return pPartMap[i].buildIndex;
    }
    return NoSkaterModel;
}

/** Return the source model at a place of the built skater, or NoSkaterModel. */
Sint32 StrippedModel::build_to_source_index(Sint32 buildIndex, PART_MAP *pPartMap)
{
    for (Sint32 i = 0; i < CustomSkaterPartDatabase::MaxParts; i++)
    {
        if (pPartMap[i].buildIndex == buildIndex) return pPartMap[i].sourceIndex;
    }
    return NoSkaterModel;
}

/** Return whether a source model has a place in the built skater. */
bool StrippedModel::in_build_model(Sint32 sourceIndex, PART_MAP *pPartMap)
{
    return source_to_build_index(sourceIndex, pPartMap) != NoSkaterModel;
}

/** Pose a skater and join model 0 to model 1 and model 2 to model 3. */
void StrippedModel::CreateManualStitches(char *pModelFilename, SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, PART_MAP *pPartMap)
{
    CSuper *skater = new CSuper;

    skater->InitItem(pModelFilename);
    manual_stitch(skater, pSourceRegion, pBuildRegion, 0, 1, pPartMap);
    manual_stitch(skater, pSourceRegion, pBuildRegion, 2, 3, pPartMap);
    delete skater;
}

/**
 * Join every vertex of one model to the vertices of another that are less than
 * CLOSE_ENOUGH away from it on each axis.
 */
void StrippedModel::manual_stitch(CSuper *pSkater, SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, Sint32 partIndexA, Sint32 partIndexB, PART_MAP *pPartMap)
{
    SMatrix *pose = Decomp_GetAnimTransform(pSkater);
    Sint32 old_from = build_to_source_index(partIndexA, pPartMap);
    Sint32 old_to = build_to_source_index(partIndexB, pPartMap);
    SModel *from_model = pBuildRegion->ppModels[partIndexA];
    SModel *to_model = pBuildRegion->ppModels[partIndexB];
    SModel *old_from_model = pSourceRegion->ppModels[old_from];
    SModel *old_to_model = pSourceRegion->ppModels[old_to];
    SVECTOR *from_vertex = from_model->Vertices;
    SVECTOR *from_normal = from_vertex + from_model->NumVertices;
    SVECTOR *old_from_vertex = old_from_model->Vertices;

    for (Sint32 i = 0; i < old_from_model->NumVertices; i++)
    {
        SVECTOR *to_vertex = to_model->Vertices;
        SVECTOR *to_normal = to_vertex + to_model->NumVertices;
        SVECTOR *old_to_vertex = old_to_model->Vertices;

        for (Sint32 j = 0; j < old_to_model->NumVertices; j++)
        {
            VECTOR from_place;
            VECTOR to_place;
            long flag;

            M3dAsm_NewSetRotTransMatrix(&pose[old_from]);
            RotTrans(old_from_vertex, &from_place, &flag);
            M3dAsm_NewSetRotTransMatrix(&pose[old_to]);
            RotTrans(old_to_vertex, &to_place, &flag);

            if (abs(from_place.vx - to_place.vx) < CLOSE_ENOUGH && abs(from_place.vy - to_place.vy) < CLOSE_ENOUGH && abs(from_place.vz - to_place.vz) < CLOSE_ENOUGH)
                insert_stitch(pBuildRegion, from_vertex, to_vertex, from_normal, to_normal);

            old_to_vertex++;
            to_vertex++;
            to_normal++;
        }
        old_from_vertex++;
        from_vertex++;
        from_normal++;
    }
}

/**
 * Let one vertex and its normal use those of another model. Unless the other one
 * was shared before, the numbers of the shared vertices behind it go up by one.
 */
void StrippedModel::insert_stitch(SPSXRegion *pBuildRegion, SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex, SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal)
{
    bool found = false;
    Sint32 number = 0;
    SModel **models = pBuildRegion->ppModels;

    for (Sint32 i = 0; i < pBuildRegion->NumParts; i++)
    {
        SModel *model = models[i];
        SVECTOR *other = model->Vertices;
        SVECTOR *other_normal = other + model->NumVertices;

        for (Sint32 j = 0; j < model->NumVertices; j++)
        {
            if (other == pNewStitchVertex) found = true;
            if (other->pad & VERTEXFLAGS_STITCH)
            {
                if (!found) number++;
            }
            else if (other->pad & VERTEXFLAGS_GHOST)
            {
                if ((other->vx >> Vertex_StitchShift) >= number && !(pNewStitchVertex->pad & VERTEXFLAGS_STITCH))
                {
                    other->vx += 1 << Vertex_StitchShift;
                    other_normal->vx += 1 << Vertex_StitchShift;
                }
            }
            other++;
            other_normal++;
        }
    }

    pNewStitchVertex->pad |= VERTEXFLAGS_STITCH;
    pNewGhostVertex->vx = number << Vertex_StitchShift;
    pNewGhostVertex->vy = 0;
    pNewGhostVertex->vz = 0;
    pNewGhostVertex->pad |= VERTEXFLAGS_GHOST;
    pNewStitchNormal->pad |= VERTEXFLAGS_STITCH;
    pNewGhostNormal->vx = number << Vertex_StitchShift;
    pNewGhostNormal->vy = 0;
    pNewGhostNormal->vz = 0;
    pNewGhostNormal->pad |= VERTEXFLAGS_GHOST;
}
