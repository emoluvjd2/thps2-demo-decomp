// CARD.cpp -- The memory card: writing and reading saved games and replays,
// the directory of the card, and the events that tell its state.

#include "TYPES.h"
#include "CARD.h"
#include "CARDTITLE.h"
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
    CARD_INFO_MODE = 0,
    CARD_INFO_WAIT_MODE = 1,
    FORMAT_CHK_MODE = 2,
    FORMAT_WAIT_MODE = 3,
    CARD_CHK_END_MODE = 4,
};

/** Results returned by the software and hardware event polls. */
enum ECardEventResult
{
    CARD_EVENT_PENDING = 0,
    CARD_IOE = 1,
    CARD_ERROR = 2,
    CARD_TIMEOUT = 3,
    CARD_NEWCARD = 4,
};

// A mistake of the original: only 128 bytes are kept for a replay, less than its
// 640 bytes of headers, so the size of its data is -512 and it cannot be saved.
static const Sint32 CARD_REPLAY_STREAM_SIZE = VideoStreamWords * sizeof(unsigned long);
static const Sint32 CARD_REPLAY_DATA_SIZE = CARD_REPLAY_STREAM_SIZE - CARD_HEADER_SIZE;

/** Local replay, directory and event handling constants. */
enum ECardFileConstants
{
    CARD_WRITE_ATTEMPTS = 16,
    CARD_READ_RETRY = 8,
    TIME_OUT_MAX = 120,
    CARD_READY_TIMEOUT = 200,
    BLOCK_SIZE = 8192,
    CARD_CREATE_BLOCK_SHIFT = 16,
    CARD_CHANNEL_STRIDE = 16,
    CARD_ICON_TYPE = 17,
    CARD_BAD_HEADER_MAGIC = 0x6666,
};

/**
 * Set by Card_Init. Nothing else uses it.
 */
Sint32 Card_Init_Called = 0;
/** State of the card that the last check found. */
Sint32 CardStatus = CARDSTS_BUSY;
/** Whether the directory of the card in the slot has been read. */
Sint32 CardLoadFlag = 0;

/** What CardStatus becomes when the check that is running ends. */
Sint32 CardStatusTemp;
/** Step of the check that is running. */
Sint32 CardStatusMode;
/** Number for the next saved game, one more than the highest on the card. */
Sint32 TimeStamp;
/** Events of the card's software: done, error, no card, and new card. */
unsigned long ev0;
unsigned long ev1;
unsigned long ev2;
unsigned long ev3;
/** The same events of the card's hardware. */
unsigned long ev10;
unsigned long ev11;
unsigned long ev12;
unsigned long ev13;
/** Number of times that the events were looked at since the last command. */
Sint32 EVENT_TIME_OUT;
/** Nothing uses it. */
long FILE_DSCRPTR;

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

/** Kind of each file on the card, and the card's directory. */
EFileType FileType[MAX_BLOCK] = {THPS_SAVE_FILE};
DIRENTRY SLOT_DIR[MAX_BLOCK] = {{{0}}};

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
    Uint16 *p = (Uint16 *)SJISName;
    Uint16 val = 0;
    Uint16 val2;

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
Sint16 CalcChecksum(unsigned long *pDataBuf, unsigned long DataSize)
{
    Sint16 Checksum = 0;

    for (Sint32 i = 0; i < DataSize; i++)
        Checksum += ((Uint8 *)pDataBuf)[i] + 1;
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

    if (GSaveAction == SAVE_GAME)
    {
        strcpy(Head->Title, CARD_GTITLE);
    }
    else
    {
        strcpy(Head->Title, CARD_VTITLE);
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
 * Check the card once per vertical blank until its directory has been read.
 *
 * @return 0 when it has, or 1 when that took more than 200 vertical blanks.
 */
Sint32 SyncToGoodState(void)
{
    Sint32 timeout = CARD_READY_TIMEOUT;
    CardStatusMode = CARD_INFO_MODE;
    CardLoadFlag = 0;

    for (;;)
    {
        VSync(0);
        Card_CheckStatus(0, 0);
        if (CardLoadFlag == 1)
            break;

        if (--timeout < 0)
        {
            CardStatusTemp = CARDSTS_BUSY;
            CardStatus = CARDSTS_BUSY;
            return 1;
        }
    }
    CardStatusTemp = CARDSTS_OK;
    CardStatus = CARDSTS_OK;
    return 0;
}

/**
 * Test whether a career or replay file with the current save name exists on
 * the card.
 *
 * @param FileType Save-file category to test.
 * @return One when the file can be opened, otherwise zero (also when the card
 *         is not ready).
 */
Sint32 Card_FileExists(EFileType FileType)
{
    Sint32 fd;
    char *FName;
    SCardHead Headdy;

    FName = FileType == THPS_SAVE_FILE ? CARD_FNAME : CARD_VNAME;

    // Only the title is needed, so the header itself stands in for the icon.
    Card_SetHeader(&Headdy, 1, (char *)&Headdy, (char *)&Headdy);
    if (GSaveAction == SAVE_GAME)
        Front_SetSJISName(Headdy.Title + CARD_CAREER_NAME_OFFSET);
    else
        Front_SetSJISName(Headdy.Title + CARD_REPLAY_NAME_OFFSET);
    SetSJISChecksum(Headdy.Title, FName + CARD_FILENAME_CHECKSUM_INDEX);
    if (SyncToGoodState() == 1)
        return 0;

    if ((fd = open(FName, O_RDONLY)) == -1)
        return 0;
    close(fd);
    return 1;
}

/**
 * Build and write a career or replay save to the memory card.
 *
 * @param FileType THPS_SAVE_FILE or THPS_VIDEO_FILE, as selected by the save menu.
 * @param NumBlocks Number of 8 KiB blocks to reserve on the memory card.
 *                  The menu requests one for a career and three per replay player.
 * @return Zero on success, otherwise one.
 */
Sint32 Card_Write(EFileType FileType, Sint32 NumBlocks)
{
    Sint32 fd;
    Sint32 i;
    Sint32 DataSize;
    Sint32 DataSize2;
    Sint32 HeaderSize;
    Sint32 HeaderSize2;
    unsigned long *pDataBuf;
    unsigned long *pDataBuf2;
    unsigned long *pHeaderBuf;
    unsigned long *pHeaderBuf2;
    char *pClut;
    char *pIcon;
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
        pDataBuf = (unsigned long *)&GCareer;
        DataSize = CARD_CAREER_DATA_SIZE;
        pHeaderBuf2 = 0;
        HeaderSize2 = 0;
        pDataBuf2 = 0;
        DataSize2 = 0;
        pClut = (char *)Tony01IconPalette;
        pIcon = (char *)Tony01IconTexture;
        break;
    case THPS_VIDEO_FILE:
        FName = CARD_VNAME;
        pHeaderBuf = GVInfo1.pBlockStart;
        HeaderSize = CARD_HEADER_SIZE;
        pDataBuf = Card_Payload(pHeaderBuf);
        DataSize = CARD_REPLAY_DATA_SIZE;
        pClut = (char *)Tape01IconPalette;
        pIcon = (char *)Tape01IconTexture;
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

    SCardHead *head = (SCardHead *)pHeaderBuf;
    Card_SetHeader(head, NumBlocks, pClut, pIcon);
    // The name follows the prefix that Card_SetHeader chose by the save action.
    if (GSaveAction == SAVE_GAME)
        Front_SetSJISName(head->Title + CARD_CAREER_NAME_OFFSET);
    else
        Front_SetSJISName(head->Title + CARD_REPLAY_NAME_OFFSET);
    SetSJISChecksum(head->Title, FName + CARD_FILENAME_CHECKSUM_INDEX);

    switch (FileType)
    {
    case THPS_SAVE_FILE:
        Card_VideoHeader(pHeaderBuf)->Checksum = CalcChecksum(pDataBuf, DataSize);
        break;
    case THPS_VIDEO_FILE:
        Card_VideoHeader(pHeaderBuf)->Checksum = CalcChecksum(pDataBuf, DataSize);
        if (pHeaderBuf2 != 0)
            Card_VideoHeader(pHeaderBuf2)->Checksum = CalcChecksum(pDataBuf2, DataSize2);
        break;
    case THPS_VIDEO_HEADER:
    case OTHER_FILE:
        break;
    }

    for (i = 0; i < CARD_WRITE_ATTEMPTS; i++)
    {
        if (CardStatus != CARDSTS_NEW || CardStatusTemp != CARDSTS_NEW)
        {
            if (FileType == THPS_VIDEO_FILE)
                erase(FName);

            if ((fd = open(FName, (NumBlocks << CARD_CREATE_BLOCK_SHIFT) | O_CREAT)) != -1)
                close(fd);

            if ((fd = open(FName, O_WRONLY)) != -1)
            {
                Sint32 len;
                _clear_event();

                // A mistake of the original: a short write leaves the file open.
                len = write(fd, pHeaderBuf, HeaderSize);
                if (len != HeaderSize)
                    break;
                len = write(fd, pDataBuf, DataSize);
                if (len != DataSize)
                    break;

                if (pHeaderBuf2 != 0)
                {
                    len = write(fd, pHeaderBuf2, HeaderSize2);
                    if (len != HeaderSize2)
                        break;
                    len = write(fd, pDataBuf2, DataSize2);
                    if (len != DataSize2)
                        break;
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

/**
 * Writes the replay headers and video buffers to a development-host file.
 *
 * @param FileType Must be THPS_VIDEO_FILE.
 * @param save_name Destination file name on the development host.
 * @return Zero after the file has been written and closed.
 */
Sint32 Card_WriteReplayToDisk(EFileType FileType, char *save_name)
{
    Sint32 DataSize;
    Sint32 DataSize2;
    Sint32 HeaderSize;
    unsigned long *pDataBuf;
    unsigned long *pDataBuf2;
    unsigned long *pHeaderBuf;
    unsigned long *pHeaderBuf2;
    Uint16 fileid;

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
        Card_VideoHeader(pHeaderBuf)->Checksum = CalcChecksum(pDataBuf, DataSize);
        if (pHeaderBuf2 != 0)
            Card_VideoHeader(pHeaderBuf2)->Checksum = CalcChecksum(pDataBuf2, DataSize2);
    }

    PCinit();
    fileid = PCcreat(save_name, 0);
    PClseek(fileid, 0, 0);
    printf("\nWriting the header buffer, size %d", HeaderSize);
    PCwrite(fileid, (char *)pHeaderBuf, HeaderSize);
    printf("\nWriting the data buffer, size %d", DataSize);
    PCwrite(fileid, (char *)pDataBuf, DataSize);
    if (pHeaderBuf2 != 0)
    {
        printf("\nWriting the 2 player header buffer, size %d", CARD_HEADER_SIZE);
        PCwrite(fileid, (char *)pHeaderBuf2, CARD_HEADER_SIZE);
        printf("\nWriting the 2 player data buffer, size %d", DataSize2);
        PCwrite(fileid, (char *)pDataBuf2, DataSize2);
    }
    PCclose(fileid);
    return 0;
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
Sint32 Card_Load(EFileType FileType, unsigned long *pBuf, unsigned long *pBuf2)
{
    Sint32 fd;
    char *FName;
    Sint32 ReadSize;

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

    // The game has a loop here, as for writing a file and reading a header, but
    // a failed open returns at once, so there is never a second attempt. The
    // number of attempts cannot be known; it is a best guess.
    for (Sint32 i = 0; i < CARD_READ_RETRY; i++)
    {
        if ((fd = open(FName, O_RDONLY)) == -1)
        {
            return 1;
        }
        else
        {
            // A mistake of the original: a failed read or a wrong checksum
            // leaves the file open.
            _clear_event();
            if (read(fd, pBuf, ReadSize) != ReadSize)
                return 1;

            // Test the checksum of the first block.
            {
                Sint32 Chk1 = 0;
                Sint32 Chk2 = 0;

                switch (FileType)
                {
                case THPS_SAVE_FILE:
                    Chk1 = Card_VideoHeader(pBuf)->Checksum;
                    Chk2 = CalcChecksum(Card_Payload(pBuf), CARD_CAREER_DATA_SIZE);
                    break;
                case THPS_VIDEO_FILE:
                    Chk1 = Card_VideoHeader(pBuf)->Checksum;
                    Chk2 = CalcChecksum(Card_Payload(pBuf), CARD_REPLAY_DATA_SIZE);
                    break;
                case THPS_VIDEO_HEADER:
                case OTHER_FILE:
                    break;
                }
                if (Chk1 != Chk2)
                    return 1;
            }

            if (pBuf2 != 0)
            {
                if (read(fd, pBuf2, ReadSize) != ReadSize)
                    return 1;

                // Test the checksum of the second block.
                {
                    Sint32 Chk1 = 0;
                    Sint32 Chk2 = 0;

                    switch (FileType)
                    {
                    case THPS_VIDEO_FILE:
                        Chk1 = Card_VideoHeader(pBuf2)->Checksum;
                        Chk2 = CalcChecksum(Card_Payload(pBuf2), CARD_REPLAY_DATA_SIZE);
                        break;
                    case THPS_SAVE_FILE:
                    case THPS_VIDEO_HEADER:
                    case OTHER_FILE:
                        break;
                    }
                    if (Chk1 != Chk2)
                        return 1;
                }
            }

            close(fd);
            break;
        }
    }
    return 0;
}

/**
 * Load the replays of one or two players from a file on the CD and print a
 * message for each wrong checksum.
 *
 * @param pBuf Destination for player one's replay.
 * @param pBuf2 Destination for player two's replay, or 0.
 * @param file_name File on the CD.
 * @return Always 0.
 */
Sint32 Card_LoadReplayFromCD(unsigned long *pBuf, unsigned long *pBuf2, char *file_name)
{
    Uint32 size;
    unsigned long *pData;
    Sint32 Chk1;

    size = FileIO_Open(file_name);
    pData = (unsigned long *)Mem_New(size, BIGHEAP, 1);
    if (pData != 0)
    {
        FileIO_Load(pData);
        FileIO_Sync();
    }
    Mem_Copy(pBuf, pData, CARD_REPLAY_STREAM_SIZE);
    if (pBuf2 != 0)
    {
        Mem_Copy(pBuf2, pData + VideoStreamWords, CARD_REPLAY_STREAM_SIZE);
    }
    Mem_Delete(pData);
    Chk1 = Card_VideoHeader(pBuf)->Checksum;
    if (Chk1 != CalcChecksum(Card_Payload(pBuf), CARD_REPLAY_DATA_SIZE))
    {
        printf("\nChecksum error for 1P in Card_LoadReplayFromCD()");
    }
    if (pBuf2 != 0)
    {
        Chk1 = Card_VideoHeader(pBuf2)->Checksum;
        if (Chk1 != CalcChecksum(Card_Payload(pBuf2), CARD_REPLAY_DATA_SIZE))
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
    CardStatusMode = CARD_INFO_MODE;
    CardLoadFlag = 0;
}

/**
 * Close the software and hardware events opened by Card_Init.
 * Nothing calls it, and its name is a best guess.
 */
void Card_CloseEvents(void)
{
    EnterCriticalSection();
    CloseEvent(ev0);
    CloseEvent(ev1);
    CloseEvent(ev2);
    CloseEvent(ev3);
    CloseEvent(ev10);
    CloseEvent(ev11);
    CloseEvent(ev12);
    CloseEvent(ev13);
    ExitCriticalSection();
}

/**
 * Look once at the events of the card's software. After 120 looks without
 * _card_info or _card_load being sent again, the answer is an error.
 *
 * @return 1 when the operation completed, 2 on an error or once the poll
 *         count runs out, 3 when no card answered, 4 for a newly inserted
 *         card, or 0 while no event has fired.
 */
Sint32 _card_event(void)
{
    Sint32 ret;

    ret = CARD_EVENT_PENDING;
    if (TestEvent(ev0) == 1)
        ret = CARD_IOE;
    if (TestEvent(ev1) == 1)
        ret = CARD_ERROR;
    if (TestEvent(ev2) == 1)
        ret = CARD_TIMEOUT;
    if (TestEvent(ev3) == 1)
        ret = CARD_NEWCARD;
    if (EVENT_TIME_OUT++ >= TIME_OUT_MAX)
        ret = CARD_ERROR;
    return ret;
}

/** Clear all pending events of the card's software. */
void _clear_event(void)
{
    TestEvent(ev0);
    TestEvent(ev1);
    TestEvent(ev2);
    TestEvent(ev3);
}

/**
 * Wait for one of the events of the card's hardware, for as long as it takes.
 *
 * @return 1 when the operation completed, 2 on an error, 3 when no card
 *         answered, or 4 for a newly inserted card.
 */
Sint32 _card_event_x(void)
{
    for (;;)
    {
        if (TestEvent(ev10) == 1)
            return CARD_IOE;
        if (TestEvent(ev11) == 1)
            return CARD_ERROR;
        if (TestEvent(ev12) == 1)
            return CARD_TIMEOUT;
        if (TestEvent(ev13) == 1)
            return CARD_NEWCARD;
    }
}

/** Clear all pending events of the card's hardware. */
void _clear_event_x(void)
{
    TestEvent(ev10);
    TestEvent(ev11);
    TestEvent(ev12);
    TestEvent(ev13);
}

/**
 * Read the header of one file, in up to eight attempts.
 *
 * @param FName Name of the file on the first memory card, without the device.
 * @param pHeader Destination; its magic is spoiled when the file does not open.
 * @return 0 on success, or 1 after the last attempt failed.
 */
Sint32 Card_ReadFileHeader(char *FName, SCardHead *pHeader)
{
    Sint32 fd;
    char FileName[30];

    sprintf(FileName, "bu00:%s", FName);

    for (Sint32 i = 0; i < CARD_READ_RETRY; i++)
    {
        if ((fd = open(FileName, O_RDONLY)) == -1)
        {
            *(Uint16 *)pHeader->Magic = CARD_BAD_HEADER_MAGIC;
            Pause(1);
            Card_CheckStatus(0, 0);
        }
        else
        {
            _clear_event();
            Sint32 len = read(fd, pHeader, sizeof(SCardHead));
            close(fd);
            if (len == sizeof(SCardHead))
                return 0;
        }
    }
    return 1;
}

/**
 * Read the directory of a card, note the kind of each file and count the free blocks.
 *
 * @param cnct Memory-card connector number.
 * @param slot Memory-card slot number.
 * @return The number of free blocks on the selected card.
 */
Sint32 Card_GetDirAndFreeBlocks(Sint32 cnct, Sint32 slot)
{
    long i = 0;
    long size = 0;
    char key[32];
    DIRENTRY *d;

    for (i = 0; i < MAX_BLOCK; i++)
    {
        FileType[i] = OTHER_FILE;
    }

    sprintf(key, "bu%1d%1d:*", cnct, slot);

    i = 0;
    d = SLOT_DIR;
    if (firstfile(key, d) == d)
    {
        do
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
        } while (nextfile(d) == d);
    }

    size /= BLOCK_SIZE;
    return MAX_BLOCK - size;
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
Sint32 Card_CheckStatus(Sint32 cnct, Sint32 slot)
{
    long chan = cnct * CARD_CHANNEL_STRIDE + slot;
    Sint32 ret;

    switch (CardStatusMode)
    {
    case CARD_INFO_MODE:
        _card_info(chan);
        CardStatusMode = CARD_INFO_WAIT_MODE;
        EVENT_TIME_OUT = 0;
        CardStatus = CARDSTS_BUSY;
        break;
    case CARD_INFO_WAIT_MODE:
        ret = _card_event();
        if (ret != CARD_EVENT_PENDING)
        {
            switch (ret)
            {
            case CARD_IOE:
                CardStatusTemp = CARDSTS_OK;
                if (CardLoadFlag == 1)
                {
                    CardStatusMode = CARD_CHK_END_MODE;
                }
                else
                {
                    CardStatusMode = FORMAT_CHK_MODE;
                }
                break;
            case CARD_TIMEOUT:
                CardStatusTemp = CARDSTS_NONE;
                CardStatusMode = CARD_CHK_END_MODE;
                CardLoadFlag = 0;
                break;
            case CARD_NEWCARD:
                GHasCareerLoaded = 0;
                CardStatusTemp = CARDSTS_NEW;
                _clear_event_x();
                _card_clear(chan);
                _card_event_x();
                CardStatusMode = FORMAT_CHK_MODE;
                CardLoadFlag = 0;
                break;
            case CARD_ERROR:
            default:
                CardStatusTemp = CARDSTS_ERR;
                CardStatusMode = CARD_CHK_END_MODE;
                CardLoadFlag = 0;
                break;
            }
        }
        break;
    case FORMAT_CHK_MODE:
        _clear_event();
        _card_load(chan);
        CardStatusMode = FORMAT_WAIT_MODE;
        EVENT_TIME_OUT = 0;
        break;
    case FORMAT_WAIT_MODE:
        ret = _card_event();
        if (ret != CARD_EVENT_PENDING)
        {
            CardStatusMode = CARD_CHK_END_MODE;
            switch (ret)
            {
            case CARD_IOE:
                CardLoadFlag = 1;
                break;
            case CARD_TIMEOUT:
                CardStatusTemp = CARDSTS_NONE;
                CardLoadFlag = 0;
                break;
            case CARD_NEWCARD:
                CardStatusTemp = CARDSTS_UNFMT;
                CardLoadFlag = 0;
                break;
            case CARD_ERROR:
            default:
                CardStatusTemp = CARDSTS_ERR;
                CardLoadFlag = 0;
                break;
            }
        }
        break;
    case CARD_CHK_END_MODE:
        CardStatusMode = CARD_INFO_MODE;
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
Sint32 Card_FormatCard(Sint32 cnct, Sint32 slot)
{
    Sint32 fret;
    Sint32 ret;
    char fs[6];

    sprintf(fs, "bu%1d%1d:", cnct, slot);
    _clear_event_x();
    fret = format(fs);
    ret = _card_event_x();
    if (ret != CARD_IOE)
    {
        if (ret == CARD_TIMEOUT)
            ret = CARDSTS_NONE;
        else
            ret = CARDSTS_ERR;
    }

    if (fret == 0 && ret == CARD_IOE)
    {
        ret = CARDSTS_ERR;
    }
    return ret;
}

/**
 * Scan career saves and advance the timestamp beyond the newest entry.
 */
void Card_GetNextTimeStamp(void)
{
    SCareer TmpCareer;

    TimeStamp = 0;
    if (SyncToGoodState() != 0)
        return;

    for (Sint32 i = 0; i < MAX_BLOCK; i++)
    {
        if (FileType[i] == THPS_SAVE_FILE)
        {
            unsigned long *pTmp = (unsigned long *)Mem_New(CARD_COMPLETE_FILE_SIZE, BIGHEAP, 1);
            Card_SetSelectedFile(SLOT_DIR[i].name);
            if (Card_Load(THPS_SAVE_FILE, pTmp, 0) == 0)
            {
                TmpCareer = *(SCareer *)Card_Payload(pTmp);
                if (TimeStamp <= TmpCareer.TimeStamp)
                    TimeStamp = TmpCareer.TimeStamp + 1;
            }
            Mem_Delete(pTmp);
        }
    }
}
