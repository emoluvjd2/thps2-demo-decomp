// FILEIO.cpp -- File loading: WAD directory lookup, asynchronous CD sector
// reads and files taken from the loaded PRE archive.

#include "TYPES.h"
#include "globals.h"
#include "DEBUG.h"
#include "GAMEFMV.h"
#include "MEM.h"
#include "PAD.h"
#include "PRE.h"
#include <LIMITS.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBCD.H>
#include <LIBETC.H>
#include <LIBGPU.H>

// Called external functions
#include <STDIO.H>
#include <STRINGS.H>
#include "PREMGR.h"
#include "REDBOOKSTATE.h"

// Public interface and file-state declarations.
#include "FILEIO.h"

static const Sint32 CdSectorBytes = 2048;
static const Sint32 CdRetryVBlanks = 100;
static const Sint32 FileWordMask = sizeof(Sint32) - 1;

// A WAD name is followed by padding, then a word each for byte offset and size.
static const Sint32 WadLocationBytes = 2 * sizeof(Sint32);
static const Sint32 WadEnd = UCHAR_MAX;

/** In-memory copy of the WAD directory, populated during FileIO_Init. */
char Directory[11 * CdSectorBytes] = {0};

enum { FileIdle, SeekFile, BeginRead, PollRead };

/** Initialized file-loader state. */
char *Where = 0;
Sint32 CurrentPos = 0;
Sint32 Loading = FileIdle;
/** Host-path template used by the debug file loader. */
static char *FilePath = "c:\\psx\\sk2demo\\????????.???";
static Sint32 FileOpen = 0;
static Sint32 SectorsPerFrame = 4;
static Sint32 ReadSyncFailures = 0;
bool SpoolerBlocksFileIO = false;
Sint32 LoadFromPRE = 0;
char *ThePREFile = 0;
Sint32 ThePREFileSize = 0;

/**
 * File-local request state.
 */
static char FileSubDirName[16];
static Sint32 FirstChar;
static Sint16 FileID;
static Sint32 FileSize;
static Sint32 Remainder;
static Sint32 NewLoad;
static Sint32 WadStart;
static CdlLOC FileStart;
static unsigned long *Dest;
static Sint32 NumSectors;
static Sint32 Start;
static char FileName[50];

// Functions

/**
 * Opens a file and loads all of it into a new heap buffer, waiting for the
 * read to finish.  The buffer is then shrunk to the file's size rounded up to
 * a four-byte boundary.
 *
 * @param pName  Name of the file to load.
 * @return Newly allocated buffer containing the complete file.
 */
char *FileIO_OpenLoad(char *pName) {
    char *pMemory = (char *)Mem_New(FileIO_Open(pName), 1, 1);
    FileIO_Load(pMemory);
    FileIO_Sync();
    // The loader keeps the low 24 bits of the word-aligned length.
    Mem_Shrink(pMemory, (FileIO_Size + FileWordMask) & (0xFFFFFF & ~FileWordMask));
    return pMemory;
}

// Round the cursor just past the name terminator up to the next word.
#define WAD_ALIGN_WORD(cursor) \
    (char *)(((Uint32)cursor + FileWordMask) & ~FileWordMask)

/**
 * Case-insensitive WAD directory search.
 *
 * @param filename  Name of the file to look for.
 * @return 1 if the file is present, 0 at the directory sentinel.
 */
Sint32 CD_There(char *filename) {
    char *header = Directory;
    char *scan = filename;

    while (*scan) {
        char letter = *scan++;
        char checkletter = *header++;
        if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
        if (checkletter >= 'A' && checkletter <= 'Z') checkletter += 'a' - 'A';

        if (checkletter != letter) {
            scan = filename;
            while (*header++) {
            }
            header = WAD_ALIGN_WORD(header) + WadLocationBytes;
            if (*header == WadEnd) return 0;
        } else if (!*scan && *header) {
            scan = filename;
            while (*header++) {
            }
            header = WAD_ALIGN_WORD(header) + WadLocationBytes;
            if (*header == WadEnd) return 0;
        }
    }

    return 1;
}

/**
 * Store the CD sector budget per frame. The front end raises it to 2000
 * while a level loads and restores it to 4 afterwards.
 *
 * @param n  Requested sectors per frame.
 */
void FileIO_SetSectorsPerFrame(Sint32 n) {
    SectorsPerFrame = n;
}

/**
 * Initialize the CD subsystem, load the WAD directory, and locate the main WAD.
 * Failed initialization and file searches are retried after short VSync waits.
 */
void FileIO_Init(void) {
    CdlFILE fp;
    Sint32 nsector;

    Loading = FileIdle;
    CdSetDebug(0);

    while (CdInit() == 0) {
        printf("Retry CdInit\n");
        for (Sint32 i = 0; i < CdRetryVBlanks; ++i) {
            VSync(0);
        }
    }

    while (CdSearchFile(&fp, "\\CD.HED;1") == 0) {
        while (CdInit() == 0) {
            for (Sint32 i = 0; i < CdRetryVBlanks; ++i) {
                VSync(0);
            }
        }
        for (Sint32 i = 0; i < CdRetryVBlanks; ++i) {
            VSync(0);
        }
    }

    nsector = (fp.size + CdSectorBytes - 1) / CdSectorBytes;
    CdControl(CdlSetloc, (Uint8 *)&fp.pos, 0);
    CdRead(nsector, (u_long *)Directory, CdlModeSpeed);

    while (CdReadSync(1, 0) > 0) {
        VSync(0);
    }

    while (CdSearchFile(&fp, "\\CD.WAD;1") == 0) {
        for (Sint32 i = 0; i < CdRetryVBlanks; ++i) {
            VSync(0);
        }
    }

    WadStart = CdPosToInt(&fp.pos);
    ReadSyncFailures = 0;
}

/**
 * Open an asset from the loaded PRE archive or locate it in the WAD table.
 * Sets FileIO_Size to the file's exact size.  Reaching the end of the WAD
 * directory without a match fills a small box in each display buffer blue.
 *
 * @param filename  Name of the file to open.
 * @return Exact PRE size, or the sector-rounded CD transfer size.
 */
Sint32 FileIO_Open(const char *filename) {
    char *header;
    char *scan;
    Sint32 len;

    CurrentPos = 0;
    // The debug and archive interfaces predate const filenames.
    char *const name = (char *)filename;
    Debug_String(name, 345, "fileio.cpp");

    // PRE names are case-sensitive. A failed lookup falls through to the WAD.
    LoadFromPRE = 0;
    if (PREMgr != 0) {
        ThePREFile = PREMgr->getFile(name, &ThePREFileSize);
        if (ThePREFile != 0) {
            LoadFromPRE = 1;
            FileOpen = 1;
            FileIO_Size = ThePREFileSize;
            return ThePREFileSize;
        }
    }

    // WAD names are compared without regard to ASCII case.
    Debug_String(name, 372, "fileio.cpp");
    header = Directory;
    Opening = name;
    scan = name;
    while (*scan) {
        char letter = *scan++;
        char checkletter = *header++;
        if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
        if (checkletter >= 'A' && checkletter <= 'Z') checkletter += 'a' - 'A';

        if (checkletter != letter) {
            scan = name;
            while (*header++) {
            }
            header = WAD_ALIGN_WORD(header) + WadLocationBytes;
            if (*header == WadEnd) {
                RECT rect = {485, 18, 10, 10};
                ClearImage(&rect, 0, 0, 255);
                rect.y += 256;
                ClearImage(&rect, 0, 0, 255);
            }
        } else if (!*scan && *header) {
            scan = name;
            while (*header++) {
            }
            header = WAD_ALIGN_WORD(header) + WadLocationBytes;
            if (*header == WadEnd) {
                RECT rect = {485, 18, 10, 10};
                ClearImage(&rect, 0, 0, 255);
                rect.y += 256;
                ClearImage(&rect, 0, 0, 255);
            }
        }
    }

    header = WAD_ALIGN_WORD(header + 1);
    Start = *(const Sint32 *)header;
    header += sizeof(Start);
    len = *(const Sint32 *)header;
    FileIO_Size = len;
    NumSectors = (len + CdSectorBytes - 1) / CdSectorBytes;
    FileSize = NumSectors * CdSectorBytes;
    FileOpen = 1;

    if (Pad[0].LeftTwo.Pressed != 0) {
        printf("(%d) ", FileSize);
    }

    Debug_String(name, 527, "fileio.cpp");
    return FileSize;
}

#undef WAD_ALIGN_WORD

/**
 * Start loading the open file into the requested destination.
 * PRE-backed files are copied immediately; CD-backed files enter the async
 * state machine advanced by FileIO_Continue.
 *
 * @param where  Destination buffer for the open file.
 */
void FileIO_Load(void *where) {
    if (PREMgr && LoadFromPRE) {
        Mem_Copy(where, ThePREFile, ThePREFileSize);
        FileOpen = 0;
        return;
    }

    Sint32 Free0 = HeapDefs[0][1] - HeapDefs[0][0] - Used[0];
    Sint32 Free1 = HeapDefs[1][1] - HeapDefs[1][0] - Used[1];
    if (Pad[0].LeftTwo.Pressed != 0) {
        printf(" Heaps: Small(0) %d, Large(1) %d", Free0, Free1);
    }

    GameFMV_StopFMV();

    Dest = (u_long *)where;
    CdIntToPos(Start / CdSectorBytes + WadStart, &FileStart);

    Loading = SeekFile;
    Redbook_XACheckSectorOnVSync = 0;
    Redbook_XAModeSet = 0;
    CurrentPos = 0;
    FileIO_Continue();
}

/**
 * Reports whether a file is listed in the WAD directory, ignoring case.  The
 * loaded PRE archive is not searched.
 *
 * @param filename  Name of the file to look for.
 * @return 1 when the name is in the WAD directory, 0 otherwise.
 */
Sint32 FileIO_Exists(char *filename) {
    return CD_There(filename);
}

/**
 * Advance the asynchronous CD-read state machine by one step.
 * Read failures are retried and signaled by flashing the screen red.
 */
void FileIO_Continue(void) {
    Sint32 ReadError;
    Uint8 result[100];
    Sint32 status;

    if (LoadFromPRE) {
        Loading = FileIdle;
        return;
    }

    LastLoading = Loading;
    ReadError = 0;
    switch (Loading) {
    case FileIdle:
        break;
    case SeekFile:
        CurrentPos = 0;
        if (CdControl(CdlSetloc, (Uint8 *)&FileStart, 0) == 0) {
            ReadError = 1;
            break;
        }
        Loading = BeginRead;
        // Fall through to begin the read immediately.
    case BeginRead:
        if (CdRead(NumSectors, Dest, CdlModeStream | CdlModeSpeed) == 0) {
            ReadError = 1;
            Loading = SeekFile;
            break;
        }
        Loading = PollRead;
        // Fall through to poll once before returning.
    case PollRead:
        if (CurrentPos == FileSize) {
            Loading = FileIdle;
            FileOpen = 0;
            break;
        }
        Pad_Update();
        status = CdReadSync(1, result);
        if (status > 0) {
            ReadSyncFailures = 0;
        } else if (status < 0) {
            ReadSyncFailures++;
            if (ReadSyncFailures >= 5) {
                ReadSyncFailures = 0;
                Loading = SeekFile;
            }
            ReadError = 1;
        } else {
            // The next poll closes the file.
            CurrentPos = FileSize;
        }
        break;
    }

    if (ReadError) {
        RECT rect = {485, 18, 10, 10};
        ClearImage(&rect, 255, 0, 0);
        rect.y += 256;
        ClearImage(&rect, 255, 0, 0);
    }
}

/**
 * Waits for the load started by FileIO_Load to finish.  A PRE-backed load has
 * already been copied, so only the loading flags are cleared; a CD load is
 * stepped with FileIO_Continue until Loading drops to zero, then once more.
 */
void FileIO_Sync(void) {
    if (LoadFromPRE) {
        Loading = FileIdle;
        LoadFromPRE = 0;
    } else {
        while (Loading) {
            FileIO_Continue();
        }
        FileIO_Continue();
    }
}

/**
 * Returns the subdirectory name last stored by FileIO_SetSubDir.
 *
 * @return Pointer to the 16-byte subdirectory name buffer.
 */
char *FileIO_GetSubDir(void) {
    return FileSubDirName;
}

/**
 * Stores a subdirectory name for later retrieval with FileIO_GetSubDir.
 * Callers save the previous name first and restore it when they are done.
 *
 * @param subDir  Subdirectory name; copied without a length check into a
 *                16-byte buffer.
 */
void FileIO_SetSubDir(char *subDir) {
    strcpy(FileSubDirName, subDir);
}

/** Exact size and name of the file being opened, and the previous Loading state. */
Sint32 FileIO_Size = 0;
char *Opening = 0;
Sint32 LastLoading = FileIdle;
