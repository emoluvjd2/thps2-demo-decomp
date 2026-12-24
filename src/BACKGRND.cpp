// BACKGRND.cpp -- Background objects: spinning scenery bodies that trigger
// scripts can switch off and on by index.

#include "TYPES.h"
#include "BACKGRND.h"
#include "globals.h"

#include "OB.h"
#include "SPOOL.h"

// Head of the background-object list.
CBody *BackgroundList = 0;
// Index given to the next background object created.
static Uint16 CurrentIndex = 0;

enum {
    BACKGROUND_DISABLED_FLAG = 1,
    BACKGROUND_ITEM_FLAGS_CLEARED_ON_INIT = 2
};

// Functions

/**
 * Traverses the background list and clears the disabled bit on the
 * object whose index matches.
 *
 * @param index  Background-object index.
 */
void Backgrnd_On(Uint16 index) {
    CBackground *p_back = (CBackground *)BackgroundList;
    while (p_back != 0) {
        if (p_back->mIndex == index) {
            p_back->mFlags &= ~BACKGROUND_DISABLED_FLAG;
            return;
        }
        p_back = (CBackground *)p_back->mNextItem;
    }
}

/**
 * Traverses the background list and sets the disabled bit on the object
 * whose index matches.  Trigger scripts use it with Backgrnd_On to switch
 * background objects off and back on.
 *
 * @param index  Background-object index.
 */
void Backgrnd_Off(Uint16 index) {
    CBackground *p_back = (CBackground *)BackgroundList;
    while (p_back != 0) {
        if (p_back->mIndex == index) {
            p_back->mFlags |= BACKGROUND_DISABLED_FLAG;
            return;
        }
        p_back = (CBackground *)p_back->mNextItem;
    }
}

/**
 * Initialize the object and link it into the background list.
 *
 * @param checksum  Checksum of the background's model.
 * @param ang_vel  Reserved angular-velocity argument; not read here.
 */
CBackground::CBackground(Uint32 checksum, const CSVector &ang_vel) {
    InitItem(pCurrentObjFile);
    mModel = Spool_GetModel(checksum, mRegion);
    mFlags &= ~BACKGROUND_ITEM_FLAGS_CLEARED_ON_INIT;
    mCBodyFlags &= ~(SuspendByDistance | SeedableBody);
    AttachTo(&BackgroundList);
    mIndex = CurrentIndex++;
}

/**
 * Unlink the object from the background list and give back its
 * index.
 */
CBackground::~CBackground() {
    DeleteFrom(&BackgroundList);
    CurrentIndex--;
}

/**
 * Advances the object's angles by its angular velocity.
 */
void CBackground::AI() {
    mAngles += mAngVel;
}
