#ifndef LEVELGENERATOR_INC_H
#define LEVELGENERATOR_INC_H

#include "TYPES.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "GAPPIECE.h"
#include "PUNGEETRIGGER.h"
#include "RAILSET.h"

#include "LEVELGEN.h"

struct FakeNode;

/** A gap the player put into the park (44 bytes). */
struct GapInfo
{
    enum { NameSize = 27 };
    /** Types besides those of the gaps of other levels. */
    enum { Unused = 0x80, Incomplete = 0x81 };

    /** Squares and slots of the models that the two sides of the gap are on. */
    Uint8 x[2];
    Uint8 y[2];
    Uint8 z[2];
    /** The side of the model, and how far the line goes past it. */
    Uint8 side[2];
    Uint8 extendLeft[2];
    Uint8 extendRight[2];
    Uint8 type;
    char name[NameSize];
    /** Entry of the table of points. */
    Sint32 points;
};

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
    enum {
        MAX_SOURCE_MODELS = 250,
        MAX_OUT_MODELS = 1200,
        MAX_GAPS = 10,
        MAX_PLAYER_RESTARTS = 2,
        MAX_HORSE_RESTARTS = 6,
        /** Faces a park can have. */
        MAX_FACES = 4000
    };

    /** Width and depth of one square of the park. */
    static Sint32 GridCellWidth;
    /** Height of one slot. */
    static Sint32 GridCellHeight;
    /** Region of the generated level. */
    static Sint32 OutRegion;
    /** Number of faces of the generated level. */
    static Sint32 sNumFacesInPark;
    /** The pieces and the gaps the player placed. */
    static GridCell **GridTab;
    static GapInfo *GapTab;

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
    /** Items of the level, and how many of them are pieces and floor. */
    Sint32 NumOutItems;
    Sint32 NumEdModels;
    /** The textures of the theme. */
    char LibraryFileName[16];
    Sint32 LibraryRegion;
    /** The walls around the park. */
    char ShellFileName[16];
    Sint32 ShellRegion;
    Sint32 NumShellModels;
    GapPiece *mpGapList;
    Sint32 NumGapModels;
    /** Side of a gap that still needs its other side. */
    GapPiece *mpBlinkingGap;
    /** Whether the models with gaps are lit up, and how brightly the one with the new gap is. */
    bool mIsGapToolActive;
    Sint32 mGapBlinkValue;
    Sint32 mGapBlinkDir;
    Item *mpFirstGapItem;
    PungeeTrigger *PungeeList;
    Sint32 NumPungees;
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
    Sint32 NumHorseRestarts;
    RestartPoint MainRestart[MAX_PLAYER_RESTARTS];
    RestartPoint HorseRestarts[MAX_HORSE_RESTARTS];
    Sint32 FogMinimum;
    Sint32 FogRange;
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
    /** Throw the file with the pieces away. */
    void UnloadSourceFiles(void);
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
    /** Delete the models of the gaps. */
    void ClearGapPieces(void);
    /** Make the two models of each gap. */
    void GenerateGapPieces(void);
    /** Delete the areas of the pungee pits. */
    void ClearPungees(void);
    /** Make an area for each pungee pit in the park. */
    void GeneratePungees(void);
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
    /** Start a gap on a model, or finish one.  Returns the gap, or NoGap without room for it. */
    Sint32 AddGapPiece(Sint32 x, Sint32 y, Sint32 z, Sint32 gap);
    /** Move one side of a gap after its values changed. */
    void RebuildGapPiece(Sint32 gap_index, Sint32 gap_half);
    /** Take away the gaps that touch a model. */
    void RemoveGapPiece(Sint32 x, Sint32 y, Sint32 z);
    /** Light up the models that have gaps. */
    void UpdateGapDisplay(bool gap_tool_active);
    /** Take away the highest model on a square; pieces that raise the floor only if forced. */
    bool RemoveModelFromMap(Sint32 xmap, Sint32 zmap, Sint32 *no_lower_than, bool removeRisers);
    /** Build the level and return its PSX data. */
    Uint32 *CreatePSX(Sint32 *ret_region, bool refresh_models);
    /** Add an item to the zones it touches and return their number. */
    Sint32 SetupZonesForObject(Sint32 side, Sint32 x, Sint32 z, Sint32 width, Sint32 length, Sint32 item, bool actual_create);
    /** Return the size of the zones, and write them if there is a buffer. */
    Sint32 CreateZonePacket(Sint32 *at, bool just_get_size, bool fake_zones);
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
    /** Show the gap of a model only. */
    void HideAllGapsExcept(EditorOutModel *pModel);
    /** Set the colors of the fade and the sky, and the fog. */
    void SetupFog(bool halved);
    /** Bring the fog closer when there are too many polygons. */
    void AdjustFog(void);
    /** Put a model into its place in the drawing order. */
    void AddSortModel(EditorOutModel *pModel);
    /** Sort some more models for a camera that looks in a direction. */
    void SortModels(Sint32 cameraDirX, Sint32 cameraDirZ);
    /** Return how many faces the park can still get. */
    static Sint32 GetNumFreeFaces(void);
};

#endif // LEVELGENERATOR_INC_H
