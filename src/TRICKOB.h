#ifndef TRICKOB_INC_H
#define TRICKOB_INC_H

#include "globals.h"
#include "TRIGSTATE.h"

// Globals, in TRICKOB.cpp's data order
#include "TRICKOBLIST.h"
#include "TRICKPLAYER.h"
extern int TrickScore;       // 0x800DA520

struct Item;
struct CTrickOb;

void TrickOb_Init(void);
void TrickOb_DeleteAll(void);
/**
 * Notify the trick-object system about a scored environment item.
 *
 * The result is never set; callers ignore it.
 */
int TrickOb_TrickedOnItem(Item *item, void *skater, int score);
void TrickOb_DarkenNode(int nodeIndex);
void TrickOb_Update(void);

/** One active trick trigger linked into the trick list. */
struct CTrickOb : CClass {
    unsigned int mChecksum;
    unsigned short mNode;
    unsigned char mState;
    unsigned char mPlayer;
    unsigned short mScore;
    CTrickOb *mpNext;
    Item *mpItem;

    /** Constructs and links one trigger object. */
    CTrickOb(unsigned short node, unsigned short delayLevel);
    /** Unlinks this trigger from the active trick-object list. */
    ~CTrickOb();
};

#endif // TRICKOB_INC_H
