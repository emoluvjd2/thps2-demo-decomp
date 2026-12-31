// Layout of the game's files on a memory card.
#ifndef CARD_H
#define CARD_H

/* DIRENTRY, the card directory record, comes from the kernel header. */
#include "TYPES.h"
#include <KERNEL.H>
#include "CAREER.h"

/** A card's directory has one entry for each of its data blocks. */
enum { MAX_BLOCKS = 15 };

/** Letters in a name for a file, and the bytes that hold it. */
enum { CARD_NAME_LENGTH = 10, CARD_NAME_SIZE = CARD_NAME_LENGTH + 1 };

/** Name that the title of the next file gets, padded with spaces. */
extern char SaveGameName[CARD_NAME_SIZE];

/** The value of SCardHead::Type for one icon image, and the bytes of a character of a title. */
enum { CARD_ICON_TYPE = 0x11, CARD_TITLE_CHAR_BYTES = sizeof(Uint16) };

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

/** Sizes of the parts of a file. */
enum ECardFileLayout {
    // The card reads and writes whole transfers.
    CARD_TRANSFER_SIZE = 128,
    // Bytes of the career, rounded up to whole transfers.
    CARD_CAREER_TRANSFERS = (sizeof(SCareer) + CARD_TRANSFER_SIZE - 1) / CARD_TRANSFER_SIZE,
    CARD_CAREER_DATA_SIZE = CARD_CAREER_TRANSFERS * CARD_TRANSFER_SIZE
};

/** Return the replay header that follows the header of a memory card file. */
#define Card_VideoHeader(file) ((SVideoHead *)((Uint8 *)(file) + sizeof(SCardHead)))

/** Kind of file stored in a THPS memory-card slot. */
enum EFileType {
    THPS_SAVE_FILE = 0,
    THPS_VIDEO_FILE = 1,
    THPS_VIDEO_HEADER = 2,
    OTHER_FILE = 3,
};

#endif // CARD_H
