// RFRONT.cpp -- Auto-repeat of up and down in the front end, the names of card
// files, and the replay to restart with

#include "TYPES.h"
#include "FRONT.h"
#include "CARD.h"
#include "CARDTITLE.h"
#include "FRONTTIMERS.h"
#include "RFRONT.h"
#include "PAD.h"
#include "UTILS.h"
#include "CCOMPETITION.h"
#include <STDDEF.H>

/** Whether replays go to the disk of the development system. A cheat code switches it, but nothing acts on it. */
Sint32 VideoToDisk = 0;

/** Whether a career has been loaded. A new career clears it; nothing sets or reads it. */
Sint32 GHasCareerLoaded = 0;

/** Whether the career has been saved, so that leaving a level does not ask about it. A new career clears it; nothing sets it. */
Sint32 GLoadedCareerIsSaved = 0;

/** Ten-character blank-padded save name and terminating NUL. */
char SaveGameName[CARD_NAME_SIZE] = "          ";

/** Place in a name that the player is changing. Nothing uses it. */
Sint32 CursorPos = 0;

/** How much larger a letter that was just entered is drawn. */
Sint32 SizeUp = 0;

/** Names of the career and the replay used last. Nothing uses them. */
char LastCareerName[CARD_NAME_SIZE] = "          ";
char LastVideoName[CARD_NAME_SIZE] = "          ";

/** The skater that was chosen. Nothing uses it. */
Sint32 SelectedSkater = 0;

/** What the card screens load. Front_SetLoadAction sets it, and nothing reads it. */
ELoadAction GLoadAction;

/** What the card screens save. Nothing uses it. */
ESaveAction GSaveAction;

/** Name of the career that was loaded or saved last. Nothing uses it. */
char StoredCareerName[CARD_NAME_SIZE];

/** Replay to restart with, cleared until the header of one is loaded. */
SVideoHead GVideoRestart;

/**
 * Read up and down on both pads. A button that is held counts again after a short
 * wait, then every fourth time.
 *
 * @return -1 for up, 1 for down, or 0 when no step is due.
 */
Sint32 GetUpDown(void)
{
    Sint32 RetVal = 0;

    if (Pad[0].Up.Pressed || Pad[1].Up.Pressed || Pad[0].Down.Pressed || Pad[1].Down.Pressed)
    {
        if (LeftRightAutoRepeatTimer == 0 || (LeftRightAutoRepeatTimer > AUTOREPEATPAUSE && (LeftRightAutoRepeatTimer & (AUTOREPEATRATE - 1)) == 0))
        {
            if (Pad[0].Down.Pressed || Pad[1].Down.Pressed)
            {
                RetVal = 1;
            }
            if (Pad[0].Up.Pressed || Pad[1].Up.Pressed)
            {
                RetVal = -1;
            }
        }
        LeftRightAutoRepeatTimer++;
    }
    else
    {
        LeftRightAutoRepeatTimer = 0;
    }

    return RetVal;
}

/**
 * Select what kind of data the memory-card loader should read.
 *
 * @param LoadAction Requested replay, replay-header, or career load.
 */
void Front_SetLoadAction(ELoadAction LoadAction)
{
    GLoadAction = LoadAction;
}

/**
 * Convert the ten-character memory-card name from Shift-JIS to ASCII. A name of
 * ten characters gets no terminator.
 *
 * @param pSJIS   Shift-JIS title to read.
 * @param pASCII  Buffer that receives the ASCII name.
 */
void Front_ExtractASCIINameFromSJIS(char *pSJIS, char *pASCII)
{
    for (Sint32 i = 0; i < CARD_NAME_LENGTH; i++)
    {
        if (*pSJIS == 0)
        {
            *pASCII = 0;
            return;
        }
        if (*pSJIS == SJIS_LETTER_LEAD)
        {
            *pASCII++ = pSJIS[1] - SJIS_LETTER_OFFSET;
            pSJIS += CARD_TITLE_CHAR_BYTES;
        }
        else if (*pSJIS == SJIS_SYMBOL_LEAD)
        {
            *pASCII++ = ' ';
            pSJIS += CARD_TITLE_CHAR_BYTES;
        }
    }
}

/**
 * Trim trailing blanks after the first character, fill gaps with spaces
 * and write the name in Shift-JIS. A full name uses all ten pairs and
 * relies on the next byte of the cleared title for its terminator.
 *
 * @param SJISName Destination card-title buffer.
 */
void Front_SetSJISName(char *SJISName)
{
    Sint32 i;

    for (i = CARD_NAME_LENGTH - 1; i > 0; i--)
    {
        if ((SaveGameName[i] != ' ') && (SaveGameName[i] != 0))
        {
            break;
        }
        SaveGameName[i] = 0;
    }

    for (; i >= 0; i--)
    {
        if (SaveGameName[i] == 0)
        {
            SaveGameName[i] = ' ';
        }
    }

    for (i = 0; i < CARD_NAME_LENGTH; i++)
    {
        if (SaveGameName[i] == 0)
        {
            *SJISName = 0;
            return;
        }

        if (((SaveGameName[i] >= 'A') && (SaveGameName[i] <= 'Z')) || ((SaveGameName[i] >= '0') && (SaveGameName[i] <= '9')))
        {
            *SJISName++ = SJIS_LETTER_LEAD;
            *SJISName++ = SaveGameName[i] + SJIS_LETTER_OFFSET;
        }
        else if (SaveGameName[i] == ' ')
        {
            *SJISName++ = SJIS_SYMBOL_LEAD;
            *SJISName++ = SJIS_SPACE_TRAIL;
        }
    }
}

/**
 * Forget the replay to restart with.
 */
void Front_ClearGVideoRestartData(void)
{
    GVideoRestart.NumSkaters = 0;
    GVideoRestart.Skaters[0] = -1;
    GVideoRestart.Skaters[1] = -1;
    GVideoRestart.Level = -1;
    GVideoRestart.GGame = -1;
}
