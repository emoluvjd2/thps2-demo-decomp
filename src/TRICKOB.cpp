// Trick-object triggers, completion state, and environment-item tint updates.

#include "TYPES.h"
#include "TRICKOB.h"
#include "TRIGNODE.h"
#include "MAIN.h"
#include "M3D.h"
#include "UTILS.h"
#include "SPOOL.h"

// Globals
CTrickOb *TrickObList = 0;
Uint16 DarkenTimer[3] = {1800, 600, 900};
static Sint32 MapX = 256;
static Sint32 MapY = 220;
static Sint32 MapScale = 128;
Sint32 Missed = 0;
Sint32 TrickPlayer;
Sint32 TrickScore;

// Functions

/**
 * Destroy every currently linked trick object.
 */
void TrickOb_Init(void)
{
    while (TrickObList != 0)
    {
        delete TrickObList;
    }
}

/**
 * Delete every trick object, walking the list by the next pointer saved
 * before each deletion.
 */
void TrickOb_DeleteAll(void)
{
    CTrickOb *pTrickOb = TrickObList;
    while (pTrickOb != 0)
    {
        CTrickOb *pNext = pTrickOb->mpNext;
        delete pTrickOb;
        pTrickOb = pNext;
    }
}

/**
 * Link a trick object into the active list and read its environment item's
 * checksum from the trigger node.
 *
 * @param Node  Index of the trick's trigger node in OffsetList.
 * @param DelayLevel  Delay tier; not read.
 */
CTrickOb::CTrickOb(Uint16 Node, Uint16 DelayLevel)
{
    mpNext = TrickObList;
    TrickObList = this;
    mState = 0;
    mNode = Node;
    mpItem = 0;
    Uint16 *pNode = (Uint16 *)OffsetList[Node];
    mChecksum = Trig_TrickObjectChecksum(pNode);
}

/**
 * Unlink the trick object from the active list.
 */
CTrickOb::~CTrickOb()
{
    CTrickOb *pLast = 0;
    CTrickOb *pTrickOb = TrickObList;
    while (pTrickOb != this)
    {
        pLast = pTrickOb;
        pTrickOb = pLast->mpNext;
    }
    if (pLast != 0)
    {
        pLast->mpNext = mpNext;
    }
    else
    {
        TrickObList = mpNext;
    }
}

/**
 * Called when a trick is done on an environment item; does nothing.
 *
 * @param pItem  Environment item the trick was done on.
 * @param pB  Skater/context pointer supplied by the caller.
 * @param Score  Score of the trick.
 * @return Unspecified; the function has no return statement.
 */
Sint32 TrickOb_TrickedOnItem(Item *pItem, void *pB, Sint32 Score)
{
}

/**
 * Claim the first matching graffiti trigger for the player who scored.
 *
 * @param NodeIndex  Index of the trigger node in OffsetList.
 */
void TrickOb_DarkenNode(Sint32 NodeIndex)
{
    CTrickOb *pTrickOb;

    if (GGame != GAME_GRAFFITI)
        return;

    for (pTrickOb = TrickObList; pTrickOb; pTrickOb = pTrickOb->mpNext)
    {
        if (pTrickOb->mNode == NodeIndex)
        {
            // Graffiti allows another player to reclaim a completed node.
            if (!pTrickOb->mState || GGame == GAME_GRAFFITI)
            {
                Item *pItem = Spool_FindEnviroItem(pTrickOb->mChecksum);
                pTrickOb->mpItem = pItem;
                pTrickOb->mScore = TrickScore;
                pTrickOb->mPlayer = TrickPlayer;
                pItem->Flags |= M3dItem_UseRGB;
                pItem->RGB = 0x202020;  // Dark grey before the first pulse.
                pTrickOb->mState = 1;
            }
            return;
        }
    }
}

/** Peak channel increase for the triangular graffiti pulse. */
#define GRAFFITI_PEAK(score) ((score) <= 2000 ? (score) * 64 / 2000 + 1 : 65)

/**
 * Pulses the tint of every completed trick object's environment item.
 *
 * Graffiti uses the saved score to set pulse depth and period, capped at
 * 2000 points. Player index 1 uses blue and the other player uses red. A score
 * of zero gives a period of two and the step of four leaves the channel
 * at 64. Other game modes pulse red at a fixed rate.
 */
void TrickOb_Update(void)
{
    for (CTrickOb *pTrickOb = TrickObList; pTrickOb; pTrickOb = pTrickOb->mpNext)
    {
        if (!pTrickOb->mState)
            continue;
        Item *pItem = pTrickOb->mpItem;
        if (!pItem)
            continue;

        if (GGame == GAME_GRAFFITI)
        {
            const Uint32 phase = Xblanks * 4;
            Sint32 Red = phase % (2 * GRAFFITI_PEAK(pTrickOb->mScore));
            if (Red > GRAFFITI_PEAK(pTrickOb->mScore))
                Red = 2 * GRAFFITI_PEAK(pTrickOb->mScore) - Red;

            if (pTrickOb->mPlayer == 1)
                pItem->RGB = (pItem->RGB & 0xff00ffff) | ((Red + 64) << 16);
            else
                pItem->RGB = (pItem->RGB & 0xffffff00) | (Red + 64);
        }
        else
        {
            Sint32 Red = (Xblanks >> 1) & 63;
            if (Red > 32)
                Red = 64 - Red;
            pItem->RGB = (pItem->RGB & 0xffffff00) | (Red + 32);
        }
    }
}

#undef GRAFFITI_PEAK
