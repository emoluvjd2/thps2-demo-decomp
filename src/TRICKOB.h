#ifndef TRICKOB_INC_H
#define TRICKOB_INC_H

#include "TYPES.h"
#include "globals.h"
#include "TRIGSTATE.h"

// Globals, in TRICKOB.cpp's data order
#include "TRICKOBLIST.h"
#include "TRICKPLAYER.h"
extern s32 TrickScore;

struct Item;
struct CTrickOb;

void TrickOb_Init(void);
void TrickOb_DeleteAll(void);
/**
 * Notify the trick-object system about a scored environment item.
 *
 * The result is never set; callers ignore it.
 */
s32 TrickOb_TrickedOnItem(Item *item, void *skater, s32 score);
void TrickOb_DarkenNode(s32 nodeIndex);
void TrickOb_Update(void);

/** One active trick trigger linked into the trick list. */
struct CTrickOb : CClass {
    u32 mChecksum;
    u16 mNode;
    u8 mState;
    u8 mPlayer;
    u16 mScore;
    CTrickOb *mpNext;
    Item *mpItem;

    /** Constructs and links one trigger object. */
    CTrickOb(u16 node, u16 delayLevel);
    /** Unlinks this trigger from the active trick-object list. */
    ~CTrickOb();
};

#endif // TRICKOB_INC_H
