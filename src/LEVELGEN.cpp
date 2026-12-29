// LEVELGEN.cpp -- The level generator: turns the editor's piece grid into the
// models, floor, rails, zones and trigger data of a playable level.

#include "TYPES.h"
#include "FACEREMOVAL.h"
#include "M3DZONE.h"
#include "M3DINIT.h"
#include "MODELBOUNDS.h"
#include "PACK.h"
#include "RAIL.h"
#include "SMODEL.h"
#include "SVIEWPORT.h"
#include "LEVELGEN.h"
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "M3DCOLOURSTATE.h"
#include "TRANSPARENTPALFOREDITOR.h"
#include "TRIGSTATE.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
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

#include "SPOOL.h"
#include "MEM.h"
#include "FILEIO.h"

#include "EDITORPIECES.h"
#include "SPOOLENV.h"
#include "ANGLE.h"
#include "DBAPI.h"

/** The park has its middle at the origin. */
enum { HalfEditorSide = EditorSide / 2 };

/** The models of a park get numbers by their squares, a hundred to each row. */
enum { SquareNumbersPerRow = 100 };

/** Squares on each side of the park. */
Sint32 GridSize = EditorSide;

/** Size of a square, height of a slot, region of the built level, and the pieces in the park. */
Sint32 LevelGenerator::GridCellWidth;
Sint32 LevelGenerator::GridCellHeight;
Sint32 LevelGenerator::OutRegion;
GridCell LevelGenerator::GridTab[EditorSide][EditorSide];

/** Width of a square of the park and height of a slot, and a width of zones that nothing uses. */
enum { SquareWidth = 340, SlotHeight = 170, UnusedZoneWidth = 800 };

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
    OutModelList = 0;
    ClearOutModels();
    FloorModelList = 0;
    ClearFloorModels();
    EditorOutModel::Init();
    M3d_FadeColour = DbBlackSky;
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
}

/** Throw away the theme, the models and what they share. */
LevelGenerator::~LevelGenerator()
{
    UnloadModels();
    ClearOutModels();
    ClearFloorModels();
    EditorOutModel::Cleanup();
}

/**
 * Set the size of the squares and empty the park: every square has one slot
 * in use, for the floor, and no piece.  There is no built level yet.
 */
void LevelGenerator::Init(void)
{
    GridCellWidth = SquareWidth;
    GridCellHeight = SlotHeight;

    for (Sint32 j = 0; j < EditorSide; j++)
    {
        for (Sint32 i = 0; i < EditorSide; i++)
        {
            for (Sint32 s = 0; s < NUM_CELL_SLOTS; s++)
            {
                GridTab[j][i].modelIndex[s] = NoGridModel;
                GridTab[j][i].numUsedSlots = 1;
                GridTab[j][i].rot[s] = 0;
            }
        }
    }

    OutRegion = NoRegion;
}

/**
 * Load a theme: the walls from <file>_W, the textures and pieces from <file>,
 * and the rails of the pieces from <file>_T.
 *
 * @param file  Name of the theme's files.
 */
void LevelGenerator::LoadModels(char *file)
{
    if (GameBuild)
    {
        TransparentPalForEditor = true;
    }
    EditorInModel::InitPolyBuf(GameBuild);
    UnloadModels();

    // Nothing uses the number of pieces.
    Sint32 piece = 0;
    while (PieceMap[piece].map[0] != DEAD_PIECE)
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

    ShellRegion = Spool_PSX(ShellFileName, FILE_PSX, 0, BIGHEAP);
    Spool_Sync();

    SourceRegion = Spool_PSX(file, FILE_PSX, 0, BIGHEAP);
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

    for (Sint32 i = 0; i < NumSourceModels; i++)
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

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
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
        for (Sint32 j = 0; j < EditorSide; j++)
        {
            for (Sint32 i = 0; i < EditorSide; i++)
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
        for (Sint32 j = 0; j < EditorSide; j++)
        {
            for (Sint32 i = 0; i < EditorSide; i++)
            {
                if (slot >= GridTab[j][i].numUsedSlots)
                    continue;

                Sint32 piece_num = GridTab[j][i].modelIndex[slot];
                if (piece_num == NoGridModel)
                    continue;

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
                if (GameBuild &&
                    (SourceModelTab[piece_num].flags & PIECEFLAG_NOHIGHFLOOR) != 0 &&
                    slot > 0)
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
        for (Sint32 j = 0; j < EditorSide; j += 2)
        {
            for (Sint32 i = 0; i < EditorSide; i += 2)
            {
                if (FloorTab[j][i].modelIndex[slot] == Floor1X1Piece[slot] &&
                    FloorTab[j][i + 1].modelIndex[slot] == FloorTab[j][i].modelIndex[slot] &&
                    FloorTab[j + 1][i].modelIndex[slot] == FloorTab[j][i + 1].modelIndex[slot] &&
                    FloorTab[j + 1][i + 1].modelIndex[slot] == FloorTab[j + 1][i].modelIndex[slot])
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
        for (Sint32 j = 0; j < EditorSide; j++)
        {
            for (Sint32 i = 0; i < EditorSide; i++)
            {
                if (i < EditorSide - 1 &&
                    FloorTab[j][i].modelIndex[slot] == Floor1X1Piece[slot] &&
                    FloorTab[j][i + 1].modelIndex[slot] == FloorTab[j][i].modelIndex[slot])
                {
                    FloorTab[j][i].modelIndex[slot] = Floor1X2Piece[slot];
                    FloorTab[j][i + 1].modelIndex[slot] = NoGridModel;
                    FloorTab[j][i].rot[slot] = 0;
                }
                else if (j < EditorSide - 1 &&
                         FloorTab[j][i].modelIndex[slot] == Floor1X1Piece[slot] &&
                         FloorTab[j + 1][i].modelIndex[slot] == FloorTab[j][i].modelIndex[slot])
                {
                    FloorTab[j][i].modelIndex[slot] = Floor1X2Piece[slot];
                    FloorTab[j + 1][i].modelIndex[slot] = NoGridModel;
                    FloorTab[j][i].rot[slot] = 3;
                }
            }
        }
    }
}

/** Delete the models of the pieces and empty the map of them. */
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

    for (Sint32 j = 0; j < EditorSide; j++)
    {
        for (Sint32 i = 0; i < EditorSide; i++)
        {
            for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
            {
                OutModelMap[j][i].modelInSlot[slot] = 0;
            }
        }
    }
}

/**
 * Make a model for every piece in the park, placed and turned as GridTab says.
 * OutModelMap gets each one for all squares and slots that it covers.
 */
void LevelGenerator::GenerateOutModels(void)
{
    ClearOutModels();
    EditorOutModel *last_model = 0;

    Sint32 z = (GridCellWidth * EditorSide) >> 1;
    for (Sint32 j = 0; j < EditorSide; j++)
    {
        Sint32 x = (GridCellWidth * -EditorSide) >> 1;
        for (Sint32 i = 0; i < EditorSide; i++)
        {
            Sint32 y = 0;
            for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
            {
                if (GridTab[j][i].modelIndex[slot] == NoGridModel ||
                    slot >= GridTab[j][i].numUsedSlots)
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

/**
 * Delete the models that were taken away, and show all faces of those that
 * asked for it.
 */
void LevelGenerator::RemoveDeletedModels(void)
{
    EditorOutModel *prev = 0;
    EditorOutModel *model = OutModelList;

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
 * List for each model the ones that touch it on two of its sides, each once.
 * Those on the second side start at mFirstEasternNeighbor.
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

        if (z < EditorSide)
        {
            for (; x < model->XCell + model->WCell && x < EditorSide; x++)
            {
                for (Sint32 neighbor_slot = 0; neighbor_slot < NUM_CELL_SLOTS; neighbor_slot++)
                {
                    EditorOutModel *possible_add = OutModelMap[z][x].modelInSlot[neighbor_slot];
                    if (possible_add == 0)
                        continue;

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
        if (x < EditorSide)
        {
            for (; z < model->ZCell + model->LCell && z < EditorSide; z++)
            {
                for (Sint32 neighbor_slot = 0; neighbor_slot < NUM_CELL_SLOTS; neighbor_slot++)
                {
                    EditorOutModel *possible_add = OutModelMap[z][x].modelInSlot[neighbor_slot];
                    if (possible_add == 0)
                        continue;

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

    for (Sint32 j = 0; j < EditorSide; j++)
    {
        for (Sint32 i = 0; i < EditorSide; i++)
        {
            for (Sint32 slot = 0; slot < NUM_CELL_SLOTS; slot++)
            {
                FloorModelMap[j][i].modelInSlot[slot] = 0;
            }
        }
    }

    Sint32 z = (GridCellWidth * EditorSide) >> 1;
    for (Sint32 j = 0; j < EditorSide; j++)
    {
        Sint32 x = (GridCellWidth * -EditorSide) >> 1;
        for (Sint32 i = 0; i < EditorSide; i++)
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
    if (GameBuild)
        return;

    EditorOutModel *model = OutModelList;
    while (model != 0)
    {
        UnhideFloor(model, false);
        model = model->Next;
    }
}

/** Sizes of parts of the trigger nodes, in halfwords. */
enum
{
    PositionWords = sizeof(Vector) / sizeof(Sint16),
    LinkEndWords = 1
};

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
        if ((Uint32)pTrick & 3)
            pTrick++;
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
 * Load a park into GridTab, with its pieces changed to those of the theme.  The
 * highest slot of every square is left empty.
 *
 * @param load_name  Name of the park file.
 */
void LevelGenerator::LoadMap(char *load_name)
{
    char *buf = (char *)Mem_New(FileIO_Open(load_name), BIGHEAP, 1);
    FileIO_Load(buf);
    FileIO_Sync();

    GridCell *in_grid = (GridCell *)buf;
    GridCell *out_grid = GridTab[0];
    for (Sint32 i = 0; i < EditorSide * EditorSide; i++)
    {
        for (Sint32 slot = 0; slot < in_grid[i].numUsedSlots; slot++)
        {
            if (in_grid[i].modelIndex[slot] != NoGridModel)
            {
                in_grid[i].modelIndex[slot] =
                    EditorPieces_TranslatePieceIn(in_grid[i].modelIndex[slot]);
            }
        }

        out_grid[i].modelIndex[0] = in_grid[i].modelIndex[0];
        out_grid[i].modelIndex[1] = in_grid[i].modelIndex[1];
        out_grid[i].modelIndex[2] = in_grid[i].modelIndex[2];
        out_grid[i].modelIndex[3] = in_grid[i].modelIndex[3];
        out_grid[i].modelIndex[4] = NoGridModel;
        out_grid[i].rot[0] = in_grid[i].rot[0];
        out_grid[i].rot[1] = in_grid[i].rot[1];
        out_grid[i].rot[2] = in_grid[i].rot[2];
        out_grid[i].rot[3] = in_grid[i].rot[3];
        out_grid[i].rot[4] = in_grid[i].rot[4];
        out_grid[i].numUsedSlots = in_grid[i].numUsedSlots;
    }

    if (buf != 0)
        Mem_Delete(buf);
}

/**
 * Give the park another theme.  Its pieces become the ones of that theme.
 *
 * @param theme  Number of the theme.
 */
void LevelGenerator::SetMapTheme(Sint32 theme)
{
    GridCell *grid = GridTab[0];
    for (Sint32 i = 0; i < EditorSide * EditorSide; i++)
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
    for (Sint32 i = 0; i < EditorSide * EditorSide; i++)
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
 * Take away the highest model on a square.  A piece that raises the floor stays
 * while others stand on it.  The models around it have to find their hidden
 * faces again.
 *
 * @param xmap  Column of the square.
 * @param zmap  Row of the square.
 * @param no_lower_than  Lowest slot to look at; gets the slot of the model.
 * @param ret_model  Gets the piece that the model was made from.
 * @return Whether a model was taken away.
 */
bool LevelGenerator::RemoveModelFromMap(Sint32 xmap, Sint32 zmap, Sint32 *no_lower_than, EditorInModel **ret_model)
{
    Sint32 slot = NUM_CELL_SLOTS - 1;
    EditorOutModel *model;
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
    if (slot < *no_lower_than)
    {
        return false;
    }

    *no_lower_than = slot;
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

    *ret_model = OutModelMap[z0][x0].modelInSlot[slot]->SourceModel;

    for (Sint32 z = z0; z < z1; z++)
    {
        for (Sint32 x = x0; x < x1; x++)
        {
            for (Sint32 s = 0; s < model->HCell; s++)
            {
                EditorOutModel *mod = OutModelMap[z][x].modelInSlot[slot + s];
                if (mod != 0)
                {
                    KillModel(x, z, slot + s);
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
                // A mistake of the original: at the edge of the park this looks outside the
                // map before the test.
                EditorOutModel *mod = OutModelMap[z][x].modelInSlot[s];
                if (mod != 0 && x >= 0 && x < EditorSide &&
                    z >= 0 && z < EditorSide)
                {
                    mod->FaceRemovalRequest = EditorOutModel::CompareAllFaces;
                    mod->RestoreFacesRequest = true;
                }
            }
        }
    }

    return true;
}

/** Lists of models that a level is made of. */
enum { PlacedModels, FloorModels, NumModelLists };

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

    Uint32 *pHeader = (Uint32 *)Mem_New(
        header_size + item_table_size + model_table_size + model_data_size + packet_data_size +
            num_models * sizeof(Uint32) + texture_checksum_size,
        BIGHEAP, 1);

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

    // A mistake of the original: nothing fills in the checksums of the models.
    Uint32 *pModelChecksums = packet + (packet_data_size >> 2);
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

    // Every brightness has the same red, green and blue.
    if (PSXRegion[OutRegion].pColourTable != 0)
    {
        Mem_Delete(PSXRegion[OutRegion].pColourTable);
    }
    PSXRegion[OutRegion].pColourTable = (Uint32 *)Mem_New(ColorCount * sizeof(Uint32), BIGHEAP, 1);
    for (Sint32 i = 0; i < ColorCount; i++)
    {
        PSXRegion[OutRegion].pColourTable[i] = i * GrayStep;
    }
    pColourTable = PSXRegion[OutRegion].pColourTable;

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
    enum
    {
        HeaderWords = 7,
        // Each list has a count and an end besides its items.
        FixedCellWords = ZONE_RESERVED_WORDS + 2,
        FixedPacketWords = HeaderWords + ZONE_MAXZONESIZE * ZONE_MAXZONESIZE * FixedCellWords
    };
    bool actual_create = false;
    if (at)
        actual_create = true;

    if (actual_create)
    {
        ZoneTab = (ZoneCell **)Mem_New(ZONE_MAXZONESIZE * sizeof(ZoneCell *), BIGHEAP, 1);
        for (Sint32 i = 0; i < ZONE_MAXZONESIZE; i++)
        {
            ZoneTab[i] = (ZoneCell *)Mem_New(ZONE_MAXZONESIZE * sizeof(ZoneCell), BIGHEAP, 1);
        }
    }

    Sint32 zone_length = (GridCellWidth * EditorSide) / ZONE_MAXZONESIZE;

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
            Sint32 ix0 = model->XCell;
            Sint32 ix1 = ix0 + model->WCell;
            Sint32 iz0 = model->ZCell;
            Sint32 iz1 = iz0 + model->LCell;

            // Z becomes smaller from row to row, so the ends change places.  On
            // that side the item goes into two more rows of zones.
            ix0 = ix0 * GridCellWidth / zone_length;
            Sint32 zz1 = ZONE_MAXZONESIZE - iz0 * GridCellWidth / zone_length;
            ix1 = (ix1 * GridCellWidth + zone_length - 1) / zone_length;
            Sint32 zz0 = ZONE_MAXZONESIZE - 2 - (iz1 * GridCellWidth + zone_length - 1) / zone_length;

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

    // X and Z both start half a side of the park before the middle.
    Uint32 *pShellPSX = PSXRegion[ShellRegion].pPSX;
    SItem *pShellItems = PSXFile_Items(pShellPSX);
    SModel **ppShellModels = PSXFile_Models(pShellPSX, NumShellModels);
    Sint32 start_x = -(GridCellWidth * HalfEditorSide);
    for (Sint32 i = 0; i < NumShellModels; i++)
    {
        Sint32 x0 = (pShellItems[i].Position.vx >> FRACBITS) + Model_Bounds(ppShellModels[i])->xmin - start_x;
        Sint32 x1 = (pShellItems[i].Position.vx >> FRACBITS) + Model_Bounds(ppShellModels[i])->xmax - start_x;
        Sint32 z0 = (pShellItems[i].Position.vz >> FRACBITS) + Model_Bounds(ppShellModels[i])->zmin - start_x;
        Sint32 z1 = (pShellItems[i].Position.vz >> FRACBITS) + Model_Bounds(ppShellModels[i])->zmax - start_x;

        Sint32 zx0 = x0 / zone_length;
        if (zx0 < 0) zx0 = 0;
        if (zx0 >= ZONE_MAXZONESIZE) zx0 = ZONE_MAXZONESIZE - 1;

        Sint32 zx1 = x1 / zone_length;
        if (zx1 < 0) zx1 = 0;
        if (zx1 >= ZONE_MAXZONESIZE) zx1 = ZONE_MAXZONESIZE - 1;

        Sint32 zz0 = z0 / zone_length;
        if (zz0 < 0) zz0 = 0;
        if (zz0 >= ZONE_MAXZONESIZE) zz0 = ZONE_MAXZONESIZE - 1;

        Sint32 zz1 = z1 / zone_length;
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
    at[2] = -(GridCellWidth * HalfEditorSide) * ONE;
    at[3] = -(GridCellWidth * HalfEditorSide) * ONE;
    at[4] = GridCellWidth * HalfEditorSide * ONE;
    at[5] = GridCellWidth * HalfEditorSide * ONE;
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

    for (Sint32 i = 0; i < ZONE_MAXZONESIZE; i++)
    {
        Mem_Delete(ZoneTab[i]);
    }
    Mem_Delete(ZoneTab);

    return ZoneBytes;
}

/** Collect the rails of all pieces in the park and join those that meet. */
void LevelGenerator::CreateRails(void)
{
    OutRails.Clear();
    EditorOutModel *model = OutModelList;
    while (model)
    {
        EditorInModel *in_model = model->SourceModel;
        RailString *in_string = in_model->railInfo->StringList;

        // The loop below would skip a piece without rails by itself.
        if (!in_string)
        {
            model = model->Next;
            continue;
        }

        while (in_string)
        {
            RailString *out_string = new RailString;
            out_string->CopyString(in_string, model->X, model->Y, model->Z, model->Rot);
            OutRails.MergeAdd(out_string, false);
            in_string = in_string->Next;
        }
        model = model->Next;
    }
}

/**
 * Write the trigger node of one point of a rail: its type and number of links,
 * the link if there is one, the position, the angles and the material.
 *
 * @param pData  Where to write the node, or null to find out its size only.
 * @param point  The point.
 * @param next_point  The point after it; there is a link only if there is one.
 * @param next_node  Number of the node to link to.
 * @return Size of the node in halfwords.
 */
Sint32 GenerateRailNode(Sint16 *pData, RailPoint *point, RailPoint *next_point, Sint32 next_node)
{
    enum { MaterialWords = 1 };
    Sint32 num_links = next_point ? 1 : 0;
    // The position starts at a whole word.
    Sint32 pad = (Uint32)pData & 3 ? 1 : 0;
    pad += num_links;
    pad &= 1;
    Sint32 size = NodeHeaderWords + num_links + pad + PositionWords +
               AngleWords + MaterialWords + LinkEndWords;

    if (!pData)
        return size;

    Sint32 n = NodeHeaderWords;
    pData[0] = RAILPOINT;
    pData[1] = num_links;

    if (num_links)
    {
        pData[n++] = next_node;
    }

    if (pad)
    {
        n++;
    }

    ((Sint32 *)&pData[n])[0] = point->Pos.vx;
    ((Sint32 *)&pData[n])[1] = point->Pos.vy;
    ((Sint32 *)&pData[n])[2] = point->Pos.vz;
    n += PositionWords;

    pData[n++] = 0;
    pData[n++] = 0;
    pData[n++] = 0;
    pData[n++] = point->Material;
    pData[n] = -1;

    return size;
}

/**
 * Build the trigger file of the level: a restart in the middle of the park, a
 * node for every point of the rails, and the end.
 */
void LevelGenerator::FakeTrig(void)
{
    enum
    {
        NodeCountWord = 2,
        FileHeaderWords = NodeCountWord + 1,
        RestartNameWords = sizeof("ack") / sizeof(Sint16),
        RestartBodyWords = PositionWords + AngleWords + RestartNameWords + LinkEndWords,
        PadWords = 1,
        FileEndWords = 1
    };
    // The skaters start above a square next to the middle of the park.
    enum { StartX = SquareWidth / 2, StartY = -2000, StartZ = SquareWidth / 2 };
    // The first two words of a trigger file.
    enum
    {
        TRIGGERFILESIGNATURE = '_' | ('T' << 8) | ('R' << 16) | ('G' << 24),
        TRIGGERFILEVERSION = 2
    };

    // Nothing uses the number of strings.
    OutRails.CountStrings();
    Sint32 num_rail_points = OutRails.CountPoints();
    Sint32 rail_nodes_size = 0;

    RailString *string = OutRails.StringList;
    while (string != 0)
    {
        RailPoint *point = string->PointList;
        for (Sint32 i = 0; i < string->NumPoints; i++)
        {
            rail_nodes_size += GenerateRailNode(0, point, point->Next, 0);
            point = point->Next;
        }
        string = string->Next;
    }

    rail_nodes_size *= sizeof(Sint16);
    NumNodes = num_rail_points + 2;
    TrigFile = (Uint16 *)Mem_New(
        rail_nodes_size + NumNodes * sizeof(Sint16 *) + FileHeaderWords * sizeof(Sint32) +
            (NodeHeaderWords + PadWords + RestartBodyWords + FileEndWords) * sizeof(Sint16),
        BIGHEAP, 1);
    Uint32 *pTRG = (Uint32 *)TrigFile;
    pTRG[0] = TRIGGERFILESIGNATURE;
    pTRG[1] = TRIGGERFILEVERSION;
    *(Uint16 *)&pTRG[NodeCountWord] = NumNodes;
    OffsetList = (Sint16 **)(pTRG + FileHeaderWords);

    Sint16 *pNode = (Sint16 *)(OffsetList + NumNodes);
    OffsetList[0] = pNode;
    pNode[0] = RESTART;
    pNode[1] = 0;
    pNode += NodeHeaderWords;
    if ((Uint32)pNode & 3)
    {
        pNode++;
    }
    ((Sint32 *)pNode)[0] = StartX;
    ((Sint32 *)pNode)[1] = StartY;
    ((Sint32 *)pNode)[2] = StartZ;
    pNode[PositionWords] = 0;
    pNode[PositionWords + 1] = HalfTurn;
    pNode[PositionWords + 2] = 0;
    char *pNodeName = (char *)&pNode[PositionWords + AngleWords];
    pNodeName[0] = 'a';
    pNodeName[1] = 'c';
    pNodeName[2] = 'k';
    pNodeName[3] = 0;
    pNode[RestartBodyWords - 1] = -1;
    pNode += RestartBodyWords;

    Sint32 node_count = 1;
    string = OutRails.StringList;
    while (string != 0)
    {
        RailPoint *point = string->PointList;
        Sint32 first_node = node_count;
        for (Sint32 i = 0; i < string->NumPoints; i++)
        {
            OffsetList[node_count] = pNode;

            Sint32 size;
            if (i < string->NumPoints - 1 || !string->IsLoop)
            {
                node_count++;
                size = GenerateRailNode(pNode, point, point->Next, node_count);
            }
            else
            {
                size = GenerateRailNode(pNode, point, point->Next, first_node);
                node_count++;
            }
            point = point->Next;
            pNode += size;
        }
        string = string->Next;
    }

    OffsetList[NumNodes - 1] = pNode;
    *pNode = TERMINATOR;
    NumCheatRestarts = 0;
    NumHorseRestarts = 0;
    RestartNode = 0;
}

/**
 * Show or hide the faces that the models around a model share with it, in its
 * slot and all higher ones.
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
                        on, das_model, SideLowX);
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
                        on, das_model, SideHighX);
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
                        on, das_model, SideLowZ);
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
                        on, das_model, SideHighZ);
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
        return;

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

/**
 * Put a piece into the park and make a model for it, which is entered for all
 * squares and slots that it covers.
 *
 * @param x  Column of its first square.
 * @param z  Row of its first square.
 * @param slot  Lowest slot.
 * @param rot  Quarter turns.
 * @param index  Number of the piece.
 */
void LevelGenerator::AddModel(Sint32 x, Sint32 z, Sint32 slot, Sint32 rot, Sint32 index)
{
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
    Sint32 xworld = (x - HalfEditorSide) * GridCellWidth + xoff;
    Sint32 zworld = (HalfEditorSide - z) * GridCellWidth - zoff;
    Sint32 yworld = -slot * GridCellHeight;
    out_model->XCell = x;
    out_model->YCell = slot;
    out_model->ZCell = z;
    out_model->X = xworld;
    out_model->Y = yworld;
    out_model->Z = zworld;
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

/**
 * Take the model in a slot out of the park. It is deleted when the level is
 * built the next time.
 *
 * @param x  Column of the square.
 * @param z  Row of the square.
 * @param slot  Slot to empty.
 */
void LevelGenerator::KillModel(Sint32 x, Sint32 z, Sint32 slot)
{
    OutModelMap[z][x].modelInSlot[slot]->DeleteModelRequest = true;
    OutModelMap[z][x].modelInSlot[slot] = 0;
    GridTab[z][x].modelIndex[slot] = NoGridModel;
}
