#ifndef EDITORPIECES_H
#define EDITORPIECES_H

#include "TYPES.h"
#include "EDITORGLOBAL.h"

/** Selects the active theme, looks up its special pieces and counts its pieces. */
void EditorPieces_SetTheme(Sint32 theme);

/** Reports whether an identifier is one of the configured floor pieces. */
bool IsAFloorPiece(Sint32 piece);

/** Finds the save slot of a piece; for a piece without one nothing is returned. */
Sint32 EditorPieces_TranslatePieceOut(Sint32 piece);

/** Converts a stable save-table index into the active theme's piece. */
Sint32 EditorPieces_TranslatePieceIn(Sint32 save_index);

/** Returns the flags attached to a runtime piece identifier. */
Uint8 EditorPieces_GetPieceFlags(Sint32 piece_number);

/** Sides of a piece of a pool, as GetPoolLink takes them. */
enum EPoolSide { POOL_SIDE_RIGHT = 0, POOL_SIDE_UP = 1, POOL_SIDE_LEFT = 2, POOL_SIDE_DOWN = 3 };

/** Returns one rotated edge link for a pool piece. */
Sint32 GetPoolLink(Sint32 piece, Sint32 side, Sint32 rot);

/** Reports whether two encoded pool-edge links are compatible. */
bool ComparePoolLinks(Sint32 link1, Sint32 link2);

enum { EditorPieceCount = 158, EditorCategoryCount = 15, EditorFloorPieceCount = 5 };

/** Stands for a piece that a theme does not have, and ends the lists of pieces. */
enum { DEAD_PIECE = 0xFF };

/** Piece flags shared by the editor, generated models and level builder. */
enum EditorPieceFlag {
    /** Its faces stay where another piece covers them. */
    PIECEFLAG_NOFACEREMOVAL = 0x01,
    /** Takes the place of the floor in its slot. */
    PIECEFLAG_NOFLOOR = 0x02,
    /** Above the ground, takes the place of the floor in its slot in the game and hides it in the editor. */
    PIECEFLAG_NOHIGHFLOOR = 0x04,
    /** Part of a pool or a changed floor. The faces of pools look inward. */
    PIECEFLAG_POOLPIECE = 0x08,
    /** Raises the floor by its own height; every other piece takes one slot. */
    PIECEFLAG_RISERPIECE = 0x10,
    /** Never drawn. */
    PIECEFLAG_GAMEINVISIBLE = 0x20,
    /** The cursor shows the squares under the piece. */
    PIECEFLAG_SHOWBASE = 0x40,
    /** Does not fit into the park that is only six squares wide. */
    PIECEFLAG_LARGEPIECE = 0x80,
};

/** Metadata and theme mappings for one level-editor piece. */
struct EditorPiece
{
    Uint8 map[EditorThemeCount];
    char iconFile[13];
    char name[32];
    Uint8 flags;
};

/** One entry in the level editor's ordered category menu. */
struct EditorCategory
{
    Uint8 firstPiece;
    char name[32];
    Uint8 lastUsedPiece;
};

/** Editor piece metadata in menu order, preceded by 28 that no category lists. */
extern EditorPiece PieceMap[EditorPieceCount];

/** Ordered level-editor category metadata. */
extern EditorCategory CategoryMap[EditorCategoryCount];

/** Active-theme identifiers for the three floor-piece footprints. */
extern Sint32 Floor1X1Piece[EditorFloorPieceCount];
extern Sint32 Floor1X2Piece[EditorFloorPieceCount];
extern Sint32 Floor2X2Piece[EditorFloorPieceCount];

/**
 * Pieces with a meaning of their own in the theme, and the number of all its
 * pieces. Nothing reads UnderConstructionPiece.
 */
extern Sint32 RiserPiece;
extern Sint32 UnderConstructionPiece;
extern Sint32 RestartPiece[2];
extern Sint32 NumEditorPieces;

/** Forget that the skater is in a pool. */
void ResetPool(void);

#endif // EDITORPIECES_H
