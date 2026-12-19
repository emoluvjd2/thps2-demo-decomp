#ifndef SPOOLER_INC_H
#define SPOOLER_INC_H

#include "globals.h"

/** One entry in the asynchronous file spooler's fixed request table. */
struct SpoolItem {
    bool isAvailable;
    char name[16];
    int type;
    int region;
    unsigned char *pData;
};

/** Manages the fixed 64-entry asynchronous file queue. */
struct Spooler : CClass {
    struct SpoolItem mItem[64];
    int mNumItems;
    int mCurrentItem;
    int mStatus;

    /** Globally active spooler instance. */
    static Spooler *SpoolMgr;

    /** Initialize an empty spooler instance. */
    Spooler();
    /** Release every resource owned by this spooler. */
    ~Spooler();
    /** Add one file request to the queue. */
    int AddFile(char *, int);
    /** Start the request selected by the current queue index. */
    void BeginSpoolingCurrentFile();
    /** Destroy the globally active spooler. */
    static void Cleanup();
    /** Return the loaded data for one queue slot. */
    void *GetFile(int id);
    /** Allocate and construct the globally active spooler. */
    static void Init();
    /** Report whether one queue slot has finished loading. */
    bool IsFileLoaded(int id);
    /** Report whether the complete request set is finished. */
    bool IsSetDone();
    /** Release the data owned by one queue slot. */
    void KillFile(int slot);
    /** Fill an index array in alternating order around a starting slot. */
    static void OrderHelper(int *array, int num, int first);
    /** Clear every queued request and restore the idle state. */
    void Reset();
    /** Mark the queue active and start loading its current request. */
    void Spooool();
    /** Advance the spooler state machine. */
    void Update();
};

#endif // SPOOLER_INC_H
