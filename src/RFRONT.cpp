// RFRONT.cpp -- Memory-card menus: load/save actions, save-name entry,
// background restore and up/down pad input

#include "TYPES.h"
#include "FRONT.h"
#include <MEMORY.H>
#include <STRINGS.H>
#include "RFRONT.h"
#include "MAIN.h"
#include "UTILS.h"
#include "SOFTRESETSTATE.h"
#include "SAVEACTION.h"
#include "CARDSTATUS.h"
#include "CARD.h"
#include "CARDTITLE.h"
#include "HIRES.h"
#include "PAD.h"
#include "globals.h"
#include "CMENU.h"
#include "SHELLUTILS.h"
#include "LOCALTXT.h"
#include "VIDEO.h"
#include "SVIDEOINFO.h"
#include "VIDEOINFO.h"
#include "FRONTTIMERS.h"
#include "YESNOMENU.h"
#include "DBAPI.h"
#include "MESS.h"
#include "COMPETITION.h"
#include "MEM.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "FONTTOOLS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>

/** Text scales, screen widths and name spacing for the card screens. */
enum RFrontDisplayConstants
{
    RFRONT_FULL_SCALE = 256,
    RFRONT_HIGH_RES_SCALE = 200,
    RFRONT_CARD_FULL_SCALE = 192,
    RFRONT_NAME_SPACING = 30,
    RFRONT_NAME_HALF_WIDTH = CARD_NAME_LENGTH * RFRONT_NAME_SPACING / 2,
};

/** Number of card files that the file menu shows at once. */
const Sint32 VisibleFileCount = 5;

/** Times that formatting is tried again, and the frames that its result stays on the screen. */
const Sint32 CardRetries = 4;
const Sint32 CardResultFrames = 75;

/** Frames that a message is shown before the card is read, and before a save starts. */
const Sint32 CHECKINGCARDFORCEDPAUSE = 10;
const Sint32 CardStartDelay = 4;

/** Letters that the names of new files end with, one after the other. */
const Sint32 NameLetterCount = 'Z' - 'A' + 1;

/** Space reserved by the save menu in 8 KiB memory-card blocks. */
enum RFrontSaveBlocks
{
    RFRONT_CAREER_BLOCKS = 1,
    RFRONT_REPLAY_BLOCKS_PER_PLAYER = 3,
};

/** Whether replays go to the disk of the development system. Nothing sets it. */
bool VideoToDisk = false;

/** Whether the career has been loaded or saved, so that StoredCareerName is its name. */
Sint32 GHasCareerLoaded = 0;

/** Whether the career has been saved, and not only loaded. */
Sint32 GLoadedCareerIsSaved = 0;

/** Ten-character blank-padded save name and terminating NUL. */
char SaveGameName[CARD_NAME_SIZE] = "          ";

/** Place in the save name that the player is changing. */
Sint32 CursorPos = 0;

/** How much larger the letter just entered is still drawn. */
Sint32 SizeUp = 0;

/** Most recently used career and replay names. */
char LastCareerName[CARD_NAME_SIZE] = "          ";
char LastVideoName[CARD_NAME_SIZE] = "          ";

/** Menu of the card files, with the first file in view and whether it changed. */
VerticalMenu *pVertMenu = 0;
Sint32 NumVertMenuItems = 0;
Sint32 VertMenuTopIndex = 0;
Sint32 VertMenuTopChanged = 0;

/** The skater that was chosen. */
Sint32 SelectedSkater = 0;

/** Number of entries of BGCache in use. */
Sint32 FreeSprite = 0;

/** What the card screens are doing, and what they drew last. */
EMemCardState MCState = SVSTATUS_CHECKINGCARDPAUSE;
EMemCardState OldMCState = SVSTATUS_CHECKINGCARDPAUSE;

/** Frames left before the card is read, so that the message can be seen. */
Sint32 CheckingCardPause = 0;

/** Horizontal resolution used by the memory-card screens. */
static Sint32 MCResolution = SCREENWIDTH;

/** Two sprites that nothing uses. */
static Sprite *Tri1;
static Sprite *Tri2;

/** Card blocks that a save needs, and those that are free. */
static Sint32 SaveNeedBlocks;
static Sint32 SaveFreeBlocks;

/** Screen of the front end to return to. */
static EPausedStatus GReturnToState;

/** The replay to restart with, cleared until the header of one is loaded. */
SVideoRestart GVideoRestart = {0, 0, 0, 0, 0};

/**
 * ASCII names of the listed card files, the menu strings pointing at them,
 * and each item's directory entry index.
 */
char ASCIIName[MAX_BLOCK][CARD_NAME_SIZE] = {{0}};
char *VertMenuItem[MAX_BLOCK] = {0};
Sint32 VertMenuItemIndex[MAX_BLOCK] = {0};

/** Whether the background of a text has been stored. */
enum ECaptureStatus
{
    NOT_CAPTURED,
    DO_CAPTURE,
    IS_CAPTURED
};

/** One cached text rectangle and the sprite used to restore its background. */
struct SCachedBackground
{
    Sprite *pSprite;
    const char *pCachedText;
    RECT CacheRect;
    ECaptureStatus CaptureStatus;
};

/** Ten cached background captures used by the memory-card front end. */
SCachedBackground BGCache[10] = {{0}};

/** What the card screens load, and what they save. */
ELoadAction GLoadAction;
ESaveAction GSaveAction;

/** Name of the career that was loaded or saved last. */
char StoredCareerName[CARD_NAME_SIZE];

/**
 * Select the muted message color used for warning text.
 */
static void RGBRed(void) {
    Mess_SetRGB(96, 96, 96, 0);
}

/**
 * Select the muted message color used for ordinary status text.
 */
static void RGBGreen(void) {
    Mess_SetRGB(96, 96, 96, 0);
}

/**
 * Read up and down on both pads. A button that is held counts again after a short
 * wait, then every fourth time.
 *
 * @return -1 for up, 1 for down, or 0 when no step is due.
 */
Sint32 GetUpDown(void)
{
    Sint32 RetVal = 0;

    if (Pad[0].Up.Pressed || Pad[1].Up.Pressed ||
        Pad[0].Down.Pressed || Pad[1].Down.Pressed)
    {
        if (LeftRightAutoRepeatTimer == 0 ||
            (LeftRightAutoRepeatTimer > AUTOREPEATPAUSE &&
             (LeftRightAutoRepeatTimer & (AUTOREPEATRATE - 1)) == 0))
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
 * Draw centered text whose background can be restored later.
 *
 * The first call for a string captures the background under it into a cache
 * sprite; later calls with the same string draw the text.
 *
 * @param x      Screen X of the text's center.
 * @param y      Screen Y of the bottom of the text.
 * @param pText  String to draw; its address identifies the cache entry.
 */
void Front_DirtyRectText(Sint32 x, Sint32 y, const char * pText) {
    Sint32 w;
    Sint32 h;
    Sint32 left;

    for (Sint32 i = 0; i < FreeSprite; i++) {
        if (BGCache[i].pCachedText == pText) {
            Mess_DrawText(
                x, y, pText, 0, 0, RFRONT_FULL_SCALE, 0);
            return;
        }
    }

    BGCache[FreeSprite].pCachedText = pText;
    w = Mess_TextWidth(pText);
    h = Mess_TextHeight(pText);
    left = x - (w >> 1);
    BGCache[FreeSprite].CacheRect.x = left;
    BGCache[FreeSprite].CacheRect.y = y - h;
    w += 4;
    h += 4;
    BGCache[FreeSprite].pSprite = new Sprite(
        left, BGCache[FreeSprite].CacheRect.y, w, h, 1, 32, 128);
    BGCache[FreeSprite].CaptureStatus = IS_CAPTURED;
    FreeSprite++;
}

/**
 * Restore every captured menu-text background before the next redraw.
 */
void Front_RestoreBackground(void) {
    for (Sint32 i = 0; i < FreeSprite; i++) {
        if (BGCache[i].CaptureStatus == IS_CAPTURED) {
            BGCache[i].pSprite->draw(
                BGCache[i].CacheRect.x, BGCache[i].CacheRect.y, 0, NoTint, NoTint, NoTint);
        }
    }
}

/**
 * Destroy all cached background sprites and reset the cache.
 */
void Front_FreeBackground(void) {
    for (Sint32 i = 0; i < FreeSprite; i++) {
        delete BGCache[i].pSprite;
        BGCache[i].CaptureStatus = NOT_CAPTURED;
    }

    FreeSprite = 0;
}

/**
 * Initialize the memory-card UI state machine.
 *
 * @param Resolution Horizontal display resolution used for menu centering.
 * @param StartState Memory-card screen state to open in.
 * @param ReturnToState Front-end state restored after the operation finishes.
 */
void Front_InitMemCardMenus(Sint32 Resolution, EMemCardState StartState, EPausedStatus ReturnToState) {
    GReturnToState = ReturnToState;
    FreeSprite = 0;
    MCResolution = Resolution;
    MCState = StartState;
    CheckingCardPause = 0;
}

/**
 * Select what kind of data the memory-card loader should read.
 *
 * @param LoadAction Requested replay, replay-header, or career load.
 */
void Front_SetLoadAction(ELoadAction LoadAction) {
    GLoadAction = LoadAction;
}

/**
 * Select whether the memory-card writer should save a replay or career.
 *
 * @param SaveAction Requested save operation.
 */
void Front_SetSaveAction(ESaveAction SaveAction) {
    GSaveAction = SaveAction;
}

/**
 * Convert the ten-character memory-card name from Shift-JIS to ASCII. A name of
 * ten characters gets no terminator.
 *
 * @param pSJIS   Shift-JIS title to read.
 * @param pASCII  Buffer that receives the ASCII name.
 */
void Front_ExtractASCIINameFromSJIS(char * pSJIS, char * pASCII) {
    for (Sint32 i = 0; i < CARD_NAME_LENGTH; i++) {
        if (*pSJIS == 0) {
            *pASCII = 0;
            return;
        }
        if (*pSJIS == SJIS_LETTER_LEAD) {
            *pASCII++ = pSJIS[1] - SJIS_LETTER_OFFSET;
            pSJIS += CARD_TITLE_CHAR_BYTES;
        } else if (*pSJIS == SJIS_SYMBOL_LEAD) {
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
void Front_SetSJISName(char * SJISName) {
    Sint32 i;

    for (i = CARD_NAME_LENGTH - 1; i > 0; i--) {
        if ((SaveGameName[i] != ' ') &&
            (SaveGameName[i] != 0)) {
            break;
        }
        SaveGameName[i] = 0;
    }

    for (; i >= 0; i--) {
        if (SaveGameName[i] == 0) {
            SaveGameName[i] = ' ';
        }
    }

    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        if (SaveGameName[i] == 0) {
            *SJISName = 0;
            return;
        }

        if ((SaveGameName[i] >= 'A') &&
            (SaveGameName[i] <= 'Z')) {
            *SJISName++ = SJIS_LETTER_LEAD;
            *SJISName++ = SaveGameName[i] + SJIS_LETTER_OFFSET;
        } else if (SaveGameName[i] == ' ') {
            *SJISName++ = SJIS_SYMBOL_LEAD;
            *SJISName++ = SJIS_SPACE_TRAIL;
        }
    }
}

/**
 * Initialize name entry and restore the last name for this save category.
 */
void InitEnterName(void) {
    CursorPos = 0;
    SizeUp = 0;
    Pad[0].Up.Triggered = 0;
    Pad[0].Down.Triggered = 0;
    Pad[1].Up.Triggered = 0;
    Pad[1].Down.Triggered = 0;
    if (GSaveAction == SAVE_VIDEO) {
        strcpy(SaveGameName,
               LastVideoName);
    } else {
        strcpy(SaveGameName,
               LastCareerName);
    }
}

/**
 * Draw the low-resolution prompt for the active memory-card state.
 */
void Front_MemCardDisplay(void) {
    Sint32 i;
    Sint32 XMid = MCResolution >> 1;

    Mess_SetScale(RFRONT_FULL_SCALE);
    Mess_SetTextJustify(CENTREJUSTIFY);

    switch (MCState)
    {
    case SVSTATUS_CHECKINGCARDPAUSE:
    case SVSTATUS_CHECKINGCARD:
    case LVSTATUS_CHECKINGCARDPAUSE:
    case LVSTATUS_CHECKINGCARD:
        RGBGreen();
        Mess_DrawText(
            XMid, 90, GameText.pCheckingCard, 0, 0, RFRONT_FULL_SCALE, 0);
        RGBRed();
        Mess_DrawText(
            XMid, 140, GameText.pDoNotRemove1, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 166, GameText.pDoNotRemove2, 0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case SVSTATUS_INSERTCARD:
    case LVSTATUS_INSERTCARD:
        RGBRed();
        Mess_DrawText(
            XMid, 90, GameText.pPleaseInsert1, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 116, GameText.pPleaseInsert2, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 142, GameText.pPleaseInsert3, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 168, GameText.pPleaseInsert4, 0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case SVSTATUS_UNFORMATTEDCARD:
        Front_PrintGoBackSelect();
        RGBRed();
        Mess_DrawText(
            XMid, 35, GameText.pUnformatted1, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 61, GameText.pUnformatted2, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 87, GameText.pUnformatted3, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 113, GameText.pUnformatted4, 0, 0, RFRONT_FULL_SCALE, 0);
        pYesNoMenu->mY = 148;
        pYesNoMenu->Display();
        break;

    case SVSTATUS_FORMATTING:
        RGBGreen();
        if ((TTime / 10) & 1)
        {
            Mess_DrawText(
                XMid, 110, GameText.pFormatting,
                0, 0, RFRONT_FULL_SCALE, 0);
        }
        RGBRed();
        Mess_DrawText(
            XMid, 140, GameText.pDoNotRemove1, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 166, GameText.pDoNotRemove2, 0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case SVSTATUS_FORMATSUCCEEDED:
        RGBGreen();
        Mess_DrawText(
            XMid, 110, GameText.pFormatComplete,
            0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case SVSTATUS_FORMATFAILED:
        RGBRed();
        Mess_DrawText(
            XMid, 110, GameText.pFormatFailed,
            0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case SVSTATUS_CARDFULL:
    {
        char buf[24];

        RGBRed();
        Mess_SetScale(RFRONT_CARD_FULL_SCALE);
        Mess_DrawText(
            XMid, 67, GameText.pCardFull1, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 85, GameText.pCardFull2, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 103, GameText.pCardFull3, 0, 0, RFRONT_FULL_SCALE, 0);
        sprintf(
            buf, GameText.pCardFull4, SaveNeedBlocks,
            SaveNeedBlocks == 1 ? "" : "s");
        Mess_DrawText(
            XMid, 121, buf, 0, 0, RFRONT_FULL_SCALE, 0);
        sprintf(
            buf, GameText.pCardFull5,
            SaveNeedBlocks - SaveFreeBlocks,
            SaveNeedBlocks - SaveFreeBlocks == 1 ? "" : "s");
        Mess_DrawText(
            XMid, 139, buf, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 157, GameText.pCardFull6, 0, 0, RFRONT_FULL_SCALE, 0);
        Front_PrintCentredPrompt(GameText.pContinue);
        break;
    }

    case SVSTATUS_OKTOOVERWRITE:
        RGBGreen();
        Mess_DrawText(
            XMid, 50, GameText.pAFileByThat, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 76, GameText.pNameAlreadyExists,
            0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 102, GameText.pOKToOverwrite1,
            0, 0, RFRONT_FULL_SCALE, 0);
        Front_PrintGoBackSelect();
        pYesNoMenu->mY = 145;
        pYesNoMenu->Display();
        break;

    case SVSTATUS_SAVING:
        RGBGreen();
        Mess_DrawText(
            XMid, 110, GameText.pSaving, 0, 0, RFRONT_FULL_SCALE, 0);
        RGBRed();
        Mess_DrawText(
            XMid, 140, GameText.pDoNotRemove1, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 166, GameText.pDoNotRemove2, 0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case SVSTATUS_SAVECOMPLETED:
        RGBGreen();
        Mess_DrawText(
            XMid, 110, GameText.pSaveComplete, 0, 0, RFRONT_FULL_SCALE, 0);
        Front_PrintCentredPrompt(GameText.pContinue);
        break;

    case SVSTATUS_SAVEFAILED:
        RGBRed();
        Mess_DrawText(
            XMid, 110, GameText.pSaveFailed, 0, 0, RFRONT_FULL_SCALE, 0);
        Front_PrintCentredPrompt(GameText.pContinue);
        break;

    case SVSTATUS_ENTERNAME:
        RGBRed();
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetScale(RFRONT_FULL_SCALE);
        Mess_DrawText(
            XMid, 40, GameText.pEnterName, 0, 0, RFRONT_FULL_SCALE, 0);

        for (i = 0; i < CARD_NAME_LENGTH; i++)
        {
            // By mistake this happens for each of the ten letters, so the size is back within two frames.
            if (SizeUp > 0)
            {
                SizeUp--;
            }

            Mess_SetScale(RFRONT_FULL_SCALE);
            if (i == CursorPos)
            {
                Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            }
            else
            {
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            }

            Mess_DrawText(
                XMid + (i * RFRONT_NAME_SPACING) - RFRONT_NAME_HALF_WIDTH, 100, "_", 0, 0, RFRONT_FULL_SCALE, 0);
            if (i == CursorPos)
            {
                Mess_SetScale((SizeUp * 6) + RFRONT_FULL_SCALE);
            }

            if (SaveGameName[i] != 0)
            {
                char tmp[3] = "\0\0";
                tmp[0] = SaveGameName[i];
                Mess_DrawText(
                    XMid + (i * RFRONT_NAME_SPACING) - RFRONT_NAME_HALF_WIDTH, 92, tmp, 0, 0, RFRONT_FULL_SCALE, 0);
            }
        }

        Front_PrintGoBackSelect();
        break;

    case SVSTATUS_DELETEQUERY:
        Mess_DrawText(
            XMid, 100, "no space do you want to delete blah blah",
            0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case LVSTATUS_NOFILES:
        RGBRed();
        if (GLoadAction == LOAD_GAME)
        {
            Mess_DrawText(
                XMid, 110, GameText.pNoCareerFiles,
                0, 0, RFRONT_FULL_SCALE, 0);
        }
        else
        {
            Mess_DrawText(
                XMid, 110, GameText.pNoVideoFiles,
                0, 0, RFRONT_FULL_SCALE, 0);
        }
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_SELECTFILE:
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintGoBackSelect();
        }
        break;

    case LVSTATUS_LOADING:
        RGBGreen();
        Mess_DrawText(
            XMid, 110, "loading video file", 0, 0, RFRONT_FULL_SCALE, 0);
        RGBRed();
        Mess_DrawText(
            XMid, 140, GameText.pDoNotRemove1, 0, 0, RFRONT_FULL_SCALE, 0);
        Mess_DrawText(
            XMid, 166, GameText.pDoNotRemove2, 0, 0, RFRONT_FULL_SCALE, 0);
        break;

    case LVSTATUS_LOADFAILED:
        RGBRed();
        Mess_DrawText(
            XMid, 110, GameText.pLoadFailed, 0, 0, RFRONT_FULL_SCALE, 0);
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_LOADCOMPLETED:
        break;

    default:
        break;
    }
}

/**
 * Draw the high-resolution memory-card state and its file-selection menu.
 */
void Front_MemCardHiResDisplay(void) {
    Sint32 i;
    Sint32 XMid;

    Mess_SetScale(RFRONT_HIGH_RES_SCALE);
    XMid = MCResolution >> 1;

    if ((MCState == LVSTATUS_LOADING) &&
        (GLoadAction == LOAD_VIDEO_HEADER || GLoadAction == LOAD_GAME))
    {
        char *load;

        for (Sint32 i = 0; i < 2; i++)
        {
            HiRes_ClearOTag();
            ResetOT();
            if (pVertMenu != 0)
            {
                pVertMenu->erase();
            }
            HiRes_DrawOTag();
        }

        if (GLoadAction == LOAD_GAME)
        {
            load = "loading saved game";
        }
        else
        {
            load = "loading replay";
        }

        DrawSync(0);
        for (Sint32 i = 0; i < 4; i++)
        {
            HiRes_ClearOTag();
            ResetOT();
            RGBGreen();
            Front_DirtyRectText(XMid, 240, load);
            RGBRed();
            HiRes_DrawOTag();
        }
        OldMCState = LVSTATUS_HIRESREFRESH1;
        return;
    }

    if (OldMCState != LVSTATUS_HIRESREFRESH3)
    {
        Front_RestoreBackground();
    }

    if (OldMCState != MCState)
    {
        // The backgrounds are put back for three frames before the texts of the new state
        // are drawn. The text for the check is that of the pause before it, so it stays.
        if (OldMCState != LVSTATUS_CHECKINGCARDPAUSE)
        {
            if (OldMCState == LVSTATUS_HIRESREFRESH1)
            {
                OldMCState = LVSTATUS_HIRESREFRESH2;
                return;
            }
            if (OldMCState == LVSTATUS_HIRESREFRESH2)
            {
                OldMCState = LVSTATUS_HIRESREFRESH3;
                return;
            }
            if (OldMCState != LVSTATUS_HIRESREFRESH3)
            {
                OldMCState = LVSTATUS_HIRESREFRESH1;
                return;
            }
            Front_FreeBackground();
        }
        OldMCState = MCState;
    }

    Mess_SetScale(RFRONT_HIGH_RES_SCALE);
    Mess_SetTextJustify(CENTREJUSTIFY);

    switch (MCState)
    {
    case LVSTATUS_CHECKINGCARDPAUSE:
    case LVSTATUS_CHECKINGCARD:
        RGBGreen();
        Front_DirtyRectText(XMid, 180, GameText.pCheckingCard);
        RGBRed();
        Front_DirtyRectText(XMid, 280, GameText.pDoNotRemove1);
        Front_DirtyRectText(XMid, 332, GameText.pDoNotRemove2);
        break;

    case LVSTATUS_INSERTCARD:
        RGBRed();
        Front_DirtyRectText(XMid, 180, GameText.pPleaseInsert1);
        Front_DirtyRectText(XMid, 232, GameText.pPleaseInsert2);
        Front_DirtyRectText(XMid, 284, GameText.pPleaseInsert3);
        Front_DirtyRectText(XMid, 336, GameText.pPleaseInsert4);
        break;

    case LVSTATUS_UNFORMATTEDCARD:
        RGBRed();
        Front_DirtyRectText(XMid, 174, GameText.pHiResUnformatted1);
        Front_DirtyRectText(XMid, 226, GameText.pHiResUnformatted2);
        Front_DirtyRectText(XMid, 278, GameText.pHiResUnformatted3);
        break;

    case LVSTATUS_NOFILES:
        RGBRed();
        if (GLoadAction == LOAD_GAME)
        {
            Front_DirtyRectText(
                XMid, 220, GameText.pNoCareerFiles);
        }
        else
        {
            Front_DirtyRectText(
                XMid, 220, GameText.pNoVideoFiles);
        }
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_SELECTFILE:
    {
        // Front_DirtyRectText knows a text by its address.
        static char msg[32];

        if (pVertMenu == 0)
        {
            pVertMenu = new VerticalMenu(
                100, 398, 15, VertMenuItem,
                NumVertMenuItems <= VisibleFileCount ? NumVertMenuItems : VisibleFileCount,
                0, 0, 0);
            sprintf(msg, GameText.pHiResScroll, GameText.pHiResUpOrDown);
            Front_DirtyRectText(XMid, 380, msg);
        }

        for (i = 0; i < VisibleFileCount; i++)
        {
            if ((i != pVertMenu->getSelected()) ||
                (VertMenuTopChanged != 0))
            {
                pVertMenu->setString(
                    i, VertMenuItem[VertMenuTopIndex + i]);
            }
        }

        if (NumVertMenuItems > VisibleFileCount)
        {
            if (((TTime / 20) & 3) != 0)
            {
                RGBGreen();
                Sint32 up = VertMenuTopIndex > 0;
                Sint32 down = VertMenuTopIndex < NumVertMenuItems - VisibleFileCount;
                if (up && down)
                {
                    sprintf(
                        msg, GameText.pHiResScroll,
                        GameText.pHiResUpOrDown);
                }
                else
                {
                    sprintf(
                        msg, GameText.pHiResScroll,
                        up ? GameText.pHiResUp
                           : GameText.pHiResDown);
                }
                Front_DirtyRectText(XMid, 380, msg);
            }
        }

        pVertMenu->draw();
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintGoBackSelect();
        }
        break;
    }

    case LVSTATUS_LOADING:
        RGBGreen();
        Front_DirtyRectText(XMid, 220, "loading video file");
        RGBRed();
        Front_DirtyRectText(XMid, 280, GameText.pDoNotRemove1);
        Front_DirtyRectText(XMid, 332, GameText.pDoNotRemove2);
        break;

    case LVSTATUS_LOADFAILED:
        RGBRed();
        Front_DirtyRectText(XMid, 220, GameText.pLoadFailed);
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_LOADCOMPLETED:
        RGBRed();
        Front_DirtyRectText(XMid, 220, "Video loaded");
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_FULLCARDWARNING:
        RGBRed();
        Front_DirtyRectText(XMid, 134, GameText.pCardFull1);
        Front_DirtyRectText(XMid, 170, GameText.pCardFull2);
        Front_DirtyRectText(XMid, 206, GameText.pCardFullWarning1);
        Front_DirtyRectText(XMid, 242, GameText.pCardFullWarning2);
        Front_DirtyRectText(XMid, 278, GameText.pCardFullWarning3);
        Front_DirtyRectText(XMid, 314, GameText.pCardFullWarning4);
        Front_DirtyRectText(XMid, 350, GameText.pCardFullWarning5);
        if (MCResolution == SCREENWIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_BUILDMENU:
        break;

    default:
        break;
    }
}

/**
 * Test whether the save name has nothing but spaces before its end.
 *
 * @return 1 when the name is blank, otherwise 0.
 */
Sint32 NameWasBlank(void) {
    for (Sint32 i = 0; i < CARD_NAME_LENGTH; i++) {
        if (SaveGameName[i] == 0)
            return 1;
        if (SaveGameName[i] != ' ')
            return 0;
    }

    return 1;
}

/**
 * Write VIDEO or CAREER and a letter over the blank save name. Each name ends
 * with the letter after the last one's.
 */
void FillInDefaultName(void) {
    // The letter that the next name of each kind ends with.
    static Sint32 Video = 0;
    static Sint32 Career = 0;
    if (GSaveAction == SAVE_VIDEO) {
        SaveGameName[0] = 'V';
        SaveGameName[1] = 'I';
        SaveGameName[2] = 'D';
        SaveGameName[3] = 'E';
        SaveGameName[4] = 'O';
        SaveGameName[5] = ' ';
        SaveGameName[6] = Video + 'A';
        Video = (Video + 1) % NameLetterCount;
        return;
    }

    SaveGameName[0] = 'C';
    SaveGameName[1] = 'A';
    SaveGameName[2] = 'R';
    SaveGameName[3] = 'E';
    SaveGameName[4] = 'E';
    SaveGameName[5] = 'R';
    SaveGameName[6] = ' ';
    SaveGameName[7] = Career + 'A';
    Career = (Career + 1) % NameLetterCount;
}

/**
 * Choose the front-end state to return to when the card screens close.
 *
 * @return STATUS_ENDHEATVIDEOMENU for a replay save during an unfinished
 *         competition, STATUS_VIDEOSCREEN for other replay saves, otherwise
 *         the state passed to Front_InitMemCardMenus.
 */
static EPausedStatus SaveReturnState(void) {
    if (GSaveAction == SAVE_VIDEO) {
        if (InCompetition() && !Competition_IsOver())
            return STATUS_ENDHEATVIDEOMENU;
        return STATUS_VIDEOSCREEN;
    }

    return GReturnToState;
}

/**
 * Advance the save/load memory-card state machine by one frame.
 *
 * @return The front-end state to run next: STATUS_MEMCARDMENUS while the
 *         card screens stay up, otherwise the state they hand control to.
 */
EPausedStatus Front_MemCardUpdate(void) {
    // Frames to wait before the next try or before a result goes, and the tries left.
    static Sint32 Delay;
    static Sint32 Retries;
    Sint32 Activated;
    Sint32 GoBack;
    Sint32 AnyButton;
    Sint32 Start;

    TTime++;
    if (TTime & 1)
    {
        Card_CheckStatus(0, 0);
    }

    Front_GetButtons(Activated, GoBack, AnyButton, Start);

    switch (MCState)
    {
    case SVSTATUS_CHECKINGCARDPAUSE:
        if (CheckingCardPause != 0)
        {
            CheckingCardPause--;
            if (CheckingCardPause == 0)
            {
                MCState = SVSTATUS_CHECKINGCARD;
            }
        }
        else
        {
            CheckingCardPause = CHECKINGCARDFORCEDPAUSE;
        }
        break;

    case SVSTATUS_CHECKINGCARD:
        if (VideoToDisk)
        {
            MCState = SVSTATUS_ENTERNAME;
            break;
        }

        switch (CardStatus)
        {
        case CARDSTS_OK:
            SaveFreeBlocks = Card_GetDirAndFreeBlocks(0, 0);
            if (GSaveAction == SAVE_GAME)
            {
                SaveNeedBlocks = RFRONT_CAREER_BLOCKS;
                if (SaveFreeBlocks < RFRONT_CAREER_BLOCKS && !GHasCareerLoaded)
                {
                    MCState = SVSTATUS_CARDFULL;
                }
                else
                {
                    if (GHasCareerLoaded)
                    {
                        for (Sint32 i = 0; i < CARD_NAME_LENGTH; i++)
                        {
                            SaveGameName[i] = StoredCareerName[i];
                        }
                        MCState = SVSTATUS_SAVING;
                        Delay = CardStartDelay;
                        Retries = CardRetries;
                    }
                    else
                    {
                        MCState = SVSTATUS_ENTERNAME;
                        InitEnterName();
                    }
                }
            }
            else
            {
                SaveNeedBlocks = RFRONT_REPLAY_BLOCKS_PER_PLAYER;
                if (GNumberOfPlayers == 2)
                {
                    SaveNeedBlocks = 2 * RFRONT_REPLAY_BLOCKS_PER_PLAYER;
                }

                if (SaveFreeBlocks < SaveNeedBlocks)
                {
                    MCState = SVSTATUS_CARDFULL;
                }
                else
                {
                    MCState = SVSTATUS_ENTERNAME;
                    InitEnterName();
                }
            }
            break;

        case CARDSTS_NONE:
            MCState = SVSTATUS_INSERTCARD;
            break;

        case CARDSTS_UNFMT:
            MCState = SVSTATUS_UNFORMATTEDCARD;
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
            break;
        }
        break;

    case SVSTATUS_CARDFULL:
        switch (CardStatus)
        {
        case CARDSTS_NONE:
            MCState = SVSTATUS_INSERTCARD;
            break;

        case CARDSTS_UNFMT:
        case CARDSTS_NEW:
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
            break;

        default:
            break;
        }
        if (AnyButton)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            return SaveReturnState();
        }
        break;

    case SVSTATUS_ENTERNAME:
    {
        Sint32 UpDown = GetUpDown();

        if (UpDown == -1)
        {
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SND_COUNTDING, NormalSoundVolume, 0);
            if (SaveGameName[CursorPos] == ' ' || SaveGameName[CursorPos] == '\0')
            {
                SaveGameName[CursorPos] = 'A';
            }
            else
            {
                SaveGameName[CursorPos]++;
                if (SaveGameName[CursorPos] > 'Z')
                {
                    SaveGameName[CursorPos] = ' ';
                }
            }
        }

        if (UpDown == 1)
        {
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SND_COUNTDING, NormalSoundVolume, 0);
            if (SaveGameName[CursorPos] == ' ' || SaveGameName[CursorPos] == '\0')
            {
                SaveGameName[CursorPos] = 'Z';
            }
            else
            {
                SaveGameName[CursorPos]--;
                if (SaveGameName[CursorPos] < 'A')
                {
                    SaveGameName[CursorPos] = ' ';
                }
            }
        }

        if (Pad[0].Left.Triggered || Pad[1].Left.Triggered)
        {
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Pad[0].Left.Triggered = 0;
            Pad[1].Left.Triggered = 0;
            CursorPos--;
            if (CursorPos < 0)
            {
                CursorPos = CARD_NAME_LENGTH - 1;
            }
        }

        if (Pad[0].Right.Triggered || Pad[1].Right.Triggered)
        {
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Pad[0].Right.Triggered = 0;
            Pad[1].Right.Triggered = 0;
            CursorPos++;
            if (CursorPos >= CARD_NAME_LENGTH)
            {
                CursorPos = 0;
            }
        }

        if (GSaveAction == SAVE_VIDEO)
            strcpy(LastVideoName, SaveGameName);
        else
            strcpy(LastCareerName, SaveGameName);

        if (GoBack)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            return SaveReturnState();
        }

        if (CardStatus == CARDSTS_NONE && !VideoToDisk)
        {
            MCState = SVSTATUS_INSERTCARD;
        }

        if (Activated && !VideoToDisk)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            EFileType FileType = GSaveAction == SAVE_VIDEO
                ? THPS_VIDEO_FILE : THPS_SAVE_FILE;

            if (NameWasBlank())
            {
                do
                {
                    FillInDefaultName();
                } while (Card_FileExists(FileType));
            }

            if (Card_FileExists(FileType) &&
                (GSaveAction != SAVE_GAME || !GHasCareerLoaded))
            {
                MCState = SVSTATUS_OKTOOVERWRITE;
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
                pYesNoMenu->CentreY();
            }
            else
            {
                MCState = SVSTATUS_SAVING;
                Delay = CardStartDelay;
                Retries = CardRetries;
            }
        }

        if (Activated && VideoToDisk)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            MCState = SVSTATUS_SAVING2;
        }
        break;
    }

    case SVSTATUS_OKTOOVERWRITE:
        pYesNoMenu->Update();
        if (Activated)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes))
            {
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                MCState = SVSTATUS_SAVING;
                Delay = CardStartDelay;
                Retries = CardRetries;
            }
            else
            {
                SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
                MCState = SVSTATUS_ENTERNAME;
                InitEnterName();
            }
        }
        if (GoBack)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            MCState = SVSTATUS_ENTERNAME;
            InitEnterName();
        }
        break;

    case SVSTATUS_INSERTCARD:
        switch (CardStatus)
        {
        case CARDSTS_UNFMT:
        case CARDSTS_OK:
        case CARDSTS_NEW:
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
            break;
        }
        if (AnyButton)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            return SaveReturnState();
        }
        break;

    case LVSTATUS_UNFORMATTEDCARD:
        if (CardStatus == CARDSTS_NONE)
        {
            MCState = LVSTATUS_INSERTCARD;
        }
        if (AnyButton)
        {
            SFX_PlayX(GoBack ? SND_GOBACK2 : SND_SELECT1, NormalSoundVolume, 0);
            return SaveReturnState();
        }
        break;

    case SVSTATUS_UNFORMATTEDCARD:
        pYesNoMenu->Update();
        switch (CardStatus)
        {
        case CARDSTS_OK:
        case CARDSTS_NEW:
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
            break;

        case CARDSTS_NONE:
            MCState = SVSTATUS_INSERTCARD;
            break;
        }

        if (Activated)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes))
            {
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                MCState = SVSTATUS_FORMATTING;
                Delay = CardStartDelay;
                Retries = CardRetries;
            }
            else
            {
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                return SaveReturnState();
            }
        }

        if (GoBack)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
        }
        break;

    case SVSTATUS_FORMATTING:
        GSoftResetEnabled = 0;
        if (CardStatus == CARDSTS_NEW || CardStatus == CARDSTS_NONE)
        {
            MCState = SVSTATUS_FORMATFAILED;
            Delay = CardResultFrames;
            break;
        }

        Delay--;
        if (Delay >= 0)
        {
            break;
        }
        if (CardStatus == CARDSTS_BUSY)
        {
            break;
        }

        if (Card_FormatCard(0, 0) == 1)
        {
            MCState = SVSTATUS_FORMATSUCCEEDED;
            Delay = CardResultFrames;
        }
        else
        {
            Retries--;
            if (Retries < 0)
            {
                MCState = SVSTATUS_FORMATFAILED;
                Delay = CardResultFrames;
            }
            else
            {
                Delay = (CardRetries - Retries) * FramesPerSecond;
            }
        }
        break;

    case SVSTATUS_SAVEFAILED:
    case SVSTATUS_SAVECOMPLETED:
        if (Activated)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            return SaveReturnState();
        }
        break;

    case SVSTATUS_FORMATFAILED:
    case SVSTATUS_FORMATSUCCEEDED:
        Delay--;
        if (Delay < 0)
        {
            if (CardStatus == CARDSTS_NONE)
            {
                MCState = SVSTATUS_INSERTCARD;
            }
            else
            {
                MCState = SVSTATUS_CHECKINGCARDPAUSE;
            }
        }

        if (AnyButton)
        {
            SFX_PlayX(GoBack ? SFX_GOBACK : SFX_SELECT, NormalSoundVolume, 0);
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
        }
        break;

    case SVSTATUS_SAVING:
    {
        Sint32 WriteError;

        GSoftResetEnabled = 0;
        if (CardStatus == CARDSTS_NONE)
        {
            MCState = SVSTATUS_SAVEFAILED;
            Delay = CardResultFrames;
        }

        if (--Delay < 0)
        {
            if (CardStatus == CARDSTS_BUSY)
            {
                break;
            }

            switch (GSaveAction)
            {
            case SAVE_VIDEO:
                SaveNeedBlocks = RFRONT_REPLAY_BLOCKS_PER_PLAYER;
                if (GNumberOfPlayers == 2)
                {
                    SaveNeedBlocks = 2 * RFRONT_REPLAY_BLOCKS_PER_PLAYER;
                }
                WriteError = Card_Write(
                    THPS_VIDEO_FILE, SaveNeedBlocks);
                break;

            case SAVE_GAME:
                SaveNeedBlocks = RFRONT_CAREER_BLOCKS;
                WriteError = Card_Write(
                    THPS_SAVE_FILE, SaveNeedBlocks);
                break;

            default:
                break;
            }

            if (WriteError == 0)
            {
                MCState = SVSTATUS_SAVECOMPLETED;
                if (GSaveAction == SAVE_GAME)
                {
                    GHasCareerLoaded = 1;
                    GLoadedCareerIsSaved = 1;
                    for (Sint32 i = 0; i < CARD_NAME_LENGTH; i++)
                        StoredCareerName[i] = SaveGameName[i];
                }
            }
            else
            {
                MCState = SVSTATUS_SAVEFAILED;
                Delay = CardResultFrames;
            }
        }
        break;
    }

    case SVSTATUS_SAVING2:
    {
        char save_name[16];

        GSoftResetEnabled = 0;
        if (SaveGameName[0] < 'A' || SaveGameName[0] > 'Z')
        {
            SaveGameName[0] = 'A';
        }

        if (SaveGameName[0] > 'J')
        {
            MCState = SVSTATUS_ENTERNAME;
            Activated = 0;
            GoBack = 0;
        }
        else
        {
            strcpy(save_name, "demoX.rec");
            save_name[4] = SaveGameName[0];
            printf("Saving Replay %s", save_name);
            Card_WriteReplayToDisk(
                THPS_VIDEO_FILE, save_name);
            MCState = SVSTATUS_SAVECOMPLETED;
        }
        break;
    }

    case SVSTATUS_DELETEQUERY:
        if (AnyButton)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        }
        break;

    case LVSTATUS_FULLCARDCHECK:
        if (CardStatus == CARDSTS_OK)
        {
            if (Card_GetDirAndFreeBlocks(0, 0) == 0)
            {
                MCState = LVSTATUS_FULLCARDWARNING;
            }
            else
            {
                return GReturnToState;
            }
        }
        else if (CardStatus != CARDSTS_BUSY && CardStatus != CARDSTS_NEW)
        {
            return GReturnToState;
        }
        break;

    case LVSTATUS_FULLCARDWARNING:
        if (AnyButton)
        {
            SFX_PlayX(GoBack ? SND_GOBACK2 : SND_SELECT1, NormalSoundVolume, 0);
            if (!GoBack)
            {
                return SaveReturnState();
            }
            return STATUS_LOADFAILED;
        }
        break;

    case LVSTATUS_CHECKINGCARDPAUSE:
        if (CheckingCardPause != 0)
        {
            CheckingCardPause--;
            if (CheckingCardPause == 0)
            {
                MCState = LVSTATUS_CHECKINGCARD;
            }
        }
        else
        {
            CheckingCardPause = CHECKINGCARDFORCEDPAUSE;
        }
        break;

    case LVSTATUS_CHECKINGCARD:
        switch (CardStatus)
        {
        case CARDSTS_OK:
            {
                SaveFreeBlocks = Card_GetDirAndFreeBlocks(0, 0);

                EFileType WantedFileType = THPS_VIDEO_FILE;
                if (GLoadAction == LOAD_GAME)
                    WantedFileType = THPS_SAVE_FILE;

                // The kinds are 0 for a saved game and 1 for a video, so the test for
                // the wanted kind can be compared with them directly.
                Sint32 Vids = 0;

                for (Sint32 i = 0; i < MAX_BLOCK; i++)
                {
                    Vids += FileType[i] == (GLoadAction != LOAD_GAME);
                }

                if (Vids != 0)
                {
                    Sint32 m = 0;

                    for (Sint32 i = 0; i < MAX_BLOCK; i++)
                    {
                        if (FileType[i] == WantedFileType)
                        {
                            SCardHead CardHead;
                            Card_ReadFileHeader(SLOT_DIR[i].name, &CardHead);

                            // Both kinds of title have the name at the same place.
                            char *p = ASCIIName[m];
                            for (Sint32 j = 0; j < CARD_NAME_LENGTH; j++)
                            {
                                if (CardHead.Title[CARD_CAREER_NAME_OFFSET + j * CARD_TITLE_CHAR_BYTES] == 0)
                                {
                                    *p++ = '\0';
                                    break;
                                }
                                if (CardHead.Title[CARD_CAREER_NAME_OFFSET + j * CARD_TITLE_CHAR_BYTES] == SJIS_LETTER_LEAD)
                                {
                                    *p++ = CardHead.Title[CARD_CAREER_NAME_OFFSET + j * CARD_TITLE_CHAR_BYTES + 1] - SJIS_LETTER_OFFSET;
                                }
                                else
                                {
                                    *p++ = ' ';
                                }
                            }

                            VertMenuItem[m] = ASCIIName[m];
                            *p = '\0';
                            VertMenuItemIndex[m] = i;
                            m++;
                        }
                    }

                    NumVertMenuItems = m;
                    VertMenuTopIndex = 0;
                    MCState = LVSTATUS_SELECTFILE;
                }
                else
                {
                    MCState = LVSTATUS_NOFILES;
                }
            }
            break;

        case CARDSTS_NONE:
            MCState = LVSTATUS_INSERTCARD;
            break;

        case CARDSTS_UNFMT:
            MCState = LVSTATUS_UNFORMATTEDCARD;
            break;
        }
        break;

    case LVSTATUS_INSERTCARD:
        switch (CardStatus)
        {
        case CARDSTS_UNFMT:
        case CARDSTS_OK:
        case CARDSTS_NEW:
            MCState = LVSTATUS_CHECKINGCARDPAUSE;
            break;
        }
        if (AnyButton)
        {
            SFX_PlayX(GoBack ? SND_GOBACK2 : SND_SELECT1, NormalSoundVolume, 0);
            return SaveReturnState();
        }
        break;

    case LVSTATUS_NOFILES:
        if (AnyButton)
        {
            SFX_PlayX(GoBack ? SND_GOBACK2 : SND_SELECT1, NormalSoundVolume, 0);
            return SaveReturnState();
        }
        break;

    case LVSTATUS_SELECTFILE:
        VertMenuTopChanged = 0;

        if (Pad[0].Up.Triggered || Pad[1].Up.Triggered)
        {
            Pad[0].Up.Triggered = 0;
            Pad[1].Up.Triggered = 0;
            if (pVertMenu->getSelected() > 0)
            {
                pVertMenu->up();
            }
            else if (VertMenuTopIndex > 0)
            {
                VertMenuTopIndex--;
                VertMenuTopChanged = 1;
            }
        }

        if (Pad[0].Down.Triggered || Pad[1].Down.Triggered)
        {
            Pad[0].Down.Triggered = 0;
            Pad[1].Down.Triggered = 0;
            if (VertMenuTopIndex < NumVertMenuItems - VisibleFileCount)
            {
                VertMenuTopIndex++;
                VertMenuTopChanged = 1;
            }
            else if (pVertMenu->getSelected() < VisibleFileCount - 1)
            {
                pVertMenu->down();
            }
        }

        if (GoBack || CardStatus == CARDSTS_NONE)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            return GReturnToState;
        }

        if (Activated)
        {
            Card_SetSelectedFile(
                SLOT_DIR[VertMenuItemIndex[VertMenuTopIndex + pVertMenu->getSelected()]].name);
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            MCState = LVSTATUS_LOADING;
        }
        break;

    case LVSTATUS_LOADING:
    {
        Sint32 loadError;

        GSoftResetEnabled = 0;
        switch (GLoadAction)
        {
        case LOAD_VIDEO:
            VblankUpdateBar = 1;
            loadError = Card_Load(
                THPS_VIDEO_FILE, GVInfo1.pBlockStart, 0);
            VblankUpdateBar = 0;
            if (loadError != 0)
            {
                MCState = LVSTATUS_LOADFAILED;
            }
            else
            {
                SVideoHead *VH = Card_VideoHeader(GVInfo1.pBlockStart);
                GVInfo1.NumFrames = VH->NumFrames;
                for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                {
                    GVInfo1.Highlights[i] = VH->Highlights[i];
                }
                MCState = LVSTATUS_LOADCOMPLETED;
            }
            break;

        case LOAD_VIDEO_HEADER:
            if (Card_Load(
                    THPS_VIDEO_HEADER, GVInfo1.pBlockStart, 0))
            {
                MCState = LVSTATUS_LOADFAILED;
            }
            else
            {
                SVideoHead *VH = Card_VideoHeader(GVInfo1.pBlockStart);
                GVideoRestart.NumSkaters = VH->NumSkaters;
                GVideoRestart.Skater = VH->Skater;
                GVideoRestart.Skater2 = VH->Skater2;
                GVideoRestart.Level = VH->Level;
                GVideoRestart.GGame = VH->GGame;
                GVInfo1.NumFrames = VH->NumFrames;
                for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                {
                    GVInfo1.Highlights[i] = VH->Highlights[i];
                }
                MCState = LVSTATUS_LOADCOMPLETED;
            }
            break;

        case LOAD_GAME:
        {
            // The whole file is read for its checksum, though only the career
            // part of it is kept.
            unsigned long *pTmp =
                (unsigned long *)Mem_New(CARD_COMPLETE_FILE_SIZE, BIGHEAP, 1);
            if (Card_Load(THPS_SAVE_FILE, pTmp, 0) != 0)
            {
                MCState = LVSTATUS_LOADFAILED;
            }
            else
            {
                GCareer = *(SCareer *)Card_Payload(pTmp);
                GHasCareerLoaded = 1;
                GLoadedCareerIsSaved = 0;
                Front_ExtractASCIINameFromSJIS(
                    ((SCardHead *)pTmp)->Title + CARD_CAREER_NAME_OFFSET,
                    StoredCareerName);
                MCState = LVSTATUS_LOADCOMPLETED;
            }
            Mem_Delete(pTmp);
            break;
        }

        default:
            break;
        }
        break;
    }

    case LVSTATUS_LOADFAILED:
        if (AnyButton)
        {
            SFX_PlayX(GoBack ? SND_GOBACK2 : SND_SELECT1, NormalSoundVolume, 0);
            return STATUS_LOADFAILED;
        }
        break;

    case LVSTATUS_LOADCOMPLETED:
        return STATUS_LOADSUCCESS;

    case LVSTATUS_HIRESREFRESH1:
    case LVSTATUS_HIRESREFRESH2:
    case LVSTATUS_HIRESREFRESH3:
    case LVSTATUS_BUILDMENU:
        break;

    default:
        break;
    }

    return STATUS_MEMCARDMENUS;
}

/**
 * Forget the replay that was to be watched.
 */
void Front_ClearGVideoRestartData(void) {
    GVideoRestart.NumSkaters = 0;
    GVideoRestart.Skater = -1;
    GVideoRestart.Skater2 = -1;
    GVideoRestart.Level = -1;
    GVideoRestart.GGame = -1;
}
