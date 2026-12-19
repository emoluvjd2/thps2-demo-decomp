#ifndef COMPCHECK_H_INC_H
#define COMPCHECK_H_INC_H

#include "globals.h"

/** Write one hexadecimal digit. */
void PutHexDigit(char *p, unsigned int n);

/** Write the low byte as two hexadecimal digits. */
void PutHexByte(char *p, unsigned int n);

/** Write the low halfword as four hexadecimal digits. */
void PutHex2Byte(char *p, unsigned int n);

/** Write a word as eight hexadecimal digits. */
void PutHex4Byte(char *p, unsigned int n);

/** Mix the recorded score state into its 32-bit check value. */
Uint32 CheckSum_Calculate(Uint32 Score, Uint8 Random, int gs);

/** Encode the calculated check value into the shared eight-digit string. */
void CheckSum_Encode(Uint32 Score, Uint8 Random, int gs);

#endif // COMPCHECK_H_INC_H
