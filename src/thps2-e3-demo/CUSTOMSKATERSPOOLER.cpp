// Loads the textures of a built skater while the editor runs.

#include "CUSTOMSKATERSPOOLER.h"
#include "CUSTOMSKATER.h"
#include "FILEIO.h"
#include "MEM.h"
#include "SPOOLER.h"
#include <STRINGS.H>

/** Create an empty queue. */
CustomSkaterSpooler::CustomSkaterSpooler()
{
    Reset();
}

/** Destroy the queue. */
CustomSkaterSpooler::~CustomSkaterSpooler()
{
    Reset();
}

/** Forget every texture that is waiting or being loaded. */
void CustomSkaterSpooler::Reset()
{
    for (Sint32 i = 0; i < QueueSize; i++)
        mSpoolerEntry[i].Free = true;
    mCurrentlySpooling = false;
}

/**
 * Give a loaded texture to the skater, then start loading the next one. Return
 * whether this was the last one.
 */
bool CustomSkaterSpooler::Update(Sint32 skinTone, CustomSkater *skater)
{
    char directory[16];
    bool done = false;

    strcpy(directory, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");

    if (mCurrentlySpooling)
    {
        Spooler::SpoolMgr->Update();
        if (Spooler::SpoolMgr->IsFileLoaded(mCurrentSpoolerEntry.SpoolID))
        {
            Uint8 *file = (Uint8 *)Spooler::SpoolMgr->GetFile(mCurrentSpoolerEntry.SpoolID);
            skater->HandleSpooledData(
                file, mCurrentSpoolerEntry.Checksum, mCurrentSpoolerEntry.TexPart, mCurrentSpoolerEntry.Filename, mCurrentSpoolerEntry.SetID, mCurrentSpoolerEntry.LogoFlag);
            Mem_Delete(file);
            mCurrentlySpooling = false;
            done = num_waiting() == 0;
        }
    }

    if (!mCurrentlySpooling && num_waiting() != 0)
    {
        mCurrentSpoolerEntry = mSpoolerEntry[0];
        mSpoolerEntry[0].Free = true;
        Spooler::SpoolMgr->Reset();
        mCurrentSpoolerEntry.SpoolID = Spooler::SpoolMgr->AddFile(mCurrentSpoolerEntry.Filename, 1);
        Spooler::SpoolMgr->Spooool();
        mCurrentlySpooling = true;
    }

    FileIO_SetSubDir(directory);
    return done;
}

/**
 * Ask for a texture in place of another. If the same texture of the same part
 * is already waiting for one, only the name changes.
 */
void CustomSkaterSpooler::Add(Uint32 checksum, char *name, Sint32 part, Sint32 texture_set, Sint32 has_logo)
{
    for (Sint32 i = 0; i < QueueSize; i++)
    {
        if (!mSpoolerEntry[i].Free && mSpoolerEntry[i].Checksum == checksum && mSpoolerEntry[i].TexPart == part)
        {
            strcpy(mSpoolerEntry[i].Filename, name);
            return;
        }
    }

    Sint32 i = num_waiting();
    if (i != QueueFull)
    {
        mSpoolerEntry[i].Checksum = checksum;
        mSpoolerEntry[i].TexPart = part;
        mSpoolerEntry[i].SetID = texture_set;
        mSpoolerEntry[i].LogoFlag = has_logo;
        mSpoolerEntry[i].Free = false;
        strcpy(mSpoolerEntry[i].Filename, name);
    }
}

/** Move the waiting textures to the front of the queue. */
void CustomSkaterSpooler::close_gaps()
{
    Sint32 num = 0;

    for (Sint32 i = 0; i < QueueSize; i++)
    {
        if (!mSpoolerEntry[i].Free)
        {
            mSpoolerEntry[num] = mSpoolerEntry[i];
            num++;
        }
    }
    for (Sint32 i = num; i < QueueSize; i++)
        mSpoolerEntry[i].Free = true;
}

/**
 * Close the gaps in the queue and return the number of waiting textures, or
 * QueueFull.
 */
Sint32 CustomSkaterSpooler::num_waiting()
{
    close_gaps();
    for (Sint32 i = 0; i < QueueSize; i++)
    {
        if (mSpoolerEntry[i].Free) return i;
    }
    return QueueFull;
}
