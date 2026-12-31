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

/** Model of a piece that stands in the park. */
struct EditorOutModel : CClass
{
    /**
     * Which faces are compared with those of the neighbors, to hide the ones that cover
     * each other: none, those that are still visible, or all, with the hidden ones too.
     */
    enum { CompareNoFaces = 0, CompareVisibleFaces = 1, CompareAllFaces = 2 };

    /** Models that can touch this one. */
    enum { MaxNeighbors = 16 };

    bool DeleteModelRequest;
    /** CompareNoFaces, CompareVisibleFaces or CompareAllFaces. */
    Uint8 FaceRemovalRequest;
    bool RestoreFacesRequest;
    Uint8 RestoreFacesSide;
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
    Uint8 WCell;
    Uint8 HCell;
    Uint8 LCell;
    Sint16 X;
    Sint16 Y;
    Sint16 Z;
    /** Quarter turns, 0 to 3. */
    Uint8 Rot;
    EditorInModel *SourceModel;
    SModel *TargetModel;
    Item *TargetItem;
    EditorOutModel *Next;

    /** Shared output-face pool. */
    static ModelFace2 *FaceBuf;
    /** Next candidate entry in the output-face pool. */
    static Sint32 CurrentFace;
    /** How far the light changes a color from neutral, in percent. */
    static Sint32 DaMix;
    /** Brightness of the lights, and how much of it gets lost with distance. */
    static Sint32 LightIntensity;
    static Sint32 FallOff;
    /** Light-intensity lookup shared by every generated model. */
    static Uint8 *IntensityLookup;
    /** Color-mix lookup shared by every generated model. */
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
};

#endif // EDITOROUTMODEL_INC_H
