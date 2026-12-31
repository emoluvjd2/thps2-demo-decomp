// SPOOLER.cpp -- The file spooler: a queue of up to 64 files loaded one after
// another in the background, through the PSX region spooler or plain FileIO.

#include "TYPES.h"
#include "globals.h"
#include "FILEIO.h"
#include "SPOOLER.h"
#include "SPOOLSTATE.h"

#include "SPOOL.h"
#include "PSXREGION.h"
#include "MEM.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Values of Spooler::mStatus. */
static const Sint32 STOPPED = 0;
static const Sint32 AM_SPOOLING = 1;
static const Sint32 PAUSED = 2;

/** Values of SpoolItem::type: a file of any kind, or the models and textures of a region. */
static const Sint32 TYPE_NORMAL = 0;
static const Sint32 TYPE_PSX = 1;

/** Globally active spooler instance. */
Spooler *Spooler::SpoolMgr = 0;

/**
 * Allocate and construct the globally active spooler.
 */
void Spooler::Init()
{
    SpoolMgr = new Spooler;
}

/**
 * Destroy the globally active spooler and clear its singleton pointer.
 */
void Spooler::Cleanup()
{
    if (SpoolMgr != 0)
    {
        delete SpoolMgr;
        SpoolMgr = 0;
    }
}

/**
 * Fill an array by alternating outward from a selected first index.
 *
 * @param array Destination array containing exactly `num` entries.
 * @param num Number of circular indices to emit.
 * @param first Index placed first in the output order.
 */
void Spooler::OrderHelper(Sint32 *array, Sint32 num, Sint32 first)
{
    Sint32 bottom = first;
    Sint32 top = first + 1;
    Sint32 n = 0;
    while (1)
    {
        if (top >= num) top = 0;
        *array++ = bottom;
        if (++n == num) break;
        *array++ = top;
        if (++n == num) break;
        bottom--;
        if (bottom < 0) bottom = num - 1;
        top++;
    }
}

/**
 * Initialize the manager and every fixed queue entry.
 */
Spooler::Spooler()
{
    mNumItems = 0;
    mCurrentItem = 0;
    mStatus = STOPPED;
    SpoolerBlocksFileIO = false;

    for (Sint32 i = 0; i < MAX_SPOOL_ITEMS; i++)
    {
        mItem[i].isAvailable = false;
        mItem[i].pData = 0;
        mItem[i].region = NoRegion;
    }
}

/**
 * Reset every queued resource.
 */
Spooler::~Spooler()
{
    Reset();
}

/**
 * Finish an active request, release every queue entry, and reset the manager.
 */
void Spooler::Reset()
{
    if (mStatus == AM_SPOOLING) Pause();

    for (Sint32 i = 0; i < MAX_SPOOL_ITEMS; i++)
        KillFile(i);

    mNumItems = 0;
    mCurrentItem = 0;
    mStatus = STOPPED;
    SpoolerBlocksFileIO = false;
}

/**
 * Wait until the current file is loaded, so that others can use the disc. A second
 * call without Continue between them would count the next file as loaded too.
 */
void Spooler::Pause()
{
    if (mStatus != STOPPED)
    {
        SpoolerBlocksFileIO = false;
        if (mItem[mCurrentItem].type == TYPE_PSX)
        {
            Spool_Sync();
        }
        else
        {
            FileIO_Sync();
        }
        EndCurrentFile();
        if (mStatus != STOPPED) mStatus = PAUSED;
    }
}

/**
 * Go on with the next file after a pause.
 */
void Spooler::Continue()
{
    if (mStatus == PAUSED)
    {
        SpoolerBlocksFileIO = true;
        mStatus = AM_SPOOLING;
        BeginSpoolingCurrentFile();
    }
}

/**
 * Queue a filename for later loading.
 *
 * Lower- or upper-case PSX extensions select the region spooler and are
 * stripped from its stored region name. Other files use ordinary FileIO.
 *
 * @param filename  Dotted filename that fits in the 16-byte name field.
 * @param ignoreExt  Nonzero to force normal FileIO loading.
 * @param heap  Heap for the data of a normal file.
 * @param size  Bytes to allocate for a normal file, or SpoolWholeFile for all of it.
 * @return Queued slot index.
 */
Sint32 Spooler::AddFile(char *filename, Sint32 ignoreExt, Sint32 heap, Sint32 size)
{
    sprintf(mItem[mNumItems].name, "%s", filename);

    Sint32 n = 0;
    while (filename[n] != '.')
        n++;

    if (!ignoreExt && strcmp(filename + n + 1, "psx") == 0)
    {
        mItem[mNumItems].type = TYPE_PSX;
        mItem[mNumItems].name[n] = 0;
    }
    else if (!ignoreExt && strcmp(filename + n + 1, "PSX") == 0)
    {
        mItem[mNumItems].type = TYPE_PSX;
        mItem[mNumItems].name[n] = 0;
    }
    else
    {
        mItem[mNumItems].type = TYPE_NORMAL;
    }
    mItem[mNumItems].whichHeap = heap;
    mItem[mNumItems].padSize = size;

    return mNumItems++;
}

/**
 * Mark the queue active and begin its first pending request.
 */
void Spooler::Spooool()
{
    mStatus = AM_SPOOLING;
    SpoolerBlocksFileIO = true;
    BeginSpoolingCurrentFile();
}

/**
 * Report whether every queued item has been processed.
 *
 * @return True when the current index has reached the item count.
 */
bool Spooler::IsSetDone()
{
    return mCurrentItem == mNumItems;
}

/**
 * Advance the current asynchronous request and start the next one when ready.
 */
void Spooler::Update()
{
    if (mStatus == AM_SPOOLING)
    {
        SpoolerBlocksFileIO = false;
        if (mItem[mCurrentItem].type == TYPE_PSX)
        {
            FileIO_Continue();
            Spool_Continue();
        }
        else
        {
            FileIO_Continue();
        }
        SpoolerBlocksFileIO = true;
        if (Loading == 0)
        {
            EndCurrentFile();
            if (mStatus != STOPPED) BeginSpoolingCurrentFile();
        }
    }
}

/**
 * Start the current queue entry with either PSX spooling or FileIO loading,
 * store the resulting region or data handle, and restore FileIO blocking.
 */
void Spooler::BeginSpoolingCurrentFile()
{
    SpoolerBlocksFileIO = false;

    if (mItem[mCurrentItem].type == TYPE_PSX)
    {
        mItem[mCurrentItem].region = Spool_PSX(mItem[mCurrentItem].name, FILE_PSX_NOPROCESS, 1, BIGHEAP);
    }
    else
    {
        Sint32 size = FileIO_Open(mItem[mCurrentItem].name);
        if (mItem[mCurrentItem].padSize != SpoolWholeFile) size = mItem[mCurrentItem].padSize;
        mItem[mCurrentItem].pData = (Uint8 *)Mem_New(size, mItem[mCurrentItem].whichHeap, 1);
        FileIO_Load(mItem[mCurrentItem].pData);
    }

    SpoolerBlocksFileIO = true;
}

/**
 * Mark the current file as loaded and move on to the next one.  The spooler is
 * idle again after the last.
 */
void Spooler::EndCurrentFile()
{
    mItem[mCurrentItem].isAvailable = true;
    mCurrentItem++;
    if (mCurrentItem == mNumItems)
    {
        mStatus = STOPPED;
        SpoolerBlocksFileIO = false;
    }
}

/**
 * Report whether the requested queue entry is available.
 *
 * @param id Queue entry index returned by AddFile.
 * @return True once the entry is ready to consume.
 */
bool Spooler::IsFileLoaded(Sint32 id)
{
    if (mItem[id].isAvailable) return true;
    return false;
}

/**
 * Transfer ownership of a loaded file buffer to the caller.
 *
 * @param id Queue entry index returned by AddFile.
 * @return Loaded data pointer; the queue entry no longer owns it.
 */
void *Spooler::GetFile(Sint32 id)
{
    Uint8 *pData = mItem[id].pData;
    mItem[id].pData = 0;
    mItem[id].isAvailable = false;
    return pData;
}

/**
 * Release a loaded spool entry. PSX entries are processed and cleared through
 * the spool system, but stay marked as available; normal FileIO entries free
 * their data buffer.
 *
 * @param slot Queue entry index returned by AddFile.
 */
void Spooler::KillFile(Sint32 slot)
{
    if (mItem[slot].isAvailable)
    {
        if (mItem[slot].type == TYPE_PSX)
        {
            ProcessNewPSX(mItem[slot].region);
            Spool_ClearPSX(mItem[slot].name);
            Spool_Sync();
            mItem[slot].region = NoRegion;
        }
        else
        {
            Mem_Delete(mItem[slot].pData);
            mItem[slot].pData = 0;
            mItem[slot].isAvailable = false;
        }
    }
}
