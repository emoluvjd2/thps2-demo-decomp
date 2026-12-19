// Message animation programs, font and message-list state, and the text
// measurement, drawing and font functions of MESS.cpp.
#ifndef MESS_INC_H
#define MESS_INC_H

/** CLUT holding the palette of the most recently loaded font. */
extern unsigned short Clut;

/** Index of the font used by message measurement and rendering. */
extern int Current_font;

/** Selects the loaded-font renderer instead of the legacy big font. */
extern unsigned char NewFont;

/** Number of font-table entries in use. */
extern int Num_fonts;

/**
 * One step of a message animation program: its duration, start and end scale,
 * colour, angle and position, flashing and colour cycling, and the offset of
 * the step that follows.
 */
struct SMessageProg {
    unsigned short Duration;
    unsigned char Semitrans;
    unsigned char Justify;
    unsigned short StartScale;
    unsigned short EndScale;
    unsigned char StartR;
    unsigned char StartG;
    unsigned char StartB;
    unsigned char EndR;
    unsigned char EndG;
    unsigned char EndB;
    unsigned short StartAngle;
    unsigned short EndAngle;
    short StartX;
    short StartY;
    short EndX;
    short EndY;
    unsigned char FlashDuration;
    unsigned short ColorCycle;
    signed char NextOff;
};

/** One active on-screen message, linked into the pMessages list. */
struct Message {
    char *pText;
    unsigned short T;
    unsigned short T_total;
    short xOffset;
    short yOffset;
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
void Mess_SetTextJustify(unsigned char justify);

/** Set the 8.8 fixed-point scale used by subsequent message draws. */
void Mess_SetScale(int scale);

/** Return the active 8.8 fixed-point message scale. */
int Mess_GetScale(void);

/** Select the ordering-table position used by subsequent message draws. */
void Mess_SetSort(int sort);

/** Set the RGB color and semitransparency used by subsequent message draws. */
void Mess_SetRGB(unsigned char red, unsigned char green, unsigned char blue,
                 int semitrans);

/** Draw one string with the active font through the panel primitive list. */
int Mess_DrawPanelText(int x, int y, const char *message, int angle,
                       unsigned int fireRGB, int fireSquash);

/** Allocate and initialize one active message. */
Message *Mess_Message(const char *text, SMessageProg *program,
                      bool recenter, short xOffset, short yOffset);

/** Delete every active message. */
void Mess_DeleteAll(void);

/** Advance every active message animation by one frame. */
void Mess_Update(void);

/** Draw every active message. */
void Mess_Display(void);

/** Return the rendered width of a message string. */
int Mess_TextWidth(const char *message);

/** Return the rendered height of a message string. */
int Mess_TextHeight(const char *message);

/** Return the rendered height above the active font baseline. */
int Mess_TextHeightAboveBaseline(const char *message);

/** Draw one message string with the active font and render state. */
int Mess_DrawText(int x, int y, const char *message, int drawSolid,
                  unsigned int fireRGB, int fireSquash, bool isPanel);

/** Load a font from an already-resident file buffer. */
int Mess_LoadFont(char *filename, char *fileBuffer, int charSeparation,
                  int shadowOffset, int width);

/** Load a font file and install it. */
int Mess_LoadFont(char *filename, int charSeparation,
                  int shadowOffset, int width);

/** Release the currently loaded font. */
void Mess_UnloadFont(void);

/** Select the active font by table index. */
void Mess_SetCurrentFont(int font);

/** Select the active font by filename. */
void Mess_SetCurrentFont(char *fontName);

/** Set the active font's 8.8 fixed-point scale. */
void Mess_SetFontScale(unsigned int scale);

/** Return the active font's 8.8 fixed-point scale. */
int Mess_GetFontScale(void);

#endif // MESS_INC_H
