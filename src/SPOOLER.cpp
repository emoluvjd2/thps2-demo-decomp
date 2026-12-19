// SPOOLER.cpp -- The file spooler: a queue of up to 64 files loaded one after
// another in the background, through the PSX region spooler or plain FileIO.
// Object: SPOOLER.CPP, text 0x8005A090-0x8005A6E8

#include "FILEIO.h"
#include "SPOOLER.h"

// PSX region spooling, memory, and C library interfaces.
#include "SPOOL.h"
#include "MEM.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Advance a cursor that walks one fixed field through the item array. */
template <class Field>
static inline Field *NextSpoolItemField(Field *field)
{
    return (Field *)((char *)field + sizeof(SpoolItem));
}

/** Globally active spooler instance. */
Spooler *Spooler::SpoolMgr = 0;

// Functions

/**
 * Allocate and construct the globally active spooler.
 *
 * Address:   0x8005A090
 * Spooler::Init(void)
 */
void Spooler::Init()
{
    SpoolMgr = new Spooler;
}

/**
 * Destroy the globally active spooler and clear its singleton pointer.
 *
 * Address:   0x8005A0C0
 * Spooler::Cleanup(void)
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
 * Address:   0x8005A0FC
 * Spooler::OrderHelper(int *, int, int)
 *
 * @param array Destination array containing exactly `num` entries.
 * @param num Number of circular indices to emit.
 * @param first Index placed first in the output order.
 */
void Spooler::OrderHelper(int *array, int num, int first)
{
    int bottom = first;
    int top = first + 1;
    int n = 0;
    while (1)
    {
        if (top >= num)
            top = 0;
        *array = bottom;
        n++;
        array++;
        if (n == num)
            break;
        *array = top;
        n++;
        array++;
        if (n == num)
            break;
        bottom--;
        if (bottom < 0)
            bottom = num - 1;
        top++;
    }
}

/**
 * Initialize the manager and every fixed queue entry.
 *
 * Address:   0x8005A154
 * Spooler::Spooler(void)
 */
Spooler::Spooler()
{
    int i = 0;
    int unloadedRegion = -1;
    int *region = &mItem[0].region;
    unsigned char **data = &mItem[0].pData;
    bool *available = &mItem[0].isAvailable;

    mNumItems = 0;
    mCurrentItem = 0;
    mStatus = 0;
    SpoolerBlocksFileIO = false;

    do
    {
        *available = false;
        *data = 0;
        *region = unloadedRegion;
        region = NextSpoolItemField(region);
        data = NextSpoolItemField(data);
        i++;
        available = NextSpoolItemField(available);
    } while (i < 64);
}

/**
 * Reset every queued resource.
 *
 * Address:   0x8005A1B0
 * Spooler::~Spooler() [deleting]
 */
Spooler::~Spooler()
{
    this->Reset();
}

/**
 * Finish an active request, release every queue entry, and reset the manager.
 *
 * Address:   0x8005A200
 * Spooler::Reset(void)
 */
void Spooler::Reset()
{
    if (mStatus == 1)
    {
        int type = mItem[mCurrentItem].type;
        SpoolerBlocksFileIO = false;
        if (type == 1)
        {
            Spool_Sync();
        }
        else
        {
            FileIO_Sync();
        }
        int current = mCurrentItem;
        SpoolerBlocksFileIO = true;
        mItem[current].isAvailable = true;
    }

    int i = 0;
    do
    {
        this->KillFile(i);
        i = i + 1;
    } while (i < 64);

    mNumItems = 0;
    mCurrentItem = 0;
    mStatus = 0;
    SpoolerBlocksFileIO = false;
}

/**
 * Queue a filename for later loading.
 *
 * Lower- or upper-case PSX extensions select the region spooler and are
 * stripped from its stored region name. Other files use ordinary FileIO.
 *
 * Address:   0x8005A2C4
 * Spooler::AddFile(char *, int)
 *
 * @param filename  File path to queue.
 * @param ignoreExt  Nonzero to force normal FileIO loading.
 * @return Queued slot index.
 */
int Spooler::AddFile(char *filename, int ignoreExt)
{
    int n;
    sprintf(mItem[mNumItems].name, "%s", filename);

    n = 0;
    if (*filename != '.')
    {
        do
        {
            n++;
        } while (filename[n] != '.');
    }

    if (ignoreExt == 0)
    {
        char *extension = filename + n + 1;
        if (strcmp(extension, "psx") == 0 ||
            strcmp(extension, "PSX") == 0)
        {
            mItem[mNumItems].type = 1;
            mItem[mNumItems].name[n] = 0;
            goto done;
        }
    }

    mItem[mNumItems].type = 0;

done:
    return mNumItems++;
}

/**
 * Mark the queue active and begin its first pending request.
 *
 * Address:   0x8005A3E8
 * Spooler::Spooool(void)
 */
void Spooler::Spooool()
{
    mStatus = 1;
    SpoolerBlocksFileIO = true;
    this->BeginSpoolingCurrentFile();
}

/**
 * Report whether every queued item has been processed.
 *
 * Address:   0x8005A418
 * Spooler::IsSetDone(void)
 *
 * @return True when the current index has reached the item count.
 */
bool Spooler::IsSetDone()
{
    return mCurrentItem == mNumItems;
}

/**
 * Advance the current asynchronous request and start the next one when ready.
 *
 * Address:   0x8005A430
 * Spooler::Update(void)
 */
void Spooler::Update()
{
    if (mStatus == 1)
    {
        int type = mItem[mCurrentItem].type;
        SpoolerBlocksFileIO = false;
        if (type == 1)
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
                mStatus = 0;
                SpoolerBlocksFileIO = false;
            }
            else
            {
                this->BeginSpoolingCurrentFile();
            }
        }
    }
}

/**
 * Start the current queue entry with either PSX spooling or FileIO loading,
 * store the resulting region or data handle, and restore FileIO blocking.
 *
 * Address:   0x8005A504
 * Spooler::BeginSpoolingCurrentFile(void)
 */
void Spooler::BeginSpoolingCurrentFile()
{
    int current = mCurrentItem;
    SpoolerBlocksFileIO = false;

    if (mItem[current].type == 1)
    {
        mItem[mCurrentItem].region = Spool_PSX(
            mItem[current].name, 2, 1, 1);
    }
    else
    {
        mItem[mCurrentItem].pData = (unsigned char *)Mem_New(
            FileIO_Open(mItem[current].name), 1, 1);
        FileIO_Load(mItem[mCurrentItem].pData);
    }

    SpoolerBlocksFileIO = true;
}

/**
 * Report whether the requested queue entry is available.
 *
 * Address:   0x8005A5D0
 * Spooler::IsFileLoaded(int)
 *
 * @param id Queue entry index returned by AddFile.
 * @return True once the entry is ready to consume.
 */
bool Spooler::IsFileLoaded(int id)
{
    return mItem[id].isAvailable != 0;
}

/**
 * Transfer ownership of a loaded file buffer to the caller.
 *
 * Address:   0x8005A5E4
 * Spooler::GetFile(int)
 *
 * @param id Queue entry index returned by AddFile.
 * @return Loaded data pointer; the queue entry no longer owns it.
 */
void *Spooler::GetFile(int id)
{
    unsigned char *pData = mItem[id].pData;
    mItem[id].pData = 0;
    mItem[id].isAvailable = false;
    return pData;
}

/**
 * Release a loaded spool entry. PSX entries are processed and cleared through
 * the spool system; normal FileIO entries free their data buffer.
 *
 * Address:   0x8005A604
 * Spooler::KillFile(int)
 *
 * @param slot Queue entry index returned by AddFile.
 */
void Spooler::KillFile(int slot)
{
    if (mItem[slot].isAvailable != 0)
    {
        if (mItem[slot].type == 1)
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
