// EDITORPIECES.cpp -- Level-editor piece tables (piece metadata, categories,
// save-file order and pool edge links) and the per-theme piece mapping.

#include "TYPES.h"
#include "EDITORPIECES.h"
#include "LEVELGEN.h"
#include <STDIO.H>

/** Sizes of the tables, and how the links of a pool piece are packed. */
enum {
    EditorPoolLinkCount = 6,
    EditorSaveMapCount = 145,
    EditorPoolSideCount = 4,
    EditorPoolSideMask = EditorPoolSideCount - 1,
    EditorLinkNibbleBits = 4,
    EditorLinkNibbleMask = 0xF,
};

/** Ends the list of pieces in SaveMap. */
enum { END_TAG = 0xFE };

/**
 * Pieces of the first theme that the program itself uses. The floors on the
 * ground differ from those above it.
 */
enum { BaseGround1X1 = 23, BaseGround1X2 = 26, BaseGround2X2 = 27, BaseRiser = 44, BaseRaised1X1 = 45, BaseRaised2X2 = 57, BaseRaised1X2 = 58, BaseNotInDemo = 124 };

/** Index that stands for a piece that is not in a table. */
enum { PieceNotFound = -1 };

/** Edge links of one pool piece, one per side before rotation. */
struct PoolLinks
{
    Uint8 piece;
    Uint8 link[EditorPoolSideCount];
};

/** The active theme. */
static Sint32 Theme;

Sint32 MapBasePieceToTheme(Sint32 piece, Sint32 theme);

/** A piece that is the same in all four themes. */
#define EDITOR_PIECE(piece, icon, display_name, piece_flags) {{piece, piece, piece, piece}, icon, display_name, piece_flags}

// clang-format off
/**
 * Editor-piece metadata: each piece's identifier in the four themes, its icon
 * file, display name and flags.  Every entry uses the same identifier in all
 * four themes.
 */
EditorPiece PieceMap[EditorPieceCount] = {
    EDITOR_PIECE(124, "EdIc1_00.bmp", "under construction", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(14, "EdIc1_28.bmp", "low single corner", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(16, "EdIc1_30.bmp", "low double corner", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(15, "EdIc1_29.bmp", "high single corner", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(17, "EdIc1_31.bmp", "high double corner", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(37, "EdIc1_10.bmp", "Wall piece", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(38, "EdIc1_10.bmp", "Wall piece with window", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(59, "EdIc1_10.bmp", "Corner wall piece", PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(25, "EdIc1_12.bmp", "high triple", PIECEFLAG_NOHIGHFLOOR | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(44, "EdIc1_15.bmp", "low single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(96, "EdIc1_15.bmp", "low double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(97, "EdIc1_15.bmp", "low quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(100, "EdIc1_15.bmp", "medium single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(99, "EdIc1_15.bmp", "medium double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(98, "EdIc1_15.bmp", "medium quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(103, "EdIc1_15.bmp", "high single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(102, "EdIc1_15.bmp", "high double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(101, "EdIc1_15.bmp", "high quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(3, "EdIc1_00.bmp", "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(126, "EdIc1_00.bmp", "low double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(6, "EdIc1_19.bmp", "low quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(19, "EdIc1_02.bmp", "low corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(20, "EdIc1_04.bmp", "low outside corner", 0),
    EDITOR_PIECE(2, "EdIc1_01.bmp", "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(0, "EdIc1_01.bmp", "high double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(5, "EdIc1_18.bmp", "high quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(1, "EdIc1_03.bmp", "high corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(4, "EdIc1_05.bmp", "high outside corner", 0),
    EDITOR_PIECE(127, "EdIc1_20.bmp", "low to high", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(7, "EdIc1_24.bmp", "high to low", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(8, "EdIc1_21.bmp", "low spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(9, "EdIc1_22.bmp", "low hump", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(10, "EdIc1_23.bmp", "high spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(131, "EdIc1_00.bmp", "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(143, "EdIc1_00.bmp", "low double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(134, "EdIc1_19.bmp", "low quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(139, "EdIc1_02.bmp", "low corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(140, "EdIc1_04.bmp", "low outside corner", 0),
    EDITOR_PIECE(130, "EdIc1_01.bmp", "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(137, "EdIc1_01.bmp", "high double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(133, "EdIc1_18.bmp", "high quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(129, "EdIc1_03.bmp", "high corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(132, "EdIc1_05.bmp", "high outside corner", 0),
    EDITOR_PIECE(144, "EdIc1_20.bmp", "low to high", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(135, "EdIc1_24.bmp", "high to low", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(136, "EdIc1_21.bmp", "low spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(128, "EdIc1_22.bmp", "low hump", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(138, "EdIc1_23.bmp", "high spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(60, "EdIc1_34.bmp", "low single", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(55, "EdIc1_34.bmp", "low double", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(30, "EdIc1_34.bmp", "low quad", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(54, "EdIc1_34.bmp", "low angle", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(32, "EdIc1_34.bmp", "low corner", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(70, "EdIc1_34.bmp", "low junction", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(88, "EdIc1_34.bmp", "high single", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(87, "EdIc1_34.bmp", "high double", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(84, "EdIc1_34.bmp", "high quad", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(86, "EdIc1_34.bmp", "high angle", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(85, "EdIc1_34.bmp", "high corner", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(83, "EdIc1_34.bmp", "high junction", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(63, "EdIc1_34.bmp", "low single", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(62, "EdIc1_34.bmp", "low double", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(61, "EdIc1_34.bmp", "low quad", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(104, "EdIc1_34.bmp", "low angle", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(106, "EdIc1_34.bmp", "low corner", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(91, "EdIc1_34.bmp", "high single", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(90, "EdIc1_34.bmp", "high double", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(89, "EdIc1_34.bmp", "high quad", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(105, "EdIc1_34.bmp", "high angle", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(107, "EdIc1_34.bmp", "high corner", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(33, "EdIc1_32.bmp", "low single", 0),
    EDITOR_PIECE(34, "EdIc1_32.bmp", "low double", 0),
    EDITOR_PIECE(36, "EdIc1_32.bmp", "medium single", 0),
    EDITOR_PIECE(35, "EdIc1_32.bmp", "medium double", 0),
    EDITOR_PIECE(18, "EdIc1_32.bmp", "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(79, "EdIc1_34.bmp", "low single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(92, "EdIc1_34.bmp", "low single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(11, "EdIc1_25.bmp", "low double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(81, "EdIc1_34.bmp", "low double low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(94, "EdIc1_34.bmp", "low double high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(13, "EdIc1_27.bmp", "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(80, "EdIc1_34.bmp", "high single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(93, "EdIc1_34.bmp", "high single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(12, "EdIc1_26.bmp", "high double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(82, "EdIc1_34.bmp", "high double low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(95, "EdIc1_34.bmp", "high double high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(73, "EdIc1_15.bmp", "Double set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(74, "EdIc1_15.bmp", "double set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(112, "EdIc1_15.bmp", "double set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(75, "EdIc1_15.bmp", "double set corner", 0),
    EDITOR_PIECE(78, "EdIc1_15.bmp", "double set inside corner", 0),
    EDITOR_PIECE(67, "EdIc1_15.bmp", "triple set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(69, "EdIc1_15.bmp", "triple set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(111, "EdIc1_15.bmp", "triple set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(72, "EdIc1_15.bmp", "triple set corner", 0),
    EDITOR_PIECE(76, "EdIc1_15.bmp", "triple set inside corner", 0),
    EDITOR_PIECE(66, "EdIc1_15.bmp", "quad set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(68, "EdIc1_15.bmp", "quad set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(110, "EdIc1_15.bmp", "quad set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(71, "EdIc1_15.bmp", "quad set corner", 0),
    EDITOR_PIECE(77, "EdIc1_15.bmp", "quad set inside corner", 0),
    EDITOR_PIECE(108, "EdIc1_16.bmp", "bowl",
                 PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(125, "EdIc1_16.bmp", "pool",
                 PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(115, "EdIc1_16.bmp", "side", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(117, "EdIc1_16.bmp", "corner",
                 PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(118, "EdIc1_16.bmp", "outside corner",
                 PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(116, "EdIc1_16.bmp", "floor", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(109, "EdIc1_16.bmp", "pungee pit",
                 PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(28, "EdIc1_16.bmp", "small", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(22, "EdIc1_09.bmp", "large", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(29, "EdIc1_17.bmp", "octagonal", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(149, "EdIc1_17.bmp", "long oct", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(145, "EdIc1_17.bmp", "high oct", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(146, "EdIc1_17.bmp", "long high oct", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(147, "EdIc1_17.bmp", "bump", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(148, "EdIc1_17.bmp", "pyramid", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(31, "EdIc1_33.bmp", "spine box", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(41, "EdIc1_06.bmp", "Taxi", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(39, "EdIc1_11.bmp", "Pyramid hip", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(40, "EdIc1_11.bmp", "Twinkie", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(56, "EdIc1_08.bmp", "rausch ramp", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(24, "EdIc1_11.bmp", "small kicker", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(21, "EdIc1_07.bmp", "large kicker", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(113, "EdIc1_23.bmp", "park bench", 0),
    EDITOR_PIECE(114, "EdIc1_23.bmp", "angle park bench", 0),
    EDITOR_PIECE(120, "EdIc1_23.bmp", "bench", 0),
    EDITOR_PIECE(122, "EdIc1_23.bmp", "angle bench", 0),
    EDITOR_PIECE(119, "EdIc1_23.bmp", "lunch table", 0),
    EDITOR_PIECE(121, "EdIc1_23.bmp", "angle lunch table", 0),
    // Without flags, like the rest of the benches: the faces that this table and a piece next
    // to it cover from each other are hidden, unless that piece keeps its faces or is a floor piece.
    EDITOR_PIECE(123, "EdIc1_23.bmp", "slope lunch table", 0),
    EDITOR_PIECE(53, "EdIc1_14.bmp", "Neversoft", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(46, "EdIc1_14.bmp", "rough", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(51, "EdIc1_14.bmp", "plate", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(52, "EdIc1_14.bmp", "manhole", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(49, "EdIc1_14.bmp", "wood", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(64, "EdIc1_00.bmp", "fountain", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(65, "EdIc1_00.bmp", "lightpost", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(27, "EdIc1_14.bmp", "pillar", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(58, "EdIc1_14.bmp", "beat up car",
                 PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(23, "EdIc1_10.bmp", "crate", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(26, "EdIc1_10.bmp", "trashcan", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(45, "EdIc1_14.bmp", "sawhorse",
                 PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(57, "EdIc1_14.bmp", "table",
                 PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(47, "EdIc1_15.bmp", "low small wood",
                 PIECEFLAG_NOFLOOR | PIECEFLAG_RISERPIECE | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(48, "EdIc1_10.bmp", "small wood", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(50, "EdIc1_13.bmp", "big wood", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOTINDEMO),
    EDITOR_PIECE(42, "EdIc1_23.bmp", "low rollin", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(43, "EdIc1_23.bmp", "high rollin", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(141, "EdIc1_23.bmp", "low rollin wood", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(142, "EdIc1_23.bmp", "high rollin wood", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(DEAD_PIECE, "", "", 0),
};
// clang-format on

#undef EDITOR_PIECE

/**
 * What the sides of each pool piece look like, as two halves of a byte. Two
 * sides fit when each half of one equals the other half of the other, and zero
 * fits everything. The sides are in the order of EPoolSide: right, up, left, down.
 */
PoolLinks PoolLinkMap[EditorPoolLinkCount] = {
    {115, {0x21, 0x00, 0x12, 0x33}}, // side
    {117, {0x00, 0x00, 0x12, 0x21}}, // corner
    {118, {0x33, 0x21, 0x12, 0x33}}, // outside corner
    {116, {0x33, 0x33, 0x33, 0x33}}, // floor
    {109, {0x44, 0x44, 0x44, 0x44}}, // pungee pit
    {DEAD_PIECE, {0x00, 0x00, 0x00, 0x00}},
};

/**
 * Editor categories in menu order: the category's first piece (a theme-zero
 * identifier), its name, and the piece last selected in it.
 */
EditorCategory CategoryMap[EditorCategoryCount] = {
    {44, "Risers", 0},
    {3, "Quarter pipes", 0},
    {131, "Quarter pipes 2", 0},
    {60, "Rails", 0},
    {63, "Offset Rails", 0},
    {33, "Walls", 0},
    {18, "Slopes", 0},
    {73, "Stairs", 0},
    {108, "Pools", 0},
    {28, "Funboxes", 0},
    {24, "Kickers", 0},
    {113, "Benches", 0},
    {53, "Floor", 0},
    {64, "Objects", 0},
    {23, "Interactive Objects", 0},
    {47, "Signs", 0},
    {42, "Misc", 0},
    {DEAD_PIECE, "", 0},
};

// clang-format off
/**
 * Save-file piece order: the theme-zero piece stored at each save index.
 * Slots 7, 10 and 11 are unused. The other 141 slots include the
 * placeholder and 20 more locked pieces. Nine locked pieces have no slot.
 */
Uint8 SaveMap[EditorSaveMapCount] = {
    126, 0, 1, 4, 21, 56, 22, DEAD_PIECE,
    24, 25, DEAD_PIECE, DEAD_PIECE,
    28, 29, 30, 5,
    6, 7, 8, 9, 10, 127, 11, 12,
    13, 14, 15, 16, 17, 18, 31, 32,
    33, 34, 35, 36, 37, 38, 39, 40,
    41, 42, 43, 19, 20, 44, 54, 3,
    2, 46, 53, 51, 52, 49, 131, 143,
    134, 139, 140, 135, 130, 137, 133, 129,
    132, 144, 136, 128, 138, 141, 142, 59,
    60, 55, 63, 62, 61, 73, 67, 66,
    74, 69, 68, 70, 75, 72, 71, 78,
    76, 77, 108, 79, 81, 80, 82, 88,
    87, 84, 85, 86, 83, 91, 90, 89,
    92, 94, 93, 95, 64, 65, 104, 105,
    106, 107, 109, 115, 117, 118, 116, 110,
    111, 112, 119, 113, 120, 114, 122, 121,
    123, 96, 97, 100, 99, 98, 103, 102,
    101, 124, 125, 145, 146, 147, 148, 149,
    END_TAG,
};
// clang-format on

/** Identifiers in the active theme of the pieces that a floor is made of, for each footprint. */
Sint32 Floor1X1Piece[EditorFloorPieceCount] = {0};
Sint32 Floor1X2Piece[EditorFloorPieceCount] = {0};
Sint32 Floor2X2Piece[EditorFloorPieceCount] = {0};

/**
 * Active-theme identifiers of the riser piece and of the "under construction"
 * piece.
 */
Sint32 RiserPiece = 0;
Sint32 NotInDemoPiece = 0;

/**
 * Selects the active theme and looks up its special pieces. Every category
 * starts again at its first piece.
 *
 * @param theme Theme identifier.
 */
void EditorPieces_SetTheme(Sint32 theme)
{
    Theme = theme;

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
    NotInDemoPiece = MapBasePieceToTheme(BaseNotInDemo, theme);

    for (Sint32 i = 0; CategoryMap[i].firstPiece != DEAD_PIECE; i++)
    {
        CategoryMap[i].lastUsedPiece = CategoryMap[i].firstPiece;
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
    Sint32 index = MapPieceToIndex(piece, Theme);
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
    return PieceMap[index].map[Theme];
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
    Sint32 index = MapPieceToIndex(piece_number, Theme);
    if (index == PieceNotFound)
    {
        printf("couldn't find piece %d in EditorPieces.cpp\n", piece_number);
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
    Sint32 index = MapPieceToIndex(piece, Theme);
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
