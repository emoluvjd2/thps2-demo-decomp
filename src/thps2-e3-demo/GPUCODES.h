// Command codes and colors of the GPU's primitives.
#ifndef GPUCODES_INC_H
#define GPUCODES_INC_H

#define THPS2_GPUCODES_H

/**
 * Codes of the primitives, in the byte above their first color. LIBGPU.H sets
 * the same ones by name: setPolyF3 and so on.
 */
enum {
    PolyF3Code = 0x20,
    PolyFT3Code = 0x24,
    PolyF4Code = 0x28,
    PolyFT4Code = 0x2C,
    PolyG3Code = 0x30,
    PolyGT3Code = 0x34,
    PolyG4Code = 0x38,
    PolyGT4Code = 0x3C,
    LineF2Code = 0x40,
    LineF4Code = 0x4C,
    LineG2Code = 0x50,
    TileCode = 0x60,
    Tile1Code = 0x68,
    /** Added to a code: the primitive is semi-transparent. */
    SemiTransparentCode = 2
};

/** Bits of a texture page that say how its semi-transparent colors mix with what is behind them. */
enum { BlendMask = 3 << 5 };

/** The three bytes of a packed color, and the gray that leaves a texture as it is. */
enum { RGBMask = 0xFFFFFF, NeutralColor = 0x808080 };

/** Command word that sets the texture window, as _get_tw of LIBGPU.H makes it. */
#define TEXTURE_WINDOW_COMMAND 0xE2000000

#endif // GPUCODES_INC_H
