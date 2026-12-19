#ifndef SPOOLENV_INC_H
#define SPOOLENV_INC_H

/* Environment checksum tables and inactive-slot index, defined by SPOOL.cpp. */

/** Per-environment model-checksum tables. */
extern unsigned int *EnvModelChecksums[2];

/** Index of the inactive environment slot. */
extern int OtherEnvIndex;

#endif // SPOOLENV_INC_H
