// EDITORPIECES.cpp -- Level-editor piece tables (piece metadata, categories,
// save-file order and pool edge links) and the per-theme piece mapping.

#include "TYPES.h"
#include "EDITORPIECES.h"
#include "DBAPI.h"
#include "LEVELGEN.h"
#include "M3DFACE.h"
#include "EDITORGLOBAL.h"
#include "EDITOROUTMODEL.h"
#include <LIBETC.H>
#include <LIBGPU.H>
#include <LIBGTE.H>
#include <STDIO.H>

/** Sizes and masks of the tables. */
enum {
    EditorPoolLinkCount = 6,
    EditorSaveMapCount = 151,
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
    BaseGround1X1 = 23,
    BaseGround1X2 = 26,
    BaseRiser = 43,
    BaseRaised1X1 = 44,
    BaseRaised2X2 = 56,
    BaseRaised1X2 = 57,
    BaseUnderConstruction = 123,
    BasePlayer1Start = 151,
    BasePlayer2Start = 152,
    BaseGround2X2 = 155
};

/** Index that stands for a piece that is not in a table. */
enum { PieceNotFound = -1 };

/** A piece that is the same in all four themes. */
#define EDITOR_PIECE(piece, icon_file, display_name, piece_flags) {{piece, piece, piece, piece}, icon_file, display_name, piece_flags}

/**
 * Editor-piece metadata: each piece's identifier in the four themes, the file
 * with its picture, its name and its flags.  Every entry uses the same identifier in all four themes.
 */
EditorPiece PieceMap[EditorPieceCount] = {
    EDITOR_PIECE(BaseUnderConstruction, "EdIc1_00.bmp", "under construction", 0),
    EDITOR_PIECE(25, "EdIc1_12.bmp", "high triple", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(39, "EdIc1_11.bmp", "Twinkie", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(36, "EdIc1_10.bmp", "Wall piece", 0),
    EDITOR_PIECE(37, "EdIc1_10.bmp", "Wall piece with window", 0),
    EDITOR_PIECE(58, "EdIc1_10.bmp", "Corner wall piece", 0),
    EDITOR_PIECE(52, "EdIc1_14.bmp", "Neversoft", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(45, "EdIc1_14.bmp", "rough", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(50, "EdIc1_14.bmp", "plate", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(51, "EdIc1_14.bmp", "manhole", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(48, "EdIc1_14.bmp", "wood", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(63, "EdIc1_00.bmp", "fountain", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(64, "EdIc1_00.bmp", "lightpost", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseGround2X2, "EdIc1_14.bmp", "pillar", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseRaised1X2, "EdIc1_14.bmp", "beat up car", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(BaseGround1X1, "EdIc1_10.bmp", "crate", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseGround1X2, "EdIc1_10.bmp", "trashcan", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BaseRaised1X1, "EdIc1_14.bmp", "sawhorse", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(BaseRaised2X2, "EdIc1_14.bmp", "table", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(46, "EdIc1_15.bmp", "low small wood", PIECEFLAG_NOFLOOR | PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(47, "EdIc1_10.bmp", "small wood", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(49, "EdIc1_13.bmp", "big wood", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(BasePlayer2Start, "EdIc1_00.bmp", "Player 2 start point", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_GAMEINVISIBLE),
    EDITOR_PIECE(153, "EdIc1_00.bmp", "Horse start point", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_GAMEINVISIBLE),
    EDITOR_PIECE(14, "EdIc1_28.bmp", "low single corner", 0),
    EDITOR_PIECE(16, "EdIc1_30.bmp", "low double corner", 0),
    EDITOR_PIECE(15, "EdIc1_29.bmp", "high single corner", 0),
    EDITOR_PIECE(17, "EdIc1_31.bmp", "high double corner", 0),
    EDITOR_PIECE(BasePlayer1Start, "EdIc1_00.bmp", "Player 1 start point", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_GAMEINVISIBLE),
    EDITOR_PIECE(96, "EdIc1_15.bmp", "low quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(95, "EdIc1_15.bmp", "low double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(BaseRiser, "EdIc1_15.bmp", "low single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(97, "EdIc1_15.bmp", "medium quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(98, "EdIc1_15.bmp", "medium double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(99, "EdIc1_15.bmp", "medium single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(100, "EdIc1_15.bmp", "high quad", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(101, "EdIc1_15.bmp", "high double", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(102, "EdIc1_15.bmp", "high single", PIECEFLAG_RISERPIECE),
    EDITOR_PIECE(6, "EdIc1_19.bmp", "low quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(125, "EdIc1_00.bmp", "low double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(3, "EdIc1_00.bmp", "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(19, "EdIc1_02.bmp", "low corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(20, "EdIc1_04.bmp", "low outside corner", 0),
    EDITOR_PIECE(5, "EdIc1_18.bmp", "high quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(0, "EdIc1_01.bmp", "high double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(2, "EdIc1_01.bmp", "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(1, "EdIc1_03.bmp", "high corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(4, "EdIc1_05.bmp", "high outside corner", 0),
    EDITOR_PIECE(126, "EdIc1_20.bmp", "low to high", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(7, "EdIc1_24.bmp", "high to low", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(8, "EdIc1_21.bmp", "low spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(9, "EdIc1_22.bmp", "low hump", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(10, "EdIc1_23.bmp", "high spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(133, "EdIc1_19.bmp", "low quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(142, "EdIc1_00.bmp", "low double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(130, "EdIc1_00.bmp", "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(138, "EdIc1_02.bmp", "low corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(139, "EdIc1_04.bmp", "low outside corner", 0),
    EDITOR_PIECE(132, "EdIc1_18.bmp", "high quad", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(136, "EdIc1_01.bmp", "high double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(129, "EdIc1_01.bmp", "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(128, "EdIc1_03.bmp", "high corner", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(131, "EdIc1_05.bmp", "high outside corner", 0),
    EDITOR_PIECE(143, "EdIc1_20.bmp", "low to high", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(134, "EdIc1_24.bmp", "high to low", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(135, "EdIc1_21.bmp", "low spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(127, "EdIc1_22.bmp", "low hump", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(137, "EdIc1_23.bmp", "high spine", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(29, "EdIc1_34.bmp", "low quad", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(54, "EdIc1_34.bmp", "low double", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(59, "EdIc1_34.bmp", "low single", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(53, "EdIc1_34.bmp", "low angle", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(31, "EdIc1_34.bmp", "low corner", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(69, "EdIc1_34.bmp", "low junction", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(83, "EdIc1_34.bmp", "high quad", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(86, "EdIc1_34.bmp", "high double", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(87, "EdIc1_34.bmp", "high single", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(85, "EdIc1_34.bmp", "high angle", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(84, "EdIc1_34.bmp", "high corner", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(82, "EdIc1_34.bmp", "high junction", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(60, "EdIc1_34.bmp", "low quad", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(61, "EdIc1_34.bmp", "low double", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(62, "EdIc1_34.bmp", "low single", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(103, "EdIc1_34.bmp", "low angle", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(105, "EdIc1_34.bmp", "low corner", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(88, "EdIc1_34.bmp", "high quad", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(89, "EdIc1_34.bmp", "high double", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(90, "EdIc1_34.bmp", "high single", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(104, "EdIc1_34.bmp", "high angle", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(106, "EdIc1_34.bmp", "high corner", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(33, "EdIc1_32.bmp", "low double", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(32, "EdIc1_32.bmp", "low single", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(34, "EdIc1_32.bmp", "medium double", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(35, "EdIc1_32.bmp", "medium single", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(18, "EdIc1_32.bmp", "low single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(78, "EdIc1_34.bmp", "low single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(91, "EdIc1_34.bmp", "low single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(11, "EdIc1_25.bmp", "low double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(80, "EdIc1_34.bmp", "low double low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(93, "EdIc1_34.bmp", "low double high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(13, "EdIc1_27.bmp", "high single", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(79, "EdIc1_34.bmp", "high single low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(92, "EdIc1_34.bmp", "high single high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(12, "EdIc1_26.bmp", "high double", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(81, "EdIc1_34.bmp", "high double low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(94, "EdIc1_34.bmp", "high double high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(72, "EdIc1_15.bmp", "Double set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(73, "EdIc1_15.bmp", "double set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(111, "EdIc1_15.bmp", "double set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(74, "EdIc1_15.bmp", "double set corner", 0),
    EDITOR_PIECE(77, "EdIc1_15.bmp", "double set inside corner", 0),
    EDITOR_PIECE(66, "EdIc1_15.bmp", "triple set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(68, "EdIc1_15.bmp", "triple set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(110, "EdIc1_15.bmp", "triple set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(71, "EdIc1_15.bmp", "triple set corner", 0),
    EDITOR_PIECE(75, "EdIc1_15.bmp", "triple set inside corner", 0),
    EDITOR_PIECE(65, "EdIc1_15.bmp", "quad set", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(67, "EdIc1_15.bmp", "quad set low rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(109, "EdIc1_15.bmp", "quad set high rail", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(70, "EdIc1_15.bmp", "quad set corner", 0),
    EDITOR_PIECE(76, "EdIc1_15.bmp", "quad set inside corner", 0),
    EDITOR_PIECE(107, "EdIc1_16.bmp", "bowl", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(124, "EdIc1_16.bmp", "pool", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_LARGEPIECE),
    EDITOR_PIECE(154, "EdIc1_16.bmp", "clover pool", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_LARGEPIECE),
    EDITOR_PIECE(156, "EdIc1_16.bmp", "roman pool", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE | PIECEFLAG_LARGEPIECE),
    EDITOR_PIECE(114, "EdIc1_16.bmp", "side", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(116, "EdIc1_16.bmp", "corner", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(117, "EdIc1_16.bmp", "outside corner", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(115, "EdIc1_16.bmp", "floor", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(108, "EdIc1_16.bmp", "pungee pit", PIECEFLAG_NOFLOOR | PIECEFLAG_POOLPIECE),
    EDITOR_PIECE(27, "EdIc1_16.bmp", "small", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(22, "EdIc1_09.bmp", "large", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(28, "EdIc1_17.bmp", "octagonal", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(146, "EdIc1_17.bmp", "long oct", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(144, "EdIc1_17.bmp", "high oct", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(145, "EdIc1_17.bmp", "long high oct", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(149, "EdIc1_17.bmp", "pyramid", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(150, "EdIc1_17.bmp", "med pyramid", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(148, "EdIc1_17.bmp", "high pyramid", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(147, "EdIc1_17.bmp", "high med pyramid", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(30, "EdIc1_33.bmp", "spine box", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(40, "EdIc1_06.bmp", "Taxi", PIECEFLAG_NOFACEREMOVAL),
    EDITOR_PIECE(38, "EdIc1_11.bmp", "Pyramid hip", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(55, "EdIc1_08.bmp", "rausch ramp", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(24, "EdIc1_11.bmp", "small kicker", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(21, "EdIc1_07.bmp", "large kicker", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(112, "EdIc1_23.bmp", "park bench", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(113, "EdIc1_23.bmp", "angle park bench", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(119, "EdIc1_23.bmp", "bench", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(121, "EdIc1_23.bmp", "angle bench", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(118, "EdIc1_23.bmp", "lunch table", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(120, "EdIc1_23.bmp", "angle lunch table", PIECEFLAG_NOFACEREMOVAL | PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(122, "EdIc1_23.bmp", "slope lunch table", PIECEFLAG_SHOWBASE),
    EDITOR_PIECE(41, "EdIc1_23.bmp", "low rollin", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(42, "EdIc1_23.bmp", "high rollin", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(140, "EdIc1_23.bmp", "low rollin wood", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(141, "EdIc1_23.bmp", "high rollin wood", PIECEFLAG_NOHIGHFLOOR),
    EDITOR_PIECE(DEAD_PIECE, "", "", 0),
};

/**
 * What the sides of each pool piece look like, as two halves of a byte. Two
 * sides fit when each half of one equals the other half of the other, and zero
 * fits everything. The sides are in the order of EPoolSide: right, up, left, down.
 */
PoolLinks PoolLinkMap[EditorPoolLinkCount] = {
    {114, {0x21, 0x00, 0x12, 0x33}},
    {116, {0x00, 0x00, 0x12, 0x21}},
    {117, {0x33, 0x21, 0x12, 0x33}},
    {115, {0x33, 0x33, 0x33, 0x33}},
    {108, {0x44, 0x44, 0x44, 0x44}},
    {DEAD_PIECE, {0x00, 0x00, 0x00, 0x00}},
};

/**
 * Editor categories in menu order: the category's first piece (a theme-zero
 * identifier), its name, and the piece last selected in it.
 */
EditorCategory CategoryMap[EditorCategoryCount] = {
    {BasePlayer1Start, "Restarts", 0},
    {96, "Risers", 0},
    {6, "Quarter pipes", 0},
    {133, "Quarter pipes 2", 0},
    {29, "Rails", 0},
    {60, "Offset Rails", 0},
    {33, "Walls", 0},
    {18, "Slopes", 0},
    {72, "Stairs", 0},
    {107, "Pools", 0},
    {27, "Funboxes", 0},
    {24, "Kickers", 0},
    {112, "Benches", 0},
    {41, "Misc", 0},
    {DEAD_PIECE, "", 0},
};

// clang-format off
/**
 * Save-file piece order: the piece stored at each save index.  Pieces that
 * are gone leave their slots unused.
 */
Uint8 SaveMap[EditorSaveMapCount] = {
    125, 0, 1, 4, 21, 55, 22, DEAD_PIECE, 24, 25, DEAD_PIECE, DEAD_PIECE, 27, 28, 29, 5,
    6, 7, 8, 9, 10, 126, 11, 12, 13, 15, 17, 18, 30, 31, 32, 33,
    34, 35, 36, 37, 38, 39, 40, 41, 42, 19, 20, BaseRiser, 53, 3, 2, 45,
    52, 50, 51, 48, 130, 142, 133, 138, 139, 134, 129, 136, 132, 128, 131, 143,
    135, 127, 137, 140, 141, 58, 59, 54, 62, 61, 60, 72, 66, 65, 73, 68,
    67, 69, 74, 71, 70, 77, 75, 76, 107, 78, 80, 79, 81, 87, 86, 83,
    84, 85, 82, 90, 89, 88, 91, 93, 92, 94, 63, 64, 103, 104, 105, 106,
    108, 114, 116, 117, 115, 109, 110, 111, 118, 112, 119, 113, 121, 120, 122, 95,
    96, 99, 98, 97, 102, 101, 100, BaseUnderConstruction, 124, 144, 145, 149, 150, 146, 148, 147,
    BasePlayer1Start, BasePlayer2Start, 153, 154, 156, 21,
    END_TAG,
};
// clang-format on

#undef EDITOR_PIECE

/**
 * Lights over a park: the number of lights, how much they change the colors in
 * percent, their intensity and falloff, then x and z of each in squares. Each theme
 * has five rows, one for each size of park in the order of EParkSize. An empty row
 * ends the table; nothing looks for it.
 */
ParkLights TheLightInfo[EditorThemeCount * NUM_PARK_SIZES + 1] = {
    {1, 40, 0x4B000, 10, {{8, 8}}},
    {4, 40, 0x4B000, 10, {{6, 6}, {18, 6}, {6, 18}, {18, 18}}},
    {4, 40, 0x4B000, 10, {{8, 8}, {22, 8}, {8, 22}, {22, 22}}},
    {4, 40, 0x4B000, 10, {{8, 5}, {22, 5}, {8, 13}, {22, 13}}},
    {4, 40, 0x4B000, 10, {{8, 3}, {23, 3}, {38, 3}, {53, 3}}},
    {1, 40, 0x4B000, 10, {{8, 8}}},
    {4, 40, 0x4B000, 10, {{6, 6}, {18, 6}, {6, 18}, {18, 18}}},
    {4, 40, 0x4B000, 10, {{8, 8}, {22, 8}, {8, 22}, {22, 22}}},
    {4, 40, 0x4B000, 10, {{8, 5}, {22, 5}, {8, 13}, {22, 13}}},
    {4, 40, 0x4B000, 10, {{8, 3}, {23, 3}, {38, 3}, {53, 3}}},
    {1, 40, 0x4B000, 10, {{8, 8}}},
    {4, 40, 0x4B000, 10, {{6, 6}, {18, 6}, {6, 18}, {18, 18}}},
    {4, 40, 0x4B000, 10, {{8, 8}, {22, 8}, {8, 22}, {22, 22}}},
    {4, 40, 0x4B000, 10, {{8, 5}, {22, 5}, {8, 13}, {22, 13}}},
    {4, 40, 0x4B000, 10, {{8, 3}, {23, 3}, {38, 3}, {53, 3}}},
    {1, 40, 0x4B000, 10, {{8, 8}}},
    {4, 40, 0x4B000, 10, {{6, 6}, {18, 6}, {6, 18}, {18, 18}}},
    {4, 40, 0x4B000, 10, {{8, 8}, {22, 8}, {8, 22}, {22, 22}}},
    {4, 40, 0x4B000, 10, {{8, 5}, {22, 5}, {8, 13}, {22, 13}}},
    {4, 40, 0x4B000, 10, {{8, 3}, {23, 3}, {38, 3}, {53, 3}}},
    {0},
};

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
    UnderConstructionPiece = MapBasePieceToTheme(BaseUnderConstruction, theme);
    RestartPiece[0] = MapBasePieceToTheme(BasePlayer1Start, theme);
    RestartPiece[1] = MapBasePieceToTheme(BasePlayer2Start, theme);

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
