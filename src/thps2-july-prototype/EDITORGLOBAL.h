// The parts of the park editor that stay in memory: the state of the park, the
// editor's code module, and the screen that loads and saves parks.
#ifndef EDITORGLOBAL_INC_H
#define EDITORGLOBAL_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "LEVELGEN.h"

/** Bytes of a park as it is saved. */
enum { SAVE_PARK_SIZE = 0x1E00 };

class TextMenuWrapper;

/** Rail materials that depend on the theme of the park. */
enum { FirstSwapMaterial = 13, LastSwapMaterial = 15, SwapMaterialCount = LastSwapMaterial - FirstSwapMaterial + 1, EditorThemeCount = 4 };

/** The sizes a park can have, in the order of GridSizeMap. */
enum EParkSize { PARK_16_BY_16 = 0, PARK_24_BY_24 = 1, PARK_30_BY_30 = 2, PARK_30_BY_18 = 3, PARK_60_BY_6 = 4, NUM_PARK_SIZES = 5 };

/** The themes of the parks, which give the pieces their looks. */
enum EEditorTheme { THEME_POWER_PLANT = 0, THEME_INDUSTRIAL = 1, THEME_OUTDOOR = 2, THEME_SCHOOL = 3 };

struct GapInfo;

/** A size a park can have, in squares. */
struct ParkSize
{
    Sint32 X;
    Sint32 Z;
};
/** Sides of a park of each size. */
extern ParkSize GridSizeMap[];

/** Number of the first gap of a park. */
enum { FirstParkGap = 2700 };

/** Points of the gaps a player can make. */
extern Sint32 EditorGapPoints[];

/** The theme of the park, an EEditorTheme, its squares, its gaps and its sides. */
extern Sint32 GenerateThemeNumber;
extern GridCell **GenerateMap;
extern GapInfo *GenerateGapTable;
extern Sint32 GridSizeX;
extern Sint32 GridSizeZ;
/** Entry of the table of sizes. */
extern Sint32 GridSizeIndex;
/** What each theme makes of the rail materials from FirstSwapMaterial on. */
extern Uint8 EditorSwapRailMaterial[][EditorThemeCount];

/** Whether the level is a park made by the player. */
extern Sint32 GEditedPark;

/** Height below which a skater is in the pool of a park. */
extern Sint32 SKATER_IN_POOL_Y;
/** Region of the level made from the park. */
extern Sint32 GenerateRegion;
/** What the memory of the park holds, one of EMapState. */
extern Sint32 GenerateMapState;
/** Whether there is no park to skate in. */
extern bool EmptyCustomPark;
/** Models of the level made from the park, and how many of them are pieces and floor. */
extern Sint32 GNumOutModels;
extern Sint32 GNumEdModels;
/** Whether the skater is below the water of a pool. */
extern Sint32 SkaterInPool;
/** Whether the editor shows how much memory and how many faces are left. The name is a best guess. */
extern Uint8 GShowEditorResources;

/** Get memory for the squares and the gaps of a park, unless there is some already. */
void EditorGlobal_ReserveMapMemory(void);
/** Give that memory back. */
void EditorGlobal_FreeMapMemory(void);
/** Load the editor's code. */
void EditorGlobal_LoadModule(void);
/** Throw the editor's code away. */
void EditorGlobal_UnloadModule(void);
/** Numbers of the functions that the editor's code offers. */
enum EEditorFunction { ED_LAUNCH_EDITOR, ED_GENERATE_PARK, ED_UNLOAD_PARK, ED_GENERATE_SAVE_BUFFER };
/** Call one of the editor's functions by number. */
void EditorGlobal_CallModuleFunction(Sint32 function, Uint32 *pData);
/** Move the water of the pools forward in the drawing order when the skater goes in, and back after that. */
void ChangePoolPushback(bool in_pool, Sint32 region);
/** Get memory for the level made from a park. */
void *EditorGlobal_NewBuffer(Sint32 size, Sint32 which_buffer);
/** Name the park, or call it empty if there is no name. */
void SetParkNameOrEmpty(const char *pName, bool notOnCard);

/** Loads or saves a park, on a memory card or on the programmers' PC. */
struct ParkLoader : CClass
{
    enum EType { LOAD_PC, MEMORY_CARD, SAVE_PC };
    enum ESource { FROM_PC, FROM_CARD };
    enum EResult { BUSY, DONE, CANCELED };
    enum { ParkFileCount = 50 };

    Sint32 mSource;
    bool mSaving;
    Sint32 mResult;
    Sint32 mPadNumber;
    Uint32 *mpPark;
    Sint32 mSize;
    TextMenuWrapper *mpMenu;
    /** The file with the names of the parks, and where each one starts. */
    char *mpNameFile;
    char *mNames[ParkFileCount];

    /** Open the memory card screen, or a menu with the parks on the PC. */
    ParkLoader(Sint32 type, Uint32 *pPark, Sint32 size, Sint32 padNumber);
    /** Close the menu or the memory card screen. */
    ~ParkLoader();
    /** Draw the menu or the memory card screen. */
    void draw();
    /** Read the pads and return BUSY, or DONE or CANCELED once the player has decided. */
    Sint32 update();

private:
    /** Read the names of the parks on the PC. */
    void ReadNames();
};

#endif // EDITORGLOBAL_INC_H
