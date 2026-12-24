// SPOOLER.cpp -- The file spooler: a queue of up to 64 files loaded one after
// another in the background, through the PSX region spooler or plain FileIO.

#include "TYPES.h"
#include "globals.h"
#include "FILEIO.h"
#include "SPOOLER.h"
#include "SPOOLSTATE.h"

// PSX region spooling, memory, and C library interfaces.
#include "SPOOL.h"
#include "MEM.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Values of Spooler::mStatus and SpoolItem::type. */
static const Sint32 SpoolerIdle = 0;
static const Sint32 SpoolerActive = 1;
static const Sint32 SpoolFile = 0;
static const Sint32 SpoolPSX = 1;

/** Globally active spooler instance. */
Spooler *Spooler::SpoolMgr = 0;

// Functions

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
        if (top >= num)
            top = 0;
        *array++ = bottom;
        if (++n == num)
            break;
        *array++ = top;
        if (++n == num)
            break;
        bottom--;
        if (bottom < 0)
            bottom = num - 1;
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
    mStatus = SpoolerIdle;
    SpoolerBlocksFileIO = false;

    for (Sint32 i = 0; i < SpoolItemCount; i++)
    {
        mItem[i].isAvailable = false;
        mItem[i].pData = 0;
        mItem[i].region = -1;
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
    if (mStatus == SpoolerActive)
    {
        SpoolerBlocksFileIO = false;
        if (mItem[mCurrentItem].type == SpoolPSX)
        {
            Spool_Sync();
        }
        else
        {
            FileIO_Sync();
        }
        SpoolerBlocksFileIO = true;
        mItem[mCurrentItem].isAvailable = true;
    }

    for (Sint32 i = 0; i < SpoolItemCount; i++)
        KillFile(i);

    mNumItems = 0;
    mCurrentItem = 0;
    mStatus = SpoolerIdle;
    SpoolerBlocksFileIO = false;
}

/**
 * Queue a filename for later loading.
 *
 * Lower- or upper-case PSX extensions select the region spooler and are
 * stripped from its stored region name. Other files use ordinary FileIO.
 *
 * @param filename  Dotted filename that fits in the 16-byte name field.
 * @param ignoreExt  Nonzero to force normal FileIO loading.
 * @return Queued slot index.
 */
Sint32 Spooler::AddFile(char *filename, Sint32 ignoreExt)
{
    sprintf(mItem[mNumItems].name, "%s", filename);

    Sint32 n = 0;
    while (filename[n] != '.')
        n++;

    if (!ignoreExt && (strcmp(filename + n + 1, "psx") == 0 ||
                       strcmp(filename + n + 1, "PSX") == 0))
    {
        mItem[mNumItems].type = SpoolPSX;
        mItem[mNumItems].name[n] = 0;
    }
    else
    {
        mItem[mNumItems].type = SpoolFile;
    }

    return mNumItems++;
}

/**
 * Mark the queue active and begin its first pending request.
 */
void Spooler::Spooool()
{
    mStatus = SpoolerActive;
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
    if (mStatus == SpoolerActive)
    {
        SpoolerBlocksFileIO = false;
        if (mItem[mCurrentItem].type == SpoolPSX)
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
            mItem[mCurrentItem].isAvailable = true;
            mCurrentItem++;
            if (mCurrentItem == mNumItems)
            {
                mStatus = SpoolerIdle;
                SpoolerBlocksFileIO = false;
            }
            else
            {
                BeginSpoolingCurrentFile();
            }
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

    switch (mItem[mCurrentItem].type)
    {
    case SpoolPSX:
        mItem[mCurrentItem].region = Spool_PSX(
            mItem[mCurrentItem].name, LoadRawRegion, 1, BigHeap);
        break;

    default:
    {
        Sint32 size = FileIO_Open(mItem[mCurrentItem].name);
        mItem[mCurrentItem].pData =
            (Uint8 *)Mem_New(size, BigHeap, 1);
        FileIO_Load(mItem[mCurrentItem].pData);
        break;
    }
    }

    SpoolerBlocksFileIO = true;
}

/**
 * Report whether the requested queue entry is available.
 *
 * @param id Queue entry index returned by AddFile.
 * @return True once the entry is ready to consume.
 */
bool Spooler::IsFileLoaded(Sint32 id)
{
    return mItem[id].isAvailable != 0;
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
 * the spool system; normal FileIO entries free their data buffer.
 *
 * @param slot Queue entry index returned by AddFile.
 */
void Spooler::KillFile(Sint32 slot)
{
    if (mItem[slot].isAvailable)
    {
        if (mItem[slot].type == SpoolPSX)
        {
            ProcessNewPSX(mItem[slot].region);
            Spool_ClearPSX(mItem[slot].name);
            Spool_Sync();
            mItem[slot].region = -1;
        }
        else
        {
            Mem_Delete(mItem[slot].pData);
            mItem[slot].pData = 0;
            mItem[slot].isAvailable = false;
        }
    }
}
