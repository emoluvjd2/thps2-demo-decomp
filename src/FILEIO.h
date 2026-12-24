// Public interface for FILEIO.cpp.
#ifndef FILEIO_INC_H
#define FILEIO_INC_H

#include "TYPES.h"

/** Exact byte size of the currently opened asset. */
extern Sint32 FileIO_Size;
/** Name of the asset being searched for in the WAD directory. */
extern char *Opening;
/** Previous asynchronous-transfer state. */
extern Sint32 LastLoading;

/** Current state of the asynchronous file transfer. */
extern Sint32 Loading;

/** Load a complete file into a newly allocated heap buffer. */
char *FileIO_OpenLoad(char *pName);

/** Set the maximum number of CD sectors transferred per update. */
void FileIO_SetSectorsPerFrame(Sint32 sectors);

/** Initialize the CD subsystem and locate the packed asset archive. */
void FileIO_Init(void);

/** Open an asset and return the byte count required for its transfer. */
Sint32 FileIO_Open(const char *filename);

/** Begin loading the currently open asset into the supplied buffer. */
void FileIO_Load(void *where);

/** Report whether an asset exists in the packed archive. */
Sint32 FileIO_Exists(char *filename);

/** Advance the asynchronous file-transfer state machine once. */
void FileIO_Continue(void);

/** Block until the current asynchronous file transfer completes. */
void FileIO_Sync(void);

/** Return the current asset subdirectory prefix. */
char *FileIO_GetSubDir(void);

/** Replace the current asset subdirectory prefix. */
void FileIO_SetSubDir(char *subDir);

#endif // FILEIO_INC_H
