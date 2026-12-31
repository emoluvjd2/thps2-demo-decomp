#ifndef PUNGEETRIGGER_INC_H
#define PUNGEETRIGGER_INC_H

#include "TYPES.h"
#include "EDITORMEMORY.h"

/** The area of a pungee pit that puts a skater back at a restart (28 bytes). */
struct PungeeTrigger
{
    /** Center of the pit in the park. */
    Sint32 mX;
    Sint32 mZ;
    PungeeTrigger *mpNext;
    Sint32 mChecksum;
    Sint32 mSize;
    Sint32 mVertexOffset;
    Sint32 mFaceOffset;

    PungeeTrigger();
    ~PungeeTrigger();
    /** Return the number of bytes the model takes. */
    Sint32 GetModelDataSize(void);
    /** Write the model and return the number of bytes it took. */
    Sint32 CreateModelData(char *pData);
};

#endif // PUNGEETRIGGER_INC_H
