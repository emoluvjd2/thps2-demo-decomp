#ifndef EDITOROUTMODEL_INC_H
#define EDITOROUTMODEL_INC_H

#include "TYPES.h"
#include "globals.h"
#include "EDITORINMODEL.h"
#include "SMODEL.h"

/** Visibility record paired with a source model face. */
struct ModelFace2
{
    Sint32 area;
    bool alive;
    Sint8 orientation;
    ModelFace *sourceFace;
    ModelFace2 *next;
};

/** Generated model placed in the level-editor occupancy maps (128 bytes). */
struct EditorOutModel : CClass {
    bool DeleteModelRequest;
    Uint8 FaceRemovalRequest;
    bool RestoreFacesRequest;
    Uint8 RestoreFacesSide;
    Uint16 Size;
    Uint16 NumVertices;
    Uint16 NumNormals;
    Uint16 NumFaces;
    Uint8 NumNeighbors;
    Uint8 mFirstEasternNeighbor;
    EditorOutModel *Neighbors[16];
    ModelFace2 *Faces;
    Uint8 XCell;
    Uint8 YCell;
    Uint8 ZCell;
    Uint8 WCell;
    Uint8 HCell;
    Uint8 LCell;
    Sint16 X;
    Sint16 Y;
    Sint16 Z;
    Uint8 Rot;
    EditorInModel *SourceModel;
    SModel *TargetModel;
    Item *TargetItem;
    EditorOutModel *Next;

    /** Shared output-face pool. */
    static ModelFace2 *FaceBuf;
    /** Next candidate entry in the output-face pool. */
    static Sint32 CurrentFace;
    static Sint32 DaMix;
    static Sint32 LightIntensity;
    static Sint32 FallOff;
    /** Light-intensity lookup shared by every generated model. */
    static Uint8 *IntensityLookup;
    /** Colour-mix lookup shared by every generated model. */
    static Uint8 *MixLookup;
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
    EditorOutModel(EditorInModel *source, Sint32 id);
    ~EditorOutModel();
    /** Restores every generated face to its live state. */
    void RestoreFaces(void);
    /** Removes faces hidden by one neighbor on the given side. */
    void RemoveSomeHiddenFaces(EditorOutModel *neighbor, Sint32 orientation);
    /** Removes hidden faces shared with neighboring generated models. */
    void RemoveAllHiddenFaces(void);
    /** Measures this model's serialized data. */
    Sint32 SetModelDataSize(bool game_build);
    /** Serializes this model's data into a PSX level image. */
    Sint32 CreateModelData(char *pData, bool game_build);
    /** Restores or hides shared faces against one neighboring side. */
    void UnhideSharedFaces(
        bool unhide, EditorOutModel *wire_model, Uint8 against);
};

#endif // EDITOROUTMODEL_INC_H
