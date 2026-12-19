// Trick-object triggers, completion state, and environment-item tint updates.
// Object: TRICKOB.CPP, text 0x80050414-0x8005086C

#include "TRICKOB.h"
#include "MAIN.h"
#include "UTILS.h"

#include "SPOOL.h"

// Globals
CTrickOb *TrickObList = 0;
unsigned short DarkenTimer[3] = {1800, 600, 900};
static int MapX = 256;
static int MapY = 220;
static int MapScale = 128;
int Missed = 0;
int TrickPlayer;
int TrickScore;

// Functions

/**
 * Destroy every currently linked trick object.
 *
 * Address:   0x80050414
 * TrickOb_Init(void)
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
 *
 * Address:   0x8005045C
 * TrickOb_DeleteAll(void)
 */
void TrickOb_DeleteAll(void)
{
    CTrickOb *pTrickOb = TrickObList;
    if (pTrickOb != 0)
    {
        do
        {
            CTrickOb *pNext = pTrickOb->mpNext;
            delete pTrickOb;
            pTrickOb = pNext;
        } while (pTrickOb != 0);
    }
}

/**
 * Link a trick object into the active list and read its environment item's
 * checksum from the trigger node.
 *
 * Address:   0x800504B0
 * CTrickOb::(unsigned short, unsigned short)
 *
 * @param Node  Index of the trick's trigger node in OffsetList.
 * @param DelayLevel  Delay tier; not read.
 */
CTrickOb::CTrickOb(unsigned short Node, unsigned short DelayLevel)
{
    CTrickOb *oldHead = TrickObList;
    TrickObList = this;
    mState = 0;
    short **offsets = OffsetList;
    mNode = Node;
    mpItem = 0;
    mpNext = oldHead;
    unsigned short *pNode = (unsigned short *)offsets[Node];
    unsigned short count = pNode[1];
    // The item checksum follows the node's variable-length short payload,
    // word-aligned.
    pNode += count + 2;
    if ((unsigned int)pNode & 3)
        pNode++;
    mChecksum = *(unsigned int *)pNode;
}

/**
 * Unlink the trick object from the active list.
 *
 * Address:   0x80050520
 * CTrickOb::~CTrickOb()
 */
CTrickOb::~CTrickOb()
{
    CTrickOb *pLast = 0;
    CTrickOb *pTrickOb = TrickObList;
    if (pTrickOb == this)
        goto found;
    do
    {
        pLast = pTrickOb;
        pTrickOb = pLast->mpNext;
    } while (pTrickOb != this);
found:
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
 * Address:   0x80050598
 * TrickOb_TrickedOnItem(Item *, void *, int)
 *
 * @param pItem  Environment item the trick was done on.
 * @param pB  Skater/context pointer supplied by the caller.
 * @param Score  Score of the trick.
 * @return Unspecified; the function has no return statement.
 */
int TrickOb_TrickedOnItem(Item *pItem, void *pB, int Score)
{
}

/**
 * In game type 8, marks the trick object on a trigger node complete, records
 * the trick's score and player, and darkens its environment item.
 *
 * Address:   0x800505A0
 * TrickOb_DarkenNode(int)
 *
 * @param NodeIndex  Index of the trigger node in OffsetList.
 */
void TrickOb_DarkenNode(int NodeIndex)
{
    if (GGame == 8)
    {
        CTrickOb *pTrickOb = TrickObList;
        if (pTrickOb != 0)
        {
            int darkColor = 0x00200000;
            int scoreMode = 8;
            darkColor |= 0x2020;

            do
            {
                if (pTrickOb->mNode != NodeIndex)
                    goto next;

                if (pTrickOb->mState != 0)
                {
                    if (GGame != scoreMode)
                        goto done;
                }

                {
                    Item *pItem = Spool_FindEnviroItem(pTrickOb->mChecksum);
                    unsigned short score =
                        TrickScore;
                    pTrickOb->mpItem = pItem;
                    pTrickOb->mScore = score;
                    pTrickOb->mPlayer =
                        TrickPlayer;
                    unsigned short flags = pItem->Flags;
                    pItem->RGB = darkColor;
                    pItem->Flags = flags | 0x400;
                    pTrickOb->mState = 1;
                }
                goto done;

            next:
                pTrickOb = pTrickOb->mpNext;
            } while (pTrickOb != 0);
        }
    }
done:;
}

/**
 * Pulses the tint of every completed trick object's environment item.
 *
 * In game type 8 the red channel pulses with a depth and period that grow with
 * the trick's score (up to 2000), and a trick by player index 1 pulses the
 * blue channel instead; otherwise the red channel follows the frame counter.
 *
 * Address:   0x8005066C
 * TrickOb_Update(void)
 */
void TrickOb_Update(void)
{
    CTrickOb *pTrickOb = TrickObList;
    if (pTrickOb == 0)
        return;
    int game = GGame;

    do
    {
        Item *pItem;
        if (pTrickOb->mState != 0 &&
            (pItem = pTrickOb->mpItem) != 0)
        {
            if (game == 8)
            {
                int Red;
                unsigned int pulsePhase =
                    Xblanks * 4;
                if (pTrickOb->mScore < 2001)
                {
                    Red = pulsePhase %
                          (unsigned int)(((pTrickOb->mScore << 6) / 2000 + 1) * 2);
                }
                else
                {
                    Red = pulsePhase % 130;
                }
                if (pTrickOb->mScore < 2001)
                {
                    if ((pTrickOb->mScore << 6) / 2000 + 1 < Red)
                    {
                        goto adjust;
                    }
                }
                else if (65 < Red)
                {
                adjust:
                    if (pTrickOb->mScore < 2001)
                    {
                        Red = ((pTrickOb->mScore << 6) / 2000 + 1) * 2 - Red;
                    }
                    else
                    {
                        Red = 130 - Red;
                    }
                }
                if (pTrickOb->mPlayer == 1)
                {
                    pItem->RGB =
                        (pItem->RGB & 0xff00ffff) | ((Red + 64) * 0x10000);
                    goto next;
                }
                pItem->RGB =
                    (pItem->RGB & 0xffffff00) | (Red + 64);
            }
            else
            {
                int Red = Xblanks >> 1 & 0x3f;
                if (32 < Red)
                {
                    Red = 64 - Red;
                }
                pItem->RGB =
                    (pItem->RGB & 0xffffff00) | (Red + 32);
            }
        }
    next:
        pTrickOb = pTrickOb->mpNext;
    } while (pTrickOb != 0);

}
