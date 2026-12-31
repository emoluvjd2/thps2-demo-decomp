// TRICKOB.cpp -- Trick-object triggers, completion state, and environment-item tint updates.

#include "TYPES.h"
#include "TRICKOB.h"
#include "TRIGNODE.h"
#include "MAIN.h"
#include "M3D.h"
#include "UTILS.h"
#include "SPOOL.h"
#include "TRIG.h"
#include "ENVIROLIST.h"
#include "CBRUCE.h"
#include "SFX.h"
#include "VIDEO.h"

/** Set while a tricked-on object pulses its links, so that they are claimed too. */
Sint32 TrickOb_PulsesDarken = 0;
/** Whether the disco cheat is on: every item of the level flashes. */
Sint32 Cheat_Disco = 0;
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
/** Player and score of the last trick object that was claimed, for its links. */
Sint32 TrickPlayer;
Sint32 TrickScore;
/** Whether the next item that is tagged or stolen plays its sound. */
Sint32 MarkupSound;
Sint32 StealSound;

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

/** Test whether a trigger node is a goal object. */
static Sint32 IsGoalObject(Uint16 Node)
{
    Uint16 Type = *OffsetList[Node];
    return Type == GOALOB;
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
    if ((Uint32)pNode & (sizeof(Uint32) - 1)) pNode++;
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
 * Mark an environment item as tricked on by a skater.
 *
 * In a career, any trick claims a goal object, once. In graffiti a trick object
 * is claimed when nobody has it, or when the other player has it and the score
 * is no lower than his. With the disco cheat every object can be claimed
 * again. In all other cases nothing happens. A claim is recorded in the replay
 * and passed on to the nodes linked to the object.
 *
 * @param pItem  Environment item the trick was done on.
 * @param pB  Skater who did the trick.
 * @param Score  Score of the trick, or NoTrickScore to claim goal objects only.
 */
void TrickOb_TrickedOnItem(Item *pItem, void *pB, Sint32 Score)
{
    CBruce *pSkater = (CBruce *)pB;
    Sint32 Player = 2;
    if (pSkater == GSkater[0]) Player = 1;

    Uint32 Checksum = Spool_GetModelChecksum(pItem);
    Sint32 Index = 0;
    CTrickOb *pTrickOb;
    for (pTrickOb = TrickObList; pTrickOb; pTrickOb = pTrickOb->mpNext)
    {
        if (pTrickOb->mChecksum == Checksum) break;
        Index++;
    }
    if (!pTrickOb) return;

    if (Score == NoTrickScore && !IsGoalObject(pTrickOb->mNode)) return;

    if (!pTrickOb->mState || (GGame == GAME_GRAFFITI && pTrickOb->mPlayer != Player) || Cheat_Disco)
    {
        Sint32 Tricked = 0;
        if (IsGoalObject(pTrickOb->mNode) && GGame == GAME_CAREER)
        {
            SFX_PlayX(SND_COLLECT79, NormalSoundVolume, 0);
            pItem->RGB = TrickedItemColor;
            pItem->Flags |= ITEMFLAGS_RGB;
            Tricked = 1;
        }
        else if ((GGame == GAME_GRAFFITI || Cheat_Disco) && Score >= pTrickOb->mScore)
        {
            pTrickOb->mScore = Score;
            pItem->RGB = TrickedItemColor;
            pItem->Flags |= ITEMFLAGS_RGB;
            pSkater->mTags++;
            if (!Cheat_Disco)
            {
                if (MarkupSound)
                {
                    MarkupSound = 0;
                    SFX_PlayX(SND_MARKUP2, NormalSoundVolume, 0);
                }
                if (pTrickOb->mState)
                {
                    pSkater->mpOtherPlayer->mTags--;
                    pSkater->mSteals++;
                    pSkater->mPanelData.Steal();
                    if (StealSound)
                    {
                        StealSound = 0;
                        SFX_PlayX(SND_STEAL, NormalSoundVolume, 0);
                    }
                }
            }
            pTrickOb->mPlayer = Player;
            Tricked = 1;
        }

        if (Tricked)
        {
            TrickPlayer = Player;
            TrickScore = Score;
            Video_TrickOb(Player, Index);
            TrickOb_PulseLinks(pTrickOb->mNode);
            pTrickOb->mState = 1;
            pTrickOb->mpItem = pItem;
        }
    }
}

/**
 * React to a pulse sent to a trick object's trigger node.
 *
 * Nothing happens outside graffiti. A pulse from another trick object claims
 * this one as well. Any other pulse adds its item to those the current skater
 * tags when the combo is landed.
 *
 * @param NodeIndex  Index of the trigger node in OffsetList.
 */
void TrickOb_Pulsed(Sint32 NodeIndex)
{
    if (TrickOb_PulsesDarken)
    {
        TrickOb_DarkenNode(NodeIndex);
        return;
    }

    if (GGame != GAME_GRAFFITI || !NodeIndex) return;

    for (CTrickOb *pTrickOb = TrickObList; pTrickOb; pTrickOb = pTrickOb->mpNext)
    {
        if (pTrickOb->mNode == NodeIndex)
        {
            pCurrentPlayer->AddTrickItem(Spool_FindEnviroItem(pTrickOb->mChecksum));
            return;
        }
    }
}

/**
 * Claim the trick object of a node for the player who scored, in graffiti only.
 *
 * @param NodeIndex  Index of the trigger node in OffsetList.
 */
void TrickOb_DarkenNode(Sint32 NodeIndex)
{
    if (GGame == GAME_GRAFFITI && NodeIndex)
    {
        CTrickOb *pTrickOb = TrickObList;
        while (pTrickOb)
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
            pTrickOb = pTrickOb->mpNext;
        }
    }
}

/** Score from which the graffiti pulse is strongest, and its strength then. */
enum { GraffitiFullScore = 2000, GraffitiFullPulse = 64 };

/** The darkest color of the graffiti pulse. */
enum { MINCOLOR = 64 };

/** Peak channel increase for the triangular graffiti pulse. */
#define MAXCOLOR(score) ((score) <= GraffitiFullScore ? (score) * GraffitiFullPulse / GraffitiFullScore + 1 : GraffitiFullPulse + 1)

/** Parts of an item's color. */
enum { RedChannel = 0x0000ff, BlueChannel = 0xff0000, CodeByte = 0xff000000 };

/** Brightest gray of the disco pulse. */
enum { DiscoPeak = 100 };

/** The pulse of a claimed object in the other modes: its darkest red, and how much is added. */
enum { MINPCOLOR = 32, TrickedPulse = 32 };

/**
 * Pulses the tint of every completed trick object's environment item.
 *
 * The disco cheat pulses all of them, each in one of seven color
 * combinations and out of step with its neighbors. Graffiti uses the saved
 * score to set pulse depth and period, capped at 2000 points. The first
 * player's objects are blue, the second's red. A score of zero gives a period of
 * two and the step of four leaves the channel at 64. Other game modes pulse
 * red at a fixed rate.
 */
void TrickOb_Update(void)
{
    /** Channels left alone by the disco pulse. The last two are the same. */
    static Uint32 Masks[8] = {0x000000, 0x0000ff, 0x00ff00, 0x00ffff, 0xff0000, 0xff00ff, 0xffff00, 0xffff00};

    CTrickOb *pTrickOb = TrickObList;
    while (pTrickOb)
    {
        if (pTrickOb->mState || Cheat_Disco)
        {
            Item *pItem = pTrickOb->mpItem;
            if (pItem)
            {
                if (Cheat_Disco)
                {
                    Sint32 Grey = (Xblanks + (pItem->Position.vx >> FRACBITS)) * 4 % (2 * DiscoPeak);
                    if (Grey > DiscoPeak) Grey = 2 * DiscoPeak - Grey;
                    Grey = Grey + (Grey << 8) + (Grey << 16);

                    Uint32 Mask = Masks[((Uint32)pItem >> 2) & 7];
                    pItem->RGB = (pItem->RGB & (Mask | CodeByte)) | (Grey & ~Mask);
                }
                else if (GGame == GAME_GRAFFITI)
                {
                    Sint32 Red = Xblanks * 4 % (2 * MAXCOLOR(pTrickOb->mScore));
                    if (Red > MAXCOLOR(pTrickOb->mScore)) Red = 2 * MAXCOLOR(pTrickOb->mScore) - Red;

                    if (pTrickOb->mPlayer == 1)
                        pItem->RGB = (pItem->RGB & ~BlueChannel) | ((Red + MINCOLOR) << 16);
                    else
                        pItem->RGB = (pItem->RGB & ~RedChannel) | (Red + MINCOLOR);
                }
                else
                {
                    Sint32 Red = (Xblanks >> 1) & (2 * TrickedPulse - 1);
                    if (Red > TrickedPulse) Red = 2 * TrickedPulse - Red;
                    pItem->RGB = (pItem->RGB & ~RedChannel) | (Red + MINPCOLOR);
                }
            }
        }
        pTrickOb = pTrickOb->mpNext;
    }
}

/**
 * With the disco cheat, claim every trick object of the level with a random score, so
 * that all of them flash. Graffiti needs the objects itself and turns the cheat off.
 */
void Trickob_Disco(void)
{
    if (GGame == GAME_GRAFFITI)
    {
        Cheat_Disco = 0;
        return;
    }

    for (Item *pItem = EnviroList; pItem; pItem = pItem->NextItem)
    {
        if (Cheat_Disco) TrickOb_TrickedOnItem(pItem, GSkater[0], Rnd(1000) + 1000);
    }
}
