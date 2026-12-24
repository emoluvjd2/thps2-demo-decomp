// Immediate-mode debug font queue and renderer.

#include "TYPES.h"
#include "FONT.h"

#include "globals.h"

// Camera selection and display-buffer globals
#include "CAMERASELECTION.h"
#include "PDOUBLEBUFFER.h"
#include "MAIN.h"
#include "DB.h"
#include <STDDEF.H>
#include <LIMITS.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include <LIBGPU.H>
#include <MEMORY.H>
#include "PLACEMENT.h"
#include "TEXTURE.h"
#include "SANIMFRAME.h"
#include "SVIEWPORT.h"
#include "SCAMERA.h"
#include "CVECTOROPS.h"
#include "BIGFONTMAPPING.h"

struct SDoubleBuffer;
struct SViewport;

/** One queued font string: position, text, packed colour and draw options. */
struct SString {
    /** Leaves the entry uninitialized. */
    SString() {}

    Sint32 End;
    Uint16 X;
    Uint16 Y;
    char *pString;
    Uint32 CodeBGR;
    Uint8 Is3d;
    Uint8 BigText;
    struct CVector Pos;
};

struct tag_S_Pal;

/** Per-frame queue of strings to draw; an entry with End set ends the queue. */
SString StringBuffer[100];

/**
 * Glyph animations for the small and large fonts, and the textured-quad
 * primitive code combined with each queued string's colour.
 */
static SAnimFrame *FontAnim = 0;
SAnimFrame *BigFontAnim = 0;
enum { TexturedQuadCode = 0x2C };
static Uint32 CodeVal = TexturedQuadCode << 24;

// Globals

/** Character-to-frame mapping for the small font. */
Uint8 Mapping[128] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0x1d, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x1b, 0x1e, 0x1a, 0xff,
    0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
    0x27, 0x28, 0xff, 0xff, 0xff, 0xff, 0xff, 0x1c,
    0xff, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
    0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e,
    0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16,
    0x17, 0x18, 0x19, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
    0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e,
    0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16,
    0x17, 0x18, 0x19, 0xff, 0xff, 0xff, 0xff, 0xff,
};

// Functions

/**
 * Append a signed number, in decimal and null-terminated, at pNumberStrings.
 *
 * @param Num  Number to write.
 */
void WriteNumber(Sint32 Num) {
    Sint32 PrintZeros = 0;
    if (Num < 0) {
        Num = -Num;
        *pNumberStrings++ = '-';
    }
    Sint32 PowerTen = 1000000000;
    do {
        if (Num >= PowerTen) {
            Sint32 digit = Num / PowerTen;
            PrintZeros = 1;
            *pNumberStrings++ = digit + '0';
            Num = Num - digit * PowerTen;
        } else if ((PrintZeros != 0) || (PowerTen == 1)) {
            *pNumberStrings++ = '0';
        }
        PowerTen = PowerTen / 10;
    } while (PowerTen > 0);
    *pNumberStrings++ = 0;
}

/**
 * Look up the small and large font animations.
 */
void Font_Init(void) {
    FontAnim = Spool_FindAnim("Fontsmll");
    BigFontAnim = Spool_FindAnim("Font");
}

/** Next command slot and next decimal string byte in the current frame. */
SString *BufferPos = 0;
char *pNumberStrings = 0;

/**
 * Empty the string queue and the number-string buffer for a new frame.
 */
void Font_Reset(void) {
    BufferPos = StringBuffer;
    StringBuffer[0].End = 1;
    pNumberStrings = NumberStrings;
}

/**
 * Queue a string for the next font-display pass.
 *
 * @param X        Screen X of the first character's left edge.
 * @param Y        Screen Y of the top of the text.
 * @param pString  Null-terminated text; storage must remain valid this frame.
 * @param r        Red component of the text colour.
 * @param g        Green component of the text colour.
 * @param b        Blue component of the text colour.
 * @param BigText  Nonzero to draw the glyphs enlarged.
 */
void Font_String(Uint16 X, Uint16 Y, char *pString,
                 Uint8 r, Uint8 g, Uint8 b,
                 Uint8 BigText) {
    BufferPos->End = 0;
    BufferPos->X = X;
    BufferPos->Y = Y;
    BufferPos->Is3d = 0;
    BufferPos->BigText = BigText;
    BufferPos->pString = pString;
    BufferPos->CodeBGR = CodeVal |
                         (b << 16) |
                         (g << 8) | r;
    BufferPos++;
    BufferPos->End = 1;
}

/**
 * Format and queue a signed number for the next font-display pass.
 *
 * @param X        Screen X of the first character's left edge.
 * @param Y        Screen Y of the top of the text.
 * @param Num      Number to write in decimal.
 * @param r        Red component of the text colour.
 * @param g        Green component of the text colour.
 * @param b        Blue component of the text colour.
 * @param BigText  Nonzero to draw the glyphs enlarged.
 */
void Font_Number(Uint16 X, Uint16 Y, Sint32 Num,
                 Uint8 r, Uint8 g, Uint8 b,
                 Uint8 BigText) {
    BufferPos->End = 0;
    BufferPos->X = X;
    BufferPos->Y = Y;
    BufferPos->Is3d = 0;
    BufferPos->BigText = BigText;
    BufferPos->pString = pNumberStrings;
    BufferPos->CodeBGR = CodeVal |
                         (b << 16) |
                         (g << 8) | r;
    WriteNumber(Num);
    BufferPos++;
    BufferPos->End = 1;
}

/**
 * Draw every queued string, projecting 3D strings through the active camera.
 *
 * 3D strings outside the viewport's depth range are skipped. Drawing stops
 * when the primitive buffer is full.
 */
void Font_Display(void) {
    SString *pStringInfo;
    char *CurrentChar;
    POLY_FT4 *apoly;
    Sint32 LetterFrame;
    Sint32 Width;
    Sint32 Height;
    Sint32 LetterX;
    Sint32 LetterY;
    CVector camera_pos;
    Uint32 ColourInfo;

    enum { PositionFractionBits = 12 };

    // Load the active camera's view rotation without its translation.
    gte_SetRotMatrix(&MikeCamera[Camera_CurrentMikeCamera].View);
    gte_ZeroTransVector();
    camera_pos.vx =
        MikeCamera[Camera_CurrentMikeCamera].Position.vx * ONE;
    camera_pos.vy =
        MikeCamera[Camera_CurrentMikeCamera].Position.vy * ONE;
    camera_pos.vz =
        MikeCamera[Camera_CurrentMikeCamera].Position.vz * ONE;

    for (pStringInfo = StringBuffer; pStringInfo->End == 0; ++pStringInfo) {
        long zed;

        CurrentChar = pStringInfo->pString;
        if (pStringInfo->Is3d) {
            CVector Temp;
            Uint32 y0x0;

            // 3D text: transform position to screen coordinates
            Temp = (pStringInfo->Pos - camera_pos) >> PositionFractionBits;

            // Load vector into GTE and run RTPS
            gte_ldlv0(&Temp);
            gte_rtps();

            ColourInfo = pStringInfo->CodeBGR;

            // Sort by the projected MAC3 depth.
            gte_stlvnl2(&zed);

            if (zed < pCurrentViewport->Hither || zed > pCurrentViewport->Yon)
                continue;

            // Read the projected screen coordinate only after depth clipping.
            gte_stsxy(&y0x0);

            LetterX = y0x0 & USHRT_MAX;
            LetterY = y0x0 >> 16;
        } else {
            // 2D text
            LetterX = pStringInfo->X;
            LetterY = pStringInfo->Y;
            ColourInfo = pStringInfo->CodeBGR;
        }

        while (*CurrentChar) {
            char letter;

            letter = *CurrentChar++;
            LetterFrame = Mapping[letter & (sizeof(Mapping) - 1)];
            if (letter == '_') {
                LetterFrame = Mapping['-'];
            }

            if (LetterFrame != UCHAR_MAX) {
                SAnimFrame *pFrame;
                Texture *stored;
                Uint8 *newppoly;

                pFrame = &FontAnim[LetterFrame];
                stored = pFrame->pTexture;
                Width = pFrame->Width;
                if (Width < 4) {
                    LetterX++;
                }

                // Claim the next POLY_FT4 from the primitive buffer, stopping
                // if it would run past the end.
                apoly = (POLY_FT4 *)pPoly;
                newppoly = (Uint8 *)(apoly + 1);
                if (newppoly > PolyBufferEnd) return;

                apoly = new (apoly) POLY_FT4;

                // The first word after the DMA tag holds the RGB bytes and GPU command.
                Uint32 &command = pPoly[1];
                const Uint32 packetWords = sizeof(*apoly) / sizeof(*pPoly);
                pPoly += packetWords;
                apoly->tag = (packetWords - 1) << 24;
                command = ColourInfo;

                // Copy all four UVs and the texture's palette and page.
                memcpy(&apoly->u0, &stored->u0, sizeof(Uint32));
                memcpy(&apoly->u1, &stored->u1, sizeof(Uint32));
                memcpy(&apoly->u2, &stored->u2, sizeof(Uint32));
                memcpy(&apoly->u3, &stored->u3, sizeof(Uint16));
                Width = apoly->u1 - apoly->u0;
                Height = apoly->v2 - apoly->v0;

                if (pStringInfo->BigText) {
                    Width = (Width * 55) >> 5;
                    Height = (Height * 55) >> 5;
                    apoly->u1--;
                    apoly->u3--;
                    apoly->v2--;
                    apoly->v3--;
                }

                if (LetterFrame == 30) {
                    if (letter == '_') {
                        setXYWH(apoly, LetterX, LetterY + 5, Width, Height);
                    } else {
                        setXYWH(apoly, LetterX, LetterY + 2, Width, Height);
                    }
                } else {
                    setXYWH(apoly, LetterX, LetterY, Width, Height);
                }

                if (pStringInfo->Is3d) {
                    addPrim(
                        &pDoubleBuffer->OrderingTable[
                            (zed >> 2) & (DbViewportEntries - 1)],
                        apoly);
                } else {
                    addPrim(pDoubleBuffer->PanelOT, apoly);
                }

                LetterX += Width + 3;
                if (Width < 4) {
                    LetterX++;
                }
            } else {
                LetterX += 5;
            }
        }
    }
}

/** Character-to-frame mapping for the large message font. */
Uint8 BigFont_Mapping[256] = {
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0xff, 0x2c, 0x2a, 0x2a, 0x2a, 0x02, 0x2a, 0x30,
    0x2a, 0x2a, 0x2a, 0x01, 0x2a, 0x32, 0x31, 0x2a,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
    0x28, 0x29, 0x2a, 0x2a, 0x2a, 0x35, 0x2a, 0x2a,
    0x2a, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c,
    0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14,
    0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c,
    0x1d, 0x1e, 0x1f, 0x2a, 0x2a, 0x2a, 0x2a, 0x00,
    0x2a, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c,
    0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14,
    0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c,
    0x1d, 0x1e, 0x1f, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x14, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2b, 0x2a, 0x2a, 0x2a, 0x03, 0x2a, 0x2a, 0x2a,
    0x2e, 0x2d, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2f, 0x2a, 0x04, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x05, 0x2a, 0x2a, 0x2a,
    0x2b, 0x2a, 0x2a, 0x2a, 0x03, 0x2a, 0x2a, 0x2a,
    0x2e, 0x2d, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x2f, 0x2a, 0x04, 0x2a,
    0x2a, 0x2a, 0x2a, 0x2a, 0x05, 0x2a, 0x2a, 0x2a,
};

/** Scratch storage for decimal strings queued by Font_Number. */
char NumberStrings[512] = {};
