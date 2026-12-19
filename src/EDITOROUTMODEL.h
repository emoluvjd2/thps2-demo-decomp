#ifndef EDITOROUTMODEL_INC_H
#define EDITOROUTMODEL_INC_H

#include "globals.h"

struct EditorInModel;
struct ModelFace;
struct SModel;
struct Item;

/** Visibility record paired with a source model face. */
struct ModelFace2
{
    int area;
    bool alive;
    signed char orientation;
    ModelFace *sourceFace;
    ModelFace2 *next;
};

/** Generated model placed in the level-editor occupancy maps (128 bytes). */
struct EditorOutModel : CClass {
    bool DeleteModelRequest;
    unsigned char FaceRemovalRequest;
    bool RestoreFacesRequest;
    unsigned char RestoreFacesSide;
    unsigned short Size;
    unsigned short NumVertices;
    unsigned short NumNormals;
    unsigned short NumFaces;
    unsigned char NumNeighbors;
    unsigned char mFirstEasternNeighbor;
    EditorOutModel *Neighbors[16];
    ModelFace2 *Faces;
    unsigned char XCell;
    unsigned char YCell;
    unsigned char ZCell;
    unsigned char WCell;
    unsigned char HCell;
    unsigned char LCell;
    short X;
    short Y;
    short Z;
    unsigned char Rot;
    EditorInModel *SourceModel;
    SModel *TargetModel;
    Item *TargetItem;
    EditorOutModel *Next;

    /** Colour-mix lookup shared by every generated model. */
    static unsigned char *MixLookup;
    /** Light-intensity lookup shared by every generated model. */
    static unsigned char *IntensityLookup;
    static int FallOff;
    static int LightIntensity;
    static int DaMix;
    /** Next candidate entry in the output-face pool. */
    static int CurrentFace;
    /** Shared output-face pool. */
    static ModelFace2 *FaceBuf;
    /** World-space directions of the editor's four model lights. */
    static Vector LightVect[4];
    /** World-space positions of the editor's four model lights. */
    static Vector LightLoc[4];

    /** Initializes shared lighting tables and the output-face pool. */
    static void Init(void);
    /** Releases the shared output-model lookup tables and face pool. */
    static void Cleanup(void);
    /** Returns a free record from the output-face pool. */
    static ModelFace2 *NewFace(void);
    /** Constructs one generated model from its source model and editor id. */
    EditorOutModel(EditorInModel *source, int id);
    ~EditorOutModel();
    /** Restores every generated face to its live state. */
    void RestoreFaces(void);
    /** Removes faces hidden by one neighbor on the given side. */
    void RemoveSomeHiddenFaces(EditorOutModel *neighbor, int orientation);
    /** Removes hidden faces shared with neighboring generated models. */
    void RemoveAllHiddenFaces(void);
    /** Measures this model's serialized data. */
    int SetModelDataSize(bool game_build);
    /** Serializes this model's data into a PSX level image. */
    int CreateModelData(char *pData, bool game_build);
    /** Restores or hides shared faces against one neighboring side. */
    void UnhideSharedFaces(
        bool unhide, EditorOutModel *wire_model, unsigned char against);
};

#endif // EDITOROUTMODEL_INC_H
