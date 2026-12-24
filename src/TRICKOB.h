#ifndef TRICKOB_INC_H
#define TRICKOB_INC_H

#include "TYPES.h"
#include "globals.h"
#include "TRIGSTATE.h"

// Globals, in TRICKOB.cpp's data order
#include "TRICKOBLIST.h"
#include "TRICKPLAYER.h"
extern Sint32 TrickScore;

struct Item;
struct CTrickOb;

void TrickOb_Init(void);
void TrickOb_DeleteAll(void);
/**
 * Notify the trick-object system about a scored environment item.
 *
 * The result is never set; callers ignore it.
 */
Sint32 TrickOb_TrickedOnItem(Item *item, void *skater, Sint32 score);
void TrickOb_DarkenNode(Sint32 nodeIndex);
void TrickOb_Update(void);

/** One active trick trigger linked into the trick list. */
struct CTrickOb : CClass {
    Uint32 mChecksum;
    Uint16 mNode;
    Uint8 mState;
    Uint8 mPlayer;
    Uint16 mScore;
    CTrickOb *mpNext;
    Item *mpItem;

    /** Constructs and links one trigger object. */
    CTrickOb(Uint16 node, Uint16 delayLevel);
    /** Unlinks this trigger from the active trick-object list. */
    ~CTrickOb();
};

#endif // TRICKOB_INC_H
