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

/** Files in which a park is saved, the older one with less room for the type of a gap. */
enum { OldParkVersion = 20004, ParkVersion = 20005 };

/** How a park file packs its numbers. Rotations are quarter turns. */
enum {
    SlotCountBits = 3,
    SlotCountMask = (1 << SlotCountBits) - 1,
    RotationBits = 2,
    RotationMask = (1 << RotationBits) - 1,
    GapWidthBits = 4,
    GapWidthMask = (1 << GapWidthBits) - 1
};

/** Width of a square of the park and height of a slot, and a width of zones that nothing uses. */
enum { SquareWidth = 340, SlotHeight = 170, UnusedZoneWidth = 800 };

/** The models of a park get numbers by their squares, a hundred to each row. */
enum { SquareNumbersPerRow = 100 };

/** What a park file has for each square. */
struct SavedCell
{
    Uint8 modelIndex[NUM_CELL_SLOTS];
    /** Slots in use, and two bits for the rotation of each piece. */
    Uint16 rotInfo;
};

/** What the older files have for each gap. */
struct OldSavedGap
{
    Uint8 X[2];
    Uint8 Y[2];
    Uint8 Z[2];
    /** Four bits for each number of squares by which an end is longer. */
    Uint16 Widths;
    /** Two bits for each GapSide, and the type. */
    Uint8 Bits;
    Uint8 Points;
    char Name[26];
};

/** What a park file has for each gap. */
struct SavedGap
{
    Uint8 X[2];
    Uint8 Y[2];
    Uint8 Z[2];
    /** Four bits for each number of squares by which an end is longer. */
    Uint16 Widths;
    /** Two bits for each GapSide, and the type. */
    Uint16 Bits;
    Uint8 Points;
    char Name[25];
};

/** Lists of models that a level is made of. */
enum { PlacedModels, FloorModels, NumModelLists };

/**
 * Walk over the faces of the first models in a PSX file without doing anything
 * with them.  Nothing calls it.  The best guess is that it printed what it found.
 */
void CheckModels(Uint32 *pPSX)
{
    enum { MaxModels = 16, MAX_FACES = 16 };
    Sint32 numItems = PSXFile_ItemCount(pPSX);
    SItem *pItems = PSXFile_Items(pPSX);

    // The loop over the items is empty.
    for (Sint32 i = 0; i < numItems; i++)
    {
    }

    Uint32 *pModelCount = (Uint32 *)(pItems + numItems);
    Sint32 numModels = *pModelCount;
    SModel **ppModels = (SModel **)(pModelCount + 1);
    SModel *pModel = (SModel *)(ppModels + numModels);

    for (Sint32 model = 0; model < numModels && model < MaxModels; model++)
    {
        Sint32 size = ModelFaceOffset(pModel->NumVertices, pModel->NumNormals);
        SFace *pFace = FirstFace(pModel, pModel->NumVertices, pModel->NumNormals);
        for (Sint32 j = 0; j < pModel->NumFaces && j < MAX_FACES; j++)
        {
            Sint32 faceSize = sizeof(SFace);
            if (pFace->Flags & FACEFLAGS_TEXTURED)
            {
                faceSize = sizeof(M3dTexturedFace);
            }
            if ((pFace->Flags & FACEFLAGS_GOURAUDLIT) == FACEFLAGS_GOURAUDLIT)
            {
                faceSize += 2 * sizeof(Uint32);
            }
            if (pFace->Flags & FACEFLAGS_TILED)
            {
                faceSize += sizeof(Uint32);
            }
            size += faceSize;
            pFace = NextFace(pFace, faceSize);
        }
        pModel = (SModel *)((char *)pModel + size);
    }
}

/** Change in brightness of the model with the new gap, from frame to frame. */
enum { HighlightLevelStep = 16 };

/**
 * Start with an empty level.
 *
 * @param game_build  Whether the level is built for play rather than for the
 *                    editor.
 */
LevelGenerator::LevelGenerator(bool game_build)
{
    GameBuild = game_build;
    SourceRegion = NoRegion;
    ShellRegion = NoRegion;
    OutRegion = NoRegion;
    ZoneCellWidth = UnusedZoneWidth;
    FloorTab = 0;
    OutModelMap = 0;
    FloorModelMap = 0;
    SetupMapArrays();

    OutModelList = 0;
    ClearOutModels();
    FloorModelList = 0;
    ClearFloorModels();
    mpGapList = 0;
    ClearGapPieces();
    PungeeList = 0;
    ClearPungees();
    EditorInModel::InitFaceBlocks(true);
    EditorOutModel::Init();

    ResortGrid = true;
    CurrentSortModel = 0;
    MainRestart[0].active = false;
    MainRestart[1].active = false;
    for (Sint32 i = 0; i < MAX_HORSE_RESTARTS; i++)
    {
        HorseRestarts[i].active = false;
    }
    NumHorseRestarts = 0;
    mpBlinkingGap = 0;
    mIsGapToolActive = false;
    mGapBlinkValue = 0;
    mGapBlinkDir = HighlightLevelStep;
}

/** Throw the level and the theme away and free all their memory. */
LevelGenerator::~LevelGenerator()
{
    UnloadModels();
    ClearOutModels();
    ClearFloorModels();
    ClearGapPieces();
    ClearPungees();
    EditorInModel::FreeFaceBlocks();
    EditorOutModel::Cleanup();
    FreeMapArrays();
}

/**
 * Use the memory of the park.
 *
 * @param clear_map  Also empty the park, its gaps and its high scores.
 */
void LevelGenerator::Init(bool clear_map)
{
    GridCell *pCells = GenerateMap[0];
    Sint32 firstCell = 0;
    for (Sint32 i = 0; i < GridSizeZ; i++)
    {
        GenerateMap[i] = &pCells[firstCell];
        firstCell += GridSizeX;
    }
    GridTab = GenerateMap;
    GridCellWidth = SquareWidth;
    GridCellHeight = SlotHeight;
    GapTab = GenerateGapTable;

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

        for (Sint32 i = 0; i < MAX_GAPS; i++)
        {
            GapTab[i].type = GapInfo::Unused;
            sprintf(GapTab[i].name, "Gap %d", i + 1);
            GapTab[i].points = 0;
        }

        for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
        {
            for (Sint32 j = 0; j < 3; j++)
            {
                GCareer.HighScore[CUSTOMLEVEL][i].Name[j] = 'A';
            }
            GCareer.HighScore[CUSTOMLEVEL][i].Skater = 0;
            GCareer.HighScore[CUSTOMLEVEL][i].Score = 0;
        }
    }

    OutRegion = NoRegion;
}

/**
 * Load a theme: its textures, the walls for the size of the park, and its
 * pieces with their rails.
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

    sprintf(ShellFileName, "%s_W%d", file, GridSizeIndex + 1);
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
    TransparentPalForEditor = false;
}

/** Throw the theme away, with everything that was made from it. */
void LevelGenerator::UnloadModels(void)
{
    ClearOutModels();
    ClearFloorModels();
    ClearGapPieces();
    ClearPungees();
    EditorInModel::FreeFaceBlocks();

    for (Sint32 i = 0; i < NumSourceModels; i++)
    {
        SourceModelTab[i].KillModelInfo();
    }

    UnloadSourceFiles();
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

    if (!GameBuild)
    {
        Spool_RemoveLibraryTextures();
    }
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/** Throw the file with the pieces away. */
void LevelGenerator::UnloadSourceFiles(void)
{
    if (SourceRegion != NoRegion)
    {
        Spool_ClearPSX(SourceFileName);
    }
    SourceRegion = NoRegion;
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
    ClearOutModels();
    ClearFloorModels();
    ClearGapPieces();
    ClearPungees();
    EditorOutModel::Cleanup();

    if (newTheme || newSize)
    {
        char name[16];

        FreeMapArrays();
        GridSizeIndex = new_map;
        GenerateThemeNumber = new_theme;
        GridSizeX = GridSizeMap[new_map].X;
        GridSizeZ = GridSizeMap[new_map].Z;
        sprintf(name, "SkEd%d", new_theme + 1);
        LoadModels(name);
        EditorOutModel::Init();
        SetupMapArrays();
        Init(clear_map);
        SetMapTheme(GenerateThemeNumber);
    }
    else
    {
        EditorOutModel::Init();
        Init(clear_map);
    }
    SetupFog(false);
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
    for (Sint32 i = 0; i < MAX_HORSE_RESTARTS; i++)
    {
        HorseRestarts[i].active = false;
    }
    NumHorseRestarts = 0;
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
                if (in_model->mIndex == HorsePiece)
                {
                    HorseRestarts[NumHorseRestarts].active = true;
                    HorseRestarts[NumHorseRestarts].x = i;
                    HorseRestarts[NumHorseRestarts].z = j;
                    HorseRestarts[NumHorseRestarts].y = slot;
                    HorseRestarts[NumHorseRestarts].rot = (out_model->Rot - 1) & RotationMask;
                    NumHorseRestarts++;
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
                    if (possible_add == 0 || possible_add->YCell + possible_add->RealHCell <= model->YCell)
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
                    if (possible_add == 0 || possible_add->YCell + possible_add->RealHCell <= model->YCell)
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
    if (GameBuild)
    {
        return;
    }

    EditorOutModel *model = OutModelList;
    while (model != 0)
    {
        UnhideFloor(model, false);
        model = model->Next;
    }
}

/** Delete the models of the gaps. */
void LevelGenerator::ClearGapPieces(void)
{
    GapPiece *pGap = mpGapList;
    while (pGap)
    {
        pGap->mpModel->mpGapPiece = 0;
        GapPiece *pNext = pGap->mpNext;
        delete pGap;
        pGap = pNext;
    }
    mpGapList = 0;
}

/**
 * Make the two models of each gap.  A gap that has one side only is left out
 * of a level to skate in, and becomes the new gap in the editor.
 */
void LevelGenerator::GenerateGapPieces(void)
{
    ClearGapPieces();
    mpBlinkingGap = 0;

    GapPiece *pLast = 0;
    for (Sint32 i = 0; i < MAX_GAPS; i++)
    {
        if (GapTab[i].type != GapInfo::Unused && (!GameBuild || GapTab[i].type != GapInfo::Incomplete))
        {
            GapPiece *sides[2];

            for (Sint32 j = 0; j < 2; j++)
            {
                Sint32 x = GapTab[i].x[j];
                Sint32 z = GapTab[i].z[j];
                Sint32 y = GapTab[i].y[j];
                EditorOutModel *pModel = OutModelMap[z][x].modelInSlot[y];
                sides[j] = new GapPiece;
                sides[j]->mpModel = pModel;
                pModel->mpGapPiece = sides[j];
                sides[j]->SetDimensions(GapTab[i].side[j], GapTab[i].extendLeft[j], GapTab[i].extendRight[j]);
                sides[j]->mIsStart = j == 0;
                sides[j]->mGapIndex = i;
                bool complete = GapTab[i].type != GapInfo::Incomplete;
                sides[j]->SetState(complete);
                if (!complete)
                {
                    mpBlinkingGap = sides[j];
                }
            }
            for (Sint32 j = 0; j < 2; j++)
            {
                sides[j]->mpOppositeGap = sides[1 - j];
            }
            if (pLast)
            {
                pLast->mpNext = sides[0];
            }
            else
            {
                mpGapList = sides[0];
            }
            sides[0]->mpNext = sides[1];
            pLast = sides[1];
        }
    }
}

/** Delete the areas of the pungee pits. */
void LevelGenerator::ClearPungees(void)
{
    PungeeTrigger *pPungee = PungeeList;
    while (pPungee)
    {
        PungeeTrigger *pNext = pPungee->mpNext;
        delete pPungee;
        pPungee = pNext;
    }
    PungeeList = 0;
}

/** Make an area for each pungee pit in the park. */
void LevelGenerator::GeneratePungees(void)
{
    PungeeTrigger *pLast = 0;

    ClearPungees();
    for (EditorOutModel *pModel = OutModelList; pModel; pModel = pModel->Next)
    {
        if (pModel->SourceModel->mIndex == PungeePiece)
        {
            PungeeTrigger *pPungee = new PungeeTrigger;
            pPungee->mX = (pModel->XCell - (GridSizeX >> 1)) * GridCellWidth;
            pPungee->mZ = ((GridSizeZ >> 1) - pModel->ZCell) * GridCellWidth;
            if (pLast)
            {
                pLast->mpNext = pPungee;
            }
            else
            {
                PungeeList = pPungee;
            }
            pLast = pPungee;
        }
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
        if ((Uint32)pTrick & 3)
        {
            pTrick++;
        }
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
 * Read a park as it is saved: the pieces, the gaps and the high scores.  A
 * buffer without a park gives the present theme and no size.
 */
void LevelGenerator::LoadMapFromBuffer(Uint32 *in_buf, MapInfo *pInfo)
{
    GridCell *pMap = GridTab[0];
    Uint32 *p = in_buf;

    switch (*p++)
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

        SavedGap *pGap = (SavedGap *)pCell;
        for (Sint32 i = 0; i < MAX_GAPS; i++)
        {
            Uint16 widths = pGap->Widths;
            Uint16 bits = pGap->Bits;
            for (Sint32 j = 0; j < 2; j++)
            {
                GapTab[i].x[j] = pGap->X[j];
                GapTab[i].y[j] = pGap->Y[j];
                GapTab[i].z[j] = pGap->Z[j];
                GapTab[i].extendLeft[j] = widths & GapWidthMask;
                widths >>= GapWidthBits;
                GapTab[i].extendRight[j] = widths & GapWidthMask;
                widths >>= GapWidthBits;
                GapTab[i].side[j] = bits & RotationMask;
                bits >>= RotationBits;
            }
            GapTab[i].type = bits;
            GapTab[i].points = pGap->Points;
            sprintf(GapTab[i].name, "%s", pGap->Name);
            pGap++;
        }

        SHighScore *pScore = (SHighScore *)pGap;
        for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
        {
            GCareer.HighScore[CUSTOMLEVEL][i] = *pScore++;
        }
        break;
    }
    case OldParkVersion:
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

        OldSavedGap *pGap = (OldSavedGap *)pCell;
        for (Sint32 i = 0; i < MAX_GAPS; i++)
        {
            Uint16 widths = pGap->Widths;
            Uint8 bits = pGap->Bits;
            for (Sint32 j = 0; j < 2; j++)
            {
                GapTab[i].x[j] = pGap->X[j];
                GapTab[i].y[j] = pGap->Y[j];
                GapTab[i].z[j] = pGap->Z[j];
                GapTab[i].extendLeft[j] = widths & GapWidthMask;
                widths >>= GapWidthBits;
                GapTab[i].extendRight[j] = widths & GapWidthMask;
                widths >>= GapWidthBits;
                GapTab[i].side[j] = bits & RotationMask;
                bits >>= RotationBits;
            }
            GapTab[i].type = bits;
            GapTab[i].points = pGap->Points;
            sprintf(GapTab[i].name, "%s", pGap->Name);
            pGap++;
        }

        SHighScore *pScore = (SHighScore *)pGap;
        for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
        {
            GCareer.HighScore[CUSTOMLEVEL][i] = *pScore++;
        }
        break;
    }
    default: pInfo->theme = GenerateThemeNumber; break;
    }
}

/**
 * Write the park as it is saved: the pieces, the gaps and the high scores.  A
 * gap with one side only is given up.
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
    Sint32 size =
        (numCells * sizeof(SavedCell) + 2 * sizeof(Uint32) + MAX_GAPS * sizeof(SavedGap) + NUMHIGHSCORES * sizeof(SHighScore) + CARD_TRANSFER_SIZE - 1) & -CARD_TRANSFER_SIZE;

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

    SavedGap *pGap = (SavedGap *)pCell;
    for (Sint32 i = 0; i < MAX_GAPS; i++)
    {
        if (GapTab[i].type == GapInfo::Incomplete)
        {
            GapTab[i].type = GapInfo::Unused;
        }

        Uint16 widths = 0;
        Uint16 bits = 0;
        for (Sint32 j = 0; j < 2; j++)
        {
            pGap->X[j] = GapTab[i].x[j];
            pGap->Y[j] = GapTab[i].y[j];
            pGap->Z[j] = GapTab[i].z[j];
            widths |= (((GapTab[i].extendRight[j] & GapWidthMask) << GapWidthBits) + (GapTab[i].extendLeft[j] & GapWidthMask)) << (j * 2 * GapWidthBits);
            bits |= (GapTab[i].side[j] & RotationMask) << (j * RotationBits);
        }
        bits |= GapTab[i].type << (2 * RotationBits);
        pGap->Widths = widths;
        pGap->Bits = bits;
        pGap->Points = GapTab[i].points;
        sprintf(pGap->Name, "%s", GapTab[i].name);
        pGap++;
    }

    SHighScore *pScore = (SHighScore *)pGap;
    for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
    {
        *pScore++ = GCareer.HighScore[CUSTOMLEVEL][i];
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
    if (index == HorsePiece)
    {
        for (Sint32 i = 0; i < MAX_HORSE_RESTARTS; i++)
        {
            if (!HorseRestarts[i].active)
            {
                HorseRestarts[i].active = true;
                HorseRestarts[i].x = x;
                HorseRestarts[i].z = z;
                HorseRestarts[i].y = slot;
                HorseRestarts[i].rot = (rot - 1) & RotationMask;
                NumHorseRestarts++;
                break;
            }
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
    Sint16 xworld = ((-GridSizeX >> 1) + x) * GridCellWidth + xoff;
    Sint16 yworld = -slot * GridCellHeight;
    Sint16 zworld = ((GridSizeZ >> 1) - z) * GridCellWidth - zoff;
    out_model->X = xworld;
    out_model->Y = yworld;
    out_model->Z = zworld;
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

/**
 * Put one side of a gap on a model.  The first side takes an unused gap; the
 * second one completes it, and the gap then lies between the two sides that
 * face each other.
 *
 * @param x  Column of the model.
 * @param y  Slot of the model.
 * @param z  Row of the model.
 * @param gap  Gap to complete, or NoGap to start one.
 * @return Number of the gap, or NoGap if all are used.
 */
Sint32 LevelGenerator::AddGapPiece(Sint32 x, Sint32 y, Sint32 z, Sint32 gap)
{
    bool second = gap != NoGap;
    Sint32 index = gap;

    if (index == NoGap)
    {
        for (index = 0; index < MAX_GAPS; index++)
        {
            if (GapTab[index].type == GapInfo::Unused)
            {
                break;
            }
        }
        if (index == MAX_GAPS)
        {
            return NoGap;
        }
    }

    GapTab[index].type = second ? EditorGapType[0] : GapInfo::Incomplete;
    for (Sint32 i = second; i < 2; i++)
    {
        GapTab[index].x[i] = x;
        GapTab[index].y[i] = y;
        GapTab[index].z[i] = z;
        GapTab[index].extendLeft[i] = 0;
        GapTab[index].extendRight[i] = 0;
    }

    if (second == true)
    {
        Sint32 xDistance = GapTab[index].x[1] - GapTab[index].x[0];
        Sint32 zDistance = GapTab[index].z[1] - GapTab[index].z[0];
        if (abs(xDistance) > abs(zDistance))
        {
            if (xDistance < 0)
            {
                GapTab[index].side[0] = GapAtLowX;
                GapTab[index].side[1] = GapAtHighX;
            }
            else
            {
                GapTab[index].side[0] = GapAtHighX;
                GapTab[index].side[1] = GapAtLowX;
            }
        }
        else
        {
            // Z becomes smaller from row to row.
            if (zDistance < 0)
            {
                GapTab[index].side[0] = GapAtHighZ;
                GapTab[index].side[1] = GapAtLowZ;
            }
            else
            {
                GapTab[index].side[0] = GapAtLowZ;
                GapTab[index].side[1] = GapAtHighZ;
            }
        }
    }
    return index;
}

/** Move one side of a gap to where the gap table has it. */
void LevelGenerator::RebuildGapPiece(Sint32 gap_index, Sint32 gap_half)
{
    for (GapPiece *pGap = mpGapList; pGap; pGap = pGap->mpNext)
    {
        bool isSecond = !pGap->mIsStart;
        if (pGap->mGapIndex == gap_index && isSecond == gap_half)
        {
            pGap->SetDimensions(GapTab[gap_index].side[gap_half], GapTab[gap_index].extendLeft[gap_half], GapTab[gap_index].extendRight[gap_half]);
            pGap->BuildModelPoints();
        }
    }
}

/** Free the gaps that have a side on a model. */
void LevelGenerator::RemoveGapPiece(Sint32 x, Sint32 y, Sint32 z)
{
    for (Sint32 i = 0; i < MAX_GAPS; i++)
    {
        for (Sint32 j = 0; j < 2; j++)
        {
            if (GapTab[i].x[j] == x && GapTab[i].y[j] == y && GapTab[i].z[j] == z)
            {
                GapTab[i].type = GapInfo::Unused;
            }
        }
    }
}

/**
 * Light up the models that have gaps.  The one with the new gap goes from dark
 * to bright and back.
 */
void LevelGenerator::UpdateGapDisplay(bool gap_tool_active)
{
    enum { ModelLevel = 128, MaxLevel = 127 };

    mIsGapToolActive = gap_tool_active;
    for (EditorOutModel *pModel = OutModelList; pModel; pModel = pModel->Next)
    {
        if (pModel->mpGapPiece && mIsGapToolActive)
        {
            pModel->SetHighlight(true, ModelLevel);
        }
        else
        {
            pModel->SetHighlight(false, 0);
        }
    }
    if (mpBlinkingGap && mIsGapToolActive)
    {
        mpBlinkingGap->mpModel->SetHighlight(true, mGapBlinkValue);
        mGapBlinkValue += mGapBlinkDir;
        if (mGapBlinkValue < 0)
        {
            mGapBlinkValue = 0;
            mGapBlinkDir = HighlightLevelStep;
        }
        else if (mGapBlinkValue > MaxLevel)
        {
            mGapBlinkValue = MaxLevel;
            mGapBlinkDir = -HighlightLevelStep;
        }
    }
}

/**
 * Take away the highest model on a square, with its restart and its gaps.  A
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
    if (index == HorsePiece)
    {
        for (Sint32 i = 0; i < MAX_HORSE_RESTARTS; i++)
        {
            if (HorseRestarts[i].active && HorseRestarts[i].x == x0 && HorseRestarts[i].z == z0)
            {
                HorseRestarts[i].active = false;
                NumHorseRestarts--;
                break;
            }
        }
    }
    RemoveGapPiece(x0, slot, z0);

    return true;
}

/**
 * Build a PSX file from the pieces, the floor, the walls, the pungee pits and
 * the gaps, and make it the level.  The header gives the version, the byte
 * offset of the packets and the number of items.  The items come before the
 * number of models, the addresses of the models and the models.  After the zones
 * and an end mark there is one checksum for each model, which is its number
 * counted from 1, and the textures of the pieces and the walls.
 *
 * @param ret_region  Gets the region of the level.
 * @param refresh_models  Make the models of the pieces again.
 * @return The file in memory.
 */
Uint32 *LevelGenerator::CreatePSX(Sint32 *ret_region, bool refresh_models)
{
    enum { MaxUsage = 0xFFFF };
    enum { NumLevelRegions = 20, FileVersion = 0x20004, ColorCount = 256, GrayStep = 0x010101 };
    EditorOutModel *out_model;
    PungeeTrigger *pPungee;
    GapPiece *pGap;
    Sint32 i;

    ProcessGrid();
    ResortGrid = true;
    ResetPool();
    sNumFacesInPark = 0;

    if (OutRegion == NoRegion)
    {
        for (Sint32 i = 0; i < NumLevelRegions; i++)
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
    if (PSXRegion[OutRegion].pColourTable)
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

    if (refresh_models)
    {
        GenerateOutModels();
    }
    RemoveDeletedModels();
    FigureOutNeighbors();
    GenerateFloorModels();
    GenerateGapPieces();
    GeneratePungees();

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

    NumEdModels = 0;
    Sint32 model_data_size = 0;
    for (Sint32 which_list = PlacedModels; which_list < NumModelLists; which_list++)
    {
        out_model = which_list == PlacedModels ? OutModelList : FloorModelList;
        while (out_model != 0)
        {
            NumEdModels++;
            model_data_size += out_model->SetModelDataSize(GameBuild);
            out_model = out_model->Next;
        }
    }

    Uint32 *pShellPSX = PSXRegion[ShellRegion].pPSX;
    NumShellModels = PSXFile_ItemCount(pShellPSX);
    SModel **ppShellModels = PSXFile_Models(pShellPSX, NumShellModels);
    Uint32 *pShellPacket = PSXFile_Packets(pShellPSX);
    Sint32 shell_model_data_size = (char *)pShellPacket - (char *)ppShellModels[0];
    model_data_size += shell_model_data_size;

    NumPungees = 0;
    for (pPungee = PungeeList; pPungee; pPungee = pPungee->mpNext)
    {
        NumPungees++;
        model_data_size += pPungee->GetModelDataSize();
    }
    NumGapModels = 0;
    for (pGap = mpGapList; pGap; pGap = pGap->mpNext)
    {
        NumGapModels++;
        model_data_size += pGap->GetModelDataSize();
    }

    NumOutItems = NumEdModels + NumShellModels + NumGapModels + NumPungees;
    GNumOutModels = NumOutItems;
    GNumEdModels = NumEdModels;
    Sint32 item_table_size = NumOutItems * sizeof(SItem);
    Sint32 model_table_size = NumOutItems * sizeof(SModel *) + sizeof(Uint32);

    Sint32 packet_data_size = CreateZonePacket(0, true, !GameBuild) + sizeof(Uint32);
    Sint32 checksum_size = NumOutItems * sizeof(Uint32);

    Uint32 *pSourceTextures = Spool_SkipPackets(pSourcePSX) + NumSourceModels + 1;
    Uint32 num_ed_textures = pSourceTextures[-1];
    Uint32 *pShellTextures = Spool_SkipPackets(pShellPSX) + NumShellModels + 1;
    Uint32 num_shell_textures = pShellTextures[-1];
    Uint32 num_textures = num_ed_textures + num_shell_textures;
    Sint32 texture_checksum_size = num_textures * sizeof(Uint32) + sizeof(Uint32);

    item_table_size += CFILE_ITEMS * sizeof(Uint32);
    Uint32 *pHeader = (Uint32 *)EditorGlobal_NewBuffer(item_table_size + model_table_size + model_data_size + packet_data_size + checksum_size + texture_checksum_size, 1);

    pHeader[CFILE_VERSION] = FileVersion;
    pHeader[CFILE_PACKETSOFFSET] = item_table_size + model_table_size + model_data_size;
    pHeader[CFILE_NUMITEMS] = NumOutItems;

    SItem *pSourceItem = PSXFile_Items(pSourcePSX);
    SItem *pItem = PSXFile_Items(pHeader);

    i = 0;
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
        Sint32 item_num = NumEdModels + i;
        pItem[item_num] = pShellItems[i];
        pItem[item_num].Model = item_num;
        pItem[item_num].Region = OutRegion;
        pItem[item_num].NextItem = &pItem[item_num + 1];
    }

    i = NumEdModels + NumShellModels;
    for (pPungee = PungeeList; pPungee; pPungee = pPungee->mpNext)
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
        pItem[i].Position.vx = (pPungee->mX + GridCellWidth) * ONE;
        pItem[i].Position.vy = 0;
        pItem[i].Position.vz = (pPungee->mZ - GridCellWidth) * ONE;
        pItem[i].Frame = 0;
        pItem[i].Anim = 0;
        pPungee->mChecksum = i + 1;
        i++;
    }
    // The gaps are a list of their own.
    pItem[NumEdModels + NumShellModels + NumPungees - 1].NextItem = 0;

    i = NumEdModels + NumShellModels + NumPungees;
    for (pGap = mpGapList; pGap; pGap = pGap->mpNext)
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
        pItem[i].Position.vx = 0;
        pItem[i].Position.vy = 0;
        pItem[i].Position.vz = 0;
        pItem[i].Frame = 0;
        pItem[i].Anim = 0;
        // The same link as above once more.
        pItem[i].NextItem = &pItem[i + 1];
        pGap->TargetItem = &pItem[i];
        i++;
    }
    pItem[NumOutItems - 1].NextItem = 0;

    if (mpGapList)
    {
        mpFirstGapItem = &pItem[NumEdModels + NumShellModels + NumPungees];
    }
    else
    {
        mpFirstGapItem = 0;
    }

    SModel **pModelTable = PSXFile_ItemModels(pItem, NumOutItems);
    PSXFile_ModelCount(pModelTable) = NumOutItems;
    char *pModelData = (char *)(pModelTable + NumOutItems);

    i = 0;
    for (Sint32 which_list = PlacedModels; which_list < NumModelLists; which_list++)
    {
        out_model = which_list == PlacedModels ? OutModelList : FloorModelList;
        while (out_model != 0)
        {
            pModelTable[i] = (SModel *)pModelData;
            out_model->CreateModelData(pModelData, GameBuild);
            pModelData += out_model->Size;
            sNumFacesInPark += out_model->NumFaces;
            out_model = out_model->Next;
            i++;
        }
    }

    for (Sint32 i = 0; i < NumShellModels; i++)
    {
        Sint32 model_num = NumEdModels + i;
        Sint32 model_size;

        SModel *pModel = (SModel *)pModelData;
        pModelTable[model_num] = pModel;
        if (i == NumShellModels - 1)
        {
            model_size = (char *)pShellPacket - (char *)ppShellModels[i];
        }
        else
        {
            model_size = (char *)ppShellModels[i + 1] - (char *)ppShellModels[i];
        }
        Mem_Copy(pModelData, ppShellModels[i], model_size);
        sNumFacesInPark += pModel->NumFaces;
        pModelData += model_size;
    }

    i = NumEdModels + NumShellModels;
    for (pPungee = PungeeList; pPungee; pPungee = pPungee->mpNext)
    {
        pModelTable[i] = (SModel *)pModelData;
        pModelData += pPungee->CreateModelData(pModelData);
        i++;
    }

    i = NumEdModels + NumShellModels + NumPungees;
    for (pGap = mpGapList; pGap; pGap = pGap->mpNext)
    {
        pModelTable[i] = (SModel *)pModelData;
        pGap->mChecksum = i + 1;
        pModelData += pGap->CreateModelData(pModelData);
        i++;
    }

    Uint32 *packet = (Uint32 *)pModelData;
    packet[(packet_data_size >> 2) - 1] = PK_END;
    Uint32 *pModelChecksums = packet + (packet_data_size >> 2);
    for (Sint32 i = 0; i < NumOutItems; i++)
    {
        pModelChecksums[i] = i + 1;
    }

    Uint32 *pTexture = pModelChecksums + NumOutItems + 1;
    pTexture[-1] = num_textures;
    for (Sint32 i = 0; i < num_ed_textures; i++)
    {
        pTexture[i] = pSourceTextures[i];
        Texture *texture = (Texture *)pTexture[i];
        if (texture->Usage < MaxUsage)
        {
            texture->Usage++;
        }
    }
    for (Sint32 i = 0; i < num_shell_textures; i++)
    {
        Sint32 num = num_ed_textures + i;
        pTexture[num] = pShellTextures[i];
        Texture *texture = (Texture *)pTexture[num];
        if (texture->Usage < MaxUsage)
        {
            texture->Usage++;
        }
    }

    PSXRegion[OutRegion].pPSX = pHeader;
    PSXRegion[OutRegion].ppModels = pModelTable;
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

    if (GameBuild)
    {
        UnloadSourceFiles();
    }
    CreateZonePacket((Sint32 *)packet, false, !GameBuild);
    M3dZone_SetZone(0, packet + PSXPacket_HeaderWords);

    if (GameBuild)
    {
        CreateRails();
    }
    HideFloorPieces();

    return pHeader;
}

/**
 * Add an item to the zones it touches, and to one more row of them on each of
 * the two sides with the lower numbers.  The zones divide the longer side of
 * the park into twenty parts.
 *
 * @param side  Length of the longer side of the park.
 * @param x  Distance of the item from the corner where the first square is.
 * @param z  Its distance along the rows, which run toward smaller Z.
 * @param width  Size of the item along X.
 * @param length  Size of the item along Z.
 * @param item  Number of the item.
 * @param actual_create  Whether to add it, or only to count.
 * @return Number of the zones.
 */
Sint32 LevelGenerator::SetupZonesForObject(Sint32 side, Sint32 x, Sint32 z, Sint32 width, Sint32 length, Sint32 item, bool actual_create)
{
    Sint32 left = x * ZONE_MAXZONESIZE / side;
    Sint32 right = (x + width) * ZONE_MAXZONESIZE / side;
    Sint32 end = (z + length) * ZONE_MAXZONESIZE / side;
    Sint32 start = z * ZONE_MAXZONESIZE / side;
    Sint32 count = 0;

    Sint32 zx0 = left - 1;
    Sint32 zx1 = right + 1;
    Sint32 zz0 = start - 1;
    Sint32 zz1 = end + 1;

    // The zones count from the opposite end of the park.
    Sint32 zzFirst = zz0;
    zz0 = ZONE_MAXZONESIZE - 1 - zz1;
    zz1 = ZONE_MAXZONESIZE - 1 - zzFirst;

    if (zx0 < 0) zx0 = 0;
    if (zx0 >= ZONE_MAXZONESIZE) zx0 = ZONE_MAXZONESIZE - 1;
    if (zz0 < 0) zz0 = 0;
    if (zz0 >= ZONE_MAXZONESIZE) zz0 = ZONE_MAXZONESIZE - 1;
    if (zx1 < 1) zx1 = 1;
    if (zx1 > ZONE_MAXZONESIZE) zx1 = ZONE_MAXZONESIZE;
    if (zz1 < 1) zz1 = 1;
    if (zz1 > ZONE_MAXZONESIZE) zz1 = ZONE_MAXZONESIZE;

    for (; zx0 < zx1; zx0++)
    {
        for (Sint32 j = zz0; j < zz1; j++)
        {
            if (actual_create)
            {
                ZoneTab[j][zx0].item[ZoneTab[j][zx0].num++] = item;
            }
            count++;
        }
    }
    return count;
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
 * Build the zones of the level, which list the items that can be in each part
 * of the park.  The level is measured first and written afterward.
 *
 * @param at  Where to write the zones.
 * @param just_get_size  Find out their size only.
 * @param fake_zones  Leave all zones empty, as the editor needs none.
 * @return Size of the zones in bytes.
 */
Sint32 LevelGenerator::CreateZonePacket(Sint32 *at, bool just_get_size, bool fake_zones)
{
    enum {
        HeaderWords = sizeof(ZonePacketHeader) / sizeof(Sint32),
        // Each list has a count and an end besides its items.
        FixedCellWords = ZONE_RESERVED_WORDS + 2,
        FixedPacketWords = HeaderWords + ZONE_MAXZONESIZE * ZONE_MAXZONESIZE * FixedCellWords
    };
    bool actual_create = !just_get_size && !fake_zones;

    if (actual_create)
    {
        ZoneTab = (ZoneCell **)Mem_New(ZONE_MAXZONESIZE * sizeof(ZoneCell *), SMALLHEAP, 1);
        ZoneCell *pCells = (ZoneCell *)Mem_New(ZONE_MAXZONESIZE * ZONE_MAXZONESIZE * sizeof(ZoneCell), SMALLHEAP, 1);
        for (Sint32 i = 0; i < ZONE_MAXZONESIZE; i++)
        {
            ZoneTab[i] = pCells;
            pCells += ZONE_MAXZONESIZE;
        }
    }

    Sint32 side = (GridSizeZ < GridSizeX ? GridSizeX : GridSizeZ) * GridCellWidth;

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
            Sint32 x = model->XCell * GridCellWidth;
            Sint32 width = model->WCell * GridCellWidth;
            Sint32 length = model->LCell * GridCellWidth;
            Sint32 z = model->ZCell * GridCellWidth;
            zone_item_count += SetupZonesForObject(side, x, z, width, length, ed_item_index, actual_create);
            ed_item_index++;
            model = model->Next;
        }
    }

    Sint32 x0 = -(GridSizeX >> 1) * GridCellWidth;
    Sint32 x1 = x0 + side;
    Sint32 z1 = (GridSizeZ >> 1) * GridCellWidth;
    Sint32 z0 = z1 - side;

    Uint32 *pShellPSX = PSXRegion[ShellRegion].pPSX;
    SItem *pShellItems = PSXFile_Items(pShellPSX);
    SModel **ppShellModels = PSXFile_Models(pShellPSX, NumShellModels);
    for (Sint32 i = 0; i < NumShellModels; i++)
    {
        Sint32 item_x = pShellItems[i].Position.vx >> FRACBITS;
        Sint16 xmin = Model_Bounds(ppShellModels[i])->xmin;
        Sint16 xmax = Model_Bounds(ppShellModels[i])->xmax;
        Sint32 x = item_x + xmin - x0;
        Sint32 width = xmax - xmin;

        Sint32 item_z = pShellItems[i].Position.vz >> FRACBITS;
        Sint16 zmax = Model_Bounds(ppShellModels[i])->zmax;
        Sint16 zmin = Model_Bounds(ppShellModels[i])->zmin;
        Sint32 z = z1 - (item_z + zmax);
        Sint32 length = zmax - zmin;

        zone_item_count += SetupZonesForObject(side, x, z, width, length, i + ed_item_index, actual_create);
    }

    Sint32 trigger = NumEdModels + NumShellModels;
    for (PungeeTrigger *pPungee = PungeeList; pPungee; pPungee = pPungee->mpNext)
    {
        Sint32 x = pPungee->mX + (GridSizeX >> 1) * GridCellWidth;
        Sint32 z = (GridSizeZ >> 1) * GridCellWidth - pPungee->mZ;
        zone_item_count += SetupZonesForObject(side, x, z, GridCellWidth * 2, GridCellWidth * 2, trigger, actual_create);
        trigger++;
    }

    trigger = NumEdModels + NumShellModels + NumPungees;
    for (GapPiece *pGap = mpGapList; pGap; pGap = pGap->mpNext)
    {
        zone_item_count +=
            SetupZonesForObject(side, pGap->mX0 + (GridSizeX >> 1) * GridCellWidth, (GridSizeZ >> 1) * GridCellWidth - pGap->mZ1, pGap->mW, pGap->mL, trigger++, actual_create);
    }

    if (fake_zones)
    {
        zone_item_count = 0;
    }
    ZoneBytes = zone_item_count * sizeof(Sint32) + FixedPacketWords * sizeof(Sint32);

    if (just_get_size)
    {
        return ZoneBytes;
    }

    ZonePacketHeader *header = (ZonePacketHeader *)at;
    header->type = PK_ZONE;
    header->numBytes = ZoneBytes - PSXPacket_HeaderWords * sizeof(*at);
    header->xMin = x0 * ONE;
    header->zMin = z0 * ONE;
    header->xMax = x1 * ONE;
    header->zMax = z1 * ONE;
    header->width = ZONE_MAXZONESIZE;
    header->height = ZONE_MAXZONESIZE;

    Sint32 index = HeaderWords;
    for (Sint32 zz = 0; zz < ZONE_MAXZONESIZE; zz++)
    {
        for (Sint32 zx = 0; zx < ZONE_MAXZONESIZE; zx++)
        {
            index += ZONE_RESERVED_WORDS;
            if (actual_create)
            {
                at[index++] = ZoneTab[zz][zx].num;
                for (Sint32 i = 0; i < ZoneTab[zz][zx].num; i++)
                {
                    at[index++] = ZoneTab[zz][zx].item[i];
                }
            }
            else
            {
                at[index++] = 0;
            }
            at[index++] = 0;
        }
    }

    if (actual_create)
    {
        Mem_Delete(ZoneTab[0]);
        Mem_Delete(ZoneTab);
    }

    return ZoneBytes;
}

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

    pMerged->StartTime = Vblanks;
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
}

/**
 * Build the trigger file of the level: the restarts, the places for a game of
 * Horse, the rails with a trick object for each model they touch, a trick object
 * for every model, the gaps and the pungee pits.  A player without a restart
 * starts near the middle of the park.  The faces and the rails of the pieces
 * are not needed any more and are thrown away first.
 */
void LevelGenerator::FakeTrig(void)
{
    EditorInModel::FreeFaceBlocks();
    for (Sint32 i = 0; i < NumSourceModels; i++)
    {
        SourceModelTab[i].KillModelInfo();
    }

    FakeNode *pNode;
    FakeNode *pLast = 0;
    bool horsePlaces = false;
    for (Sint32 i = 0; i < MAX_HORSE_RESTARTS; i++)
    {
        if (HorseRestarts[i].active)
        {
            horsePlaces = true;
        }
    }

    // In a game of Horse with its own places, player 1 gets no start in the middle.
    bool noStart = false;
    if (GameBuild && GGame == GAME_HORSE && horsePlaces)
    {
        noStart = MainRestart[0].active == false;
    }
    Db_SkyColor = EditorBackgroundColors[GenerateThemeNumber].Sky[0];

    for (Sint32 player = noStart ? 1 : 0; player < MAX_PLAYER_RESTARTS; player++)
    {
        if (MainRestart[player].active)
        {
            pNode = new FakeRestartNode(
                MainRestart[player].x, MainRestart[player].y, MainRestart[player].z, MainRestart[player].rot, player, FakeRestartNode::NoHorsePlace, Db_SkyColor);
        }
        else
        {
            enum { StartHeight = 5 };
            Sint32 slot = StartHeight;
            Sint32 x = (GridSizeX >> 1) + player * 2;
            Sint32 z = GridSizeZ >> 1;
            for (Sint32 s = NUM_CELL_SLOTS - 1; s >= 0; s--)
            {
                EditorOutModel *pModel = OutModelMap[z][x].modelInSlot[s];
                if (pModel)
                {
                    if (pModel->SourceModel->mIndex == WallPiece || pModel->SourceModel->mIndex == PillarPiece)
                    {
                        slot = pModel->YCell + pModel->RealHCell + 1;
                    }
                    else
                    {
                        slot = pModel->YCell + StartHeight;
                    }
                    break;
                }
            }
            pNode = new FakeRestartNode(x, slot, z, 1, player, FakeRestartNode::NoHorsePlace, Db_SkyColor);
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

    // A mistake of the original: this also counts the start that player 1 does not get, and
    // the links of the rails then lead one node too far.
    Sint32 numRestarts = MAX_PLAYER_RESTARTS;
    for (Sint32 i = 0; i < MAX_HORSE_RESTARTS; i++)
    {
        if (HorseRestarts[i].active)
        {
            pNode = new FakeRestartNode(HorseRestarts[i].x, HorseRestarts[i].y, HorseRestarts[i].z, HorseRestarts[i].rot, 0, i, Db_SkyColor);
            numRestarts++;
            pLast->Next = pNode;
            pLast = pNode;
        }
    }

    FakeRailNode *pRail = 0;
    Sint32 node = numRestarts;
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
    node = numRestarts;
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

    for (GapPiece *pGap = mpGapList; pGap; pGap = pGap->mpNext)
    {
        pNode = new FakeGapNode(pGap->mChecksum, pGap->mpOppositeGap->mChecksum, pGap->mGapIndex + FirstParkGap);
        if (pGap->mIsStart)
        {
            sprintf(GeneratedGapTricks[pGap->mGapIndex].Name, "[%s]", GapTab[pGap->mGapIndex].name);
            GeneratedGapTricks[pGap->mGapIndex].Score = EditorGapPoints[GapTab[pGap->mGapIndex].points];
            GeneratedGapTricks[pGap->mGapIndex].Flags = GapTab[pGap->mGapIndex].type;
        }
        pLast->Next = pNode;
        pLast = pNode;
    }

    for (PungeeTrigger *pPungee = PungeeList; pPungee; pPungee = pPungee->mpNext)
    {
        pNode = new FakeKillNode(0, pPungee->mChecksum);
        pLast->Next = pNode;
        pLast = pNode;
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

    for (Sint32 s = 0; s < NUM_CELL_SLOTS; s++)
    {
        Sint32 n;

        Sint32 m = m0 - 1;
        if (m >= 0)
        {
            for (n = n0; n < n1; n++)
            {
                EditorOutModel *model = OutModelMap[n][m].modelInSlot[s];
                if (model != 0 && model->YCell + model->RealHCell > das_model->YCell)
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
                if (model != 0 && model->YCell + model->RealHCell > das_model->YCell)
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
                if (model != 0 && model->YCell + model->RealHCell > das_model->YCell)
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
                if (model != 0 && model->YCell + model->RealHCell > das_model->YCell)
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
    Uint32 *pHeader = PSXRegion[OutRegion].pPSX;
    SItem *pItem = PSXFile_Items(pHeader);
    SModel **pModelTable = PSXFile_ItemModels(pItem, NumOutItems);
    Sint32 num_models = NumEdModels + NumShellModels;

    for (Sint32 i = NumEdModels; i < num_models; i++)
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

/** Show the two sides of the gap that is on a model, and hide the other gaps. */
void LevelGenerator::HideAllGapsExcept(EditorOutModel *pModel)
{
    for (GapPiece *pGap = mpGapList; pGap; pGap = pGap->mpNext)
    {
        if (pModel && (pGap->mpModel == pModel || pGap->mpOppositeGap->mpModel == pModel))
        {
            pGap->SetVisibility(true);
        }
        else
        {
            pGap->SetVisibility(false);
        }
    }
}

/**
 * Set the colors of the theme and the fog for the size of the park.
 *
 * @param halved  Whether the fog is twice as close, as behind the menus of the editor.
 */
void LevelGenerator::SetupFog(bool halved)
{
    Sint32 editor = GameBuild ? 0 : 1;
    M3d_FadeColour = EditorBackgroundColors[GenerateThemeNumber].Fade[editor];
    Db_SkyColor = EditorBackgroundColors[GenerateThemeNumber].Sky[editor];
    Db_UpdateSky();

    Sint32 mode;
    if (!GameBuild)
    {
        mode = FogSettings::Editor;
    }
    else if (GGame == GAME_GRAFFITI || GGame == GAME_TRICK || GGame == GAME_TAG || GGame == GAME_MULTI_FREE_SKATE)
    {
        mode = FogSettings::TwoPlayers;
    }
    else
    {
        mode = FogSettings::OnePlayer;
    }

    FogMinimum = EditorFogging[GridSizeIndex].Minimum[mode];
    FogRange = EditorFogging[GridSizeIndex].Range[mode];
    if (halved)
    {
        FogMinimum >>= 1;
        FogRange >>= 1;
    }
    M3dInit_SetFoggingParams(DefaultHither, FogMinimum, FogRange);
}

/** The polygon buffer counts as full when fewer bytes than this are left. */
enum { FullBufferMargin = 64 };

/** Bring the fog five percent closer when the polygons do not fit into their buffer. */
void LevelGenerator::AdjustFog(void)
{
    if ((Uint8 *)pPoly > PolyBufferEnd - FullBufferMargin)
    {
        FogMinimum = FogMinimum * 95 / 100;
        M3dInit_SetFoggingParams(DefaultHither, FogMinimum, FogRange);
    }
}

/**
 * Test whether one model can lie behind another for a direction of the camera: it is not
 * wholly nearer to the camera in columns or in rows.
 */
static inline bool IsBehind(EditorOutModel *pModel, EditorOutModel *pOther, Sint32 xDir, Sint32 zDir)
{
    bool behind = true;

    if ((xDir < 0 && pModel->XCell >= pOther->XCell + pOther->WCell) || (xDir > 0 && pOther->XCell >= pModel->XCell + pModel->WCell))
    {
        behind = false;
    }
    if ((zDir < 0 && pModel->ZCell >= pOther->ZCell + pOther->LCell) || (zDir > 0 && pOther->ZCell >= pModel->ZCell + pModel->LCell))
    {
        behind = false;
    }
    return behind;
}

/** Order in which two models are drawn. */
enum { NoOrder, DrawnBefore, DrawnAfter };

/** Say which of two models is drawn first: the one behind, or of two in line the lower one. */
static inline Sint32 CompareModels(EditorOutModel *pModel, EditorOutModel *pOther, Sint32 xDir, Sint32 zDir)
{
    bool behind = IsBehind(pModel, pOther, xDir, zDir);
    bool before = IsBehind(pOther, pModel, xDir, zDir);

    if (!behind && !before)
    {
        return NoOrder;
    }
    if (behind && before)
    {
        Sint32 top = pModel->YCell + pModel->RealHCell;
        Sint32 otherTop = pOther->YCell + pOther->RealHCell;
        if (otherTop < top)
        {
            return DrawnAfter;
        }
        if (top < otherTop)
        {
            return DrawnBefore;
        }
        if (pOther->YCell < pModel->YCell)
        {
            return DrawnAfter;
        }
        return DrawnBefore;
    }
    if (behind)
    {
        return DrawnBefore;
    }
    return DrawnAfter;
}

/** Put a model into the drawing order, before the first one that has to come later. */
void LevelGenerator::AddSortModel(EditorOutModel *pModel)
{
    Sint32 i;
    for (i = 0; i < SortListEnd; i++)
    {
        if (CompareModels(pModel, SortList[i], CameraDirX, CameraDirZ) == DrawnBefore)
        {
            break;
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

/** Return how many faces the park can still get. */
Sint32 LevelGenerator::GetNumFreeFaces(void)
{
    Sint32 numFaces = MAX_FACES - sNumFacesInPark;
    if (numFaces < 0)
    {
        numFaces = 0;
    }
    return numFaces;
}
