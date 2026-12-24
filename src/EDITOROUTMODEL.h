#ifndef EDITOROUTMODEL_INC_H
#define EDITOROUTMODEL_INC_H

#include "TYPES.h"
#include "globals.h"
#include "EDITORINMODEL.h"
#include "SMODEL.h"

/** Visibility record paired with a source model face. */
struct ModelFace2
{
    s32 area;
    bool alive;
    s8 orientation;
    ModelFace *sourceFace;
    ModelFace2 *next;
};

/** Generated model placed in the level-editor occupancy maps (128 bytes). */
struct EditorOutModel : CClass {
    bool DeleteModelRequest;
    u8 FaceRemovalRequest;
    bool RestoreFacesRequest;
    u8 RestoreFacesSide;
    u16 Size;
    u16 NumVertices;
    u16 NumNormals;
    u16 NumFaces;
    u8 NumNeighbors;
    u8 mFirstEasternNeighbor;
    EditorOutModel *Neighbors[16];
    ModelFace2 *Faces;
    u8 XCell;
    u8 YCell;
    u8 ZCell;
    u8 WCell;
    u8 HCell;
    u8 LCell;
    s16 X;
    s16 Y;
    s16 Z;
    u8 Rot;
    EditorInModel *SourceModel;
    SModel *TargetModel;
    Item *TargetItem;
    EditorOutModel *Next;

    /** Shared output-face pool. */
    static ModelFace2 *FaceBuf;
    /** Next candidate entry in the output-face pool. */
    static s32 CurrentFace;
    static s32 DaMix;
    static s32 LightIntensity;
    static s32 FallOff;
    /** Light-intensity lookup shared by every generated model. */
    static u8 *IntensityLookup;
    /** Colour-mix lookup shared by every generated model. */
    static u8 *MixLookup;
    /** World-space positions of the editor's four model lights. */
    static Vector LightLoc[4];
    /** World-space directions of the editor's four model lights. */
    static Vector LightVect[4];

    /** Initializes shared lighting tables and the output-face pool. */
    static void Init(void);
    /** Releases the shared output-model lookup tables and face pool. */
    static void Cleanup(void);
    /** Returns a free record from the output-face pool. */
    static ModelFace2 *NewFace(void);
    /** Constructs one generated model from its source model and editor id. */
    EditorOutModel(EditorInModel *source, s32 id);
    ~EditorOutModel();
    /** Restores every generated face to its live state. */
    void RestoreFaces(void);
    /** Removes faces hidden by one neighbor on the given side. */
    void RemoveSomeHiddenFaces(EditorOutModel *neighbor, s32 orientation);
    /** Removes hidden faces shared with neighboring generated models. */
    void RemoveAllHiddenFaces(void);
    /** Measures this model's serialized data. */
    s32 SetModelDataSize(bool game_build);
    /** Serializes this model's data into a PSX level image. */
    s32 CreateModelData(char *pData, bool game_build);
    /** Restores or hides shared faces against one neighboring side. */
    void UnhideSharedFaces(
        bool unhide, EditorOutModel *wire_model, u8 against);
};

#endif // EDITOROUTMODEL_INC_H
