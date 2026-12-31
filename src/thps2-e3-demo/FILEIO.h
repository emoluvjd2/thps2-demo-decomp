// Public interface for FILEIO.cpp.
#ifndef FILEIO_INC_H
#define FILEIO_INC_H

#include "TYPES.h"

/** Bytes of data in a sector of the disc. */
const Sint32 SECTORSIZE = 2048;

/** Start and divisor of the checksum of a name, the CRC of the disc directory. */
const Uint32 NameChecksumStart = 0xFFFFFFFF;
const Uint32 NameChecksumPolynomial = 0xEDB88320;

/** Exact byte size of the currently opened asset. */
extern Sint32 FileIO_Size;

/** Name of the file being opened; nothing reads it. */
extern char *Opening;

/** Step before the current one; nothing reads it. */
extern Sint32 LastLoading;

/** Current state of the asynchronous file transfer. */
extern Sint32 Loading;

/** Load a complete file into a new buffer in one of the heaps. */
char *FileIO_OpenLoad(char *pName, Sint32 whichHeap);

/** Sectors asked for in a frame while a level loads, and afterward. */
enum { LoadingSectorsPerFrame = 2000, PlayingSectorsPerFrame = 4 };

/** Store how many sectors to read in a frame. Nothing uses the number. */
void FileIO_SetSectorsPerFrame(Sint32 n);

/** Initialize the CD subsystem and locate the packed asset archive. */
void FileIO_Init(void);
/** Load the disc directory unless it is in memory. */
void FileIO_LoadHed(void);
/** Free the disc directory. */
void FileIO_UnloadHed(void);

/** Open an asset and return the byte count required for its transfer. */
Sint32 FileIO_Open(const char *filename);

/** Begin loading the currently open asset into the supplied buffer. */
void FileIO_Load(void *where);

/** Report whether the disc directory lists a file. */
Sint32 FileIO_Exists(char *filename);

/** Advance the asynchronous file-transfer state machine once. */
void FileIO_Continue(void);

/** Block until the current asynchronous file transfer completes. */
void FileIO_Sync(void);

/** Return the folder name that was stored last. */
char *FileIO_GetSubDir(void);

/** Store a folder name. */
void FileIO_SetSubDir(char *subDir);

#endif // FILEIO_INC_H
