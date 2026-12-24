#ifndef EDITORPIECES_H
#define EDITORPIECES_H

#include "TYPES.h"
#include "NOTINDEMOPIECE.h"

/** Selects the active theme and rebuilds its special-piece mappings. */
void EditorPieces_SetTheme(s32 theme);

/** Reports whether an identifier is one of the configured floor pieces. */
bool IsAFloorPiece(s32 piece);

/** Finds the save slot for a piece represented in the save table. */
s32 EditorPieces_TranslatePieceOut(s32 piece);

/** Converts a stable save-table index into the active theme's piece. */
s32 EditorPieces_TranslatePieceIn(s32 save_index);

/** Returns the flags attached to a runtime piece identifier. */
u8 EditorPieces_GetPieceFlags(s32 piece_number);

/** Returns one rotated edge link for a pool piece. */
s32 GetPoolLink(s32 piece, s32 side, s32 rot);

/** Reports whether two encoded pool-edge links are compatible. */
bool ComparePoolLinks(s32 link1, s32 link2);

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
    u8 map[EditorThemeMapCount];
    char iconFile[13];
    char name[32];
    u8 flags;
};

/** One entry in the level editor's ordered category menu. */
struct EditorCategory {
    u8 firstPiece;
    char name[32];
    u8 lastUsedPiece;
};

/** Editor piece metadata in menu order, preceded by nine unlisted entries. */
extern EditorPiece PieceMap[EditorPieceCount];

/** Ordered level-editor category metadata. */
extern EditorCategory CategoryMap[EditorCategoryCount];

/** Active-theme identifiers for the three floor-piece footprints. */
extern s32 Floor1X1Piece[EditorFloorPieceCount];
extern s32 Floor1X2Piece[EditorFloorPieceCount];
extern s32 Floor2X2Piece[EditorFloorPieceCount];

#endif // EDITORPIECES_H
