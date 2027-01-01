// FONT.cpp -- Text that is queued during a frame and drawn at its end.

#include "TYPES.h"
#include "FONT.h"

#include "globals.h"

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
#include "TEXTURE.h"
#include "SANIMFRAME.h"
#include "SVIEWPORT.h"
#include "SCAMERA.h"
#include "CVECTOROPS.h"
#include "BIGFONTMAPPING.h"
#include "GPUCODES.h"

/** Entries of the queue, with the one that ends it. Nothing checks whether it is full. */
enum { STRINGBUFFERSIZE = 100 };

/** Entry of Mapping for a character that only leaves a gap, and the dash, which also draws the underscore. */
enum { NoLetter = 0xff, DashLetter = 30 };

/** Pixels between two letters, in place of a missing letter, and below which a letter gets more room. */
enum { LETTER_SPACING = 3, SPACE_WIDTH = 5, NARROW_LETTER_WIDTH = 4 };

/** Size of enlarged text in 32nds. */
enum { BigTextScale = 55 };

/** One queued string: its place, text, color and way of drawing. */
struct SString
{
    /** Set in the entry after the last one of the queue. */
    Sint32 End;
    Uint16 X;
    Uint16 Y;
    char *pString;
    Uint32 CodeBGR;
    /** Whether the text stands at Pos in the world; nothing queues such text. */
    Uint8 Is3d;
    Uint8 BigText;
    CVector Pos;
};

/** Per-frame queue of strings to draw; an entry with End set ends the queue. */
SString StringBuffer[STRINGBUFFERSIZE];

/** The letters of the small and the large font. */
static SAnimFrame *FontAnim = 0;
SAnimFrame *BigFontAnim = 0;

/** Command of a textured quad in the high byte, to which each string adds its color. */
static Uint32 CodeVal = PolyFT4Code << 24;

// clang-format off
/** Letter of the small font for each character; NoLetter leaves a gap. */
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
// clang-format on

/**
 * Append a signed number, in decimal and null-terminated, at pNumberStrings.
 *
 * @param Num  Number to write.
 */
void WriteNumber(Sint32 Num)
{
    Sint32 PrintZeros = 0;
    if (Num < 0)
    {
        Num = -Num;
        *pNumberStrings++ = '-';
    }
    for (Sint32 PowerTen = 1000000000; PowerTen > 0; PowerTen /= 10)
    {
        if (Num >= PowerTen)
        {
            Sint32 digit = Num / PowerTen;
            PrintZeros = 1;
            *pNumberStrings++ = digit + '0';
            Num -= digit * PowerTen;
        }
        else if ((PrintZeros != 0) || (PowerTen == 1))
        {
            *pNumberStrings++ = '0';
        }
    }
    *pNumberStrings++ = 0;
}

/**
 * Look up the small and large font animations.
 */
void Font_Init(void)
{
    FontAnim = Spool_FindAnim("Fontsmll");
    BigFontAnim = Spool_FindAnim("Font");
}

/** Next free entry of the queue and next free byte in NumberStrings. */
SString *BufferPos = 0;
char *pNumberStrings = 0;

/**
 * Empty the string queue and the number-string buffer for a new frame.
 */
void Font_Reset(void)
{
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
 * @param r        Red component of the text color.
 * @param g        Green component of the text color.
 * @param b        Blue component of the text color.
 * @param BigText  Nonzero to draw the glyphs enlarged.
 */
void Font_String(Uint16 X, Uint16 Y, char *pString, Uint8 r, Uint8 g, Uint8 b, Uint8 BigText)
{
    BufferPos->End = 0;
    BufferPos->X = X;
    BufferPos->Y = Y;
    BufferPos->Is3d = 0;
    BufferPos->BigText = BigText;
    BufferPos->pString = pString;
    BufferPos->CodeBGR = CodeVal | (b << 16) | (g << 8) | r;
    BufferPos++;
    BufferPos->End = 1;
}

/**
 * Format and queue a signed number for the next font-display pass.
 *
 * @param X        Screen X of the first character's left edge.
 * @param Y        Screen Y of the top of the text.
 * @param Num      Number to write in decimal.
 * @param r        Red component of the text color.
 * @param g        Green component of the text color.
 * @param b        Blue component of the text color.
 * @param BigText  Nonzero to draw the glyphs enlarged.
 */
void Font_Number(Uint16 X, Uint16 Y, Sint32 Num, Uint8 r, Uint8 g, Uint8 b, Uint8 BigText)
{
    BufferPos->End = 0;
    BufferPos->X = X;
    BufferPos->Y = Y;
    BufferPos->Is3d = 0;
    BufferPos->BigText = BigText;
    BufferPos->pString = pNumberStrings;
    BufferPos->CodeBGR = CodeVal | (b << 16) | (g << 8) | r;
    WriteNumber(Num);
    BufferPos++;
    BufferPos->End = 1;
}

/**
 * Draw every queued string. A string that stands in the world is projected
 * through the active camera, and skipped when it is too near or too far. Drawing
 * stops when the primitive buffer is full.
 */
void Font_Display(void)
{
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

    // Use the camera's rotation without its translation.
    gte_SetRotMatrix(&MikeCamera[Camera_CurrentMikeCamera].View);
    m3d_ZeroTransVector();
    camera_pos.vx = MikeCamera[Camera_CurrentMikeCamera].Position.vx << FRACBITS;
    camera_pos.vy = MikeCamera[Camera_CurrentMikeCamera].Position.vy << FRACBITS;
    camera_pos.vz = MikeCamera[Camera_CurrentMikeCamera].Position.vz << FRACBITS;

    pStringInfo = StringBuffer;
    if (pStringInfo->End != 0) return;

    do
    {
        long zed;

        CurrentChar = pStringInfo->pString;
        if (pStringInfo->Is3d)
        {
            CVector Temp;
            Uint32 y0x0;

            // Text in the world: project its position.
            Temp = (pStringInfo->Pos - camera_pos) >> FRACBITS;
            gte_ldlv0(&Temp);
            gte_rtps();

            ColourInfo = pStringInfo->CodeBGR;

            gte_stlvnl2(&zed);

            if (zed < pCurrentViewport->Hither || zed > pCurrentViewport->Yon) goto SKIP;

            gte_stsxy(&y0x0);

            LetterX = y0x0 & USHRT_MAX;
            LetterY = y0x0 >> 16;
        }
        else
        {
            // Text on the screen.
            LetterX = pStringInfo->X;
            LetterY = pStringInfo->Y;
            ColourInfo = pStringInfo->CodeBGR;
        }

        while (*CurrentChar)
        {
            char letter = *CurrentChar++;
            LetterFrame = Mapping[letter & (sizeof(Mapping) - 1)];
            if (letter == '_')
            {
                LetterFrame = Mapping['-'];
            }

            if (LetterFrame != NoLetter)
            {
                SAnimFrame *pFrame = &FontAnim[LetterFrame];
                Texture *stored = pFrame->pTexture;
                Width = pFrame->Width;
                if (Width < NARROW_LETTER_WIDTH)
                {
                    LetterX++;
                }

                apoly = (POLY_FT4 *)pPoly;
                Uint8 *newppoly = (Uint8 *)(apoly + 1);
                if (newppoly > PolyBufferEnd) return;

                pPoly = (Uint32 *)newppoly;
                apoly->tag = (sizeof(*apoly) / sizeof(Uint32) - 1) << 24;
                *(Uint32 *)&apoly->r0 = ColourInfo;

                // Copy all four UVs and the texture's palette and page.
                *(Uint32 *)&apoly->u0 = *(Uint32 *)&stored->u0;
                *(Uint32 *)&apoly->u1 = *(Uint32 *)&stored->u1;
                *(Uint32 *)&apoly->u2 = *(Uint32 *)&stored->u2;
                *(Uint16 *)&apoly->u3 = *(Uint16 *)&stored->u3;
                Width = apoly->u1 - apoly->u0;
                Height = apoly->v2 - apoly->v0;

                if (pStringInfo->BigText)
                {
                    Width = (Width * BigTextScale) >> 5;
                    Height = (Height * BigTextScale) >> 5;
                    apoly->u1--;
                    apoly->u3--;
                    apoly->v2--;
                    apoly->v3--;
                }

                if (LetterFrame == DashLetter)
                {
                    if (letter == '_')
                    {
                        setXYWH(apoly, LetterX, LetterY + 5, Width, Height);
                    }
                    else
                    {
                        setXYWH(apoly, LetterX, LetterY + 2, Width, Height);
                    }
                }
                else
                {
                    setXYWH(apoly, LetterX, LetterY, Width, Height);
                }

                if (pStringInfo->Is3d)
                {
                    addPrim(&pDoubleBuffer->OrderingTable[(zed >> 2) & (OTSIZE - 1)], apoly);
                }
                else
                {
                    addPrim(pDoubleBuffer->PanelOT, apoly);
                }

                LetterX += Width + LETTER_SPACING;
                if (Width < NARROW_LETTER_WIDTH)
                {
                    LetterX++;
                }
            }
            else
            {
                LetterX += SPACE_WIDTH;
            }
        }

    SKIP:
        pStringInfo++;
    } while (pStringInfo->End == 0);
}

// clang-format off
/** Letter of the large font for each character. 0xff is the space; 0x2a stands for those without a letter. */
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
// clang-format on

/** The numbers queued by Font_Number, as text. Nothing checks whether it is full. */
char NumberStrings[512] = {};
