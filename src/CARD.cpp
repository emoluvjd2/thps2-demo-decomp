// Memory-card save, replay, directory, and event handling.

#include "CARD.h"
#include "CARDSTATUS.h"
#include "FRONT.h"
#include "VIDEO.h"
#include "SVIDEOINFO.h"
#include "MAIN.h"
#include "CAREERLOADSTATE.h"
#include "SAVEACTION.h"
#include "VIDEOINFO.h"
#include <LIBAPI.H>
#include <SYS/FILE.H>
#include <LIBSN.H>
#include "FILEIO.h"
#include "MEM.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBETC.H>
#include <STDIO.H>
#include <STRINGS.H>

/** Stages of the asynchronous card-status state machine. */
enum ECardStatusMode
{
    CARD_STATUS_BEGIN_INFO = 0,
    CARD_STATUS_WAIT_INFO = 1,
    CARD_STATUS_BEGIN_LOAD = 2,
    CARD_STATUS_WAIT_LOAD = 3,
    CARD_STATUS_FINISH = 4,
};

/** Results returned by the software and hardware event polls. */
enum ECardEventResult
{
    CARD_EVENT_PENDING = 0,
    CARD_EVENT_COMPLETE = 1,
    CARD_EVENT_ERROR = 2,
    CARD_EVENT_TIMED_OUT = 3,
    CARD_EVENT_NEW = 4,
};

// The demo reserves just 128 bytes per replay. Keep these byte counts signed
// because subtracting the 640-byte header leaves a payload size of -512.
static const int CARD_REPLAY_STREAM_SIZE = VideoStreamWords * sizeof(unsigned long);
static const int CARD_REPLAY_DATA_SIZE = CARD_REPLAY_STREAM_SIZE - CARD_HEADER_SIZE;

/** Local replay, directory and event handling constants. */
enum ECardFileConstants
{
    CARD_WRITE_ATTEMPTS = 16,
    CARD_HEADER_READ_ATTEMPTS = 8,
    CARD_EVENT_TIMEOUT = 120,
    CARD_BLOCK_SIZE = 8192,
    CARD_CREATE_BLOCK_SHIFT = 16,
    CARD_CHANNEL_STRIDE = 16,
    CARD_HEADER_TYPE = 17,
    CARD_BAD_HEADER_MAGIC = 0x6666,
};

// Globals
int Card_Init_Called = 0;
int CardStatus = CARD_STATUS_PENDING;
int CardLoadFlag = 0;

// Card state without initialisers; in small data it follows the path,
// wildcard and device-name literals of Card_ReadFileHeader,
// Card_GetDirAndFreeBlocks and Card_FormatCard.
int CardStatusTemp;
int CardStatusMode;
int TimeStamp;
unsigned long ev0;
unsigned long ev1;
unsigned long ev2;
unsigned long ev3;
unsigned long ev10;
unsigned long ev11;
unsigned long ev12;
unsigned long ev13;
int EVENT_TIME_OUT;
long FILE_DSCRPTR;

// Constants
/** Shift-JIS title stored in career-save headers. */
static const char CARD_GTITLE[CARD_TITLE_PREFIX_SIZE] = {
        0x82, 0x73, 0x82, 0x67, 0x82, 0x6F, 0x82, 0x72,
        0x81, 0x40, 0x82, 0x62, 0x82, 0x60, 0x82, 0x71,
        0x82, 0x64, 0x82, 0x64, 0x82, 0x71, 0x81, 0x40,
        0x81, 0x5B, 0x81, 0x40,
};

/** Shift-JIS title stored in replay-save headers. */
static const char CARD_VTITLE[CARD_TITLE_PREFIX_SIZE] = {
        0x82, 0x73, 0x82, 0x67, 0x82, 0x6F, 0x82, 0x72,
        0x81, 0x40, 0x82, 0x71, 0x82, 0x64, 0x82, 0x6F,
        0x82, 0x6B, 0x82, 0x60, 0x82, 0x78, 0x81, 0x40,
        0x81, 0x5B, 0x81, 0x40,
};

/** 16-color CLUT for the replay memory-card icon. */
static const char Tape01IconPalette[SCardHead::IconPaletteBytes] = {
        0xFA, 0x5E, 0x74, 0x35, 0x7B, 0x6F, 0x30, 0x4E,
        0x72, 0x56, 0x16, 0x73, 0xF5, 0x6E, 0xE6, 0x1C,
        0x6A, 0x2D, 0x07, 0x25, 0xEE, 0x41, 0xAC, 0x39,
        0x41, 0x08, 0x84, 0x10, 0xFF, 0x7F, 0xF6, 0x62,
};

/** 16x16 four-bit replay memory-card icon pixels. */
static const char Tape01IconTexture[SCardHead::IconFrameBytes] = {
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
        0x55, 0x55, 0xD4, 0x53, 0x55, 0x55, 0x55, 0x55,
};

/** 16-color CLUT for the career memory-card icon. */
static const char Tony01IconPalette[SCardHead::IconPaletteBytes] = {
        0x83, 0x18, 0x2F, 0x5E, 0x91, 0x66, 0x8B, 0x35,
        0xCD, 0x41, 0x07, 0x25, 0x32, 0x42, 0x99, 0x1E,
        0x36, 0x1A, 0xDC, 0x26, 0xBA, 0x26, 0x56, 0x26,
        0x1D, 0x33, 0xB9, 0x32, 0xFF, 0x7F, 0xDE, 0x7B,
};

/** 16x16 four-bit career memory-card icon pixels. */
static const char Tony01IconTexture[SCardHead::IconFrameBytes] = {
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
        0x87, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88,
};

// Globals
/** Both save types replace the final xx with a two-character checksum. */
char CARD_FNAME[] = "bu00:BASLUS-00860THPSGxx";
char CARD_VNAME[] = "bu00:BASLUS-00860THPSVxx";

/** Directory names omit the device prefix. Comparison skips the checksum. */
enum ECardFileName
{
    CARD_FILENAME_COMPARE_OFFSET = sizeof("bu00:") - 1,
    CARD_FILENAME_CHECKSUM_INDEX = sizeof(CARD_FNAME) - sizeof("xx"),
    CARD_DIRECTORY_CHECKSUM_INDEX =
        CARD_FILENAME_CHECKSUM_INDEX - CARD_FILENAME_COMPARE_OFFSET,
    CARD_FILENAME_COMPARE_LENGTH = CARD_DIRECTORY_CHECKSUM_INDEX,
};

/** Per-directory-entry file classification and raw card directory records. */
EFileType FileType[CARD_DIRECTORY_ENTRIES] = {THPS_SAVE_FILE};
DIRENTRY SLOT_DIR[CARD_DIRECTORY_ENTRIES] = {{{0}}};

// Functions

// Forward declarations of routines defined after their first call.
void _clear_event(void);
void Card_GetNextTimeStamp(void);

/**
 * Copy a directory entry's two-character suffix into both save-file names.
 *
 * @param pPName Memory-card directory name containing the selected suffix.
 */
void Card_SetSelectedFile(char *pPName)
{
    CARD_FNAME[CARD_FILENAME_CHECKSUM_INDEX] =
        pPName[CARD_DIRECTORY_CHECKSUM_INDEX];
    CARD_FNAME[CARD_FILENAME_CHECKSUM_INDEX + 1] =
        pPName[CARD_DIRECTORY_CHECKSUM_INDEX + 1];
    CARD_VNAME[CARD_FILENAME_CHECKSUM_INDEX] =
        pPName[CARD_DIRECTORY_CHECKSUM_INDEX];
    CARD_VNAME[CARD_FILENAME_CHECKSUM_INDEX + 1] =
        pPName[CARD_DIRECTORY_CHECKSUM_INDEX + 1];
}

/**
 * Encode a Shift-JIS title checksum as the file name's two-character suffix.
 *
 * Each pair contributes its second byte. The low ten bits become
 * two five-bit digits, each encoded using A-Z followed by 0-5.
 *
 * @param SJISName Little-endian Shift-JIS pairs ending in a zero pair.
 * @param FName Destination for the two encoded characters.
 */
void SetSJISChecksum(char *SJISName, char *FName)
{
    const unsigned short *p =
        reinterpret_cast<const unsigned short *>(SJISName);
    unsigned short val = 0;
    unsigned short val2;

    while (*p != 0)
    {
        val = ((val << 2) + (val >> 10)) ^ (*p++ >> 8);
    }

    enum {
        DigitBits = 5,
        DigitMask = (1 << DigitBits) - 1,
        SuffixMask = (1 << (DigitBits * 2)) - 1,
        Letters = 'Z' - 'A' + 1
    };
    // Split the running checksum into the high (val) and low (val2) digits.
    val &= SuffixMask;
    val2 = val & DigitMask;
    val >>= DigitBits;
    FName[0] = val < Letters ? 'A' + val : '0' + (val - Letters);
    FName[1] = val2 < Letters ? 'A' + val2 : '0' + (val2 - Letters);
}

/**
 * Calculate the signed 16-bit checksum used by career and replay payloads.
 *
 * @param pDataBuf Bytes to checksum.
 * @param DataSize Number of bytes to consume.
 * @return The sum of each byte plus one, truncated to 16 bits.
 */
short CalcChecksum(unsigned long *pDataBuf, unsigned long DataSize)
{
    short Checksum = 0;
    int i;
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(pDataBuf);

    for (i = 0; i < DataSize; i++)
        Checksum += bytes[i] + 1;
    return Checksum;
}

/**
 * Fill a PlayStation memory-card header, title, palette, and three icons.
 *
 * The title is the career or replay title chosen by GSaveAction, and the
 * one icon image is copied into all three animation frames.
 *
 * @param Head Header to initialize.
 * @param NumBlocks Number of card blocks occupied by the file.
 * @param pClut Source icon palette.
 * @param pIcon Source icon pixels.
 */
void Card_SetHeader(SCardHead *Head, int NumBlocks, char *pClut, char *pIcon)
{
    int i;

    Head->Magic[0] = 'S';
    Head->Magic[1] = 'C';
    Head->Type = CARD_HEADER_TYPE;
    Head->BlockEntry = NumBlocks;

    const int titleBytes = sizeof(Head->Title);
    for (i = 0; i < titleBytes; i++)
    {
        Head->Title[i] = 0;
    }

    if (GSaveAction == SAVE_GAME)
    {
        strcpy(Head->Title, CARD_GTITLE);
    }
    else
    {
        strcpy(Head->Title, CARD_VTITLE);
    }

    const int reservedBytes = sizeof(Head->reserve);
    for (i = 0; i < reservedBytes; i++)
    {
        Head->reserve[i] = 0;
    }

    const int paletteBytes = sizeof(Head->Clut);
    for (i = 0; i < paletteBytes; i++)
    {
        Head->Clut[i] = pClut[i];
    }

    const int iconBytes = sizeof(Head->Icon[0]);
    for (i = 0; i < iconBytes; i++)
    {
        Head->Icon[0][i] = pIcon[i];
        Head->Icon[1][i] = pIcon[i];
        Head->Icon[2][i] = pIcon[i];
    }
}

/**
 * Poll the memory-card state machine until it is ready or times out.
 *
 * @return Zero when ready, or one after the retry budget is exhausted.
 */
int SyncToGoodState(void)
{
    int timeout = 200;
    CardStatusMode = CARD_STATUS_BEGIN_INFO;
    CardLoadFlag = 0;

    for (;;)
    {
        VSync(0);
        Card_CheckStatus(0, 0);
        if (CardLoadFlag == 1)
            break;

        if (--timeout < 0)
        {
            CardStatusTemp = CARD_STATUS_PENDING;
            CardStatus = CARD_STATUS_PENDING;
            return 1;
        }
    }
    CardStatusTemp = CARD_STATUS_READY;
    CardStatus = CARD_STATUS_READY;
    return 0;
}

/**
 * Append the player's name to the career or replay prefix of a file title.
 * The name replaces the prefix's two-byte Shift-JIS terminator.
 */
static inline void Card_SetTitleName(char *Title)
{
    if (GSaveAction == SAVE_GAME)
        Front_SetSJISName(Title + sizeof(CARD_GTITLE) - CARD_TITLE_CHAR_BYTES);
    else
        Front_SetSJISName(Title + sizeof(CARD_VTITLE) - CARD_TITLE_CHAR_BYTES);
}

/**
 * Test whether a career or replay file with the current save name exists on
 * the card.
 *
 * @param FileType Save-file category to test.
 * @return One when the file can be opened, otherwise zero (also when the card
 *         is not ready).
 */
int Card_FileExists(EFileType FileType)
{
    int fd;
    char *FName;
    SCardHead Headdy;

    FName = FileType == THPS_SAVE_FILE ? CARD_FNAME : CARD_VNAME;

    // Only the title is needed. Use the initialized header bytes as placeholder icon data.
    char *headerBytes = reinterpret_cast<char *>(&Headdy);
    Card_SetHeader(&Headdy, 1, headerBytes, headerBytes);
    Card_SetTitleName(Headdy.Title);
    SetSJISChecksum(Headdy.Title, FName + CARD_FILENAME_CHECKSUM_INDEX);
    if (SyncToGoodState() == 1)
        return 0;

    fd = open(FName, O_RDONLY);
    if (fd == -1)
        return 0;
    close(fd);
    return 1;
}

/** The checksum lives in the video header even for career saves. */
static inline short &Card_PayloadChecksum(unsigned long *header)
{
    return Card_VideoHeader(header)->Checksum;
}

/**
 * Build and write a career or replay save to the memory card.
 *
 * @param FileType THPS_SAVE_FILE or THPS_VIDEO_FILE, as selected by the save menu.
 * @param NumBlocks Number of 8 KiB blocks to reserve on the memory card.
 *                  The menu requests one for a career and three per replay player.
 * @return Zero on success, otherwise one.
 */
int Card_Write(EFileType FileType, int NumBlocks)
{
    int fd;
    int i;
    int DataSize;
    int DataSize2;
    int HeaderSize;
    int HeaderSize2;
    unsigned long *pDataBuf;
    unsigned long *pDataBuf2;
    unsigned long *pHeaderBuf;
    unsigned long *pHeaderBuf2;
    const char *pClut;
    const char *pIcon;
    char *FName;

    if (SyncToGoodState() == 1)
        return 1;

    switch (FileType)
    {
    case THPS_SAVE_FILE:
        Card_GetNextTimeStamp();
        GCareer.TimeStamp = TimeStamp;
        FName = CARD_FNAME;
        pHeaderBuf = GVInfo1.pBlockStart;
        HeaderSize = CARD_HEADER_SIZE;
        pDataBuf = reinterpret_cast<unsigned long *>(&GCareer);
        DataSize = CARD_CAREER_DATA_SIZE;
        pHeaderBuf2 = 0;
        HeaderSize2 = 0;
        pDataBuf2 = 0;
        DataSize2 = 0;
        pClut = Tony01IconPalette;
        pIcon = Tony01IconTexture;
        break;
    case THPS_VIDEO_FILE:
        FName = CARD_VNAME;
        pHeaderBuf = GVInfo1.pBlockStart;
        HeaderSize = CARD_HEADER_SIZE;
        pDataBuf = Card_Payload(pHeaderBuf);
        DataSize = CARD_REPLAY_DATA_SIZE;
        pClut = Tape01IconPalette;
        pIcon = Tape01IconTexture;
        pHeaderBuf2 = GVInfo2.pBlockStart;
        HeaderSize2 = CARD_HEADER_SIZE;
        pDataBuf2 = Card_Payload(pHeaderBuf2);
        DataSize2 = CARD_REPLAY_DATA_SIZE;
        break;
    case THPS_VIDEO_HEADER:
    case OTHER_FILE:
        break;
    }

    Video_SetHeader(Card_VideoHeader(pHeaderBuf), 0);
    if (pHeaderBuf2 != 0)
        Video_SetHeader(Card_VideoHeader(pHeaderBuf2), 1);

    SCardHead *head = reinterpret_cast<SCardHead *>(pHeaderBuf);
    // Card_SetHeader only reads these arrays through its char * parameters.
    Card_SetHeader(
        head, NumBlocks, const_cast<char *>(pClut), const_cast<char *>(pIcon));
    Card_SetTitleName(head->Title);
    SetSJISChecksum(head->Title, FName + CARD_FILENAME_CHECKSUM_INDEX);

    switch (FileType)
    {
    case THPS_SAVE_FILE:
        Card_PayloadChecksum(pHeaderBuf) = CalcChecksum(pDataBuf, DataSize);
        break;
    case THPS_VIDEO_FILE:
        Card_PayloadChecksum(pHeaderBuf) = CalcChecksum(pDataBuf, DataSize);
        if (pHeaderBuf2 != 0)
            Card_PayloadChecksum(pHeaderBuf2) = CalcChecksum(pDataBuf2, DataSize2);
        break;
    case THPS_VIDEO_HEADER:
    case OTHER_FILE:
        break;
    }

    for (i = 0; i < CARD_WRITE_ATTEMPTS; i++)
    {
        if (CardStatus != CARD_STATUS_NEW || CardStatusTemp != CARD_STATUS_NEW)
        {
            if (FileType == THPS_VIDEO_FILE)
                erase(FName);

            const unsigned long blocks = NumBlocks;
            fd = open(FName, (blocks << CARD_CREATE_BLOCK_SHIFT) | O_CREAT);
            if (fd != -1)
                close(fd);

            fd = open(FName, O_WRONLY);
            if (fd != -1)
            {
                _clear_event();
                // A short write ends the attempt before the file is closed.
                if (write(fd, pHeaderBuf, HeaderSize) != HeaderSize)
                    return 1;
                if (write(fd, pDataBuf, DataSize) != DataSize)
                    return 1;

                if (pHeaderBuf2 != 0)
                {
                    if (write(fd, pHeaderBuf2, HeaderSize2) != HeaderSize2)
                        return 1;
                    if (write(fd, pDataBuf2, DataSize2) != DataSize2)
                        return 1;
                }
                close(fd);
                return 0;
            }
        }
        Pause(1);
        Pause(1);
        Card_CheckStatus(0, 0);
    }
    return 1;
}

/** PCwrite takes a byte pointer and a signed byte count. */
static inline void Card_WriteHostBuffer(int fileid, unsigned long *buffer, int size)
{
    PCwrite(fileid, reinterpret_cast<char *>(buffer), size);
}

/**
 * Writes the replay headers and video buffers to a development-host file.
 *
 * @param FileType Must be THPS_VIDEO_FILE.
 * @param save_name Destination file name on the development host.
 * @return Zero after the file has been written and closed.
 */
int Card_WriteReplayToDisk(EFileType FileType, char *save_name)
{
    int DataSize;
    int DataSize2;
    int HeaderSize;
    unsigned long *pDataBuf;
    unsigned long *pDataBuf2;
    unsigned long *pHeaderBuf;
    unsigned long *pHeaderBuf2;
    unsigned short fileid;

    if (FileType == THPS_VIDEO_FILE)
    {
        HeaderSize = CARD_HEADER_SIZE;
        DataSize = CARD_REPLAY_DATA_SIZE;
        DataSize2 = CARD_REPLAY_DATA_SIZE;
        pHeaderBuf = GVInfo1.pBlockStart;
        pHeaderBuf2 = GVInfo2.pBlockStart;
        pDataBuf = Card_Payload(pHeaderBuf);
        pDataBuf2 = Card_Payload(pHeaderBuf2);
    }

    Video_SetHeader(Card_VideoHeader(pHeaderBuf), 0);
    if (pHeaderBuf2 != 0)
        Video_SetHeader(Card_VideoHeader(pHeaderBuf2), 1);

    if (FileType == THPS_VIDEO_FILE)
    {
        Card_PayloadChecksum(pHeaderBuf) = CalcChecksum(pDataBuf, DataSize);
        if (pHeaderBuf2 != 0)
            Card_PayloadChecksum(pHeaderBuf2) = CalcChecksum(pDataBuf2, DataSize2);
    }

    PCinit();
    fileid = PCcreat(save_name, 0);
    PClseek(fileid, 0, 0);
    printf("\nWriting the header buffer, size %d", HeaderSize);
    Card_WriteHostBuffer(fileid, pHeaderBuf, HeaderSize);
    printf("\nWriting the data buffer, size %d", DataSize);
    Card_WriteHostBuffer(fileid, pDataBuf, DataSize);
    if (pHeaderBuf2 != 0)
    {
        printf("\nWriting the 2 player header buffer, size %d", CARD_HEADER_SIZE);
        Card_WriteHostBuffer(fileid, pHeaderBuf2, CARD_HEADER_SIZE);
        printf("\nWriting the 2 player data buffer, size %d", DataSize2);
        Card_WriteHostBuffer(fileid, pDataBuf2, DataSize2);
    }
    PCclose(fileid);
    return 0;
}

/** A save has one checksum. Every replay block has its own. */
static inline bool Card_ChecksumValid(EFileType FileType, unsigned long *pBuf,
    bool secondPlayer)
{
    int Chk1 = 0;
    int Chk2 = 0;

    switch (FileType)
    {
    case THPS_SAVE_FILE:
        if (secondPlayer)
            break;
        Chk1 = Card_PayloadChecksum(pBuf);
        Chk2 = CalcChecksum(
            Card_Payload(pBuf), CARD_CAREER_DATA_SIZE);
        break;
    case THPS_VIDEO_FILE:
        Chk1 = Card_PayloadChecksum(pBuf);
        Chk2 = CalcChecksum(
            Card_Payload(pBuf), CARD_REPLAY_DATA_SIZE);
        break;
    case THPS_VIDEO_HEADER:
    case OTHER_FILE:
    default:
        break;
    }
    return Chk1 == Chk2;
}

/** Storage for a directory entry with its device prefix. */
typedef char CardDirectoryPath[30];
static inline void Card_ResolvePath(CardDirectoryPath &FileName, char *entry);

/** Save and replay names already include the device prefix. */
static inline void Card_ResolvePath(char *&path, char *name)
{
    path = name;
}

/**
 * Directory scans retry an unavailable entry or short header read.
 * A save or replay gets one attempt. As in the demo, a failed data read
 * or checksum returns before closing the file.
 */
template <class Path, bool DirectoryScan>
static inline int Card_ReadBlocks(char *FName, void *buffer, int ReadSize = 0,
    EFileType FileType = OTHER_FILE, unsigned long *pBuf2 = 0)
{
    Path FileName;
    Card_ResolvePath(FileName, FName);
    const int attempts = DirectoryScan ? CARD_HEADER_READ_ATTEMPTS : 1;
    const int size = DirectoryScan ? sizeof(SCardHead) : ReadSize;

    for (int i = 0; i < attempts; ++i)
    {
        int fd = open(FileName, O_RDONLY);
        if (fd == -1)
        {
            if (!DirectoryScan)
                return 1;

            *static_cast<unsigned short *>(buffer) = CARD_BAD_HEADER_MAGIC;
            Pause(1);
            Card_CheckStatus(0, 0);
            continue;
        }

        _clear_event();
        int len = read(fd, buffer, size);
        if (DirectoryScan)
        {
            close(fd);
            if (len == size)
                return 0;
            continue;
        }

        if (len != ReadSize)
            return 1;

        unsigned long *pBuf = static_cast<unsigned long *>(buffer);
        if (!Card_ChecksumValid(FileType, pBuf, false))
            return 1;

        if (pBuf2)
        {
            if (read(fd, pBuf2, ReadSize) != ReadSize)
                return 1;

            if (!Card_ChecksumValid(FileType, pBuf2, true))
                return 1;
        }

        close(fd);
        return 0;
    }
    return 1;
}

/**
 * Load a card file, validate its checksum, and optionally read and check a
 * second player's block.
 *
 * @param FileType Type of card file to load.
 * @param pBuf Destination for the primary save or replay block.
 * @param pBuf2 Optional destination for the second replay block.
 * @return 0 on success, or 1 if synchronization, I/O, or validation fails.
 */
int Card_Load(EFileType FileType, unsigned long *pBuf, unsigned long *pBuf2)
{
    char *FName;
    int ReadSize;

    switch (FileType)
    {
    case THPS_SAVE_FILE:
        FName = CARD_FNAME;
        ReadSize = CARD_COMPLETE_FILE_SIZE;
        break;
    case THPS_VIDEO_FILE:
        FName = CARD_VNAME;
        ReadSize = CARD_REPLAY_STREAM_SIZE;
        break;
    case THPS_VIDEO_HEADER:
        FName = CARD_VNAME;
        ReadSize = CARD_HEADER_SIZE;
        break;
    case OTHER_FILE:
        FName = 0;
        ReadSize = 0;
        break;
    }

    if (SyncToGoodState() == 1)
        return 1;

    return Card_ReadBlocks<char *, false>(FName, pBuf, ReadSize, FileType, pBuf2);
}

/**
 * Load replay headers from a CD file and check both players' checksums,
 * printing a diagnostic for each mismatch.
 *
 * @param pBuf Destination for player one's replay header.
 * @param pBuf2 Optional destination for player two's replay header.
 * @param file_name CD file to load.
 * @return Zero; a checksum mismatch is only reported.
 */
int Card_LoadReplayFromCD(unsigned long *pBuf, unsigned long *pBuf2, char *file_name)
{
    unsigned int size;
    unsigned long *pData;
    int Chk1;

    size = FileIO_Open(file_name);
    pData = static_cast<unsigned long *>(Mem_New(size, 1, 1));
    if (pData != 0)
    {
        FileIO_Load(pData);
        FileIO_Sync();
    }
    Mem_Copy(pBuf, pData, CARD_REPLAY_STREAM_SIZE);
    if (pBuf2 != 0)
    {
        Mem_Copy(
            pBuf2,
            pData + VideoStreamWords,
            CARD_REPLAY_STREAM_SIZE);
    }
    Mem_Delete(pData);
    Chk1 = Card_PayloadChecksum(pBuf);
    if (Chk1 != CalcChecksum(Card_Payload(pBuf), CARD_REPLAY_DATA_SIZE))
    {
        printf("\nChecksum error for 1P in Card_LoadReplayFromCD()");
    }
    if (pBuf2 != 0)
    {
        Chk1 = Card_PayloadChecksum(pBuf2);
        if (Chk1 != CalcChecksum(
                Card_Payload(pBuf2), CARD_REPLAY_DATA_SIZE))
        {
            printf("\nChecksum error for 2P in Card_LoadReplayFromCD()");
        }
    }
    return 0;
}

/**
 * Start the memory-card system, open and enable its events, and reset the
 * card status state.
 *
 * @param val Mode passed to InitCARD; the game passes 1, keeping the
 *            controllers usable alongside the card.
 */
void Card_Init(long val)
{
    Card_Init_Called = 1;
    InitCARD(val);
    StartCARD();
    _bu_init();
    EnterCriticalSection();
    ev0 = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, 0);
    ev1 = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, 0);
    ev2 = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    ev3 = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, 0);
    ev10 = OpenEvent(HwCARD, EvSpIOE, EvMdNOINTR, 0);
    ev11 = OpenEvent(HwCARD, EvSpERROR, EvMdNOINTR, 0);
    ev12 = OpenEvent(HwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    ev13 = OpenEvent(HwCARD, EvSpNEW, EvMdNOINTR, 0);
    ExitCriticalSection();
    EnableEvent(ev0);
    EnableEvent(ev1);
    EnableEvent(ev2);
    EnableEvent(ev3);
    EnableEvent(ev10);
    EnableEvent(ev11);
    EnableEvent(ev12);
    EnableEvent(ev13);
    CardStatusMode = CARD_STATUS_BEGIN_INFO;
    CardLoadFlag = 0;
}

/**
 * Poll the primary card events and apply the event timeout.
 *
 * @return 1 when the operation completed, 2 on an error or once the poll
 *         count runs out, 3 when no card answered, 4 for a newly inserted
 *         card, or 0 while no event has fired.
 */
int _card_event(void)
{
    int ret;
    ret = TestEvent(ev0) == 1 ? CARD_EVENT_COMPLETE : CARD_EVENT_PENDING;
    if (TestEvent(ev1) == 1)
        ret = CARD_EVENT_ERROR;
    if (TestEvent(ev2) == 1)
        ret = CARD_EVENT_TIMED_OUT;
    if (TestEvent(ev3) == 1)
        ret = CARD_EVENT_NEW;
    if (EVENT_TIME_OUT++ >= CARD_EVENT_TIMEOUT)
        ret = CARD_EVENT_ERROR;
    return ret;
}

/** Clear all pending primary card events. */
void _clear_event(void)
{
    TestEvent(ev0);
    TestEvent(ev1);
    TestEvent(ev2);
    TestEvent(ev3);
}

/**
 * Wait for one of the secondary card events.
 *
 * @return 1 when the operation completed, 2 on an error, 3 when no card
 *         answered, or 4 for a newly inserted card.
 */
int _card_event_x(void)
{
    do
    {
        if (TestEvent(ev10) == 1)
            return CARD_EVENT_COMPLETE;
        if (TestEvent(ev11) == 1)
            return CARD_EVENT_ERROR;
        if (TestEvent(ev12) == 1)
            return CARD_EVENT_TIMED_OUT;
    } while (TestEvent(ev13) != 1);
    return CARD_EVENT_NEW;
}

/** Clear all pending secondary card events. */
void _clear_event_x(void)
{
    TestEvent(ev10);
    TestEvent(ev11);
    TestEvent(ev12);
    TestEvent(ev13);
}

/** Directory entries are relative to the first memory card. */
static inline void Card_ResolvePath(CardDirectoryPath &FileName, char *entry)
{
    sprintf(FileName, "bu00:%s", entry);
}

/**
 * Read one complete save-file header, retrying while the card is unavailable.
 *
 * @param FName File name relative to the first memory card.
 * @param pHeader Destination header.
 * @return Zero on success, otherwise one after all retries fail.
 */
int Card_ReadFileHeader(char *FName, SCardHead *pHeader)
{
    return Card_ReadBlocks<CardDirectoryPath, true>(FName, pHeader);
}

/**
 * Map the selected card directory, classify saves, and count free blocks.
 *
 * @param cnct Memory-card connector number.
 * @param slot Memory-card slot number.
 * @return The number of free blocks on the selected card.
 */
int Card_GetDirAndFreeBlocks(int cnct, int slot)
{
    long i = 0;
    long size = 0;
    char key[32];
    DIRENTRY *d;

    for (i = 0; i < CARD_DIRECTORY_ENTRIES; i++)
    {
        FileType[i] = OTHER_FILE;
    }

    sprintf(key, "bu%1d%1d:*", cnct, slot);

    i = 0;
    d = SLOT_DIR;
    DIRENTRY *entry = firstfile(key, d);
    while (entry == d)
    {
        size += d->size;
        if (Utils_CompareStrings(
                d->name,
                CARD_FNAME + CARD_FILENAME_COMPARE_OFFSET,
                CARD_FILENAME_COMPARE_LENGTH) != 0)
        {
            FileType[i] = THPS_SAVE_FILE;
        }
        else if (Utils_CompareStrings(
                d->name,
                CARD_VNAME + CARD_FILENAME_COMPARE_OFFSET,
                CARD_FILENAME_COMPARE_LENGTH) != 0)
        {
            FileType[i] = THPS_VIDEO_FILE;
        }
        i++;
        d++;
        entry = nextfile(d);
    }

    size /= CARD_BLOCK_SIZE;
    return CARD_DIRECTORY_ENTRIES - size;
}

/**
 * Advance the asynchronous memory-card state machine.
 *
 * @param cnct Memory-card connector number.
 * @param slot Memory-card slot number.
 * @return CardStatus: 1 when a card is ready, 2 after a new card is found,
 *         -1 with no card, -2 for an unformatted card, -3 on an error, or
 *         0 while a check is in progress.
 */
int Card_CheckStatus(int cnct, int slot)
{
    int ret;
    long chan;

    chan = cnct * CARD_CHANNEL_STRIDE + slot;
    switch (CardStatusMode)
    {
    case CARD_STATUS_BEGIN_INFO:
        _card_info(chan);
        CardStatusMode = CARD_STATUS_WAIT_INFO;
        EVENT_TIME_OUT = 0;
        CardStatus = CARD_STATUS_PENDING;
        break;
    case CARD_STATUS_WAIT_INFO:
        ret = _card_event();
        if (ret != CARD_EVENT_PENDING)
        {
            switch (ret)
            {
            case CARD_EVENT_COMPLETE:
                CardStatusTemp = CARD_STATUS_READY;
                if (CardLoadFlag == 1)
                {
                    CardStatusMode = CARD_STATUS_FINISH;
                }
                else
                {
                    CardStatusMode = CARD_STATUS_BEGIN_LOAD;
                }
                break;
            case CARD_EVENT_TIMED_OUT:
                CardStatusTemp = CARD_STATUS_NO_CARD;
                CardStatusMode = CARD_STATUS_FINISH;
                CardLoadFlag = 0;
                break;
            case CARD_EVENT_NEW:
                GHasCareerLoaded = 0;
                CardStatusTemp = CARD_STATUS_NEW;
                _clear_event_x();
                _card_clear(chan);
                _card_event_x();
                CardStatusMode = CARD_STATUS_BEGIN_LOAD;
                CardLoadFlag = 0;
                break;
            case CARD_EVENT_ERROR:
            default:
                CardStatusTemp = CARD_STATUS_ERROR;
                CardStatusMode = CARD_STATUS_FINISH;
                CardLoadFlag = 0;
                break;
            }
        }
        break;
    case CARD_STATUS_BEGIN_LOAD:
        _clear_event();
        _card_load(chan);
        CardStatusMode = CARD_STATUS_WAIT_LOAD;
        EVENT_TIME_OUT = 0;
        break;
    case CARD_STATUS_WAIT_LOAD:
        ret = _card_event();
        if (ret != CARD_EVENT_PENDING)
        {
            CardStatusMode = CARD_STATUS_FINISH;
            switch (ret)
            {
            case CARD_EVENT_COMPLETE:
                CardLoadFlag = 1;
                break;
            case CARD_EVENT_TIMED_OUT:
                CardStatusTemp = CARD_STATUS_NO_CARD;
                CardLoadFlag = 0;
                break;
            case CARD_EVENT_NEW:
                CardStatusTemp = CARD_STATUS_UNFORMATTED;
                CardLoadFlag = 0;
                break;
            case CARD_EVENT_ERROR:
            default:
                CardStatusTemp = CARD_STATUS_ERROR;
                CardLoadFlag = 0;
                break;
            }
        }
        break;
    case CARD_STATUS_FINISH:
        CardStatusMode = CARD_STATUS_BEGIN_INFO;
        CardStatus = CardStatusTemp;
    }
    return CardStatus;
}

/**
 * Formats a memory card and translates the card event into a status code.
 *
 * @param cnct Memory-card connector number.
 * @param slot Memory-card slot number.
 * @return One on success, or a negative card error code.
 */
int Card_FormatCard(int cnct, int slot)
{
    char fs[6];
    sprintf(fs, "bu%1d%1d:", cnct, slot);
    _clear_event_x();
    int fret = format(fs);
    int ret = _card_event_x();
    if (ret != CARD_EVENT_COMPLETE)
    {
        if (ret == CARD_EVENT_TIMED_OUT)
            ret = CARD_STATUS_NO_CARD;
        else
            ret = CARD_STATUS_ERROR;
    }

    if (fret == 0 && ret == CARD_EVENT_COMPLETE)
    {
        ret = CARD_STATUS_ERROR;
    }
    return ret;
}

/**
 * Scan career saves and advance the timestamp beyond the newest entry.
 */
void Card_GetNextTimeStamp(void)
{
    int i;
    unsigned long *pTmp;
    EFileType *pFileType;
    DIRENTRY *pEntry;
    SCareer TmpCareer;

    TimeStamp = 0;
    if (SyncToGoodState() == 0)
    {
        i = 0;
        pEntry = SLOT_DIR;
        pFileType = FileType;
        do
        {
            if (*pFileType == THPS_SAVE_FILE)
            {
                pTmp = static_cast<unsigned long *>(
                    Mem_New(CARD_COMPLETE_FILE_SIZE, 1, 1));
                Card_SetSelectedFile(pEntry->name);
                if (Card_Load(THPS_SAVE_FILE, pTmp, 0) == 0)
                {
                    memcpy(&TmpCareer, Card_Payload(pTmp), sizeof(TmpCareer));
                    {
                        unsigned short ts = TmpCareer.TimeStamp;
                        if (TimeStamp <= ts)
                        {
                            TimeStamp = ts + 1;
                        }
                    }
                }
                Mem_Delete(pTmp);
            }
            pEntry++;
            i++;
            pFileType++;
        } while (i < CARD_DIRECTORY_ENTRIES);
    }
}
