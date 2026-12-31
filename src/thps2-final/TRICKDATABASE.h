// The tricks a skater can choose from, and the button combinations for them.
#ifndef TRICKDATABASE_INC_H
#define TRICKDATABASE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

struct STrickConfig;

/** Kinds of tricks, as flags. */
enum ETrickKind {
    /** For the skater it belongs to alone. */
    FLAG_ONE_SKATER = 8,
    /** Offered once the secret skater or costume is unlocked. */
    FLAG_MCSQUEEB = 0x10,
    FLAG_OFFICERDICK = 0x20,
    FLAG_CARRERA = 0x40,
    FLAG_SPIDERMAN = 0x80,
    FLAG_GRAB = 0x100,
    FLAG_FLIP = 0x200,
    FLAG_GRIND = 0x800,
    /** Always on its combination, and ahead of the others. */
    FLAG_FIXED = 0x1000,
    FLAG_MANUAL = 0x2000,
    FLAG_LIP = 0x4000,
    FLAG_SPECIAL = 0x8000
};

/** Buttons and directions of a combination. */
enum ETrickButton { PAD_U = 1, PAD_D, PAD_L, PAD_R, PAD_UL, PAD_UR, PAD_DL, PAD_DR, PAD_GRAB, PAD_KICK, PAD_JUMP, PAD_GRIND, PAD_L2 = 14, PAD_R2 = 16 };

/** One trick of the game. */
struct SGenericTrick
{
    char Name[32];
    /** Place of the trick's script in the trick file. */
    Sint16 Address;
    /** Price in dollars; some are free. */
    Uint16 Cost;
    /** Kinds of combination that can hold the trick. */
    Uint16 Flags;
    /** Kind and timing of the trick, as the trick tables hold them. */
    Uint16 Timing;
};

/** A combination of up to three buttons. */
struct SPlayerTrick
{
    enum { MAX_TRICKPRESSES = 3 };

    Uint16 NumPresses;
    Uint16 Press[MAX_TRICKPRESSES];
    /** Kinds of trick that fit on it. */
    Uint16 Flags;
    /** The trick, or the rank of a combination that can be assigned. */
    Sint16 Address;
};

/** Combinations that can be assigned; the list ends at a count of zero. */
extern SPlayerTrick ButtonCodes[];
extern SPlayerTrick SpecialCodes[];

/** Number of a trick or a combination that is not in the lists. */
enum { TrickNotFound = -1, ComboNotFound = -1 };

/** Every trick that can be put on a button combination. */
struct TrickDatabase : CClass
{
    enum { MaxTricks = 128, NormalComboCount = 43, ComboRanks = 4 };
    /** Most combinations in the trick table of a skater. */
    enum { MaxTableCombos = 256 };
    /** For measuring: most tricks of one kind, and the animations of the game. */
    enum { MaxMeasuredTricks = 256, MaxAnims = 256 };

    /** Collect the tricks of the trick file. */
    TrickDatabase();
    /** Release the trick file if the constructor loaded it. */
    virtual ~TrickDatabase();

    /** Read a trick's name and price from its script and add it. */
    SGenericTrick *process_generic_trick(Uint8 *script, Sint16 code, Sint32 flags, Sint16 timing);
    /** Add a trick, or mark the one already listed as special. */
    SGenericTrick *add_generic_trick(char *name, Sint32 flags, Sint32 cost, Sint16 code, Sint16 timing);
    /** Give a skater the tricks the skater comes with. */
    void PurchaseDefaultTricks(Sint32 skaterID, bool mcsqueeb);
    /** Put a skater's own tricks on their combinations. */
    void AssignDefaultTricks(Sint32 skaterID, bool mcsqueeb);
    /** Find a trick by its place in the trick file. */
    SGenericTrick *FindTrick(Sint16 address);
    /** Find the number of a trick by its place in the trick file. */
    Sint32 TrickIndex(Sint16 address);
    /** Read a table of tricks into a list of combinations. */
    Sint32 BuildComboList(SPlayerTrick *pTrickList, Sint16 *pKeys, Sint32 maxTricks);
    /** Write a list of combinations as text. */
    void PrintComboList(SPlayerTrick *pTrickList, Sint32 count);
    /** Find an assignable combination by its buttons. */
    Sint32 get_normal_combo_index(Uint16 count, Uint16 *buttons);
    /** Find a combination for special tricks by its buttons. */
    Sint32 get_special_combo_index(Uint16 count, Uint16 *buttons);
    /** Return the number of buttons of an assignable combination. */
    Sint32 get_num_presses(Sint32 combo);
    /** Return the number of assignable combinations. */
    Sint32 get_num_assignables();
    /** Return one of the buttons of an assignable combination. */
    Sint32 get_assigned_trick_code(Sint32 combo, Sint32 button);
    /** Write the tricks of one kind that the player cannot move. */
    Sint16 *write_nonassignable_tricks(Sint16 *pTrickBuffer, SPlayerTrick *pTrickList, Sint32 count, Uint16 kind);
    /** Write the tricks of one kind and rank that the player has assigned. */
    Sint16 *write_assignable_tricks(Sint16 *pTrickBuffer, STrickConfig *config, Uint16 kind, Sint32 rank);
    /** Write the player's special tricks. */
    Sint16 *write_special_tricks(Sint16 *pTrickBuffer, STrickConfig *config, SPlayerTrick *pTrickList, Sint32 count);
    /** Write the trick table of a player's skater. */
    void WriteTricksTable(Sint32 player, Sint16 *pTrickBuffer);
    /** Return the number of tricks. */
    Sint32 GetTrickCount();
    /** Return a trick by its number. */
    SGenericTrick *GetTrick(Sint32 index);

    /** Measure the memory the animations of the tricks take. */
    void PrintWorstCaseTricks();
    /** Measure the animations of one trick. */
    Sint32 get_anim_size(Uint8 *pTrickData);
    /** Measure one animation. */
    Sint32 get_anim_size(Sint32 animID);
    /** Add up the sizes of the tricks with the largest animations. */
    Sint32 print_biggest_size(SGenericTrick **pTrickList, Sint32 count, Sint32 numSearch);

    SGenericTrick mTrickList[MaxTricks];
    Sint32 mCount;
    Sint32 mLoaded;
};

/** Write the trick tables of the skaters in the game. */
void UpdateTrickTables();

#endif // TRICKDATABASE_INC_H
