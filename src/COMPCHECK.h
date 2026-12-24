#ifndef COMPCHECK_INC_H
#define COMPCHECK_INC_H

// MAIN.cpp owns these definitions. Other units use MAIN.h.
#include "MAIN.h"
#include "TYPES.h"

/** The end-of-level score code holds eight letters followed by a terminator. */
char Code_String[9] = "12345678";

/** Sixteen letters used as the digits of the encoded check string. */
char HexDigits[17] = "ABCFHJKLMNPSTVXY";

/** Write one digit using the score alphabet. */
void PutHexDigit(char *p, Uint32 n)
{
    *p = HexDigits[n];
}

/** Write the low byte as two score letters. */
void PutHexByte(char *p, Uint32 n)
{
    PutHexDigit(p, n >> 4);
    PutHexDigit(p + 1, n & 0xF);
}

/** Write the low halfword as four score letters. */
void PutHex2Byte(char *p, Uint32 n)
{
    PutHexByte(p, n >> 8);
    PutHexByte(p + 2, n & 0xFF);
}

/** Write a complete word as eight score letters. */
void PutHex4Byte(char *p, Uint32 n)
{
    PutHex2Byte(p, n >> 16);
    PutHex2Byte(p + 4, n & 0xFFFF);
}

static const Uint32 CHECKSUM_RANDOM_MULTIPLIER = 62061;
static const Uint32 CHECKSUM_POLYNOMIAL = 0x4517215A;
static const Uint32 CHECKSUM_VALUE_MASK = 0xFFFFFE00;
static const Uint32 CHECKSUM_GS_BIT = 0x100;
static const Uint32 CHECKSUM_FINAL_XOR = 0xAF350F23;

/**
 * Mix score state into the game's 32-bit check value.
 *
 * @param Score Score value.
 * @param Random Random byte embedded in the result.
 * @param gs Flag printed as gs by the end-of-level menu.
 * @return Encoded check value.
 */
Uint32 CheckSum_Calculate(Uint32 Score, Uint8 Random, Sint32 gs)
{
    Uint32 c = 0;
    Uint32 x = Score ^ (Random * CHECKSUM_RANDOM_MULTIPLIER);
    for (Sint32 i = 0; i < 32; ++i)
    {
        c = (c << 1) | (c >> 31);
        if (x & 1)
            c ^= CHECKSUM_POLYNOMIAL;
        x >>= 1;
    }

    c &= CHECKSUM_VALUE_MASK;
    c |= Random;
    if (gs)
        c ^= CHECKSUM_GS_BIT;
    c ^= CHECKSUM_FINAL_XOR;
    return c;
}

/** Calculate the check value and write its eight score letters. */
void CheckSum_Encode(Uint32 Score, Uint8 Random, Sint32 gs)
{
    const Uint32 check = CheckSum_Calculate(Score, Random, gs);
    PutHex4Byte(Code_String, check);
}

#endif // COMPCHECK_INC_H
