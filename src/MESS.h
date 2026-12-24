// Message animation programs, font and message-list state, and the text
// measurement, drawing and font functions of MESS.cpp.
#ifndef MESS_INC_H
#define MESS_INC_H

#include "TYPES.h"

/** CLUT holding the palette of the most recently loaded font. */
extern Uint16 Clut;

/** Index of the font used by message measurement and rendering. */
extern Sint32 Current_font;

/** Selects the loaded-font renderer instead of the legacy big font. */
extern Uint8 NewFont;

/** Number of font-table entries in use. */
extern Sint32 Num_fonts;

/**
 * One step of a message animation program: its duration, start and end scale,
 * colour, angle and position, flashing and colour cycling, and the offset of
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
};

/** One active on-screen message, linked into the pMessages list. */
struct Message {
    char *pText;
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

/** Select the justification used by subsequent message draws. */
void Mess_SetTextJustify(Uint8 justify);

/** Set the 8.8 fixed-point scale used by subsequent message draws. */
void Mess_SetScale(Sint32 scale);

/** Return the active 8.8 fixed-point message scale. */
Sint32 Mess_GetScale(void);

/** Select the ordering-table position used by subsequent message draws. */
void Mess_SetSort(Sint32 sort);

/** Set the RGB color and semitransparency used by subsequent message draws. */
void Mess_SetRGB(Uint8 red, Uint8 green, Uint8 blue,
                 Sint32 semitrans);

/** Draw one string with the active font through the panel primitive list. */
Sint32 Mess_DrawPanelText(Sint32 x, Sint32 y, const char *message, Sint32 angle,
                       Uint32 fireRGB, Sint32 fireSquash);

/** Allocate and initialize one active message. */
Message *Mess_Message(const char *text, SMessageProg *program,
                      bool recenter, Sint16 xOffset, Sint16 yOffset);

/** Delete every active message. */
void Mess_DeleteAll(void);

/** Advance every active message animation by one frame. */
void Mess_Update(void);

/** Draw every active message. */
void Mess_Display(void);

/** Return the rendered width of a message string. */
Sint32 Mess_TextWidth(const char *message);

/** Return the rendered height of a message string. */
Sint32 Mess_TextHeight(const char *message);

/** Return the rendered height above the active font baseline. */
Sint32 Mess_TextHeightAboveBaseline(const char *message);

/** Draw one message string with the active font and render state. */
Sint32 Mess_DrawText(Sint32 x, Sint32 y, const char *message, Sint32 drawSolid,
                  Uint32 fireRGB, Sint32 fireSquash, bool isPanel);

/** Load a font from an already-resident file buffer. */
Sint32 Mess_LoadFont(char *filename, char *fileBuffer, Sint32 charSeparation,
                  Sint32 shadowOffset, Sint32 width);

/** Load a font file and install it. */
Sint32 Mess_LoadFont(char *filename, Sint32 charSeparation,
                  Sint32 shadowOffset, Sint32 width);

/** Release the currently loaded font. */
void Mess_UnloadFont(void);

/** Select the active font by table index. */
void Mess_SetCurrentFont(Sint32 font);

/** Select the active font by filename. */
void Mess_SetCurrentFont(char *fontName);

/** Set the active font's 8.8 fixed-point scale. */
void Mess_SetFontScale(Uint32 scale);

/** Return the active font's 8.8 fixed-point scale. */
Sint32 Mess_GetFontScale(void);

#endif // MESS_INC_H
