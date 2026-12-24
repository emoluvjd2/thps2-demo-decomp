// Message animation programs, font and message-list state, and the text
// measurement, drawing and font functions of MESS.cpp.
#ifndef MESS_INC_H
#define MESS_INC_H

#include "TYPES.h"

/** CLUT holding the palette of the most recently loaded font. */
extern u16 Clut;

/** Index of the font used by message measurement and rendering. */
extern s32 Current_font;

/** Selects the loaded-font renderer instead of the legacy big font. */
extern u8 NewFont;

/** Number of font-table entries in use. */
extern s32 Num_fonts;

/**
 * One step of a message animation program: its duration, start and end scale,
 * colour, angle and position, flashing and colour cycling, and the offset of
 * the step that follows.
 */
struct SMessageProg {
    u16 Duration;
    u8 Semitrans;
    u8 Justify;
    u16 StartScale;
    u16 EndScale;
    u8 StartR;
    u8 StartG;
    u8 StartB;
    u8 EndR;
    u8 EndG;
    u8 EndB;
    u16 StartAngle;
    u16 EndAngle;
    s16 StartX;
    s16 StartY;
    s16 EndX;
    s16 EndY;
    u8 FlashDuration;
    u16 ColorCycle;
    s8 NextOff;
};

/** One active on-screen message, linked into the pMessages list. */
struct Message {
    char *pText;
    u16 T;
    u16 T_total;
    s16 xOffset;
    s16 yOffset;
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
void Mess_SetTextJustify(u8 justify);

/** Set the 8.8 fixed-point scale used by subsequent message draws. */
void Mess_SetScale(s32 scale);

/** Return the active 8.8 fixed-point message scale. */
s32 Mess_GetScale(void);

/** Select the ordering-table position used by subsequent message draws. */
void Mess_SetSort(s32 sort);

/** Set the RGB color and semitransparency used by subsequent message draws. */
void Mess_SetRGB(u8 red, u8 green, u8 blue,
                 s32 semitrans);

/** Draw one string with the active font through the panel primitive list. */
s32 Mess_DrawPanelText(s32 x, s32 y, const char *message, s32 angle,
                       u32 fireRGB, s32 fireSquash);

/** Allocate and initialize one active message. */
Message *Mess_Message(const char *text, SMessageProg *program,
                      bool recenter, s16 xOffset, s16 yOffset);

/** Delete every active message. */
void Mess_DeleteAll(void);

/** Advance every active message animation by one frame. */
void Mess_Update(void);

/** Draw every active message. */
void Mess_Display(void);

/** Return the rendered width of a message string. */
s32 Mess_TextWidth(const char *message);

/** Return the rendered height of a message string. */
s32 Mess_TextHeight(const char *message);

/** Return the rendered height above the active font baseline. */
s32 Mess_TextHeightAboveBaseline(const char *message);

/** Draw one message string with the active font and render state. */
s32 Mess_DrawText(s32 x, s32 y, const char *message, s32 drawSolid,
                  u32 fireRGB, s32 fireSquash, bool isPanel);

/** Load a font from an already-resident file buffer. */
s32 Mess_LoadFont(char *filename, char *fileBuffer, s32 charSeparation,
                  s32 shadowOffset, s32 width);

/** Load a font file and install it. */
s32 Mess_LoadFont(char *filename, s32 charSeparation,
                  s32 shadowOffset, s32 width);

/** Release the currently loaded font. */
void Mess_UnloadFont(void);

/** Select the active font by table index. */
void Mess_SetCurrentFont(s32 font);

/** Select the active font by filename. */
void Mess_SetCurrentFont(char *fontName);

/** Set the active font's 8.8 fixed-point scale. */
void Mess_SetFontScale(u32 scale);

/** Return the active font's 8.8 fixed-point scale. */
s32 Mess_GetFontScale(void);

#endif // MESS_INC_H
