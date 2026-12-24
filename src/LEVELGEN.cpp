// LEVELGEN.cpp -- The level generator: turns the editor's piece grid into the
// models, floor, rails, zones and trigger data of a playable level.

#include "TYPES.h"
#include "FACEREMOVAL.h"
#include "M3DZONE.h"
#include "PLACEMENT.h"
#include "M3DINIT.h"
#include "PACK.h"
#include "RAIL.h"
#include "SMODEL.h"
#include "LEVELGEN.h"
#include "PSXFILE.h"
#include "TRIG.h"
#include "TRIGNODE.h"
#include <STDDEF.H>
#include <MEMORY.H>
#include <LIBGTE.H>

#include "PAL.h"
#include "TEXTURE.h"

#include "EDITORINMODEL.h"
#include "RAILSTRING.h"
#include "RAILINFO.h"
#include "EDITOROUTMODEL.h"
#include "LEVELGENERATOR.h"

// Spooler, memory and file I/O declarations.
#include "SPOOL.h"
#include "MEM.h"
#include "FILEIO.h"

#include "EDITORPIECES.h"
#include "SPOOLENV.h"

/** The editor centers its grid at the origin and stores positions in 20.12. */
enum
{
    HalfEditorSide = EditorSide / 2,
    PositionFractionBits = 12
};

Sint32 GridSize = EditorSide;

/** Shared editor grid and generated region, initialized by LevelGenerator::Init. */
Sint32 LevelGenerator::GridCellWidth;
Sint32 LevelGenerator::GridCellHeight;
Sint32 LevelGenerator::OutRegion;
GridCell LevelGenerator::GridTab[EditorSide][EditorSide];

// Functions

/**
 * Constructs the source-model table and output rail list, stores the build
 * mode, clears the output and floor model lists, initialises the shared
 * output-model tables, and sets the fade colour and fogging parameters.
 *
 * @param game_build  Whether the level is being built for play rather than
 *                    for the editor.
 */
LevelGenerator::LevelGenerator(bool game_build)
{
    GameBuild = game_build;
    SourceRegion = -1;
    ShellRegion = -1;
    ZoneCellWidth = 800;
    OutModelList = 0;
    ClearOutModels();
    FloorModelList = 0;
    ClearFloorModels();
    EditorOutModel::Init();
    M3d_FadeColour = 0x80000000;
    M3dInit_SetFoggingParams(10, M3dDefaultFogMinimum, M3dDefaultFogRange);
}

/**
 * Unloads the models, clears the output and floor models, releases the shared
 * output-model tables, then destroys the rail list and every source model.
 */
LevelGenerator::~LevelGenerator()
{
    UnloadModels();
    ClearOutModels();
    ClearFloorModels();
    EditorOutModel::Cleanup();
}

/**
 * Set the grid cell dimensions, empty every GridTab cell (model indices -1,
 * rotations 0, used-slot count 1), and reset the output region index to -1.
 */
void LevelGenerator::Init(void)
{
    Sint32 i, j, s;

    GridCellWidth = 340;
    GridCellHeight = 170;

    for (i = 0; i < EditorSide; i++)
    {
        for (j = 0; j < EditorSide; j++)
        {
            for (s = 0; s < EditorSlots; s++)
            {
                GridTab[i][j].modelIndex[s] = -1;
                GridTab[i][j].numUsedSlots = 1;
                GridTab[i][j].rot[s] = 0;
            }
        }
    }

    OutRegion = -1;
}

/**
 * Loads a level's geometry, source models, and rail trigger data.
 *
 * The wall geometry comes from `<name>_W`, while the main level data comes
 * from `<name>`. Item positions in the main file are converted from 20.12
 * fixed point and retained as rail offsets for the corresponding source
 * models. Rail trigger data is then loaded from `<name>_T`.
 *
 * @param file Base filename for the level data files.
 */
void LevelGenerator::LoadModels(char *file)
{
    Uint32 *pPSX;
    Sint32 num_items;
    SModel **ppModels;
    char trig_file[32];
    const bool game_build = GameBuild;

    if (game_build)
    {
        TransparentPalForEditor = true;
    }
    EditorInModel::InitPolyBuf(game_build);
    UnloadModels();

    Sint32 piece = 0;
    while (PieceMap[piece].map[0] != EditorPieceUnavailable)
    {
        piece++;
    }

    {
        Sint32 x;
        for (x = 0; file[x] != '\0'; x++)
        {
            ShellFileName[x] = file[x];
        }
        ShellFileName[x++] = '_';
        ShellFileName[x++] = 'W';
        ShellFileName[x] = '\0';
    }

    ShellRegion = Spool_PSX(ShellFileName, 0, 0, 1);
    Spool_Sync();

    SourceRegion = Spool_PSX(file, 0, 0, 1);
    strcpy(SourceFileName, file);
    Spool_Sync();

    pPSX = PSXRegion[SourceRegion].pPSX;
    num_items = PSXFile_ItemCount(pPSX);
    ppModels = PSXFile_Models(pPSX, num_items);
    NumSourceModels = PSXFile_ModelCount(ppModels);

    {
        Sint32 i;
        const Item *items = PSXFile_Items(pPSX);
        for (i = 0; i < num_items; i++)
        {
            SourceModelTab[i].railXOff = items[i].Position.vx >> PositionFractionBits;
            SourceModelTab[i].railYOff = items[i].Position.vy >> PositionFractionBits;
            SourceModelTab[i].railZOff = items[i].Position.vz >> PositionFractionBits;
        }
    }

    Spool_SkipPackets(pPSX);

    {
        Sint32 i = 0;
        if (NumSourceModels != 0)
        {
            SModel **models = ppModels;
            EditorInModel *source_model = SourceModelTab;
            do
            {
                source_model->SetData(*models, i);
                models++;
                source_model++;
                i++;
            } while (i < NumSourceModels);
        }
    }

    {
        Sint32 x;
        for (x = 0; file[x] != '\0'; x++)
        {
            trig_file[x] = file[x];
        }
        trig_file[x++] = '_';
        trig_file[x++] = 'T';
        trig_file[x] = '\0';
    }

    LoadRails(trig_file);
    TransparentPalForEditor = false;
}

/**
 * Clear the output and floor models, release each source model's face and
 * rail data, unload the source and shell PSX files, remove unused textures
 * and palettes, and defragment pack memory.
 */
void LevelGenerator::UnloadModels(void)
{
    Sint32 i = 0;

    ClearOutModels();
    ClearFloorModels();

    if (NumSourceModels != 0)
    {
        EditorInModel *ptr = SourceModelTab;
        do
        {
            ptr->KillModelInfo();
            ptr++;
        } while (++i < NumSourceModels);
    }

    if (SourceRegion != -1)
    {
        Spool_ClearPSX(SourceFileName);
    }
    SourceRegion = -1;

    if (ShellRegion != -1)
    {
        Spool_ClearPSX(ShellFileName);
    }
    ShellRegion = -1;

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/**
 * Build and compact the generated floor grid.
 */
void LevelGenerator::ProcessGrid(void)
{
    Sint32 replacement_top;

    /*
     * Pass 1: seed every floor-grid slot.  A slot below the cell's used count
     * takes the flat 1x1 floor piece; everything else is emptied.
     */
    for (Sint32 slot = 0; slot < EditorSlots; slot++)
    {
        for (Sint32 j = 0; j < EditorSide; j++)
        {
            for (Sint32 i = 0; i < EditorSide; i++)
            {
                FloorTab[j][i].modelIndex[slot] = -1;
                FloorTab[j][i].rot[slot] = 0;
                if (slot < LevelGenerator::GridTab[j][i].numUsedSlots)
                {
                    FloorTab[j][i].modelIndex[slot] =
                        Floor1X1Piece[slot];
                }
            }
        }
    }

    /*
     * Pass 2: pieces placed in the editor grid knock out the floor slots they
     * cover.  A piece's footprint swaps width and length on odd rotations, and
     * three flag bits choose which slots go: 0x10 clears the column above the
     * piece up to its height, 0x02 clears the piece's own layer, and 0x04
     * clears it only for game builds above the ground layer.
     */
    for (Sint32 slot = 0; slot < EditorSlots; slot++)
    {
        for (Sint32 j = 0; j < EditorSide; j++)
        {
            for (Sint32 i = 0; i < EditorSide; i++)
            {
                if (slot <
                    LevelGenerator::GridTab[j][i].numUsedSlots)
                {
                    Sint32 piece_num =
                        LevelGenerator::GridTab[j][i].modelIndex[slot];
                    if (piece_num != -1)
                    {
                        Sint32 w;
                        Sint32 l;
                        Sint32 h;
                        Sint32 start_level;

                        switch (LevelGenerator::GridTab[j][i].rot[slot])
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
                        if ((SourceModelTab[piece_num].flags & PieceUseModelHeight) != 0)
                        {
                            start_level = slot < 1;
                            for (Sint32 z = j; z < j + l; z++)
                            {
                                for (Sint32 x = i; x < i + w; x++)
                                {
                                    for (Sint32 s = start_level; s < h; s++)
                                    {
                                        FloorTab[z][x]
                                            .modelIndex[slot + s] = -1;
                                    }
                                }
                            }
                        }
                        if ((SourceModelTab[piece_num].flags & PieceClearFloor) != 0)
                        {
                            for (Sint32 z = j; z < j + l; z++)
                            {
                                for (Sint32 x = i; x < i + w; x++)
                                {
                                    FloorTab[z][x].modelIndex[slot] = -1;
                                }
                            }
                        }
                        if (GameBuild != 0 &&
                            (SourceModelTab[piece_num].flags & PieceHideRaisedFloor) != 0 &&
                            slot > 0)
                        {
                            for (Sint32 z = j; z < j + l; z++)
                            {
                                for (Sint32 x = i; x < i + w; x++)
                                {
                                    FloorTab[z][x].modelIndex[slot] = -1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    /*
     * Collapse groups of four identical 1x1 floor tiles into one 2x2 tile.
     * Only the ground layer is generated for an editor build; game builds
     * generate all five vertical layers.
     */
    replacement_top = EditorSlots;
    if (!GameBuild)
    {
        replacement_top = 1;
    }
    for (Sint32 slot = 0; slot < replacement_top; slot++)
    {
        for (Sint32 j = 0; j < EditorSide; j += 2)
        {
            for (Sint32 i = 0; i < EditorSide; i += 2)
            {
                Sint16 piece = FloorTab[j][i].modelIndex[slot];
                if (piece == Floor1X1Piece[slot] &&
                    FloorTab[j][i + 1].modelIndex[slot] == piece &&
                    FloorTab[j + 1][i].modelIndex[slot] == piece &&
                    FloorTab[j + 1][i + 1].modelIndex[slot] == piece)
                {
                    FloorTab[j][i].modelIndex[slot] =
                        Floor2X2Piece[slot];
                    FloorTab[j][i + 1].modelIndex[slot] = -1;
                    FloorTab[j + 1][i].modelIndex[slot] = -1;
                    FloorTab[j + 1][i + 1].modelIndex[slot] = -1;
                }
            }
        }
    }

    /*
     * Pair the remaining 1x1 tiles.  Prefer an east-west pair, then a
     * north-south pair; rotation three turns the 1x2 model onto the latter.
     */
    for (Sint32 slot = 0; slot < replacement_top; slot++)
    {
        for (Sint32 j = 0; j < EditorSide; j++)
        {
            for (Sint32 i = 0; i < EditorSide; i++)
            {
                if (i < EditorSide - 1 &&
                    FloorTab[j][i].modelIndex[slot] ==
                        Floor1X1Piece[slot] &&
                    FloorTab[j][i + 1].modelIndex[slot] ==
                        FloorTab[j][i].modelIndex[slot])
                {
                    FloorTab[j][i].modelIndex[slot] =
                        Floor1X2Piece[slot];
                    FloorTab[j][i + 1].modelIndex[slot] = -1;
                    FloorTab[j][i].rot[slot] = 0;
                }
                else if (j < EditorSide - 1 &&
                         FloorTab[j][i].modelIndex[slot] ==
                             Floor1X1Piece[slot] &&
                         FloorTab[j + 1][i].modelIndex[slot] ==
                             FloorTab[j][i].modelIndex[slot])
                {
                    FloorTab[j][i].modelIndex[slot] =
                        Floor1X2Piece[slot];
                    FloorTab[j + 1][i].modelIndex[slot] = -1;
                    FloorTab[j][i].rot[slot] = 3;
                }
            }
        }
    }
}

/**
 * Delete generated output models and clear grid slots.
 */
void LevelGenerator::ClearOutModels(void)
{
    EditorOutModel *model = OutModelList;

    while (model != 0)
    {
        EditorOutModel *next_model = model->Next;
        if (model != 0)
        {
            delete model;
        }
        model = next_model;
    }

    OutModelList = 0;

    for (Sint32 i = 0; i < EditorSide; i++)
    {
        for (Sint32 j = 0; j < EditorSide; j++)
        {
            for (Sint32 slot = 0; slot < EditorSlots; slot++)
            {
                OutModelMap[i][j].modelInSlot[slot] = 0;
            }
        }
    }
}

/**
 * Rebuilds the output-model list and three-dimensional occupancy map.
 */
void LevelGenerator::GenerateOutModels(void)
{
    EditorOutModel *last_model;
    Sint32 z;

    ClearOutModels();
    last_model = 0;

    z = (LevelGenerator::GridCellWidth * EditorSide) >> 1;
    {
        Sint32 j;
        for (j = 0; j < EditorSide; j++)
        {
            Sint32 x = (LevelGenerator::GridCellWidth * -EditorSide) >> 1;
            {
                Sint32 i;
                for (i = 0; i < EditorSide; i++)
                {
                    Sint32 y = 0;
                    {
                        Sint32 slot;
                        for (slot = 0; slot < EditorSlots; slot++)
                        {
                            EditorInModel *in_model;
                            EditorOutModel *out_model;
                            Sint32 xoff;
                            Sint32 zoff;

                            if (LevelGenerator::GridTab[j][i]
                                        .modelIndex[slot] == -1 ||
                                slot >= LevelGenerator::GridTab[j][i]
                                            .numUsedSlots)
                            {
                                y -= LevelGenerator::GridCellHeight;
                            }
                            else
                            {
                                in_model =
                                    &SourceModelTab[
                                        LevelGenerator::GridTab[j][i]
                                            .modelIndex[slot]];
                                out_model = new EditorOutModel(in_model, j * 100 + i);

                                switch (LevelGenerator::GridTab[j][i]
                                            .rot[slot])
                                {
                                case 0:
                                    xoff = in_model->xleft;
                                    zoff = in_model->ztop;
                                    out_model->WCell =
                                        in_model->w;
                                    out_model->LCell =
                                        in_model->l;
                                    break;
                                case 1:
                                    xoff = in_model->ztop;
                                    zoff = in_model->xright;
                                    out_model->WCell =
                                        in_model->l;
                                    out_model->LCell =
                                        in_model->w;
                                    break;
                                case 2:
                                    xoff = in_model->xright;
                                    zoff = in_model->zbottom;
                                    out_model->WCell =
                                        in_model->w;
                                    out_model->LCell =
                                        in_model->l;
                                    break;
                                case 3:
                                    xoff = in_model->zbottom;
                                    zoff = in_model->xleft;
                                    out_model->WCell =
                                        in_model->l;
                                    out_model->LCell =
                                        in_model->w;
                                    break;
                                }

                                const Sint32 positioned_x = x + xoff;
                                const Uint8 height = in_model->h;
                                out_model->Z = z - zoff;
                                out_model->X = positioned_x;
                                out_model->Y = y;
                                out_model->XCell = i;
                                out_model->YCell = slot;
                                out_model->ZCell = j;
                                out_model->HCell = height;
                                out_model->Rot =
                                    LevelGenerator::GridTab[j][i]
                                        .rot[slot];

                                {
                                    Sint32 n;
                                    for (n = j;
                                         n < j + out_model->LCell;
                                         n++)
                                    {
                                        Sint32 m;
                                        for (m = i;
                                             m < i + out_model->WCell;
                                             m++)
                                        {
                                            Sint32 s;
                                            for (s = 0;
                                                 s < out_model->HCell;
                                                 s++)
                                            {
                                                OutModelMap[n][m]
                                                    .modelInSlot[slot + s] =
                                                    out_model;
                                            }
                                        }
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
                                y -= LevelGenerator::GridCellHeight;
                            }
                        }
                    }
                    x += LevelGenerator::GridCellWidth;
                }
            }
            z -= LevelGenerator::GridCellWidth;
        }
    }
}

/**
 * Walk the generated model list, deleting and unlinking every model with a
 * pending delete request.  Surviving models with a restore-faces request
 * get their faces restored, and the request is cleared.
 */
void LevelGenerator::RemoveDeletedModels(void)
{
    EditorOutModel *model = OutModelList;
    EditorOutModel *prev = 0;

    while (model)
    {
        EditorOutModel *next = model->Next;

        if (model->DeleteModelRequest)
        {
            if (model)
            {
                delete model;
            }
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
 * Collects the models touching the southern and eastern edges of each model.
 *
 * Neighbors are de-duplicated as they are read from the occupancy map.  The
 * first pass also records where the eastern-edge neighbors begin in the
 * neighbor array.
 */
void LevelGenerator::FigureOutNeighbors(void)
{
    EditorOutModel *model = OutModelList;
    while (model != 0)
    {
        Sint32 z;
        Sint32 x;

        model->NumNeighbors = 0;
        model->mFirstEasternNeighbor = 0;
        x = model->XCell;
        z = model->ZCell + model->LCell;

        if (z < EditorSide)
        {
            for (; x < model->XCell + model->WCell; x++)
            {
                if (x >= EditorSide)
                {
                    break;
                }

                Sint32 neighbor_slot;
                for (neighbor_slot = 0; neighbor_slot < EditorSlots;
                     neighbor_slot++)
                {
                    EditorOutModel *possible_add;
                    Sint32 i;

                    possible_add = OutModelMap[z][x].modelInSlot[neighbor_slot];
                    if (possible_add != 0)
                    {
                        i = 0;
                        while (i < model->NumNeighbors)
                        {
                            if (model->Neighbors[i] == possible_add)
                            {
                                break;
                            }
                            i++;
                        }

                        if (i == model->NumNeighbors)
                        {
                            model->Neighbors[model->NumNeighbors++] =
                                possible_add;
                            model->mFirstEasternNeighbor = model->NumNeighbors;
                        }
                    }
                }
            }
        }

        z = model->ZCell;
        x = model->XCell + model->WCell;
        if (x < EditorSide)
        {
            for (; z < model->ZCell + model->LCell; z++)
            {
                if (z >= EditorSide)
                {
                    break;
                }

                Sint32 neighbor_slot;
                for (neighbor_slot = 0; neighbor_slot < EditorSlots;
                     neighbor_slot++)
                {
                    EditorOutModel *possible_add;
                    Sint32 i;

                    possible_add = OutModelMap[z][x].modelInSlot[neighbor_slot];
                    if (possible_add != 0)
                    {
                        i = 0;
                        while (i < model->NumNeighbors)
                        {
                            if (model->Neighbors[i] == possible_add)
                            {
                                break;
                            }
                            i++;
                        }

                        if (i == model->NumNeighbors)
                        {
                            model->Neighbors[model->NumNeighbors++] =
                                possible_add;
                        }
                    }
                }
            }
        }

        model = model->Next;
    }
}

/**
 * Deletes every floor model and clears the floor-model list.
 */
void LevelGenerator::ClearFloorModels(void)
{
    EditorOutModel *model = FloorModelList;
    while (model != 0)
    {
        EditorOutModel *next_model = model->Next;
        if (model != 0)
        {
            delete model;
        }
        model = next_model;
    }
    FloorModelList = 0;
}

/**
 * Rebuilds the floor-model list and grid occupancy map.
 */
void LevelGenerator::GenerateFloorModels(void)
{
    EditorOutModel *last_model;
    Sint32 z;

    ClearFloorModels();
    last_model = 0;

    {
        Sint32 j;
        for (j = 0; j < EditorSide; j++)
        {
            Sint32 i;
            for (i = 0; i < EditorSide; i++)
            {
                Sint32 slot;
                for (slot = 0; slot < EditorSlots; slot++)
                {
                    FloorModelMap[j][i].modelInSlot[slot] = 0;
                }
            }
        }
    }

    z = (LevelGenerator::GridCellWidth * EditorSide) >> 1;
    {
        Sint32 j;
        for (j = 0; j < EditorSide; j++)
        {
            Sint32 x = (LevelGenerator::GridCellWidth * -EditorSide) >> 1;
            {
                Sint32 i;
                for (i = 0; i < EditorSide; i++)
                {
                    Sint32 y = 0;
                    {
                        Sint32 slot;
                        for (slot = 0; slot < EditorSlots; slot++)
                        {
                            EditorInModel *in_model;
                            EditorOutModel *out_model;
                            Sint32 xoff;
                            Sint32 zoff;

                            if (FloorTab[j][i].modelIndex[slot] == -1)
                            {
                                y -= LevelGenerator::GridCellHeight;
                            }
                            else
                            {
                                in_model = &SourceModelTab[
                                    FloorTab[j][i].modelIndex[slot]];
                                out_model = new EditorOutModel(in_model, j * 100 + i);

                                switch (FloorTab[j][i].rot[slot])
                                {
                                case 0:
                                    xoff = in_model->xleft;
                                    zoff = in_model->ztop;
                                    out_model->WCell =
                                        in_model->w;
                                    out_model->LCell =
                                        in_model->l;
                                    break;
                                case 1:
                                    xoff = in_model->ztop;
                                    zoff = in_model->xright;
                                    out_model->WCell =
                                        in_model->l;
                                    out_model->LCell =
                                        in_model->w;
                                    break;
                                case 2:
                                    xoff = in_model->xright;
                                    zoff = in_model->zbottom;
                                    out_model->WCell =
                                        in_model->w;
                                    out_model->LCell =
                                        in_model->l;
                                    break;
                                case 3:
                                    xoff = in_model->zbottom;
                                    zoff = in_model->xleft;
                                    out_model->WCell =
                                        in_model->l;
                                    out_model->LCell =
                                        in_model->w;
                                    break;
                                }

                                const Sint32 positioned_x = x + xoff;
                                const Uint8 height = in_model->h;
                                out_model->Z = z - zoff;
                                out_model->X = positioned_x;
                                out_model->Y = y;
                                out_model->XCell = i;
                                out_model->YCell = slot;
                                out_model->ZCell = j;
                                out_model->HCell = height;
                                out_model->Rot =
                                    FloorTab[j][i].rot[slot];

                                {
                                    Sint32 n;
                                    for (n = j;
                                         n < j + out_model->LCell;
                                         n++)
                                    {
                                        Sint32 m;
                                        for (m = i;
                                             m < i + out_model->WCell;
                                             m++)
                                        {
                                            FloorModelMap[n][m]
                                                .modelInSlot[slot] =
                                                out_model;
                                        }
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
                                y -= LevelGenerator::GridCellHeight;
                            }
                        }
                    }
                    x += LevelGenerator::GridCellWidth;
                }
            }
            z -= LevelGenerator::GridCellWidth;
        }
    }
}

/**
 * Hide the floor pieces beneath every placed model that UnhideFloor affects:
 * models above the ground slot whose piece has flag 4.  Only done when the
 * level is not being built for play (GameBuild clear).
 */
void LevelGenerator::HideFloorPieces(void)
{
    if (GameBuild == 0)
    {
        EditorOutModel *model = OutModelList;
        while (model != 0)
        {
            UnhideFloor(model, 0);
            model = model->Next;
        }
    }
}

/** Shared layout of the editor's restart node and generated rail points. */
enum
{
    PositionWords = sizeof(Vector) / sizeof(Sint16),
    LinkEndWords = 1
};

/**
 * Loads a level's rail trigger file and, for each rail linked to a
 * trick-object node (type 12), adds the rail as a string to the source model
 * whose checksum that node names, with its points relative to the model's
 * rail offset.
 *
 * @param file  Rail data filename.
 */
void LevelGenerator::LoadRails(char *file)
{
    Uint32 *pModelChecksums;
    Uint16 node;

    pModelChecksums = Spool_SkipPackets(PSXRegion[SourceRegion].pPSX);
    Trig_LoadTRG(file);

    node = 0;
    while (node < NumNodes)
    {
        Sint16 num_links;
        Sint32 trickob;
        Uint16 *pTrick;
        Uint32 checksum;
        Sint32 model;
        RailString *string;
        Uint16 linked_node;

        if (!Rail_IsRailNode(node))
        {
            node++;
            continue;
        }

        num_links = Rail_NumLinks(node);
        trickob = -1;
        for (Sint16 i = 0; i < num_links; i++)
        {
            Uint16 link = Rail_GetLink(node, i);
            if (*OffsetList[link] == TrickObjectNode)
            {
                trickob = link;
            }
        }

        if (trickob == -1)
        {
            node++;
            continue;
        }

        pTrick = (Uint16 *)OffsetList[trickob];
        checksum = Trig_TrickObjectChecksum(pTrick);

        for (model = 0; model < NumSourceModels; model++)
        {
            if (pModelChecksums[model] == checksum)
            {
                break;
            }
        }

        string = SourceModelTab[model].railInfo->NewString();
        linked_node = node;

        while (true)
        {
            CVector loc;
            Uint16 *pMaterial = Trig_GetPosition(loc, linked_node);
            RailPoint *point = new RailPoint;

            point->Pos.vx = (loc.vx >> PositionFractionBits) -
                            SourceModelTab[model].railXOff;
            point->Pos.vy = (loc.vy >> PositionFractionBits) -
                            SourceModelTab[model].railYOff;
            point->Pos.vz = (loc.vz >> PositionFractionBits) -
                            SourceModelTab[model].railZOff;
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
 * Release the generated PSX output region and reset the active region index.
 *
 * @param killBuffers Release the generated region's colour table first.
 */
void LevelGenerator::UnloadOutPSX(bool killBuffers)
{
    if (LevelGenerator::OutRegion != -1)
    {
        if (killBuffers)
        {
            Mem_Delete(PSXRegion[LevelGenerator::OutRegion].pColourTable);
            pColourTable = 0;
            PSXRegion[LevelGenerator::OutRegion].pColourTable = 0;
        }
        ClearRegion(LevelGenerator::OutRegion, 0, 0);
    }
    LevelGenerator::OutRegion = -1;
}

/**
 * Load a saved park map into GridTab.  Every used piece index in the file
 * is translated into the current theme's piece numbering; each cell's first
 * four model slots, all five rotations and the used-slot count are copied,
 * and the fifth model slot is cleared.
 *
 * @param load_name  Saved level-map filename.
 */
void LevelGenerator::LoadMap(char *load_name)
{
    Uint32 size = FileIO_Open(load_name);
    GridCell *loaded_grid = (GridCell *)Mem_New(size, BigHeap, 1);
    FileIO_Load(loaded_grid);
    FileIO_Sync();

    GridCell *out_grid = &LevelGenerator::GridTab[0][0];
    for (Sint32 i = 0; i < EditorSide * EditorSide; i++)
    {
        Sint32 slot = 0;
        if (loaded_grid[i].numUsedSlots != 0)
        {
            Sint16 empty = -1;
            do
            {
                if (loaded_grid[i].modelIndex[slot] != empty)
                {
                    loaded_grid[i].modelIndex[slot] =
                        EditorPieces_TranslatePieceIn(
                            loaded_grid[i].modelIndex[slot]);
                }
                slot++;
            } while (slot < loaded_grid[i].numUsedSlots);
        }

        out_grid[i].modelIndex[0] = loaded_grid[i].modelIndex[0];
        out_grid[i].modelIndex[1] = loaded_grid[i].modelIndex[1];
        out_grid[i].modelIndex[2] = loaded_grid[i].modelIndex[2];
        out_grid[i].modelIndex[3] = loaded_grid[i].modelIndex[3];
        out_grid[i].modelIndex[4] = -1;
        out_grid[i].rot[0] = loaded_grid[i].rot[0];
        out_grid[i].rot[1] = loaded_grid[i].rot[1];
        out_grid[i].rot[2] = loaded_grid[i].rot[2];
        out_grid[i].rot[3] = loaded_grid[i].rot[3];
        out_grid[i].rot[4] = loaded_grid[i].rot[4];
        out_grid[i].numUsedSlots = loaded_grid[i].numUsedSlots;
    }

    if (loaded_grid != 0)
        Mem_Delete(loaded_grid);
}

/**
 * Translates placed-piece identifiers around a level-theme change.
 *
 * @param theme  Theme identifier.
 */
void LevelGenerator::SetMapTheme(Sint32 theme)
{
    GridCell *grid = &LevelGenerator::GridTab[0][0];
    for (Sint32 i = 0; i < EditorSide * EditorSide; i++)
    {
        Sint32 slot = 0;
        if (grid[i].numUsedSlots != 0)
        {
            Sint16 empty = -1;
            do
            {
                if (grid[i].modelIndex[slot] != empty)
                {
                    grid[i].modelIndex[slot] =
                        EditorPieces_TranslatePieceOut(grid[i].modelIndex[slot]);
                }
                slot++;
            } while (slot < grid[i].numUsedSlots);
        }
    }

    EditorPieces_SetTheme(theme);

    grid = &LevelGenerator::GridTab[0][0];
    for (Sint32 i = 0; i < EditorSide * EditorSide; i++)
    {
        Sint32 slot = 0;
        if (grid[i].numUsedSlots != 0)
        {
            Sint16 empty = -1;
            do
            {
                if (grid[i].modelIndex[slot] != empty)
                {
                    grid[i].modelIndex[slot] =
                        EditorPieces_TranslatePieceIn(grid[i].modelIndex[slot]);
                }
                slot++;
            } while (slot < grid[i].numUsedSlots);
        }
    }
}

/**
 * Removes the uppermost model occupying a map cell.
 *
 * Models that sit above the selected model are removed across its entire
 * footprint.  Neighbors around that footprint are then marked so hidden-face
 * data will be rebuilt.
 *
 * @param xmap Grid X coordinate to inspect.
 * @param zmap Grid Z coordinate to inspect.
 * @param no_lower_than Lowest removable vertical slot, updated on success.
 * @param ret_model Receives the source model for the removed placement.
 * @return One when a model was removed; otherwise zero.
 */
bool LevelGenerator::RemoveModelFromMap(Sint32 xmap, Sint32 zmap, Sint32 *no_lower_than, EditorInModel **ret_model)
{
    Sint32 slot;
    EditorOutModel *model;
    Sint32 x0;
    Sint32 z0;
    Sint32 x1;
    Sint32 z1;

    slot = EditorSlots - 1;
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
        return 0;
    }
    if (slot < *no_lower_than)
    {
        return 0;
    }

    *no_lower_than = slot;
    x0 = model->XCell;
    z0 = model->ZCell;
    x1 = x0 + model->WCell;
    z1 = z0 + model->LCell;

    if ((model->SourceModel->flags & PieceUseModelHeight) != 0)
    {
        Sint32 upper_slot = slot + model->HCell;
        for (Sint32 z = z0; z < z1; z++)
        {
            for (Sint32 x = x0; x < x1; x++)
            {
                if (OutModelMap[z][x].modelInSlot[upper_slot] != 0)
                {
                    return 0;
                }
            }
        }
    }

    *ret_model = OutModelMap[z0][x0].modelInSlot[slot]->SourceModel;

    for (Sint32 z = z0; z < z1; z++)
    {
        for (Sint32 x = x0; x < x1; x++)
        {
            for (Sint32 s = 0; s < model->HCell; s++)
            {
                EditorOutModel *mod =
                    OutModelMap[z][x].modelInSlot[slot + s];
                if (mod != 0)
                {
                    KillModel(x, z, slot + s);
                    LevelGenerator::GridTab[z][x].numUsedSlots = slot + 1;
                }
            }
        }
    }

    for (Sint32 z = z0 - 1; z < z1 + 1; z++)
    {
        for (Sint32 x = x0 - 1; x < x1 + 1; x++)
        {
            for (Sint32 s = 0; s < EditorSlots; s++)
            {
                EditorOutModel *mod = OutModelMap[z][x].modelInSlot[s];
                if (mod != 0 && x >= 0 && x < EditorSide &&
                    z >= 0 && z < EditorSide)
                {
                    mod->FaceRemovalRequest = 2;
                    mod->RestoreFacesRequest = true;
                }
            }
        }
    }

    return 1;
}

/** Generated item IDs cover placed pieces first and floor pieces second. */
enum GeneratedModelList { PlacedModels, FloorModels };

/** View a shell record as bytes to measure its span in the loaded file. */
static inline const char *ShellBytes(const void *record)
{
    return (const char *)record;
}

/** Retain a texture reference from either the editor or the shell file. */
static inline void CopyTextureReference(Uint32 &dest, Uint32 address)
{
    Texture *texture = (Texture *)address;
    dest = address;
    texture->Usage++;
}

/**
 * Build a PSX file from placed models, floor pieces and the loaded shell.
 * The header gives the version, byte offset of the packets and item count.
 * The items precede the model count, model pointers and model data. After
 * the zone packet and end marker, reserve one checksum word per model and
 * append the texture count and references from both regions.
 *
 * @param ret_region Receives the allocated PSXRegion slot index.
 * @param refresh_models Regenerate editor output models before serialization.
 * @return The allocated PSX binary buffer.
 */
Uint32 *LevelGenerator::CreatePSX(Sint32 *ret_region, bool refresh_models)
{
    Uint32 *pSourcePSX;
    EditorOutModel *out_model;
    Sint32 num_ed_models;
    Sint32 model_data_size;
    Uint32 *pShellPSX;
    SModel **ppShellModels;
    Uint32 *pShellPacket;
    Sint32 shell_model_data_size;
    Sint32 num_models;
    Sint32 model_table_size;
    Sint32 item_table_size;

    ProcessGrid();

    if (LevelGenerator::OutRegion == -1)
    {
        Sint32 i;
        const Sint32 regionCount = sizeof(PSXRegion) / sizeof(PSXRegion[0]);
        for (i = 0; i < regionCount; i++)
        {
            if (PSXRegion[i].Filename[0] == '\0')
            {
                LevelGenerator::OutRegion = i;
                PSXRegion[i].pColourTable = 0;
                break;
            }
        }
    }

    ClearRegion(LevelGenerator::OutRegion, 0, 0);
    memcpy(PSXRegion[LevelGenerator::OutRegion].Filename,
           "edit", sizeof("edit"));
    *ret_region = LevelGenerator::OutRegion;

    pSourcePSX = PSXRegion[SourceRegion].pPSX;

    if (refresh_models != 0)
    {
        GenerateOutModels();
    }

    RemoveDeletedModels();
    FigureOutNeighbors();
    GenerateFloorModels();

    FaceRemoval_Setup();
    for (out_model = OutModelList; out_model != 0;
         out_model = out_model->Next)
    {
        out_model->RemoveAllHiddenFaces();
    }
    FaceRemoval_Cleanup();

    for (out_model = OutModelList; out_model != 0;
         out_model = out_model->Next)
    {
        out_model->FaceRemovalRequest = 0;
    }

    num_ed_models = 0;
    model_data_size = 0;
    for (Sint32 which_list = PlacedModels; which_list <= FloorModels; ++which_list)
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
    pShellPSX = PSXRegion[ShellRegion].pPSX;
    // Each shell item contributes one model to the generated level.
    NumShellModels = PSXFile_ItemCount(pShellPSX);
    ppShellModels = PSXFile_Models(pShellPSX, NumShellModels);
    pShellPacket = PSXFile_Packets(pShellPSX);
    shell_model_data_size =
        ShellBytes(pShellPacket) - ShellBytes(ppShellModels[0]);
    num_models = num_ed_models + NumShellModels;
    model_data_size += shell_model_data_size;
    item_table_size = num_models * sizeof(Item);
    // One count word followed by a pointer for every generated model.
    model_table_size = sizeof(Uint32) + num_models * sizeof(SModel *);

    // The final word terminates the list of packets.
    Sint32 packet_data_size = CreateZonePacket(0) + sizeof(Uint32);

    Uint32 *pSourceTextures =
        Spool_SkipPackets(pSourcePSX) + NumSourceModels + 1;
    Uint32 num_ed_textures = pSourceTextures[-1];
    Uint32 *pShellTextures =
        Spool_SkipPackets(pShellPSX) + NumShellModels + 1;
    Uint32 num_shell_textures = pShellTextures[-1];
    Uint32 num_textures = num_ed_textures + num_shell_textures;

    Sint32 texture_checksum_size = num_textures * sizeof(Uint32) + sizeof(Uint32);
    item_table_size += PSXFile_HeaderWords * sizeof(Uint32);

    Uint32 *pHeader = (Uint32 *)Mem_New(
        item_table_size + model_table_size + model_data_size +
            packet_data_size + num_models * sizeof(Uint32) +
            texture_checksum_size,
        BigHeap, 1);

    const Uint32 generatedVersion = 0x20004;
    pHeader[PSXFile_Version] = generatedVersion;
    pHeader[PSXFile_PacketOffset] =
        item_table_size + model_table_size + model_data_size;
    pHeader[PSXFile_NumItems] = num_models;

    Item *pSourceItem = PSXFile_Items(pSourcePSX);
    Item *pItem = PSXFile_Items(pHeader);
    Sint32 i;

    i = 0;
    for (Sint32 which_list = PlacedModels; which_list <= FloorModels; ++which_list)
    {
        out_model = which_list == PlacedModels ? OutModelList : FloorModelList;
        while (out_model != 0)
        {
            Sint32 source_index;

            pItem[i].Flags = 0;
            pItem[i].Inquiry = 0;
            pItem[i].TintIndex = 0;
            pItem[i].RGB = 0;
            pItem[i].Angles.vx = 0;
            pItem[i].Angles.vy = 0;
            pItem[i].Angles.vz = 0;
            pItem[i].Model = i;
            pItem[i].Region = LevelGenerator::OutRegion;
            pItem[i].NextItem = &pItem[i + 1];
            pItem[i].Position.vx = out_model->X * ONE;
            pItem[i].Position.vz = out_model->Z * ONE;
            pItem[i].Position.vy = out_model->Y * ONE;

            source_index = out_model->SourceModel->mIndex;
            pItem[i].Frame = pSourceItem[source_index].Frame;
            pItem[i].Anim = pSourceItem[source_index].Anim;
            out_model->TargetItem = &pItem[i];

            out_model = out_model->Next;
            i++;
        }
    }

    Item *pShellItems = PSXFile_Items(pShellPSX);
    {
        Sint32 i;
        for (i = 0; i < NumShellModels; i++)
        {
            Sint32 item_num = num_ed_models + i;
            pItem[item_num] = pShellItems[i];
            pItem[item_num].Model = item_num;
            pItem[item_num].Region = LevelGenerator::OutRegion;
            pItem[item_num].NextItem = &pItem[item_num + 1];
        }
    }

    pItem[num_ed_models + NumShellModels - 1].NextItem = 0;
    Uint32 *pModelTable = PSXFile_ModelCountWord(pItem, num_models) + 1;
    pModelTable[-1] = num_models; // The count immediately precedes the first address.
    char *pModelData = (char *)(pModelTable + num_models);

    i = 0;
    for (Sint32 which_list = PlacedModels; which_list <= FloorModels; ++which_list)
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

    {
        Sint32 i;
        for (i = 0; i < NumShellModels; i++)
        {
            Sint32 model_num = num_ed_models + i;
            Sint32 model_size;

            pModelTable[model_num] = (Uint32)pModelData;
            if (i == NumShellModels - 1)
            {
                model_size =
                    ShellBytes(pShellPacket) - ShellBytes(ppShellModels[i]);
            }
            else
            {
                model_size = ShellBytes(ppShellModels[i + 1]) -
                             ShellBytes(ppShellModels[i]);
            }
            Mem_Copy(pModelData, ppShellModels[i], model_size);
            pModelData += model_size;
        }
    }

    Uint32 *const packet = (Uint32 *)pModelData;
    CreateZonePacket((Sint32 *)packet);

    // A separate end marker follows the zone packet.
    const Sint32 packetWords = packet_data_size >> 2;
    packet[packetWords - 1] = PSXPacket_End;
    // The reserved model checksum slots still contain the allocator fill
    // when the editor installs the region. Texture references follow them.
    Uint32 *pModelChecksums = packet + packetWords;

    Uint32 *pTexture = pModelChecksums + num_models + 1;
    pTexture[-1] = num_textures;
    {
        Sint32 i;
        for (i = 0; i < num_ed_textures; i++)
        {
            CopyTextureReference(pTexture[i], pSourceTextures[i]);
        }
    }
    {
        Sint32 i;
        for (i = 0; i < num_shell_textures; i++)
        {
            Sint32 num = num_ed_textures + i;
            CopyTextureReference(pTexture[num], pShellTextures[i]);
        }
    }

    PSXRegion[LevelGenerator::OutRegion].pPSX = pHeader;
    PSXRegion[LevelGenerator::OutRegion].ppModels =
        (SModel **)pModelTable;
    PSXRegion[LevelGenerator::OutRegion].pModelChecksums =
        pModelChecksums;
    PSXRegion[LevelGenerator::OutRegion].TexturesInRAM = 1;
    PSXRegion[LevelGenerator::OutRegion].IsSuper = 0;
    PSXRegion[LevelGenerator::OutRegion].pTexWibData = 0;
    PSXRegion[LevelGenerator::OutRegion].pColourPulseData = 0;
    PSXRegion[LevelGenerator::OutRegion].Usable = 1;
    PSXRegion[LevelGenerator::OutRegion].WhichHeap = BigHeap;

    if (PSXRegion[LevelGenerator::OutRegion].pColourTable != 0)
    {
        Mem_Delete(PSXRegion[LevelGenerator::OutRegion].pColourTable);
    }
    {
        Sint32 i;

        // All 256 brightness levels use the same value for red, green and blue.
        enum { ColourCount = 256, GreyStep = 0x010101 };
        Uint32 *const new_colour_table =
            (Uint32 *)Mem_New(ColourCount * sizeof(Uint32), BigHeap, 1);
        const Sint32 out_region_index = LevelGenerator::OutRegion;
        PSXRegion[out_region_index].pColourTable = new_colour_table;
        for (i = 0; i < ColourCount; i++)
        {
            PSXRegion[out_region_index].pColourTable[i] =
                i * GreyStep;
        }
    }

    pColourTable = PSXRegion[LevelGenerator::OutRegion].pColourTable;
    EnvRegions[0] = LevelGenerator::OutRegion;
    EnvRegions[1] = -1;
    EnviroList = PSXFile_Items(PSXRegion[LevelGenerator::OutRegion].pPSX);
    EnvModelChecksums[0] = pModelChecksums;
    M3dZone_SetZone(0, packet + PSXPacket_HeaderWords);

    if (GameBuild != 0)
    {
        CreateRails();
    }
    HideFloorPieces();

    return pHeader;
}

/** Header of a generated PSX collision grid, followed by the cell lists. */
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

/** The editor always writes a square grid. */
static inline void WriteZoneDimensions(Uint16 &width, Uint16 &height)
{
    width = M3dZoneGridDimension;
    height = M3dZoneGridDimension;
}

/** Append an item ID to the cell's list of generated models. */
static inline void AddZoneItem(ZoneCell &cell, Sint32 itemIndex)
{
    cell.item[cell.num++] = itemIndex;
}

/**
 * Build the zone packet installed for M3dZone lookups on the generated
 * level. Each cell of the 20 by 20 grid lists the indices
 * of the items that overlap it.  Placed models and floor pieces are binned
 * by their grid footprints and shell models by their bounding boxes.
 * Called once with a null buffer to size the packet, then again to write it.
 *
 * @param at Optional output buffer. A null pointer selects the sizing pass.
 * @return Number of bytes required by the zone packet.
 */
Sint32 LevelGenerator::CreateZonePacket(Sint32 *at)
{
    enum
    {
        ZoneSide = M3dZoneGridDimension,
        ExtraZoneRows = 2,
        MinExtentShift = 16,
        HeaderWords = sizeof(ZonePacketHeader) / sizeof(Sint32),
        // Each list has a count and a null terminator in addition to the IDs.
        FixedCellWords = M3dZoneReservedWords + 2,
        FixedPacketWords = HeaderWords + ZoneSide * ZoneSide * FixedCellWords
    };
    bool actual_create = false;
    if (at)
        actual_create = true;

    if (actual_create)
    {
        ZoneTab = (ZoneCell **)Mem_New(ZoneSide * sizeof(*ZoneTab), BigHeap, 1);
        for (Sint32 i = 0; i < ZoneSide; i++)
        {
            ZoneTab[i] = (ZoneCell *)Mem_New(ZoneSide * sizeof(*ZoneTab[i]), BigHeap, 1);
        }
    }

    const Sint32 zone_length = (GridCellWidth * EditorSide) / ZoneSide;

    if (actual_create)
    {
        for (Sint32 j = 0; j < ZoneSide; j++)
        {
            for (Sint32 i = 0; i < ZoneSide; i++)
            {
                ZoneTab[j][i].num = 0;
            }
        }
    }

    Sint32 zone_item_count = 0;
    Sint32 ed_item_index = 0;

    // Bin placed models and floor pieces by their editor footprints.
    for (Sint32 which_list = PlacedModels; which_list <= FloorModels; ++which_list)
    {
        const EditorOutModel *model;
        if (which_list == PlacedModels)
            model = OutModelList;
        else
            model = FloorModelList;

        while (model)
        {
            Sint32 ix0 = model->XCell;
            Sint32 ix1 = ix0 + model->WCell;
            Sint32 iz0 = model->ZCell;
            Sint32 iz1 = iz0 + model->LCell;

            // Project the half-open footprint onto the zone grid. Z decreases
            // as editor rows increase. Only the low Z edge gains two rows.
            ix0 = ix0 * GridCellWidth / zone_length;
            const Sint32 zz1 = ZoneSide - iz0 * GridCellWidth / zone_length;

            ix1 = (ix1 * GridCellWidth + zone_length - 1) / zone_length;
            const Sint32 zz0 = ZoneSide - ExtraZoneRows -
                            (iz1 * GridCellWidth + zone_length - 1) / zone_length;

            for (Sint32 zx = ix0; zx < ix1; zx++)
            {
                for (Sint32 zz = zz0; zz < zz1; zz++)
                {
                    if (zx >= 0 && zz >= 0 && zx < ZoneSide && zz < ZoneSide)
                    {
                        if (actual_create)
                        {
                            AddZoneItem(ZoneTab[zz][zx], ed_item_index);
                        }
                        zone_item_count++;
                    }
                }
            }
            ed_item_index++;
            model = model->Next;
        }
    }

    // Each shell item has a corresponding model. Both X and Z start at
    // the negative half-width of the square editor grid.
    Uint32 *pShellPSX = PSXRegion[ShellRegion].pPSX;
    const SModel *const *ppShellModels =
        PSXFile_Models(pShellPSX, NumShellModels);
    const Sint32 start_x = -(GridCellWidth * HalfEditorSide);
    for (Sint32 i = 0; i < NumShellModels; i++)
    {
        const Vector &position = PSXFile_Items(pShellPSX)[i].Position;

        // Each packed axis holds the minimum in its high half. The maximum
        // is the signed low half, in model coordinates before translation.
        Sint32 x0 = (position.vx >> PositionFractionBits) +
                 (ppShellModels[i]->Box.vx >> MinExtentShift) - start_x;
        const Sint16 xmax = ppShellModels[i]->Box.vx;
        Sint32 x1 = (position.vx >> PositionFractionBits) + xmax - start_x;
        Sint32 z0 = (position.vz >> PositionFractionBits) +
                 (ppShellModels[i]->Box.vz >> MinExtentShift) - start_x;
        const Sint16 zmax = ppShellModels[i]->Box.vz;
        Sint32 z1 = (position.vz >> PositionFractionBits) + zmax - start_x;

        // Shell coverage includes both endpoints, even on a cell boundary.
        Sint32 zx0 = x0 / zone_length;
        if (zx0 < 0) zx0 = 0;
        if (zx0 >= ZoneSide) zx0 = ZoneSide - 1;

        Sint32 zx1 = x1 / zone_length;
        if (zx1 < 0) zx1 = 0;
        if (zx1 >= ZoneSide) zx1 = ZoneSide - 1;

        Sint32 zz0 = z0 / zone_length;
        if (zz0 < 0) zz0 = 0;
        if (zz0 >= ZoneSide) zz0 = ZoneSide - 1;

        Sint32 zz1 = z1 / zone_length;
        if (zz1 < 0) zz1 = 0;
        if (zz1 >= ZoneSide) zz1 = ZoneSide - 1;

        for (Sint32 zx = zx0; zx <= zx1; zx++)
        {
            for (Sint32 zz = zz0; zz <= zz1; zz++)
            {
                if (actual_create)
                {
                    AddZoneItem(ZoneTab[zz][zx], i + ed_item_index);
                }
                zone_item_count++;
            }
        }
    }

    ZoneBytes = zone_item_count * sizeof(*at) + FixedPacketWords * sizeof(*at);

    if (!actual_create)
    {
        return ZoneBytes;
    }

    ZonePacketHeader *header = new (at) ZonePacketHeader;
    header->type = PSXPacket_Zone;
    header->numBytes = ZoneBytes - PSXPacket_HeaderWords * sizeof(*at);
    // The editor grid is centered on the origin in 20.12 coordinates.
    header->xMin = -(GridCellWidth * HalfEditorSide) * ONE;
    header->zMin = header->xMin;
    header->xMax = GridCellWidth * HalfEditorSide * ONE;
    header->zMax = header->xMax;
    WriteZoneDimensions(header->width, header->height);

    // M3dZone_SetZone reads rows in Z order and installs each list at Ptr[X][Z].
    // It skips the two reserved words and converts exactly the counted IDs.
    // Item zero is valid. Only the pointer after the list is a terminator.
    Sint32 index = HeaderWords;
    for (Sint32 zz = 0; zz < ZoneSide; zz++)
    {
        for (Sint32 zx = 0; zx < ZoneSide; zx++)
        {
            index += M3dZoneReservedWords;
            at[index++] = ZoneTab[zz][zx].num;
            for (Sint32 i = 0; i < ZoneTab[zz][zx].num; i++)
            {
                at[index++] = ZoneTab[zz][zx].item[i];
            }
            new (at + index) Item *(0);
            ++index;
        }
    }

    for (Sint32 i = 0; i < ZoneSide; i++)
    {
        Mem_Delete(ZoneTab[i]);
    }
    Mem_Delete(ZoneTab);

    return ZoneBytes;
}

/**
 * Rebuild generated rails from each placed model's source strings.
 */
void LevelGenerator::CreateRails(void)
{
    EditorOutModel *model;

    OutRails.Clear();
    model = OutModelList;
    while (model)
    {
        EditorInModel *in_model = model->SourceModel;
        RailString *in_string = in_model->railInfo->StringList;

        if (!in_string)
        {
            model = model->Next;
            continue;
        }

        do
        {
            RailString *out_string = new RailString;
            out_string->CopyString(
                in_string, model->X, model->Y, model->Z, model->Rot);
            OutRails.MergeAdd(out_string, false);
            in_string = in_string->Next;
        } while (in_string);

        model = model->Next;
    }
}

/**
 * Writes one rail trigger node for a rail point: its type and link count, the
 * optional link, alignment padding, position and material.
 *
 * @param pData  Destination for the node, or null to only compute its size.
 * @param point Rail point whose coordinates and material are serialized.
 * @param next_point Optional linked point; controls whether a link is emitted.
 * @param next_node Trigger-node index written for that link.
 * @return Serialized record length in 16-bit words.
 */
Sint32 GenerateRailNode(Sint16 *pData, RailPoint *point, RailPoint *next_point, Sint32 next_node)
{
    enum { MaterialWords = 1 };
    Sint32 num_links = next_point != 0;
    // An optional halfword aligns the position after the last link.
    Sint32 pad = ((Uint32)pData & (sizeof(Sint32) - 1)) != 0;
    pad += num_links;
    pad &= 1;
    Sint32 size = NodeHeaderWords + num_links + pad + PositionWords +
               AngleWords + MaterialWords + LinkEndWords;

    if (!pData)
        return size;

    Sint32 n = NodeHeaderWords;
    pData[0] = RailNode;
    pData[1] = num_links;

    if (num_links)
    {
        pData[n++] = next_node;
    }

    if (pad)
    {
        n++;
    }

    Vector *position = new (pData + n) Vector;
    position->vx = point->Pos.vx;
    position->vy = point->Pos.vy;
    position->vz = point->Pos.vz;
    n += PositionWords;

    pData[n] = 0;
    n++;
    pData[n] = 0;
    n++;
    pData[n] = 0;
    n++;
    pData[n] = point->Material;
    n++;
    pData[n] = -1;

    return size;
}

/**
 * Builds the trigger-file image used to expose generated rails to the trigger
 * system.
 */
void LevelGenerator::FakeTrig(void)
{
    OutRails.CountStrings();
    Sint32 num_rail_points = OutRails.CountPoints();
    Sint32 rail_nodes_size = 0;

    RailString *string = OutRails.StringList;
    for (; string != 0; string = string->Next)
    {
        RailPoint *point = string->PointList;
        Sint32 i;
        for (i = 0; i < string->NumPoints; i++)
        {
            rail_nodes_size += GenerateRailNode(
                0, point, point->Next, 0);
            point = point->Next;
        }
    }

    rail_nodes_size *= sizeof(Sint16);
    NumNodes = num_rail_points + 2;
    enum
    {
        NodeCountWord = 2,
        FileHeaderWords = NodeCountWord + 1,
        TriggerSignature = '_' | ('T' << 8) | ('R' << 16) | ('G' << 24),
        RestartNameWords = sizeof("ack") / sizeof(Sint16),
        RestartBodyWords =
            PositionWords + AngleWords + RestartNameWords + LinkEndWords,
        PadWords = 1,
        FileEndWords = 1
    };
    // The file header uses 32-bit words. Node sizes below count halfwords.
    TrigFile = (Uint16 *)Mem_New(
        rail_nodes_size + NumNodes * sizeof(Sint16 *) +
            FileHeaderWords * sizeof(Sint32) +
            (NodeHeaderWords + PadWords + RestartBodyWords + FileEndWords) *
                sizeof(Sint16),
        BigHeap, 1);
    Sint32 *pTRG = (Sint32 *)TrigFile;

    // The file starts with "_TRG", the version and a 16-bit node count.
    pTRG[0] = TriggerSignature;
    pTRG[1] = 2;
    new (pTRG + NodeCountWord) Uint16(NumNodes);

    OffsetList = (Sint16 **)(pTRG + FileHeaderWords);
    Sint16 *pNode = (Sint16 *)(OffsetList + NumNodes);
    OffsetList[0] = pNode;
    pNode[0] = RestartTriggerNode;
    pNode[1] = 0;
    pNode += NodeHeaderWords;
    Sint32 coordinate = 170;
    if (((Uint32)pNode & (sizeof(Sint32) - 1)) != 0)
    {
        pNode++;
    }

    // Position, three angles, the null-terminated name and the link terminator.
    Vector *position = new (pNode) Vector;
    position->vy = -2000;
    position->vx = coordinate;
    position->vz = coordinate;
    pNode[PositionWords] = 0;
    pNode[PositionWords + 1] = 2048; // Half a turn about the Y axis.
    pNode[PositionWords + 2] = 0;
    char *pNodeName = (char *)&pNode[PositionWords + AngleWords];
    pNodeName[0] = 'a';
    pNodeName[1] = 'c';
    pNodeName[2] = 'k';
    pNodeName[3] = 0;
    pNode[RestartBodyWords - 1] = -1;
    pNode += RestartBodyWords;

    string = OutRails.StringList;
    Sint32 node_count = 1;
    for (; string != 0; string = string->Next)
    {
        RailPoint *point = string->PointList;
        Sint32 i = 0;
        Sint32 first_node = node_count;
        while (i < string->NumPoints)
        {
            OffsetList[node_count] = pNode;

            Sint32 size;
            if ((i < string->NumPoints - 1) || !string->IsLoop)
            {
                node_count++;
                size = GenerateRailNode(
                    pNode, point, point->Next, node_count);
            }
            else
            {
                size = GenerateRailNode(
                    pNode, point, point->Next, first_node);
                node_count++;
            }

            i++;
            point = point->Next;
            pNode += size;
        }
    }

    OffsetList[NumNodes - 1] = pNode;
    *pNode = EndNode;
    NumCheatRestarts = 0;
    NumHorseRestarts = 0;
    RestartNode = 0;
}

/**
 * Updates shared faces on every occupied cell around a model's perimeter.
 *
 * @param das_model  Placed model whose perimeter neighbors are updated.
 * @param on  Whether the shared faces should be exposed.
 */
void LevelGenerator::UnhideFaces(EditorOutModel *das_model, bool on)
{
    if ((das_model->SourceModel->flags & PieceKeepFaces) != 0)
    {
        return;
    }

    Sint32 m0 = das_model->XCell;
    Sint32 m1 = m0 + das_model->WCell;
    Sint32 n0 = das_model->ZCell;
    Sint32 n1 = n0 + das_model->LCell;

    for (Sint32 s = das_model->YCell; s < EditorSlots; s++)
    {
        Sint32 m;
        Sint32 n;

        m = m0 - 1;
        if (m >= 0)
        {
            for (n = n0; n < n1; n++)
            {
                if (OutModelMap[n][m].modelInSlot[s] != 0)
                {
                    OutModelMap[n][m].modelInSlot[s]->UnhideSharedFaces(
                        on, das_model, 0);
                }
            }
        }

        m = m1;
        if (m < EditorSide)
        {
            for (n = n0; n < n1; n++)
            {
                if (OutModelMap[n][m].modelInSlot[s] != 0)
                {
                    OutModelMap[n][m].modelInSlot[s]->UnhideSharedFaces(
                        on, das_model, 2);
                }
            }
        }

        n = n0 - 1;
        if (n >= 0)
        {
            for (m = m0; m < m1; m++)
            {
                if (OutModelMap[n][m].modelInSlot[s] != 0)
                {
                    OutModelMap[n][m].modelInSlot[s]->UnhideSharedFaces(
                        on, das_model, 1);
                }
            }
        }

        n = n1;
        if (n < EditorSide)
        {
            for (m = m0; m < m1; m++)
            {
                if (OutModelMap[n][m].modelInSlot[s] != 0)
                {
                    OutModelMap[n][m].modelInSlot[s]->UnhideSharedFaces(
                        on, das_model, 3);
                }
            }
        }
    }
}

/**
 * Toggles visibility flags on the floor pieces beneath a placed model; only a
 * model above the ground slot whose piece has flag 4 affects the floor.
 *
 * @param das_model  Placed model defining the covered floor cells.
 * @param unhide  Whether to expose instead of hide the floor pieces.
 */
void LevelGenerator::UnhideFloor(EditorOutModel *das_model, bool unhide)
{
    Sint32 slot = das_model->YCell;
    Sint32 z0 = das_model->ZCell;
    Sint32 z1 = z0 + das_model->LCell;
    Sint32 x0 = das_model->XCell;
    Sint32 x1 = x0 + das_model->WCell;

    if (((das_model->SourceModel->flags & PieceHideRaisedFloor) != 0) && (slot != 0))
    {
        for (Sint32 z = z0; z < z1; z++)
        {
            for (Sint32 x = x0; x < x1; x++)
            {
                EditorOutModel *floor = FloorModelMap[z][x].modelInSlot[slot];
                if (floor != 0)
                {
                    if (!unhide)
                    {
                        floor->TargetModel->Flags |= SModel_Hidden;
                        floor->TargetModel->Flags |= SModel_KeepFloorHidden;
                    }
                    else
                    {
                        floor->TargetModel->Flags &= ~SModel_Hidden;
                        floor->TargetModel->Flags &= ~SModel_KeepFloorHidden;
                    }
                }
            }
        }
    }
}

/**
 * Toggle wall visibility bits in the loaded PSX wall list.
 *
 * @param hide Set wall-model hidden flags when true; clear them otherwise.
 */
void LevelGenerator::HideWalls(bool hide)
{
    Sint32 num_models = FirstShellModel + NumShellModels;
    Uint32 *pHeader = PSXRegion[LevelGenerator::OutRegion].pPSX;
    SModel **pModelTable = PSXFile_Models(PSXFile_Items(pHeader), num_models);

    for (Sint32 i = FirstShellModel; i < num_models; i++)
    {
        if (hide)
        {
            pModelTable[i]->Flags |= SModel_Hidden;
        }
        else
        {
            pModelTable[i]->Flags &= ~SModel_Hidden;
        }
    }
}

/**
 * Places a mesh piece into the spatial grid at the given cell coordinates,
 * with one of 4 rotation variants (90° increments). Creates an EditorOutModel
 * from the corresponding EditorInModel and links it to the model list.
 * GridCell::modelIndex stores the selected piece and GridCell::rot stores its
 * quarter-turn rotation for each occupied vertical slot.
 * OutModelMap records the resulting EditorOutModel across every cell and
 * vertical slot covered by its WCell, LCell, and HCell footprint.
 * From the center of the editor grid, increasing columns move along world X
 * and increasing rows move along negative Z. Higher slots move along negative Y.
 * Rotation selects the corresponding EditorInModel width/length and bound
 * offsets before the output model is linked through Next.
 *
 * @param x  Grid X coordinate.
 * @param z  Grid Z coordinate.
 * @param slot  Vertical grid slot.
 * @param rot  Quarter-turn rotation index.
 * @param index  Source-model index to place.
 */

void LevelGenerator::AddModel(Sint32 x, Sint32 z, Sint32 slot, Sint32 rot, Sint32 index)
{
    EditorInModel *in_model;
    EditorOutModel *out_model;
    Sint32 xoff;
    Sint32 zoff;
    Sint32 xworld;
    Sint32 zworld;
    Sint32 yworld;
    LevelGenerator::GridTab[z][x].modelIndex[slot] = index;
    in_model = &SourceModelTab[index];
    LevelGenerator::GridTab[z][x].rot[slot] = rot;

    out_model = new EditorOutModel(in_model, 0);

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
    xworld = (x - HalfEditorSide) * LevelGenerator::GridCellWidth + xoff;
    yworld = -slot * LevelGenerator::GridCellHeight;
    zworld = (HalfEditorSide - z) * LevelGenerator::GridCellWidth - zoff;
    out_model->XCell = x;
    out_model->YCell = slot;
    out_model->ZCell = z;
    out_model->X = xworld;
    out_model->Y = yworld;
    out_model->Z = zworld;
    out_model->Rot = LevelGenerator::GridTab[z][x].rot[slot];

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

/**
 * Flag the output model in a map slot for deletion, and clear the slot and its
 * grid entry.
 *
 * @param x  Grid X coordinate.
 * @param z  Grid Z coordinate.
 * @param slot Vertical occupancy slot to clear.
 */
void LevelGenerator::KillModel(Sint32 x, Sint32 z, Sint32 slot)
{
    OutModelMap[z][x].modelInSlot[slot]->DeleteModelRequest = true;
    OutModelMap[z][x].modelInSlot[slot] = 0;
    LevelGenerator::GridTab[z][x].modelIndex[slot] = -1;
}
