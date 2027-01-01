#ifndef EDITOROUTMODEL_INC_H
#define EDITOROUTMODEL_INC_H

#include "TYPES.h"
#include "EDITORMEMORY.h"
#include "EDITORINMODEL.h"
#include "SMODEL.h"

struct GapPiece;

/** Visibility record paired with a source model face. */
struct ModelFace2
{
    Sint32 area;
    bool alive;
    Sint8 orientation;
    ModelFace *sourceFace;
    ModelFace2 *next;
};

/** Model of a piece that stands in the park. */
struct EditorOutModel
{
    enum { MaxNeighbors = 16, MaxLights = 8 };
    /** Size of the output-face pool, and how many of its faces are kept in reserve. */
    enum { NumPoolFaces = 2540, NumSpareFaces = 40 };
    /**
     * Which faces are compared with those of the neighbors, to hide the ones that cover
     * each other: none, those that are still visible, or all, with the hidden ones too.
     */
    enum { CompareNoFaces = 0, CompareVisibleFaces = 1, CompareAllFaces = 2 };

    bool DeleteModelRequest;
    /** CompareNoFaces, CompareVisibleFaces or CompareAllFaces. */
    Uint8 FaceRemovalRequest;
    bool RestoreFacesRequest;
    Uint16 Size;
    Uint16 NumVertices;
    Uint16 NumNormals;
    Uint16 NumFaces;
    Uint8 NumNeighbors;
    Uint8 mFirstEasternNeighbor;
    EditorOutModel *Neighbors[MaxNeighbors];
    ModelFace2 *Faces;
    Uint8 XCell;
    Uint8 YCell;
    Uint8 ZCell;
    Sint8 WCell;
    Sint8 HCell;
    Sint8 LCell;
    /** Slots the model reaches, also when it only takes up one. */
    Sint8 RealHCell;
    Sint16 X;
    Sint16 Y;
    Sint16 Z;
    /** Quarter turns, 0 to 3. */
    Uint8 Rot;
    EditorInModel *SourceModel;
    bool IsFloor;
    SModel *TargetModel;
    Item *TargetItem;
    EditorOutModel *Next;
    /** Side of a gap that is on this model. */
    GapPiece *mpGapPiece;

    /** Shared output-face pool. */
    static ModelFace2 *FaceBuf;
    /** Next candidate entry in the output-face pool. */
    static Sint32 CurrentFace;
    /** Number of entries of the output-face pool in use. */
    static Sint32 NumUsedFaces;
    static Sint32 DaMix;
    static Sint32 LightIntensity;
    static Sint32 FallOff;
    static Sint32 NumLights;
    /** Light-intensity lookup shared by every generated model. */
    static Uint8 *IntensityLookup;
    /** Color-mix lookup shared by every generated model. */
    static Uint8 *MixLookup;
    /** World-space positions of the editor's model lights. */
    static Vector LightLoc[MaxLights];
    /** World-space directions of the editor's model lights. */
    static Vector LightVect[MaxLights];

    /** Sets the lights of the park's theme and allocates the shared tables. */
    static void Init(void);
    /** Builds the lighting tables. */
    static void SetupLightingTables(void);
    /** Releases the shared output-model lookup tables and face pool. */
    static void Cleanup(void);
    /** Returns a free record from the output-face pool. */
    static ModelFace2 *NewFace(void);
    /** Returns how many faces the output-face pool can still hold. */
    static Sint32 GetNumAvailableFaces(void);
    /** Makes a model for a piece, with an output face for each upright face. The id is not used. */
    EditorOutModel(EditorInModel *source, Sint32 id);
    /** Gives the faces of the model back to the pool. */
    ~EditorOutModel();
    /** Brings all the hidden faces back. */
    void RestoreFaces(void);
    /** Hides the faces of this model and one neighbor that cover each other. */
    void RemoveSomeHiddenFaces(EditorOutModel *neighbor, Sint32 orientation);
    /** Hides the faces that this model and all its neighbors cover from each other. */
    void RemoveAllHiddenFaces(void);
    /** Counts the faces of the model and returns its size in bytes. */
    Sint32 SetModelDataSize(bool game_build);
    /** Writes the model, turned the way it stands in the park, and returns its size. */
    Sint32 CreateModelData(char *pData, bool game_build);
    /** Shows the hidden faces on one side, or makes all hidden faces invisible again. */
    void UnhideSharedFaces(bool unhide, EditorOutModel *wire_model, Uint8 against);
    /** Gives the whole model one blue color, or its own colors back. */
    void SetHighlight(bool on, Sint32 brightness);
};

/** The lights over a park. */
struct ParkLights
{
    Uint8 numLights;
    /** How far the light changes a color from neutral, in percent. */
    Sint32 mix;
    Sint32 intensity;
    Sint32 falloff;
    struct
    {
        Uint8 x;
        Uint8 z;
    } lightLoc[EditorOutModel::MaxLights];
};
extern ParkLights TheLightInfo[];

#endif // EDITOROUTMODEL_INC_H
