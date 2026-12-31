// EDITORPIECES.cpp -- Level-editor piece tables (piece metadata, categories,
// save-file order and pool edge links) and the per-theme piece mapping.

#include "TYPES.h"
#include "EDITORPIECES.h"
#include "DBAPI.h"
#include "LEVELGEN.h"
#include "M3DFACE.h"
#include "EDITORGLOBAL.h"
#include "EDITOROUTMODEL.h"

/** Sizes and masks of the tables. */
enum {
    EditorPoolLinkCount = 6,
    EditorSaveMapCount = 207,
    EditorPoolSideCount = 4,
    EditorPoolSideMask = EditorPoolSideCount - 1,
    EditorLinkNibbleBits = 4,
    EditorLinkNibbleMask = 0xF
};

/** Ends the list of pieces in SaveMap. */
enum { END_TAG = 0xFE };

/** Edge links of one pool piece, one per side before rotation. */
struct PoolLinks
{
    Uint8 piece;
    Uint8 link[EditorPoolSideCount];
};

Sint32 MapBasePieceToTheme(Sint32 piece, Sint32 theme);

/**
 * Pieces of the first theme that the program itself uses. The floors on the
 * ground differ from those above it.
 */
enum {
    BaseGround1X1 = 21,
    BaseGround1X2 = 23,
    BaseRiser = 34,
    BasePillar = 35,
    BaseRaised1X1 = 36,
    BaseRaised2X2 = 42,
    BaseRaised1X2 = 43,
    BasePungeePit = 84,
    BasePlayer1Start = 114,
    BasePlayer2Start = 115,
    BaseHorseStart = 116,
    BaseGround2X2 = 118,
    BaseWall = 133,
    BaseGap = 148
};

/** Index that stands for a piece that is not in a table. */
enum { PieceNotFound = -1 };

/** A piece that is the same in all four themes. */
#define EDITOR_PIECE(piece, display_name, piece_flags) {{piece, piece, piece, piece}, display_name, piece_flags}

/**
 * Editor-piece metadata: each piece's identifier in the four themes, display
 * name and flags.  Every entry uses the same identifier in all four themes.
 */
EditorPiece PieceMap[EditorPieceCount] = {
    EDITOR_PIECE(BaseGround2X2, "pillar", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseRaised1X2, "beat up car", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(BaseGround1X1, "crate", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseGround1X2, "trashcan", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseRaised2X2, "table", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(BaseRaised1X1, "sawhorse", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(BasePlayer1Start, "Player 1 start point", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_GAMEINVISIBLE),
    EDITOR_PIECE(BasePlayer2Start, "Player 2 start point", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_GAMEINVISIBLE),
    EDITOR_PIECE(BaseHorseStart, "Horse start point", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_GAMEINVISIBLE),
    EDITOR_PIECE(BaseGap, "Gap creation piece", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_GAMEINVISIBLE),
    EDITOR_PIECE(72, "low quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(71, "low double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(BaseRiser, "low single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(73, "medium quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(74, "medium double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(75, "medium single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(76, "high quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(77, "high double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(78, "high single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(5, "low quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(2, "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(17, "low corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(18, "low outside corner", 0),
    EDITOR_PIECE(145, "low single low side rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(143, "low single high side rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(139, "low single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(141, "low single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(138, "low rollin", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(4, "high quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(1, "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(0, "high corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(3, "high outside corner", 0),
    EDITOR_PIECE(99, "low to high", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(6, "high to low", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(7, "low spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(8, "low hump", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(106, "low quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(103, "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(109, "low corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(110, "low outside corner", 0),
    EDITOR_PIECE(146, "low single low side rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(144, "low single high side rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(140, "low single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(142, "low single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(111, "low rollin wood", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(105, "high quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(102, "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(101, "high corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(104, "high outside corner", 0),
    EDITOR_PIECE(112, "low to high", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(107, "high to low", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(108, "low spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(100, "low hump", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(26, "low quad", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(44, "low single", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(41, "low angle", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(28, "low corner", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(49, "low junction", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(126, "low double slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(127, "high double slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(128, "low single slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(125, "high single slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(61, "high quad", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(64, "high single", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(63, "high angle", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(62, "high corner", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(60, "high junction", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(130, "low double slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(131, "high double slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(132, "low single slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(129, "high single slope", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(45, "low quad", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(46, "low single", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(79, "low angle", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(81, "low corner", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(65, "high quad", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(66, "high single", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(80, "high angle", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(82, "high corner", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(30, "low double", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(29, "low single", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(31, "medium double", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(32, "medium single", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(16, "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(56, "low single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(67, "low single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(12, "low single corner", 0),
    EDITOR_PIECE(9, "low double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(58, "low double low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(69, "low double high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(14, "low double corner", 0),
    EDITOR_PIECE(11, "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(57, "high single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(68, "high single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(13, "high single corner", 0),
    EDITOR_PIECE(10, "high double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(59, "high double low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(70, "high double high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(15, "high double corner", 0),
    EDITOR_PIECE(51, "Double set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(52, "double set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(86, "double set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(53, "double set corner", 0),
    EDITOR_PIECE(55, "double set inside corner", 0),
    EDITOR_PIECE(149, "double set high inside corner", 0),
    EDITOR_PIECE(47, "quad set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(48, "quad set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(85, "quad set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(50, "quad set corner", 0),
    EDITOR_PIECE(54, "quad set inside corner", 0),
    EDITOR_PIECE(150, "quad set high inside corner", 0),
    EDITOR_PIECE(83, "bowl", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(98, "pool", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_LARGEPIECE),
    EDITOR_PIECE(117, "clover pool", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_LARGEPIECE),
    EDITOR_PIECE(89, "side", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(91, "corner", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(92, "outside corner", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(90, "floor", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(BasePungeePit, "pungee pit", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(24, "small", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(20, "large", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(25, "octagonal", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(113, "long oct", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(27, "spine box", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(134, "Wall box", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(147, "Taxi", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(33, "Pyramid hip", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(22, "small kicker", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(19, "large kicker", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(87, "park bench", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(88, "angle park bench", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(94, "bench", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(96, "angle bench", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(93, "lunch table", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(95, "angle lunch table", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(97, "slope lunch table", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(121, "med sign 1", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(119, "med sign 2", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(120, "med sign 3", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(122, "large sign 1", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(123, "large sign 2", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(124, "large sign 3", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(40, "Neversoft", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(37, "Alt Floor 1", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(39, "Alt Floor 2", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(38, "Alt Floor 3", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(135, "Planter", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(136, "Small planter", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(137, "Tree", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseWall, "Wall piece", 0),
    EDITOR_PIECE(BasePillar, "Pillar", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(DEAD_PIECE, "", 0),
};

/**
 * What the sides of each pool piece look like, as two halves of a byte. Two
 * sides fit when each half of one equals the other half of the other, and zero
 * fits everything. The sides are in the order of EPoolSide: right, up, left, down.
 */
PoolLinks PoolLinkMap[EditorPoolLinkCount] = {
    {89, {0x21, 0x00, 0x12, 0x33}},
    {91, {0x00, 0x00, 0x12, 0x21}},
    {92, {0x33, 0x21, 0x12, 0x33}},
    {90, {0x33, 0x33, 0x33, 0x33}},
    {BasePungeePit, {0x44, 0x44, 0x44, 0x44}},
    {DEAD_PIECE, {0x00, 0x00, 0x00, 0x00}},
};

/**
 * Editor categories in menu order: the category's first piece (a theme-zero
 * identifier), its name, and the piece last selected in it.
 */
EditorCategory CategoryMap[EditorCategoryCount] = {
    {BasePlayer1Start, "Starts", 0},
    {BaseGap, "Gap", 0},
    {72, "Risers", 0},
    {5, "Quarter pipes", 0},
    {106, "Quarter pipes 2", 0},
    {26, "Rails", 0},
    {45, "Offset Rails", 0},
    {30, "Low Walls", 0},
    {16, "Slopes", 0},
    {51, "Stairs", 0},
    {83, "Pools", 0},
    {24, "Funboxes", 0},
    {22, "Kickers", 0},
    {87, "Benches", 0},
    {121, "Signs", 0},
    {40, "Floor", 0},
    {135, "Foliage", 0},
    {BaseWall, "Misc", 0},
    {DEAD_PIECE, "", 0},
};

// clang-format off
/**
 * Save-file piece order: the piece stored at each save index.  Pieces that
 * are gone leave their slots unused.
 */
Uint8 SaveMap[EditorSaveMapCount] = {
    DEAD_PIECE, DEAD_PIECE, 0, 3, 19, DEAD_PIECE, 20, DEAD_PIECE, 22, DEAD_PIECE, DEAD_PIECE, DEAD_PIECE, 24, 25, 26,
    4, 5, 6, 7, 8, DEAD_PIECE, 99, 9, 10, 11, 13, 15, 16, 27, 28, 29, 30, 31, 32, 133, DEAD_PIECE, 33,
    DEAD_PIECE, 147, 138, DEAD_PIECE, 17, 18, 34, 41, 2, 1, 37, 40, 39, DEAD_PIECE, 38, 103, DEAD_PIECE,
    106, 109, 110, 107, 102, DEAD_PIECE, 105, 101, 104, 112, 108, 100, DEAD_PIECE, 111, DEAD_PIECE,
    DEAD_PIECE, 44, DEAD_PIECE, 46, DEAD_PIECE, 45, 51, DEAD_PIECE, 47, 52, DEAD_PIECE, 48, 49, 53, DEAD_PIECE,
    50, 55, DEAD_PIECE, 54, 83, 56, 58, 57, 59, 64, DEAD_PIECE, 61, 62, 63, 60, 66, DEAD_PIECE, 65, 67,
    69, 68, 70, DEAD_PIECE, DEAD_PIECE, 79, 80, 81, 82, 84, 89, 91, 92, 90, 85, DEAD_PIECE, 86, 93, 87,
    94, 88, 96, 95, 97, 71, 72, 75, 74, 73, 78, 77, 76, DEAD_PIECE, 98, DEAD_PIECE, DEAD_PIECE, DEAD_PIECE,
    DEAD_PIECE, 113, DEAD_PIECE, DEAD_PIECE, 114, 115, 116, 117, DEAD_PIECE, 19, DEAD_PIECE, DEAD_PIECE, DEAD_PIECE,
    DEAD_PIECE, DEAD_PIECE, DEAD_PIECE, 121, 119, 120, 122, 123, 124, 126, 128, 125, 127, 130, 132, 129,
    131, 35, 12, 14, 148, 134, 135, DEAD_PIECE, 136, DEAD_PIECE, 137, 139, DEAD_PIECE, DEAD_PIECE, 141,
    DEAD_PIECE, DEAD_PIECE, 143, DEAD_PIECE, DEAD_PIECE, 145, DEAD_PIECE, DEAD_PIECE, DEAD_PIECE, DEAD_PIECE, 140, 142,
    DEAD_PIECE, DEAD_PIECE, 144, DEAD_PIECE, DEAD_PIECE, 146, DEAD_PIECE, DEAD_PIECE, 149, 150,
    END_TAG,
};
// clang-format on

#undef EDITOR_PIECE

/**
 * Lights over a park: the number of lights, how much they change the colors in
 * percent, their intensity and falloff, then x and z of each in squares. Each theme
 * has five rows, one for each size of park in the order of EParkSize.
 */
ParkLights TheLightInfo[EditorThemeCount * NUM_PARK_SIZES] = {
    {4, 30, 0x12C000, 11, {{4, 4}, {12, 4}, {4, 12}, {12, 12}}},
    {4, 30, 0x12C000, 11, {{6, 6}, {18, 6}, {6, 18}, {18, 18}}},
    {4, 30, 0x12C000, 11, {{6, 6}, {24, 6}, {6, 24}, {24, 24}}},
    {6, 30, 0x12C000, 11, {{4, 5}, {26, 5}, {4, 13}, {26, 13}, {11, 6}, {11, 12}}},
    {6, 30, 0x12C000, 11, {{1, 3}, {9, 3}, {26, 3}, {34, 3}, {48, 3}, {56, 3}}},
    {3, 30, 0x89800, 12, {{5, 6}, {5, 10}, {8, 8}}},
    {6, 30, 0x7D000, 12, {{5, 4}, {5, 12}, {5, 20}, {19, 8}, {19, 12}, {19, 16}}},
    {7, 30, 0xBB800, 12, {{8, 5}, {22, 8}, {8, 13}, {22, 23}, {8, 19}, {8, 27}, {22, 15}}},
    {8, 40, 0x3E800, 10, {{6, 5}, {24, 5}, {6, 13}, {24, 13}, {11, 4}, {15, 4}, {21, 4}, {14, 14}}},
    {4, 30, 0x10DFEC, 13, {{8, 3}, {23, 3}, {38, 3}, {53, 3}}},
    {1, 40, 0x151800, 13, {{8, 8}}},
    {4, 40, 0x151800, 13, {{6, 6}, {18, 6}, {6, 18}, {18, 18}}},
    {4, 40, 0x151800, 13, {{8, 8}, {22, 8}, {8, 22}, {22, 22}}},
    {4, 40, 0x151800, 13, {{6, 5}, {24, 5}, {6, 13}, {24, 13}}},
    {4, 40, 0x151800, 13, {{6, 3}, {19, 3}, {42, 3}, {54, 3}}},
    {6, 60, 0x83400, 10, {{8, 14}, {2, 0}, {8, 4}, {14, 0}, {2, 8}, {14, 8}}},
    {5, 50, 0x1AF400, 11, {{6, 0}, {18, 6}, {24, 10}, {18, 20}, {4, 20}}},
    {5, 50, 0x1AF400, 11, {{6, 6}, {24, 6}, {6, 24}, {24, 24}, {12, 12}}},
    {5, 50, 0x1AF400, 11, {{5, 4}, {25, 4}, {5, 14}, {25, 14}, {15, 7}}},
    {4, 60, 0x8FC00, 9, {{10, 3}, {20, 3}, {40, 3}, {50, 3}}},
};

/**
 * What six kinds of ground of the pieces become: a row for each of the numbers 1, 4,
 * 8, 6, 5 and 14, a column for each theme in the order of EEditorTheme. In the pieces
 * these numbers only stand for a material of the theme, not for tiles, asphalt and so on.
 */
Uint8 EditorSwapTerrain[][EditorThemeCount] = {
    {ConcreteTerrain, MetalTerrain, WoodTerrain, ConcreteTerrain},
    {WoodTerrain, WoodTerrain, WoodTerrain, MetalTerrain},
    {ConcreteTerrain, WoodTerrain, ConcreteTerrain, WoodTerrain},
    {ConcreteTerrain, WoodTerrain, WoodTerrain, MetalTerrain},
    {ConcreteTerrain, ConcreteTerrain, WoodTerrain, MetalTerrain},
    {ConcreteTerrain, MetalTerrain, WoodTerrain, WoodTerrain},
};

/**
 * Fog in a park of each size, in the order of EParkSize: how far away it begins, then
 * how deep it is, each for one player, for two players and for the editor.
 */
FogSettings EditorFogging[] = {
    {{4000, 3000, 6500}, {1024, 512, 2048}},
    {{4000, 3000, 6500}, {1024, 512, 2048}},
    {{4000, 3000, 6500}, {1024, 512, 2048}},
    {{4000, 3000, 6500}, {1024, 512, 2048}},
    {{3500, 3000, 7000}, {1024, 512, 2048}},
};

/** Colors that far things fade to, and of the sky, in each theme. */
ThemeColors EditorBackgroundColors[] = {
    {{0x727272, DbBlackSky}, {0x727272, DbBlackSky}},
    {{0x303C3C, DbBlackSky}, {0x3C3C30, DbBlackSky}},
    {{DbBlackSky, DbBlackSky}, {DbBlackSky, DbBlackSky}},
    {{DbBlackSky, DbBlackSky}, {DbBlackSky, DbBlackSky}},
};

/** Nothing uses this table. */
static Sint32 UnusedSizeNumbers[NUM_PARK_SIZES][2] = {{0, 0}};

/** Memory that a park of each size can use, in the order of EParkSize. */
const Sint32 EdBarMaxAvailableMemory[NUM_PARK_SIZES] = {276584, 225578, 178968, 224560, 249956};

// clang-format off
/** Faces of an empty park: a row for each theme, a column for each size in the order of EParkSize. */
const Sint32 EdBarFewestUsedFaces[EditorThemeCount][NUM_PARK_SIZES] = {
    {256, 432, 585, 423, 420},
    {256, 432, 585, 423, 420},
    {312, 464, 605, 457, 500},
    {300, 484, 637, 464, 434}
};

/** Memory to keep free besides, in the same order. */
const Sint32 PerThemeMemoryPadding[EditorThemeCount][NUM_PARK_SIZES] = {
    {11644, 13332, 12376, 12872, 10888},
    {11392, 13080, 12124, 12620, 10636},
    {1228, 3984, 2840, 2736, 0},
    {0, 0, 0, 0, 2340}
};
// clang-format on

/** The skater is out of the pools again. */
void ResetPool(void)
{
    SkaterInPool = 0;
}

/**
 * Selects the active theme, looks up its special pieces and counts its pieces.
 * Every category starts again at its first piece.
 *
 * @param theme Theme identifier.
 */
void EditorPieces_SetTheme(Sint32 theme)
{
    GenerateThemeNumber = theme;

    Floor1X1Piece[0] = MapBasePieceToTheme(BaseGround1X1, theme);
    Floor1X1Piece[1] = MapBasePieceToTheme(BaseRaised1X1, theme);
    Floor1X1Piece[2] = MapBasePieceToTheme(BaseRaised1X1, theme);
    Floor1X1Piece[3] = MapBasePieceToTheme(BaseRaised1X1, theme);
    Floor1X1Piece[4] = MapBasePieceToTheme(BaseRaised1X1, theme);

    Floor1X2Piece[0] = MapBasePieceToTheme(BaseGround1X2, theme);
    Floor1X2Piece[1] = MapBasePieceToTheme(BaseRaised1X2, theme);
    Floor1X2Piece[2] = MapBasePieceToTheme(BaseRaised1X2, theme);
    Floor1X2Piece[3] = MapBasePieceToTheme(BaseRaised1X2, theme);
    Floor1X2Piece[4] = MapBasePieceToTheme(BaseRaised1X2, theme);

    Floor2X2Piece[0] = MapBasePieceToTheme(BaseGround2X2, theme);
    Floor2X2Piece[1] = MapBasePieceToTheme(BaseRaised2X2, theme);
    Floor2X2Piece[2] = MapBasePieceToTheme(BaseRaised2X2, theme);
    Floor2X2Piece[3] = MapBasePieceToTheme(BaseRaised2X2, theme);
    Floor2X2Piece[4] = MapBasePieceToTheme(BaseRaised2X2, theme);

    RiserPiece = MapBasePieceToTheme(BaseRiser, theme);
    NotInDemoPiece = MapBasePieceToTheme(BasePlayer1Start, theme);
    RestartPiece[0] = MapBasePieceToTheme(BasePlayer1Start, theme);
    RestartPiece[1] = MapBasePieceToTheme(BasePlayer2Start, theme);
    GapEditorPiece = MapBasePieceToTheme(BaseGap, theme);
    HorsePiece = MapBasePieceToTheme(BaseHorseStart, theme);
    PungeePiece = MapBasePieceToTheme(BasePungeePit, theme);
    WallPiece = MapBasePieceToTheme(BaseWall, theme);
    PillarPiece = MapBasePieceToTheme(BasePillar, theme);

    for (Sint32 i = 0; CategoryMap[i].firstPiece != DEAD_PIECE; i++)
    {
        CategoryMap[i].lastUsedPiece = CategoryMap[i].firstPiece;
    }

    NumEditorPieces = 0;
    while (PieceMap[NumEditorPieces].map[theme] != DEAD_PIECE)
    {
        NumEditorPieces++;
    }
}

/**
 * Finds a theme-specific piece in PieceMap.
 *
 * @param piece Piece identifier to find.
 * @param theme Theme map to search.
 * @return PieceMap index, or PieceNotFound.
 */
Sint32 MapPieceToIndex(Sint32 piece, Sint32 theme)
{
    Sint32 i = 0;
    while (PieceMap[i].map[theme] != piece)
    {
        if (PieceMap[i].map[theme] == DEAD_PIECE)
        {
            return PieceNotFound;
        }
        i++;
    }
    return i;
}

/**
 * Maps a theme-zero piece identifier into the requested theme.
 *
 * @param piece Theme-zero piece identifier.
 * @param theme Destination theme.
 * @return Corresponding piece identifier in the destination theme.
 */
Sint32 MapBasePieceToTheme(Sint32 piece, Sint32 theme)
{
    Sint32 index = MapPieceToIndex(piece, 0);
    return PieceMap[index].map[theme];
}

/**
 * Reports whether an identifier is one of the configured floor pieces.
 *
 * @param piece Piece identifier to test.
 * @return True for a floor piece, otherwise false.
 */
bool IsAFloorPiece(Sint32 piece)
{
    for (Sint32 i = 0; i < EditorFloorPieceCount; i++)
    {
        if (Floor1X1Piece[i] == piece) return true;
        if (Floor1X2Piece[i] == piece) return true;
        if (Floor2X2Piece[i] == piece) return true;
    }
    return false;
}

/**
 * Converts a runtime piece identifier to its stable save-table index.
 *
 * @param piece Piece identifier in the active theme.
 * @return Save-table index. For a piece that is not in the table nothing is
 *         returned, a mistake of the original.
 */
Sint32 EditorPieces_TranslatePieceOut(Sint32 piece)
{
    Sint32 index = MapPieceToIndex(piece, GenerateThemeNumber);
    Sint32 theme0_piece = PieceMap[index].map[0];
    for (Sint32 i = 0; SaveMap[i] != END_TAG; i++)
    {
        if (SaveMap[i] == theme0_piece)
        {
            return i;
        }
    }
}

/**
 * Converts a stable save-table index into the active theme's piece.
 *
 * @param save_index Index in SaveMap.
 * @return Active-theme piece identifier, or NoGridModel for an unavailable slot.
 */
Sint32 EditorPieces_TranslatePieceIn(Sint32 save_index)
{
    Sint32 theme0_piece = SaveMap[save_index];
    if (theme0_piece == DEAD_PIECE) return NoGridModel;
    Sint32 index = MapPieceToIndex(theme0_piece, 0);
    return PieceMap[index].map[GenerateThemeNumber];
}

/**
 * Returns the flags attached to a runtime piece identifier.
 *
 * @param piece_number Piece identifier in the active theme.
 * @return Piece flags. A piece that is not in the table keeps its faces and
 *         clears the floor.
 */
Uint8 EditorPieces_GetPieceFlags(Sint32 piece_number)
{
    Sint32 index = MapPieceToIndex(piece_number, GenerateThemeNumber);
    if (index == PieceNotFound)
    {
        return PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR;
    }
    return PieceMap[index].flags;
}

/**
 * Returns one rotated edge link for a pool piece.
 *
 * @param piece Piece identifier in the active theme.
 * @param side Side whose encoded link is requested.
 * @param rot Piece rotation.
 * @return Encoded link, or zero when the piece has no pool-link entry.
 */
Sint32 GetPoolLink(Sint32 piece, Sint32 side, Sint32 rot)
{
    Sint32 index = MapPieceToIndex(piece, GenerateThemeNumber);
    Sint32 theme0_piece = PieceMap[index].map[0];
    Sint32 link_index = 0;

    while (PoolLinkMap[link_index].piece != theme0_piece)
    {
        if (PoolLinkMap[link_index].piece == DEAD_PIECE)
        {
            return 0;
        }
        link_index++;
    }

    Sint32 the_side = (side + EditorPoolSideCount - rot) & EditorPoolSideMask;
    return PoolLinkMap[link_index].link[the_side];
}

/**
 * Reports whether two encoded pool-edge links are compatible.
 *
 * @param link1 First encoded edge link.
 * @param link2 Second encoded edge link.
 * @return True when the links are compatible, otherwise false.
 */
bool ComparePoolLinks(Sint32 link1, Sint32 link2)
{
    if (link1 == 0 || link2 == 0) return true;
    if ((link1 >> EditorLinkNibbleBits) != (link2 & EditorLinkNibbleMask)) return false;
    return (link2 >> EditorLinkNibbleBits) == (link1 & EditorLinkNibbleMask);
}
