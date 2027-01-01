// MEMCARD.cpp -- Files on the memory card, and the screen that saves and loads them

#include "MEMCARD.h"
#include <LIBMCRD.H>
#include <STRINGS.H>
#include <STDIO.H>
#include <LIBSN.H>
#include "CAREER.h"
#include "FILEIO.h"
#include "FRONTEND2.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MEM.h"
#include "PAD.h"
#include "PLAYERS.h"
#include "FRONTSTATUS.h"
#include "RFRONT.h"
#include "SFX.h"
#include "STRLIB.h"
#include "CARD.h"
#include "CARDTITLE.h"
#include "SVIDEOINFO.h"
#include "UTILS.h"
#include "VIDEO.h"
#include "VIDEOINFO.h"
#include "CAMERAAPI.h"

/** Start of the names of this game's files. */
#define PRODUCT_CODE "BASLUS-00860"

Sint32 MMU_UseQuickSave = 0;
bool MMU_PostLoad = true;
Sint32 MMU_UseQuickParkSave = 0;
Sint32 MMU_SavingParkState = PARK_SAVE_NONE;

char MMU_QuickSaveName[32];
char MMU_LastFileOpen[32];
char MMU_LastParkName[64];
char MMU_QuickParkSaveName[32];

// clang-format off
/** First 16-color picture for the file of a park. */
static const char MemCardParkIcon1[SCardHead::IconFrameBytes] = {
    0x22, 0x63, 0x23, 0x22, 0x63, 0x23, 0x22, 0x73,
    0x33, 0x56, 0x33, 0x33, 0x56, 0x33, 0x33, 0x56,
    0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77,
    0x99, 0x9A, 0x99, 0x99, 0x99, 0x99, 0xA9, 0x99,
    0x98, 0xC6, 0x88, 0x88, 0x88, 0x88, 0x6C, 0x89,
    0x98, 0xD7, 0x89, 0x88, 0x88, 0x98, 0x7D, 0x89,
    0x98, 0x77, 0x8C, 0x88, 0x88, 0xC8, 0x77, 0x89,
    0x98, 0x77, 0x8C, 0x88, 0x88, 0xC8, 0x77, 0x89,
    0x98, 0x77, 0xCD, 0xAC, 0xCA, 0xDC, 0x77, 0x89,
    0x98, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x89,
    0x98, 0x7D, 0x77, 0x77, 0x77, 0x77, 0xD7, 0x89,
    0x98, 0x7D, 0x77, 0x77, 0x77, 0x77, 0xD7, 0x89,
    0x99, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0x99,
    0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77,
    0x65, 0x33, 0x33, 0x65, 0x33, 0x33, 0x65, 0x33,
    0x37, 0x22, 0x32, 0x36, 0x22, 0x32, 0x36, 0x22,
};















/** Colors of the pictures for a park. */
static const char MemCardParkClut[SCardHead::IconPaletteBytes] = {
    0x46, 0x08, 0x36, 0x10, 0x5A, 0x03, 0x39, 0x03,
    0x19, 0x03, 0xF8, 0x02, 0x42, 0x00, 0x21, 0x00,
    0x1A, 0x02, 0xF9, 0x01, 0xF8, 0x01, 0xD8, 0x01,
    0xB6, 0x01, 0x66, 0x08, 0x45, 0x08, 0x67, 0x08,
};












/** Second picture for the file of a park. */
static const char MemCardParkIcon2[SCardHead::IconFrameBytes] = {
    0x22, 0x64, 0x23, 0x22, 0x64, 0x23, 0x22, 0x74,
    0x43, 0x56, 0x33, 0x43, 0x56, 0x33, 0x43, 0x56,
    0x77, 0x77, 0xE7, 0xDD, 0xDE, 0x7E, 0x77, 0x77,
    0x99, 0xB9, 0x0E, 0x11, 0x11, 0xE0, 0x9A, 0x99,
    0x88, 0xD9, 0x10, 0xF1, 0x00, 0xD1, 0x89, 0x88,
    0x88, 0xD9, 0x01, 0xAF, 0x0C, 0xD1, 0x89, 0x88,
    0x88, 0xD9, 0xD0, 0xAB, 0x0D, 0xF1, 0x89, 0x88,
    0x88, 0x98, 0xAC, 0xDA, 0x10, 0xAF, 0x88, 0x88,
    0x88, 0x88, 0xA8, 0x0D, 0xF1, 0xAC, 0x88, 0x88,
    0x88, 0x88, 0xDA, 0x10, 0xE0, 0xD0, 0x89, 0x88,
    0x88, 0xA8, 0x0D, 0xF1, 0x10, 0xD1, 0x89, 0x88,
    0x88, 0xD9, 0x10, 0x11, 0xF1, 0xDD, 0x89, 0x88,
    0x99, 0xDA, 0x01, 0xEE, 0xB0, 0xAA, 0x99, 0x99,
    0x77, 0xE7, 0xED, 0x77, 0x77, 0x77, 0x77, 0x77,
    0x65, 0x34, 0x33, 0x65, 0x34, 0x33, 0x65, 0x34,
    0x47, 0x22, 0x32, 0x46, 0x22, 0x32, 0x46, 0x22,
};












/** First 16-color picture for the file of a replay. */
static const char MemCardReplayIcon1[SCardHead::IconFrameBytes] = {
    0x88, 0x88, 0x88, 0x88, 0x88, 0x48, 0x88, 0x88,
    0x88, 0x88, 0x8F, 0x88, 0x88, 0x8F, 0x88, 0x88,
    0x88, 0x88, 0xF8, 0x88, 0xF8, 0x88, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x8F, 0x8F, 0x88, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x44, 0x8F, 0x88, 0x88, 0x88,
    0x88, 0x44, 0x44, 0x44, 0x44, 0x4F, 0x44, 0x88,
    0x88, 0xE4, 0xED, 0xEE, 0xEE, 0xEF, 0x4E, 0x88,
    0x88, 0xD4, 0xEE, 0xEE, 0xEE, 0xFF, 0x4D, 0x88,
    0x88, 0xD4, 0xEE, 0xEE, 0xEE, 0xEF, 0x4E, 0x88,
    0x88, 0xD4, 0xEE, 0xEE, 0xEE, 0xFF, 0x4F, 0x88,
    0x88, 0xD4, 0xEE, 0xEE, 0xEE, 0xEF, 0x4E, 0x88,
    0x88, 0xE4, 0xEE, 0xEE, 0xEE, 0xEF, 0x4E, 0x88,
    0x88, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0x4F, 0x88,
    0x88, 0x44, 0x44, 0x44, 0x44, 0x4F, 0x44, 0x88,
    0x88, 0x48, 0x44, 0x44, 0x44, 0x44, 0x94, 0x88,
    0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88,
};













/** Colors of the pictures for a replay. */
static const char MemCardReplayClut[SCardHead::IconPaletteBytes] = {
    0x00, 0x00, 0x58, 0x10, 0x44, 0x08, 0x00, 0x00,
    0x42, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xA4, 0x55, 0xA4, 0x55, 0x84, 0x4D, 0xC5, 0x55,
    0xC5, 0x59, 0x39, 0x67, 0x08, 0x21, 0x44, 0x08,
};












/** Second picture for the file of a replay. */
static const char MemCardReplayIcon2[SCardHead::IconFrameBytes] = {
    0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x22, 0x22, 0x22, 0x88, 0x88,
    0x88, 0x88, 0x28, 0x12, 0x11, 0x21, 0x82, 0x88,
    0x88, 0x88, 0x22, 0x11, 0x22, 0x12, 0x82, 0x88,
    0x88, 0x88, 0x12, 0x22, 0xA8, 0x12, 0x82, 0x88,
    0x88, 0x88, 0x22, 0xB2, 0x2C, 0x12, 0x82, 0x88,
    0x88, 0x88, 0xA8, 0x89, 0x22, 0x21, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x28, 0x12, 0xA2, 0x89, 0x88,
    0x88, 0x88, 0x88, 0x28, 0x21, 0x22, 0x82, 0x88,
    0x88, 0x88, 0x28, 0x12, 0x22, 0x11, 0x82, 0x88,
    0x88, 0x88, 0x22, 0x11, 0x11, 0x22, 0x82, 0x88,
    0x88, 0x88, 0x12, 0x22, 0x22, 0x88, 0x88, 0x88,
    0x88, 0xBC, 0x22, 0x82, 0x88, 0x88, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88,
};












/** First 16-color picture for the file of a career. */
static const char MemCardCareerIcon1[SCardHead::IconFrameBytes] = {
    0xCC, 0x7C, 0x7C, 0x7C, 0xCC, 0x7C, 0xCC, 0x7C,
    0xFF, 0xBF, 0x7F, 0xDF, 0xFF, 0xBF, 0xFF, 0x7F,
    0xF8, 0x98, 0xAF, 0x7F, 0x8F, 0xBF, 0x9F, 0x7C,
    0xF8, 0x97, 0xFF, 0x7F, 0xFF, 0xBF, 0xFF, 0x7F,
    0xF9, 0x88, 0xBF, 0x7F, 0xDF, 0x7D, 0xD7, 0x7F,
    0xFB, 0x8B, 0x9F, 0xDF, 0xCF, 0x87, 0xFF, 0x7F,
    0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77,
    0x36, 0x42, 0x44, 0x44, 0x44, 0x44, 0x24, 0x63,
    0x36, 0x42, 0x44, 0x44, 0x44, 0x44, 0x24, 0x63,
    0x36, 0x42, 0x44, 0x44, 0x44, 0x44, 0x24, 0x63,
    0x36, 0x42, 0x44, 0x44, 0x44, 0x44, 0x24, 0x63,
    0x36, 0x42, 0x44, 0x44, 0x44, 0x44, 0x24, 0x63,
    0x36, 0x42, 0x44, 0x44, 0x44, 0x44, 0x24, 0x63,
    0x56, 0x23, 0x22, 0x22, 0x22, 0x22, 0x32, 0x65,
    0x56, 0x35, 0x33, 0x33, 0x33, 0x33, 0x53, 0x65,
    0x56, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x65,
};












/** Colors of the pictures for a career. */
static const char MemCardCareerClut[SCardHead::IconPaletteBytes] = {
    0x58, 0x10, 0x44, 0x08, 0xA4, 0x55, 0x84, 0x4D,
    0xA4, 0x55, 0x64, 0x49, 0xAD, 0x01, 0x04, 0x00,
    0x25, 0x00, 0x25, 0x04, 0x46, 0x04, 0x67, 0x08,
    0x88, 0x10, 0x05, 0x00, 0xBD, 0x77, 0xFF, 0x7F,
};













/** Second picture for the file of a career. */
static const char MemCardCareerIcon2[SCardHead::IconFrameBytes] = {
    0xCC, 0x7C, 0x7C, 0x7C, 0xCC, 0x7C, 0xCC, 0x7C,
    0xFF, 0xBF, 0x7F, 0xDF, 0xFF, 0xBF, 0xFF, 0x7F,
    0xF8, 0x98, 0xAF, 0x7F, 0x8F, 0xBF, 0x9F, 0x7C,
    0xF8, 0x97, 0xFF, 0x7F, 0xFF, 0xBF, 0xFF, 0x7F,
    0xF9, 0x88, 0xBF, 0x7F, 0xDF, 0x7D, 0xD7, 0x7F,
    0xFB, 0x8B, 0x9E, 0x00, 0x00, 0x9D, 0xFF, 0x7F,
    0x77, 0xD7, 0x0D, 0x10, 0x11, 0x10, 0x77, 0x77,
    0x36, 0x12, 0x10, 0x41, 0x13, 0x10, 0x24, 0x63,
    0x36, 0x12, 0x11, 0x44, 0x11, 0x10, 0x24, 0x63,
    0x36, 0x42, 0x25, 0x14, 0x01, 0x41, 0x24, 0x63,
    0x36, 0x42, 0x44, 0x11, 0x10, 0x43, 0x24, 0x63,
    0x36, 0x42, 0x44, 0x01, 0x11, 0x11, 0x24, 0x63,
    0x36, 0x42, 0x11, 0x10, 0x01, 0x10, 0x24, 0x63,
    0x56, 0x13, 0x01, 0x00, 0x10, 0x11, 0x32, 0x65,
    0x56, 0x15, 0x10, 0x11, 0x31, 0x33, 0x53, 0x65,
    0x56, 0x15, 0x11, 0x55, 0x55, 0x55, 0x55, 0x65,
};
// clang-format on

/** Bytes in one block of a memory card. */
static const Sint32 BLOCK_SIZE = 8192;

/** Index that stands for a file that is not on the card. */
enum { NoFile = -1 };

/**
 * Answers of Sony's card functions, which have no names for them: the function was
 * started, and for MemCardSync that none is running and that one is over.
 */
enum { CardStarted = 1, CardIdle = -1, CardDone = 1 };

/** The type of a file's header is this much more than the number of its pictures. */
enum { CardIconType = 0x10 };

/** Size of the letters on the screen of the memory card. */
static const Sint32 MenuScale = NormalTextScale;

/** Frames a message is shown for before the card is used, and the wait after a file was saved. */
static const Sint32 CardDelay = 2;
static const Sint32 MessageFrames = 45;

/**
 * Get the size of a file. The functions that open a screen ask for it too, but do
 * nothing with the answer.
 *
 * @param type  Kind of file.
 * @param action  Not used.
 * @return Blocks the file takes on a card.
 */
Sint32 MMU_GetRequiredBlocks(EMemFileType type, EMemActionType action)
{
    enum { ReplayBlocks = 3 };

    switch (type)
    {
    case FILETYPE_CAREER: return 1;
    case FILETYPE_1P_REPLAY:
        if (GNumberOfPlayers == 2) return 2 * ReplayBlocks;
        return ReplayBlocks;
    case FILETYPE_PARK: return 1;
    }
    return 1;
}

/**
 * Construct a manager that knows of no files yet, and start checking the card.
 */
MemoryCardManager::MemoryCardManager()
{
    mFileCount = 0;
    mFreeBlocks = 0;
    mCardStatus = MEMCARDSTATUS_NONE;
    mNumSaveBuffers = 0;
    MMU_WaitForCard();
    MemCardAccept(0);
}

/**
 * Forget the files.
 */
MemoryCardManager::~MemoryCardManager()
{
}

/**
 * Get the number of the game's files in the list.
 */
Sint32 MemoryCardManager::GetNumFiles()
{
    return mFileCount;
}

/**
 * Count the files of one kind.
 *
 * @param fileType  An EMemFileType.
 * @return Number of files.
 */
Sint32 MemoryCardManager::FileCount(Sint32 fileType)
{
    Sint32 count = 0;
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        if (mFileType[i] == fileType) count++;
    }
    return count;
}

/**
 * Get the name a file has on the memory card. The name of this function is a best guess.
 *
 * @param index  File to look at.
 * @return The name.
 */
char *MemoryCardManager::FileName(Sint32 index)
{
    return mFileList[index].name;
}

/**
 * Get the name the player gave a file.
 *
 * @param index  File to look at.
 * @return The name.
 */
char *MemoryCardManager::UserFriendlyFileName(Sint32 index)
{
    return mFileName[index];
}

/**
 * Check whether a file has a name the player wants to use.
 *
 * @param name  Name to look for.
 * @return True when a file has it.
 */
bool MemoryCardManager::UserFriendlyFileNameExists(const char *name)
{
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        if (strcmp(mFileName[i], name) == 0) return true;
    }
    return false;
}

/**
 * Check whether the card has a file.
 *
 * @param name  Name of the file on the card.
 * @return True when it exists.
 */
bool MemoryCardManager::FileNameExists(char *name)
{
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        if (strcmp(mFileList[i].name, name) == 0) return true;
    }
    return false;
}

/**
 * Find a file on the card.
 *
 * @param name  Name of the file on the card.
 * @return Index of the file, or -1 when there is none.
 */
Sint32 MemoryCardManager::FindFileName(char *name)
{
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        if (strcmp(mFileList[i].name, name) == 0) return i;
    }
    return NoFile;
}

/**
 * Make up a name for a new file: the first of AA, BA, CA and so on, behind the letter
 * for its kind, that the card does not have yet.
 *
 * @param fileName  Receives the name.
 * @param type  Kind of file.
 */
void MemoryCardManager::GetUniqueFileName(char *fileName, EMemFileType type)
{
    switch (type)
    {
    case FILETYPE_CAREER: strcpy(fileName, PRODUCT_CODE "THPSG"); break;
    case FILETYPE_1P_REPLAY: strcpy(fileName, PRODUCT_CODE "THPSV"); break;
    case FILETYPE_PARK: strcpy(fileName, PRODUCT_CODE "THPSP"); break;
    }

    Sint32 length = strlen(fileName);
    fileName[length] = 'A';
    fileName[length + 1] = 'A';
    fileName[length + 2] = 0;
    Sint32 letter = 0;
    do
    {
        if (letter > 'Z' - 'A')
        {
            letter = 0;
            fileName[length + 1]++;
        }
        fileName[length] = 'A' + letter;
        letter++;
    } while (FileNameExists(fileName));
}

/**
 * Get the kind of a file.
 *
 * @param index  File to look at.
 */
EMemFileType MemoryCardManager::GetFileType(Sint32 index)
{
    return mFileType[index];
}

/**
 * Describe a file for the list.
 *
 * @param index  File to look at.
 * @param pBuf  Receives the words for the kind of file.
 * @param pNumBlocks  Receives the blocks the file takes.
 */
void MemoryCardManager::GetFileDesc(Sint32 index, char *pBuf, Sint32 *pNumBlocks)
{
    *pNumBlocks = mFileList[index].size / BLOCK_SIZE;
    switch (mFileType[index])
    {
    case FILETYPE_CAREER: strcpy(pBuf, "CAREER"); break;
    case FILETYPE_1P_REPLAY: strcpy(pBuf, "REPLAY"); break;
    case FILETYPE_PARK: strcpy(pBuf, "PARK"); break;
    case FILETYPE_OTHER: strcpy(pBuf, "OTHER"); break;
    }
}

/**
 * Get the free space of the card.
 *
 * @return Number of blocks.
 */
Sint32 MemoryCardManager::NumFreeBlocks()
{
    return mFreeBlocks;
}

/**
 * Read the directory of the card and keep this game's files of one kind. The
 * names the players gave them come from the titles inside the files.
 *
 * @param fileType  Kind of file, or FILETYPE_ANY for all of the game's files.
 * @return 0, or -1 when a file could not be read.
 */
Sint32 MemoryCardManager::BuildFileList(EMemFileType fileType)
{
    SCardHead head;
    MemCardGetDirentry(0, "*", mFileList, &mFileCount, 0, MAX_BLOCKS);
    Sint32 used = 0;
    for (Sint32 i = 0; i < mFileCount; i++)
        used += mFileList[i].size;
    mFreeBlocks = MAX_BLOCKS - used / BLOCK_SIZE;
    Sint32 count = 0;
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        if ((fileType == FILETYPE_ANY || fileType == FILETYPE_CAREER) && strstr(mFileList[i].name, PRODUCT_CODE "THPSG"))
        {
            mFileList[count] = mFileList[i];
            mFileType[count] = FILETYPE_CAREER;
            count++;
        }
        else if ((fileType == FILETYPE_ANY || fileType == FILETYPE_1P_REPLAY) && strstr(mFileList[i].name, PRODUCT_CODE "THPSV"))
        {
            mFileList[count] = mFileList[i];
            mFileType[count] = FILETYPE_1P_REPLAY;
            count++;
        }
        else if ((fileType == FILETYPE_ANY || fileType == FILETYPE_PARK) && strstr(mFileList[i].name, PRODUCT_CODE "THPSP"))
        {
            mFileList[count] = mFileList[i];
            mFileType[count] = FILETYPE_PARK;
            count++;
        }
    }
    mFileCount = count;
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        MMU_WaitForCard();
        if (MemCardReadFile(0, mFileList[i].name, (unsigned long *)&head, 0, sizeof(head)) != CardStarted) return -1;
        MMU_WaitForCard();
        Sint32 offset = 0;
        switch (mFileType[i])
        {
        case FILETYPE_CAREER: offset = CARD_CAREER_NAME_OFFSET; break;
        case FILETYPE_1P_REPLAY: offset = CARD_REPLAY_NAME_OFFSET; break;
        case FILETYPE_PARK: offset = CARD_PARK_NAME_OFFSET; break;
        case FILETYPE_OTHER: strcpy(mFileName[i], "other file"); continue;
        }
        Front_ExtractASCIINameFromSJIS(head.Title + offset, mFileName[i]);
    }
    return 0;
}

/**
 * Follow the check of the card, and start the next one when it is over.
 *
 * @param pScreenStatus  Set to SCREENSTATUS_IDLE once the state of the card is known, and to
 *                       SCREENSTATUS_PROCESSING when a new card was put in.
 */
void MemoryCardManager::UpdateScreenStatus(EMemScreenStatus *pScreenStatus)
{
    long command;
    long result;
    Sint32 done = MemCardSync(1, &command, &result);
    if (command == McFuncReadFile || done == CardIdle)
    {
        MemCardExist(0);
        return;
    }
    if (done == CardDone)
    {
        switch (result)
        {
        case McErrNone:
            mCardStatus = MEMCARDSTATUS_OK;
            *pScreenStatus = SCREENSTATUS_IDLE;
            break;
        case McErrCardNotExist:
            mCardStatus = MEMCARDSTATUS_NONE;
            *pScreenStatus = SCREENSTATUS_IDLE;
            break;
        case McErrCardInvalid:
            mCardStatus = MEMCARDSTATUS_ERROR;
            *pScreenStatus = SCREENSTATUS_IDLE;
            break;
        case McErrNewCard:
            MMU_UseQuickSave = 0;
            MMU_UseQuickParkSave = 0;
            MemCardAccept(0);
            mCardStatus = MEMCARDSTATUS_NEWCARD;
            *pScreenStatus = SCREENSTATUS_PROCESSING;
            break;
        case McErrNotFormat:
            mCardStatus = MEMCARDSTATUS_UNFORMATTED;
            *pScreenStatus = SCREENSTATUS_IDLE;
            break;
        }
    }
}

/**
 * Get what is known about the card.
 */
EMemCardStatus MemoryCardManager::GetCardStatus()
{
    return mCardStatus;
}

/**
 * Format the card.
 *
 * @return True when it worked.
 */
bool MemoryCardManager::Format()
{
    MMU_WaitForCard();
    return MemCardFormat(0) == McErrNone;
}

/**
 * Delete a file.
 *
 * @param index  File to delete.
 * @return True when it worked.
 */
bool MemoryCardManager::Delete(Sint32 index)
{
    MMU_WaitForCard();
    return MemCardDeleteFile(0, mFileList[index].name) == McErrNone;
}

/**
 * Fill in the start of a file, which the console's own card screen shows. The
 * title is added later. By mistake a picture that is missing is copied too, from
 * wherever its pointer leads.
 *
 * @param pHead  Header to fill in.
 * @param numBlocks  Blocks the file takes.
 * @param numIcons  Number of pictures the file's icon has.
 * @param pIcon1  First picture.
 * @param pIcon2  Second picture.
 * @param pIcon3  Third picture.
 * @param pClut  Colors of the pictures.
 */
static void SetHeader(SCardHead *pHead, Sint32 numBlocks, Sint32 numIcons, const char *pIcon1, const char *pIcon2, const char *pIcon3, const char *pClut)
{
    Sint32 i;
    pHead->Magic[0] = 'S';
    pHead->Magic[1] = 'C';
    pHead->Type = CardIconType + numIcons;
    pHead->BlockEntry = numBlocks;
    for (i = 0; i < SCardHead::TitleBytes; i++)
        pHead->Title[i] = 0;
    for (i = 0; i < SCardHead::ReservedBytes; i++)
        pHead->reserve[i] = 0;
    for (i = 0; i < SCardHead::IconPaletteBytes; i++)
        pHead->Clut[i] = pClut[i];
    for (i = 0; i < SCardHead::IconFrameBytes; i++)
    {
        pHead->Icon[0][i] = pIcon1[i];
        if (numIcons >= 2)
            pHead->Icon[1][i] = pIcon2[i];
        else
            pHead->Icon[1][i] = pIcon2[i];
        if (numIcons >= 3)
            pHead->Icon[2][i] = pIcon3[i];
        else
            pHead->Icon[2][i] = pIcon3[i];
    }
}

/**
 * Add memory to write to the next file, or to read it into.
 *
 * @param pBuffer  Start of the memory.
 * @param dataSize  Number of bytes, a multiple of 128.
 */
void MemoryCardManager::AddSaveBuffer(char *pBuffer, Sint32 dataSize)
{
    mpBuffer[mNumSaveBuffers] = pBuffer;
    mDataSize[mNumSaveBuffers] = dataSize;
    mNumSaveBuffers++;
}

/**
 * Write the added memory to a file.
 *
 * @param userFriendlyName  Name the player gave the file.
 * @param index  File to replace, or the number of files for a new one.
 * @param fileType  Kind of file.
 * @return True when it worked.
 */
bool MemoryCardManager::Save(char *userFriendlyName, Sint32 index, EMemFileType fileType)
{
    char newName[32];
    SCardHead head;
    long command;
    long result;
    char *fileName;
    bool saved = false;
    ClearSoftReboot();
    MMU_WaitForCard();
    Sint32 numBlocks = MMU_GetRequiredBlocks(fileType, ACTIONTYPE_SAVE);
    Sint32 size = 0;
    for (Sint32 i = 0; i < mNumSaveBuffers; i++)
        size += mDataSize[i];
    printf("data size = %d\n", size);
    if (mFileCount == index)
    {
        GetUniqueFileName(newName, fileType);
        fileName = newName;
        printf("The unique filename is %s\n", fileName);
        if (MemCardCreateFile(0, fileName, numBlocks) != 0) return saved;
    }
    else
    {
        fileName = mFileList[index].name;
    }
    strcpy(SaveGameName, userFriendlyName);
    char *pHead = (char *)&head;
    for (Uint32 i = 0; i < sizeof(head); i++)
        pHead[i] = 0;
    switch (fileType)
    {
    case FILETYPE_CAREER:
        SetHeader(&head, numBlocks, 2, MemCardCareerIcon1, MemCardCareerIcon2, 0, MemCardCareerClut);
        strcpy(head.Title, CARD_GTITLE);
        Front_SetSJISName(head.Title + CARD_CAREER_NAME_OFFSET);
        break;
    case FILETYPE_1P_REPLAY:
        SetHeader(&head, numBlocks, 2, MemCardReplayIcon1, MemCardReplayIcon2, 0, MemCardReplayClut);
        strcpy(head.Title, CARD_VTITLE);
        Front_SetSJISName(head.Title + CARD_REPLAY_NAME_OFFSET);
        break;
    case FILETYPE_PARK:
        SetHeader(&head, numBlocks, 2, MemCardParkIcon1, MemCardParkIcon2, 0, MemCardParkClut);
        strcpy(head.Title, CARD_PTITLE);
        Front_SetSJISName(head.Title + CARD_PARK_NAME_OFFSET);
        strcpy(MMU_LastParkName, mFileName[index]);
        printf("MMU_LastParkName = %s\n", MMU_LastParkName);
        break;
    }
    printf("the file name is %s %s\n", fileName, userFriendlyName);
    Sint32 written = MemCardWriteFile(0, fileName, (unsigned long *)&head, 0, sizeof(head));
    Sint32 offset = sizeof(head);
    if (written != CardStarted) return saved;
    MMU_WaitForCard();
    for (Sint32 i = 0; i < mNumSaveBuffers; i++)
    {
        if (MemCardWriteFile(0, fileName, (unsigned long *)mpBuffer[i], offset, mDataSize[i]) != CardStarted)
        {
            mNumSaveBuffers = 0;
            return saved;
        }
        printf("written out %s %d %d\n", fileName, offset, mDataSize[i]);
        MemCardSync(0, &command, &result);
        Uint8 *pData = (Uint8 *)mpBuffer[i];
        for (Sint32 j = 0; j < 32; j += 4)
            printf("%d %d %d %d\n", pData[j], pData[j + 1], pData[j + 2], pData[j + 3]);
        offset += mDataSize[i];
    }
    if (fileType == FILETYPE_CAREER)
    {
        MMU_UseQuickSave = 1;
        strcpy(MMU_QuickSaveName, fileName);
    }
    if (fileType == FILETYPE_PARK)
    {
        MMU_UseQuickParkSave = 1;
        strcpy(MMU_QuickParkSaveName, fileName);
    }
    saved = result == McErrNone;
    return saved;
}

/**
 * Read a file into the added memory.
 *
 * @param index  File to read.
 * @param fileType  Kind of file.
 * @return True when it worked.
 */
bool MemoryCardManager::Load(Sint32 index, EMemFileType fileType)
{
    long command;
    long result;
    ClearSoftReboot();
    Sint32 offset = sizeof(SCardHead);
    MMU_WaitForCard();
    for (Sint32 i = 0; i < mNumSaveBuffers; i++)
    {
        char *pBuffer = mpBuffer[i];
        Sint32 size = mDataSize[i];
        if (MemCardReadFile(0, mFileList[index].name, (unsigned long *)pBuffer, offset, size) != CardStarted) return false;
        strcpy(MMU_LastFileOpen, mFileList[index].name);
        printf("MMU_LastFileOpen = %s\n", MMU_LastFileOpen);
        MemCardSync(0, &command, &result);
        offset += size;
    }
    if (fileType == FILETYPE_CAREER)
    {
        MMU_UseQuickSave = 1;
        strcpy(MMU_QuickSaveName, mFileList[index].name);
    }
    if (fileType == FILETYPE_PARK)
    {
        MMU_UseQuickParkSave = 1;
        strcpy(MMU_QuickParkSaveName, mFileList[index].name);
        strcpy(MMU_LastParkName, mFileName[index]);
        printf("MMU_LastParkName = %s\n", MMU_LastParkName);
    }
    return result == McErrNone;
}

/**
 * Construct the row of prompts below a memory card screen.
 */
MemoryCardScreenPrompts::MemoryCardScreenPrompts() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mFont1 = *FontManager::GetFont("s2font2.fnt");
    mFont1.JustX = JUST_LEFT;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;
    mpPromptElement[0] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont1, 70, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[0]);
    mpPromptElement[1] = new PromptScreenElement("s2prmpt3.bmp", GameText.pPromptDelete, &mFont1, 165, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[1]);
    mpPromptElement[2] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont1, 269, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[2]);
    mpPromptElement[3] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont1, 375, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[3]);
}

/**
 * Delete the prompts.
 */
MemoryCardScreenPrompts::~MemoryCardScreenPrompts()
{
}

/**
 * Choose which prompts slide in; the others slide out below the screen.
 *
 * @param prompts  EMemPrompt bits of the prompts to show.
 */
void MemoryCardScreenPrompts::Show(Uint32 prompts)
{
    bool hide[4];

    hide[0] = !(prompts & PROMPT_UPDOWN_TO_SELECT);
    hide[1] = !(prompts & PROMPT_SQ_TO_DEL);
    hide[2] = !(prompts & PROMPT_X_TO_ACCEPT);
    hide[3] = !(prompts & PROMPT_TRI_TO_BACK);
    for (Sint32 i = 0; i < 4; i++)
    {
        if (hide[i])
            mpPromptElement[i]->mHomeY = HiddenPromptY;
        else
            mpPromptElement[i]->mHomeY = PromptY;
    }
}

/**
 * Construct a screen that saves or loads one kind of file.
 *
 * @param fileType  Kind of file.
 * @param displayPrompts  True to show what the buttons do below the screen.
 * @param actionType  What to do with the file chosen.
 */
MemoryCardScreen::MemoryCardScreen(EMemFileType fileType, Sint32 displayPrompts, EMemActionType actionType) : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mDesiredFileType = fileType;
    mActionType = actionType;
    mDrawDelay = 0;
    mTimeout = 0;
    mExitFlag = MEMRESULT_NONE;
    mScreenStatus = SCREENSTATUS_PROCESSING;
    mFont1 = *FontManager::GetFont("s2tricks.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = true;
    mFont1.SpaceX = 1;
    mFont1.SpaceY = 1;
    mFont1.ShadowDx = 1;
    mFont1.ShadowDy = 1;
    mFont1.Scale = MenuScale;

    TextScreenElement *text = new TextScreenElement("BANNER", &mFont1, 256, 38, StartAtHome, StartAtHome);
    addItem(text);
    Title = text;
    text = new TextScreenElement("blocks needed message", &mFont1, 256, 185, StartAtHome, StartAtHome);
    addItem(text);
    BlocksNeeded = text;
    text = new TextScreenElement("blocks free message", &mFont1, 256, 200, StartAtHome, StartAtHome);
    addItem(text);
    BlocksFree = text;
    mpPrompts = 0;
    if (displayPrompts)
    {
        mpPrompts = new MemoryCardScreenPrompts;
        addItem(mpPrompts);
        mpPrompts->Show(0);
    }
    mMenu = 0;

    mProps = new TextMenuProperties;
    mProps->TheFont = mFont1;
    mProps->TheFont.Scale = MenuScale;
    mProps->BigScale = MenuScale;
    mProps->NormalScale = MenuScale;

    mGreyProps = new TextMenuProperties;
    mGreyProps->TheFont = mFont1;
    mGreyProps->TheFont.Scale = MenuScale;
    mGreyProps->SelectedR = DimGoldRed;
    mGreyProps->NormalR = DimGrayLevel;
    mGreyProps->SelectedG = DimGoldGreen;
    mGreyProps->NormalG = DimGrayLevel;
    mGreyProps->SelectedB = DimGoldBlue;
    mGreyProps->NormalB = DimGrayLevel;
    mGreyProps->BigScale = MenuScale;
    mGreyProps->NormalScale = MenuScale;

    for (Sint32 i = 0; i < MaxMemItems; i++)
        mItem[i] = 0;

    Question = new DialogBox(&mFont1, "TEMP", 256, 120);
    mpNameControl = new NameControl(&mFont1, 10, 256, 80, 256, 160, 1, true, true);
    Message = new TextBox(&mFont1, "TEMP", 256, 120);
}

/**
 * Delete the menu, the boxes and everything they use.
 */
MemoryCardScreen::~MemoryCardScreen()
{
    delete mMenu;
    delete mProps;
    delete mGreyProps;
    for (Sint32 i = 0; i < MaxMemItems; i++)
        delete mItem[i];
    delete Question;
    delete mpNameControl;
    delete Message;
}

/**
 * Fill the menu with the files on the card and, to save, an empty slot if a file
 * fits.
 */
void MemoryCardScreen::BuildFileList()
{
    for (Sint32 i = 0; i < MaxMemItems; i++)
    {
        if (mItem[i])
        {
            delete mItem[i];
            mItem[i] = 0;
        }
    }
    delete mMenu;
    mMenu = new ScrollingMenu2(16, 45, 496, 120, JUST_LEFT, 4, 0, false);
    Sint32 numFiles = mMemoryCardManager.GetNumFiles();
    Sint32 numItems = 0;
    char type[32];
    char size[32];
    char name[32];
    for (Sint32 i = 0; i < numFiles; i++)
    {
        Sint32 blocks;
        mMemoryCardManager.GetFileDesc(i, type, &blocks);
        sprintf(size, "%d BLOCK%s", blocks, blocks == 1 ? "" : "s");
        if (mMemoryCardManager.GetFileType(i) == mDesiredFileType)
            mItem[i] = new ColumnTextMenuItem(i, mMemoryCardManager.UserFriendlyFileName(i), *mProps, 3, 0, 0);
        else
            mItem[i] = new ColumnTextMenuItem(i, mMemoryCardManager.UserFriendlyFileName(i), *mGreyProps, 3, 0, 0);
        ((ColumnTextMenuItem *)mItem[i])->setText(type, 1, 196, 0);
        numItems++;
        ((ColumnTextMenuItem *)mItem[i])->setText(size, 2, 328, 0);
        mMenu->addItem(mItem[i]);
    }
    if (mActionType == ACTIONTYPE_SAVE)
    {
        Sint32 freeBlocks = mMemoryCardManager.NumFreeBlocks();
        if (freeBlocks >= MMU_GetRequiredBlocks(mDesiredFileType, ACTIONTYPE_SAVE))
        {
            sprintf(name, "--%s--", GameText.pEmptySlot);
            mItem[numFiles] = new TextMenuItem(numFiles, name, *mProps);
            mMenu->addItem(mItem[numFiles]);
            numItems++;
        }
    }
    if (numItems) mMenu->activate();
}

/**
 * Advance the screen by a frame: watch the card, read the buttons and, when a
 * message has been on the screen for long enough, use the card.
 */
void MemoryCardScreen::update()
{
    if (mExitFlag != MEMRESULT_NONE)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }
    EMemScreenStatus oldStatus = mScreenStatus;
    mMemoryCardManager.UpdateScreenStatus(&mScreenStatus);
    if (mScreenStatus == SCREENSTATUS_PROCESSING)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }
    if (mScreenStatus == SCREENSTATUS_IDLE && oldStatus != SCREENSTATUS_IDLE && mMemoryCardManager.GetCardStatus() == MEMCARDSTATUS_OK)
    {
        if (mActionType == ACTIONTYPE_SAVE)
        {
            mMemoryCardManager.BuildFileList(FILETYPE_ANY);
            BuildFileList();
            Sint32 freeBlocks = mMemoryCardManager.NumFreeBlocks();
            if (freeBlocks < MMU_GetRequiredBlocks(mDesiredFileType, ACTIONTYPE_SAVE) && mMemoryCardManager.GetNumFiles() == 0)
            {
                mDisplayStatus = DISPLAYSTATUS_FULLCARD;
            }
            else
            {
                bool quickPark = MMU_UseQuickParkSave && MMU_SavingParkState == PARK_SAVE_OVER_LAST;
                if ((mDesiredFileType == FILETYPE_CAREER && MMU_UseQuickSave) || (mDesiredFileType == FILETYPE_PARK && quickPark))
                {
                    char *pName;
                    Sint32 *pUse;
                    if (mDesiredFileType == FILETYPE_PARK && quickPark)
                    {
                        pName = MMU_QuickParkSaveName;
                        pUse = &MMU_UseQuickParkSave;
                        printf("$$$ Quick saving park file\n");
                    }
                    else if (mDesiredFileType == FILETYPE_CAREER && MMU_UseQuickSave)
                    {
                        pName = MMU_QuickSaveName;
                        pUse = &MMU_UseQuickSave;
                        printf("$$$ Quick saving regular file\n");
                    }
                    Sint32 index = mMemoryCardManager.FindFileName(pName);
                    if (index == NoFile)
                    {
                        *pUse = 0;
                        mDisplayStatus = DISPLAYSTATUS_FILELIST;
                    }
                    else
                    {
                        mMenu->setHighlighted(index);
                        mpNameControl->SetDefaultName(mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                        mDisplayStatus = DISPLAYSTATUS_SAVING;
                        mDrawDelay = CardDelay;
                        Message->setText(GameText.pSaving);
                    }
                }
                else
                {
                    mDisplayStatus = DISPLAYSTATUS_FILELIST;
                }
            }
        }
        else
        {
            mMemoryCardManager.BuildFileList(mDesiredFileType);
            BuildFileList();
            if (mMemoryCardManager.FileCount(mDesiredFileType) == 0)
                mDisplayStatus = DISPLAYSTATUS_NOFILES;
            else
                mDisplayStatus = DISPLAYSTATUS_FILELIST;
        }
    }
    if (mMemoryCardManager.GetCardStatus() != MEMCARDSTATUS_OK)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }
    Title->mHide = false;
    switch (mDisplayStatus)
    {
    case DISPLAYSTATUS_FILELIST: UpdateFileSelect(); break;
    case DISPLAYSTATUS_FULLCARD: break;
    case DISPLAYSTATUS_QUERY_FORMAT:
    {
        Title->mHide = true;
        Question->setText(GameText.pWantToFormat);
        Sint32 answer = Question->processPress(Menu_GetPress(GActivePad), BothPads);
        Question->update();
        Question->draw();
        if (answer == DIALOG_YES)
        {
            mDisplayStatus = DISPLAYSTATUS_FORMATTING;
            mDrawDelay = CardDelay;
            Message->setText(GameText.pFormatting);
        }
        else if (answer == DIALOG_NO)
        {
            mExitFlag = MEMRESULT_BACK;
        }
        break;
    }
    case DISPLAYSTATUS_QUERY_OVERWRITE:
    {
        Title->mHide = true;
        char text[128];
        sprintf(text, GameText.pWantToOverwrite, mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
        Question->setText(text);
        Sint32 answer = Question->processPress(Menu_GetPress(GActivePad), BothPads);
        Question->update();
        if (answer == DIALOG_YES)
            mDisplayStatus = DISPLAYSTATUS_QUERY_NAME;
        else if (answer == DIALOG_NO)
            mDisplayStatus = DISPLAYSTATUS_FILELIST;
        break;
    }
    case DISPLAYSTATUS_QUERY_DELETE:
    {
        Title->mHide = true;
        char text[128];
        sprintf(text, GameText.pWantToDelete, mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
        Question->setText(text);
        Sint32 answer = Question->processPress(Menu_GetPress(GActivePad), BothPads);
        Question->update();
        if (answer == DIALOG_YES)
            mDisplayStatus = DISPLAYSTATUS_DELETING;
        else if (answer == DIALOG_NO)
            mDisplayStatus = DISPLAYSTATUS_FILELIST;
        break;
    }
    case DISPLAYSTATUS_QUERY_NAME:
    {
        Sint32 answer = mpNameControl->processPress(Menu_GetPress(GActivePad));
        if (answer == DIALOG_YES)
        {
            mDisplayStatus = DISPLAYSTATUS_SAVING;
            mDrawDelay = CardDelay;
            Message->setText(GameText.pSaving);
            Title->mHide = false;
        }
        else if (answer == DIALOG_NO)
        {
            mDisplayStatus = DISPLAYSTATUS_FILELIST;
        }
        break;
    }
    case DISPLAYSTATUS_FAILED:
        if (Pad[GActivePad].X.Triggered)
        {
            Pad[GActivePad].X.Triggered = 0;
            mScreenStatus = SCREENSTATUS_PROCESSING;
        }
        break;
    case DISPLAYSTATUS_SAVED:
        mTimeout--;
        if (mTimeout < 0) mExitFlag = MEMRESULT_DONE;
        if (Pad[GActivePad].X.Triggered)
        {
            Pad[GActivePad].X.Triggered = 0;
            mExitFlag = MEMRESULT_DONE;
        }
        break;
    case DISPLAYSTATUS_SAVING:
        if (mDrawDelay <= 0)
        {
            if (!mMemoryCardManager.Save(mpNameControl->GetName(), mMenu->getHighlighted(), mDesiredFileType))
            {
                Message->setText(GameText.pSaveFailed);
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                printf("Saved name: %s\n", mpNameControl->GetName());
                Message->setText(GameText.pSaveSuccessful);
                mDisplayStatus = DISPLAYSTATUS_SAVED;
                mTimeout = MessageFrames;
            }
        }
        break;
    case DISPLAYSTATUS_LOADING:
        if (mDrawDelay <= 0)
        {
            if (!mMemoryCardManager.Load(mMenu->getHighlighted(), mDesiredFileType))
            {
                Message->setText(GameText.pLoadFailed);
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                printf("Loaded name: %s %s\n", mMemoryCardManager.FileName(mMenu->getHighlighted()), mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                mExitFlag = MEMRESULT_DONE;
            }
        }
        break;
    case DISPLAYSTATUS_FORMATTING:
        if (mDrawDelay <= 0)
        {
            if (!mMemoryCardManager.Format())
            {
                Message->setText(GameText.pFormatFailed);
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                Message->setText(GameText.pFormatComplete);
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
        }
        break;
    case DISPLAYSTATUS_DELETING:
        if (mDrawDelay <= 0)
        {
            if (!mMemoryCardManager.Delete(mMenu->getHighlighted()))
            {
                Message->setText(GameText.pDeleteFailed);
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                MemCardAccept(0);
                mScreenStatus = SCREENSTATUS_PROCESSING;
            }
        }
        break;
    case DISPLAYSTATUS_NOFILES: break;
    }
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    ScreenElementList::update();
}

/**
 * Move through the list of files, and choose one to save over, load or delete.
 */
void MemoryCardScreen::UpdateFileSelect()
{
    mMenu->processPress(Menu_GetPress(GActivePad));
    mMenu->update();
    switch (mActionType)
    {
    case ACTIONTYPE_SAVE:
        if (Pad[GActivePad].X.Triggered)
        {
            Pad[GActivePad].X.Triggered = 0;
            Sint32 index = mMenu->getHighlighted();
            if (index == mMemoryCardManager.GetNumFiles())
            {
                mDisplayStatus = DISPLAYSTATUS_QUERY_NAME;
                char name[16];
                Sint32 number = 0;
                do
                {
                    switch (mDesiredFileType)
                    {
                    case FILETYPE_CAREER: sprintf(name, "CAREER "); break;
                    case FILETYPE_1P_REPLAY: sprintf(name, "REPLAY "); break;
                    case FILETYPE_PARK: sprintf(name, "PARK "); break;
                    }
                    Sint32 length = strlen(name);
                    name[length] = 'A' + number;
                    name[length + 1] = 0;
                    number++;
                } while (mMemoryCardManager.UserFriendlyFileNameExists(name));
                mpNameControl->SetDefaultName(name);
            }
            else
            {
                if (mMemoryCardManager.GetFileType(index) != mDesiredFileType)
                {
                    printf("can't overwrite\n");
                }
                else
                {
                    Question->setDefault(false);
                    mDisplayStatus = DISPLAYSTATUS_QUERY_OVERWRITE;
                    mpNameControl->SetDefaultName(mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                }
            }
        }
        if (Pad[GActivePad].Square.Triggered)
        {
            Pad[GActivePad].Square.Triggered = 0;
            Sint32 index = mMenu->getHighlighted();
            if (index == mMemoryCardManager.GetNumFiles())
            {
                printf("can't delete...\n");
            }
            else
            {
                Question->setDefault(false);
                mDisplayStatus = DISPLAYSTATUS_QUERY_DELETE;
            }
        }
        break;
    case ACTIONTYPE_LOAD:
        if (Pad[GActivePad].X.Triggered)
        {
            Pad[GActivePad].X.Triggered = 0;
            if (mMemoryCardManager.GetFileType(mMenu->getHighlighted()) == mDesiredFileType)
            {
                mDisplayStatus = DISPLAYSTATUS_LOADING;
                mDrawDelay = CardDelay;
                Message->setText(GameText.pLoadingCareerFile);
            }
        }
        break;
    }
}

/**
 * Draw the list of files with its title.
 */
void MemoryCardScreen::DrawFileSelect()
{
    mMenu->draw();
    Title->mHide = false;
    if (mpPrompts)
    {
        mpPrompts->Show(mActionType == ACTIONTYPE_SAVE ? PROMPT_UPDOWN_TO_SELECT | PROMPT_SQ_TO_DEL | PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK
                                                       : PROMPT_UPDOWN_TO_SELECT | PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK);
    }
    if (mActionType == ACTIONTYPE_SAVE)
    {
        BlocksNeeded->mHide = false;
        BlocksFree->mHide = false;
        Title->setString(GameText.pSelectFileToSave);
    }
    else
    {
        Title->setString(GameText.pSelectFileToLoad);
    }
}

/**
 * Draw what belongs to the current step, with its texts and prompts. By mistake
 * nothing is drawn after a file was saved, though the message for it is set.
 */
void MemoryCardScreen::Draw()
{
    char text[32];

    Title->mHide = true;
    BlocksNeeded->mHide = true;
    BlocksFree->mHide = true;
    switch (mScreenStatus)
    {
    case SCREENSTATUS_PROCESSING:
        Message->setText(GameText.pCheckingCard);
        Message->draw();
        if (mpPrompts) mpPrompts->Show(0);
        break;
    case SCREENSTATUS_IDLE:
        switch (mMemoryCardManager.GetCardStatus())
        {
        case MEMCARDSTATUS_OK:
            switch (mDisplayStatus)
            {
            case DISPLAYSTATUS_FILELIST: DrawFileSelect(); break;
            case DISPLAYSTATUS_FULLCARD:
                Message->setText(GameText.pInsufficientFreeBlocks);
                Message->draw();
                if (mpPrompts) mpPrompts->Show(PROMPT_TRI_TO_BACK);
                break;
            case DISPLAYSTATUS_NOFILES:
                Message->setText(GameText.pCardHasNoFiles);
                Message->draw();
                if (mpPrompts) mpPrompts->Show(PROMPT_TRI_TO_BACK);
                break;
            case DISPLAYSTATUS_QUERY_FORMAT:
            case DISPLAYSTATUS_QUERY_OVERWRITE:
            case DISPLAYSTATUS_QUERY_DELETE:
                if (mpPrompts) mpPrompts->Show(PROMPT_UPDOWN_TO_SELECT | PROMPT_X_TO_ACCEPT);
                Question->draw();
                break;
            case DISPLAYSTATUS_FORMATTING:
            case DISPLAYSTATUS_DELETING:
            case DISPLAYSTATUS_SAVING:
            case DISPLAYSTATUS_LOADING:
                Message->draw();
                if (mpPrompts) mpPrompts->Show(0);
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_QUERY_NAME:
                Title->mHide = false;
                Title->setString(GameText.pEnterAName);
                if (mpPrompts) mpPrompts->Show(PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK);
                mpNameControl->draw();
                break;
            case DISPLAYSTATUS_FAILED:
                Message->draw();
                if (mpPrompts) mpPrompts->Show(PROMPT_X_TO_ACCEPT);
                break;
            }
            break;
        case MEMCARDSTATUS_NONE:
            Message->setText(GameText.pCardNotInserted);
            Message->draw();
            break;
        case MEMCARDSTATUS_UNFORMATTED: mDisplayStatus = DISPLAYSTATUS_QUERY_FORMAT; break;
        case MEMCARDSTATUS_ERROR:
            Message->setText(GameText.pBadCard);
            Message->draw();
            break;
        }
        break;
    }
    if (mActionType == ACTIONTYPE_SAVE)
    {
        sprintf(text, "%s: %d", GameText.pBlocksNeeded, MMU_GetRequiredBlocks(mDesiredFileType, ACTIONTYPE_SAVE));
        BlocksNeeded->setString(text);
        sprintf(text, "%s: %d", GameText.pBlocksFree, mMemoryCardManager.NumFreeBlocks());
        BlocksFree->setString(text);
    }
}

/**
 * Draw the current step, then the texts and prompts.
 *
 * @param x  X offset added to the texts.
 * @param y  Y offset added to the texts.
 */
void MemoryCardScreen::draw(Sint32 x, Sint32 y)
{
    Draw();
    ScreenElementList::draw(x, y);
}

/**
 * Get whether the player is done, or backed out with triangle.
 *
 * @return One of EMemResult.
 */
Sint32 MemoryCardScreen::IsDone()
{
    if (mDisplayStatus == DISPLAYSTATUS_QUERY_NAME) return MEMRESULT_NONE;
    if (mDisplayStatus != DISPLAYSTATUS_QUERY_FORMAT && mDisplayStatus != DISPLAYSTATUS_QUERY_OVERWRITE && mDisplayStatus != DISPLAYSTATUS_QUERY_DELETE &&
        Pad[GActivePad].Triangle.Triggered)
    {
        Pad[GActivePad].Triangle.Triggered = 0;
        return MEMRESULT_BACK;
    }
    if (mExitFlag != MEMRESULT_NONE) return mExitFlag;
    return MEMRESULT_NONE;
}

/**
 * Add memory to save, or to load into.
 *
 * @param pBuffer  The memory.
 * @param dataSize  Its size in bytes.
 */
void MemoryCardScreen::AddSaveBuffer(void *pBuffer, Sint32 dataSize)
{
    mMemoryCardManager.AddSaveBuffer((char *)pBuffer, dataSize);
}

/**
 * Start the memory card library.
 */
void MMU_Init(void)
{
    MemCardInit(1);
    MemCardStart();
}

/**
 * Wait until the memory card has finished its last command.
 */
void MMU_WaitForCard(void)
{
    long command;
    long result;

    MemCardSync(0, &command, &result);
}

/** The open screen, or null. */
static MemoryCardScreen *GMemoryCardScreen = 0;

/** The career and the start of a replay that are read from the card. */
static char *GMemoryCardLoadBuffer = 0;
static SVideoHead *GMemoryCardReplayBuffer = 0;

/** Where the game goes from the screen, backed out of or done with. */
static EPausedStatus BackStatus = STATUS_MEMCARDMENUS;
static EPausedStatus DoneStatus = STATUS_ENDINGSCREEN;

/** Bytes of a replay behind the header of its file. */
static const Sint32 VideoDataSize = VideoStreamWords * sizeof(unsigned long) - sizeof(SCardHead);

/**
 * Open the screen that saves the career.
 *
 * @param returnToState  Where to go when the player backs out.
 * @param nextState  Where to go after saving.
 * @param displayPrompts  True to show what the buttons do.
 */
void MMU_InitSaveCareerScreen(EPausedStatus returnToState, EPausedStatus nextState, Sint32 displayPrompts)
{
    Career_PreSave();
    MMU_GetRequiredBlocks(FILETYPE_CAREER, ACTIONTYPE_SAVE);
    SCareer *pCareer = &GCareer;
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_CAREER, displayPrompts, ACTIONTYPE_SAVE);
    GMemoryCardScreen->AddSaveBuffer(pCareer, CARD_CAREER_DATA_SIZE);
    BackStatus = returnToState;
    DoneStatus = nextState;
}

/**
 * Open the screen that saves the replay of one or both players.
 *
 * @param returnToState  Where to go when the player backs out.
 * @param nextState  Where to go after saving.
 * @param numPlayers  Not used; every recorded player is saved.
 * @param displayPrompts  True to show what the buttons do.
 */
void MMU_InitSaveVideoScreen(EPausedStatus returnToState, EPausedStatus nextState, Sint32 numPlayers, Sint32 displayPrompts)
{
    printf("saving %d blocks\n", MMU_GetRequiredBlocks(FILETYPE_1P_REPLAY, ACTIONTYPE_SAVE));
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_1P_REPLAY, displayPrompts, ACTIONTYPE_SAVE);
    SVideoHead *pHeader = Card_VideoHeader(GVInfo1.pBlockStart);
    Video_SetHeader(pHeader, 0);
    GMemoryCardScreen->AddSaveBuffer(pHeader, VideoDataSize);
    printf("saving skaters: %d %d %d\n", pHeader->Skaters[0], pHeader->Skaters[1], VideoDataSize);
    printf("1 diff: %d\n", (Sint32)GVInfo1.pStreamStart - (Sint32)GVInfo1.pBlockStart);
    SVideoHead *pHeader2 = Card_VideoHeader(GVInfo2.pBlockStart);
    if (pHeader2)
    {
        Video_SetHeader(pHeader2, 1);
        GMemoryCardScreen->AddSaveBuffer(pHeader2, VideoDataSize);
        // The size has no place in the text.
        printf("saving skaters: %d %d\n", pHeader2->Skaters[0], pHeader2->Skaters[1], VideoDataSize);
        printf("2 diff: %d\n", (Sint32)GVInfo2.pStreamStart - (Sint32)GVInfo2.pBlockStart);
    }
    BackStatus = returnToState;
    DoneStatus = nextState;
}

/**
 * Open the screen that saves a park from the park editor.
 *
 * @param pPark  The park.
 * @param size  Its size in bytes.
 * @param displayPrompts  True to show what the buttons do.
 * @param overLast  True to write over the file of the last quick save.
 */
void MMU_InitSaveParkScreen(void *pPark, Sint32 size, Sint32 displayPrompts, bool overLast)
{
    MMU_SavingParkState = overLast ? PARK_SAVE_OVER_LAST : PARK_SAVE_CHOOSING;
    MMU_GetRequiredBlocks(FILETYPE_PARK, ACTIONTYPE_SAVE);
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_PARK, displayPrompts, ACTIONTYPE_SAVE);
    GMemoryCardScreen->AddSaveBuffer(pPark, (size + CARD_TRANSFER_SIZE - 1) & ~(CARD_TRANSFER_SIZE - 1));
    BackStatus = STATUS_SAVEGAME;
    DoneStatus = STATUS_ENDINGSCREEN;
}

/**
 * Open the screen that loads a career.
 *
 * @param displayPrompts  True to show what the buttons do.
 * @param postLoad  Not 0 to put the career to use at once.
 */
void MMU_InitLoadCareerScreen(bool displayPrompts, Sint32 postLoad)
{
    MMU_PostLoad = postLoad;
    MMU_GetRequiredBlocks(FILETYPE_CAREER, ACTIONTYPE_LOAD);
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_CAREER, displayPrompts, ACTIONTYPE_LOAD);
    printf("non padded career size %d\n", sizeof(SCareer));
    printf("padded career size %d\n", CARD_CAREER_DATA_SIZE);
    GMemoryCardLoadBuffer = (char *)Mem_New(CARD_CAREER_DATA_SIZE, SMALLHEAP, 1);
    GMemoryCardScreen->AddSaveBuffer(GMemoryCardLoadBuffer, CARD_CAREER_DATA_SIZE);
}

/**
 * Open the screen that loads the start of a replay, which says how to restart the
 * level to show it.
 *
 * @param displayPrompts  True to show what the buttons do.
 */
void MMU_InitLoadVideoScreen(Sint32 displayPrompts)
{
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_1P_REPLAY, displayPrompts, ACTIONTYPE_LOAD);
    GMemoryCardReplayBuffer = (SVideoHead *)Mem_New(sizeof(SVideoHead), SMALLHEAP, 1);
    GMemoryCardScreen->AddSaveBuffer(GMemoryCardReplayBuffer, sizeof(SVideoHead));
}

/**
 * Open the screen that loads a park into the park editor.
 *
 * @param pBuffer  Receives the park.
 * @param dataSize  Size of a park in bytes.
 */
void MMU_InitLoadParkScreen(void *pBuffer, Sint32 dataSize)
{
    MMU_GetRequiredBlocks(FILETYPE_PARK, ACTIONTYPE_LOAD);
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_PARK, true, ACTIONTYPE_LOAD);
    GMemoryCardScreen->AddSaveBuffer(pBuffer, (dataSize + CARD_TRANSFER_SIZE - 1) & ~(CARD_TRANSFER_SIZE - 1));
}

/**
 * Advance the open screen by a frame.
 *
 * @return One of EMemResult.
 */
Sint32 MMU_UpdateIngameScreen(void)
{
    Sint32 result = GMemoryCardScreen->IsDone();
    GMemoryCardScreen->update();
    return result;
}

/**
 * Draw the open screen.
 */
void MMU_DrawIngameScreen(void)
{
    GMemoryCardScreen->draw(0, 0);
}

/**
 * Close the open screen, and put what was loaded to use.
 *
 * @param result  How the screen ended; one of EMemResult.
 * @return Where the game goes next.
 */
EPausedStatus MMU_FreeIngameScreen(Sint32 result)
{
    delete GMemoryCardScreen;
    GMemoryCardScreen = 0;
    MMU_SavingParkState = PARK_SAVE_NONE;
    if (GMemoryCardLoadBuffer)
    {
        if (result == MEMRESULT_DONE)
        {
            Mem_Copy(&GCareer, GMemoryCardLoadBuffer, sizeof(SCareer));
            if (MMU_PostLoad) Career_PostLoad();
        }
        Mem_Delete(GMemoryCardLoadBuffer);
        GMemoryCardLoadBuffer = 0;
    }
    if (GMemoryCardReplayBuffer)
    {
        if (result == MEMRESULT_DONE)
        {
            SVideoHead *pHeader = GMemoryCardReplayBuffer;
            GVideoRestart.NumSkaters = pHeader->NumSkaters;
            for (Sint32 i = 0; i < 2; i++)
            {
                GVideoRestart.Skaters[i] = pHeader->Skaters[i];
                GVideoRestart.Costumes[i] = pHeader->Costumes[i];
                GVideoRestart.CustomSkater[i] = pHeader->CustomSkater[i];
            }
            GVideoRestart.Level = pHeader->Level;
            GVideoRestart.GGame = pHeader->GGame;
            GVInfo1.NumFrames = pHeader->NumFrames;
            for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                GVInfo1.Highlights[i] = pHeader->Highlights[i];
            printf("%d: In MMU_FreeIngameScreen\n", __LINE__);
            printf("GVideoRestart.NumSkaters = %d\n", GVideoRestart.NumSkaters);
            printf("GVideoRestart.Skater = %d\n", GVideoRestart.Skaters[0]);
            printf("GVideoRestart.Costume1 = %d\n", GVideoRestart.Costumes[0]);
            printf("GVideoRestart.Skater2 = %d\n", GVideoRestart.Skaters[1]);
            printf("GVideoRestart.Costume2 = %d\n", GVideoRestart.Costumes[1]);
            printf("GVideoRestart.Level = %d\n", GVideoRestart.Level);
            printf("GVideoRestart.GGame = %d\n", GVideoRestart.GGame);
            printf("GVideoRestart.NumFrames = %d\n", GVInfo1.NumFrames);
            for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                printf("GVideoRestart.Highlights = {%d, %d}\n", GVInfo1.Highlights[i].FromFrame, GVInfo1.Highlights[i].ToFrame);
        }
        Mem_Delete(GMemoryCardReplayBuffer);
        GMemoryCardReplayBuffer = 0;
    }
    MMU_CareerLoaded(&GCareer);
    MMU_PostLoad = true;
    if (result == MEMRESULT_DONE) return DoneStatus;
    return BackStatus;
}

/**
 * Look at the career after a memory card screen closes; does nothing.
 *
 * @param pCareer  The career.
 */
void MMU_CareerLoaded(SCareer *pCareer)
{
}

/**
 * Write the replay of one or both players to a file on the development machine.
 *
 * @param save_file  Name of the file.
 */
void MMU_SaveVideoToDisk(char *save_file)
{
    printf("\nSaving video replay buffer to disk\n\n");
    SVideoHead *pHeader1 = (SVideoHead *)GVInfo1.pBlockStart;
    Video_SetHeader(pHeader1, 0);
    SVideoHead *pHeader2 = (SVideoHead *)GVInfo2.pBlockStart;
    if (pHeader2)
    {
        printf("player 2 buffer exists\n");
        Video_SetHeader(pHeader2, 1);
    }
    PCinit();
    Uint16 file = PCcreat(save_file, 0);
    PClseek(file, 0, 0);
    printf("\nWriting the data buffer, size %d", VideoDataSize);
    PCwrite(file, (char *)pHeader1, VideoDataSize);
    if (pHeader2)
    {
        printf("\nWriting the 2 player data buffer, size %d", VideoDataSize);
        PCwrite(file, (char *)pHeader2, VideoDataSize);
    }
    PCclose(file);
}

/**
 * Read from the start of a replay on the disc how to restart the level to show it.
 * By mistake the result is read after its memory was freed.
 *
 * @param file_name  Name of the file.
 * @return Number of skaters in the replay.
 */
Sint32 MMU_LoadVideoHeaderFromDisk(char *file_name)
{
    SVideoHead *pHeader = (SVideoHead *)Mem_New(FileIO_Open(file_name), BIGHEAP, 1);
    if (pHeader)
    {
        FileIO_Load(pHeader);
        FileIO_Sync();
    }
    GVideoRestart.NumSkaters = pHeader->NumSkaters;
    GVideoRestart.Skaters[0] = pHeader->Skaters[0];
    GVideoRestart.Skaters[1] = pHeader->Skaters[1];
    GVideoRestart.Level = pHeader->Level;
    GVideoRestart.GGame = pHeader->GGame;
    GVInfo1.NumFrames = pHeader->NumFrames;
    for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
        GVInfo1.Highlights[i] = pHeader->Highlights[i];
    Mem_Delete(pHeader);
    return pHeader->NumSkaters;
}

/**
 * Read a replay from the card.
 *
 * @param pReplay1  Receives the replay of player one.
 * @param pReplay2  Receives the replay of player two; may be 0.
 * @param fileName  Name of the file on the card.
 * @return True if everything was read.
 */
bool MMU_LoadVideoFromCard(unsigned long *pReplay1, unsigned long *pReplay2, char *fileName)
{
    long command;
    long result;

    MMU_WaitForCard();
    printf("filename = %s %d\n", fileName, fileName[0]);
    Sint32 size = VideoStreamWords * sizeof(unsigned long);
    unsigned long *pBuffer = pReplay1;
    long started = MemCardReadFile(0, fileName, pBuffer, sizeof(SCardHead), size);
    if (started != CardStarted) return false;
    MemCardSync(0, &command, &result);
    if (pReplay2)
    {
        size = VideoDataSize;
        pBuffer = pReplay2;
        printf("2 player buffer exists %d %d\n", VideoStreamWords * sizeof(unsigned long), size);
        started = MemCardReadFile(0, fileName, pBuffer, VideoStreamWords * sizeof(unsigned long), size);
        if (started != CardStarted) return false;
        MemCardSync(0, &command, &result);
    }
    return result == McErrNone;
}

/**
 * Read a replay from the disc.
 *
 * @param pBuf       Receives the replay of player one.
 * @param pBuf2      Receives the replay of player two; may be 0.
 * @param file_name  Name of the file.
 * @return Always 0.
 */
Sint32 MMU_LoadVideoFromDisk(unsigned long *pBuf, unsigned long *pBuf2, char *file_name)
{
    char *pData = (char *)Mem_New(FileIO_Open(file_name), BIGHEAP, 1);
    if (pData)
    {
        FileIO_Load(pData);
        FileIO_Sync();
    }
    Mem_Copy(pBuf, pData, VideoDataSize);
    if (pBuf2) Mem_Copy(pBuf2, pData + VideoDataSize, VideoDataSize);
    Mem_Delete(pData);
    return 0;
}

/**
 * Get the name on the card of the file read last.
 *
 * @param name  Receives the name.
 */
void MMU_GetFileName(char *name)
{
    strcpy(name, MMU_LastFileOpen);
}

/**
 * Get the name the player gave the park saved or loaded last.
 *
 * @param name  Receives the name.
 */
void MMU_GetUserFileName(char *name)
{
    strcpy(name, MMU_LastParkName);
}

/**
 * Make the next save of the career ask for a file again.
 */
void MMU_ResetQuickSave(void)
{
    MMU_UseQuickSave = 0;
}
