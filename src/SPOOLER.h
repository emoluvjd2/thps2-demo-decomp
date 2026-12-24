#ifndef SPOOLER_INC_H
#define SPOOLER_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/** Number of file slots managed by a Spooler. */
static const s32 SpoolItemCount = 64;

/** One entry in the asynchronous file spooler's fixed request table. */
struct SpoolItem {
    bool isAvailable;
    char name[16];
    s32 type;
    s32 region;
    u8 *pData;
};

/** Manages the fixed 64-entry asynchronous file queue. */
struct Spooler : CClass {
    struct SpoolItem mItem[SpoolItemCount];
    s32 mNumItems;
    s32 mCurrentItem;
    s32 mStatus;

    /** Globally active spooler instance. */
    static Spooler *SpoolMgr;

    /** Initialize an empty spooler instance. */
    Spooler();
    /** Release every resource owned by this spooler. */
    ~Spooler();
    /** Add one file request to the queue. */
    s32 AddFile(char *, s32);
    /** Start the request selected by the current queue index. */
    void BeginSpoolingCurrentFile();
    /** Destroy the globally active spooler. */
    static void Cleanup();
    /** Return the loaded data for one queue slot. */
    void *GetFile(s32 id);
    /** Allocate and construct the globally active spooler. */
    static void Init();
    /** Report whether one queue slot has finished loading. */
    bool IsFileLoaded(s32 id);
    /** Report whether the complete request set is finished. */
    bool IsSetDone();
    /** Release the data owned by one queue slot. */
    void KillFile(s32 slot);
    /** Fill an index array in alternating order around a starting slot. */
    static void OrderHelper(s32 *array, s32 num, s32 first);
    /** Clear every queued request and restore the idle state. */
    void Reset();
    /** Mark the queue active and start loading its current request. */
    void Spooool();
    /** Advance the spooler state machine. */
    void Update();
};

#endif // SPOOLER_INC_H
