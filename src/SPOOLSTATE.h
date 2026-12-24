#ifndef SPOOLSTATE_INC_H
#define SPOOLSTATE_INC_H

#include "TYPES.h"

/** Current PSX request in SpoolQ, defined by SPOOL.cpp. */
extern Sint32 SpoolPos;

/**
 * Spooler sets this flag while it owns the CD. XA playback checks it
 * before starting a track. FILEIO.cpp owns the storage.
 */
extern bool SpoolerBlocksFileIO;

#endif // SPOOLSTATE_INC_H
