#ifndef TRICKOB_INC_H
#define TRICKOB_INC_H

#include "TYPES.h"
#include "globals.h"
#include "TRIGSTATE.h"

#include "TRICKOBLIST.h"
#include "TRICKPLAYER.h"
/** Score for the next trick object that is claimed; nothing sets it. */
extern Sint32 TrickScore;

struct Item;
struct CTrickOb;

/** Delete the trick objects at the start of a level. */
void TrickOb_Init(void);
/** Color a tricked item gets before it starts to flash: dark gray. */
static const Uint32 TrickedItemColor = 0x202020;

/** Delete every trick object. */
void TrickOb_DeleteAll(void);
/** Called when a skater does a trick on an item; it does nothing. */
void TrickOb_TrickedOnItem(Item *pItem, void *pB, Sint32 Score);
/** Claim the trick object of a node for the player who scored. */
void TrickOb_DarkenNode(Sint32 NodeIndex);
/** Make the items of the claimed trick objects flash. */
void TrickOb_Update(void);

/** One active trick trigger linked into the trick list. */
struct CTrickOb : CClass {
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

#endif // TRICKOB_INC_H
