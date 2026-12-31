// Header for PRE.cpp
#ifndef PRE_INC_H
#define PRE_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "MEM.h"

/** Owns up to sixteen loaded PRE archives and their lookup names. */
struct PREManager : CClass
{
    enum { SlotCount = 16, NameLength = 16 };

    /** Loaded archives, null for a free slot, and their names. */
    char *mPre[SlotCount];
    char mPreName[SlotCount][NameLength];

    /** Start with every slot empty. */
    PREManager();
    /** Free every loaded archive. */
    ~PREManager();
    /** Load an archive and wait until it is there. */
    void loadPRE(char *pre_name, Sint32 whichHeap = SMALLHEAP);
    /** Start loading an archive into the first free slot. */
    void spoolPRE(char *pre_name, Sint32 whichHeap = SMALLHEAP);
    /** Give the first free slot an archive that is in memory already. */
    void spoolPREData(char *pDataBuffer, char *pre_name);
    /** Free an archive and its slot. */
    void unloadPRE(char *pre_name);
    /** Find a file in the loaded archives. */
    char *getFile(char *filename, Sint32 *size);
    /** Find a file in one archive. */
    char *parsePRE(char *pre, char *filename, Sint32 *size);
    /** Report whether the named archive is currently loaded. */
    bool inPRE(char *pre_name);
    /** Print the manager's address, and whether an archive is still loaded. */
    void checkPRE(char *message);
};

#endif // PRE_INC_H
