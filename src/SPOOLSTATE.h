#ifndef SPOOLSTATE_INC_H
#define SPOOLSTATE_INC_H

#include "TYPES.h"

/** Current PSX request in SpoolQ, defined by SPOOL.cpp. */
extern Sint32 SpoolPos;

/** Set while the spooler has files to load, except inside its own calls; no music track starts then. */
extern bool SpoolerBlocksFileIO;

#endif // SPOOLSTATE_INC_H
