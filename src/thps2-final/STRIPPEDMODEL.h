// The model of a built skater without the parts that are covered.
#ifndef STRIPPEDMODEL_INC_H
#define STRIPPEDMODEL_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "PSXREGION.h"

struct CSuper;

/** Stands for no model, of the source or of the built skater. */
enum { NoSkaterModel = -1 };

/** Where one of the source models goes in the built skater. */
struct PART_MAP
{
    Sint32 sourceIndex;
    /** Model of the skater, or NoSkaterModel for a part that is not used. */
    Sint32 buildIndex;
};

/** Number of shared vertices in front of a model of a region. */
struct STITCH_LOG
{
    Sint32 firstStitchIndex;
};

/** Copies the visible models of the skater parts to another region and joins them there. */
class StrippedModel : public CClass
{
public:
    /** Copy the visible models and correct their shared vertices. */
    StrippedModel(SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, PART_MAP *pPartMap);
    /** The models stay in their region. */
    virtual ~StrippedModel();
    /** Join the two pairs of models that are not joined in the file. */
    void CreateManualStitches(char *pModelFilename, SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, PART_MAP *pPartMap);

private:
    /** Record how many shared vertices are in front of each model. */
    void log_stitches(SPSXRegion *pRegion, STITCH_LOG *pStitchLog);
    /** Give the target copies of the models that have a place in the skater. */
    void copy_visible_models(SPSXRegion *pSrcRegion, SPSXRegion *pDestRegion, PART_MAP *pPartMap);
    /** Correct the numbers of the shared vertices of the copies. */
    void reorder_stitches(SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, STITCH_LOG *pSourceStitchLog, PART_MAP *pPartMap);
    /** Meant to check the shared vertices; does nothing. */
    void check_stitches();
    /** Return the number of vertices of a model that other models use. */
    Sint32 get_stitch_count(SModel *pModel);
    /** Return the size of a model in bytes. */
    Sint32 get_model_size(SModel *pModel);
    /** Return the place of a source model in the skater, or NoSkaterModel. */
    Sint32 source_to_build_index(Sint32 sourceIndex, PART_MAP *pPartMap);
    /** Return the source model at a place of the skater, or NoSkaterModel. */
    Sint32 build_to_source_index(Sint32 buildIndex, PART_MAP *pPartMap);
    /** Return whether a source model has a place in the skater. */
    bool in_build_model(Sint32 sourceIndex, PART_MAP *pPartMap);
    /** Join the vertices of one model to those of another that are close to them. */
    void manual_stitch(CSuper *pSkater, SPSXRegion *pSourceRegion, SPSXRegion *pBuildRegion, Sint32 partIndexA, Sint32 partIndexB, PART_MAP *pPartMap);
    /** Let a vertex and its normal use those of another model. */
    void insert_stitch(SPSXRegion *pBuildRegion, SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex, SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal);
};

#endif // STRIPPEDMODEL_INC_H
