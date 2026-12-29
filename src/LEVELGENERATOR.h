#ifndef LEVELGENERATOR_INC_H
#define LEVELGENERATOR_INC_H

#include "TYPES.h"
#include "globals.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "RAILINFO.h"

#include "LEVELGEN.h"

/** Makes a level out of the park: its models, zones, rails and trigger file. */
struct LevelGenerator : CClass {
    /** Width and depth of one square of the park. */
    static Sint32 GridCellWidth;
    /** Height of one slot. */
    static Sint32 GridCellHeight;
    /** Region of the generated level. */
    static Sint32 OutRegion;
    /** The pieces the player placed. */
    static GridCell GridTab[EditorSide][EditorSide];

    /** The pieces of the theme. */
    Uint32 NumSourceModels;
    char SourceFileName[16];
    Sint32 SourceRegion;
    EditorInModel SourceModelTab[150];
    /** The walls around the park. */
    char ShellFileName[16];
    Sint32 ShellRegion;
    /** The models of the placed pieces, and which one is where. */
    EditorOutModel *OutModelList;
    MapCell OutModelMap[EditorSide][EditorSide];
    /** Whether the park is made to skate in and not for the editor. */
    bool GameBuild;
    Sint32 ZoneCellWidth;
    Sint32 ZoneBytes;
    ZoneCell **ZoneTab;
    /** Rails of all the pieces. */
    RailInfo OutRails;
    /** The floor that is left between the pieces, and its models. */
    GridCell FloorTab[EditorSide][EditorSide];
    EditorOutModel *FloorModelList;
    MapCell FloorModelMap[EditorSide][EditorSide];
    Sint32 FirstShellModel;
    Sint32 NumShellModels;

    /** Start with an empty level, to skate in or for the editor. */
    LevelGenerator(bool game_build);
    /** Give everything back. */
    ~LevelGenerator();
    /** Empty the park. */
    static void Init(void);
    /** Load the pieces, walls and rails of a theme. */
    void LoadModels(char *file);
    /** Throw the theme away, with everything made from it. */
    void UnloadModels(void);
    /** Find out where the floor is. */
    void ProcessGrid(void);
    /** Delete the models of the pieces. */
    void ClearOutModels(void);
    /** Make a model for every piece in the park. */
    void GenerateOutModels(void);
    /** Delete the models that were taken away. */
    void RemoveDeletedModels(void);
    /** List for each model the ones that touch it. */
    void FigureOutNeighbors(void);
    /** Delete the models of the floor. */
    void ClearFloorModels(void);
    /** Make the models of the floor. */
    void GenerateFloorModels(void);
    /** In the editor, hide the floor under the pieces that ask for it. */
    void HideFloorPieces(void);
    /** Load the rails of a theme and give them to its pieces. */
    void LoadRails(char *file);
    /** Throw the generated level away. */
    static void UnloadOutPSX(bool killBuffers);
    /** Read a park from a file. */
    static void LoadMap(char *load_name);
    /** Give the park another theme, with the pieces of that theme. */
    static void SetMapTheme(Sint32 theme);
    /** Take away the highest model on a square. */
    bool RemoveModelFromMap(Sint32 xmap, Sint32 zmap, Sint32 *no_lower_than,
                            EditorInModel **ret_model);
    /** Build the level and return its PSX data. */
    Uint32 *CreatePSX(Sint32 *ret_region, bool refresh_models);
    /** Return the size of the zones, and write them if there is a buffer. */
    Sint32 CreateZonePacket(Sint32 *at);
    /** Collect the rails of all pieces and join those that meet. */
    void CreateRails(void);
    /** Build the trigger file. */
    void FakeTrig(void);
    /** Show or hide the faces that the models around a model share with it. */
    void UnhideFaces(EditorOutModel *das_model, bool on);
    /** Show or hide the floor under a model. */
    void UnhideFloor(EditorOutModel *das_model, bool unhide);
    /** Show or hide the walls around the park. */
    void HideWalls(bool hide);
    /** Put a piece into the park. */
    void AddModel(Sint32 x, Sint32 z, Sint32 slot, Sint32 rot, Sint32 index);
    /** Take the piece in one slot of a square away. */
    void KillModel(Sint32 x, Sint32 z, Sint32 slot);
};

#endif // LEVELGENERATOR_INC_H
