// FILEIO.cpp -- File loading: WAD directory lookup, asynchronous CD sector
// reads and files taken from the loaded PRE archive.
// Object: FILEIO.CPP, text 0x8004DC70-0x8004E4D4

#include "DEBUG.h"
#include "GAMEFMV.h"
#include "MEM.h"
#include "PAD.h"
#include "PRE.h"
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

// WAD directory, PRE archive manager and XA flags
/** In-memory copy of the WAD directory, populated during FileIO_Init. */
char Directory[22528] = {0};

/** Initialized file-loader state. */
char *Where = 0;
int CurrentPos = 0;
int Loading = 0;
/** Host-path template used by the debug file loader. */
static char *FilePath = "c:\\psx\\sk2demo\\????????.???";
static int FileOpen = 0;
static int SectorsPerFrame = 4;
static int ReadSyncFailures = 0;
bool SpoolerBlocksFileIO = false;
int LoadFromPRE = 0;
char *ThePREFile = 0;
int ThePREFileSize = 0;

/**
 * File-local request state.
 */
static char FileSubDirName[16];
static int FirstChar;
static short FileID;
static int FileSize;
static int Remainder;
static int NewLoad;
static int WadStart;
static CdlLOC FileStart;
static unsigned long *Dest;
static int NumSectors;
static int Start;

// Functions

/**
 * Opens a file and loads all of it into a new heap buffer, waiting for the
 * read to finish.  The buffer is then shrunk to the file's size rounded up to
 * a four-byte boundary.
 *
 * Address: 0x8004DC70
 *
 * @param pName  Name of the file to load.
 * @return Newly allocated buffer containing the complete file.
 */
char *FileIO_OpenLoad(char *pName) {
    int size = FileIO_Open(pName);
    char *pMemory = (char *)Mem_New(size, 1, 1);
    FileIO_Load(pMemory);
    FileIO_Sync();
    unsigned int mask = 0x00FFFFFC;
    int fileSize = FileIO_Size;
    Mem_Shrink(
        pMemory,
        (unsigned int)((fileSize + 3) & mask));
    return pMemory;
}

/**
 * Case-insensitive WAD directory search.
 *
 * Address: 0x8004DCD4
 *
 * @param filename  Name of the file to look for.
 * @return 1 if the file is present, 0 at the directory sentinel.
 */
int CD_There(char *filename) {
    char *header = Directory;
    char *scan = filename;

    if (*scan != 0) {
    next_character:
        do {
            char letter = *scan++;
            char checkletter = *header++;

            if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
            if (checkletter >= 'A' && checkletter <= 'Z') checkletter += 'a' - 'A';

            if (checkletter != letter) {
                scan = filename;
                while (*header++) {
                }
                header = (char *)(((int)header + 3) & 0xfffffffc) + 8;

                if (*header == 255) return 0;
            } else {
                if (*scan != 0) goto next_character;
                if (*header != 0) {
                    scan = filename;
                    while (*header++) {
                    }
                    header = (char *)(((int)header + 3) & 0xfffffffc) + 8;

                    if (*header == 255) return 0;
                }
            }
        } while (*scan);
    }

    return 1;
}

/**
 * Set SectorsPerFrame, the number of CD n to handle per frame, which
 * starts at 4. The front end raises it to 2000 while a level loads and sets
 * it back to 4 afterwards.
 *
 * Address: 0x8004DDC0
 *
 * @param n  New n-per-frame count.
 */
void FileIO_SetSectorsPerFrame(int n) {
    SectorsPerFrame = n;
}

/**
 * Initialize the CD subsystem, load the WAD directory, and locate the main WAD.
 * Failed initialization and file searches are retried after short VSync waits.
 *
 * Address: 0x8004DDCC
 */
void FileIO_Init(void) {
    CdlFILE fp;
    int nsector;
    int i;

    Loading = 0;
    CdSetDebug(0);

    while (CdInit() == 0) {
        printf("Retry CdInit\n");
        i = 0;
        do {
            VSync(0);
            i++;
        } while (i < 100);
    }

    while (CdSearchFile(&fp, "\\CD.HED;1") == 0) {
        while (CdInit() == 0) {
            i = 0;
            do {
                VSync(0);
                i++;
            } while (i < 100);
        }
        i = 0;
        do {
            VSync(0);
            i++;
        } while (i < 100);
    }

    nsector = (unsigned int)(fp.size + 0x7FF) >> 11;
    CdControl(2, (u_char *)&fp.pos, 0);
    CdRead(nsector, (u_long *)Directory, 128);

    while (CdReadSync(1, 0) > 0) {
        VSync(0);
    }

    while (CdSearchFile(&fp, "\\CD.WAD;1") == 0) {
        i = 0;
        do {
            VSync(0);
            i++;
        } while (i < 100);
    }

    WadStart = CdPosToInt(&fp.pos);
    ReadSyncFailures = 0;
}

/**
 * Open an asset from the loaded PRE archive or locate it in the WAD table.
 * Sets FileIO_Size to the file's exact size.  Reaching the end of the WAD
 * directory without a match fills a small box in each display buffer blue.
 *
 * Address: 0x8004DF24
 *
 * @param filename  Name of the file to open.
 * @return Exact PRE size, or the sector-rounded CD transfer size.
 */
int FileIO_Open(const char *filename) {
    char *header;
    char *scan;
    int len;

    CurrentPos = 0;
    // Debug_String takes a non-const string.
    Debug_String((char *)filename, 345, "fileio.cpp");

    // Check PRE file first
    LoadFromPRE = 0;
    if (PREMgr != 0) {
        ThePREFile = PREMgr->getFile((char *)filename, &ThePREFileSize);
        if (ThePREFile != 0) {
            LoadFromPRE = 1;
            FileOpen = 1;
            FileIO_Size = ThePREFileSize;
            return ThePREFileSize;
        }
    }

    // WAD directory search
    Debug_String((char *)filename, 372, "fileio.cpp");
    {
        unsigned int first;
        header = Directory;
        Opening = (char *)filename;
        first = *filename;
        scan = (char *)filename;
        if (first != 0) {
        next_character:
            do {
                char letter = *scan++;
            char checkletter = *header++;

            if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
            if (checkletter >= 'A' && checkletter <= 'Z') checkletter += 'a' - 'A';

            if (checkletter != letter) {
                scan = (char *)filename;
                while (*header++) {
                }
                header = (char *)(((int)header + 3) & 0xfffffffc) + 8;

                if (*header == 255) {
                    RECT rect = {485, 18, 10, 10};
                    ClearImage(&rect, 0, 0, 255);
                    rect.y += 256;
                    ClearImage(&rect, 0, 0, 255);
                }
            } else {
                if (*scan != 0) {
                    goto next_character;
                }
                if (*header != 0) {
                    scan = (char *)filename;
                    while (*header++) {
                    }
                    header = (char *)(((int)header + 3) & 0xfffffffc) + 8;

                    if (*header == 255) {
                        RECT rect = {485, 18, 10, 10};
                        ClearImage(&rect, 0, 0, 255);
                        rect.y += 256;
                        ClearImage(&rect, 0, 0, 255);
                    }
                }
            }
            } while (*scan);
        }
    }

    header = (char *)(((int)header + 4) & 0xfffffffc);
    Start = *(int *)header;
    header += 4;
    len = *(int *)header;
    FileIO_Size = len;
    NumSectors = (len + 2048 - 1) / 2048;
    FileSize = NumSectors * 2048;
    FileOpen = 1;

    if (Pad[0].LeftTwo.Pressed != 0) {
        printf("(%d) ", FileSize);
    }

    Debug_String((char *)filename, 527, "fileio.cpp");
    return FileSize;
}

/**
 * Start loading the open file into the requested destination.
 * PRE-backed files are copied immediately; CD-backed files enter the async
 * state machine advanced by FileIO_Continue.
 *
 * Address: 0x8004E19C
 *
 * @param where  Destination buffer for the open file.
 */
void FileIO_Load(void *where) {
    if (PREMgr != 0) {
        if (LoadFromPRE) {
            Mem_Copy(where, ThePREFile, ThePREFileSize);
            FileOpen = 0;
            return;
        }
    }

    {
        // Debug memory usage
        int Free0 = HeapDefs[0][1] - HeapDefs[0][0] - Used[0];
        int Free1 = HeapDefs[1][1] - HeapDefs[1][0] - Used[1];

        if (Pad[0].LeftTwo.Pressed != 0) {
            printf(" Heaps: Small(0) %d, Large(1) %d", Free0, Free1);
        }
    }

    GameFMV_StopFMV();

    Dest = (unsigned long *)where;
    {
        int startPos = Start;
        if (startPos < 0) {
            startPos += 0x7FF;
        }
        CdIntToPos((startPos >> 11) + WadStart, &FileStart);
    }

    Loading = 1;
    Redbook_XACheckSectorOnVSync = 0;
    Redbook_XAModeSet = 0;
    CurrentPos = 0;
    FileIO_Continue();
}

/**
 * Reports whether a file is listed in the WAD directory, ignoring case.  The
 * loaded PRE archive is not searched.
 *
 * Address: 0x8004E2A8
 *
 * @param filename  Name of the file to look for.
 * @return 1 when the name is in the WAD directory, 0 otherwise.
 */
int FileIO_Exists(char *filename) {
    return CD_There(filename);
}

/**
 * Advance the asynchronous CD-read state machine by one step.
 * Read failures are retried and signaled by flashing the screen red.
 *
 * Address: 0x8004E2C8
 */
void FileIO_Continue(void) {
    int ReadError;
    unsigned char result[100];
    int status;

    if (LoadFromPRE) {
        Loading = 0;
        return;
    }

    LastLoading = Loading;
    ReadError = 0;
    if (Loading == 1) goto case1;
    if (Loading < 2) goto do_retry;
    if (Loading == 2) goto case2;
    if (Loading == 3) goto case3;
    goto do_retry;

case1:
    CurrentPos = 0;
    if (CdControl(2, (u_char *)&FileStart, 0) == 0) {
        ReadError = 1;
        goto do_retry;
    }
    Loading = 2;
case2:
    if (CdRead(NumSectors, Dest, 384) == 0) {
        ReadError = 1;
        Loading = 1;
        goto do_retry;
    }
    Loading = 3;

case3:
    // case 3 body
    if (CurrentPos == FileSize) {
        Loading = 0;
        FileOpen = 0;
    } else {
        Pad_Update();
        {
            status = CdReadSync(1, result);
            if (status > 0) {
                ReadSyncFailures = 0;
            } else {
                if (status < 0) {
                    ReadSyncFailures++;
                    if (ReadSyncFailures >= 5) {
                        ReadSyncFailures = 0;
                        Loading = 1;
                    }
                    ReadError = 1;
                } else {
                    // result == 0: read complete
                    CurrentPos = FileSize;
                }
            }
        }
    }

do_retry:
    if (ReadError) {
        RECT rect = {485, 18, 10, 10};
        ClearImage(&rect, 0xFF, 0, 0);
        rect.y += 256;
        ClearImage(&rect, 0xFF, 0, 0);
    }
    return;
}

/**
 * Waits for the load started by FileIO_Load to finish.  A PRE-backed load has
 * already been copied, so only the loading flags are cleared; a CD load is
 * stepped with FileIO_Continue until Loading drops to zero, then once more.
 *
 * Address: 0x8004E478
 */
void FileIO_Sync(void) {
    if (LoadFromPRE) {
        Loading = 0;
        LoadFromPRE = 0;
    } else {
        goto loop_check;
    loop_body:
        FileIO_Continue();
    loop_check:
        if (Loading) goto loop_body;
        FileIO_Continue();
    }
}

/**
 * Returns the subdirectory name last stored by FileIO_SetSubDir.
 *
 * Address: 0x8004E4C8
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
 * Address: 0x8004E4D4
 *
 * @param subDir  Subdirectory name; copied without a length check into a
 *                16-byte buffer.
 */
void FileIO_SetSubDir(char *subDir) {
    strcpy(FileSubDirName, subDir);
}

/** Exact size and name of the file being opened, and the previous Loading state. */
int FileIO_Size = 0;
char *Opening = 0;
int LastLoading = 0;
