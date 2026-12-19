#ifndef BMP8_INC_H
#define BMP8_INC_H

/**
 * The PS1 readers use the low 16 bits of three little-endian 32-bit fields.
 * Word indices start at the file header. The palette follows the 14-byte
 * file header and 40-byte information header.
 */
enum {
    Bmp8FileHeaderBytes = 14,
    Bmp8WidthWord = (Bmp8FileHeaderBytes + 4) / sizeof(unsigned short),
    Bmp8HeightWord = (Bmp8FileHeaderBytes + 8) / sizeof(unsigned short),
    Bmp8ColorCountWord = (Bmp8FileHeaderBytes + 32) / sizeof(unsigned short),
    Bmp8PaletteOffset = Bmp8FileHeaderBytes + 40,
    Bmp8PaletteEntryBytes = 4,
    Bmp8PaletteSize = 256
};

#endif
