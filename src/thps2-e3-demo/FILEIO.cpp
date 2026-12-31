// FILEIO.cpp -- File loading: WAD directory lookup, asynchronous CD sector
// reads and files taken from the loaded PRE archive.

#include "TYPES.h"
#include "globals.h"
#include "DBAPI.h"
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

#include <STDIO.H>
#include <STRINGS.H>
#include "LOADINGSCREEN.h"
#include "PREMGR.h"
#include "REDBOOKSTATE.h"

#include "FILEIO.h"

/** Vertical blanks to wait before the disc is tried again. */
static const Sint32 CdRetryVBlanks = 100;
/** The bits that a size in whole words does not have. */
static const Sint32 FileWordMask = sizeof(Sint32) - 1;
/** Reading starts over after this many failures in a row. */
static const Sint32 MAXCDFAILURES = 5;

/** Bytes that follow a name in the WAD directory, after padding: a word each for offset and size. */
static const Sint32 WadLocationBytes = 2 * sizeof(Sint32);
/** Stands in place of the first letter of a name at the end of the directory. */
static const Sint32 WadEnd = UCHAR_MAX;

/** The WAD directory: names, places and sizes of the files on the disc. FileIO_Init loads it. */
char Directory[11 * SECTORSIZE] = {0};

/** Steps of reading a file. */
enum { NOTLOADING, SEEKING, STARTREAD, LOADING };

/** Nothing uses it. */
char *Where = 0;
/** Bytes read so far: none, or the whole file. */
Sint32 CurrentPos = 0;
/** Step of the file being read. */
Sint32 Loading = NOTLOADING;
/** Where files are on the development machine. Nothing uses it. */
static char *FilePath = "c:\\psx\\sk2\\????????.???";
/** Set while a file is open, but never read. */
static Sint32 FileOpen = 0;
/** Sectors to read in a frame. Nothing reads it: files are read in one piece. */
static Sint32 SectorsPerFrame = PlayingSectorsPerFrame;
/** Failures in a row, up to MAXCDFAILURES. */
static Sint32 ReadSyncFailures = 0;
/** Set while the spooler reads from the disc; the music keeps off it meanwhile. */
bool SpoolerBlocksFileIO = false;
/** Whether the open file is part of the loaded PRE archive, and where. */
Sint32 LoadFromPRE = 0;
char *ThePREFile = 0;
Sint32 ThePREFileSize = 0;

/** Name kept for FileIO_GetSubDir. */
static char FileSubDirName[16];
/** Nothing uses these two. */
static Sint32 FirstChar;
static Sint16 FileID;
/** Bytes to read for the open file, in whole sectors. */
static Sint32 FileSize;
/** Nothing uses these two. */
static Sint32 Remainder;
static Sint32 NewLoad;
/** First sector of the archive. */
static Sint32 WadStart;
/** Place of the open file on the disc, and where it is read to. */
static CdlLOC FileStart;
static unsigned long *Dest;
static Sint32 NumSectors;
/** Offset of the open file in the archive. */
static Sint32 Start;
/** Nothing uses it. */
static char FileName[50];

/** Return the first whole word at or after a place in the WAD directory. */
#define AlignToWord(pPlace) ((char *)(((Uint32)(pPlace) + FileWordMask) & ~FileWordMask))

/**
 * Opens a file and loads all of it into a new heap buffer, waiting for the
 * read to finish.  The buffer is then shrunk to the file's size rounded up to
 * a four-byte boundary.
 *
 * @param pName  Name of the file to load.
 * @param whichHeap  SMALLHEAP or BIGHEAP.
 * @return Newly allocated buffer containing the complete file.
 */
char *FileIO_OpenLoad(char *pName, Sint32 whichHeap)
{
    char *pMemory = (char *)Mem_New(FileIO_Open(pName), whichHeap, 1);
    FileIO_Load(pMemory);
    FileIO_Sync();
    // The loader keeps the low 24 bits of the word-aligned length.
    Mem_Shrink(pMemory, (FileIO_Size + FileWordMask) & (0xFFFFFF & ~FileWordMask));
    return pMemory;
}

/**
 * Case-insensitive WAD directory search.
 *
 * @param filename  Name of the file to look for.
 * @return 1 if the file is present, 0 at the directory sentinel.
 */
Sint32 CD_There(char *filename)
{
    char *header = Directory;
    char *scan = filename;

    while (*scan)
    {
        char letter = *scan++;
        char checkletter = *header++;
        if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
        if (checkletter >= 'A' && checkletter <= 'Z') checkletter += 'a' - 'A';

        if (checkletter != letter)
        {
            scan = filename;
            while (*header++)
            {
            }
            header = AlignToWord(header) + WadLocationBytes;
            if (*header == WadEnd) return 0;
        }
        else if (!*scan && *header)
        {
            scan = filename;
            while (*header++)
            {
            }
            header = AlignToWord(header) + WadLocationBytes;
            if (*header == WadEnd) return 0;
        }
    }

    return 1;
}

/**
 * Store how many sectors to read in a frame. The front end asks for
 * LoadingSectorsPerFrame while a level loads and for PlayingSectorsPerFrame
 * afterward, but files are read in one piece.
 *
 * @param n Requested sectors per frame.
 */
void FileIO_SetSectorsPerFrame(Sint32 n)
{
    SectorsPerFrame = n;
}

/**
 * Initialize the CD subsystem, load the WAD directory, and locate the main WAD.
 * Failed initialization and file searches are retried after short VSync waits.
 */
void FileIO_Init(void)
{
    CdlFILE fp;
    Sint32 nsector;

    Loading = NOTLOADING;
    CdSetDebug(0);

    while (CdInit() == 0)
    {
        printf("Retry CdInit\n");
        for (Sint32 i = 0; i < CdRetryVBlanks; ++i)
        {
            VSync(0);
        }
    }

    while (CdSearchFile(&fp, "\\CD.HED;1") == 0)
    {
        while (CdInit() == 0)
        {
            for (Sint32 i = 0; i < CdRetryVBlanks; ++i)
            {
                VSync(0);
            }
        }
        for (Sint32 i = 0; i < CdRetryVBlanks; ++i)
        {
            VSync(0);
        }
    }

    nsector = (fp.size + SECTORSIZE - 1) / SECTORSIZE;
    CdControl(CdlSetloc, (Uint8 *)&fp.pos, 0);
    CdRead(nsector, (u_long *)Directory, CdlModeSpeed);

    while (CdReadSync(1, 0) > 0)
    {
        VSync(0);
    }

    while (CdSearchFile(&fp, "\\CD.WAD;1") == 0)
    {
        for (Sint32 i = 0; i < CdRetryVBlanks; ++i)
        {
            VSync(0);
        }
    }

    WadStart = CdPosToInt(&fp.pos);
    ReadSyncFailures = 0;
}

/**
 * Open an asset from the loaded PRE archive or locate it in the WAD table.
 * Sets FileIO_Size to the file's exact size.  Reaching the end of the WAD
 * directory without a match prints the name and fills a small box in each
 * display buffer blue. Then the search runs on past the end: a mistake of the
 * original.
 *
 * @param filename  Name of the file to open.
 * @return Exact PRE size, or the sector-rounded CD transfer size.
 */
Sint32 FileIO_Open(const char *filename)
{
    char *header;
    char *scan;
    Sint32 len;

    CurrentPos = 0;
    // Debug_String and the archive take a name that is not const.
    char *name = (char *)filename;
    // The numbers are the lines of these calls in the game's own file.
    Debug_String(name, 383, "fileio.cpp");

    // PRE names are case-sensitive. A failed lookup falls through to the WAD.
    LoadFromPRE = 0;
    if (PREMgr != 0)
    {
        ThePREFile = PREMgr->getFile(name, &ThePREFileSize);
        if (ThePREFile != 0)
        {
            LoadFromPRE = 1;
            FileOpen = 1;
            FileIO_Size = ThePREFileSize;
            return ThePREFileSize;
        }
    }

    // WAD names are compared without regard to ASCII case.
    Debug_String(name, 410, "fileio.cpp");
    Opening = name;
    // With L2 held down, each file prints its name, and further below its size.
    if (Pad[0].LeftTwo.Pressed != 0)
    {
        printf("\n%s", name);
    }

    header = Directory;
    scan = name;
    while (*scan)
    {
        char letter = *scan++;
        char checkletter = *header++;
        if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
        if (checkletter >= 'A' && checkletter <= 'Z') checkletter += 'a' - 'A';

        if (checkletter != letter)
        {
            scan = name;
            while (*header++)
            {
            }
            header = AlignToWord(header) + WadLocationBytes;
            if (*header == WadEnd)
            {
                printf("\n%s missing!\n", name);
                RECT rect = {485, 18, 10, 10};
                ClearImage(&rect, 0, 0, 255);
                rect.y += DbFrameBufferHeight;
                ClearImage(&rect, 0, 0, 255);
            }
        }
        else if (!*scan && *header)
        {
            scan = name;
            while (*header++)
            {
            }
            header = AlignToWord(header) + WadLocationBytes;
            if (*header == WadEnd)
            {
                printf("\n%s missing!\n", name);
                RECT rect = {485, 18, 10, 10};
                ClearImage(&rect, 0, 0, 255);
                rect.y += DbFrameBufferHeight;
                ClearImage(&rect, 0, 0, 255);
            }
        }
    }

    header = AlignToWord(header + 1);
    Start = *(Sint32 *)header;
    header += sizeof(Start);
    len = *(Sint32 *)header;
    FileIO_Size = len;
    NumSectors = (len + SECTORSIZE - 1) / SECTORSIZE;
    FileSize = NumSectors * SECTORSIZE;
    FileOpen = 1;

    if (Pad[0].LeftTwo.Pressed != 0)
    {
        printf("(%d) ", FileSize);
    }

    Debug_String(name, 600, "fileio.cpp");
    return FileSize;
}

/**
 * Start loading the open file into the requested destination.
 * PRE-backed files are copied immediately; CD-backed files enter the async
 * state machine advanced by FileIO_Continue.
 *
 * @param where  Destination buffer for the open file.
 */
void FileIO_Load(void *where)
{
    if (PREMgr && LoadFromPRE)
    {
        Mem_Copy(where, ThePREFile, ThePREFileSize);
        FileOpen = 0;
        return;
    }

    GameFMV_StopFMV();

    Dest = (u_long *)where;
    CdIntToPos(Start / SECTORSIZE + WadStart, &FileStart);

    Loading = SEEKING;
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
Sint32 FileIO_Exists(char *filename)
{
    return CD_There(filename);
}

/**
 * Advance the asynchronous CD-read state machine by one step. Reading starts over after
 * MAXCDFAILURES failures in a row, and each failure fills a small box in each display
 * buffer red.
 */
void FileIO_Continue(void)
{
    Sint32 ReadError;
    Uint8 result[100];
    Sint32 status;

    if (LoadFromPRE)
    {
        Loading = NOTLOADING;
        return;
    }

    LastLoading = Loading;
    ReadError = 0;
    switch (Loading)
    {
    case NOTLOADING: break;
    case SEEKING:
        CurrentPos = 0;
        if (CdControl(CdlSetloc, (Uint8 *)&FileStart, 0) == 0)
        {
            ReadError = 1;
            break;
        }
        Loading = STARTREAD;
        // Fall through to begin the read immediately.
    case STARTREAD:
        if (CdRead(NumSectors, Dest, CdlModeStream | CdlModeSpeed) == 0)
        {
            ReadError = 1;
            Loading = SEEKING;
            break;
        }
        Loading = LOADING;
        // Fall through to poll once before returning.
    case LOADING:
        if (CurrentPos == FileSize)
        {
            Loading = NOTLOADING;
            FileOpen = 0;
            break;
        }
        Pad_Update();
        status = CdReadSync(1, result);
        if (status > 0)
        {
            ReadSyncFailures = 0;
        }
        else if (status < 0)
        {
            ReadSyncFailures++;
            if (ReadSyncFailures >= MAXCDFAILURES)
            {
                ReadSyncFailures = 0;
                Loading = SEEKING;
            }
            ReadError = 1;
        }
        else
        {
            // The next poll closes the file.
            CurrentPos = FileSize;
        }
        break;
    }

    if (ReadError)
    {
        RECT rect = {485, 18, 10, 10};
        ClearImage(&rect, 255, 0, 0);
        rect.y += DbFrameBufferHeight;
        ClearImage(&rect, 255, 0, 0);
    }

    LoadingScreen_UpdateProgress();
}

/**
 * Waits for the load started by FileIO_Load to finish.  A PRE-backed load has
 * already been copied, so only the loading flags are cleared; a CD load is
 * stepped with FileIO_Continue until Loading drops to zero, then once more.
 */
void FileIO_Sync(void)
{
    if (LoadFromPRE)
    {
        Loading = NOTLOADING;
        LoadFromPRE = 0;
    }
    else
    {
        while (Loading)
        {
            FileIO_Continue();
            LoadingScreen_UpdateProgress();
        }
        FileIO_Continue();
    }
}

/**
 * Returns the folder name last stored by FileIO_SetSubDir. Nothing uses it to find a
 * file.
 *
 * @return Pointer to the 16-byte subdirectory name buffer.
 */
char *FileIO_GetSubDir(void)
{
    return FileSubDirName;
}

/**
 * Stores a subdirectory name for later retrieval with FileIO_GetSubDir.
 * Callers save the previous name first and restore it when they are done.
 *
 * @param subDir  Subdirectory name; copied without a length check into a
 *                16-byte buffer.
 */
void FileIO_SetSubDir(char *subDir)
{
    strcpy(FileSubDirName, subDir);
}

/** Bytes in the open file. */
Sint32 FileIO_Size = 0;
/** Name of the file being opened; nothing reads it. */
char *Opening = 0;
/** Step before the current one; nothing reads it. */
Sint32 LastLoading = NOTLOADING;
