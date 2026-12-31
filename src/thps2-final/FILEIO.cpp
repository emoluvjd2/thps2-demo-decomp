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

/**
 * One file of the disc directory: the checksum of its name, and its place and
 * size in the archive. The last entry's checksum is 0.
 */
struct SHedEntry
{
    Uint32 Checksum;
    Sint32 Offset;
    Sint32 Size;
};

/** The directory's place on the disc. */
static CdlFILE HedFile = {{0}};

/** Nothing uses it. */
static char Directory[20] = "";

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
/** The disc directory while it is in memory. */
static SHedEntry *pHed = 0;
/** Failures in a row, up to MAXCDFAILURES. */
static Sint32 ReadSyncFailures = 0;

/** Bytes in the open file. */
Sint32 FileIO_Size;
/** Nothing uses it. */
SHedEntry HedFileInfo;
/** Name of the file being opened; nothing reads it. */
char *Opening;
/** Name of the file opened last. */
char LastFile[16];
/** Step before the current one; nothing reads it. */
Sint32 LastLoading;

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

/**
 * Find the disc directory. The disc is started again after each failure.
 */
static void FindHed(void)
{
    while (CdSearchFile(&HedFile, "\\CD.HED;1") == 0)
    {
        Sint32 i;
        while (CdInit() == 0)
        {
            for (i = 0; i < CdRetryVBlanks; ++i)
            {
                VSync(0);
            }
        }
        for (i = 0; i < CdRetryVBlanks; ++i)
        {
            VSync(0);
        }
    }
}

/** Set while the spooler reads from the disc; the music keeps off it meanwhile. */
bool SpoolerBlocksFileIO = false;
/** Whether the open file is part of the loaded PRE archive, and where. */
Sint32 LoadFromPRE = 0;
char *ThePREFile = 0;
Sint32 ThePREFileSize = 0;

/**
 * Load the disc directory unless it is in memory.
 */
void FileIO_LoadHed(void)
{
    if (pHed == 0)
    {
        Sint32 nsector = (HedFile.size + SECTORSIZE - 1) / SECTORSIZE;
        pHed = (SHedEntry *)Mem_New(nsector * SECTORSIZE, BIGHEAP, 1);
        CdControl(CdlSetloc, (Uint8 *)&HedFile.pos, 0);
        CdRead(nsector, (u_long *)pHed, CdlModeSpeed);
        while (CdReadSync(1, 0) > 0)
        {
            VSync(0);
        }
    }
}

/**
 * Free the disc directory.
 */
void FileIO_UnloadHed(void)
{
    if (pHed != 0)
    {
        Mem_Delete(pHed);
        pHed = 0;
    }
}

/**
 * Get the checksum the disc directory holds for a file's name. Upper case and
 * lower case letters count as the same.
 */
static Uint32 FileIO_CheckSum(char *p)
{
    Uint32 sum = NameChecksumStart;
    while (*p)
    {
        Uint8 c = *p++;
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        c ^= sum;
        for (Sint32 i = 0; i < 8; i++)
        {
            sum = (sum << 1) | (sum >> 31);
            if (c & 1) sum ^= NameChecksumPolynomial;
            c >>= 1;
        }
    }
    return sum;
}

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
 * Start the disc drive and find the disc directory and the archive.
 * Failed initialization and file searches are retried after short VSync waits.
 */
void FileIO_Init(void)
{
    CdlFILE fp;

    Loading = NOTLOADING;
    CdSetDebug(0);

    while (CdInit() == 0)
    {
        for (Sint32 i = 0; i < CdRetryVBlanks; ++i)
        {
            VSync(0);
        }
    }

    FindHed();
    FileIO_LoadHed();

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
 * directory without a match fills a small box in each display buffer blue. Then
 * the place of the file is read from address zero: a mistake of the original.
 *
 * @param filename  Name of the file to open.
 * @return Exact PRE size, or the sector-rounded CD transfer size.
 */
Sint32 FileIO_Open(char *filename)
{
    CurrentPos = 0;
    FileIO_LoadHed();
    // The numbers are the lines of these calls in the game's own file.
    Debug_String(filename, 715, "fileio.cpp");
    strcpy(LastFile, filename);

    // PRE names are case-sensitive. A failed lookup falls through to the WAD.
    LoadFromPRE = 0;
    if (PREMgr != 0)
    {
        ThePREFile = PREMgr->getFile(filename, &ThePREFileSize);
        if (ThePREFile != 0)
        {
            LoadFromPRE = 1;
            FileOpen = 1;
            FileIO_Size = ThePREFileSize;
            return ThePREFileSize;
        }
    }

    Debug_String(filename, 752, "fileio.cpp");
    Opening = filename;
    Uint32 checksum = FileIO_CheckSum(filename);
    Sint32 *pLocation = 0;
    for (SHedEntry *pEntry = pHed; pEntry->Checksum != 0; pEntry++)
    {
        if (pEntry->Checksum == checksum)
        {
            pLocation = &pEntry->Offset;
            break;
        }
    }
    if (pLocation == 0)
    {
        RECT rect = {485, 18, 10, 10};
        ClearImage(&rect, 0, 0, 255);
        rect.y += DbFrameBufferHeight;
        ClearImage(&rect, 0, 0, 255);
    }

    // The offset of the file is followed by its size.
    Start = *pLocation++;
    FileIO_Size = *pLocation;
    NumSectors = (FileIO_Size + SECTORSIZE - 1) / SECTORSIZE;
    FileSize = NumSectors * SECTORSIZE;
    FileOpen = 1;

    Debug_String(filename, 936, "fileio.cpp");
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
    FileIO_LoadHed();
    Uint32 checksum = FileIO_CheckSum(filename);
    for (SHedEntry *pEntry = pHed; pEntry->Checksum != 0; pEntry++)
    {
        if (pEntry->Checksum == checksum) return 1;
    }
    return 0;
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
