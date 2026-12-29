// TRICKOB.cpp -- Trick-object triggers, completion state, and environment-item tint updates.

#include "TYPES.h"
#include "TRICKOB.h"
#include "TRIGNODE.h"
#include "MAIN.h"
#include "M3D.h"
#include "UTILS.h"
#include "SPOOL.h"

/** Newest trick object; the others follow through mpNext. */
CTrickOb *TrickObList = 0;
/** Nothing uses these three times. */
Uint16 DarkenTimer[3] = {1800, 600, 900};
/** Place and scale of a map that nothing draws. */
static Sint32 MapX = 256;
static Sint32 MapY = 220;
static Sint32 MapScale = 128;
/** Nothing uses this. */
Sint32 Missed = 0;
/**
 * Player and score for the next trick object that is claimed. A replay sets the
 * player; nothing sets the score.
 */
Sint32 TrickPlayer;
Sint32 TrickScore;

/** Parts of an item's color. */
enum { RedChannel = 0x0000ff, BlueChannel = 0xff0000, CodeByte = 0xff000000 };

/**
 * Delete every trick object.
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

    // The checksum follows the links of the node, on a word boundary.
    Uint16 *pNode = (Uint16 *)OffsetList[Node];
    pNode += pNode[1] + NodeHeaderWords;
    if ((Uint32)pNode & (sizeof(Uint32) - 1))
        pNode++;
    mChecksum = *(Uint32 *)pNode;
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
 * @param pB  Skater who did the trick.
 * @param Score  Score of the trick, or -1.
 */
void TrickOb_TrickedOnItem(Item *pItem, void *pB, Sint32 Score)
{
}

/**
 * Claim the trick object of a node for the player who scored, in graffiti only.
 *
 * @param NodeIndex  Index of the trigger node in OffsetList.
 */
void TrickOb_DarkenNode(Sint32 NodeIndex)
{
    if (GGame != GAME_GRAFFITI)
        return;

    CTrickOb *pTrickOb;
    for (pTrickOb = TrickObList; pTrickOb != 0; pTrickOb = pTrickOb->mpNext)
    {
        if (pTrickOb->mNode == NodeIndex)
        {
            // Graffiti allows another player to reclaim a completed node. No other
            // game gets here, so the test is always true.
            if (!pTrickOb->mState || GGame == GAME_GRAFFITI)
            {
                Item *pItem = Spool_FindEnviroItem(pTrickOb->mChecksum);
                pTrickOb->mpItem = pItem;
                pTrickOb->mScore = TrickScore;
                pTrickOb->mPlayer = TrickPlayer;
                pItem->Flags |= ITEMFLAGS_RGB;
                pItem->RGB = TrickedItemColor;
                pTrickOb->mState = 1;
            }
            return;
        }
    }
}

/** Score from which the graffiti pulse is strongest, and its strength then. */
enum { GraffitiFullScore = 2000, GraffitiFullPulse = 64 };

/** The darkest color of the graffiti pulse. */
enum { MINCOLOR = 64 };

/** Peak channel increase for the triangular graffiti pulse. */
#define MAXCOLOR(score) \
    ((score) <= GraffitiFullScore ? (score) * GraffitiFullPulse / GraffitiFullScore + 1 : GraffitiFullPulse + 1)

/** The darkest red of a claimed object in the other modes. */
enum { MINPCOLOR = 32 };

/** How much its pulse adds to that. */
enum { TrickedPulse = 32 };

/**
 * Pulses the tint of every completed trick object's environment item.
 *
 * Graffiti uses the saved score to set pulse depth and period, capped at
 * 2000 points. The first player's objects are blue, the second's red. A score
 * of zero gives a period of two and the step of four leaves the channel
 * at 64. Other game modes pulse red at a fixed rate.
 */
void TrickOb_Update(void)
{
    CTrickOb *pTrickOb = TrickObList;
    while (pTrickOb)
    {
        if (pTrickOb->mState)
        {
            Item *pItem = pTrickOb->mpItem;
            if (pItem)
            {
                if (GGame == GAME_GRAFFITI)
                {
                    Sint32 Red = Xblanks * 4 % (2 * MAXCOLOR(pTrickOb->mScore));
                    if (Red > MAXCOLOR(pTrickOb->mScore))
                        Red = 2 * MAXCOLOR(pTrickOb->mScore) - Red;

                    if (pTrickOb->mPlayer == 1)
                        pItem->RGB = (pItem->RGB & ~BlueChannel) | ((Red + MINCOLOR) << 16);
                    else
                        pItem->RGB = (pItem->RGB & ~RedChannel) | (Red + MINCOLOR);
                }
                else
                {
                    Sint32 Red = (Xblanks >> 1) & (2 * TrickedPulse - 1);
                    if (Red > TrickedPulse)
                        Red = 2 * TrickedPulse - Red;
                    pItem->RGB = (pItem->RGB & ~RedChannel) | (Red + MINPCOLOR);
                }
            }
        }
        pTrickOb = pTrickOb->mpNext;
    }
}

#undef MAXCOLOR
