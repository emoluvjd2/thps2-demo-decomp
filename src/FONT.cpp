// Immediate-mode debug font queue and renderer.

#include "FONT.h"

#include "globals.h"

// Camera selection and display-buffer globals
#include "CAMERASELECTION.h"
#include "PDOUBLEBUFFER.h"
#include "MAIN.h"
#include "DB.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include <LIBGPU.H>
#include "TEXTURE.h"
#include "SANIMFRAME.h"
#include "SVIEWPORT.h"
#include "SCAMERA.h"
#include "SPOOL.h"
#include "CVECTOROPS.h"
#include "BIGFONTMAPPING.h"

struct SDoubleBuffer;
struct SViewport;

/** One queued font string: position, text, packed colour and draw options. */
struct SString {
    /** Leaves the entry uninitialized. */
    SString() {}

    int End;
    unsigned short X;
    unsigned short Y;
    char *pString;
    unsigned int CodeBGR;
    unsigned char Is3d;
    unsigned char BigText;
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
static unsigned int CodeVal = 0x2c000000;

// Externals

/** Copy the packed color and UV words into one Psy-Q font primitive. */
static inline void Font_SetPolyAppearance(POLY_FT4 *apoly,
                                          const Texture *stored,
                                          unsigned int ColourInfo)
{
    *(unsigned int *)&apoly->r0 = ColourInfo;
    *(unsigned int *)&apoly->u0 =
        *(const unsigned int *)&stored->u0;
    *(unsigned int *)&apoly->u1 =
        *(const unsigned int *)&stored->u1;
    *(unsigned int *)&apoly->u2 =
        *(const unsigned int *)&stored->u2;
    *(unsigned short *)&apoly->u3 =
        *(const unsigned short *)&stored->u3;
}

// Globals

/** Character-to-frame mapping for the small font. */
unsigned char Mapping[128] = {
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
 * Address:   0x8004D580
 * WriteNumber(int)
 *
 * @param Num  Number to write.
 */
void WriteNumber(int Num) {
    int PrintZeros = 0;
    if (Num < 0) {
        Num = -Num;
        *pNumberStrings++ = '-';
    }
    int PowerTen = 1000000000;
    do {
        if (Num >= PowerTen) {
            int digit = Num / PowerTen;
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
 *
 * Address:   0x8004D65C
 * Font_Init(void)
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
 *
 * Address:   0x8004D690
 * Font_Reset(void)
 */
void Font_Reset(void) {
    BufferPos = StringBuffer;
    StringBuffer[0].End = 1;
    pNumberStrings = NumberStrings;
}

/**
 * Queue a string for the next font-display pass.
 *
 * Address:   0x8004D6B8
 * Font_String(unsigned short, unsigned short, char *, unsigned char, unsigned char, unsigned char, unsigned char)
 *
 * @param X        Screen X of the first character's left edge.
 * @param Y        Screen Y of the top of the text.
 * @param pString  Null-terminated text; storage must remain valid this frame.
 * @param r        Red component of the text colour.
 * @param g        Green component of the text colour.
 * @param b        Blue component of the text colour.
 * @param BigText  Nonzero to draw the glyphs enlarged.
 */
void Font_String(unsigned short X, unsigned short Y, char *pString,
                 unsigned char r, unsigned char g, unsigned char b,
                 unsigned char BigText) {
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
 * Address:   0x8004D71C
 * Font_Number(unsigned short, unsigned short, int, unsigned char, unsigned char, unsigned char, unsigned char)
 *
 * @param X        Screen X of the first character's left edge.
 * @param Y        Screen Y of the top of the text.
 * @param Num      Number to write in decimal.
 * @param r        Red component of the text colour.
 * @param g        Green component of the text colour.
 * @param b        Blue component of the text colour.
 * @param BigText  Nonzero to draw the glyphs enlarged.
 */
void Font_Number(unsigned short X, unsigned short Y, int Num,
                 unsigned char r, unsigned char g, unsigned char b,
                 unsigned char BigText) {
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
 *
 * Address:   0x8004D7A0
 * Font_Display(void)
 */
void Font_Display(void) {
    SString *pStringInfo;
    char *CurrentChar;
    POLY_FT4 *apoly;
    int LetterFrame;
    int Width;
    int Height;
    int LetterX;
    int LetterY;
    CVector camera_pos;
    unsigned int ColourInfo;

    // Load the active camera's view rotation without its translation.
    gte_SetRotMatrix(&MikeCamera[Camera_CurrentMikeCamera].View);
    gte_ZeroTransVector();
    pStringInfo = StringBuffer;
    camera_pos.vx =
        MikeCamera[Camera_CurrentMikeCamera].Position.vx << 12;
    camera_pos.vy =
        MikeCamera[Camera_CurrentMikeCamera].Position.vy << 12;
    camera_pos.vz =
        MikeCamera[Camera_CurrentMikeCamera].Position.vz << 12;

    // Check first entry: if End != 0, nothing to display
    if (pStringInfo->End != 0) return;

    do {
        long zed;

        CurrentChar = pStringInfo->pString;
        if (pStringInfo->Is3d) {
            CVector Temp;
            unsigned int y0x0;

            // 3D text: transform position to screen coordinates
            Temp = (pStringInfo->Pos - camera_pos) >> 12;

            // Load vector into GTE and run RTPS
            gte_ldlv0(&Temp);
            gte_rtps();

            ColourInfo = pStringInfo->CodeBGR;

            // Sort by the projected MAC3 depth.
            gte_stlvnl2(&zed);

            // Depth clip check
            if (zed < pCurrentViewport->Hither) goto SKIP;
            if (pCurrentViewport->Yon < zed) goto SKIP;

            // Read the projected screen coordinate only after depth clipping.
            gte_stsxy(&y0x0);

            LetterX = y0x0 & 0xffff;
            LetterY = y0x0 >> 16;
        } else {
            // 2D text
            LetterX = pStringInfo->X;
            LetterY = pStringInfo->Y;
            ColourInfo = pStringInfo->CodeBGR;
        }

        // Check if string is empty
        if (*CurrentChar == 0) goto SKIP;

        do {
            char letter;

            letter = *CurrentChar++;
            LetterFrame = Mapping[letter & 0x7f];
            if (letter == '_') {
                LetterFrame = Mapping['-' & 0x7f];
            }

            if (LetterFrame != 0xff) {
                SAnimFrame *pFrame;
                Texture *stored;
                unsigned char *newppoly;

                pFrame = &FontAnim[LetterFrame];
                stored = pFrame->pTexture;
                Width = pFrame->Width;
                if (Width < 4) {
                    LetterX++;
                }

                // Claim the next POLY_FT4 from the primitive buffer, stopping
                // if it would run past the end.
                apoly = (POLY_FT4 *)pPoly;
                newppoly = (unsigned char *)(apoly + 1);
                if (newppoly > PolyBufferEnd) return;

                pPoly = (unsigned int *)newppoly;
                apoly->tag = 0x09000000;
                Font_SetPolyAppearance(apoly, stored, ColourInfo);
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
                            (zed >> 2) & 0xfff],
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
        } while (*CurrentChar != 0);

    SKIP:
        pStringInfo++;
    } while (pStringInfo->End == 0);
}

/** Character-to-frame mapping for the large message font. */
unsigned char BigFont_Mapping[256] = {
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
