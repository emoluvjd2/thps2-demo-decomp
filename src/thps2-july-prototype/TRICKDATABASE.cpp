// TRICKDATABASE.cpp -- Every trick of the game, the combinations a player can
// put them on, and the trick tables made from a player's choices.

#include "TYPES.h"
#include "globals.h"
#include "TRICKDATABASE.h"
#include "TRICKSCRIPT.h"
#include "PHYSICS.h"
#include "MAIN.h"
#include "CAREER.h"
#include "PLAYERS.h"
#include "SCHARACTERPROGRESS.h"
#include "DEFAULTANIMATIONS.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
#include "SPOOL.h"
#include "STRLIB.h"
#include "MEM.h"

#include <STDDEF.H>
#include <STDIO.H>

/** Price of a trick whose script gives none. */
enum { DEFAULT_TRICK_COST = 123 };

// clang-format off
/**
 * Combinations an ordinary trick can be put on: how many buttons, the buttons, the
 * kinds of trick that fit. The last number ranks those of a kind: lower ones come first
 * in the trick table, so that longer combinations are tested before the shorter ones
 * they contain.
 */
SPlayerTrick ButtonCodes[] = {
    {2, {PAD_U, PAD_GRIND}, FLAG_LIP, 0},
    {2, {PAD_R, PAD_GRIND}, FLAG_LIP, 0},
    {2, {PAD_D, PAD_GRIND}, FLAG_LIP, 0},
    {2, {PAD_L, PAD_GRIND}, FLAG_LIP, 0},
    {3, {PAD_U, PAD_U, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_D, PAD_D, PAD_GRIND}, FLAG_GRIND, 0},
    {2, {PAD_U, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_UR, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 2},
    {2, {PAD_R, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_DR, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 2},
    {2, {PAD_D, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_DL, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 2},
    {2, {PAD_L, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_UL, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 2},
    {2, {PAD_U, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_UR, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 2},
    {2, {PAD_R, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_DR, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 2},
    {2, {PAD_D, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_DL, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 2},
    {2, {PAD_L, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 3},
    {2, {PAD_UL, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 2},
    {3, {PAD_U, PAD_U, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 1},
    {3, {PAD_R, PAD_R, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 1},
    {3, {PAD_D, PAD_D, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 1},
    {3, {PAD_L, PAD_L, PAD_KICK}, FLAG_GRAB | FLAG_FLIP, 1},
    {3, {PAD_U, PAD_U, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 1},
    {3, {PAD_R, PAD_R, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 1},
    {3, {PAD_D, PAD_D, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 1},
    {3, {PAD_L, PAD_L, PAD_GRAB}, FLAG_GRAB | FLAG_FLIP, 1},
    {0, {0}, 0, 0}
};

/** Combinations a special trick can be put on, with the same columns. */
SPlayerTrick SpecialCodes[] = {
    {3, {PAD_U, PAD_R, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_U, PAD_D, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_U, PAD_L, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_R, PAD_U, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_R, PAD_D, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_R, PAD_L, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_D, PAD_U, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_D, PAD_R, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_D, PAD_L, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_L, PAD_U, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_L, PAD_R, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_L, PAD_D, PAD_GRIND}, FLAG_GRIND, 0},
    {3, {PAD_U, PAD_R, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_U, PAD_D, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_U, PAD_L, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_R, PAD_U, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_R, PAD_D, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_R, PAD_L, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_D, PAD_U, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_D, PAD_R, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_D, PAD_L, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_L, PAD_U, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_L, PAD_R, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_L, PAD_D, PAD_KICK}, FLAG_FLIP, 0},
    {3, {PAD_U, PAD_R, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_U, PAD_D, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_U, PAD_L, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_R, PAD_U, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_R, PAD_D, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_R, PAD_L, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_D, PAD_U, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_D, PAD_R, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_D, PAD_L, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_L, PAD_U, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_L, PAD_R, PAD_GRAB}, FLAG_GRAB, 0},
    {3, {PAD_L, PAD_D, PAD_GRAB}, FLAG_GRAB, 0},
    {0, {0}, 0, 0}
};
// clang-format on

/** Name of a trick whose script gives none. */
static char *DEFAULT_TRICK_NAME = "Unknown trick";

/**
 * Collect the tricks from the trick file's list of all tricks.
 */
TrickDatabase::TrickDatabase()
{
    mCount = 0;
    mLoaded = EnsureGTricksLoaded();

    // Goes through the skaters without doing anything.
    for (Sint32 skater = 0; skater < SkaterStatsCount; skater++)
    {
    }

    Sint16 *table = GAllTricks;
    while (*table)
    {
        Sint16 count = *table++;
        table += count;

        Sint32 flags = 0;
        switch (table[-1])
        {
        case PAD_KICK: flags = FLAG_FLIP; break;
        case PAD_GRAB: flags = FLAG_GRAB; break;
        case PAD_GRIND: flags = FLAG_GRIND; break;
        case PAD_U:
        case PAD_D: flags = FLAG_MANUAL; break;
        }

        Sint16 code = *table++;
        Sint16 timing = *table++;
        process_generic_trick(GTricks + code, code, flags, timing);
    }
}

/**
 * Release the trick file if the constructor loaded it.
 */
TrickDatabase::~TrickDatabase()
{
    if (mLoaded) UnloadGTricks();
}

/**
 * Take the marks out of a trick's name.
 *
 * @param name       Name, changed in place. Loses its curly braces.
 * @param anySide    Take the leading "fs " or "bs " away too.
 */
static void clean_trick_name(char *name, Sint32 anySide)
{
    Sint32 length = 0;
    Sint32 i = 0;
    char *p = name;

    while (i < strlen(name))
    {
        if (anySide && (*p == 'f' || *p == 'b') && p[1] == 's' && p[2] == ' ' && i < 2)
        {
            p += 3;
            i += 3;
        }
        else
        {
            if (*p != '{' && *p != '}') name[length++] = *p;
            p++;
            i++;
        }
    }
    name[length] = 0;
}

/**
 * Read what a trick's script says about it and add the trick.
 *
 * @param script  The trick's script.
 * @param code    Place of the script in the trick file.
 * @param flags   Kinds of combination the trick fits on.
 * @param timing  Kind and timing from the trick table.
 * @return The trick's entry.
 */
SGenericTrick *TrickDatabase::process_generic_trick(Uint8 *script, Sint16 code, Sint32 flags, Sint16 timing)
{
    char name[32];
    Sint32 named = 0;
    Sint32 listNamed = 0;
    Sint32 costCount = 0;
    Sint32 cost = DEFAULT_TRICK_COST;

    strcpy(name, DEFAULT_TRICK_NAME);
    while (*script != TRICK_EXIT)
    {
        if (*script == TRICK_SET_NAME && !named)
        {
            char *text = (char *)script + 1;
            LowerCase(text);
            strcpy(name, text);
            clean_trick_name(name, flags & FLAG_GRIND);
            named = 1;
        }
        else if (*script == TRICK_SETLISTNAME && !listNamed)
        {
            char *text = (char *)script + 1;
            LowerCase(text);
            strcpy(name, text);
            clean_trick_name(name, flags & FLAG_GRIND);
            listNamed = 1;
            named = 1;
        }
        else if (*script == TRICK_COST)
        {
            Uint8 *p = script + 1;
            cost = GetWord(p);
            costCount++;
        }
        else if (*script == TRICK_SETLISTFLAGS)
        {
            Uint8 *p = script + 1;
            flags |= GetWord(p);
        }
        script = Trick_Skip(script);
    }
    if (costCount > 1) printf("Warning:  Cost listed %d times for %s", costCount, name);
    return add_generic_trick(name, flags, cost, code, timing);
}

/**
 * Add a trick to the list. A trick already listed becomes a special trick if
 * the new entry is one.
 *
 * @return The trick's entry.
 */
SGenericTrick *TrickDatabase::add_generic_trick(char *name, Sint32 flags, Sint32 cost, Sint16 code, Sint16 timing)
{
    SGenericTrick *trick = FindTrick(code);
    if (trick)
    {
        if ((timing & FLAG_SPECIAL) && !(trick->Flags & FLAG_SPECIAL))
        {
            trick->Flags |= FLAG_SPECIAL;
            trick->Timing |= FLAG_SPECIAL;
        }
    }
    else
    {
        trick = &mTrickList[mCount];
        strcpy(trick->Name, name);
        trick->Cost = cost;
        trick->Flags = flags;
        trick->Address = code;
        trick->Timing = timing;
        mCount++;
    }

    if (trick->Timing & FLAG_GRIND) trick->Flags |= FLAG_GRIND;
    if (trick->Timing & FLAG_LIP)
    {
        trick->Flags |= FLAG_LIP;
        trick->Flags &= ~FLAG_GRIND;
    }
    if (trick->Timing & FLAG_SPECIAL) trick->Flags |= FLAG_SPECIAL;
    if (trick->Timing & FLAG_MANUAL) trick->Flags |= FLAG_MANUAL;
    if (trick->Timing & FLAG_FIXED) trick->Flags |= FLAG_FIXED;
    return trick;
}

/**
 * Print every trick, with a warning for those whose scripts give no name. Nothing
 * calls it. The name is a best guess.
 */
void TrickDatabase::PrintTrickList()
{
    for (Sint32 i = 0; i < mCount; i++)
    {
        SGenericTrick *trick = &mTrickList[i];
        printf("%sTRICK #%3d: %s %04x %04x %04x $%d\n", (trick->Flags & FLAG_SPECIAL) ? "SPECIAL " : "", i, trick->Name, trick->Address, trick->Flags, trick->Timing, trick->Cost);
        if (!strcmp(trick->Name, DEFAULT_TRICK_NAME)) printf("WARNING:  Unspecified name for trick %s\n", trick->Name);
    }
}

/**
 * Give a skater the tricks in the skater's own table for nothing.
 *
 * @param skaterID  Skater number.
 */
void TrickDatabase::PurchaseDefaultTricks(Sint32 skaterID)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(skaterID);
    Sint16 *table = TrickTable(GTricksKeys[skaterID]);

    while (*table)
    {
        Sint16 count = *table++;
        table += count;
        Sint16 code = *table++;
        if (FindTrick(code)) Career_PurchaseTrick(progress, TrickIndex(code), 0);
        table++;
    }
}

/**
 * Put the tricks of a skater's own table on their combinations.
 *
 * @param skaterID  Skater number.
 */
void TrickDatabase::AssignDefaultTricks(Sint32 skaterID)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(skaterID);

    for (Sint32 i = 0; i < NormalComboCount; i++)
        progress->Tricks.AssignedTricks[i] = NO_TRICK;

    Sint16 *table = TrickTable(GTricksKeys[skaterID]);
    while (*table)
    {
        SPlayerTrick combo;
        combo.NumPresses = *table++;
        for (Sint32 i = 0; i < combo.NumPresses; i++)
            combo.Press[i] = *table++;
        combo.Address = *table++;
        Sint16 timing = *table++;
        FindTrick(combo.Address); // nothing is done with the trick
        if (!(timing & FLAG_SPECIAL))
        {
            Sint32 index = get_normal_combo_index(combo.NumPresses, combo.Press);
            if (index != ComboNotFound) Career_AssignTrick(progress, index, TrickIndex(combo.Address));
        }
    }

    for (Sint32 i = 0; i < NUMSPECIALS; i++)
        progress->Tricks.SpecialTricks[i] = NO_TRICK;

    table = TrickTable(GTricksKeys[skaterID]);
    while (*table)
    {
        SPlayerTrick combo;
        combo.NumPresses = *table++;
        for (Sint32 i = 0; i < combo.NumPresses; i++)
            combo.Press[i] = *table++;
        combo.Address = *table++;
        Sint16 timing = *table++;
        FindTrick(combo.Address); // nothing is done with the trick
        if (timing & FLAG_SPECIAL)
        {
            Sint32 index = get_special_combo_index(combo.NumPresses, combo.Press);
            Sint32 trick = TrickIndex(combo.Address);
            if (index != ComboNotFound) Career_AssignSpecialTrick(progress, index, trick);
        }
    }
}

/**
 * Find a trick by its place in the trick file.
 *
 * @return The trick, or 0 if it is not listed.
 */
SGenericTrick *TrickDatabase::FindTrick(Sint16 address)
{
    for (Sint32 i = 0; i < mCount; i++)
    {
        SGenericTrick *trick = &mTrickList[i];
        if (address == trick->Address) return trick;
    }
    return 0;
}

/**
 * Find a trick's number by its place in the trick file.
 *
 * @return The number, or -1 if the trick is not listed.
 */
Sint32 TrickDatabase::TrickIndex(Sint16 address)
{
    for (Sint32 i = 0; i < mCount; i++)
    {
        if (address == mTrickList[i].Address) return i;
    }
    return TrickNotFound;
}

/**
 * Read a trick table into a list of combinations.
 *
 * @param pTrickList  Receives the combinations.
 * @param pKeys       Trick table, up to a count of zero.
 * @param maxTricks   Size of the list; not checked.
 * @return Number of combinations read.
 */
Sint32 TrickDatabase::BuildComboList(SPlayerTrick *pTrickList, Sint16 *pKeys, Sint32 maxTricks)
{
    Sint32 n = 0;

    while (*pKeys)
    {
        SPlayerTrick *combo = &pTrickList[n];
        Sint16 count = *pKeys++;
        combo->NumPresses = count;
        for (Sint32 i = 0; i < count; i++)
            combo->Press[i] = *pKeys++;
        combo->Address = *pKeys++;
        combo->Flags = FindTrick(combo->Address)->Flags;
        pKeys++;
        n++;
    }
    return n;
}

/**
 * Print each combination of a list and the trick that is on it. Nothing calls it.
 */
void TrickDatabase::PrintComboList(SPlayerTrick *pTrickList, Sint32 count)
{
    for (Sint32 i = 0; i < count; i++)
    {
        char name[32];
        char button[32];
        SPlayerTrick *combo = &pTrickList[i];
        SGenericTrick *trick = FindTrick(combo->Address);

        if (trick)
            strcpy(name, trick->Name);
        else
            strcpy(name, "????");

        printf("PLAYER TRICK #%3d: %s %04x {", i, name, combo->Address);
        for (Sint32 j = 0; j < combo->NumPresses; j++)
        {
            switch (combo->Press[j])
            {
            case PAD_U: sprintf(button, "U"); break;
            case PAD_UR: sprintf(button, "UR"); break;
            case PAD_R: sprintf(button, "R"); break;
            case PAD_DR: sprintf(button, "DR"); break;
            case PAD_D: sprintf(button, "D"); break;
            case PAD_DL: sprintf(button, "DL"); break;
            case PAD_L: sprintf(button, "L"); break;
            case PAD_UL: sprintf(button, "UL"); break;
            case PAD_KICK: sprintf(button, "K"); break;
            case PAD_GRAB: sprintf(button, "G"); break;
            case PAD_GRIND: sprintf(button, "Gr"); break;
            case PAD_JUMP: sprintf(button, "J"); break;
            }
            printf(" %s", button);
        }
        printf(" } %04x\n", trick->Timing);
    }
}

/**
 * Find an ordinary combination by its buttons.
 *
 * @return Number of the combination, or -1 if a trick cannot be put on it.
 */
Sint32 TrickDatabase::get_normal_combo_index(Uint16 count, Uint16 *buttons)
{
    for (Sint32 i = 0; i < NormalComboCount; i++)
    {
        if (!ButtonCodes[i].NumPresses) break;
        if (ButtonCodes[i].NumPresses == count)
        {
            bool same = true;
            for (Sint32 j = 0; j < count; j++)
            {
                if (buttons[j] != ButtonCodes[i].Press[j]) same = false;
            }
            if (same) return i;
        }
        // Never true here: the loop has already ended at the count of zero.
        if (!ButtonCodes[i].NumPresses) return ComboNotFound;
    }
    return ComboNotFound;
}

/**
 * Find a special combination by its buttons.
 *
 * @return Number of the combination, or -1 if there is none.
 */
Sint32 TrickDatabase::get_special_combo_index(Uint16 count, Uint16 *buttons)
{
    Sint32 i = 0;
    while (1)
    {
        if (!SpecialCodes[i].NumPresses) break;
        if (SpecialCodes[i].NumPresses == count)
        {
            bool same = true;
            for (Sint32 j = 0; j < count; j++)
            {
                if (buttons[j] != SpecialCodes[i].Press[j]) same = false;
            }
            if (same) return i;
        }
        i++;
    }
    return ComboNotFound;
}

/** Return the number of buttons in an ordinary combination. */
Sint32 TrickDatabase::get_num_presses(Sint32 combo)
{
    SPlayerTrick *entry = &ButtonCodes[combo];
    return entry->NumPresses;
}

/** Return the number of ordinary combinations. */
Sint32 TrickDatabase::get_num_assignables()
{
    Sint32 count;
    for (count = 0; count < NormalComboCount; count++)
    {
        if (!ButtonCodes[count].NumPresses) break;
    }
    return count;
}

/** Return one of the buttons in an ordinary combination. */
Sint32 TrickDatabase::get_assigned_trick_code(Sint32 combo, Sint32 button)
{
    SPlayerTrick *entry = &ButtonCodes[combo];
    return entry->Press[button];
}

/**
 * Write the tricks of a skater's own table that are on combinations the
 * player cannot change.
 *
 * @param pTrickBuffer  Trick table being written.
 * @param pTrickList    The skater's own tricks.
 * @param count         Number of them.
 * @param kind          Kind of trick to write.
 * @return End of the table.
 */
Sint16 *TrickDatabase::write_nonassignable_tricks(Sint16 *pTrickBuffer, SPlayerTrick *pTrickList, Sint32 count, Uint16 kind)
{
    for (Sint32 i = 0; i < count; i++)
    {
        SPlayerTrick *combo = &pTrickList[i];
        if (combo->Flags & FLAG_SPECIAL) continue;
        if (get_normal_combo_index(combo->NumPresses, combo->Press) != ComboNotFound) continue;
        if (combo->Flags & kind)
        {
            *pTrickBuffer++ = combo->NumPresses;
            for (Sint32 j = 0; j < combo->NumPresses; j++)
                *pTrickBuffer++ = combo->Press[j];
            *pTrickBuffer++ = combo->Address;
            *pTrickBuffer++ = FindTrick(combo->Address)->Timing;
        }
    }
    return pTrickBuffer;
}

/**
 * Write the tricks the player has put on ordinary combinations.
 *
 * @param pTrickBuffer  Trick table being written.
 * @param config        The player's choices.
 * @param kind          Kind of combination to write.
 * @param rank          Rank of the combinations; longer ones come first.
 * @return End of the table.
 */
Sint16 *TrickDatabase::write_assignable_tricks(Sint16 *pTrickBuffer, STrickConfig *config, Uint16 kind, Sint32 rank)
{
    Sint32 combos = get_num_assignables();

    for (Sint32 i = 0; i < combos; i++)
    {
        SPlayerTrick *combo = &ButtonCodes[i];
        if ((combo->Flags & kind) && combo->Address == rank)
        {
            if (config->AssignedTricks[i] != NO_TRICK)
            {
                SGenericTrick *trick = GetTrick(config->AssignedTricks[i]);
                Sint32 length = get_num_presses(i);
                *pTrickBuffer++ = length;
                for (Sint32 j = 0; j < length; j++)
                    *pTrickBuffer++ = get_assigned_trick_code(i, j);
                *pTrickBuffer++ = trick->Address;
                *pTrickBuffer++ = trick->Timing;
            }
        }
    }
    return pTrickBuffer;
}

/**
 * Write the player's special tricks.
 *
 * @param pTrickBuffer  Trick table being written.
 * @param config        The player's choices.
 * @param pTrickList    The skater's own tricks; not used.
 * @param count         Number of them; not used.
 * @return End of the table.
 */
Sint16 *TrickDatabase::write_special_tricks(Sint16 *pTrickBuffer, STrickConfig *config, SPlayerTrick *pTrickList, Sint32 count)
{
    for (Sint32 i = 0; i < NUMSPECIALS; i++)
    {
        if (config->SpecialTricks[i] != NO_TRICK)
        {
            SPlayerTrick *combo = &SpecialCodes[config->SpecialKeyCombo[i]];
            *pTrickBuffer++ = combo->NumPresses;
            for (Sint32 j = 0; j < combo->NumPresses; j++)
                *pTrickBuffer++ = combo->Press[j];
            SGenericTrick *trick = GetTrick(config->SpecialTricks[i]);
            *pTrickBuffer++ = trick->Address;
            *pTrickBuffer++ = trick->Timing;
        }
    }
    return pTrickBuffer;
}

/**
 * Write the trick table of a player's skater: the skater's own fixed tricks
 * and the tricks the player has chosen, kind by kind.
 *
 * @param player        Player number.
 * @param pTrickBuffer  Receives the table.
 */
void TrickDatabase::WriteTricksTable(Sint32 player, Sint16 *pTrickBuffer)
{
    SPlayerTrick combos[MaxTableCombos];
    STrickConfig *config;
    Sint32 skater;

    if (FrontEnd2_SkaterManager.UsesLoadBufferSlot(player))
    {
        skater = GetCustomSkaterIndex(0);
        config = FrontEnd2_SkaterManager.GetTrickConfig(player);
    }
    else
    {
        skater = FrontEnd2_SkaterManager.GetSkaterID(player);
        config = &Career_GetCharacterProgress(skater)->Tricks;
    }

    Sint32 count = BuildComboList(combos, TrickTable(GTricksKeys[skater]), MaxTableCombos);

    pTrickBuffer = write_nonassignable_tricks(pTrickBuffer, combos, count, FLAG_FIXED);
    for (Sint32 rank = 0; rank < ComboRanks; rank++)
        pTrickBuffer = write_assignable_tricks(pTrickBuffer, config, FLAG_FIXED, rank);

    pTrickBuffer = write_nonassignable_tricks(pTrickBuffer, combos, count, FLAG_GRIND);
    for (Sint32 rank = 0; rank < ComboRanks; rank++)
        pTrickBuffer = write_assignable_tricks(pTrickBuffer, config, FLAG_GRIND, rank);

    pTrickBuffer = write_special_tricks(pTrickBuffer, config, combos, count);

    pTrickBuffer = write_nonassignable_tricks(pTrickBuffer, combos, count, FLAG_MANUAL);
    for (Sint32 rank = 0; rank < ComboRanks; rank++)
        pTrickBuffer = write_assignable_tricks(pTrickBuffer, config, FLAG_MANUAL, rank);

    pTrickBuffer = write_nonassignable_tricks(pTrickBuffer, combos, count, FLAG_LIP);
    for (Sint32 rank = 0; rank < ComboRanks; rank++)
        pTrickBuffer = write_assignable_tricks(pTrickBuffer, config, FLAG_LIP, rank);

    pTrickBuffer = write_nonassignable_tricks(pTrickBuffer, combos, count, FLAG_GRAB | FLAG_FLIP);
    for (Sint32 rank = 0; rank < ComboRanks; rank++)
        pTrickBuffer = write_assignable_tricks(pTrickBuffer, config, FLAG_GRAB | FLAG_FLIP, rank);

    *pTrickBuffer = 0;
}

/** Return the number of tricks in the list. */
Sint32 TrickDatabase::GetTrickCount()
{
    return mCount;
}

/** Return a trick by its number in the list. */
SGenericTrick *TrickDatabase::GetTrick(Sint32 index)
{
    return &mTrickList[index];
}

/**
 * Write the trick tables of the skaters in the game from the players' choices.
 */
void UpdateTrickTables()
{
    TrickDatabase *database = new TrickDatabase;

    database->WriteTricksTable(0, GTrickTable1);
    if (GNumberOfPlayers == 2) database->WriteTricksTable(1, GTrickTable2);
    delete database;
}

/**
 * Print the memory that the animations take which are always loaded, and those of
 * the lip tricks, the flips and grabs, and the special tricks.
 */
void TrickDatabase::PrintWorstCaseTricks()
{
    SGenericTrick *tricks[MaxMeasuredTricks];
    Sint32 count;

    Sint32 region = Spool_PSX("sk2anim", FILE_PSX, 0, BIGHEAP);
    Spool_Sync();

    Sint32 total = 0;
    for (Sint16 *p = DefaultAnimations; *p != EndOfAnimations; p++)
        total += get_anim_size(*p);
    printf("DEFAULT ANIMS = %d bytes\n", total);

    printf("LIP TRICKS\n");
    count = 0;
    for (Sint32 i = 0; i < mCount; i++)
    {
        SGenericTrick *trick = &mTrickList[i];
        if ((trick->Flags & FLAG_LIP) && !(trick->Flags & FLAG_SPECIAL)) tricks[count++] = trick;
    }
    total += print_biggest_size(tricks, count, count);

    printf("FLIP/GRAB/MISCELLANEOUS TRICKS\n");
    count = 0;
    for (Sint32 i = 0; i < mCount; i++)
    {
        SGenericTrick *trick = &mTrickList[i];
        if ((trick->Flags & (FLAG_GRAB | FLAG_FLIP)) && !(trick->Flags & FLAG_SPECIAL)) tricks[count++] = trick;
    }
    total += print_biggest_size(tricks, count, count);

    printf("SPECIAL TRICKS\n");
    count = 0;
    for (Sint32 i = 0; i < mCount; i++)
    {
        SGenericTrick *trick = &mTrickList[i];
        if (trick->Flags & FLAG_SPECIAL) tricks[count++] = trick;
    }
    total += print_biggest_size(tricks, count, count);

    ClearRegion(region, 1, 0);
    printf("TOTAL SK2ANIM SIZE = (roughly) %d bytes\n", total);
}

/**
 * Measure the animations of a trick that are not always in memory.
 *
 * @param pTrickData  The trick's script.
 * @return Size in bytes.
 */
Sint32 TrickDatabase::get_anim_size(Uint8 *pTrickData)
{
    char name[32];
    Uint8 counted[MaxAnims];

    strcpy(name, DEFAULT_TRICK_NAME); // nothing is done with the name
    Sint32 size = 0;
    for (Sint32 i = 0; i < MaxAnims; i++)
        counted[i] = 0;
    for (Sint16 *p = DefaultAnimations; *p != EndOfAnimations; p++)
        counted[*p] = 1;

    while (*pTrickData != TRICK_EXIT)
    {
        if (*pTrickData == TRICK_ANIM)
        {
            Uint8 *p = pTrickData + 1;
            Sint32 anim = GetWord(p);
            if (!counted[anim])
            {
                size += get_anim_size(anim);
                counted[anim] = 1;
            }
        }
        pTrickData = Trick_Skip(pTrickData);
    }
    return size;
}

/**
 * Measure one animation of the skaters' animation file.
 *
 * @param animID  Animation number.
 * @return Size in bytes.
 */
Sint32 TrickDatabase::get_anim_size(Sint32 animID)
{
    Sint32 region = Spool_FindRegion("sk2anim");
    Uint32 *pAnimPSX = PSXRegion[region].pPSX;
    Uint32 *pAnimAnim = PSXRegion[region].pAnimFile;
    Uint16 *pAnimHierarchy = PSXRegion[region].pHierarchy;

    // The number of animations goes behind the file's header and the packet's.
    pAnimPSX += CFILE_ITEMS + PSXPacket_HeaderWords;
    Sint32 count = *pAnimAnim++;
    *pAnimPSX = count;

    Uint32 end;
    Uint32 start = pAnimAnim[animID * AnimEntry_Words];
    if (animID == count - 1)
        end = (Uint32)pAnimHierarchy;
    else
        end = pAnimAnim[(animID + 1) * AnimEntry_Words];
    return end - start;
}

/**
 * Sort tricks by the size of their animations, largest first, print the first
 * ones, and add up their sizes.
 *
 * @param pTrickList  Tricks, sorted in place.
 * @param count       Number of tricks.
 * @param numSearch   Number of tricks to add up.
 * @return Size in bytes.
 */
Sint32 TrickDatabase::print_biggest_size(SGenericTrick **pTrickList, Sint32 count, Sint32 numSearch)
{
    Sint32 sizes[MaxMeasuredTricks];
    Sint32 total = 0;
    bool unsorted;

    for (Sint32 i = 0; i < count; i++)
        sizes[i] = get_anim_size(GTricks + pTrickList[i]->Address);

    do
    {
        for (Sint32 i = 0; i < count - 1; i++)
        {
            if (sizes[i] < sizes[i + 1])
            {
                Sint32 size = sizes[i];
                sizes[i] = sizes[i + 1];
                sizes[i + 1] = size;
                SGenericTrick *trick = pTrickList[i];
                pTrickList[i] = pTrickList[i + 1];
                pTrickList[i + 1] = trick;
            }
        }

        unsorted = false;
        for (Sint32 i = 0; i < count - 1; i++)
        {
            if (sizes[i] < sizes[i + 1]) unsorted = true;
        }
    } while (unsorted);

    for (Sint32 i = 0; i < numSearch; i++)
    {
        printf("%d: name = %s size = %d\n", i, pTrickList[i]->Name, sizes[i]);
        total += sizes[i];
    }
    return total;
}
