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
#include "FRONTSTATUS.h"
#include "CAMERA.h"
#include "RFRONT.h"
#include "SFX.h"
#include "STRLIB.h"
#include "CARD.h"
#include "SVIDEOINFO.h"
#include "UTILS.h"
#include "VIDEO.h"
#include "VIDEOINFO.h"
#include "CAMERAAPI.h"
#include "CARDTITLE.h"
#include <LIBAPI.H>
#include <SYS/FILE.H>
#include <STDDEF.H>
#include <LIBETC.H>

/** Start of the names of this game's files. */
#define PRODUCT_CODE "BASLUS-00860"

Sint32 MMU_UseQuickSave = 0;

char MMU_QuickSaveName[32];

// clang-format off
/** Colors of the picture for the file of a replay. */
static const char MemCardReplayClut[SCardHead::IconPaletteBytes] = {
    0xFA, 0x5E, 0x74, 0x35, 0x7B, 0x6F, 0x30, 0x4E,
    0x72, 0x56, 0x16, 0x73, 0xF5, 0x6E, 0xE6, 0x1C,
    0x6A, 0x2D, 0x07, 0x25, 0xEE, 0x41, 0xAC, 0x39,
    0x41, 0x08, 0x84, 0x10, 0xFF, 0x7F, 0xF6, 0x62
};

/** 16-color picture for the file of a replay. */
static const char MemCardReplayIcon[SCardHead::IconFrameBytes] = {
    0x55, 0x55, 0x55, 0x55, 0x55, 0xB4, 0x6B, 0x55,
    0x55, 0x55, 0x55, 0x55, 0xB4, 0xD8, 0x9C, 0x56,
    0x55, 0x55, 0x55, 0x36, 0x8A, 0xAD, 0xB2, 0x59,
    0x55, 0x55, 0x45, 0xAA, 0x79, 0xF8, 0xEE, 0x38,
    0x55, 0x45, 0xBB, 0xD8, 0x2B, 0xAF, 0xEF, 0xCB,
    0x65, 0x8B, 0xC9, 0xFD, 0x42, 0x8A, 0x8D, 0xCC,
    0x84, 0xD9, 0x3C, 0x44, 0x11, 0xAF, 0xDD, 0xCD,
    0xA9, 0xDC, 0xE2, 0x3E, 0x01, 0x7B, 0xD9, 0x37,
    0xBB, 0x8C, 0xEE, 0x42, 0x87, 0x97, 0x7D, 0x56,
    0x76, 0xCD, 0xE2, 0x4E, 0x7D, 0xC7, 0x67, 0x55,
    0x35, 0xDD, 0x29, 0xDF, 0xDD, 0xBC, 0x56, 0x55,
    0x55, 0x79, 0xCC, 0xDC, 0xCD, 0x53, 0x55, 0x55,
    0x55, 0x74, 0xC7, 0xCC, 0x3C, 0x55, 0x55, 0x55,
    0x55, 0xA5, 0x79, 0xCC, 0x53, 0x55, 0x55, 0x55,
    0x55, 0x65, 0xD8, 0x3C, 0x55, 0x55, 0x55, 0x55,
    0x55, 0x55, 0xD4, 0x53, 0x55, 0x55, 0x55, 0x55
};

/** Colors of the picture for the file of a career. */
static const char MemCardCareerClut[SCardHead::IconPaletteBytes] = {
    0x83, 0x18, 0x2F, 0x5E, 0x91, 0x66, 0x8B, 0x35,
    0xCD, 0x41, 0x07, 0x25, 0x32, 0x42, 0x99, 0x1E,
    0x36, 0x1A, 0xDC, 0x26, 0xBA, 0x26, 0x56, 0x26,
    0x1D, 0x33, 0xB9, 0x32, 0xFF, 0x7F, 0xDE, 0x7B
};

/** 16-color picture for the file of a career, and for that of a park. */
static const char MemCardCareerIcon[SCardHead::IconFrameBytes] = {
    0x22, 0x12, 0x12, 0x12, 0x22, 0x12, 0x22, 0x31,
    0xEE, 0x4E, 0x4E, 0x4E, 0xEE, 0x4E, 0xEE, 0x0E,
    0xE1, 0x55, 0x3E, 0x5E, 0x6E, 0x5E, 0x3E, 0x05,
    0xE1, 0x30, 0xEE, 0x5E, 0xEE, 0x5E, 0xEE, 0x0F,
    0xE1, 0x30, 0x3E, 0x5E, 0x5E, 0x00, 0x34, 0x0F,
    0xE1, 0x30, 0x5E, 0x5E, 0x0E, 0x45, 0xEE, 0x0F,
    0x61, 0x30, 0x04, 0x03, 0x03, 0x43, 0x54, 0x00,
    0x66, 0x64, 0x46, 0x46, 0x46, 0x66, 0x46, 0x33,
    0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xBD,
    0xDC, 0x9A, 0xA9, 0x99, 0x99, 0xA9, 0x9A, 0xBB,
    0x5D, 0x7B, 0xAA, 0xAA, 0xAA, 0xAA, 0xBA, 0x80,
    0xBC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x78,
    0x9C, 0x87, 0xAA, 0x7A, 0x7A, 0x7A, 0x78, 0x89,
    0x9C, 0x08, 0x98, 0x99, 0x99, 0xB9, 0x80, 0x77,
    0x99, 0x8A, 0xA7, 0x77, 0x7A, 0x77, 0xA8, 0x87,
    0x87, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88
};
// clang-format on

/** Bytes in one block of a memory card. */
static const Sint32 BLOCK_SIZE = 8192;

/** Blocks that the replay of one player takes on the card, and that of two players. */
enum { ReplayBlocks = 3, TwoPlayerReplayBlocks = 6 };

/** Items of the menu that asks a question. */
enum { AnswerNo = 0, AnswerYes = 1 };

/** Index that stands for a file that is not on the card. */
enum { NoFile = -1 };

/**
 * Answers of Sony's card functions, which have no names for them: the function was
 * started, and for MemCardSync that none is running and that one is over.
 */
enum { CardStarted = 1, CardIdle = -1, CardDone = 1 };

/** Size of the letters on the screen of the memory card. */
static const Sint32 MenuScale = NormalTextScale;

/** Frames a message is shown for before the card is used, before it is saved to, and after that worked. */
static const Sint32 CardDelay = 1;
static const Sint32 SaveDelay = 2;
static const Sint32 MessageFrames = 45;

/**
 * Get the size of a file. The functions that open a screen ask for it too, but do
 * nothing with the answer.
 *
 * @param type  Kind of file.
 * @return Blocks the file takes on a card.
 */
Sint32 MMU_GetRequiredBlocks(EMemFileType type)
{
    switch (type)
    {
    case FILETYPE_CAREER: return 1;
    case FILETYPE_1P_REPLAY: return ReplayBlocks;
    case FILETYPE_2P_REPLAY: return TwoPlayerReplayBlocks;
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
    MemCardExist(0);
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
    case FILETYPE_2P_REPLAY: strcpy(fileName, PRODUCT_CODE "THPSV"); break;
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
    case FILETYPE_2P_REPLAY: strcpy(pBuf, "REPLAY"); break;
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
        else if ((fileType == FILETYPE_ANY || fileType == FILETYPE_1P_REPLAY || fileType == FILETYPE_2P_REPLAY) && strstr(mFileList[i].name, PRODUCT_CODE "THPSV"))
        {
            mFileList[count] = mFileList[i];
            if (mFileList[count].size / BLOCK_SIZE == ReplayBlocks)
                mFileType[count] = FILETYPE_1P_REPLAY;
            else
                mFileType[count] = FILETYPE_2P_REPLAY;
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
        case FILETYPE_2P_REPLAY: offset = CARD_REPLAY_NAME_OFFSET; break;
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
 * Fill a PlayStation memory-card header, palette, and three icons.
 *
 * The title is left empty, and the one icon image is copied into all three
 * animation frames.
 *
 * @param Head Header to initialize.
 * @param NumBlocks Number of card blocks occupied by the file.
 * @param pClut Source icon palette.
 * @param pIcon Source icon pixels.
 */
void Card_SetHeader(SCardHead *Head, Sint32 NumBlocks, char *pClut, char *pIcon)
{
    Sint32 i;

    Head->Magic[0] = 'S';
    Head->Magic[1] = 'C';
    Head->Type = CARD_ICON_TYPE;
    Head->BlockEntry = NumBlocks;

    for (i = 0; i < SCardHead::TitleBytes; i++)
    {
        Head->Title[i] = 0;
    }

    for (i = 0; i < SCardHead::ReservedBytes; i++)
    {
        Head->reserve[i] = 0;
    }

    for (i = 0; i < SCardHead::IconPaletteBytes; i++)
    {
        Head->Clut[i] = pClut[i];
    }

    for (i = 0; i < SCardHead::IconFrameBytes; i++)
    {
        Head->Icon[0][i] = pIcon[i];
        Head->Icon[1][i] = pIcon[i];
        Head->Icon[2][i] = pIcon[i];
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

    MMU_WaitForCard();
    Sint32 numBlocks = MMU_GetRequiredBlocks(fileType);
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
        Card_SetHeader(&head, numBlocks, (char *)MemCardCareerClut, (char *)MemCardCareerIcon);
        strcpy(head.Title, CARD_GTITLE);
        Front_SetSJISName(head.Title + CARD_CAREER_NAME_OFFSET);
        break;
    case FILETYPE_1P_REPLAY:
        Card_SetHeader(&head, numBlocks, (char *)MemCardReplayClut, (char *)MemCardReplayIcon);
        strcpy(head.Title, CARD_VTITLE);
        Front_SetSJISName(head.Title + CARD_REPLAY_NAME_OFFSET);
        break;
    case FILETYPE_2P_REPLAY:
        Card_SetHeader(&head, numBlocks, (char *)MemCardReplayClut, (char *)MemCardReplayIcon);
        strcpy(head.Title, CARD_VTITLE);
        Front_SetSJISName(head.Title + CARD_REPLAY_NAME_OFFSET);
        break;
    case FILETYPE_PARK:
        Card_SetHeader(&head, numBlocks, (char *)MemCardCareerClut, (char *)MemCardCareerIcon);
        strcpy(head.Title, CARD_PTITLE);
        Front_SetSJISName(head.Title + CARD_PARK_NAME_OFFSET);
        break;
    }
    printf("the file name is %s %s\n", fileName, userFriendlyName);
    Sint32 written = MemCardWriteFile(0, fileName, (unsigned long *)&head, 0, sizeof(head));
    Sint32 offset = sizeof(head);
    if (written != CardStarted) return saved;
    MMU_WaitForCard();
    for (Sint32 i = 0; i < mNumSaveBuffers; i++)
    {
        char *pBuffer = mpBuffer[i];
        if (MemCardWriteFile(0, fileName, (unsigned long *)pBuffer, offset, mDataSize[i]) != CardStarted)
        {
            mNumSaveBuffers = 0;
            return saved;
        }
        MemCardSync(0, &command, &result);
        // This skips the size of the whole save, not that of the buffer just written.
        offset += size;
    }
    if (fileType == FILETYPE_CAREER)
    {
        MMU_UseQuickSave = 1;
        strcpy(MMU_QuickSaveName, fileName);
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
    MMU_WaitForCard();
    Sint32 offset = sizeof(SCardHead);
    for (Sint32 i = 0; i < mNumSaveBuffers; i++)
    {
        char *pBuffer = mpBuffer[i];
        Sint32 size = mDataSize[i];
        if (MemCardReadFile(0, mFileList[index].name, (unsigned long *)pBuffer, offset, size) != CardStarted) return false;
        MemCardSync(0, &command, &result);
        offset += size;
    }
    if (fileType == FILETYPE_CAREER)
    {
        MMU_UseQuickSave = 1;
        strcpy(MMU_QuickSaveName, mFileList[index].name);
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
    mpPromptElement[0] = new PromptScreenElement("s2prmpt5.bmp", "select", &mFont1, 70, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[0]);
    mpPromptElement[1] = new PromptScreenElement("s2prmpt3.bmp", "delete", &mFont1, 165, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[1]);
    mpPromptElement[2] = new PromptScreenElement("s2prmpt1.bmp", "accept", &mFont1, 269, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[2]);
    mpPromptElement[3] = new PromptScreenElement("s2prmpt2.bmp", "back", &mFont1, 375, PromptY, StartAtHome, HiddenPromptY);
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
    mpBackground = 0;
    mFont1 = *FontManager::GetFont("s2tricks.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = MenuScale;

    TextScreenElement *text = new TextScreenElement("banner", &mFont1, 256, 38, StartAtHome, StartAtHome);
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

    mpYesNoMenu = new VerticalMenu2(0, 100, 512, 140, 1, 0, 3);
    mpYes = new TextMenuItem(AnswerYes, "Yes", *mProps);
    mpNo = new TextMenuItem(AnswerNo, "No", *mProps);
    mpYesNoMenu->addItem(mpYes);
    mpYesNoMenu->addItem(mpNo);
    mpYesNoMenu->activate();
    mpNameControl = new NameControl(&mFont1, 10, 256, 80, 256, 160);
}

/**
 * Delete the menus and everything they use.
 */
MemoryCardScreen::~MemoryCardScreen()
{
    delete mpBackground;
    delete mMenu;
    delete mProps;
    delete mGreyProps;
    for (Sint32 i = 0; i < MaxMemItems; i++)
        delete mItem[i];
    delete mpYes;
    delete mpNo;
    delete mpYesNoMenu;
    delete mpNameControl;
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
    mMenu = new ScrollingMenu2(16, 45, 496, 120, JUST_LEFT, 3, 0, false);
    Sint32 numFiles = mMemoryCardManager.GetNumFiles();
    Sint32 numItems = 0;
    for (Sint32 i = 0; i < numFiles; i++)
    {
        char type[32];
        char size[32];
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
        if (freeBlocks >= MMU_GetRequiredBlocks(mDesiredFileType))
        {
            mItem[numFiles] = new TextMenuItem(numFiles, "--Empty slot--", *mProps);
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
    if (mExitFlag != MEMRESULT_NONE) return;

    EMemScreenStatus oldStatus = mScreenStatus;
    mMemoryCardManager.UpdateScreenStatus(&mScreenStatus);
    if (mScreenStatus == SCREENSTATUS_PROCESSING) return;

    if (mScreenStatus == SCREENSTATUS_IDLE && oldStatus != SCREENSTATUS_IDLE && mMemoryCardManager.GetCardStatus() == MEMCARDSTATUS_OK)
    {
        if (mActionType == ACTIONTYPE_SAVE)
        {
            mMemoryCardManager.BuildFileList(FILETYPE_ANY);
            BuildFileList();
            Sint32 freeBlocks = mMemoryCardManager.NumFreeBlocks();
            if (freeBlocks < MMU_GetRequiredBlocks(mDesiredFileType) && mMemoryCardManager.GetNumFiles() == 0)
            {
                mDisplayStatus = DISPLAYSTATUS_FULLCARD;
            }
            else if (MMU_UseQuickSave)
            {
                Sint32 index = mMemoryCardManager.FindFileName(MMU_QuickSaveName);
                if (index == NoFile)
                {
                    MMU_UseQuickSave = 0;
                    mDisplayStatus = DISPLAYSTATUS_FILELIST;
                }
                else
                {
                    mMenu->setHighlighted(index);
                    mpNameControl->SetDefaultName(mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                    mDisplayStatus = DISPLAYSTATUS_SAVING;
                    mDrawDelay = SaveDelay;
                    Title->setString("Saving...");
                }
            }
            else
            {
                mDisplayStatus = DISPLAYSTATUS_FILELIST;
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

    if (mMemoryCardManager.GetCardStatus() != MEMCARDSTATUS_OK) return;

    switch (mDisplayStatus)
    {
    case DISPLAYSTATUS_FILELIST: UpdateFileSelect(); break;
    case DISPLAYSTATUS_QUERY_FORMAT:
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            if (mpYesNoMenu->getHighlighted() == AnswerYes)
            {
                mDisplayStatus = DISPLAYSTATUS_FORMATTING;
                mDrawDelay = CardDelay;
                Title->setString("Formatting...");
            }
            else
            {
                mExitFlag = MEMRESULT_BACK;
            }
        }
        else
        {
            mpYesNoMenu->processPress(Menu_GetPress(0));
            mpYesNoMenu->update();
            Title->setString("Do you want to format");
        }
        break;
    case DISPLAYSTATUS_QUERY_OVERWRITE:
        mpYesNoMenu->processPress(Menu_GetPress(0));
        mpYesNoMenu->update();
        Title->setString("Do you want to overwrite");
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            if (mpYesNoMenu->getHighlighted() == AnswerYes)
                mDisplayStatus = DISPLAYSTATUS_QUERY_NAME;
            else
                mDisplayStatus = DISPLAYSTATUS_FILELIST;
        }
        break;
    case DISPLAYSTATUS_QUERY_DELETE:
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            if (mpYesNoMenu->getHighlighted() == AnswerYes)
            {
                mDisplayStatus = DISPLAYSTATUS_DELETING;
                mDrawDelay = CardDelay;
                Title->setString("Deleting...");
            }
            else
            {
                mDisplayStatus = DISPLAYSTATUS_FILELIST;
            }
        }
        else
        {
            mpYesNoMenu->processPress(Menu_GetPress(0));
            mpYesNoMenu->update();
            Title->setString("Do you want to delete");
        }
        break;
    case DISPLAYSTATUS_QUERY_NAME:
    {
        Sint32 answer = mpNameControl->processPress(Menu_GetPress(0));
        if (answer == NAME_ENTERED)
        {
            mDisplayStatus = DISPLAYSTATUS_SAVING;
            mDrawDelay = SaveDelay;
            Title->setString("Saving...");
        }
        else if (answer == NAME_CANCELED)
        {
            mDisplayStatus = DISPLAYSTATUS_FILELIST;
        }
        break;
    }
    case DISPLAYSTATUS_FAILED:
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            mScreenStatus = SCREENSTATUS_PROCESSING;
        }
        break;
    case DISPLAYSTATUS_SAVED:
        mTimeout--;
        if (mTimeout < 0) mExitFlag = MEMRESULT_DONE;
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            mExitFlag = MEMRESULT_DONE;
        }
        break;
    case DISPLAYSTATUS_SAVING:
        if (mDrawDelay <= 0)
        {
            if (!mMemoryCardManager.Save(mpNameControl->GetName(), mMenu->getHighlighted(), mDesiredFileType))
            {
                Title->setString("Saving failed");
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                Title->setString("Saving successful");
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
                Title->setString("Loading failed");
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                mExitFlag = MEMRESULT_DONE;
            }
        }
        break;
    case DISPLAYSTATUS_FORMATTING:
        if (mDrawDelay <= 0)
        {
            if (!mMemoryCardManager.Format())
            {
                Title->setString("Formatting failed");
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                // The step after a failure serves here too: it waits for X and checks the card again.
                Title->setString("Formatting successful");
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
        }
        break;
    case DISPLAYSTATUS_DELETING:
        if (mDrawDelay <= 0)
        {
            if (!mMemoryCardManager.Delete(mMenu->getHighlighted()))
            {
                Title->setString("Deleting failed");
                mDisplayStatus = DISPLAYSTATUS_FAILED;
            }
            else
            {
                MemCardAccept(0);
                mScreenStatus = SCREENSTATUS_PROCESSING;
            }
        }
        break;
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
    Sint32 press = Menu_GetPress(0);
    mMenu->processPress(press);
    mMenu->update();
    switch (mActionType)
    {
    case ACTIONTYPE_SAVE:
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            Sint32 index = mMenu->getHighlighted();
            if (index == mMemoryCardManager.GetNumFiles())
            {
                mpYesNoMenu->setHighlighted(AnswerYes);
                mDisplayStatus = DISPLAYSTATUS_QUERY_NAME;
                char name[16];
                Sint32 number = 0;
                do
                {
                    switch (mDesiredFileType)
                    {
                    case FILETYPE_CAREER: sprintf(name, "CAREER "); break;
                    case FILETYPE_1P_REPLAY: sprintf(name, "REPLAY "); break;
                    case FILETYPE_2P_REPLAY: sprintf(name, "REPLAY "); break;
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
                    mpYesNoMenu->setHighlighted(AnswerNo);
                    mDisplayStatus = DISPLAYSTATUS_QUERY_OVERWRITE;
                    mpNameControl->SetDefaultName(mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                }
            }
        }
        if (Pad[0].Square.Triggered)
        {
            Pad[0].Square.Triggered = 0;
            Sint32 index = mMenu->getHighlighted();
            if (index == mMemoryCardManager.GetNumFiles())
            {
                printf("can't delete...\n");
            }
            else
            {
                mpYesNoMenu->setHighlighted(AnswerNo);
                mDisplayStatus = DISPLAYSTATUS_QUERY_DELETE;
            }
        }
        break;
    case ACTIONTYPE_LOAD:
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            if (mMemoryCardManager.GetFileType(mMenu->getHighlighted()) == mDesiredFileType)
            {
                mDisplayStatus = DISPLAYSTATUS_LOADING;
                mDrawDelay = CardDelay;
                Title->setString("Loading...");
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
    if (mpPrompts)
    {
        mpPrompts->Show(mActionType == ACTIONTYPE_SAVE ? PROMPT_UPDOWN_TO_SELECT | PROMPT_SQ_TO_DEL | PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK
                                                       : PROMPT_UPDOWN_TO_SELECT | PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK);
    }
    if (mActionType == ACTIONTYPE_SAVE)
    {
        BlocksNeeded->mHide = false;
        BlocksFree->mHide = false;
        Title->setString("Select a file to save");
    }
    else
    {
        Title->setString("Select a file to load");
    }
}

/**
 * Draw what belongs to the current step, and choose the title and prompts to show
 * with it.
 */
void MemoryCardScreen::Draw()
{
    char text[32];

    BlocksNeeded->mHide = true;
    BlocksFree->mHide = true;
    switch (mScreenStatus)
    {
    case SCREENSTATUS_PROCESSING:
        Title->setString("Scanning card in slot 1");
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
                Title->setString("Card in slot 1 full");
                if (mpPrompts) mpPrompts->Show(PROMPT_TRI_TO_BACK);
                break;
            case DISPLAYSTATUS_NOFILES:
                Title->setString("Card in slot 1 has no files");
                if (mpPrompts) mpPrompts->Show(PROMPT_TRI_TO_BACK);
                break;
            case DISPLAYSTATUS_QUERY_FORMAT:
            case DISPLAYSTATUS_QUERY_OVERWRITE:
            case DISPLAYSTATUS_QUERY_DELETE:
                if (mpPrompts) mpPrompts->Show(PROMPT_UPDOWN_TO_SELECT | PROMPT_X_TO_ACCEPT);
                mpYesNoMenu->draw();
                break;
            case DISPLAYSTATUS_FORMATTING:
                if (mpPrompts) mpPrompts->Show(0);
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_DELETING:
                if (mpPrompts) mpPrompts->Show(0);
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_SAVING:
                if (mpPrompts) mpPrompts->Show(0);
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_LOADING:
                if (mpPrompts) mpPrompts->Show(0);
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_QUERY_NAME:
                if (mpPrompts) mpPrompts->Show(PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK);
                Title->setString("Enter a name");
                mpNameControl->draw();
                break;
            case DISPLAYSTATUS_FAILED:
                if (mpPrompts) mpPrompts->Show(PROMPT_X_TO_ACCEPT);
                break;
            }
            break;
        case MEMCARDSTATUS_NONE: Title->setString("No card in slot 1"); break;
        case MEMCARDSTATUS_UNFORMATTED: mDisplayStatus = DISPLAYSTATUS_QUERY_FORMAT; break;
        case MEMCARDSTATUS_ERROR: Title->setString("Bad card in slot 1"); break;
        }
        break;
    }
    sprintf(text, "Blocks needed: %d", MMU_GetRequiredBlocks(mDesiredFileType));
    BlocksNeeded->setString(text);
    sprintf(text, "Blocks free: %d", mMemoryCardManager.NumFreeBlocks());
    BlocksFree->setString(text);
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
    if (mpBackground) mpBackground->draw(0, 0, 1);
}

/**
 * Get whether the player is done, or backed out with triangle.
 *
 * @return One of EMemResult.
 */
Sint32 MemoryCardScreen::IsDone()
{
    if (mDisplayStatus == DISPLAYSTATUS_QUERY_NAME || mDisplayStatus == DISPLAYSTATUS_QUERY_OVERWRITE || mDisplayStatus == DISPLAYSTATUS_QUERY_FORMAT ||
        mDisplayStatus == DISPLAYSTATUS_QUERY_DELETE)
        return MEMRESULT_NONE;

    if (Pad[0].Triangle.Triggered)
    {
        Pad[0].Triangle.Triggered = 0;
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

/** The career that is read from the card. */
static char *GMemoryCardLoadBuffer = 0;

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
    MMU_GetRequiredBlocks(FILETYPE_CAREER);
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
 * @param numPlayers  Number of players that were recorded.
 * @param displayPrompts  True to show what the buttons do.
 */
void MMU_InitSaveVideoScreen(EPausedStatus returnToState, EPausedStatus nextState, Sint32 numPlayers, Sint32 displayPrompts)
{
    EMemFileType type = numPlayers == 1 ? FILETYPE_1P_REPLAY : FILETYPE_2P_REPLAY;
    MMU_GetRequiredBlocks(type);
    GMemoryCardScreen = new MemoryCardScreen(type, displayPrompts, ACTIONTYPE_SAVE);
    SVideoHead *pHeader = (SVideoHead *)GVInfo1.pBlockStart;
    Video_SetHeader(pHeader, 0);
    GMemoryCardScreen->AddSaveBuffer(pHeader, VideoDataSize);
    printf("numFrames = %d\n", pHeader->NumFrames);
    pHeader = (SVideoHead *)GVInfo2.pBlockStart;
    if (pHeader)
    {
        printf("player 2 buffer exists\n");
        Video_SetHeader(pHeader, 1);
        GMemoryCardScreen->AddSaveBuffer(pHeader, VideoDataSize);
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
 */
void MMU_InitSaveParkScreen(void *pPark, Sint32 size, Sint32 displayPrompts)
{
    MMU_GetRequiredBlocks(FILETYPE_PARK);
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_PARK, displayPrompts, ACTIONTYPE_SAVE);
    GMemoryCardScreen->AddSaveBuffer(pPark, (size + CARD_TRANSFER_SIZE - 1) & ~(CARD_TRANSFER_SIZE - 1));
    BackStatus = STATUS_MEMCARDMENUS;
    DoneStatus = STATUS_ENDINGSCREEN;
}

/**
 * Open the screen that loads a career.
 */
void MMU_InitLoadCareerScreen(void)
{
    MMU_GetRequiredBlocks(FILETYPE_CAREER);
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_CAREER, true, ACTIONTYPE_LOAD);
    printf("non padded career size %d\n", sizeof(SCareer));
    printf("padded career size %d\n", CARD_CAREER_DATA_SIZE);
    GMemoryCardLoadBuffer = (char *)Mem_New(CARD_CAREER_DATA_SIZE, SMALLHEAP, 1);
    GMemoryCardScreen->AddSaveBuffer(GMemoryCardLoadBuffer, CARD_CAREER_DATA_SIZE);
}

/**
 * Open the screen that loads a park into the park editor.
 *
 * @param pBuffer  Receives the park.
 * @param dataSize  Size of a park in bytes.
 */
void MMU_InitLoadParkScreen(void *pBuffer, Sint32 dataSize)
{
    MMU_GetRequiredBlocks(FILETYPE_PARK);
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
    if (GMemoryCardLoadBuffer)
    {
        if (result == MEMRESULT_DONE)
        {
            Mem_Copy(&GCareer, GMemoryCardLoadBuffer, sizeof(SCareer));
        }
        Mem_Delete(GMemoryCardLoadBuffer);
        GMemoryCardLoadBuffer = 0;
    }
    MMU_CareerLoaded(&GCareer);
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
    printf("numFrames = %d\n", pHeader1->NumFrames);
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
    GVideoRestart.Skater = pHeader->Skater;
    GVideoRestart.Skater2 = pHeader->Skater2;
    GVideoRestart.Level = pHeader->Level;
    GVideoRestart.GGame = pHeader->GGame;
    GVInfo1.NumFrames = pHeader->NumFrames;
    for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
        GVInfo1.Highlights[i] = pHeader->Highlights[i];
    Mem_Delete(pHeader);
    return pHeader->NumSkaters;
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
