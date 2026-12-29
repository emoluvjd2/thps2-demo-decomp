// On-screen text: animated messages, and text drawn with the message font.
#ifndef MESS_INC_H
#define MESS_INC_H

#include "TYPES.h"

/** CLUT holding the palette of the most recently loaded font. */
extern Uint16 Clut;

/** Index of the font used by message measurement and rendering. */
extern Sint32 Current_font;

/** Selects the loaded-font renderer instead of the big font. */
extern Uint8 NewFont;

/** Number of font-table entries in use. */
extern Sint32 Num_fonts;

/**
 * One step of a message animation program: its duration, start and end scale,
 * color, angle and position, flashing and color cycling, and the offset of
 * the step that follows.
 */
struct SMessageProg {
    Uint16 Duration;
    Uint8 Semitrans;
    Uint8 Justify;
    Uint16 StartScale;
    Uint16 EndScale;
    Uint8 StartR;
    Uint8 StartG;
    Uint8 StartB;
    Uint8 EndR;
    Uint8 EndG;
    Uint8 EndB;
    Uint16 StartAngle;
    Uint16 EndAngle;
    Sint16 StartX;
    Sint16 StartY;
    Sint16 EndX;
    Sint16 EndY;
    Uint8 FlashDuration;
    Uint16 ColorCycle;
    Sint8 NextOff;

    /** Values of NextOff: throw the message away after this step, or show the step forever. */
    enum { DELETE_MESSAGE = 0, STICK = 0x7F };
};

/** One active on-screen message, linked into the pMessages list. */
struct Message {
    const char *pText;
    Uint16 T;
    Uint16 T_total;
    Sint16 xOffset;
    Sint16 yOffset;
    bool recenter;
    SMessageProg *pProg;
    Message *pNext;
    Message *pPrevious;
};

/** Head of the active intrusive message list. */
extern Message *pMessages;

/** Standard zoom-in, hold, and zoom-out message animation. */
extern SMessageProg Messprog_Zoom[5];

/** Goal/tape notification variant with color cycling enabled. */
extern SMessageProg Messprog_Goal[5];

/** Where a text of the messages is anchored. */
enum { CENTREJUSTIFY = 0, LEFTJUSTIFY = 1, RIGHTJUSTIFY = 2 };

/** Select the justification used by subsequent message draws. */
void Mess_SetTextJustify(Uint8 j);

/** Scales of a message: as large as the font has it, and half as large again. */
enum { ZOOM_FULLSIZE_SCALE = 256, ZOOM_OVERSIZE_SCALE = 384 };

/** Set the 8.8 fixed-point scale used by subsequent message draws. */
void Mess_SetScale(Sint32 scale);

/** Return the active 8.8 fixed-point message scale. */
Sint32 Mess_GetScale(void);

/** Select the ordering-table position used by subsequent message draws. */
void Mess_SetSort(Sint32 sort);

/** Set the RGB color and semitransparency used by subsequent message draws. */
void Mess_SetRGB(Uint8 r, Uint8 g, Uint8 b, Sint32 semitrans);

/** Draw one string with the active font through the panel primitive list. */
Sint32 Mess_DrawPanelText(Sint32 x, Sint32 y, const char *pMessage, Sint32 Angle, Uint32 FireRGB, Sint32 FireSquash);

/** Allocate and initialize one active message. */
Message *Mess_Message(const char *pText, SMessageProg *pProg, bool recenter, Sint16 xOffset, Sint16 yOffset);

/** Delete every active message. */
void Mess_DeleteAll(void);

/** Advance every active message animation by one frame. */
void Mess_Update(void);

/** Draw every active message. */
void Mess_Display(void);

/** Return the rendered width of a message string. */
Sint32 Mess_TextWidth(const char *pMessage);

/** Return the rendered height of a message string. */
Sint32 Mess_TextHeight(const char *pMessage);

/** Return the rendered height above the active font baseline. */
Sint32 Mess_TextHeightAboveBaseline(const char *pMessage);

/** Draw one message string with the active font and render state. */
Sint32 Mess_DrawText(Sint32 x, Sint32 y, const char *pMessage, Sint32 DrawSolid, Uint32 FireRGB, Sint32 FireSquash, bool IsPanel);

/** Load a font from an already-resident file buffer. */
Sint32 Mess_LoadFont(char *filename, char *file_buffer, Sint32 char_sep, Sint32 shadow_offset, Sint32 width);

/** Load a font file and install it. */
Sint32 Mess_LoadFont(char *filename, Sint32 char_sep, Sint32 shadow_offset, Sint32 width);

/** Release the currently loaded font. */
void Mess_UnloadFont(void);

/** Select the active font by table index. */
void Mess_SetCurrentFont(Sint32 Font);

/** Select the active font by the name it was loaded with. */
void Mess_SetCurrentFont(char *font_name);

/** Set the active font's 8.8 fixed-point scale. */
void Mess_SetFontScale(Uint32 scale);

/** Return the active font's 8.8 fixed-point scale. */
Sint32 Mess_GetFontScale(void);

#endif // MESS_INC_H
