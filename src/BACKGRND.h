// Public declarations for BACKGRND.cpp.
#ifndef BACKGRND_INC_H
#define BACKGRND_INC_H

#include "TYPES.h"
#include "globals.h"
#include "CBODY.h"

// BackgroundList, the head of the background-object list.
#include "BODYLISTS.h"

// pCurrentObjFile, the start of the object file being interpreted.
#include "CURRENTOBJFILE.h"

/** Background body plus the monotonically assigned background-list index. */
struct CBackground : public CBody {
    Uint16 mIndex;

    /** Initialize the object and link it into the background list. */
    CBackground(Uint32 checksum, const CSVector &ang_vel);
    /** Unlink the object from the background list and give back its index. */
    virtual ~CBackground();
    /** Advance the object's angles by its angular velocity. */
    virtual void AI();
};

/** Enables the background object with the requested index. */
void Backgrnd_On(Uint16 index);

/** Disables the background object with the requested index. */
void Backgrnd_Off(Uint16 index);

#endif // BACKGRND_INC_H
