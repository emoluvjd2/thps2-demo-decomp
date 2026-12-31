// PRE archive loading, ownership, and file lookup.

#include "TYPES.h"
#include "PRE.h"
#include "PREAPI.h"
#include "PREMGR.h"
#include "MEM.h"
#include "FILEIO.h"
#include <STDIO.H>
#include <STRINGS.H>

/** The PRE archive manager singleton. */
PREManager *PREMgr = 0;

/** Create the global PRE archive manager. */
void PRE_Init(void)
{
    PREMgr = new PREManager;
}

/** Destroy the global PRE archive manager and clear its handle. */
void PRE_Cleanup(void)
{
    delete PREMgr;
    PREMgr = 0;
}

/** Mark every archive slot empty and clear its name. */
PREManager::PREManager()
{
    for (Sint32 i = 0; i < SlotCount; i++)
    {
        mPre[i] = 0;
        strcpy(mPreName[i], "");
    }
}

/** Release every loaded archive owned by this manager. */
PREManager::~PREManager()
{
    for (Sint32 i = 0; i < SlotCount; i++)
    {
        if (mPre[i] != 0)
        {
            Mem_Delete(mPre[i]);
        }
    }
}

/** Start loading an archive, then wait for the transfer to complete. */
void PREManager::loadPRE(char *pre_name, Sint32 whichHeap)
{
    spoolPRE(pre_name, whichHeap);
    FileIO_Sync();
}

/**
 * Load an archive file into the first free manager slot.
 *
 * When the buffer cannot be allocated the slot stays empty but still takes the
 * name. A mistake: when every slot is in use the archive goes behind the last
 * one.
 *
 * @param pre_name  Name of the archive file.
 * @param whichHeap  Heap the archive goes to, SMALLHEAP or BIGHEAP.
 */
void PREManager::spoolPRE(char *pre_name, Sint32 whichHeap)
{
    Sint32 slot;
    for (slot = 0; slot < SlotCount; slot++)
    {
        if (mPre[slot] == 0) break;
    }

    mPre[slot] = (char *)Mem_New(FileIO_Open(pre_name), whichHeap, 1);
    if (mPre[slot] != 0)
    {
        FileIO_Load(mPre[slot]);
    }

    sprintf(mPreName[slot], "%s", pre_name);
}

/** Free the named archive and clear its slot. */
void PREManager::unloadPRE(char *pre_name)
{
    Sint32 slot;
    for (slot = 0; slot < SlotCount; slot++)
    {
        if (strcmp(mPreName[slot], pre_name) == 0)
        {
            strcpy(mPreName[slot], "");
            if (mPre[slot] != 0)
            {
                Mem_Delete(mPre[slot]);
            }
            mPre[slot] = 0;
            break;
        }
    }
}

/**
 * Search the loaded archives for a file, whose name is in small letters there.
 *
 * @param filename  Name of the file inside the archive.
 * @param size  Receives the file's length in bytes when it is found.
 * @return Pointer to the file's data inside the archive, or 0.
 */
char *PREManager::getFile(char *filename, Sint32 *size)
{
    char name[NameLength];
    Sint32 n = 0;
    do
    {
        name[n] = filename[n];
        if (filename[n] >= 'A' && filename[n] <= 'Z')
        {
            name[n] = filename[n] + ('a' - 'A');
        }
    } while (filename[n++] != 0);

    char *ptr = 0;
    for (Sint32 i = 0; i < SlotCount; i++)
    {
        if (mPre[i] != 0)
        {
            ptr = parsePRE(mPre[i], name, size);
        }
        if (ptr != 0)
        {
            break;
        }
    }
    return ptr;
}

/** PRE names and payloads each end on a word boundary. */
static const Sint32 ArchiveAlignmentMask = sizeof(Sint32) - 1;

/**
 * Find a file inside one archive buffer.
 *
 * The archive starts with a file count. Each entry then holds the filename
 * padded to four bytes, its byte length, and its data padded to four bytes.
 *
 * @param pre  Archive buffer to search.
 * @param filename  Name of the file to find.
 * @param size  Receives the file's length in bytes when it is found.
 * @return Pointer to the file's data, or 0 when the archive does not contain it.
 */
char *PREManager::parsePRE(char *pre, char *filename, Sint32 *size)
{
    char *ptr = pre;
    Sint32 num_files = *(const Sint32 *)ptr;
    ptr += sizeof(num_files);

    for (Sint32 i = 0; i < num_files; i++)
    {
        char *name = ptr;
        Sint32 offs = strlen(name) + 1;
        offs = (offs + ArchiveAlignmentMask) & ~ArchiveAlignmentMask;
        ptr += offs;

        Sint32 length = *(const Sint32 *)ptr;
        ptr += sizeof(length);

        if (strcmp(name, filename) == 0)
        {
            *size = length;
            return ptr;
        }

        offs = (length + ArchiveAlignmentMask) & ~ArchiveAlignmentMask;
        ptr += offs;
    }
    return 0;
}

/** Return whether the named archive is loaded, searching slots up to the first empty one. */
bool PREManager::inPRE(char *pre_name)
{
    for (Sint32 slot = 0; slot < SlotCount; slot++)
    {
        if (mPre[slot] != 0 && strcmp(pre_name, mPreName[slot]) == 0) return true;
        if (mPre[slot] == 0) break;
    }
    return false;
}
