// The skater, costume and guest skater of each player, and what a skater number
// stands for.

#include "TYPES.h"
#include "PLAYERS.h"
#include "CAREER.h"
#include "GAMEPREFERENCES.h"
#include "MAIN.h"
#include "MEM.h"
#include "STATS.h"
#include <STDIO.H>

/**
 * The choices in use.
 */
SkaterManager FrontEnd2_SkaterManager;

/**
 * Give every player the first skater in the first costume.
 */
SkaterManager::SkaterManager()
{
    for (Sint32 i = 0; i < MAX_MULTIPLAYER; i++)
    {
        mChoice[i].SkaterID = 0;
        mChoice[i].CustomSkaterID = 0;
        mChoice[i].Costume = 0;
    }
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        mCostume[i] = 0;
    mPlayer = 0;
}

/**
 * Nothing to release.
 */
SkaterManager::~SkaterManager()
{
}

/**
 * Choose the player the functions without a player number apply to.
 */
void SkaterManager::EditThisSkater(Sint32 player)
{
    mPlayer = player;
}

/**
 * Return the current player's skater.
 */
Sint32 SkaterManager::GetSkaterID()
{
    return mChoice[mPlayer].SkaterID;
}

/**
 * Return the current player's costume.
 */
Sint32 SkaterManager::GetCostumeID()
{
    return mChoice[mPlayer].Costume;
}

/**
 * Return the slot of the current player's built skater.
 */
Sint32 SkaterManager::GetCustomSkaterID()
{
    return mChoice[mPlayer].CustomSkaterID;
}

/**
 * Return a player's skater.
 */
Sint32 SkaterManager::GetSkaterID(Sint32 player)
{
    return mChoice[player].SkaterID;
}

/**
 * Return a player's costume.
 */
Sint32 SkaterManager::GetCostumeID(Sint32 player)
{
    return mChoice[player].Costume;
}

/**
 * Choose the current player's skater, in the costume it wore last.
 */
void SkaterManager::SetSkaterID(Sint32 skater)
{
    if (Stats[skater].Flags & SKATER_CUSTOM) mChoice[mPlayer].CustomSkaterID = GetCustomSkaterSlotIndex(skater);
    if (mChoice[mPlayer].SkaterID != skater)
    {
        mChoice[mPlayer].SkaterID = skater;
        mChoice[mPlayer].Costume = mCostume[skater];
    }
}

/**
 * Choose a player's skater, in the costume it wore last.
 */
void SkaterManager::SetSkaterID(Sint32 player, Sint32 skater)
{
    if (Stats[skater].Flags & SKATER_CUSTOM) mChoice[player].CustomSkaterID = GetCustomSkaterSlotIndex(skater);
    if (mChoice[player].SkaterID != skater)
    {
        mChoice[player].SkaterID = skater;
        mChoice[player].Costume = mCostume[skater];
    }
}

/**
 * Count the costumes a skater can wear, leaving out the locked ones.
 */
Sint32 num_costumes(Sint32 skater)
{
    Sint32 count = 0;

    for (Sint32 i = 0; i < SkaterCostumeCount; i++)
    {
        if (i == 2 && (Stats[skater].Flags & SKATER_COSTUME3_LOCKED)) break;
        if (i == 3 && (Stats[skater].Flags & SKATER_COSTUME4_LOCKED)) break;
        if (Stats[skater].Costumes[i].PSXName) count++;
    }
    return count;
}

/**
 * Dress a player's skater. With wrap set, a costume past the last one becomes the
 * first.
 */
void SkaterManager::SetCostumeID(Sint32 player, Sint32 costume, Sint32 wrap)
{
    Sint32 valid = costume < num_costumes(mChoice[player].SkaterID);

    if (wrap && !valid) costume = 0;
    mChoice[player].Costume = costume;
    mCostume[mChoice[player].SkaterID] = costume;
}

/**
 * Choose the slot of a player's built skater.
 */
void SkaterManager::SetCustomSlot(Sint32 player, Sint32 slot)
{
    mChoice[player].CustomSkaterID = slot;
}

/**
 * Return the costume a skater wore last.
 */
Sint32 SkaterManager::GetPreferredCostume(Sint32 skater)
{
    return mCostume[skater];
}

/**
 * Would print the guests, going by its name. It is empty.
 */
void SkaterManager::PrintLoadBuffer()
{
}

/**
 * Send every guest away; its player gets the first skater.
 */
void SkaterManager::ClearLoadBuffer()
{
    for (Sint32 i = 0; i < MAX_MULTIPLAYER; i++)
    {
        if (mGuest[i].Active) Set_Selected_Skater(0, i);
        mGuest[i].Active = 0;
    }
}

/**
 * Send the current player's guest away.
 */
void SkaterManager::ClearLoadBufferSlot()
{
    if (mGuest[mPlayer].Active) Set_Selected_Skater(0, mPlayer);
    mGuest[mPlayer].Active = 0;
}

/**
 * Make a copy of the built skater in a slot, with its tricks, the current player's
 * guest.
 */
void SkaterManager::SetLoadBuffer(Sint32 slot)
{
    mGuest[mPlayer].Active = 1;
    Mem_Copy(&mGuest[mPlayer].Tricks, &Career_GetCharacterProgress(GetCustomSkaterIndex(slot))->Tricks, sizeof(STrickConfig));
    Mem_Copy(&mGuest[mPlayer].Skater, &GCareer.CustomSkaterInfo[slot], sizeof(SCustomInfo));
}

/**
 * Write the name of a player's skater.
 */
void SkaterManager::GetSkaterName(Sint32 player, char *name)
{
    Sint32 skater = GetSkaterID(player);

    if (mGuest[player].Active)
        sprintf(name, "%s", mGuest[player].Skater.Name);
    else if (Stats[skater].Flags & SKATER_CUSTOM)
        sprintf(name, "%s", GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(skater)].Name);
    else
        sprintf(name, "%s", Stats[skater].Name);
}

/**
 * Return the file name of the portrait of a player's skater. The first skater has
 * another portrait for the third costume.
 */
char *SkaterManager::GetPortraitName(Sint32 player)
{
    static char *pYoungTonyPortraitName = "s2face17.bmp";
    Sint32 skater = GetSkaterID(player);

    if (mGuest[player].Active || (Stats[skater].Flags & SKATER_CUSTOM)) return Stats[GetCustomSkaterIndex(0)].PortraitName;
    if (skater == TonyHawk && GetCostumeID(player) == McSqueebCostume) return pYoungTonyPortraitName;
    return Stats[skater].PortraitName;
}

/**
 * Test whether a player has a guest.
 */
Sint32 SkaterManager::UsesLoadBufferSlot(Sint32 player)
{
    return mGuest[player].Active;
}

/**
 * Exchange a guest with the built skater in the slot of the same number.
 */
void SkaterManager::SwapLoadBuffer(Sint32 slot)
{
    Mem_Swap(&GCareer.CustomSkaterInfo[slot], &mGuest[slot].Skater, sizeof(SCustomInfo));
}

/**
 * Return the tricks of a player's guest.
 */
STrickConfig *SkaterManager::GetTrickConfig(Sint32 player)
{
    return &mGuest[player].Tricks;
}

/**
 * Test whether a player's skater rides with the left foot in front.
 */
Sint32 SkaterManager::IsRegularStance(Sint32 player)
{
    Sint32 skater = GetSkaterID(player);

    if (mGuest[player].Active) return mGuest[player].Skater.Stance == StanceRegular;
    if (Stats[skater].Flags & SKATER_CUSTOM) return GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(skater)].Stance == StanceRegular;
    return Stats[skater].Ability[SkaterStanceSlot] == StanceRegular;
}

/**
 * Return the model file of a skater's costume.
 */
char *GetPSXName(Sint32 skater, Sint32 costume)
{
    return Stats[skater].Costumes[costume].PSXName;
}

/**
 * Return the file of the smaller model of a skater's costume, used when two
 * players skate.
 */
char *Skater_GetCostumeName2(Sint32 skater, Sint32 costume)
{
    return Stats[skater].Costumes[costume].PSXName2;
}

/**
 * Return the slot of a built skater: the number of built skaters before it.
 */
Sint32 GetCustomSkaterSlotIndex(Sint32 skater)
{
    Sint32 slot = 0;

    for (Sint32 i = 0; i < skater; i++)
    {
        if (Stats[i].Flags & SKATER_CUSTOM) slot++;
    }
    return slot;
}

/**
 * Start choosing skaters with the first player, from the top of the list.
 */
void PlayerSelect_ClearState(void)
{
    GActivePlayer = 0;
    PlayerSelect_State = 0;
}

/**
 * Return the skater of a player; OnlyPlayer stands for the first player.
 */
Sint32 Get_Selected_Skater(Sint32 player)
{
    if (player == OnlyPlayer) return FrontEnd2_SkaterManager.GetSkaterID(0);
    return FrontEnd2_SkaterManager.GetSkaterID(player);
}

/**
 * Choose the skater of a player.
 */
void Set_Selected_Skater(Sint32 skaterID, Sint32 player)
{
    FrontEnd2_SkaterManager.SetSkaterID(player, skaterID);
}

/**
 * Return the skater number of a slot for built skaters, or 0 when there is no such
 * slot.
 */
Sint32 GetCustomSkaterIndex(Sint32 slot)
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (Stats[i].Flags & SKATER_CUSTOM)
        {
            if (slot <= 0) return i;
            slot--;
        }
    }
    return 0;
}

/**
 * Test whether a skater was built by the player and his first points are not settled yet.
 */
bool IsInitialCustomSkaterRevision(Sint32 skater)
{
    return (Stats[skater].Flags & SKATER_CUSTOM) && GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(skater)].HasPoints;
}

/**
 * Return the name of a skater.
 */
char *FrontEnd2_GetSkaterName(Sint32 skater)
{
    if (Stats[skater].Flags & SKATER_CUSTOM) return GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(skater)].Name;
    return Stats[skater].Name;
}
