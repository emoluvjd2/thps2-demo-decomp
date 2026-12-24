// Header for PRE.cpp
#ifndef PRE_INC_H
#define PRE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/** Owns up to sixteen loaded PRE archives and their lookup names. */
struct PREManager : CClass {
    enum { SlotCount = 16, NameLength = 16 };

    char *mPre[SlotCount];
    char mPreName[SlotCount][NameLength];

    PREManager();
    ~PREManager();
    void loadPRE(char *pre_name);
    void spoolPRE(char *pre_name);
    void spoolPREData(char *data, char *pre_name);
    void unloadPRE(char *pre_name);
    char *getFile(char *filename, Sint32 *size);
    char *parsePRE(char *pre, char *filename, Sint32 *size);
    /** Report whether the named archive is currently loaded. */
    bool inPRE(char *pre_name);
};

#endif // PRE_INC_H
