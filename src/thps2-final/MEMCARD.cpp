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

/** Start of the names of this game's files. */
#define PRODUCT_CODE "BASLUS-01066"

Sint32 MMU_AlreadySavedCareer = 0;
Sint32 MMU_UseQuickSave = 0;
Sint32 MMU_PostLoad = 1;
Sint32 MMU_DisableQuicksave = 0;
Sint32 MMU_UseQuickParkSave = 0;
Sint32 MMU_SavingParkState = PARK_SAVE_NONE;

char MMU_QuickSaveName[32];
char MMU_LastFileOpen[32];
char MMU_LastParkName[64];
char MMU_NameToSave[32];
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

/** Each of the two digits in a file name holds five bits: 0 to 9, then A to V. */
enum { SequenceDigitBits = 5, SequenceDigitCount = 1 << SequenceDigitBits, SequenceMask = SequenceDigitCount * SequenceDigitCount - 1 };

/** Letters in a file name for the kinds of files. */
enum { CareerLetter = 'G', ReplayLetter = 'V', ParkLetter = 'P' };

/** Index that stands for a file that is not on the card. */
enum { NoFile = -1 };

/**
 * Answers of Sony's card functions, which have no names for them: the function was
 * started, and for MemCardSync that none is running and that one is over.
 */
enum { CardStarted = 1, CardIdle = -1, CardDone = 1 };

/** The type of a file's header is this much more than the number of its pictures. */
enum { CardIconType = 0x10 };

/** Characters in the title of a file, each two bytes long. */
enum { CardTitleLength = 32 };

/** Codes in Shift JIS: the first byte of letters and digits, and of signs. */
enum {
    SJISLetter = 0x82,
    SJISSign = 0x81,
    /** Second byte of a letter or digit, less its ASCII code. */
    SJISLetterOffset = 0x1F,
    /** The mark for a long vowel, which stands in for the hyphen. */
    SJISLongVowelMark = 0x5B,
    SJISSpace = 0x40
};

/** Width that the name of a file gets in a message. */
enum { MaxNameWidth = 400 };

/** Size of the letters on the screen of the memory card. */
static const Sint32 MenuScale = SmallTextScale;

/** Frames a message is shown for before the card is used, and after it worked. */
static const Sint32 CardDelay = 3;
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
 * Find the file written last, by the sequence numbers in the names.
 *
 * @return Index of the file, or -1 without files.
 */
Sint32 MemoryCardManager::LatestFile()
{
    if (mFileCount <= 0) return NoFile;
    Sint32 highest = 0;
    Sint32 latest = 0;
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        Sint32 sequence = GetSequence(i);
        if (sequence > highest)
        {
            highest = sequence;
            latest = i;
        }
    }
    return latest;
}

/**
 * Read the sequence number in the name of a file. By mistake a digit from 0 to 9
 * counts ten more than it stands for, as the last test only knows the letters.
 *
 * @param index  File to look at.
 * @return The number.
 */
Sint32 MemoryCardManager::GetSequence(Sint32 index)
{
    char digits[3];
    char name[64];
    strcpy(name, mFileList[index].name);
    digits[0] = name[MEM_NAME_SEQUENCE];
    digits[1] = name[MEM_NAME_SEQUENCE + 1];
    digits[2] = 0;
    Sint32 sequence = 0;
    for (Sint32 i = 0; i < 2; i++)
    {
        sequence <<= SequenceDigitBits;
        if (digits[i] >= '0' && digits[i] <= '9') sequence += digits[i] - '0';
        if (digits[i] >= 'A' && digits[i] <= 'V')
            sequence += digits[i] - 'A' + 10;
        else
            sequence += 10;
    }
    return sequence;
}

/**
 * Write a sequence number as two digits in base 32.
 *
 * @param digits  Receives the digits, without a terminator.
 * @param sequence  Number to write.
 */
void MemoryCardManager::PutSequence(char *digits, Sint32 sequence)
{
    for (Sint32 i = 1; i >= 0; i--)
    {
        Sint32 digit = sequence & (SequenceDigitCount - 1);
        if (digit >= 0 && digit < 10)
            digit += '0';
        else if (digit >= 10 && digit < SequenceDigitCount)
            digit += 'A' - 10;
        else
            digit = 'A'; // Never needed.
        digits[i] = digit;
        sequence >>= SequenceDigitBits;
    }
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
 * Check whether another file has a name.
 *
 * @param name  Name to look for.
 * @param index  File that may have the name.
 * @return True when a different file has it.
 */
bool MemoryCardManager::NameExistsElsewhere(const char *name, Sint32 index)
{
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        if (i != index && strcmp(mFileName[i], name) == 0) return true;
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
 * Make a name for a new file: the product code, the four letters of MakeRandomId,
 * the kind of file, and a sequence number above that of the latest file.
 *
 * @param fileName  Receives the name.
 * @param type  Kind of file.
 * @param name  Name the player gave the file.
 */
void MemoryCardManager::GetUniqueFileName(char *fileName, EMemFileType type, const char *name)
{
    char id[5];
    MakeRandomId(name, id);
    sprintf(fileName, "%s%s", PRODUCT_CODE, id);
    switch (type)
    {
    case FILETYPE_CAREER: fileName[MEM_NAME_TYPE] = CareerLetter; break;
    case FILETYPE_1P_REPLAY: fileName[MEM_NAME_TYPE] = ReplayLetter; break;
    case FILETYPE_PARK: fileName[MEM_NAME_TYPE] = ParkLetter; break;
    }
    fileName[MEM_NAME_SEQUENCE] = 0;
    Sint32 length = strlen(fileName); // Not used.
    Sint32 latest = LatestFile();
    Sint32 sequence = 0;
    if (latest != NoFile) sequence = GetSequence(latest);
    do
    {
        sequence++;
        sequence &= SequenceMask;
        PutSequence(&fileName[MEM_NAME_SEQUENCE], sequence);
        fileName[MEM_NAME_END] = 0;
    } while (FileNameExists(fileName));
}

/**
 * Make four letters that tell files apart: the first letter of a name, two by
 * chance, and the last letter of the name. The two can also be one of the six
 * characters after Z.
 *
 * @param name  Name the player gave the file.
 * @param id  Receives the letters.
 */
void MemoryCardManager::MakeRandomId(const char *name, char *id)
{
    enum { LettersOfAlphabet = 'Z' - 'A' + 1 };
    Sint32 length = strlen(name);
    id[0] = name[0];
    id[1] = 'A' + (Camera_Rnd(LettersOfAlphabet) ^ (Vblanks & 15));
    id[2] = 'A' + (Camera_Rnd(LettersOfAlphabet) ^ ((Vblanks >> 3) & 15));
    id[3] = name[length - 1];
    id[4] = 0;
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
    case FILETYPE_CAREER: strcpy(pBuf, GameText.pCareerType); break;
    case FILETYPE_1P_REPLAY: strcpy(pBuf, GameText.pReplayType); break;
    case FILETYPE_PARK: strcpy(pBuf, GameText.pParkType); break;
    case FILETYPE_OTHER: strcpy(pBuf, GameText.pOtherType); break;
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
    Sint32 counts[16]; // Cleared, but not used.
    SCardHead head;
    char prefix[40];
    MemCardGetDirentry(0, "*", mFileList, &mFileCount, 0, MAX_BLOCKS);
    Sint32 used = 0;
    for (Sint32 i = 0; i < mFileCount; i++)
        used += mFileList[i].size;
    mFreeBlocks = MAX_BLOCKS - used / BLOCK_SIZE;
    Sint32 count = 0;
    for (Sint32 i = 0; i < 16; i++)
        counts[i] = 0;
    for (Sint32 i = 0; i < mFileCount; i++)
    {
        if ((fileType == FILETYPE_ANY || fileType == FILETYPE_CAREER) && strstr(mFileList[i].name, PRODUCT_CODE) && mFileList[i].name[MEM_NAME_TYPE] == CareerLetter)
        {
            mFileList[count] = mFileList[i];
            mFileType[count] = FILETYPE_CAREER;
            count++;
        }
        else if ((fileType == FILETYPE_ANY || fileType == FILETYPE_1P_REPLAY) && strstr(mFileList[i].name, PRODUCT_CODE) && mFileList[i].name[MEM_NAME_TYPE] == ReplayLetter)
        {
            mFileList[count] = mFileList[i];
            mFileType[count] = FILETYPE_1P_REPLAY;
            count++;
        }
        else if ((fileType == FILETYPE_ANY || fileType == FILETYPE_PARK) && strstr(mFileList[i].name, PRODUCT_CODE) && mFileList[i].name[MEM_NAME_TYPE] == ParkLetter)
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
        GetHeaderString(prefix, mFileType[i]);
        MMU_FromSJIS(head.Title + strlen(prefix) * 2, mFileName[i]);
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
 * title is added later.
 *
 * @param pHead  Header to fill in.
 * @param numBlocks  Blocks the file takes.
 * @param numIcons  Number of pictures the file's icon has.
 * @param pIcon1  First picture, used for the ones that are missing too.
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
            pHead->Icon[1][i] = pIcon1[i];
        if (numIcons >= 3)
            pHead->Icon[2][i] = pIcon3[i];
        else
            pHead->Icon[2][i] = pIcon1[i];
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
    char title[40];
    char prefix[40];
    SCardHead head;
    long command;
    long result;
    char *fileName;
    bool replaced;
    ClearSoftReboot();
    MMU_WaitForCard();
    Sint32 numBlocks = MMU_GetRequiredBlocks(fileType, ACTIONTYPE_SAVE);
    Sint32 size = 0;
    for (Sint32 i = 0; i < mNumSaveBuffers; i++)
        size += mDataSize[i];
    if (mFileCount != index)
    {
        fileName = mFileList[index].name;
        replaced = MemCardDeleteFile(0, fileName) == 0;
        if (!replaced) return false;
    }
    else
    {
        GetUniqueFileName(newName, fileType, userFriendlyName);
        fileName = newName;
        replaced = false;
    }
    if (replaced)
    {
        // The old name is used again, but numbered as the latest file.
        Sint32 latest = LatestFile();
        if (index != latest)
        {
            Sint32 sequence = GetSequence(latest);
            sequence++;
            sequence &= SequenceMask;
            PutSequence(&fileName[MEM_NAME_SEQUENCE], sequence);
        }
    }
    MMU_WaitForCard();
    if (MemCardCreateFile(0, fileName, numBlocks) != 0) return false;
    MMU_WaitForCard();
    GetHeaderString(prefix, fileType);
    sprintf(title, "%s%s", prefix, userFriendlyName);
    char *pHead = (char *)&head;
    for (Uint32 i = 0; i < sizeof(head); i++)
        pHead[i] = 0;
    switch (fileType)
    {
    case FILETYPE_CAREER: SetHeader(&head, numBlocks, 2, MemCardCareerIcon1, MemCardCareerIcon2, 0, MemCardCareerClut); break;
    case FILETYPE_1P_REPLAY: SetHeader(&head, numBlocks, 2, MemCardReplayIcon1, MemCardReplayIcon2, 0, MemCardReplayClut); break;
    case FILETYPE_PARK:
        SetHeader(&head, numBlocks, 2, MemCardParkIcon1, MemCardParkIcon2, 0, MemCardParkClut);
        strcpy(MMU_LastParkName, userFriendlyName);
        break;
    }
    MMU_ToSJIS(title, head.Title);
    // This loop does nothing. That it went through the reserved bytes is a best guess.
    for (Sint32 i = 0; i < SCardHead::ReservedBytes; i++)
        ;
    Sint32 written = MemCardWriteFile(0, fileName, (unsigned long *)&head, 0, sizeof(head));
    Sint32 offset = sizeof(head);
    if (written != CardStarted) return false;
    MMU_WaitForCard();
    for (Sint32 i = 0; i < mNumSaveBuffers; i++)
    {
        if (MemCardWriteFile(0, fileName, (unsigned long *)mpBuffer[i], offset, mDataSize[i]) != CardStarted)
        {
            mNumSaveBuffers = 0;
            return false;
        }
        MemCardSync(0, &command, &result);
        offset += mDataSize[i];
    }
    if (!MMU_DisableQuicksave && fileType == FILETYPE_CAREER)
    {
        MMU_AlreadySavedCareer = 1;
        MMU_UseQuickSave = 1;
        strcpy(MMU_QuickSaveName, fileName);
    }
    if (fileType == FILETYPE_PARK)
    {
        MMU_UseQuickParkSave = 1;
        strcpy(MMU_QuickParkSaveName, fileName);
    }
    return result == McErrNone;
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
        MemCardSync(0, &command, &result);
        offset += size;
    }
    if (!MMU_DisableQuicksave && fileType == FILETYPE_CAREER)
    {
        MMU_UseQuickSave = 1;
        strcpy(MMU_QuickSaveName, mFileList[index].name);
    }
    if (fileType == FILETYPE_PARK)
    {
        MMU_UseQuickParkSave = 1;
        strcpy(MMU_QuickParkSaveName, mFileList[index].name);
        strcpy(MMU_LastParkName, mFileName[index]);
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
    mFont1.Shadow = true;
    mFont1.SpaceX = 1;
    mFont1.SpaceY = 1;
    mFont1.ShadowDx = 1;
    mFont1.ShadowDy = 1;
    mFont1.Scale = NormalTextScale;
    mpPromptElement[0] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont1, 53, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[0]);
    mpPromptElement[1] = new PromptScreenElement("s2prmpt3.bmp", GameText.pPromptDelete, &mFont1, 159, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[1]);
    mpPromptElement[2] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont1, 273, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPromptElement[2]);
    mpPromptElement[3] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont1, 388, PromptY, StartAtHome, HiddenPromptY);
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
 * @param show  False to hide the whole row at once.
 * @param prompts  EMemPrompt bits of the prompts to show.
 */
void MemoryCardScreenPrompts::Show(bool show, Uint32 prompts)
{
    for (Sint32 i = 0; i < 4; i++)
    {
        mpPromptElement[i]->mHide = !show;
        mpPromptElement[i]->mHomeY = HiddenPromptY;
    }
    if (prompts & PROMPT_UPDOWN_TO_SELECT) mpPromptElement[0]->mHomeY = PromptY;
    if (prompts & PROMPT_SQ_TO_DEL) mpPromptElement[1]->mHomeY = PromptY;
    if (prompts & PROMPT_X_TO_ACCEPT) mpPromptElement[2]->mHomeY = PromptY;
    if (prompts & PROMPT_TRI_TO_BACK) mpPromptElement[3]->mHomeY = PromptY;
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
    PromptMask = 0;
    mFont1 = *FontManager::GetFont("s2tricks.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 2;
    mFont1.SpaceY = 2;
    mFont1.Scale = MenuScale;

    TextScreenElement *text = new TextScreenElement("BANNER", &mFont1, 256, 50, StartAtHome, StartAtHome);
    addItem(text);
    Title = text;
    text = new TextScreenElement("blocks needed message", &mFont1, 256, 190, StartAtHome, StartAtHome);
    addItem(text);
    BlocksNeeded = text;
    text = new TextScreenElement("blocks free message", &mFont1, 256, 202, StartAtHome, StartAtHome);
    addItem(text);
    BlocksFree = text;
    mpPrompts = 0;
    DeleteText = 0;
    if (displayPrompts)
    {
        mpPrompts = new MemoryCardScreenPrompts;
        addItem(mpPrompts);
        mpPrompts->Show(true, 0);
    }
    else
    {
        text = new TextScreenElement(GameText.pPressSquareToDelete, &mFont1, 256, 176, StartAtHome, StartAtHome);
        addItem(text);
        DeleteText = text;
    }
    mMenu = 0;

    mProps = new TextMenuProperties;
    mProps->TheFont = *FontManager::GetFont("s2tricks.fnt");
    mProps->TheFont.JustX = JUST_CENTER;
    mProps->TheFont.JustY = JUST_BASELINE;
    mProps->TheFont.SpaceX = 2;
    mProps->TheFont.SpaceY = 2;
    mProps->TheFont.Shadow = false;
    mProps->TheFont.setRGB(128, 128, 128);
    mProps->TheFont.Scale = MenuScale;
    mProps->BigScale = MenuScale;
    mProps->NormalScale = MenuScale;

    mGreyProps = new TextMenuProperties;
    mGreyProps->TheFont = mProps->TheFont;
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
    char header[40];
    mMemoryCardManager.GetHeaderString(header, fileType);
    Sint32 maxLength = CardTitleLength - strlen(header);
    mpNameControl = new NameControl(&mFont1, maxLength, 256, 80, 256, 150, 1, true, true, false, displayPrompts != 0);
    mpNameControl->SetHelpText(GameText.pEnterName, 256, 60);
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
    Sint32 height = 116;
    if (!mpPrompts) height = 102;
    mMenu = new ScrollingMenu2(16, 57, 496, height, JUST_LEFT, 4, 2, false);
    Sint32 numFiles = mMemoryCardManager.GetNumFiles();
    Sint32 numItems = 0;
    char type[32];
    char size[32];
    char name[128];
    for (Sint32 i = 0; i < numFiles; i++)
    {
        Sint32 blocks;
        mMemoryCardManager.GetFileDesc(i, type, &blocks);
        sprintf(size, "%d blk%s", blocks, blocks == 1 ? "" : "s");
        strcpy(name, mMemoryCardManager.UserFriendlyFileName(i));
        mProps->TheFont.getTruncatedString(name, 276);
        if (mMemoryCardManager.GetFileType(i) == mDesiredFileType)
            mItem[i] = new ColumnTextMenuItem(i, name, *mProps, 3, 0, 0);
        else
            mItem[i] = new ColumnTextMenuItem(i, name, *mGreyProps, 3, 0, 0);
        ((ColumnTextMenuItem *)mItem[i])->setText(type, 1, 286, 0);
        numItems++;
        ((ColumnTextMenuItem *)mItem[i])->setText(size, 2, 398, 0);
        mMenu->addItem(mItem[i]);
    }
    if (mActionType == ACTIONTYPE_SAVE)
    {
        Sint32 freeBlocks = mMemoryCardManager.NumFreeBlocks();
        if (freeBlocks >= MMU_GetRequiredBlocks(mDesiredFileType, ACTIONTYPE_SAVE))
        {
            sprintf(name, "           --%s--", GameText.pEmptySlot);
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
    bool showsResult = false;
    if (mDisplayStatus == DISPLAYSTATUS_FAILED || mDisplayStatus == DISPLAYSTATUS_SAVED) showsResult = true;
    if (mExitFlag != MEMRESULT_NONE)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }
    EMemScreenStatus oldStatus = mScreenStatus;
    if (!showsResult) mMemoryCardManager.UpdateScreenStatus(&mScreenStatus);
    if (mScreenStatus != SCREENSTATUS_PROCESSING)
    {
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
                            pUse = &MMU_UseQuickParkSave;
                            pName = MMU_QuickParkSaveName;
                        }
                        else if (mDesiredFileType == FILETYPE_CAREER && MMU_UseQuickSave)
                        {
                            pName = MMU_QuickSaveName;
                            pUse = &MMU_UseQuickSave;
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
                            strcpy(MMU_NameToSave, mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                            mDisplayStatus = DISPLAYSTATUS_SAVING;
                            mDrawDelay = CardDelay;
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
        if (mMemoryCardManager.GetCardStatus() == MEMCARDSTATUS_OK)
        {
            Title->mHide = false;
            switch (mDisplayStatus)
            {
            case DISPLAYSTATUS_FILELIST: UpdateFileSelect(); break;
            case DISPLAYSTATUS_FULLCARD: break;
            case DISPLAYSTATUS_QUERY_FORMAT:
            {
                Title->mHide = true;
                Sint32 answer = Question->processPress(Menu_GetPress(GActivePlayer, false), BothPads);
                Question->update();
                if (answer == DIALOG_YES)
                {
                    mDisplayStatus = DISPLAYSTATUS_FORMATTING;
                    mDrawDelay = CardDelay;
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
                Sint32 answer = Question->processPress(Menu_GetPress(GActivePlayer, false), BothPads);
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
                Sint32 answer = Question->processPress(Menu_GetPress(GActivePlayer, false), BothPads);
                Question->update();
                if (answer == DIALOG_YES)
                    mDisplayStatus = DISPLAYSTATUS_DELETING;
                else if (answer == DIALOG_NO)
                    mDisplayStatus = DISPLAYSTATUS_FILELIST;
                break;
            }
            case DISPLAYSTATUS_QUERY_NAME:
            {
                Sint32 answer = mpNameControl->processPress(Menu_GetPress(GActivePlayer, false));
                if (answer == DIALOG_YES)
                {
                    if (mMemoryCardManager.NameExistsElsewhere(mpNameControl->GetName(), mMenu->getHighlighted()))
                    {
                        mDisplayStatus = DISPLAYSTATUS_NAME_EXISTS;
                    }
                    else
                    {
                        mDisplayStatus = DISPLAYSTATUS_SAVING;
                        mDrawDelay = CardDelay;
                        strcpy(MMU_NameToSave, mpNameControl->GetName());
                        Title->mHide = false;
                    }
                }
                else if (answer == DIALOG_NO)
                {
                    mDisplayStatus = DISPLAYSTATUS_FILELIST;
                }
                break;
            }
            case DISPLAYSTATUS_FORMATTED:
                if (Pad[GActivePlayer].X.Triggered)
                {
                    SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                    Pad[GActivePlayer].X.Triggered = 0;
                    mScreenStatus = SCREENSTATUS_PROCESSING;
                }
                break;
            case DISPLAYSTATUS_FAILED:
                if (Pad[GActivePlayer].X.Triggered)
                {
                    SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                    Pad[GActivePlayer].X.Triggered = 0;
                    mExitFlag = MEMRESULT_BACK;
                }
                break;
            case DISPLAYSTATUS_NAME_EXISTS:
                if (Pad[GActivePlayer].X.Triggered)
                {
                    SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                    Pad[GActivePlayer].X.Triggered = 0;
                    mDisplayStatus = DISPLAYSTATUS_QUERY_NAME;
                }
                break;
            case DISPLAYSTATUS_SAVED:
                mTimeout--;
                if (mTimeout < 0) mExitFlag = MEMRESULT_DONE;
                if (Pad[GActivePlayer].X.Triggered)
                {
                    SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                    Pad[GActivePlayer].X.Triggered = 0;
                    mExitFlag = MEMRESULT_DONE;
                }
                break;
            case DISPLAYSTATUS_DELETED:
                mTimeout--;
                if (mTimeout < 0 || Pad[GActivePlayer].X.Triggered)
                {
                    if (Pad[GActivePlayer].X.Triggered) SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                    Pad[GActivePlayer].X.Triggered = 0;
                    MemCardAccept(0);
                    mScreenStatus = SCREENSTATUS_PROCESSING;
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
                        mDisplayStatus = DISPLAYSTATUS_FORMATTED;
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
                        char text[128];
                        char name[128];
                        sprintf(name, mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                        mFont1.getTruncatedString(name, MaxNameWidth);
                        sprintf(text, GameText.pFileDeleted, name);
                        mDisplayStatus = DISPLAYSTATUS_DELETED;
                        Message->setText(text);
                        mTimeout = MessageFrames;
                    }
                }
                break;
            case DISPLAYSTATUS_NOFILES: break;
            }
        }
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
    Sint32 press = Menu_GetPress(GActivePlayer, false);
    mMenu->processPress(press);
    mMenu->update();
    if (press == PressUp || press == PressDown) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
    switch (mActionType)
    {
    case ACTIONTYPE_SAVE:
        if (Pad[GActivePlayer].X.Triggered)
        {
            Pad[GActivePlayer].X.Triggered = 0;
            Sint32 sound;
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
                sound = SND_BOX_ACCEPT;
            }
            else
            {
                EMemFileType type = mMemoryCardManager.GetFileType(index);
                sound = SND_BOX_REFUSE;
                if (type == mDesiredFileType)
                {
                    Question->setDefault(false);
                    mDisplayStatus = DISPLAYSTATUS_QUERY_OVERWRITE;
                    mpNameControl->SetDefaultName(mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                    sound = SND_BOX_ACCEPT;
                }
            }
            SFX_PlayX(sound, NormalSoundVolume, 0);
        }
        if (Pad[GActivePlayer].Square.Triggered)
        {
            Pad[GActivePlayer].Square.Triggered = 0;
            Sint32 index = mMenu->getHighlighted();
            if (index == mMemoryCardManager.GetNumFiles())
            {
                SFX_PlayX(SND_BOX_REFUSE, NormalSoundVolume, 0);
            }
            else
            {
                SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                Question->setDefault(false);
                mDisplayStatus = DISPLAYSTATUS_QUERY_DELETE;
            }
        }
        break;
    case ACTIONTYPE_LOAD:
        if (Pad[GActivePlayer].X.Triggered)
        {
            SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
            Pad[GActivePlayer].X.Triggered = 0;
            if (mMemoryCardManager.GetFileType(mMenu->getHighlighted()) == mDesiredFileType)
            {
                mDisplayStatus = DISPLAYSTATUS_LOADING;
                mDrawDelay = CardDelay;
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
    if (mActionType == ACTIONTYPE_SAVE)
    {
        BlocksNeeded->mHide = false;
        BlocksFree->mHide = false;
        if (DeleteText) DeleteText->mHide = false;
        Title->setString(GameText.pSelectFileToSave);
    }
    else
    {
        Title->setString(GameText.pSelectFileToLoad);
    }
}

/**
 * Draw what belongs to the current step, and choose the texts and prompts to show
 * with it.
 */
void MemoryCardScreen::Draw()
{
    char text[128];
    char question[128];
    char name[128];
    char message[128];

    Title->mHide = true;
    BlocksNeeded->mHide = true;
    BlocksFree->mHide = true;
    if (DeleteText) DeleteText->mHide = true;
    PromptMask = 0;
    switch (mScreenStatus)
    {
    case SCREENSTATUS_PROCESSING:
        Message->setText(GameText.pCheckingCard);
        Message->draw();
        PromptMask |= PROMPT_TRI_TO_BACK;
        break;
    case SCREENSTATUS_IDLE:
        switch (mMemoryCardManager.GetCardStatus())
        {
        case MEMCARDSTATUS_OK:
            switch (mDisplayStatus)
            {
            case DISPLAYSTATUS_FILELIST:
                PromptMask = PROMPT_UPDOWN_TO_SELECT | PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK;
                if (mActionType == ACTIONTYPE_SAVE)
                {
                    PromptMask |= PROMPT_SQ_TO_DEL;
                    if (DeleteText) DeleteText->mHide = false;
                }
                DrawFileSelect();
                break;
            case DISPLAYSTATUS_FULLCARD:
            {
                Sint32 required = MMU_GetRequiredBlocks(mDesiredFileType, ACTIONTYPE_SAVE);
                Sint32 missing = required - mMemoryCardManager.NumFreeBlocks();
                sprintf(text, GameText.pInsufficientFreeBlocks, required, required != 1 ? "s" : "", missing, missing != 1 ? "s" : "");
                Message->setText(text);
                Message->draw();
                PromptMask |= PROMPT_TRI_TO_BACK;
                break;
            }
            case DISPLAYSTATUS_NOFILES:
                switch (mDesiredFileType)
                {
                case FILETYPE_PARK: sprintf(text, GameText.pCardHasNoFiles, "PARK"); break;
                case FILETYPE_CAREER: sprintf(text, GameText.pCardHasNoFiles, "CAREER"); break;
                case FILETYPE_1P_REPLAY: sprintf(text, GameText.pCardHasNoFiles, "REPLAY"); break;
                }
                Message->setText(text);
                Message->draw();
                PromptMask |= PROMPT_TRI_TO_BACK;
                break;
            case DISPLAYSTATUS_SAVING:
                sprintf(text, GameText.pSaving, MMU_NameToSave);
                Message->setText(text);
                Message->draw();
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_LOADING:
                sprintf(text, GameText.pLoadingCareerFile, mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                Message->setText(text);
                Message->draw();
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_FORMATTING:
                Message->setText(GameText.pFormatting);
                Message->draw();
                if (mDrawDelay > 0) mDrawDelay--;
                break;
            case DISPLAYSTATUS_QUERY_OVERWRITE:
            case DISPLAYSTATUS_QUERY_DELETE:
                sprintf(text, mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                mFont1.getTruncatedString(text, MaxNameWidth);
                if (mDisplayStatus == DISPLAYSTATUS_QUERY_OVERWRITE)
                    sprintf(question, GameText.pWantToOverwrite, text);
                else
                    sprintf(question, GameText.pWantToDelete, text);
                Question->setText(question);
                Question->draw();
                PromptMask |= PROMPT_UPDOWN_TO_SELECT | PROMPT_X_TO_ACCEPT;
                break;
            case DISPLAYSTATUS_QUERY_FORMAT:
                Question->setText(GameText.pWantToFormat);
                Question->draw();
                PromptMask |= PROMPT_UPDOWN_TO_SELECT | PROMPT_X_TO_ACCEPT;
                break;
            case DISPLAYSTATUS_QUERY_NAME:
                mpNameControl->draw(0, 0);
                if (Status == STATUS_MEMCARDMENUS) PromptMask |= PROMPT_X_TO_ACCEPT | PROMPT_TRI_TO_BACK;
                break;
            case DISPLAYSTATUS_NAME_EXISTS:
                sprintf(name, GameText.pFileAlreadyExists, mpNameControl->GetName());
                Message->setText(name);
                Message->draw();
                PromptMask |= PROMPT_X_TO_ACCEPT;
                break;
            case DISPLAYSTATUS_SAVED:
            case DISPLAYSTATUS_FORMATTED:
            case DISPLAYSTATUS_FAILED:
            case DISPLAYSTATUS_DELETED:
                Message->draw();
                PromptMask |= PROMPT_X_TO_ACCEPT;
                break;
            case DISPLAYSTATUS_DELETING:
                sprintf(name, mMemoryCardManager.UserFriendlyFileName(mMenu->getHighlighted()));
                mFont1.getTruncatedString(name, MaxNameWidth);
                sprintf(message, GameText.pDeletingFile, name);
                // By mistake the message is not drawn.
                Message->setText(message);
                break;
            }
            break;
        case MEMCARDSTATUS_NONE:
            Message->setText(GameText.pCardNotInserted);
            Message->draw();
            PromptMask |= PROMPT_TRI_TO_BACK;
            break;
        case MEMCARDSTATUS_UNFORMATTED:
            if (mActionType == ACTIONTYPE_SAVE)
            {
                // The next check finds the card in order, and update() then asks the question.
                mDisplayStatus = DISPLAYSTATUS_QUERY_FORMAT;
            }
            else
            {
                mDisplayStatus = DISPLAYSTATUS_FAILED;
                Message->setText(GameText.pCardUnformatted);
                Message->draw();
                PromptMask |= PROMPT_TRI_TO_BACK;
            }
            break;
        case MEMCARDSTATUS_ERROR:
            Message->setText(GameText.pBadCard);
            Message->draw();
            PromptMask |= PROMPT_TRI_TO_BACK;
            break;
        }
        break;
    }
    if (mpPrompts) mpPrompts->Show(PromptMask != 0, PromptMask);
    if (mActionType == ACTIONTYPE_SAVE)
    {
        sprintf(text, "%s: %d", GameText.pBlocksNeeded, MMU_GetRequiredBlocks(mDesiredFileType, ACTIONTYPE_SAVE));
        BlocksNeeded->setString(text);
        sprintf(text, "%s: %d", GameText.pBlocksFree, mMemoryCardManager.NumFreeBlocks());
        BlocksFree->setString(text);
    }
}

/**
 * Get whether the screen can be left, for a prompt outside it.
 */
Uint32 MemoryCardScreen::ShowsBackPrompt()
{
    return (PromptMask & PROMPT_TRI_TO_BACK) != 0;
}

/**
 * Get whether something can be accepted, for a prompt outside the screen.
 */
Uint32 MemoryCardScreen::ShowsAcceptPrompt()
{
    return (PromptMask & PROMPT_X_TO_ACCEPT) != 0;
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
        Pad[GActivePlayer].Triangle.Triggered)
    {
        SFX_PlayX(SND_BOX_BACK, NormalSoundVolume, 0);
        Pad[GActivePlayer].Triangle.Triggered = 0;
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
 * Stop the memory card library.
 */
void MMU_Uninit(void)
{
    MemCardStop();
    MemCardEnd();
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
    MMU_GetRequiredBlocks(FILETYPE_1P_REPLAY, ACTIONTYPE_SAVE);
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_1P_REPLAY, displayPrompts, ACTIONTYPE_SAVE);
    SVideoHead *pHeader = Card_VideoHeader(GVInfo1.pBlockStart);
    Video_SetHeader(pHeader, 0);
    GMemoryCardScreen->AddSaveBuffer(pHeader, VideoDataSize);
    pHeader = Card_VideoHeader(GVInfo2.pBlockStart);
    if (pHeader)
    {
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
 * @param postLoad  True to put the career to use at once.
 * @param disableQuickSave  True not to make this the file quick saves write to.
 */
void MMU_InitLoadCareerScreen(bool displayPrompts, bool postLoad, bool disableQuickSave)
{
    MMU_PostLoad = postLoad;
    MMU_DisableQuicksave = disableQuickSave;
    MMU_GetRequiredBlocks(FILETYPE_CAREER, ACTIONTYPE_LOAD);
    GMemoryCardScreen = new MemoryCardScreen(FILETYPE_CAREER, displayPrompts, ACTIONTYPE_LOAD);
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

/** Return whether a memory card screen is open. */
bool MMU_IngameScreenExists(void)
{
    return GMemoryCardScreen != 0;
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
 * Get whether to show that triangle goes back.
 */
Uint32 MMU_ShowBackPrompt(void)
{
    return GMemoryCardScreen->ShowsBackPrompt();
}

/**
 * Get whether to show that X accepts.
 */
Uint32 MMU_ShowAcceptPrompt(void)
{
    return GMemoryCardScreen->ShowsAcceptPrompt();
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
            // This loop does nothing. That it went through the highlights is a best guess.
            for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                ;
        }
        Mem_Delete(GMemoryCardReplayBuffer);
        GMemoryCardReplayBuffer = 0;
    }
    MMU_CareerLoaded(&GCareer);
    MMU_PostLoad = true;
    MMU_DisableQuicksave = false;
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
    SVideoHead *pHeader1 = Card_VideoHeader(GVInfo1.pBlockStart);
    Video_SetHeader(pHeader1, 0);
    SVideoHead *pHeader2 = Card_VideoHeader(GVInfo2.pBlockStart);
    if (pHeader2) Video_SetHeader(pHeader2, 1);
    PCinit();
    Uint16 file = PCcreat(save_file, 0);
    PClseek(file, 0, 0);
    PCwrite(file, (char *)pHeader1, VideoDataSize);
    if (pHeader2) PCwrite(file, (char *)pHeader2, VideoDataSize);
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
    long started = MemCardReadFile(0, fileName, pReplay1, sizeof(SCardHead), VideoStreamWords * sizeof(unsigned long));
    if (started != CardStarted) return false;
    MemCardSync(0, &command, &result);
    if (command != McFuncReadFile) return false;
    if (result != McErrNone) return false;
    if (pReplay2)
    {
        started = MemCardReadFile(0, fileName, pReplay2, VideoStreamWords * sizeof(unsigned long), VideoDataSize);
        if (started != CardStarted) return false;
        MemCardSync(0, &command, &result);
        if (command != McFuncReadFile) return false;
        if (result != McErrNone) return false;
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

/**
 * Get the words that start the titles of one kind of file.
 *
 * @param pString  Receives the words.
 * @param type  Kind of file.
 */
void MemoryCardManager::GetHeaderString(char *pString, EMemFileType type)
{
    switch (type)
    {
    case FILETYPE_PARK: strcpy(pString, GameText.pParkFilePrefix); break;
    case FILETYPE_CAREER: strcpy(pString, GameText.pCareerFilePrefix); break;
    case FILETYPE_1P_REPLAY: strcpy(pString, GameText.pReplayFilePrefix); break;
    }
}

/**
 * Turn a title in double-width characters into plain text. Every sign becomes a
 * space, so that a name loses its hyphens: a mistake. At any other character the
 * text stops, without a terminator.
 *
 * @param pSJIS  Title, in Shift JIS.
 * @param pText  Receives the text.
 */
void MMU_FromSJIS(const char *pSJIS, char *pText)
{
    for (Sint32 i = 0; i < CardTitleLength; i++)
    {
        if (*pSJIS == 0)
        {
            *pText = 0;
            return;
        }
        if (*pSJIS == SJISLetter)
        {
            *pText++ = pSJIS[1] - SJISLetterOffset;
            pSJIS += 2;
        }
        else if (*pSJIS == SJISSign)
        {
            *pText++ = ' ';
            pSJIS += 2;
        }
    }
}

/**
 * Turn text into the double-width characters a title needs. Characters other
 * than capitals, digits, hyphens and spaces are left out.
 *
 * @param pText  Text to turn, at most 32 characters.
 * @param pSJIS  Receives the title, in Shift JIS.
 */
void MMU_ToSJIS(const char *pText, char *pSJIS)
{
    for (Sint32 i = 0; i < CardTitleLength; i++)
    {
        if (pText[i] == 0)
        {
            *pSJIS = 0;
            return;
        }
        if ((pText[i] >= 'A' && pText[i] <= 'Z') || (pText[i] >= '0' && pText[i] <= '9'))
        {
            *pSJIS++ = SJISLetter;
            *pSJIS++ = pText[i] + SJISLetterOffset;
        }
        else if (pText[i] == '-')
        {
            *pSJIS++ = SJISSign;
            *pSJIS++ = SJISLongVowelMark;
        }
        else if (pText[i] == ' ')
        {
            *pSJIS++ = SJISSign;
            *pSJIS++ = SJISSpace;
        }
    }
}
