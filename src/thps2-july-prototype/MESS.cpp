// MESS.cpp -- On-screen text: animated messages, and text drawn with the message font

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "MEM.h"
#include "MESS.h"
#include "GPUCODES.h"
#include "UTILS.h"
#include <STDIO.H>
#include <STRINGS.H>

/** The font every message is drawn with, a copy of the one last loaded. */
Font GMessFont;

/** A step in white, centered 90 lines down the screen; only the size changes. */
#define MESSAGE_PROGRAM(duration, start_scale, end_scale, color_cycle, next_offset) \
    {duration, 1, CENTREJUSTIFY, start_scale, end_scale, 255, 255, 255, 255, 255, 255, 0, 0, 256, 90, 256, 90, 0, color_cycle, next_offset}

/** Standard zoom-in, hold, and zoom-out message animation. */
SMessageProg Messprog_Zoom[5] = {
    MESSAGE_PROGRAM(5, 0, ZOOM_OVERSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(1, ZOOM_OVERSIZE_SCALE, ZOOM_OVERSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(4, ZOOM_OVERSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(10, ZOOM_FULLSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 0, 1),
    MESSAGE_PROGRAM(15, ZOOM_FULLSIZE_SCALE, 0, 0, SMessageProg::DELETE_MESSAGE),
};

/** Goal/tape notification variant with color cycling enabled. */
SMessageProg Messprog_Goal[5] = {
    MESSAGE_PROGRAM(5, 0, ZOOM_OVERSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(1, ZOOM_OVERSIZE_SCALE, ZOOM_OVERSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(4, ZOOM_OVERSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(30, ZOOM_FULLSIZE_SCALE, ZOOM_FULLSIZE_SCALE, 1, 1),
    MESSAGE_PROGRAM(15, ZOOM_FULLSIZE_SCALE, 0, 1, SMessageProg::DELETE_MESSAGE),
};

/** The file the message font came from. */
char GMessFontFilename[32];

/** Whether the message font is loaded. It is kept up to date, but nothing reads it. */
Sint32 GMessFontExists = 0;

/** The messages that are showing, newest first. */
static Message *pMessages = 0;

/** Drawing command and gray of a textured rectangle. Nothing uses it. */
static Uint32 TextCommand = (PolyFT4Code << 24) | NeutralColor;

/** The text scale of the message being drawn. */
static Uint16 Scale = 0;

/** The sorting depth last asked for. Nothing reads it. */
static Uint16 Sort = 0;

/** Nothing uses this one. */
Sint32 MessFade = 64;

/**
 * Set the horizontal justification used by subsequent text drawing.
 *
 * @param j  CENTREJUSTIFY, LEFTJUSTIFY or RIGHTJUSTIFY.
 */
void Mess_SetTextJustify(Uint8 j)
{
    switch (j)
    {
    case CENTREJUSTIFY: GMessFont.JustX = JUST_CENTER; break;
    case LEFTJUSTIFY: GMessFont.JustX = JUST_LEFT; break;
    case RIGHTJUSTIFY: GMessFont.JustX = JUST_RIGHT; break;
    }
}

/** Set the text scale, where 256 is the font's own size. */
void Mess_SetScale(Sint32 scale)
{
    GMessFont.Scale = scale << 4;
}

/** Return the text scale, where 256 is the font's own size. */
Sint32 Mess_GetScale(void)
{
    return GMessFont.Scale / 16;
}

/** Remember a sorting depth, which the font does not use. */
void Mess_SetSort(Sint32 sort)
{
    Sort = sort;
}

/** Set the text color. The font has no use for the translucency the caller asks for. */
void Mess_SetRGB(Uint8 r, Uint8 g, Uint8 b, Sint32 semitrans)
{
    GMessFont.R = r;
    GMessFont.G = g;
    GMessFont.B = b;
}

/** Draw text over the panel, which is where all text goes. */
Sint32 Mess_DrawPanelText(Sint32 x, Sint32 y, const char *pMessage, Sint32 Angle)
{
    return Mess_DrawText(x, y, pMessage, Angle);
}

/**
 * Allocate a message and insert it at the head of the pMessages list.
 *
 * @return The new, otherwise uninitialized message.
 */
static Message *CreateMessage(void)
{
    Message *pNew = (Message *)Mem_New(sizeof(Message), SMALLHEAP, 1);
    pNew->pPrevious = 0;
    pNew->pNext = pMessages;
    pMessages = pNew;
    if (pNew->pNext) pNew->pNext->pPrevious = pNew;
    return pNew;
}

/**
 * Unlink a message from the active message list and free it.
 *
 * @param pMessage  Message to delete.
 */
void Mess_DeleteMessage(Message *pMessage)
{
    if (pMessage->pNext)
    {
        pMessage->pNext->pPrevious = pMessage->pPrevious;
    }
    if (pMessage->pPrevious)
    {
        pMessage->pPrevious->pNext = pMessage->pNext;
    }
    if (pMessage == pMessages)
    {
        pMessages = pMessage->pNext;
    }
    Mem_Delete(pMessage);
}

/**
 * Free every active message and empty the pMessages list.
 */
void Mess_DeleteAll(void)
{
    Message *pMessage = pMessages;
    Message *pNext;
    if (pMessage) pNext = pMessage->pNext;
    while (pMessage)
    {
        Mem_Delete(pMessage);
        pMessage = pNext;
        if (pMessage) pNext = pMessage->pNext;
    }
    pMessages = 0;
}

/** Remove the message that shows a given text, if there is one. */
void Mess_DeleteMessage(char *pText)
{
    for (Message *pMess = pMessages; pMess; pMess = pMess->pNext)
    {
        if (pMess->pText == pText)
        {
            Mess_DeleteMessage(pMess);
            break;
        }
    }
}

/**
 * Start displaying an animated on-screen message.
 *
 * @param pText  Text to display; the pointer is stored, not copied.
 * @param pProg  First step of the message's animation program.
 * @param recenter  Whether the message participates in vertical recentering.
 * @param xOffset  Horizontal offset from the animation-program position.
 * @param yOffset  Vertical offset from the animation-program position.
 * @return The new message.
 */
Message *Mess_Message(const char *pText, SMessageProg *pProg, bool recenter, Sint16 xOffset, Sint16 yOffset)
{
    Message *pNew = CreateMessage();
    pNew->pText = pText;
    pNew->pProg = pProg;
    pNew->T = 0;
    pNew->T_total = 0;
    pNew->recenter = recenter;
    pNew->xOffset = xOffset;
    pNew->yOffset = yOffset;
    return pNew;
}

/**
 * Advance every active message's animation timer.
 *
 * A message whose current program step has run its Duration moves on by the
 * step's NextOff; DELETE_MESSAGE and STICK are no offsets: the latter holds the
 * final step.
 */
void Mess_Update(void)
{
    Message *pMess = pMessages;
    Message *pNext;
    if (pMess) pNext = pMess->pNext;
    while (pMess)
    {
        if (pMess->T >= pMess->pProg->Duration)
        {
            if (pMess->pProg->NextOff == SMessageProg::DELETE_MESSAGE)
            {
                Mess_DeleteMessage(pMess);
            }
            else if (pMess->pProg->NextOff != SMessageProg::STICK)
            {
                pMess->pProg += pMess->pProg->NextOff;
                pMess->T = 0;
                pMess->T_total++;
            }
        }
        else
        {
            pMess->T++;
            pMess->T_total++;
        }
        pMess = pNext;
        if (pMess) pNext = pMess->pNext;
    }
}

/**
 * Draw every active message at its current animation state.
 *
 * Scale, color, position and angle are interpolated between the program step's
 * start and end values. Flashing steps skip alternate intervals, and color
 * cycling replaces the color by one whose red part rises from zero again and again, three
 * times in a second. Messages
 * marked for recentering are stacked 32 pixels apart around the program's Y
 * position.
 */
void Mess_Display(void)
{
    Message *pMess;
    Sint32 i = 0;
    for (pMess = pMessages; pMess; pMess = pMess->pNext)
    {
        if (pMess->recenter) i++;
    }

    Sint32 y_offset = (i - 1) * 16;
    pMess = pMessages;
    while (pMess != 0)
    {
        const SMessageProg *pProg = pMess->pProg;
        if (pProg->FlashDuration == 0 || (pMess->T / pProg->FlashDuration) & 1)
        {
            Uint16 Dur = pProg->Duration;
            Mess_SetTextJustify(pProg->Justify);
            Scale = pProg->StartScale + (pProg->EndScale - pProg->StartScale) * pMess->T / Dur;
            Mess_SetScale(Scale);

            Uint8 r = pProg->StartR + (pProg->EndR - pProg->StartR) * pMess->T / Dur;
            Uint8 g = pProg->StartG + (pProg->EndG - pProg->StartG) * pMess->T / Dur;
            Uint8 b = pProg->StartB + (pProg->EndB - pProg->StartB) * pMess->T / Dur;
            Mess_SetRGB(r, g, b, 0);

            if (pProg->ColorCycle) Mess_SetRGB((Xblanks % 20) * 12, 100, 100, 0);

            Sint32 TextX = pProg->StartX + (pProg->EndX - pProg->StartX) * pMess->T / Dur + pMess->xOffset;
            Sint32 TextY = pProg->StartY + (pProg->EndY - pProg->StartY) * pMess->T / Dur + pMess->yOffset;
            if (pMess->recenter)
            {
                TextY += y_offset;
                y_offset -= 32;
            }

            Mess_DrawPanelText(TextX, TextY, pMess->pText, pProg->StartAngle + (pProg->EndAngle - pProg->StartAngle) * pMess->T / Dur);
        }

        pMess = pMess->pNext;
    }
}

/**
 * Draw text with the message font.
 *
 * @param x  Where the text is anchored; the justification says by which end.
 * @param y  The middle of the text.
 * @param pMessage  The text.
 * @param Angle  Not used.
 * @return Always zero.
 */
Sint32 Mess_DrawText(Sint32 x, Sint32 y, const char *pMessage, Sint32 Angle)
{
    GMessFont.draw(x, y, pMessage, 0);
    return 0;
}

/**
 * Load a font file and make it the message font.
 *
 * @param filename  The font file.
 * @param char_sep  Pixels between letters, and between lines.
 * @param shadow_offset  How far the shadow lies right of and below the text.
 * @param width  Not used.
 * @return Always zero.
 */
Sint32 Mess_LoadFont(char *filename, Sint32 char_sep, Sint32 shadow_offset, Sint32 width)
{
    GMessFont = *FontManager::LoadFont(filename);
    strcpy(GMessFontFilename, filename);
    GMessFont.JustY = JUST_BOTTOM;
    GMessFont.SpaceX = char_sep;
    GMessFont.SpaceY = char_sep;
    GMessFont.ShadowDx = shadow_offset;
    GMessFont.ShadowDy = shadow_offset;
    GMessFontExists = 1;
    return 0;
}

/** Release the message font. */
void Mess_UnloadFont(void)
{
    FontManager::UnloadFont(GMessFontFilename);
    GMessFontExists = 0;
}

/** Would choose the font of the messages. There is only one message font now. */
void Mess_SetCurrentFont(Sint32 Font)
{
    printf("Mess_SetCurrentFont is no longer used.\n");
}
