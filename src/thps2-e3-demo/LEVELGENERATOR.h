#ifndef LEVELGENERATOR_INC_H
#define LEVELGENERATOR_INC_H

#include "TYPES.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "RAILSET.h"

#include "LEVELGEN.h"

struct FakeNode;

/** A place in the park where a skater starts. */
struct RestartPoint
{
    bool active;
    /** Its square, and its slot above the ground. */
    Sint32 x;
    Sint32 z;
    Sint32 y;
    /** Direction the skater faces. */
    Sint32 rot;
};

/** Size and theme of a park in memory. */
struct MapInfo
{
    Sint32 gridSizeIndex;
    Sint32 theme;
};

/** Makes a level out of the park: its models, zones, rails and trigger file. */
struct LevelGenerator
{
    enum { MAX_SOURCE_MODELS = 250, MAX_OUT_MODELS = 1200, MAX_PLAYER_RESTARTS = 2 };

    /** Width and depth of one square of the park. */
    static Sint32 GridCellWidth;
    /** Height of one slot. */
    static Sint32 GridCellHeight;
    /** Region of the generated level. */
    static Sint32 OutRegion;
    /** The pieces the player placed. */
    static GridCell **GridTab;

    /** The floor that is left between the pieces. */
    GridCell **FloorTab;
    char SourceFileName[16];
    Sint32 SourceRegion;
    EditorInModel SourceModelTab[MAX_SOURCE_MODELS];
    Uint32 NumSourceModels;
    EditorOutModel *OutModelList;
    MapCell **OutModelMap;
    EditorOutModel *FloorModelList;
    MapCell **FloorModelMap;
    /** The textures of the theme. */
    char LibraryFileName[16];
    Sint32 LibraryRegion;
    /** The walls around the park. */
    char ShellFileName[16];
    Sint32 ShellRegion;
    Sint32 FirstShellModel;
    Sint32 NumShellModels;
    /** Nothing reads it. */
    Sint32 ZoneCellWidth;
    Sint32 ZoneBytes;
    ZoneCell **ZoneTab;
    /** Rails of all the pieces. */
    RailSet OutRails;
    /** Nodes that become the trigger file. */
    FakeNode *NodeList;
    /** The models in the order they are drawn, sorted some at a time. */
    bool ResortGrid;
    EditorOutModel *CurrentSortModel;
    EditorOutModel *SortList[MAX_OUT_MODELS];
    Sint32 SortListEnd;
    Sint8 CameraDirX;
    Sint8 CameraDirZ;
    /** List from which the next model comes. */
    Sint32 CurrentSortList;
    RestartPoint MainRestart[MAX_PLAYER_RESTARTS];
    /** Whether the park is made to skate in and not for the editor. */
    bool GameBuild;

    /** Start with an empty level, to skate in or for the editor. */
    LevelGenerator(bool game_build);
    /** Give everything back. */
    ~LevelGenerator();
    /** Use the memory of the park, and empty the park if asked. */
    static void Init(bool clear_map);
    /** Load the pieces, walls and rails of a theme. */
    void LoadModels(char *file);
    /** Throw the theme away, with everything made from it. */
    void UnloadModels(void);
    /** Get memory for the floor and for the maps of the models. */
    void SetupMapArrays(void);
    /** Give the memory of the maps back. */
    void FreeMapArrays(void);
    /** Empty the park and give it another size, an entry of GridSizeMap. */
    void SwitchMaps(Sint32 new_map);
    /** Change the theme or the size of the park, or keep them with -1. */
    void NewThemeOrMap(Sint32 new_theme, Sint32 new_map, bool clear_map);
    /** Find out where the floor is. */
    void ProcessGrid(void);
    /** Delete the models of the pieces, and forget the restarts among them. */
    void ClearOutModels(void);
    /** Make a model for every piece in the park, and note the restarts among them. */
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
    /** Read a park, and return its size and theme. */
    static void LoadMapFromBuffer(Uint32 *in_buf, MapInfo *pInfo);
    /** Get memory for the park as it is saved, and return its size. */
    static Sint32 SaveMapToBuffer(Uint32 **ppOutBuf);
    /** Give the park another theme, with the pieces of that theme. */
    static void SetMapTheme(Sint32 theme);
    /** Put a piece into the park. If it is a player's restart, the highest
        model on the square of the one before is taken away. */
    void AddModel(Sint32 x, Sint32 z, Sint32 slot, Sint32 rot, Sint32 index);
    /** Take away the highest model on a square; pieces that raise the floor only if forced. */
    bool RemoveModelFromMap(Sint32 xmap, Sint32 zmap, Sint32 *no_lower_than, bool removeRisers);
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
    /** Put a model into its place in the drawing order. */
    void AddSortModel(EditorOutModel *pModel);
    /** Sort some more models for a camera that looks in a direction. */
    void SortModels(Sint32 cameraDirX, Sint32 cameraDirZ);
};

#endif // LEVELGENERATOR_INC_H
