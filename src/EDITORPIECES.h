#ifndef EDITORPIECES_H
#define EDITORPIECES_H

#include "TYPES.h"
#include "NOTINDEMOPIECE.h"

/** Selects the active theme and rebuilds its special-piece mappings. */
void EditorPieces_SetTheme(Sint32 theme);

/** Reports whether an identifier is one of the configured floor pieces. */
bool IsAFloorPiece(Sint32 piece);

/** Finds the save slot for a piece represented in the save table. */
Sint32 EditorPieces_TranslatePieceOut(Sint32 piece);

/** Converts a stable save-table index into the active theme's piece. */
Sint32 EditorPieces_TranslatePieceIn(Sint32 save_index);

/** Returns the flags attached to a runtime piece identifier. */
Uint8 EditorPieces_GetPieceFlags(Sint32 piece_number);

/** Returns one rotated edge link for a pool piece. */
Sint32 GetPoolLink(Sint32 piece, Sint32 side, Sint32 rot);

/** Reports whether two encoded pool-edge links are compatible. */
bool ComparePoolLinks(Sint32 link1, Sint32 link2);

enum {
    EditorPieceCount = 151,
    EditorCategoryCount = 18,
    EditorThemeMapCount = 4,
    EditorFloorPieceCount = 5,
    EditorPieceUnavailable = 0xFF,
};

/** Piece flags shared by the editor, generated models and level builder. */
enum EditorPieceFlag {
    PieceKeepFaces = 0x01,
    PieceClearFloor = 0x02,
    PieceHideRaisedFloor = 0x04,
    PiecePool = 0x08,
    PieceUseModelHeight = 0x10,
    PieceLockedInDemo = 0x80,
};

/** Metadata and theme mappings for one level-editor piece. */
struct EditorPiece {
    Uint8 map[EditorThemeMapCount];
    char iconFile[13];
    char name[32];
    Uint8 flags;
};

/** One entry in the level editor's ordered category menu. */
struct EditorCategory {
    Uint8 firstPiece;
    char name[32];
    Uint8 lastUsedPiece;
};

/** Editor piece metadata in menu order, preceded by nine unlisted entries. */
extern EditorPiece PieceMap[EditorPieceCount];

/** Ordered level-editor category metadata. */
extern EditorCategory CategoryMap[EditorCategoryCount];

/** Active-theme identifiers for the three floor-piece footprints. */
extern Sint32 Floor1X1Piece[EditorFloorPieceCount];
extern Sint32 Floor1X2Piece[EditorFloorPieceCount];
extern Sint32 Floor2X2Piece[EditorFloorPieceCount];

#endif // EDITORPIECES_H
