// The parts of the park editor that stay in memory: the state of the park and the
// editor's code module.
#ifndef EDITORGLOBAL_INC_H
#define EDITORGLOBAL_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "LEVELGEN.h"

/** Number of themes. */
enum { EditorThemeCount = 4 };

/** The sizes a park can have, in the order of GridSizeMap. */
enum EParkSize { PARK_16_BY_16 = 0, PARK_24_BY_24 = 1, PARK_30_BY_30 = 2, PARK_30_BY_18 = 3, PARK_60_BY_6 = 4, NUM_PARK_SIZES = 5 };

/** Bytes that must stay free for a park of each size, in the order of GridSizeMap. The outdoor theme ignores them. */
extern const Sint32 MemoryPadding[NUM_PARK_SIZES];

/** The themes of the parks, which give the pieces their looks. */
enum EEditorTheme { THEME_POWER_PLANT = 0, THEME_INDUSTRIAL = 1, THEME_OUTDOOR = 2, THEME_SCHOOL = 3 };

/** A size a park can have, in squares. */
struct ParkSize
{
    Sint32 X;
    Sint32 Z;
};
/** Sides of a park of each size. */
extern ParkSize GridSizeMap[];

/** The theme of the park, an EEditorTheme, its squares and its sides. */
extern Sint32 GenerateThemeNumber;
extern GridCell **GenerateMap;
extern Sint32 GridSizeX;
extern Sint32 GridSizeZ;
/** Entry of the table of sizes. */
extern Sint32 GridSizeIndex;
/** Whether the level is a park made by the player. */
extern Sint32 GEditedPark;

/** Height below which a skater is in the pool of a park. */
extern Sint32 SKATER_IN_POOL_Y;
/** Region of the level made from the park. */
extern Sint32 GenerateRegion;
/** Models of the level made from the park, and how many of them are pieces and floor. */
extern Sint32 GNumOutModels;
extern Sint32 GNumEdModels;
/** Whether the skater is below the water of a pool. */
extern Sint32 SkaterInPool;

/** Get memory for the squares of a park, unless there is some already. */
void EditorGlobal_ReserveMapMemory(void);
/** Give that memory back. */
void EditorGlobal_FreeMapMemory(void);
/** Load the editor's code. */
void EditorGlobal_LoadModule(void);
/** Throw the editor's code away. */
void EditorGlobal_UnloadModule(void);
/** Numbers of the functions that the editor's code offers. */
enum EEditorFunction { ED_LAUNCH_EDITOR, ED_GENERATE_PARK, ED_UNLOAD_PARK };
/** Call one of the editor's functions by number. */
void EditorGlobal_CallModuleFunction(Sint32 function);
/** Move the water of the pools forward in the drawing order when the skater goes in, and back after that. */
void ChangePoolPushback(bool in_pool, Sint32 region);
/** Get memory for the level made from a park. */
void *EditorGlobal_NewBuffer(Sint32 size, Sint32 which_buffer);
#endif // EDITORGLOBAL_INC_H
