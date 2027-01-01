// BACKGRND.cpp -- Background objects: scenery that trigger scripts can switch off
// and on by index.

#include "TYPES.h"
#include "BACKGRND.h"
#include "globals.h"

#include "M3D.h"
#include "OB.h"
#include "SPOOL.h"

/** Head of the list of background objects. */
CBody *BackgroundList = 0;

/** Index given to the next background object. */
static Uint16 CurrentIndex = 0;

/**
 * Show the background object with the given index again.
 *
 * @param index  Background-object index.
 */
void Backgrnd_On(Uint16 index)
{
    CBackground *p_back = (CBackground *)BackgroundList;
    while (p_back != 0)
    {
        if (p_back->mIndex == index)
        {
            p_back->mFlags &= ~ITEMFLAGS_INACTIVE;
            return;
        }
        p_back = (CBackground *)p_back->mNextItem;
    }
}

/**
 * Hide the background object with the given index. Trigger scripts use this
 * and Backgrnd_On to switch scenery off and on.
 *
 * @param index  Background-object index.
 */
void Backgrnd_Off(Uint16 index)
{
    CBackground *p_back = (CBackground *)BackgroundList;
    while (p_back != 0)
    {
        if (p_back->mIndex == index)
        {
            p_back->mFlags |= ITEMFLAGS_INACTIVE;
            return;
        }
        p_back = (CBackground *)p_back->mNextItem;
    }
}

/**
 * Initialize the object and link it into the background list. The turning speed is
 * thrown away, a mistake of the original: the scenery stands still.
 *
 * @param checksum  Checksum of the background's model.
 * @param ang_vel  Turn of the background per frame; it is not read.
 */
CBackground::CBackground(Uint32 checksum, const CSVector &ang_vel)
{
    InitItem(pCurrentObjFile);
    mModel = Spool_GetModel(checksum, mRegion);
    mFlags &= ~ITEMFLAGS_ISSUPER;
    mCBodyFlags &= ~(CBODY_RADIALSUSPENSION | CBODY_CANBESEEDED);
    AttachTo(&BackgroundList);
    mIndex = CurrentIndex++;
}

/**
 * Unlink the object from the background list and give back its index.
 */
CBackground::~CBackground()
{
    DeleteFrom(&BackgroundList);
    CurrentIndex--;
}

/**
 * Turn the object by its angular velocity, which is always zero.
 */
void CBackground::AI()
{
    mAngles += mAngVel;
}
