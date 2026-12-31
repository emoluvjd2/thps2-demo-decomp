#ifndef SPOOLER_INC_H
#define SPOOLER_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "MEM.h"

/** Number of file slots managed by a Spooler. */
static const Sint32 MAX_SPOOL_ITEMS = 64;

/** Size of a request that takes the size of its file. */
enum { SpoolWholeFile = -1 };

/** One entry in the asynchronous file spooler's fixed request table. */
struct SpoolItem
{
    bool isAvailable;
    char name[16];
    Sint32 type;
    Sint32 region;
    Uint8 *pData;
    Sint32 whichHeap;
    /** Bytes to allocate, or SpoolWholeFile for the size of the file. */
    Sint32 padSize;
};

/** Manages the fixed 64-entry asynchronous file queue. */
struct Spooler : CClass
{
    SpoolItem mItem[MAX_SPOOL_ITEMS];
    Sint32 mNumItems;
    Sint32 mCurrentItem;
    Sint32 mStatus;

    /** Globally active spooler instance. */
    static Spooler *SpoolMgr;

    /** Initialize an empty spooler instance. */
    Spooler();
    /** Release every resource owned by this spooler. */
    ~Spooler();
    /** Add one file request to the queue. */
    Sint32 AddFile(char *filename, Sint32 ignoreExt, Sint32 heap = BIGHEAP, Sint32 size = SpoolWholeFile);
    /** Start the request selected by the current queue index. */
    void BeginSpoolingCurrentFile();
    /** Destroy the globally active spooler. */
    static void Cleanup();
    /** Finish loading the current file, then stop. */
    void Pause();
    /** Go on with the files after a pause. */
    void Continue();
    /** Mark the current file as loaded and move on to the next. */
    void EndCurrentFile();
    /** Return the loaded data for one queue slot. */
    void *GetFile(Sint32 id);
    /** Allocate and construct the globally active spooler. */
    static void Init();
    /** Report whether one queue slot has finished loading. */
    bool IsFileLoaded(Sint32 id);
    /** Report whether the complete request set is finished. */
    bool IsSetDone();
    /** Release the data owned by one queue slot. */
    void KillFile(Sint32 slot);
    /** Fill an index array in alternating order around a starting slot. */
    static void OrderHelper(Sint32 *array, Sint32 num, Sint32 first);
    /** Clear every queued request and restore the idle state. */
    void Reset();
    /** Mark the queue active and start loading its current request. */
    void Spooool();
    /** Advance the spooler state machine. */
    void Update();
};

#endif // SPOOLER_INC_H
