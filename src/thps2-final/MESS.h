// On-screen text: animated messages, and text drawn with the message font.
#ifndef MESS_INC_H
#define MESS_INC_H

#include "TYPES.h"

struct Font;

/** The font that Mess_DrawText draws with. */
extern Font GMessFont;

/**
 * One step of a message animation program: its duration, start and end scale,
 * color, angle and position, flashing and color cycling, and the offset of
 * the step that follows.
 */
struct SMessageProg
{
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
struct Message
{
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

/** Standard zoom-in, hold, and zoom-out message animation. */
extern SMessageProg Messprog_Zoom[5];

/** Goal/tape notification variant with color cycling enabled. */
extern SMessageProg Messprog_Goal[5];

/** Where a text of the messages is anchored. */
enum { CENTREJUSTIFY = 0, LEFTJUSTIFY = 1, RIGHTJUSTIFY = 2 };

/** Select the justification used by subsequent message draws. */
void Mess_SetTextJustify(Uint8 j);

/** Steps of one pulse of a text's color, two for each vertical blank. */
enum { PulsePeriod = 60 };

/** Scales of a message: as large as the font has it, and half as large again. */
enum { ZOOM_FULLSIZE_SCALE = 256, ZOOM_OVERSIZE_SCALE = 384 };

/** Set the 8.8 fixed-point scale used by subsequent message draws. */
void Mess_SetScale(Sint32 scale);

/** Return the active 8.8 fixed-point message scale. */
Sint32 Mess_GetScale(void);

/** Remember a sorting depth, which the message font does not use. */
void Mess_SetSort(Sint32 sort);

/** Set the color used by subsequent message draws; the semitransparency has no effect. */
void Mess_SetRGB(Uint8 r, Uint8 g, Uint8 b, Sint32 semitrans);

/** Draw text over the panel, which is where all text goes. */
Sint32 Mess_DrawPanelText(Sint32 x, Sint32 y, const char *pMessage, Sint32 Angle);

/** Allocate and initialize one active message. */
Message *Mess_Message(const char *pText, SMessageProg *pProg, bool recenter, Sint16 xOffset, Sint16 yOffset);

/** Delete the message showing the given text buffer. */
void Mess_DeleteMessage(char *pText);

/** Delete every active message. */
void Mess_DeleteAll(void);

/** Advance every active message animation by one frame. */
void Mess_Update(void);

/** Draw every active message. */
void Mess_Display(void);

/** Draw text with the message font. The angle has no effect. */
Sint32 Mess_DrawText(Sint32 x, Sint32 y, const char *pMessage, Sint32 Angle);

/** Load a font file and make it the message font. */
Sint32 Mess_LoadFont(char *filename, Sint32 char_sep, Sint32 shadow_offset, Sint32 width);

/** Release the message font. */
void Mess_UnloadFont(void);

/** Would choose the font of the messages; it is empty, as there is only one. */
void Mess_SetCurrentFont(Sint32 Font);

#endif // MESS_INC_H
