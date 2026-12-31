// LEVELGEN.cpp -- The level generator: turns the pieces and gaps of a park into
// the models, floor, zones, rails and trigger file of a level.

#include "LEVELGENERATOR.h"
#include "CARD.h"
#include "CAREER.h"
#include "DBAPI.h"
#include "EDITORGLOBAL.h"
#include "EDITORPIECES.h"
#include "ENVIROLIST.h"
#include "ENVREGIONS.h"
#include "FACEREMOVAL.h"
#include "FAKENODE.h"
#include "FRONT.h"
#include "M3DCOLOURSTATE.h"
#include "M3DINIT.h"
#include "M3DZONE.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MEM.h"
#include "MODELBOUNDS.h"
#include "PACK.h"
#include "PAL.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "RAIL.h"
#include "RAILSTRING.h"
#include "SPOOL.h"
#include "SPOOLENV.h"
#include "TEXTURE.h"
#include "TRANSPARENTPALFOREDITOR.h"
#include "TRIG.h"
#include "TRIGNODE.h"
#include "TRIGSTATE.h"
#include "UTILS.h"
#include <LIBGTE.H>
#include <MEMORY.H>
#include <STDIO.H>
#include <STRINGS.H>
#include "TYPES.h"
#include "EDITORINMODEL.h"
#include "EDITOROUTMODEL.h"
#include "SMODEL.h"
#include <LIBETC.H>
#include <LIBGPU.H>
#include "SVIEWPORT.h"
#include "LEVELGEN.h"
#include <STDDEF.H>
#include "FILEIO.h"
#include "ANGLE.h"

/** Files in which a park is saved, the older one only for parks of 24 by 24 squares. */
enum { OldParkVersion = 20001, ParkVersion = 20002 };

/** How a park file packs its numbers. Rotations are quarter turns. */
enum { SlotCountBits = 3, SlotCountMask = (1 << SlotCountBits) - 1, RotationBits = 2, RotationMask = (1 << RotationBits) - 1 };

/** Width of a square of the park and height of a slot, and a width of zones that nothing uses. */
enum { SquareWidth = 340, SlotHeight = 170, UnusedZoneWidth = 800 };

/** The models of a park get numbers by their squares, a hundred to each row. */
enum { SquareNumbersPerRow = 100 };

/** What the older files have for each square. */
struct OldSavedCell
{
    Sint16 modelIndex[NUM_CELL_SLOTS];
    /** Slots in use, and two bits for the rotation of each piece. */
    Uint16 rotInfo;
};

/** What a park file has for each square. */
struct SavedCell
{
    Uint8 modelIndex[NUM_CELL_SLOTS];
    /** Slots in use, and two bits for the rotation of each piece. */
    Uint16 rotInfo;
};

/** Lists of models that a level is made of. */
enum { PlacedModels, FloorModels, NumModelLists };

/**
 * Start with an empty level: no theme, no models and no rails.  Also set the
 * usual fog, with black as the color that far things fade to.
 *
 * @param game_build  Whether the level is built for play rather than for the
 *                    editor.
 */
LevelGenerator::LevelGenerator(bool game_build)
{
    GameBuild = game_build;
    SourceRegion = NoRegion;
    ShellRegion = NoRegion;
    ZoneCellWidth = UnusedZoneWidth;
    FloorTab = 0;
    OutModelMap = 0;
    FloorModelMap = 0;
    SetupMapArrays();
    OutModelList = 0;
    ClearOutModels();
    FloorModelList = 0;
    ClearFloorModels();
    EditorInModel::InitFaceBlocks(true);
    EditorOutModel::Init();
    M3d_FadeColour = DbBlackSky;
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);

    ResortGrid = true;
    CurrentSortModel = 0;
    MainRestart[0].active = false;
    MainRestart[1].active = false;
}

/** Throw the level and the theme away and free all their memory. */
LevelGenerator::~LevelGenerator()
{
    UnloadModels();
    ClearOutModels();
    ClearFloorModels();
    EditorInModel::FreeFaceBlocks();
    EditorOutModel::Cleanup();
    FreeMapArrays();
}

/**
 * Use the memory of the park.
 *
 * @param clear_map  Also empty the park.
 */
void LevelGenerator::Init(bool clear_map)
{
    GridCell *pCells = GenerateMap[0];
    for (Sint32 i = 0; i < GridSizeZ; i++)
    {
        GenerateMap[i] = pCells;
        pCells += GridSizeX;
    }
    GridTab = GenerateMap;
    GridCellWidth = SquareWidth;
    GridCellHeight = SlotHeight;

    if (clear_map)
    {
        for (Sint32 i = 0; i < GridSizeZ; i++)
        {
            for (Sint32 j = 0; j < GridSizeX; j++)
            {
                for (Sint32 s = 0; s < NUM_CELL_SLOTS; s++)
                {
                    GridTab[i][j].modelIndex[s] = NoGridModel;
                    GridTab[i][j].numUsedSlots = 1;
                    GridTab[i][j].rot[s] = 0;
                }
            }
        }
    }

    OutRegion = NoRegion;
}

/**
 * Load a theme: the textures from <file>_L, the walls for the size of the park
 * from <file>_W and a number, the pieces from <file>, and the rails of the pieces
 * from <file>_T.
 *
 * @param file  Name of the theme's files.
 */
void LevelGenerator::LoadModels(char *file)
{
    if (GameBuild)
    {
        TransparentPalForEditor = true;
    }
    UnloadModels();
    EditorInModel::InitFaceBlocks(false);

    // Nothing uses the number of pieces.
    Sint32 piece = 0;
    while (PieceMap[piece].map[0] != DEAD_PIECE)
    {
        piece++;
    }

    sprintf(LibraryFileName, "%s_L", file);
    LibraryRegion = Spool_PSX(LibraryFileName, FILE_PSX, 0, BIGHEAP);
    Spool_Sync();

    {
        Sint32 x;
        for (x = 0; file[x] != '\0'; x++)
        {
            ShellFileName[x] = file[x];
        }
        ShellFileName[x++] = '_';
        ShellFileName[x++] = 'W';
        ShellFileName[x++] = '1' + GridSizeIndex;
        ShellFileName[x] = '\0';
    }

    ShellRegion = Spool_PSX(ShellFileName, FILE_PSX, 0, SMALLHEAP);
    Spool_Sync();

    SourceRegion = Spool_PSX(file, FILE_PSX, 0, SMALLHEAP);
    strcpy(SourceFileName, file);
    Spool_Sync();

    Uint32 *pPSX = PSXRegion[SourceRegion].pPSX;
    Sint32 num_items = PSXFile_ItemCount(pPSX);
    SModel **ppModels = PSXFile_Models(pPSX, num_items);
    NumSourceModels = PSXFile_ModelCount(ppModels);

    SItem *items = PSXFile_Items(pPSX);
    for (Sint32 i = 0; i < num_items; i++)
    {
        SourceModelTab[i].railXOff = items[i].Position.vx >> FRACBITS;
        SourceModelTab[i].railYOff = items[i].Position.vy >> FRACBITS;
        SourceModelTab[i].railZOff = items[i].Position.vz >> FRACBITS;
    }

    Spool_SkipPackets(pPSX);

    for (Sint32 i = 0; i < NumSourceModels; i++)
    {
        SourceModelTab[i].SetData(ppModels[i], i);
    }

    {
        char trig_file[32];
        Sint32 x;
        for (x = 0; file[x] != '\0'; x++)
        {
            trig_file[x] = file[x];
        }
        trig_file[x++] = '_';
        trig_file[x++] = 'T';
        trig_file[x] = '\0';

        LoadRails(trig_file);
    }

    TransparentPalForEditor = false;
}

/** Throw the theme away, with everything that was made from it. */
void LevelGenerator::UnloadModels(void)
{
    ClearOutModels();
    ClearFloorModels();
    EditorInModel::FreeFaceBlocks();

    for (Uint32 i = 0; i < NumSourceModels; i++)
    {
        SourceModelTab[i].KillModelInfo();
    }

    if (SourceRegion != NoRegion)
    {
        Spool_ClearPSX(SourceFileName);
    }
    SourceRegion = NoRegion;
    if (ShellRegion != NoRegion)
    {
        Spool_ClearPSX(ShellFileName);
    }
    ShellRegion = NoRegion;
    if (LibraryRegion != NoRegion)
    {
        Spool_ClearPSX(LibraryFileName);
    }
    LibraryRegion = NoRegion;

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/** Get memory for the floor and for the maps of the models. */
void LevelGenerator::SetupMapArrays(void)
{
    FloorTab = (GridCell **)Mem_New(GridSizeZ * sizeof(GridCell *), SMALLHEAP, 1);
    GridCell *pFloor = (GridCell *)Mem_New(GridSizeX * sizeof(GridCell) * GridSizeZ, SMALLHEAP, 1);
    for (Sint32 i = 0; i < GridSizeZ; i++)
    {
        FloorTab[i] = pFloor;
        pFloor += GridSizeX;
    }

    OutModelMap = (MapCell **)Mem_New(GridSizeZ * sizeof(MapCell *), SMALLHEAP, 1);
    MapCell *pOut = (MapCell *)Mem_New(GridSizeX * sizeof(MapCell) * GridSizeZ, SMALLHEAP, 1);
    for (Sint32 i = 0; i < GridSizeZ; i++)
    {
        OutModelMap[i] = pOut;
        pOut += GridSizeX;
    }

    FloorModelMap = (MapCell **)Mem_New(GridSizeZ * sizeof(MapCell *), SMALLHEAP, 1);
    MapCell *pFloorModels = (MapCell *)Mem_New(GridSizeX * sizeof(MapCell) * GridSizeZ, SMALLHEAP, 1);
    for (Sint32 i = 0; i < GridSizeZ; i++)
    {
        FloorModelMap[i] = pFloorModels;
        pFloorModels += GridSizeX;
    }
}

/** Give the memory of the maps back. */
void LevelGenerator::FreeMapArrays(void)
{
    Mem_Delete(FloorTab[0]);
    Mem_Delete(FloorTab);
    FloorTab = 0;
    Mem_Delete(OutModelMap[0]);
    Mem_Delete(OutModelMap);
    OutModelMap = 0;
    Mem_Delete(FloorModelMap[0]);
    Mem_Delete(FloorModelMap);
    FloorModelMap = 0;
}

/** Give the park another size and empty it. */
void LevelGenerator::SwitchMaps(Sint32 new_map)
{
    FreeMapArrays();
    GridSizeIndex = new_map;
    GridSizeX = GridSizeMap[new_map].X;
    GridSizeZ = GridSizeMap[new_map].Z;
    SetupMapArrays();
    Init(true);
}

/** Throw the level away, and load the files of another theme or size if there is one. */
void LevelGenerator::NewThemeOrMap(Sint32 new_theme, Sint32 new_map, bool clear_map)
{
    bool newTheme = new_theme != GenerateThemeNumber && new_theme != NoTheme;
    bool newSize = new_map != GridSizeIndex && new_map != NoParkSize;

    if (new_theme == NoTheme)
    {
        new_theme = GenerateThemeNumber;
    }
    if (new_map == NoParkSize)
    {
        new_map = GridSizeIndex;
    }

    UnloadOutPSX(true);
    if (newTheme || newSize)
    {
        char name[16];

        ClearOutModels();
        ClearFloorModels();
        EditorOutModel::Cleanup();
        FreeMapArrays();
        GridSizeIndex = new_map;
        GridSizeX = GridSizeMap[new_map].X;
        GridSizeZ = GridSizeMap[new_map].Z;
        printf("\nLoading up models, please wait...\n");
        GenerateThemeNumber = new_theme;
        sprintf(name, "SkEd%d", new_theme + 1);
        LoadModels(name);
        EditorOutModel::Init();
        SetupMapArrays();
        Init(clear_map);
        SetMapTheme(GenerateThemeNumber);
    }
    Init(clear_map);
}

/**
 * Find out which squares and slots have floor: those up to the height of the
 * square that no piece takes away.  Then join equal squares to larger pieces.
 */
void LevelGenerator::ProcessGrid(void)
{
    // Every slot below the used count of its square starts with a floor tile.
    for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
    {
        for (Sint32 j = 0; j < GridSizeZ; j++)
        {
            for (Sint32 i = 0; i < GridSizeX; i++)
            {
                FloorTab[j][i].modelIndex[slot] = NoGridModel;
                FloorTab[j][i].rot[slot] = 0;
                if (slot < GridTab[j][i].numUsedSlots)
                {
                    FloorTab[j][i].modelIndex[slot] = Floor1X1Piece[slot];
                }
            }
        }
    }

    // The pieces take the floor away on the squares that they cover: in all
    // their slots above the ground, in their lowest slot, or, when the level is
    // built for play, in their lowest slot if it is above the ground.
    for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
    {
        for (Sint32 j = 0; j < GridSizeZ; j++)
        {
            for (Sint32 i = 0; i < GridSizeX; i++)
            {
                if (slot >= GridTab[j][i].numUsedSlots)
                {
                    continue;
                }

                Sint32 piece_num = GridTab[j][i].modelIndex[slot];
                if (piece_num == NoGridModel)
                {
                    continue;
                }

                Sint32 w;
                Sint32 l;
                Sint32 h;

                switch (GridTab[j][i].rot[slot])
                {
                case 0:
                case 2:
                    w = SourceModelTab[piece_num].w;
                    l = SourceModelTab[piece_num].l;
                    break;
                case 1:
                case 3:
                    w = SourceModelTab[piece_num].l;
                    l = SourceModelTab[piece_num].w;
                    break;
                }

                h = SourceModelTab[piece_num].h;
                if ((SourceModelTab[piece_num].flags & PIECEFLAG_RISERPIECE) != 0)
                {
                    Sint32 start_level = slot > 0 ? 0 : 1;
                    for (Sint32 z = j; z < j + l; z++)
                    {
                        for (Sint32 x = i; x < i + w; x++)
                        {
                            for (Sint32 s = start_level; s < h; s++)
                            {
                                FloorTab[z][x].modelIndex[slot + s] = NoGridModel;
                            }
                        }
                    }
                }
                if ((SourceModelTab[piece_num].flags & PIECEFLAG_NOFLOOR) != 0)
                {
                    for (Sint32 z = j; z < j + l; z++)
                    {
                        for (Sint32 x = i; x < i + w; x++)
                        {
                            FloorTab[z][x].modelIndex[slot] = NoGridModel;
                        }
                    }
                }
                if (GameBuild && (SourceModelTab[piece_num].flags & PIECEFLAG_NOHIGHFLOOR) != 0 && slot > 0)
                {
                    for (Sint32 z = j; z < j + l; z++)
                    {
                        for (Sint32 x = i; x < i + w; x++)
                        {
                            FloorTab[z][x].modelIndex[slot] = NoGridModel;
                        }
                    }
                }
            }
        }
    }

    // Join four equal tiles to one piece of two by two.  In the editor only the
    // floor on the ground is joined.
    Sint32 replacement_top = NUM_CELL_SLOTS;
    if (!GameBuild)
    {
        replacement_top = 1;
    }
    for (Sint32 slot = 0; slot < replacement_top; slot++)
    {
        for (Sint32 j = 0; j < GridSizeZ; j += 2)
        {
            for (Sint32 i = 0; i < GridSizeX; i += 2)
            {
                if (FloorTab[j][i].modelIndex[slot] == Floor1X1Piece[slot] && FloorTab[j][i + 1].modelIndex[slot] == FloorTab[j][i].modelIndex[slot] &&
                    FloorTab[j + 1][i].modelIndex[slot] == FloorTab[j][i + 1].modelIndex[slot] && FloorTab[j + 1][i + 1].modelIndex[slot] == FloorTab[j + 1][i].modelIndex[slot])
                {
                    FloorTab[j][i].modelIndex[slot] = Floor2X2Piece[slot];
                    FloorTab[j][i + 1].modelIndex[slot] = NoGridModel;
                    FloorTab[j + 1][i].modelIndex[slot] = NoGridModel;
                    FloorTab[j + 1][i + 1].modelIndex[slot] = NoGridModel;
                }
            }
        }
    }

    // Join the tiles that are left in pairs, side by side if possible, otherwise
    // one behind the other with the piece turned.
    for (Sint32 slot = 0; slot < replacement_top; slot++)
    {
        for (Sint32 j = 0; j < GridSizeZ; j++)
        {
            for (Sint32 i = 0; i < GridSizeX; i++)
            {
                if (i < GridSizeX - 1 && FloorTab[j][i].modelIndex[slot] == Floor1X1Piece[slot] && FloorTab[j][i + 1].modelIndex[slot] == FloorTab[j][i].modelIndex[slot])
                {
                    FloorTab[j][i].modelIndex[slot] = Floor1X2Piece[slot];
                    FloorTab[j][i + 1].modelIndex[slot] = NoGridModel;
                    FloorTab[j][i].rot[slot] = 0;
                }
                else if (j < GridSizeZ - 1 && FloorTab[j][i].modelIndex[slot] == Floor1X1Piece[slot] && FloorTab[j + 1][i].modelIndex[slot] == FloorTab[j][i].modelIndex[slot])
                {
                    FloorTab[j][i].modelIndex[slot] = Floor1X2Piece[slot];
                    FloorTab[j + 1][i].modelIndex[slot] = NoGridModel;
                    FloorTab[j][i].rot[slot] = 3;
                }
            }
        }
    }
}

/** Delete the models of the pieces, and forget the restarts among them. */
void LevelGenerator::ClearOutModels(void)
{
    EditorOutModel *model = OutModelList;
    while (model != 0)
    {
        EditorOutModel *next_model = model->Next;
        delete model;
        model = next_model;
    }
    OutModelList = 0;

    if (OutModelMap)
    {
        for (Sint32 j = 0; j < GridSizeZ; j++)
        {
            for (Sint32 i = 0; i < GridSizeX; i++)
            {
                for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
                {
                    OutModelMap[j][i].modelInSlot[slot] = 0;
                }
            }
        }
    }

    for (Sint32 i = 0; i < MAX_PLAYER_RESTARTS; i++)
    {
        MainRestart[i].active = false;
    }
}

/** Make a model for every piece in the park, and note the restarts among them. */
void LevelGenerator::GenerateOutModels(void)
{
    ClearOutModels();
    EditorOutModel *last_model = 0;

    Sint32 z = (GridSizeZ * GridCellWidth) >> 1;
    for (Sint32 j = 0; j < GridSizeZ; j++)
    {
        Sint32 x = -(GridSizeX * GridCellWidth) >> 1;
        for (Sint32 i = 0; i < GridSizeX; i++)
        {
            Sint32 y = 0;
            for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
            {
                if (GridTab[j][i].modelIndex[slot] == NoGridModel || slot >= GridTab[j][i].numUsedSlots)
                {
                    y -= GridCellHeight;
                    continue;
                }

                EditorInModel *in_model = &SourceModelTab[GridTab[j][i].modelIndex[slot]];
                EditorOutModel *out_model = new EditorOutModel(in_model, j * SquareNumbersPerRow + i);
                Sint32 xoff;
                Sint32 zoff;

                switch (GridTab[j][i].rot[slot])
                {
                case 0:
                    xoff = in_model->xleft;
                    zoff = in_model->ztop;
                    out_model->WCell = in_model->w;
                    out_model->LCell = in_model->l;
                    break;
                case 1:
                    xoff = in_model->ztop;
                    zoff = in_model->xright;
                    out_model->WCell = in_model->l;
                    out_model->LCell = in_model->w;
                    break;
                case 2:
                    xoff = in_model->xright;
                    zoff = in_model->zbottom;
                    out_model->WCell = in_model->w;
                    out_model->LCell = in_model->l;
                    break;
                case 3:
                    xoff = in_model->zbottom;
                    zoff = in_model->xleft;
                    out_model->WCell = in_model->l;
                    out_model->LCell = in_model->w;
                    break;
                }

                out_model->HCell = in_model->h;
                out_model->X = x + xoff;
                out_model->Y = y;
                out_model->Z = z - zoff;
                out_model->XCell = i;
                out_model->YCell = slot;
                out_model->ZCell = j;
                out_model->Rot = GridTab[j][i].rot[slot];

                for (Sint32 n = j; n < j + out_model->LCell; n++)
                {
                    for (Sint32 m = i; m < i + out_model->WCell; m++)
                    {
                        for (Sint32 s = 0; s < out_model->HCell; s++)
                        {
                            OutModelMap[n][m].modelInSlot[slot + s] = out_model;
                        }
                    }
                }

                for (Sint32 r = 0; r < MAX_PLAYER_RESTARTS; r++)
                {
                    if (in_model->mIndex == RestartPiece[r])
                    {
                        MainRestart[r].active = true;
                        MainRestart[r].x = i;
                        MainRestart[r].z = j;
                        MainRestart[r].y = slot;
                        MainRestart[r].rot = (out_model->Rot - 1) & RotationMask;
                    }
                }
                if (last_model == 0)
                {
                    OutModelList = out_model;
                }
                else
                {
                    last_model->Next = out_model;
                }
                last_model = out_model;
                y -= GridCellHeight;
            }
            x += GridCellWidth;
        }
        z -= GridCellWidth;
    }
}

/** Delete the models that were taken away, and show all faces of those that asked for it. */
void LevelGenerator::RemoveDeletedModels(void)
{
    EditorOutModel *model = OutModelList;
    EditorOutModel *prev = 0;

    while (model)
    {
        EditorOutModel *next = model->Next;

        if (model->DeleteModelRequest)
        {
            delete model;
            if (prev)
            {
                prev->Next = next;
            }
            else
            {
                OutModelList = next;
            }
        }
        else
        {
            if (model->RestoreFacesRequest)
            {
                model->RestoreFaces();
            }
            model->RestoreFacesRequest = false;
            prev = model;
        }
        model = next;
    }
}

/**
 * List for each model the ones that touch it on two of its sides and are not
 * below it.
 */
void LevelGenerator::FigureOutNeighbors(void)
{
    EditorOutModel *model = OutModelList;
    while (model != 0)
    {
        model->NumNeighbors = 0;
        model->mFirstEasternNeighbor = 0;

        Sint32 z = model->ZCell + model->LCell;
        Sint32 x = model->XCell;

        if (z < GridSizeZ)
        {
            for (; x < model->XCell + model->WCell && x < GridSizeX; x++)
            {
                for (Sint32 neighbor_slot = 0; neighbor_slot < NUM_CELL_SLOTS; neighbor_slot++)
                {
                    EditorOutModel *possible_add = OutModelMap[z][x].modelInSlot[neighbor_slot];
                    if (possible_add == 0)
                    {
                        continue;
                    }

                    Sint32 i;
                    for (i = 0; i < model->NumNeighbors; i++)
                    {
                        if (model->Neighbors[i] == possible_add)
                        {
                            break;
                        }
                    }

                    if (i == model->NumNeighbors)
                    {
                        model->Neighbors[model->NumNeighbors++] = possible_add;
                        model->mFirstEasternNeighbor = model->NumNeighbors;
                    }
                }
            }
        }

        z = model->ZCell;
        x = model->XCell + model->WCell;
        if (x < GridSizeX)
        {
            for (; z < model->ZCell + model->LCell && z < GridSizeZ; z++)
            {
                for (Sint32 neighbor_slot = 0; neighbor_slot < NUM_CELL_SLOTS; neighbor_slot++)
                {
                    EditorOutModel *possible_add = OutModelMap[z][x].modelInSlot[neighbor_slot];
                    if (possible_add == 0)
                    {
                        continue;
                    }

                    Sint32 i;
                    for (i = 0; i < model->NumNeighbors; i++)
                    {
                        if (model->Neighbors[i] == possible_add)
                        {
                            break;
                        }
                    }

                    if (i == model->NumNeighbors)
                    {
                        model->Neighbors[model->NumNeighbors++] = possible_add;
                    }
                }
            }
        }

        model = model->Next;
    }
}

/** Delete the models of the floor. */
void LevelGenerator::ClearFloorModels(void)
{
    EditorOutModel *model = FloorModelList;
    while (model != 0)
    {
        EditorOutModel *next_model = model->Next;
        delete model;
        model = next_model;
    }
    FloorModelList = 0;
}

/**
 * Make a model for every floor piece of the park, placed and turned as FloorTab
 * says.  The models are linked in FloorModelList, and FloorModelMap gets each
 * one in its slot for every square that it covers.
 */
void LevelGenerator::GenerateFloorModels(void)
{
    ClearFloorModels();
    EditorOutModel *last_model = 0;

    for (Sint32 j = 0; j < GridSizeZ; j++)
    {
        for (Sint32 i = 0; i < GridSizeX; i++)
        {
            for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
            {
                FloorModelMap[j][i].modelInSlot[slot] = 0;
            }
        }
    }

    Sint32 z = (GridSizeZ * GridCellWidth) >> 1;
    for (Sint32 j = 0; j < GridSizeZ; j++)
    {
        Sint32 x = -(GridSizeX * GridCellWidth) >> 1;
        for (Sint32 i = 0; i < GridSizeX; i++)
        {
            Sint32 y = 0;
            for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
            {
                if (FloorTab[j][i].modelIndex[slot] == NoGridModel)
                {
                    y -= GridCellHeight;
                    continue;
                }

                EditorInModel *in_model = &SourceModelTab[FloorTab[j][i].modelIndex[slot]];
                EditorOutModel *out_model = new EditorOutModel(in_model, j * SquareNumbersPerRow + i);
                Sint32 xoff;
                Sint32 zoff;

                switch (FloorTab[j][i].rot[slot])
                {
                case 0:
                    xoff = in_model->xleft;
                    zoff = in_model->ztop;
                    out_model->WCell = in_model->w;
                    out_model->LCell = in_model->l;
                    break;
                case 1:
                    xoff = in_model->ztop;
                    zoff = in_model->xright;
                    out_model->WCell = in_model->l;
                    out_model->LCell = in_model->w;
                    break;
                case 2:
                    xoff = in_model->xright;
                    zoff = in_model->zbottom;
                    out_model->WCell = in_model->w;
                    out_model->LCell = in_model->l;
                    break;
                case 3:
                    xoff = in_model->zbottom;
                    zoff = in_model->xleft;
                    out_model->WCell = in_model->l;
                    out_model->LCell = in_model->w;
                    break;
                }

                out_model->HCell = in_model->h;
                out_model->X = x + xoff;
                out_model->Y = y;
                out_model->Z = z - zoff;
                out_model->XCell = i;
                out_model->YCell = slot;
                out_model->ZCell = j;
                out_model->Rot = FloorTab[j][i].rot[slot];

                for (Sint32 n = j; n < j + out_model->LCell; n++)
                {
                    for (Sint32 m = i; m < i + out_model->WCell; m++)
                    {
                        FloorModelMap[n][m].modelInSlot[slot] = out_model;
                    }
                }

                if (last_model == 0)
                {
                    FloorModelList = out_model;
                }
                else
                {
                    last_model->Next = out_model;
                }
                last_model = out_model;
                y -= GridCellHeight;
            }
            x += GridCellWidth;
        }
        z -= GridCellWidth;
    }
}

/** In the editor, hide the floor under the pieces that ask for it. */
void LevelGenerator::HideFloorPieces(void)
{
    if (GameBuild) return;

    EditorOutModel *model = OutModelList;
    while (model != 0)
    {
        UnhideFloor(model, false);
        model = model->Next;
    }
}

/** Node that stands for no trick object. */
enum { NoTrickObject = -1 };

/**
 * Load the trigger file of a theme and give each of its rails that belongs to
 * a trick object to the piece with that checksum, with its points relative to
 * the piece.  Nothing catches a checksum that no piece has.
 *
 * @param file  Name of the trigger file.
 */
void LevelGenerator::LoadRails(char *file)
{
    Uint32 *pModelChecksums = Spool_SkipPackets(PSXRegion[SourceRegion].pPSX);
    Trig_LoadTRG(file);

    Uint16 node = 0;
    while (node < NumNodes)
    {
        if (!Rail_IsRailNode(node))
        {
            node++;
            continue;
        }

        Sint16 num_links = Rail_NumLinks(node);
        Sint32 trickob = NoTrickObject;
        for (Sint16 i = 0; i < num_links; i++)
        {
            Uint16 link = Rail_GetLink(node, i);
            if (*OffsetList[link] == TRICKOB)
            {
                trickob = link;
            }
        }

        if (trickob == NoTrickObject)
        {
            node++;
            continue;
        }

        // The checksum of the model follows the links, at a multiple of four bytes.
        Uint16 *pTrick = (Uint16 *)OffsetList[trickob];
        pTrick += pTrick[1] + NodeHeaderWords;
        if ((Uint32)pTrick & 3) pTrick++;
        Uint32 checksum = *(Uint32 *)pTrick;

        Sint32 model;
        for (model = 0; model < NumSourceModels; model++)
        {
            if (pModelChecksums[model] == checksum)
            {
                break;
            }
        }

        RailString *string = SourceModelTab[model].railInfo->NewString();
        Uint16 linked_node = node;

        while (true)
        {
            CVector loc;
            Uint16 *pMaterial = Trig_GetPosition(loc, linked_node);
            RailPoint *point = new RailPoint;

            point->Pos.vx = (loc.vx >> FRACBITS) - SourceModelTab[model].railXOff;
            point->Pos.vy = (loc.vy >> FRACBITS) - SourceModelTab[model].railYOff;
            point->Pos.vz = (loc.vz >> FRACBITS) - SourceModelTab[model].railZOff;
            // Three rotation angles precede the surface material.
            pMaterial += AngleWords;
            point->Material = *pMaterial;

            linked_node = Rail_NextNode(linked_node);
            bool is_loop = linked_node == node;
            string->AddPoint(point, is_loop);
            if (linked_node == 0 || is_loop)
            {
                break;
            }
        }

        string->MakeCCW();

        node++;
    }

    Trig_DeleteTrigFile();
}

/**
 * Throw the built level away.
 *
 * @param killBuffers  Free its color table too.
 */
void LevelGenerator::UnloadOutPSX(bool killBuffers)
{
    if (OutRegion != NoRegion)
    {
        if (killBuffers)
        {
            Mem_Delete(PSXRegion[OutRegion].pColourTable);
            pColourTable = 0;
            PSXRegion[OutRegion].pColourTable = 0;
        }
        ClearRegion(OutRegion, 0, 0);
    }
    OutRegion = NoRegion;
}

/**
 * Read a park that was saved. The older files hold a park of 24 by 24 squares; other
 * files than these are refused, and only the present theme is returned for them.
 *
 * @param in_buf  The file.
 * @param pInfo  Gets the size and the theme of the park.
 */
void LevelGenerator::LoadMapFromBuffer(Uint32 *in_buf, MapInfo *pInfo)
{
    enum { OldNumCells = 24 * 24 };

    Uint32 *p = in_buf;
    Uint32 version = *p++;
    GridCell *pMap = GridTab[0];

    switch (version)
    {
    case ParkVersion:
    {
        pInfo->gridSizeIndex = *p++;
        pInfo->theme = *p++;

        Sint32 numCells = GridSizeMap[pInfo->gridSizeIndex].X * GridSizeMap[pInfo->gridSizeIndex].Z;
        SavedCell *pCell = (SavedCell *)p;
        GridCell *pGrid = pMap;
        for (Sint32 i = 0; i < numCells; i++)
        {
            Uint16 bits = pCell->rotInfo;
            pGrid->numUsedSlots = bits & SlotCountMask;
            bits >>= SlotCountBits;
            for (Sint32 s = 0; s < NUM_CELL_SLOTS; s++)
            {
                if (pCell->modelIndex[s] != DEAD_PIECE)
                {
                    pGrid->modelIndex[s] = EditorPieces_TranslatePieceIn(pCell->modelIndex[s]);
                }
                else
                {
                    pGrid->modelIndex[s] = NoGridModel;
                }
                pGrid->rot[s] = bits & RotationMask;
                bits >>= RotationBits;
            }
            pCell++;
            pGrid++;
        }
        break;
    }
    case OldParkVersion:
    {
        printf("\nOUTDATED SKATE PARK SAVE FILE VERSION!!!\n");
        printf("You must save the file to update it to the current version\n");
        printf("Current version is: %d\n", ParkVersion);
        printf("Version in file is: %d\n\n", version);

        pInfo->gridSizeIndex = PARK_24_BY_24;
        pInfo->theme = *p++;
        OldSavedCell *pCell = (OldSavedCell *)p;
        GridCell *pGrid = pMap;
        for (Sint32 i = 0; i < OldNumCells; i++)
        {
            Uint16 bits = pCell->rotInfo;
            pGrid->numUsedSlots = bits & SlotCountMask;
            bits >>= SlotCountBits;
            for (Sint32 s = 0; s < NUM_CELL_SLOTS; s++)
            {
                if (pCell->modelIndex[s] != NoGridModel)
                {
                    pGrid->modelIndex[s] = EditorPieces_TranslatePieceIn(pCell->modelIndex[s]);
                }
                else
                {
                    pGrid->modelIndex[s] = NoGridModel;
                }
                pGrid->rot[s] = bits & RotationMask;
                bits >>= RotationBits;
            }
            pCell++;
            pGrid++;
        }
        break;
    }
    default:
        printf("\nINCORRECT SKATE PARK SAVE FILE VERSION!!!\n");
        printf("Current version is: %d\n", ParkVersion);
        printf("Version in file is: %d\n\n", version);
        pInfo->theme = GenerateThemeNumber;
        break;
    }
}

/**
 * Write the park as it is saved: its size, its theme and the pieces.
 *
 * @param ppOutBuf  Gets the buffer.
 * @return Size of the buffer, a multiple of the blocks a memory card is written in.
 */
Sint32 LevelGenerator::SaveMapToBuffer(Uint32 **ppOutBuf)
{
    GridCell *pMap = GridTab[0];
    Sint32 numCells = GridSizeX * GridSizeZ;
    // A mistake of the original: three words come before the squares, not two. The rounding
    // makes up for it.
    Sint32 size = (numCells * sizeof(SavedCell) + 2 * sizeof(Uint32) + CARD_TRANSFER_SIZE - 1) & -CARD_TRANSFER_SIZE;

    Uint32 *pBuffer = (Uint32 *)Mem_New(size, BIGHEAP, 1);
    Uint32 *p = pBuffer;
    *ppOutBuf = pBuffer;
    *p++ = ParkVersion;
    *p++ = GridSizeIndex;
    *p++ = GenerateThemeNumber;

    SavedCell *pCell = (SavedCell *)p;
    GridCell *pGrid = pMap;
    for (Sint32 i = 0; i < numCells; i++)
    {
        Uint16 bits = 0;
        for (Sint32 s = 0; s < NUM_CELL_SLOTS; s++)
        {
            if (pGrid->modelIndex[s] != NoGridModel)
            {
                pCell->modelIndex[s] = EditorPieces_TranslatePieceOut(pGrid->modelIndex[s]);
            }
            else
            {
                pCell->modelIndex[s] = DEAD_PIECE;
            }
            bits |= pGrid->rot[s] << (s * RotationBits);
        }
        bits <<= SlotCountBits;
        bits |= pGrid->numUsedSlots;
        pCell->rotInfo = bits;
        pGrid++;
        pCell++;
    }
    return size;
}

/**
 * Give the park another theme.  Its pieces become the ones of that theme.
 *
 * @param theme  Number of the theme.
 */
void LevelGenerator::SetMapTheme(Sint32 theme)
{
    Sint32 numCells = GridSizeX * GridSizeZ;
    GridCell *grid = GridTab[0];
    for (Sint32 i = 0; i < numCells; i++)
    {
        for (Sint32 slot = 0; slot < grid[i].numUsedSlots; slot++)
        {
            if (grid[i].modelIndex[slot] != NoGridModel)
            {
                grid[i].modelIndex[slot] = EditorPieces_TranslatePieceOut(grid[i].modelIndex[slot]);
            }
        }
    }

    EditorPieces_SetTheme(theme);

    grid = GridTab[0];
    for (Sint32 i = 0; i < numCells; i++)
    {
        for (Sint32 slot = 0; slot < grid[i].numUsedSlots; slot++)
        {
            if (grid[i].modelIndex[slot] != NoGridModel)
            {
                grid[i].modelIndex[slot] = EditorPieces_TranslatePieceIn(grid[i].modelIndex[slot]);
            }
        }
    }
}

/**
 * Take away the highest model on a square, with its restart.  A
 * piece that raises the floor stays unless it is forced, and also while others
 * stand on it.  The models around it have to find their hidden faces again.
 *
 * @param xmap          Column of the square.
 * @param zmap          Row of the square.
 * @param no_lower_than Lowest slot to look at; gets the slot of the model.
 * @param removeRisers  Take away pieces that raise the floor too.
 * @return Whether a model was taken away.
 */
bool LevelGenerator::RemoveModelFromMap(Sint32 xmap, Sint32 zmap, Sint32 *no_lower_than, bool removeRisers)
{
    Sint32 lowest = 0;

    if (no_lower_than)
    {
        lowest = *no_lower_than;
    }

    EditorOutModel *model;
    Sint32 slot = NUM_CELL_SLOTS - 1;
    while (true)
    {
        model = OutModelMap[zmap][xmap].modelInSlot[slot];
        if (model != 0)
        {
            slot = model->YCell;
            break;
        }
        if (slot == 0)
        {
            break;
        }
        slot--;
    }

    if (model == 0)
    {
        return false;
    }
    if (slot < lowest)
    {
        return false;
    }
    if ((model->SourceModel->flags & PIECEFLAG_RISERPIECE) != 0 && !removeRisers)
    {
        return false;
    }
    if (no_lower_than)
    {
        *no_lower_than = slot;
    }

    Sint32 index = model->SourceModel->mIndex;
    Sint32 x0 = model->XCell;
    Sint32 z0 = model->ZCell;
    Sint32 x1 = x0 + model->WCell;
    Sint32 z1 = z0 + model->LCell;

    if ((model->SourceModel->flags & PIECEFLAG_RISERPIECE) != 0)
    {
        Sint32 upper_slot = slot + model->HCell;
        for (Sint32 z = z0; z < z1; z++)
        {
            for (Sint32 x = x0; x < x1; x++)
            {
                if (OutModelMap[z][x].modelInSlot[upper_slot] != 0)
                {
                    return false;
                }
            }
        }
    }

    for (Sint32 z = z0; z < z1; z++)
    {
        for (Sint32 x = x0; x < x1; x++)
        {
            for (Sint32 s = 0; s < model->HCell; s++)
            {
                if (OutModelMap[z][x].modelInSlot[slot + s] != 0)
                {
                    OutModelMap[z][x].modelInSlot[slot + s]->DeleteModelRequest = true;
                    OutModelMap[z][x].modelInSlot[slot + s] = 0;
                    GridTab[z][x].modelIndex[slot + s] = NoGridModel;
                    GridTab[z][x].numUsedSlots = slot + 1;
                }
            }
        }
    }

    for (Sint32 z = z0 - 1; z < z1 + 1; z++)
    {
        for (Sint32 x = x0 - 1; x < x1 + 1; x++)
        {
            for (Sint32 s = 0; s < NUM_CELL_SLOTS; s++)
            {
                if (x >= 0 && x < GridSizeX && z >= 0 && z < GridSizeZ)
                {
                    EditorOutModel *mod = OutModelMap[z][x].modelInSlot[s];
                    if (mod != 0)
                    {
                        mod->FaceRemovalRequest = EditorOutModel::CompareAllFaces;
                        mod->RestoreFacesRequest = true;
                    }
                }
            }
        }
    }

    for (Sint32 i = 0; i < MAX_PLAYER_RESTARTS; i++)
    {
        if (index == RestartPiece[i])
        {
            MainRestart[i].active = false;
        }
    }

    return true;
}

/**
 * Build a PSX file from the pieces, the floor and the walls, and make it the
 * level.  The header gives the version, the byte offset of the packets and the
 * number of items.  The items come before the number of models, the addresses of
 * the models and the models.  After the zones and an end mark there is room for
 * one checksum for each model, and then the textures of the pieces and the walls.
 *
 * @param ret_region  Gets the region of the level.
 * @param refresh_models  Make the models of the pieces again.
 * @return The file in memory.
 */
Uint32 *LevelGenerator::CreatePSX(Sint32 *ret_region, bool refresh_models)
{
    enum { FileVersion = 0x20004, ColorCount = 256, GrayStep = 0x010101 };

    ProcessGrid();
    ResortGrid = true;
    ResetPool();

    if (OutRegion == NoRegion)
    {
        for (Sint32 i = 0; i < PSXRegionCapacity; i++)
        {
            if (PSXRegion[i].Filename[0] == '\0')
            {
                OutRegion = i;
                PSXRegion[i].pColourTable = 0;
                break;
            }
        }
    }

    ClearRegion(OutRegion, 0, 0);

    // Every brightness has the same red, green and blue.
    if (PSXRegion[OutRegion].pColourTable != 0)
    {
        Mem_Delete(PSXRegion[OutRegion].pColourTable);
    }
    PSXRegion[OutRegion].pColourTable = (Uint32 *)EditorGlobal_NewBuffer(ColorCount * sizeof(Uint32), 0);
    for (Sint32 i = 0; i < ColorCount; i++)
    {
        PSXRegion[OutRegion].pColourTable[i] = i * GrayStep;
    }
    pColourTable = PSXRegion[OutRegion].pColourTable;

    strcpy(PSXRegion[OutRegion].Filename, "edit");
    *ret_region = OutRegion;

    Uint32 *pSourcePSX = PSXRegion[SourceRegion].pPSX;
    EditorOutModel *out_model;

    if (refresh_models)
    {
        GenerateOutModels();
    }

    RemoveDeletedModels();
    FigureOutNeighbors();
    GenerateFloorModels();

    FaceRemoval_Setup();
    for (out_model = OutModelList; out_model != 0; out_model = out_model->Next)
    {
        out_model->RemoveAllHiddenFaces();
    }
    FaceRemoval_Cleanup();

    for (out_model = OutModelList; out_model != 0; out_model = out_model->Next)
    {
        out_model->FaceRemovalRequest = EditorOutModel::CompareNoFaces;
    }

    Sint32 num_ed_models = 0;
    Sint32 model_data_size = 0;
    for (Sint32 which_list = PlacedModels; which_list < NumModelLists; which_list++)
    {
        out_model = which_list == PlacedModels ? OutModelList : FloorModelList;
        while (out_model != 0)
        {
            num_ed_models++;
            model_data_size += out_model->SetModelDataSize(GameBuild);
            out_model = out_model->Next;
        }
    }

    FirstShellModel = num_ed_models;
    Uint32 *pShellPSX = PSXRegion[ShellRegion].pPSX;
    // The walls have one model for each item.
    NumShellModels = PSXFile_ItemCount(pShellPSX);
    SModel **ppShellModels = PSXFile_Models(pShellPSX, NumShellModels);
    Uint32 *pShellPacket = PSXFile_Packets(pShellPSX);
    Sint32 shell_model_data_size = (char *)pShellPacket - (char *)ppShellModels[0];
    Sint32 num_models = num_ed_models + NumShellModels;
    GNumOutModels = num_models;
    GNumEdModels = num_ed_models;
    model_data_size += shell_model_data_size;
    Sint32 header_size = CFILE_ITEMS * sizeof(Uint32);
    Sint32 item_table_size = num_models * sizeof(SItem);
    Sint32 model_table_size = num_models * sizeof(SModel *) + sizeof(Uint32);

    Sint32 packet_data_size = CreateZonePacket(0) + sizeof(Uint32);

    Uint32 *pSourceTextures = Spool_SkipPackets(pSourcePSX) + NumSourceModels + 1;
    Uint32 num_ed_textures = pSourceTextures[-1];
    Uint32 *pShellTextures = Spool_SkipPackets(pShellPSX) + NumShellModels + 1;
    Uint32 num_shell_textures = pShellTextures[-1];
    Uint32 num_textures = num_ed_textures + num_shell_textures;
    Sint32 texture_checksum_size = num_textures * sizeof(Uint32) + sizeof(Uint32);

    Uint32 *pHeader = (Uint32 *)EditorGlobal_NewBuffer(
        header_size + item_table_size + model_table_size + model_data_size + packet_data_size + num_models * sizeof(Uint32) + texture_checksum_size, 1);

    pHeader[CFILE_VERSION] = FileVersion;
    pHeader[CFILE_PACKETSOFFSET] = header_size + item_table_size + model_table_size + model_data_size;
    pHeader[CFILE_NUMITEMS] = num_models;

    SItem *pSourceItem = PSXFile_Items(pSourcePSX);
    SItem *pItem = PSXFile_Items(pHeader);

    Sint32 i = 0;
    for (Sint32 which_list = PlacedModels; which_list < NumModelLists; which_list++)
    {
        out_model = which_list == PlacedModels ? OutModelList : FloorModelList;
        while (out_model != 0)
        {
            pItem[i].Flags = 0;
            pItem[i].Inquiry = 0;
            pItem[i].TintIndex = 0;
            pItem[i].RGB = 0;
            pItem[i].Angles.vx = 0;
            pItem[i].Angles.vy = 0;
            pItem[i].Angles.vz = 0;
            pItem[i].Model = i;
            pItem[i].Region = OutRegion;
            pItem[i].NextItem = &pItem[i + 1];
            pItem[i].Position.vx = out_model->X * ONE;
            pItem[i].Position.vz = out_model->Z * ONE;
            pItem[i].Position.vy = out_model->Y * ONE;

            Sint32 source_index = out_model->SourceModel->mIndex;
            pItem[i].Frame = pSourceItem[source_index].Frame;
            pItem[i].Anim = pSourceItem[source_index].Anim;
            out_model->TargetItem = &pItem[i];

            out_model = out_model->Next;
            i++;
        }
    }

    SItem *pShellItems = PSXFile_Items(pShellPSX);
    for (Sint32 i = 0; i < NumShellModels; i++)
    {
        Sint32 item_num = num_ed_models + i;
        pItem[item_num] = pShellItems[i];
        pItem[item_num].Model = item_num;
        pItem[item_num].Region = OutRegion;
        pItem[item_num].NextItem = &pItem[item_num + 1];
    }
    pItem[num_ed_models + NumShellModels - 1].NextItem = 0;

    Uint32 *pModelTable = (Uint32 *)PSXFile_ItemModels(pItem, num_models);
    pModelTable[-1] = num_models;
    char *pModelData = (char *)(pModelTable + num_models);

    i = 0;
    for (Sint32 which_list = PlacedModels; which_list < NumModelLists; which_list++)
    {
        out_model = which_list == PlacedModels ? OutModelList : FloorModelList;
        while (out_model != 0)
        {
            pModelTable[i] = (Uint32)pModelData;
            out_model->CreateModelData(pModelData, GameBuild);
            pModelData += out_model->Size;
            out_model = out_model->Next;
            i++;
        }
    }

    for (Sint32 i = 0; i < NumShellModels; i++)
    {
        Sint32 model_num = num_ed_models + i;
        Sint32 model_size;

        pModelTable[model_num] = (Uint32)pModelData;
        if (i == NumShellModels - 1)
        {
            model_size = (char *)pShellPacket - (char *)ppShellModels[i];
        }
        else
        {
            model_size = (char *)ppShellModels[i + 1] - (char *)ppShellModels[i];
        }
        Mem_Copy(pModelData, ppShellModels[i], model_size);
        pModelData += model_size;
    }

    Uint32 *packet = (Uint32 *)pModelData;
    CreateZonePacket((Sint32 *)packet);
    packet[(packet_data_size >> 2) - 1] = PK_END;

    Uint32 *pModelChecksums = packet + (packet_data_size >> 2);
    for (Sint32 i = 0; i < num_models; i++)
    {
        pModelChecksums[i] = i + 1;
    }
    Uint32 *pTexture = pModelChecksums + num_models + 1;
    pTexture[-1] = num_textures;
    for (Sint32 i = 0; i < num_ed_textures; i++)
    {
        pTexture[i] = pSourceTextures[i];
        ((Texture *)pTexture[i])->Usage++;
    }
    for (Sint32 i = 0; i < num_shell_textures; i++)
    {
        Sint32 num = num_ed_textures + i;
        pTexture[num] = pShellTextures[i];
        ((Texture *)pTexture[num])->Usage++;
    }

    PSXRegion[OutRegion].pPSX = pHeader;
    PSXRegion[OutRegion].ppModels = (SModel **)pModelTable;
    PSXRegion[OutRegion].pModelChecksums = pModelChecksums;
    PSXRegion[OutRegion].TexturesInRAM = 1;
    PSXRegion[OutRegion].IsSuper = 0;
    PSXRegion[OutRegion].pTexWibData = 0;
    PSXRegion[OutRegion].pColourPulseData = 0;
    PSXRegion[OutRegion].Usable = RegionUsable;
    PSXRegion[OutRegion].WhichHeap = BIGHEAP;

    EnvRegions[0] = OutRegion;
    EnvRegions[1] = NoRegion;
    EnviroList = PSXFile_Items(PSXRegion[OutRegion].pPSX);
    EnvModelChecksums[0] = pModelChecksums;
    M3dZone_SetZone(0, packet + PSXPacket_HeaderWords);

    if (GameBuild)
    {
        CreateRails();
    }
    HideFloorPieces();

    return pHeader;
}

/**
 * Build the zones of the level, which list the items that can be in each part
 * of the park.  Pieces and floor go by the squares that they cover, walls by
 * their bounding boxes.
 *
 * @param at  Where to write the zones, or null to find out their size only.
 * @return Size of the zones in bytes.
 */
Sint32 LevelGenerator::CreateZonePacket(Sint32 *at)
{
    enum {
        HeaderWords = 7,
        // Each list has a count and an end besides its items.
        FixedCellWords = ZONE_RESERVED_WORDS + 2,
        FixedPacketWords = HeaderWords + ZONE_MAXZONESIZE * ZONE_MAXZONESIZE * FixedCellWords
    };
    bool actual_create = false;
    if (at) actual_create = true;

    if (actual_create)
    {
        ZoneTab = (ZoneCell **)Mem_New(ZONE_MAXZONESIZE * sizeof(ZoneCell *), SMALLHEAP, 1);
        ZoneCell *pZones = (ZoneCell *)Mem_New(ZONE_MAXZONESIZE * ZONE_MAXZONESIZE * sizeof(ZoneCell), SMALLHEAP, 1);
        for (Sint32 i = 0; i < ZONE_MAXZONESIZE; i++)
        {
            ZoneTab[i] = pZones;
            pZones += ZONE_MAXZONESIZE;
        }
    }

    // The zones cover a square as wide as the longer side of the park.
    Sint32 side = (GridSizeZ < GridSizeX ? GridSizeX : GridSizeZ) * GridCellWidth;
    Sint32 start_x = -(GridSizeX >> 1) * GridCellWidth;
    Sint32 end_x = start_x + side;
    Sint32 end_z = (GridSizeZ >> 1) * GridCellWidth;
    Sint32 start_z = end_z - side;

    if (actual_create)
    {
        for (Sint32 j = 0; j < ZONE_MAXZONESIZE; j++)
        {
            for (Sint32 i = 0; i < ZONE_MAXZONESIZE; i++)
            {
                ZoneTab[j][i].num = 0;
            }
        }
    }

    Sint32 zone_item_count = 0;
    Sint32 ed_item_index = 0;

    for (Sint32 which_list = PlacedModels; which_list < NumModelLists; which_list++)
    {
        EditorOutModel *model = which_list == PlacedModels ? OutModelList : FloorModelList;
        while (model)
        {
            Sint32 left = model->XCell * GridCellWidth * ZONE_MAXZONESIZE / side;
            Sint32 start = model->ZCell * GridCellWidth * ZONE_MAXZONESIZE / side;
            Sint32 end = (model->ZCell + model->LCell) * GridCellWidth * ZONE_MAXZONESIZE / side;
            Sint32 right = (model->XCell + model->WCell) * GridCellWidth * ZONE_MAXZONESIZE / side;

            // The item goes into one more zone on each side.
            Sint32 ix0 = left - 1;
            Sint32 ix1 = right + 1;
            Sint32 zz0 = start - 1;
            Sint32 zz1 = end + 1;

            // Z becomes smaller from row to row, so the ends change places.
            Sint32 zzFirst = zz0;
            zz0 = ZONE_MAXZONESIZE - 1 - zz1;
            zz1 = ZONE_MAXZONESIZE - 1 - zzFirst;

            for (Sint32 zx = ix0; zx < ix1; zx++)
            {
                for (Sint32 zz = zz0; zz < zz1; zz++)
                {
                    if (zx >= 0 && zz >= 0 && zx < ZONE_MAXZONESIZE && zz < ZONE_MAXZONESIZE)
                    {
                        if (actual_create)
                        {
                            ZoneTab[zz][zx].item[ZoneTab[zz][zx].num++] = ed_item_index;
                        }
                        zone_item_count++;
                    }
                }
            }
            ed_item_index++;
            model = model->Next;
        }
    }

    Uint32 *pShellPSX = PSXRegion[ShellRegion].pPSX;
    SItem *pShellItems = PSXFile_Items(pShellPSX);
    SModel **ppShellModels = PSXFile_Models(pShellPSX, NumShellModels);
    for (Sint32 i = 0; i < NumShellModels; i++)
    {
        Sint32 x0 = (pShellItems[i].Position.vx >> FRACBITS) + Model_Bounds(ppShellModels[i])->xmin - start_x;
        Sint32 x1 = (pShellItems[i].Position.vx >> FRACBITS) + Model_Bounds(ppShellModels[i])->xmax - start_x;
        Sint32 z0 = (pShellItems[i].Position.vz >> FRACBITS) + Model_Bounds(ppShellModels[i])->zmin - start_z;
        Sint32 z1 = (pShellItems[i].Position.vz >> FRACBITS) + Model_Bounds(ppShellModels[i])->zmax - start_z;

        Sint32 zx0 = x0 * ZONE_MAXZONESIZE / side;
        if (zx0 < 0) zx0 = 0;
        if (zx0 >= ZONE_MAXZONESIZE) zx0 = ZONE_MAXZONESIZE - 1;

        Sint32 zx1 = x1 * ZONE_MAXZONESIZE / side;
        if (zx1 < 0) zx1 = 0;
        if (zx1 >= ZONE_MAXZONESIZE) zx1 = ZONE_MAXZONESIZE - 1;

        Sint32 zz0 = z0 * ZONE_MAXZONESIZE / side;
        if (zz0 < 0) zz0 = 0;
        if (zz0 >= ZONE_MAXZONESIZE) zz0 = ZONE_MAXZONESIZE - 1;

        Sint32 zz1 = z1 * ZONE_MAXZONESIZE / side;
        if (zz1 < 0) zz1 = 0;
        if (zz1 >= ZONE_MAXZONESIZE) zz1 = ZONE_MAXZONESIZE - 1;

        for (Sint32 zx = zx0; zx <= zx1; zx++)
        {
            for (Sint32 zz = zz0; zz <= zz1; zz++)
            {
                if (actual_create)
                {
                    ZoneTab[zz][zx].item[ZoneTab[zz][zx].num++] = i + ed_item_index;
                }
                zone_item_count++;
            }
        }
    }

    ZoneBytes = zone_item_count * sizeof(Sint32) + FixedPacketWords * sizeof(Sint32);

    if (!actual_create)
    {
        return ZoneBytes;
    }

    // The type and length of the packet, the corners of the park, and the number
    // of zones on each side in one word.
    at[0] = PK_ZONE;
    at[1] = ZoneBytes - PSXPacket_HeaderWords * sizeof(Sint32);
    at[2] = start_x * ONE;
    at[3] = start_z * ONE;
    at[4] = end_x * ONE;
    at[5] = end_z * ONE;
    ((Uint16 *)&at[6])[0] = ZONE_MAXZONESIZE;
    ((Uint16 *)&at[6])[1] = ZONE_MAXZONESIZE;

    Sint32 index = HeaderWords;
    for (Sint32 zz = 0; zz < ZONE_MAXZONESIZE; zz++)
    {
        for (Sint32 zx = 0; zx < ZONE_MAXZONESIZE; zx++)
        {
            index += ZONE_RESERVED_WORDS;
            at[index++] = ZoneTab[zz][zx].num;
            for (Sint32 i = 0; i < ZoneTab[zz][zx].num; i++)
            {
                at[index++] = ZoneTab[zz][zx].item[i];
            }
            at[index++] = 0;
        }
    }

    Mem_Delete(ZoneTab[0]);
    Mem_Delete(ZoneTab);

    return ZoneBytes;
}

/** Header of the zones in a PSX file, followed by the list of each zone. */
struct ZonePacketHeader
{
    Sint32 type;
    Sint32 numBytes;
    Sint32 xMin;
    Sint32 zMin;
    Sint32 xMax;
    Sint32 zMax;
    Uint16 width;
    Uint16 height;
};

/**
 * Collect the rails of all pieces and join those that meet: first the loops,
 * then the others.
 */
void LevelGenerator::CreateRails(void)
{
    RailSet *pRails = new RailSet;
    RailSet *pMerged = new RailSet;

    OutRails.Clear();
    Sint32 index = 0;
    EditorOutModel *model = OutModelList;
    while (model)
    {
        EditorInModel *in_model = model->SourceModel;
        RailString *in_string = in_model->railInfo->StringList;
        while (in_string)
        {
            RailString *out_string = new RailString;
            out_string->CopyString(in_string, model->X, model->Y, model->Z, model->Rot, index);
            pRails->AddString(out_string);
            in_string = in_string->Next;
        }
        index++;
        model = model->Next;
    }

    if (pRails->StringList)
    {
        pMerged->MergeAdd(pRails, COMBINE_TYPE_LOOP);
        pRails->StringList = pMerged->StringList;
        pMerged->StringList = 0;
        pMerged->MergeAdd(pRails, COMBINE_TYPE_NONLOOP);
    }

    OutRails.StringList = pMerged->StringList;
    pMerged->StringList = 0;
    delete pMerged;
    pRails->StringList = 0;
    delete pRails;
    printf("Leaving CreateRails\n");
}

/**
 * Build the trigger file of the level: the restarts, the rails with a trick object
 * for each model they touch, and a trick object for every model.  A player without
 * a restart starts on the square where the middle of a park of 24 by 24 is.  The
 * faces and the rails of the pieces are not needed any more and are thrown away first.
 */
void LevelGenerator::FakeTrig(void)
{
    EditorInModel::FreeFaceBlocks();
    for (Uint32 i = 0; i < NumSourceModels; i++)
    {
        SourceModelTab[i].KillModelInfo();
    }

    enum { StartSquare = 12, StartSlot = 5, StartRotation = 1 };
    FakeNode *pNode;
    FakeNode *pLast = 0;
    for (Sint32 player = 0; player < MAX_PLAYER_RESTARTS; player++)
    {
        if (MainRestart[player].active)
        {
            pNode = new FakeRestartNode(MainRestart[player].x, MainRestart[player].y, MainRestart[player].z, MainRestart[player].rot, player);
        }
        else
        {
            pNode = new FakeRestartNode(StartSquare, StartSlot, StartSquare, StartRotation, player);
        }
        if (pLast)
        {
            pLast->Next = pNode;
        }
        else
        {
            NodeList = pNode;
        }
        pLast = pNode;
    }

    FakeRailNode *pRail = 0;
    Sint32 node = MAX_PLAYER_RESTARTS;
    RailString *string;
    for (string = OutRails.StringList; string; string = string->Next)
    {
        RailPoint *point = string->PointList;
        for (Sint32 i = 0; i < string->NumPoints; i++)
        {
            pNode = new FakeRailNode(point);
            if (!pRail)
            {
                pRail = (FakeRailNode *)pNode;
            }
            pLast->Next = pNode;
            pLast = pNode;
            point = point->Next;
            node++;
        }
    }

    Sint32 trickObNode = node;
    node = MAX_PLAYER_RESTARTS;
    for (string = OutRails.StringList; string; string = string->Next)
    {
        RailPoint *point = string->PointList;
        Sint32 firstNode = node;
        Sint32 lastModel = RailPoint::NoModel;
        for (Sint32 i = 0; i < string->GetNumPoints(); i++)
        {
            Sint32 model = point->ModelIndex;
            Sint32 linkedTrickOb = FakeRailNode::NoLink;
            if (model != lastModel)
            {
                linkedTrickOb = trickObNode;
                trickObNode++;
                lastModel = model;
                pNode = new FakeTrickobNode(model + 1);
                pLast->Next = pNode;
                pLast = pNode;
            }
            if (i < string->NumPoints - 1 || !string->IsLoop)
            {
                if (point->Next)
                {
                    pRail->SetLinks(++node, linkedTrickOb);
                }
                else
                {
                    pRail->SetLinks(FakeRailNode::NoLink, linkedTrickOb);
                    node++;
                }
            }
            else
            {
                pRail->SetLinks(firstNode, linkedTrickOb);
                node++;
            }
            pRail = (FakeRailNode *)pRail->Next;
            point = point->Next;
        }
    }

    Sint32 modelIndex = 0;
    for (EditorOutModel *pModel = OutModelList; pModel; pModel = pModel->Next)
    {
        pNode = new FakeTrickobNode(modelIndex + 1);
        pLast->Next = pNode;
        pLast = pNode;
        modelIndex++;
    }

    pLast->Next = new FakeTerminatorNode;

    enum { NodeCountWord = 2, FileHeaderWords = NodeCountWord + 1, TRIGGERFILESIGNATURE = '_' | ('T' << 8) | ('R' << 16) | ('G' << 24), TRIGGERFILEVERSION = 2 };
    Sint32 size = 0;
    NumNodes = 0;
    for (pNode = NodeList; pNode; pNode = pNode->Next)
    {
        size += pNode->GetSize();
        NumNodes++;
    }

    Sint32 headerSize = size + FileHeaderWords * sizeof(Uint32);
    TrigFile = (Uint16 *)EditorGlobal_NewBuffer(headerSize + NumNodes * sizeof(Sint16 *), 2);
    Uint32 *pTRG = (Uint32 *)TrigFile;
    pTRG[0] = TRIGGERFILESIGNATURE;
    pTRG[1] = TRIGGERFILEVERSION;
    *(Uint16 *)&pTRG[NodeCountWord] = NumNodes;
    OffsetList = (Sint16 **)(pTRG + FileHeaderWords);

    Sint32 count = 0;
    char *pData = (char *)(OffsetList + NumNodes);
    for (pNode = NodeList; pNode; pNode = pNode->Next)
    {
        OffsetList[count++] = (Sint16 *)pData;
        pData += pNode->GenerateData(pData);
    }

    ::NumCheatRestarts = 0;
    ::NumHorseRestarts = 0;
    RestartNode = 0;

    pNode = NodeList;
    while (pNode)
    {
        FakeNode *pNext = pNode->Next;
        delete pNode;
        pNode = pNext;
    }
}

/**
 * Show or hide the faces that the models around a model share with it.
 *
 * @param das_model  The model in the middle.
 * @param on  Whether to show the faces.
 */
void LevelGenerator::UnhideFaces(EditorOutModel *das_model, bool on)
{
    if ((das_model->SourceModel->flags & PIECEFLAG_NOFACEREMOVAL) != 0)
    {
        return;
    }

    Sint32 m0 = das_model->XCell;
    Sint32 m1 = m0 + das_model->WCell;
    Sint32 n0 = das_model->ZCell;
    Sint32 n1 = n0 + das_model->LCell;

    for (Sint32 s = das_model->YCell; s < NUM_CELL_SLOTS; s++)
    {
        Sint32 n;

        Sint32 m = m0 - 1;
        if (m >= 0)
        {
            for (n = n0; n < n1; n++)
            {
                EditorOutModel *model = OutModelMap[n][m].modelInSlot[s];
                if (model != 0)
                {
                    model->UnhideSharedFaces(on, das_model, SideLowX);
                }
            }
        }

        m = m1;
        if (m < GridSizeX)
        {
            for (n = n0; n < n1; n++)
            {
                EditorOutModel *model = OutModelMap[n][m].modelInSlot[s];
                if (model != 0)
                {
                    model->UnhideSharedFaces(on, das_model, SideHighX);
                }
            }
        }

        n = n0 - 1;
        if (n >= 0)
        {
            for (m = m0; m < m1; m++)
            {
                EditorOutModel *model = OutModelMap[n][m].modelInSlot[s];
                if (model != 0)
                {
                    model->UnhideSharedFaces(on, das_model, SideLowZ);
                }
            }
        }

        n = n1;
        if (n < GridSizeZ)
        {
            for (m = m0; m < m1; m++)
            {
                EditorOutModel *model = OutModelMap[n][m].modelInSlot[s];
                if (model != 0)
                {
                    model->UnhideSharedFaces(on, das_model, SideHighZ);
                }
            }
        }
    }
}

/**
 * Show or hide the floor under a model above the ground, if the piece asks for
 * it.  Floor hidden this way stays hidden when the editor shows all models.
 *
 * @param das_model  Model of the piece.
 * @param unhide  Whether to show the floor.
 */
void LevelGenerator::UnhideFloor(EditorOutModel *das_model, bool unhide)
{
    Sint32 slot = das_model->YCell;
    Sint32 z0 = das_model->ZCell;
    Sint32 z1 = z0 + das_model->LCell;
    Sint32 x0 = das_model->XCell;
    Sint32 x1 = x0 + das_model->WCell;

    if ((das_model->SourceModel->flags & PIECEFLAG_NOHIGHFLOOR) == 0 || slot == 0)
    {
        return;
    }

    for (Sint32 z = z0; z < z1; z++)
    {
        for (Sint32 x = x0; x < x1; x++)
        {
            EditorOutModel *floor = FloorModelMap[z][x].modelInSlot[slot];
            if (floor != 0)
            {
                if (!unhide)
                {
                    floor->TargetModel->Flags |= MODELFLAGS_INVISIBLE;
                    floor->TargetModel->Flags |= MODELFLAGS_KEEPFLOORHIDDEN;
                }
                else
                {
                    floor->TargetModel->Flags &= ~MODELFLAGS_INVISIBLE;
                    floor->TargetModel->Flags &= ~MODELFLAGS_KEEPFLOORHIDDEN;
                }
            }
        }
    }
}

/** Show or hide the walls around the park. */
void LevelGenerator::HideWalls(bool hide)
{
    Sint32 num_models = FirstShellModel + NumShellModels;
    Uint32 *pHeader = PSXRegion[OutRegion].pPSX;
    SItem *pItem = PSXFile_Items(pHeader);
    SModel **pModelTable = PSXFile_ItemModels(pItem, num_models);

    for (Sint32 i = FirstShellModel; i < num_models; i++)
    {
        if (hide)
        {
            pModelTable[i]->Flags |= MODELFLAGS_INVISIBLE;
        }
        else
        {
            pModelTable[i]->Flags &= ~MODELFLAGS_INVISIBLE;
        }
    }
}

/** The polygon buffer counts as full when fewer bytes than this are left. */
enum { FullBufferMargin = 64 };

/**
 * Put a model into the drawing order, before the first one that has to come later:
 * a higher one on the same squares, or one in front of it as the camera sees it.
 */
void LevelGenerator::AddSortModel(EditorOutModel *pModel)
{
    Sint32 i;
    for (i = 0; i < SortListEnd; i++)
    {
        bool overlap = true;
        if (SortList[i]->XCell >= pModel->XCell + pModel->WCell)
        {
            overlap = false;
        }
        else if (pModel->XCell >= SortList[i]->XCell + SortList[i]->WCell)
        {
            overlap = false;
        }
        else if (SortList[i]->ZCell >= pModel->ZCell + pModel->LCell)
        {
            overlap = false;
        }
        else if (pModel->ZCell >= SortList[i]->ZCell + SortList[i]->LCell)
        {
            overlap = false;
        }
        if (overlap)
        {
            if (pModel->YCell + pModel->RealHCell < SortList[i]->YCell + SortList[i]->RealHCell) break;
        }
        else
        {
            bool behind = true;
            if (CameraDirX < 0 && pModel->XCell >= SortList[i]->XCell + SortList[i]->WCell)
            {
                behind = false;
            }
            else if (CameraDirX > 0 && pModel->XCell + pModel->WCell <= SortList[i]->XCell)
            {
                behind = false;
            }
            if (CameraDirZ < 0 && pModel->ZCell >= SortList[i]->ZCell + SortList[i]->LCell)
            {
                behind = false;
            }
            else if (CameraDirZ > 0 && pModel->ZCell + pModel->LCell <= SortList[i]->ZCell)
            {
                behind = false;
            }
            if (pModel->YCell >= SortList[i]->YCell + SortList[i]->RealHCell)
            {
                behind = false;
            }
            if (behind) break;
        }
    }
    for (; i < SortListEnd; i++)
    {
        EditorOutModel *pNext = SortList[i];
        SortList[i] = pModel;
        pModel = pNext;
    }
    SortList[SortListEnd] = pModel;
    SortListEnd++;
}

/**
 * Sort the models in the order a camera needs that looks in a direction, some
 * at each call.  A new sort starts with all models visible, except the floor
 * that stays hidden under pieces.
 */
void LevelGenerator::SortModels(Sint32 cameraDirX, Sint32 cameraDirZ)
{
    enum { ModelsPerCall = 16 };

    CameraDirX = cameraDirX;
    CameraDirZ = cameraDirZ;
    if (!ResortGrid)
    {
        if (!CurrentSortModel)
        {
            return;
        }
    }
    else
    {
        for (Sint32 list = PlacedModels; list < NumModelLists; list++)
        {
            EditorOutModel *pModel = list == PlacedModels ? OutModelList : FloorModelList;
            while (pModel)
            {
                if (!(pModel->TargetModel->Flags & MODELFLAGS_KEEPFLOORHIDDEN))
                {
                    pModel->TargetModel->Flags &= ~MODELFLAGS_INVISIBLE;
                }
                pModel = pModel->Next;
            }
        }
        HideWalls(false);
        if (OutModelList)
        {
            CurrentSortModel = OutModelList;
            CurrentSortList = PlacedModels;
        }
        else
        {
            CurrentSortList = FloorModels;
            CurrentSortModel = FloorModelList;
        }
        SortListEnd = 0;
        ResortGrid = false;
    }

    for (Sint32 i = 0; i < ModelsPerCall; i++)
    {
        AddSortModel(CurrentSortModel);
        CurrentSortModel = CurrentSortModel->Next;
        if (!CurrentSortModel)
        {
            CurrentSortList++;
            if (CurrentSortList == FloorModels)
            {
                CurrentSortModel = FloorModelList;
            }
            if (!CurrentSortModel)
            {
                break;
            }
        }
    }
}

/**
 * Put a piece into the park.  A player has one restart only: the highest model
 * on the square of the one before is taken away.
 *
 * @param x  Column of its first square.
 * @param z  Row of its first square.
 * @param slot  Lowest slot.
 * @param rot  Quarter turns.
 * @param index  Number of the piece.
 */
void LevelGenerator::AddModel(Sint32 x, Sint32 z, Sint32 slot, Sint32 rot, Sint32 index)
{
    for (Sint32 i = 0; i < MAX_PLAYER_RESTARTS; i++)
    {
        if (index == RestartPiece[i])
        {
            if (MainRestart[i].active)
            {
                RemoveModelFromMap(MainRestart[i].x, MainRestart[i].z, 0, true);
            }
            MainRestart[i].active = true;
            MainRestart[i].x = x;
            MainRestart[i].z = z;
            MainRestart[i].y = slot;
            MainRestart[i].rot = (rot - 1) & RotationMask;
        }
    }
    GridTab[z][x].modelIndex[slot] = index;
    EditorInModel *in_model = &SourceModelTab[index];
    GridTab[z][x].rot[slot] = rot;

    EditorOutModel *out_model = new EditorOutModel(in_model, 0);

    if (OutModelList == 0)
    {
        OutModelList = out_model;
    }
    else
    {
        EditorOutModel *last_model = OutModelList;
        while (last_model->Next != 0)
        {
            last_model = last_model->Next;
        }
        last_model->Next = out_model;
    }

    Sint32 xoff;
    Sint32 zoff;
    switch (rot)
    {
    case 0:
        xoff = in_model->xleft;
        zoff = in_model->ztop;
        out_model->WCell = in_model->w;
        out_model->LCell = in_model->l;
        break;
    case 1:
        xoff = in_model->ztop;
        zoff = in_model->xright;
        out_model->WCell = in_model->l;
        out_model->LCell = in_model->w;
        break;
    case 2:
        xoff = in_model->xright;
        zoff = in_model->zbottom;
        out_model->WCell = in_model->w;
        out_model->LCell = in_model->l;
        break;
    case 3:
        xoff = in_model->zbottom;
        zoff = in_model->xleft;
        out_model->WCell = in_model->l;
        out_model->LCell = in_model->w;
        break;
    }

    out_model->HCell = in_model->h;
    out_model->X = ((-GridSizeX >> 1) + x) * GridCellWidth + xoff;
    out_model->Y = -slot * GridCellHeight;
    out_model->Z = ((GridSizeZ >> 1) - z) * GridCellWidth - zoff;
    out_model->XCell = x;
    out_model->YCell = slot;
    out_model->ZCell = z;
    out_model->Rot = GridTab[z][x].rot[slot];

    for (Sint32 n = z; n < z + out_model->LCell; n++)
    {
        for (Sint32 m = x; m < x + out_model->WCell; m++)
        {
            for (Sint32 s = 0; s < out_model->HCell; s++)
            {
                OutModelMap[n][m].modelInSlot[slot + s] = out_model;
            }
        }
    }
}
