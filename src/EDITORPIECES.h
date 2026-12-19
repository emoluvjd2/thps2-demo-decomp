#ifndef EDITORPIECES_H
#define EDITORPIECES_H

#include "NOTINDEMOPIECE.h"

/** Selects the active theme and rebuilds its special-piece mappings. */
void EditorPieces_SetTheme(int theme);

/** Reports whether an identifier is one of the configured floor pieces. */
bool IsAFloorPiece(int piece);

/** Finds the save slot for a piece represented in the save table. */
int EditorPieces_TranslatePieceOut(int piece);

/** Converts a stable save-table index into the active theme's piece. */
int EditorPieces_TranslatePieceIn(int save_index);

/** Returns the flags attached to a runtime piece identifier. */
unsigned char EditorPieces_GetPieceFlags(int piece_number);

/** Returns one rotated edge link for a pool piece. */
int GetPoolLink(int piece, int side, int rot);

/** Reports whether two encoded pool-edge links are compatible. */
bool ComparePoolLinks(int link1, int link2);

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
    unsigned char map[EditorThemeMapCount];
    char iconFile[13];
    char name[32];
    unsigned char flags;
};

/** One entry in the level editor's ordered category menu. */
struct EditorCategory {
    unsigned char firstPiece;
    char name[32];
    unsigned char lastUsedPiece;
};

/** Editor piece metadata in menu order, preceded by nine unlisted entries. */
extern EditorPiece PieceMap[EditorPieceCount];

/** Ordered level-editor category metadata. */
extern EditorCategory CategoryMap[EditorCategoryCount];

/** Active-theme identifiers for the three floor-piece footprints. */
extern int Floor1X1Piece[EditorFloorPieceCount];
extern int Floor1X2Piece[EditorFloorPieceCount];
extern int Floor2X2Piece[EditorFloorPieceCount];

#endif // EDITORPIECES_H
