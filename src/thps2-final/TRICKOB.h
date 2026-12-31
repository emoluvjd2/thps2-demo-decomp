#ifndef TRICKOB_INC_H
#define TRICKOB_INC_H

#include "TYPES.h"
#include "globals.h"
#include "TRIGSTATE.h"
#include "TRIGNODE.h"
#include "TRIG.h"

#include "TRICKOBLIST.h"
#include "TRICKPLAYER.h"
/** Score of the last trick object that was claimed. */
extern Sint32 TrickScore;
/** Set while a tricked-on object pulses its links, so that they are claimed too. */
extern Sint32 TrickOb_PulsesDarken;
/** Set when a combo is landed: play the tag and steal sounds for its first item. */
extern Sint32 MarkupSound;
extern Sint32 StealSound;

struct Item;
struct CTrickOb;

/** Delete the trick objects at the start of a level. */
void TrickOb_Init(void);
/** Color a tricked item gets before it starts to flash: dark gray. */
static const Uint32 TrickedItemColor = 0x202020;

/** Delete every trick object. */
void TrickOb_DeleteAll(void);
/** Score for TrickOb_TrickedOnItem before a trick is landed: only goal objects take it. */
enum { NoTrickScore = -1 };

/** Mark an environment item as tricked on by a skater. */
void TrickOb_TrickedOnItem(Item *pItem, void *pB, Sint32 Score);
/** Claim the trick object of a node for the player who scored. */
void TrickOb_DarkenNode(Sint32 NodeIndex);
/** React to a pulse sent to a trick object's node. */
void TrickOb_Pulsed(Sint32 NodeIndex);
/** Make the items of the claimed trick objects flash. */
void TrickOb_Update(void);
/** Make every trick object of the level flash for the disco cheat. */
void Trickob_Disco(void);

/** One active trick trigger linked into the trick list. */
struct CTrickOb : CClass
{
    Uint32 mChecksum;
    Uint16 mNode;
    /** 1 once a skater has claimed it, 0 before. */
    Uint8 mState;
    /** Who claimed it, and with how many points. */
    Uint8 mPlayer;
    Uint16 mScore;
    CTrickOb *mpNext;
    Item *mpItem;

    /** Constructs and links one trigger object. */
    CTrickOb(Uint16 Node, Uint16 DelayLevel);
    /** Unlinks this trigger from the active trick-object list. */
    ~CTrickOb();
};

/**
 * Pass a trick on to the nodes linked to a trick object: other trick objects
 * are claimed and the rest are pulsed.
 */
static inline void TrickOb_PulseLinks(Sint32 node)
{
    Uint16 *pCount = Trig_GetLinksPointer(node);
    Sint32 Count = *pCount;
    Uint16 *pLinks = pCount + 1;

    for (Sint32 i = 0; i < Count; i++, pLinks++)
    {
        Sint16 *pNode = OffsetList[*pLinks];
        if (*pNode == GOALOB || *pNode == TRICKOB)
        {
            TrickOb_DarkenNode(*pLinks);
        }
        else
        {
            TrickOb_PulsesDarken = 1;
            Trig_SendPulseToNode(*pLinks);
            TrickOb_PulsesDarken = 0;
        }
    }
}

#endif // TRICKOB_INC_H
