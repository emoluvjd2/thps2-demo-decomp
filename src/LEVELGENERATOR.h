#ifndef LEVELGENERATOR_INC_H
#define LEVELGENERATOR_INC_H

#include "TYPES.h"
#include "globals.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "RAILINFO.h"

#include "LEVELGEN.h"

/**
 * Level generator: source and output model tables, occupancy maps, zones and
 * generated rails (42548 bytes / 0xA634).
 */
struct LevelGenerator : CClass {
    /** Width and depth of one editor-grid cell. */
    static s32 GridCellWidth;
    /** Height of one vertical editor-grid slot. */
    static s32 GridCellHeight;
    /** Region slot holding the generated editor-level output. */
    static s32 OutRegion;
    /** Shared 24-by-24 editor model-placement grid. */
    static GridCell GridTab[EditorSide][EditorSide];

    u32 NumSourceModels;
    char SourceFileName[16];
    s32 SourceRegion;
    EditorInModel SourceModelTab[150];
    char ShellFileName[16];
    s32 ShellRegion;
    EditorOutModel *OutModelList;
    MapCell OutModelMap[EditorSide][EditorSide];
    /** Whether generated model data is being emitted for an in-game build. */
    bool GameBuild;
    s32 ZoneCellWidth;
    s32 ZoneBytes;
    ZoneCell **ZoneTab;
    /** Generated rails owned by this level generator. */
    RailInfo OutRails;
    GridCell FloorTab[EditorSide][EditorSide];
    EditorOutModel *FloorModelList;
    MapCell FloorModelMap[EditorSide][EditorSide];
    s32 FirstShellModel;
    s32 NumShellModels;

    /** Constructs a generator for editor or in-game output. */
    LevelGenerator(bool game_build);
    /** Releases the generator's models, shared output tables and rails. */
    ~LevelGenerator();
    /** Initializes the shared editor grid and model tables. */
    static void Init(void);
    /** Loads source models for one level theme. */
    void LoadModels(char *file);
    /** Releases every loaded source model. */
    void UnloadModels(void);
    void ProcessGrid(void);
    void ClearOutModels(void);
    void GenerateOutModels(void);
    void RemoveDeletedModels(void);
    void FigureOutNeighbors(void);
    void ClearFloorModels(void);
    void GenerateFloorModels(void);
    void HideFloorPieces(void);
    void LoadRails(char *file);
    /** Releases the shared generated-level output. */
    static void UnloadOutPSX(bool killBuffers);
    /** Loads a saved park map into the shared editor state. */
    static void LoadMap(char *load_name);
    /** Selects the active editor map theme. */
    static void SetMapTheme(s32 theme);
    /** Removes the uppermost model occupying one editor map cell. */
    bool RemoveModelFromMap(s32 xmap, s32 zmap, s32 *no_lower_than,
                            EditorInModel **ret_model);
    /** Builds a runtime PSX level image and returns its allocated word buffer. */
    u32 *CreatePSX(s32 *ret_region, bool refresh_models);
    /** Returns the zone packet size in bytes. Pass a buffer to write the packet. */
    s32 CreateZonePacket(s32 *at);
    /** Builds the rail list from the placed models. */
    void CreateRails(void);
    /** Builds the generated level's trigger data. */
    void FakeTrig(void);
    /** Updates shared faces around one placed model. */
    void UnhideFaces(EditorOutModel *das_model, bool on);
    /** Restores or hides the floor beneath one placed model. */
    void UnhideFloor(EditorOutModel *das_model, bool unhide);
    /** Applies wall visibility for the active editor view. */
    void HideWalls(bool hide);
    /** Adds one source model to the editor occupancy map. */
    void AddModel(s32 x, s32 z, s32 slot, s32 rot, s32 index);
    /** Removes the model in one slot of an editor map cell. */
    void KillModel(s32 x, s32 z, s32 slot);
};

#endif // LEVELGENERATOR_INC_H
