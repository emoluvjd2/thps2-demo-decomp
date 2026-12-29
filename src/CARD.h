#ifndef CARD_H
#define CARD_H

/* DIRENTRY, the card directory record, comes from the kernel header. */
#include "TYPES.h"
#include <KERNEL.H>
#include "CAREER.h"

/** Kind of file stored in a THPS memory-card slot. */
enum EFileType
{
    THPS_SAVE_FILE = 0,
    THPS_VIDEO_FILE = 1,
    THPS_VIDEO_HEADER = 2,
    OTHER_FILE = 3,
};

/** The directory has one slot per data block. Save names have room for a terminator. */
enum ECardDirectory
{
    MAX_BLOCK = 15,
    CARD_NAME_LENGTH = 10,
    CARD_NAME_SIZE = CARD_NAME_LENGTH + 1,
};

/** Fixed 512-byte header at the start of every memory card file of the game. */
struct SCardHead
{
    // The three 16x16 frames share a 16-color palette. Each byte packs two pixels.
    enum {
        TitleBytes = 64,
        ReservedBytes = 28,
        IconPaletteBytes = 16 * sizeof(Uint16),
        IconFrameBytes = 16 * 16 / 2,
    };

    char Magic[2];
    char Type;
    char BlockEntry;
    char Title[TitleBytes];
    char reserve[ReservedBytes];
    char Clut[IconPaletteBytes];
    char Icon[3][IconFrameBytes];
};

/**
 * Each stream reserves 512 bytes for SCardHead. Only the first stream
 * on a memory card gets a title and icon. The development-host writer
 * skips that step for both streams.
 *
 * A 64-byte SVideoHead follows, even for career saves. Its signed
 * checksum occupies bytes 566 and 567. The writers leave bytes 576
 * through 639 untouched. Payload data starts at byte 640.
 */
enum ECardFileLayout
{
    CARD_TITLE_CHAR_BYTES = sizeof(Uint16),
    // One transfer unit follows the card header for the video metadata.
    CARD_TRANSFER_SIZE = 128,
    CARD_HEADER_SIZE = sizeof(SCardHead) + CARD_TRANSFER_SIZE,
    // Both the write and the checksum include the entire last transfer.
    // The 2420-byte career ends 12 bytes before that boundary, so the
    // game also saves the first 12 bytes of TempPad.
    CARD_CAREER_TRANSFERS =
        (sizeof(SCareer) + CARD_TRANSFER_SIZE - 1) / CARD_TRANSFER_SIZE,
    CARD_CAREER_DATA_SIZE = CARD_CAREER_TRANSFERS * CARD_TRANSFER_SIZE,
    CARD_COMPLETE_FILE_SIZE = CARD_HEADER_SIZE + CARD_CAREER_DATA_SIZE,
};

struct SVideoHead;

/**
 * Return the video header of a file in memory. It follows the card header, in
 * saved games as well.
 */
#define Card_VideoHeader(file) ((SVideoHead *)((Uint8 *)(file) + sizeof(SCardHead)))

/** Return the career or the replay of a file in memory, which follows both headers. */
#define Card_Payload(file) ((unsigned long *)((Uint8 *)(file) + CARD_HEADER_SIZE))

/** File classification and directory record for each card directory entry. */
extern EFileType FileType[MAX_BLOCK];
extern DIRENTRY SLOT_DIR[MAX_BLOCK];

void Card_SetSelectedFile(char *pPName);
Sint32 Card_FileExists(EFileType FileType);
Sint32 Card_Write(EFileType FileType, Sint32 NumBlocks);
Sint32 Card_WriteReplayToDisk(EFileType FileType, char *save_name);
Sint32 Card_Load(EFileType FileType, unsigned long *pBuf, unsigned long *pBuf2);
Sint32 Card_LoadReplayFromCD(
    unsigned long *pBuf, unsigned long *pBuf2, char *file_name);
void Card_Init(long val);
Sint32 Card_ReadFileHeader(char *FName, SCardHead *pHeader);
Sint32 Card_GetDirAndFreeBlocks(Sint32 cnct, Sint32 slot);
Sint32 Card_CheckStatus(Sint32 cnct, Sint32 slot);
Sint32 Card_FormatCard(Sint32 cnct, Sint32 slot);

#endif // CARD_H
