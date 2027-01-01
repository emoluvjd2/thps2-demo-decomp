#ifndef SPOOLENV_INC_H
#define SPOOLENV_INC_H

#include "TYPES.h"

/* Environment checksum tables and inactive-slot index, defined by SPOOL.cpp. */

/** Per-environment model-checksum tables. */
extern Uint32 *EnvModelChecksums[2];

/** Index of the inactive environment slot. */
extern Sint32 OtherEnvIndex;

#endif // SPOOLENV_INC_H
