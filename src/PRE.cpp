// PRE archive loading, ownership, and file lookup.

#include "PRE.h"
#include "PREAPI.h"
#include "PREMGR.h"
#include "MEM.h"
#include "FILEIO.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Diagnostic shared by both archive loaders. */
static const char NoArchiveSlots[] = "\nOut of PREManager slots";

/** The PRE archive manager singleton. */
PREManager *PREMgr = 0;

// File I/O and C library functions

// Functions

/** Create the global PRE archive manager. */
void PRE_Init(void)
{
    PREMgr = new PREManager;
}

/** Destroy the global PRE archive manager and clear its handle. */
void PRE_Cleanup(void)
{
    PREManager *manager = PREMgr;
    if (manager != 0)
    {
        delete manager;
    }
    PREMgr = 0;
}

/** Mark every archive slot empty and clear its name. */
PREManager::PREManager()
{
    for (int i = 0; i < PREManager::SlotCount; i++)
    {
        mPre[i] = 0;
        strcpy(mPreName[i], "");
    }
}

/** Release every loaded archive owned by this manager. */
PREManager::~PREManager()
{
    {
        int i = 0;
        char **slot = mPre;

        do
        {
            char *data = *slot;
            if (data != 0)
            {
                Mem_Delete(data);
            }
            i++;
            slot++;
        } while (i < PREManager::SlotCount);
    }
}

/** Start loading an archive, then wait for the transfer to complete. */
void PREManager::loadPRE(char *pre_name)
{
    spoolPRE(pre_name);
    FileIO_Sync();
}

/**
 * Load an archive file into the first free manager slot.
 *
 * Prints a diagnostic and loads nothing when every slot is in use; when the
 * buffer cannot be allocated the slot stays empty but still takes the name.
 */
void PREManager::spoolPRE(char *pre_name)
{
    int slot = 0;
    char **slots;
    char **p;

    slots = mPre;
    p = slots;

    // Find empty slot
loop:
    if (*p == 0)
        goto check;
    slot++;
    if (slot < PREManager::SlotCount)
    {
        p++;
        goto loop;
    }
check:

    if (slot == PREManager::SlotCount)
    {
        printf(NoArchiveSlots);
        return;
    }

    // Open file and allocate buffer
    int fileSize = FileIO_Open(pre_name);
    char *buffer = (char *)Mem_New(fileSize, 0, 1);
    char **selectedSlot = slots + slot;
    *selectedSlot = buffer;
    if (buffer != 0)
    {
        FileIO_Load(buffer);
    }
    else
    {
        printf("\nMemory error loading %s", pre_name);
    }

    // Store filename in names array
    char *nameSlot = mPreName[slot];
    sprintf(nameSlot, "%s", pre_name);
}

/** Register an already-loaded archive in the first free manager slot. */
void PREManager::spoolPREData(char *pDataBuffer, char *pre_name)
{
    int slot = 0;
    char **slots;
    char **p;

    slots = mPre;
    p = slots;

    // Find empty slot
loop2:
    if (*p == 0)
        goto check2;
    slot++;
    if (slot < PREManager::SlotCount)
    {
        p++;
        goto loop2;
    }
check2:

    if (slot == PREManager::SlotCount)
    {
        printf(NoArchiveSlots);
        return;
    }

    // Store the data pointer directly
    char **selectedSlot = slots + slot;
    *selectedSlot = pDataBuffer;

    // Store name in names array
    char *nameSlot = mPreName[slot];
    sprintf(nameSlot, "%s", pre_name);
}

/** Free the named archive and clear its slot. */
void PREManager::unloadPRE(char *pre_name)
{
    for (int slot = 0; slot < PREManager::SlotCount; slot++)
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
 * Search the loaded archives for a file.
 *
 * Every occupied slot is searched and each search replaces the previous
 * result, so the file is only returned if the last occupied slot contains it.
 *
 * @param filename  Name of the file inside the archive.
 * @param size  Receives the file's length in bytes when it is found.
 * @return Pointer to the file's data inside the archive, or 0.
 */
char *PREManager::getFile(char *filename, int *size)
{
    char *result = 0;
    int i = 0;
    char **slots = mPre;

    while (i < PREManager::SlotCount)
    {
        char *ptr = *slots;
        if (ptr != 0)
        {
            result = parsePRE(ptr, filename, size);
        }
        i++;
        slots++;
    }
    return result;
}

/**
 * Find a file inside one archive buffer.
 *
 * The archive starts with a file count; each entry then holds the filename
 * padded to four bytes, its byte length, and its data padded to four bytes.
 *
 * @param pre  Archive buffer to search.
 * @param filename  Name of the file to find.
 * @param size  Receives the file's length in bytes when it is found.
 * @return Pointer to the file's data, or 0 when the archive does not contain it.
 */
char *PREManager::parsePRE(char *pre, char *filename, int *size)
{
    char *ptr = pre;
    int num_files = *(int *)ptr;
    ptr += 4;
    int i = 0;

    if (num_files > 0)
    {
        int mask = -4;

        do
        {
            int offs = strlen(ptr);
            offs = (offs + 4) & mask;

            char *name = ptr;
            ptr += offs;

            int length = *(int *)ptr;
            ptr += 4;

            if (strcmp(name, filename) == 0)
            {
                *size = length;
                return ptr;
            }

            offs = (length + 3) & mask;
            ptr += offs;
            i++;
        } while (i < num_files);
    }

    return 0;
}

/** Return whether the named archive is loaded, searching slots up to the first empty one. */
bool PREManager::inPRE(char *pre_name)
{
    int slot = 0;
    char **slots = mPre;
    char *names = mPreName[0];

    do
    {
        if (*slots == 0)
            goto inpre_not_found;

        if (strcmp(pre_name, names) == 0)
        {
            return true;
        }

        if (*slots == 0)
            goto inpre_not_found;
        slots++;
        slot++;
        names += PREManager::NameLength;
    } while (slot < PREManager::SlotCount);

inpre_not_found:
    return false;
}
