#ifndef CARD_H
#define CARD_H

/* DIRENTRY, the card directory record, comes from the kernel header. */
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
    CARD_DIRECTORY_ENTRIES = 15,
    CARD_NAME_LENGTH = 10,
    CARD_NAME_SIZE = CARD_NAME_LENGTH + 1,
};

/** Fixed 512-byte header at the start of every THPS memory-card file. */
struct SCardHead
{
    // The three 16x16 frames share a 16-colour palette. Each byte packs two pixels.
    enum {
        IconPaletteBytes = 16 * sizeof(unsigned short),
        IconFrameBytes = 16 * 16 / 2,
    };

    char Magic[2];
    char Type;
    char BlockEntry;
    char Title[64];
    char reserve[28];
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
    // The player name replaces the title prefix's two-byte terminator.
    CARD_TITLE_PREFIX_SIZE = 30,
    CARD_TITLE_CHAR_BYTES = sizeof(unsigned short),
    CARD_TITLE_NAME_OFFSET = CARD_TITLE_PREFIX_SIZE - CARD_TITLE_CHAR_BYTES,
    // One transfer unit follows the card header for the video metadata.
    CARD_TRANSFER_SIZE = 128,
    CARD_HEADER_SIZE = sizeof(SCardHead) + CARD_TRANSFER_SIZE,
    // Both the write and the checksum include the entire last transfer.
    // The 2420-byte career ends 12 bytes before that boundary, so the
    // demo also saves the first 12 bytes of TempPad.
    CARD_CAREER_TRANSFERS =
        (sizeof(SCareer) + CARD_TRANSFER_SIZE - 1) / CARD_TRANSFER_SIZE,
    CARD_CAREER_DATA_SIZE = CARD_CAREER_TRANSFERS * CARD_TRANSFER_SIZE,
    CARD_COMPLETE_FILE_SIZE = CARD_HEADER_SIZE + CARD_CAREER_DATA_SIZE,
};

struct SVideoHead;

/**
 * Locate a field in a card image using a byte offset in PSX address space.
 * The writers compute both payload addresses before checking whether a
 * second stream exists. The demo also allocates only 128 bytes per replay
 * stream in Video_InitOnce. Computing an address does not extend that buffer.
 */
template <class T>
static inline T *Card_StreamAt(unsigned long *stream, unsigned long offset)
{
    const unsigned long base = reinterpret_cast<unsigned long>(stream);
    return reinterpret_cast<T *>(base + offset);
}

/** Saved games and replays both store metadata after the card header. */
static inline SVideoHead *Card_VideoHeader(unsigned long *stream)
{
    return Card_StreamAt<SVideoHead>(stream, sizeof(SCardHead));
}

/** The payload follows the complete header, including the reserved bytes. */
static inline unsigned long *Card_Payload(unsigned long *stream)
{
    return Card_StreamAt<unsigned long>(stream, CARD_HEADER_SIZE);
}

/** File classification and directory record for each card directory entry. */
extern EFileType FileType[CARD_DIRECTORY_ENTRIES];
extern DIRENTRY SLOT_DIR[CARD_DIRECTORY_ENTRIES];

void Card_SetSelectedFile(char *pPName);
int Card_FileExists(EFileType FileType);
int Card_Write(EFileType FileType, int NumBlocks);
int Card_WriteReplayToDisk(EFileType FileType, char *save_name);
int Card_Load(EFileType FileType, unsigned long *pBuf, unsigned long *pBuf2);
int Card_LoadReplayFromCD(
    unsigned long *pBuf, unsigned long *pBuf2, char *file_name);
void Card_Init(long val);
int Card_ReadFileHeader(char *FName, SCardHead *pHeader);
int Card_GetDirAndFreeBlocks(int cnct, int slot);
int Card_CheckStatus(int cnct, int slot);
int Card_FormatCard(int cnct, int slot);

#endif // CARD_H
