// The skater, costume and guest skater of each player.
#ifndef PLAYERS_INC_H
#define PLAYERS_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "SCHARACTERPROGRESS.h"
#include "SCUSTOMSKATER.h"
#include "STATS.h"

/** The first skater of the list. */
enum { TonyHawk = 0 };

/** Stands for no skater where a skater's number is expected. */
enum { NoSkater = -1 };

/** Count the costumes a skater can wear. */
Sint32 num_costumes(Sint32 skater);

/** Which skaters the players have chosen. */
struct SkaterManager : CClass
{
    enum { MAX_MULTIPLAYER = 8 };

    /** What one player has chosen. */
    struct SChoice
    {
        Sint32 SkaterID;
        /** Slot of a skater the player built. */
        Sint32 CustomSkaterID;
        Sint32 Costume;
    };

    /** A built skater used by one player without being in the career. */
    struct SGuest
    {
        Sint32 Active;
        STrickConfig Tricks;
        SCustomInfo Skater;
    };

    SkaterManager();
    virtual ~SkaterManager();

    /** Choose the player the short forms below apply to. */
    void EditThisSkater(Sint32 player);
    Sint32 GetSkaterID();
    Sint32 GetCostumeID();
    Sint32 GetCustomSkaterID();
    Sint32 GetSkaterID(Sint32 player);
    Sint32 GetCostumeID(Sint32 player);
    /** Choose a skater, in the costume it wore last. */
    void SetSkaterID(Sint32 skater);
    void SetSkaterID(Sint32 player, Sint32 skater);
    /** Set a player's costume, optionally going back to the first one after the last. */
    void SetCostumeID(Sint32 player, Sint32 costume, Sint32 wrap);
    /** Choose the slot of a player's built skater. */
    void SetCustomSlot(Sint32 player, Sint32 slot);
    /** Return the player whose skater is chosen in a two-player mode, or 0. The name is a best guess. */
    Sint32 GetPlayerForMode(Sint32 gameMode);
    /** Return the costume last worn by a skater. */
    Sint32 GetPreferredCostume(Sint32 skater);
    /** Would print the guests, going by its name; it is empty. */
    void PrintLoadBuffer();
    /** Send every guest, or the current player's, away. */
    void ClearLoadBuffer();
    void ClearLoadBufferSlot();
    /** Make the skater in a slot the current player's guest. */
    void SetLoadBuffer(Sint32 slot);
    /** Write the name of a player's skater. */
    void GetSkaterName(Sint32 player, char *name);
    /** Return the picture file of a player's skater. */
    char *GetPortraitName(Sint32 player);
    /** Test whether a player has a guest. */
    Sint32 UsesLoadBufferSlot(Sint32 player);
    /** Exchange a guest with the built skater in the slot of the same number. */
    void SwapLoadBuffer(Sint32 slot);
    /** Return the tricks of a player's guest. */
    STrickConfig *GetTrickConfig(Sint32 player);

    SChoice mChoice[MAX_MULTIPLAYER];
    /** The current player. */
    Sint32 mPlayer;
    /** The costume each skater wore last. */
    Sint32 mCostume[SkaterStatsCount];
    SGuest mGuest[MAX_MULTIPLAYER];
};

/** The choices in use. */
extern SkaterManager FrontEnd2_SkaterManager;

/** Name, looks and skills of the skater that the current player builds or changes. */
#define CURRENT_CUSTOM_SKATER GCareer.CustomSkaterInfo[FrontEnd2_SkaterManager.GetCustomSkaterID()]

/** File of a skater's costume, and that of its smaller model for two players. */
char *GetPSXName(Sint32 skater, Sint32 costume);
char *Skater_GetCostumeName2(Sint32 skater, Sint32 costume);

/** Return the slot of a built skater. */
Sint32 GetCustomSkaterSlotIndex(Sint32 skater);

/** Return the skater number of a slot for built skaters. */
Sint32 GetCustomSkaterIndex(Sint32 slot);

/**
 * The player whose turn it is to choose a skater. Once all have chosen it is the number
 * of players, which a contest goes by.
 */
extern Sint32 GActivePlayer;

/** The pad that works the menus at the moment. The name is a best guess. */
extern Sint32 GActivePad;

/** Where the list of skaters was left. */
extern Sint32 PlayerSelect_State;

/** Start choosing skaters with the first player. */
void PlayerSelect_ClearState(void);

/** Player for Get_Selected_Skater in games that know only one. */
enum { OnlyPlayer = -1 };

/** Return the skater of a player; OnlyPlayer stands for the first. */
Sint32 Get_Selected_Skater(Sint32 player);

/** Choose the skater of a player; OnlyPlayer stands for the first. */
void Set_Selected_Skater(Sint32 skaterID, Sint32 player);

/** Move the first player's choice along the list of skaters. The name is a best guess. */
void Change_Selected_Skater(Sint32 amount);

#endif // PLAYERS_INC_H
