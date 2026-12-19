// RFRONT.cpp -- Memory-card menus: load/save actions, save-name entry,
// background restore and up/down pad input
// Object: RFRONT.CPP, text 0x8002131C-0x80023B14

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
#include "HIRES.h"
#include "PAD.h"
#include "SHELLUTILS.h"

#include "globals.h"
#include "CMENU.h"
#include "SPRITE.h"
#include "VERTICALMENU.h"

#include "LOCALTXT.h"

#include "VIDEO.h"

#include "SVIDEOINFO.h"

#include "CAREER.h"

/** GVInfo1, the replay buffer that replay loads fill. */
#include "VIDEOINFO.h"

/** The pad auto-repeat timer and the yes/no menu used by the card prompts. */
#include "FRONTTIMERS.h"
#include "YESNOMENU.h"

#include "MESS.h"
#include "COMPETITION.h"
#include "MEM.h"

#include "SFX.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>

/** Text scales, screen widths, name spacing and sound volume for the card screens. */
enum RFrontDisplayConstants
{
    RFRONT_FULL_SCALE = 256,
    RFRONT_HIGH_RES_SCALE = 200,
    RFRONT_CARD_FULL_SCALE = 192,
    RFRONT_STANDARD_WIDTH = 512,
    RFRONT_NAME_SPACING = 30,
    RFRONT_NAME_HALF_WIDTH = CARD_NAME_LENGTH * RFRONT_NAME_SPACING / 2,
    RFRONT_SFX_VOLUME = 8192,
};

/** Space reserved by the save menu in 8 KiB memory-card blocks. */
enum RFrontSaveBlocks
{
    RFRONT_CAREER_BLOCKS = 1,
    RFRONT_REPLAY_BLOCKS_PER_PLAYER = 3,
};

/** Whether the active replay is being streamed directly to disk. */
bool VideoToDisk = false;

/** Whether a career has been loaded into the front end. */
int GHasCareerLoaded = 0;

/** Whether the loaded career has already been saved. */
int GLoadedCareerIsSaved = 0;

/** Ten-character blank-padded save name and terminating NUL. */
char SaveGameName[CARD_NAME_SIZE] = "          ";

/** Cursor position and pulse amount used by the name-entry screen. */
int CursorPos = 0;
int SizeUp = 0;

/** Most recently used career and replay names. */
char LastCareerName[CARD_NAME_SIZE] = "          ";
char LastVideoName[CARD_NAME_SIZE] = "          ";

/** Active memory-card file menu and its visible-window state. */
VerticalMenu *pVertMenu = 0;
int NumVertMenuItems = 0;
int VertMenuTopIndex = 0;
int VertMenuTopChanged = 0;

/** Index of the skater selected by the front-end. */
int SelectedSkater = 0;

/** Cached-background and memory-card display state. */
int FreeSprite = 0;
EMemCardState MCState = SVSTATUS_CHECKINGCARDPAUSE;
EMemCardState OldMCState = SVSTATUS_CHECKINGCARDPAUSE;
int CheckingCardPause = 0;

/** Horizontal resolution used by the memory-card screens. */
static int MCResolution = RFRONT_STANDARD_WIDTH;

/**
 * Memory-card prompt sprites, save block counts, and the front-end state to
 * return to.
 */
static Sprite *Tri1;
static Sprite *Tri2;
static int SaveNeedBlocks;
static int SaveFreeBlocks;
static EPausedStatus GReturnToState;

/** Replay restart state, cleared until a replay header is loaded. */
SVideoRestart GVideoRestart = {0, 0, 0, 0, 0};

/**
 * ASCII names of the listed card files, the menu strings pointing at them,
 * and each item's directory entry index.
 */
char ASCIIName[CARD_DIRECTORY_ENTRIES][CARD_NAME_SIZE] = {{0}};
char *VertMenuItem[CARD_DIRECTORY_ENTRIES] = {0};
int VertMenuItemIndex[CARD_DIRECTORY_ENTRIES] = {0};

/** Whether a cached background has been captured and can be restored. */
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

/** Load and save operations selected by the memory-card menus. */
ELoadAction GLoadAction;
ESaveAction GSaveAction;

/** Career name copied to and from the active save-name buffer. */
char StoredCareerName[CARD_NAME_SIZE];

// Functions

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
 * Read the two pads and apply the front-end's vertical auto-repeat timing.
 *
 * @return -1 for up, 1 for down, or 0 when no repeated step is due.
 */
int GetUpDown(void)
{
    int RetVal = 0;

    if (Pad[0].Up.Pressed != '\0' || Pad[1].Up.Pressed != '\0' ||
        Pad[0].Down.Pressed != '\0' || Pad[1].Down.Pressed != '\0')
    {
        if (LeftRightAutoRepeatTimer == 0 ||
            (LeftRightAutoRepeatTimer > 15 &&
             (LeftRightAutoRepeatTimer & 3U) == 0))
        {
            if ((Pad[0].Down.Pressed != '\0') || (Pad[1].Down.Pressed != '\0'))
            {
                RetVal = 1;
            }
            if ((Pad[0].Up.Pressed != '\0') || (Pad[1].Up.Pressed != '\0'))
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
 * Draw centred text whose background can be restored later.
 *
 * The first call for a string captures the background under it into a cache
 * sprite; later calls with the same string draw the text.
 *
 * @param x      Screen X of the text's centre.
 * @param y      Screen Y of the bottom of the text.
 * @param pText  String to draw; its address identifies the cache entry.
 */
void Front_DirtyRectText(int x, int y, const char * pText) {
    int w;
    int h;
    int left;
    int i;

    for (i = 0; i < FreeSprite; i++) {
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
    FreeSprite = FreeSprite + 1;
}

/**
 * Restore every captured menu-text background before the next redraw.
 */
void Front_RestoreBackground(void) {
    int i;
    for (i = 0; i < FreeSprite; i++) {
        if (BGCache[i].CaptureStatus == IS_CAPTURED) {
            BGCache[i].pSprite->draw(
                BGCache[i].CacheRect.x, BGCache[i].CacheRect.y, 0, -1, -1, -1);
        }
    }
}

/**
 * Destroy all cached background sprites and reset the cache.
 */
void Front_FreeBackground(void) {
    int i;

    for (i = 0; i < FreeSprite; i++) {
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
void Front_InitMemCardMenus(int Resolution, EMemCardState StartState, EPausedStatus ReturnToState) {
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

/** The name editor supports full-width A through Z and the full-width space. */
enum RFrontSjis
{
    SJIS_LETTER_LEAD = 0x82,
    SJIS_LETTER_OFFSET = 0x60 - 'A',
    SJIS_SPACE_LEAD = 0x81,
    SJIS_SPACE_TRAIL = 0x40,
};

/**
 * Convert the ten-character memory-card name from Shift-JIS to ASCII.
 *
 * @param pSJIS   Shift-JIS title to read.
 * @param pASCII  Buffer that receives the ASCII name.
 */
void Front_ExtractASCIINameFromSJIS(char * pSJIS, char * pASCII) {
    int i;

    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        if (*pSJIS == 0) {
            *pASCII = 0;
            return;
        }
        if (*pSJIS == SJIS_LETTER_LEAD) {
            *pASCII++ = pSJIS[1] - SJIS_LETTER_OFFSET;
            pSJIS += CARD_TITLE_CHAR_BYTES;
        } else if (*pSJIS == SJIS_SPACE_LEAD) {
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
    int i;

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
            *SJISName++ = SJIS_SPACE_LEAD;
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
    int i;
    int XMid = MCResolution >> 1;

    Mess_SetScale(RFRONT_FULL_SCALE);
    Mess_SetTextJustify(0);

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
        if ((TTime / 10) & 1U)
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
    {
        i = 0;
        RGBRed();
        Mess_SetTextJustify(0);
        Mess_SetScale(RFRONT_FULL_SCALE);
        Mess_DrawText(
            XMid, 40, GameText.pEnterName, 0, 0, RFRONT_FULL_SCALE, 0);

        do
        {
            if (SizeUp > 0)
            {
                SizeUp--;
            }

            Mess_SetScale(RFRONT_FULL_SCALE);
            if (i == CursorPos)
            {
                Mess_SetRGB(182, 132, 36, 0);
            }
            else
            {
                Mess_SetRGB(122, 122, 122, 0);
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

            i++;
        } while (i < CARD_NAME_LENGTH);

        Front_PrintGoBackSelect();
        break;
    }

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
        if (MCResolution == RFRONT_STANDARD_WIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_SELECTFILE:
        if (MCResolution == RFRONT_STANDARD_WIDTH)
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
        if (MCResolution == RFRONT_STANDARD_WIDTH)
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
    int i;
    int XMid;

    Mess_SetScale(RFRONT_HIGH_RES_SCALE);
    XMid = MCResolution >> 1;

    if ((MCState == LVSTATUS_LOADING) &&
        (GLoadAction - 1 < 2U))
    {
        char *load;

        for (i = 0; i < 2; i++)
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
        for (i = 0; i < 4; i++)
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
        if (OldMCState == LVSTATUS_CHECKINGCARDPAUSE)
        {
            // The checking pause can transition directly to the live state.
        }
        else if (OldMCState == LVSTATUS_HIRESREFRESH1)
        {
            OldMCState = LVSTATUS_HIRESREFRESH2;
            return;
        }
        else if (OldMCState == LVSTATUS_HIRESREFRESH2)
        {
            OldMCState = LVSTATUS_HIRESREFRESH3;
            return;
        }
        else
        {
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
    Mess_SetTextJustify(0);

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
        if (MCResolution == RFRONT_STANDARD_WIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_SELECTFILE:
    {
        // Reuse one prompt buffer while this screen is active.
        static char msg[32];

        if (pVertMenu == 0)
        {
            pVertMenu = new VerticalMenu(
                100, 398, 15, VertMenuItem,
                (NumVertMenuItems < 6) ? NumVertMenuItems : 5,
                0, 0, 0);
            sprintf(msg, GameText.pHiResScroll, GameText.pHiResUpOrDown);
            Front_DirtyRectText(XMid, 380, msg);
        }

        for (i = 0; i < 5; i++)
        {
            if ((i != pVertMenu->getSelected()) ||
                (VertMenuTopChanged != 0))
            {
                pVertMenu->setString(
                    i, VertMenuItem[VertMenuTopIndex + i]);
            }
        }

        if (NumVertMenuItems > 5)
        {
            if (((TTime / 20) & 3) != 0)
            {
                int up;
                int canScrollBothWays;

                RGBGreen();
                up = VertMenuTopIndex > 0;
                canScrollBothWays =
                    VertMenuTopIndex < NumVertMenuItems - 5;
                if (up && canScrollBothWays)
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
        if (MCResolution == RFRONT_STANDARD_WIDTH)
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
        if (MCResolution == RFRONT_STANDARD_WIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_LOADCOMPLETED:
        RGBRed();
        Front_DirtyRectText(XMid, 220, "Video loaded");
        if (MCResolution == RFRONT_STANDARD_WIDTH)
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
        if (MCResolution == RFRONT_STANDARD_WIDTH)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;

    case LVSTATUS_BUILDMENU:
        break;

    default:
        break;
    }

    return;
}

/**
 * Test whether the active name consists only of spaces or terminators.
 *
 * @return 1 when the name is blank, otherwise 0.
 */
int NameWasBlank(void) {
    int i;

    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        if (SaveGameName[i] == 0)
            return 1;
        if (SaveGameName[i] != ' ')
            return 0;
    }

    return 1;
}

/**
 * Build the next default VIDEO or CAREER name and advance its suffix.
 */
void FillInDefaultName(void) {
    /** Rolling suffixes retained between blank-name acceptances. */
    static int Video = 0;
    static int Career = 0;
    if (GSaveAction == SAVE_VIDEO) {
        SaveGameName[0] = 'V';
        SaveGameName[1] = 'I';
        SaveGameName[2] = 'D';
        SaveGameName[3] = 'E';
        SaveGameName[4] = 'O';
        SaveGameName[5] = ' ';
        SaveGameName[6] = Video + 'A';
        Video = (Video + 1) % 26;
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
    Career = (Career + 1) % 26;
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

/** Check the same file category when counting and listing card entries. */
static inline bool DirectoryFileMatches(int slot, const EFileType &wanted)
{
    return FileType[slot] == wanted;
}

/**
 * Advance the save/load memory-card state machine by one frame.
 *
 * @return The front-end state to run next: STATUS_MEMCARDMENUS while the
 *         card screens stay up, otherwise the state they hand control to.
 */
EPausedStatus Front_MemCardUpdate(void) {
    // Retry state belongs only to the memory-card state machine.
    static int Delay;
    static int Retries;
    int Activated;
    int GoBack;
    int AnyButton;
    int Start;

    TTime++;
    if ((TTime & 1) != 0)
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
            CheckingCardPause = 10;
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
        case CARD_STATUS_READY:
            SaveFreeBlocks = Card_GetDirAndFreeBlocks(0, 0);
            if (GSaveAction == SAVE_GAME)
            {
                SaveNeedBlocks = RFRONT_CAREER_BLOCKS;
                if (SaveFreeBlocks < RFRONT_CAREER_BLOCKS && !GHasCareerLoaded)
                {
                    MCState = SVSTATUS_CARDFULL;
                    break;
                }
                if (GHasCareerLoaded != 0)
                {
                    for (int i = 0; i < CARD_NAME_LENGTH; ++i)
                    {
                        SaveGameName[i] = StoredCareerName[i];
                    }
                    MCState = SVSTATUS_SAVING;
                    Delay = 4;
                    Retries = 4;
                }
                else
                {
                    MCState = SVSTATUS_ENTERNAME;
                    InitEnterName();
                }
                break;
            }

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
            break;

        case CARD_STATUS_NO_CARD:
            MCState = SVSTATUS_INSERTCARD;
            break;

        case CARD_STATUS_UNFORMATTED:
            MCState = SVSTATUS_UNFORMATTEDCARD;
            pYesNoMenu->SetLine(
                pYesNoMenu->FindEntry(GameText.pNo));
            break;
        }
        break;

    case SVSTATUS_CARDFULL:
        switch (CardStatus)
        {
        case CARD_STATUS_NO_CARD:
            MCState = SVSTATUS_INSERTCARD;
            break;

        case CARD_STATUS_UNFORMATTED:
        case CARD_STATUS_NEW:
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
            break;

        default:
            break;
        }
        if (AnyButton != 0)
        {
            SFX_PlayX(2, RFRONT_SFX_VOLUME, 0);
            return SaveReturnState();
        }
        break;

    case SVSTATUS_ENTERNAME:
    {
        int UpDown = GetUpDown();

        if (UpDown == -1)
        {
            SizeUp = 16;
            SFX_PlayX(17, RFRONT_SFX_VOLUME, 0);
            char &letter = SaveGameName[CursorPos];
            if (letter == ' ' || letter == '\0')
            {
                letter = 'A';
            }
            else
            {
                ++letter;
                if (letter > 'Z')
                {
                    letter = ' ';
                }
            }
        }

        if (UpDown == 1)
        {
            SizeUp = 16;
            SFX_PlayX(17, RFRONT_SFX_VOLUME, 0);
            char &letter = SaveGameName[CursorPos];
            if (letter == ' ' || letter == '\0')
            {
                letter = 'Z';
            }
            else
            {
                --letter;
                if (letter < 'A')
                {
                    letter = ' ';
                }
            }
        }

        if ((Pad[0].Left.Triggered != 0) ||
            (Pad[1].Left.Triggered != 0))
        {
            SizeUp = 16;
            SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
            Pad[0].Left.Triggered = 0;
            Pad[1].Left.Triggered = 0;
            CursorPos--;
            if (CursorPos < 0)
            {
                CursorPos = CARD_NAME_LENGTH - 1;
            }
        }

        if ((Pad[0].Right.Triggered != 0) ||
            (Pad[1].Right.Triggered != 0))
        {
            SizeUp = 16;
            SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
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

        if (GoBack != 0)
        {
            SFX_PlayX(2, RFRONT_SFX_VOLUME, 0);
            return SaveReturnState();
        }

        if (CardStatus == CARD_STATUS_NO_CARD && !VideoToDisk)
        {
            MCState = SVSTATUS_INSERTCARD;
        }

        if ((Activated != 0) && (!VideoToDisk))
        {
            SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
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
                ((GSaveAction != SAVE_GAME) ||
                 (GHasCareerLoaded == 0)))
            {
                MCState = SVSTATUS_OKTOOVERWRITE;
                int entry = pYesNoMenu->FindEntry(GameText.pNo);
                pYesNoMenu->SetLine(
                    entry);
                pYesNoMenu->CentreY();
            }
            else
            {
                MCState = SVSTATUS_SAVING;
                Delay = 4;
                Retries = 4;
            }
        }

        if ((Activated != 0) && (VideoToDisk))
        {
            SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
            MCState = SVSTATUS_SAVING2;
        }
        break;
    }

    case SVSTATUS_OKTOOVERWRITE:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes))
            {
                SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
                MCState = SVSTATUS_SAVING;
                Delay = 4;
                Retries = 4;
            }
            else
            {
                SFX_PlayX(2, RFRONT_SFX_VOLUME, 0);
                MCState = SVSTATUS_ENTERNAME;
                InitEnterName();
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, RFRONT_SFX_VOLUME, 0);
            MCState = SVSTATUS_ENTERNAME;
            InitEnterName();
        }
        break;

    case SVSTATUS_INSERTCARD:
        switch (CardStatus)
        {
        case CARD_STATUS_UNFORMATTED:
        case CARD_STATUS_READY:
        case CARD_STATUS_NEW:
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
            break;
        }
        if (AnyButton != 0)
        {
            SFX_PlayX(2, RFRONT_SFX_VOLUME, 0);
            return SaveReturnState();
        }
        break;

    case LVSTATUS_UNFORMATTEDCARD:
        if (CardStatus == CARD_STATUS_NO_CARD)
        {
            MCState = LVSTATUS_INSERTCARD;
        }
        if (AnyButton != 0)
        {
            unsigned int sound = 145;
            if (GoBack != 0)
            {
                sound = 147;
            }
            SFX_PlayX(sound, RFRONT_SFX_VOLUME, 0);
            return SaveReturnState();
        }
        break;

    case SVSTATUS_UNFORMATTEDCARD:
        pYesNoMenu->Update();
        switch (CardStatus)
        {
        case CARD_STATUS_READY:
        case CARD_STATUS_NEW:
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
            break;

        case CARD_STATUS_NO_CARD:
            MCState = SVSTATUS_INSERTCARD;
            break;
        }

        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes))
            {
                SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
                MCState = SVSTATUS_FORMATTING;
                Delay = 4;
                Retries = 4;
            }
            else
            {
                SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
                return SaveReturnState();
            }
        }

        if (GoBack != 0)
        {
            SFX_PlayX(2, RFRONT_SFX_VOLUME, 0);
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
        }
        break;

    case SVSTATUS_FORMATTING:
        GSoftResetEnabled = 0;
        if (CardStatus == CARD_STATUS_NEW || CardStatus == CARD_STATUS_NO_CARD)
        {
            MCState = SVSTATUS_FORMATFAILED;
            Delay = 75;
            break;
        }

        Delay--;
        if (Delay >= 0)
        {
            break;
        }
        if (CardStatus == CARD_STATUS_PENDING)
        {
            break;
        }

        if (Card_FormatCard(0, 0) == 1)
        {
            MCState = SVSTATUS_FORMATSUCCEEDED;
            Delay = 75;
        }
        else
        {
            Retries--;
            if (Retries < 0)
            {
                MCState = SVSTATUS_FORMATFAILED;
                Delay = 75;
            }
            else
            {
                Delay = (4 - Retries) * 60;
            }
        }
        break;

    case SVSTATUS_SAVEFAILED:
    case SVSTATUS_SAVECOMPLETED:
        if (Activated != 0)
        {
            SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
            return SaveReturnState();
        }
        break;

    case SVSTATUS_FORMATFAILED:
    case SVSTATUS_FORMATSUCCEEDED:
        Delay--;
        if (Delay < 0)
        {
            if (CardStatus == CARD_STATUS_NO_CARD)
            {
                MCState = SVSTATUS_INSERTCARD;
            }
            else
            {
                MCState = SVSTATUS_CHECKINGCARDPAUSE;
            }
        }

        if (AnyButton != 0)
        {
            unsigned int sound = 5;
            if (GoBack != 0)
            {
                sound = 2;
            }
            SFX_PlayX(sound, RFRONT_SFX_VOLUME, 0);
            MCState = SVSTATUS_CHECKINGCARDPAUSE;
        }
        break;

    case SVSTATUS_SAVING:
    {
        int WriteError;

        GSoftResetEnabled = 0;
        if (CardStatus == CARD_STATUS_NO_CARD)
        {
            MCState = SVSTATUS_SAVEFAILED;
            Delay = 75;
        }

        Delay--;
        if (Delay >= 0)
        {
            break;
        }
        if (CardStatus == CARD_STATUS_PENDING)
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
                for (int i = 0; i < CARD_NAME_LENGTH; i++)
                    StoredCareerName[i] = SaveGameName[i];
            }
        }
        else
        {
            MCState = SVSTATUS_SAVEFAILED;
            Delay = 75;
        }
        break;
    }

    case SVSTATUS_SAVING2:
    {
        GSoftResetEnabled = 0;
        unsigned char first = SaveGameName[0];
        if (first - 'A' >= 26U)
        {
            SaveGameName[0] = 'A';
            first = 'A';
        }

        if (first >= 'K')
        {
            MCState = SVSTATUS_ENTERNAME;
            Activated = 0;
            GoBack = 0;
        }
        else
        {
            char save_name[16];
            memcpy(save_name, "demoX.rec", sizeof("demoX.rec"));
            save_name[4] = first;
            printf("Saving Replay %s", save_name);
            Card_WriteReplayToDisk(
                THPS_VIDEO_FILE, save_name);
            MCState = SVSTATUS_SAVECOMPLETED;
        }
        break;
    }

    case SVSTATUS_DELETEQUERY:
        if (AnyButton != 0)
        {
            SFX_PlayX(5, RFRONT_SFX_VOLUME, 0);
        }
        break;

    case LVSTATUS_FULLCARDCHECK:
        if (CardStatus == CARD_STATUS_READY)
        {
            if (Card_GetDirAndFreeBlocks(0, 0) != 0)
            {
                goto return_to_front_state;
            }
            MCState = LVSTATUS_FULLCARDWARNING;
        }
        else if (CardStatus != CARD_STATUS_PENDING && CardStatus != CARD_STATUS_NEW)
        {
            goto return_to_front_state;
        }
        break;

    return_to_front_state:
        return GReturnToState;

    case LVSTATUS_FULLCARDWARNING:
        if (AnyButton != 0)
        {
            unsigned int sound = 145;
            if (GoBack != 0)
            {
                sound = 147;
            }
            SFX_PlayX(sound, RFRONT_SFX_VOLUME, 0);
            if (GoBack == 0)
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
            CheckingCardPause = 10;
        }
        break;

    case LVSTATUS_CHECKINGCARD:
        switch (CardStatus)
        {
        case CARD_STATUS_READY:
            {
                SaveFreeBlocks = Card_GetDirAndFreeBlocks(0, 0);

                EFileType WantedFileType;
                if (GLoadAction == LOAD_GAME)
                {
                    WantedFileType = THPS_SAVE_FILE;
                }
                else
                {
                    WantedFileType = THPS_VIDEO_FILE;
                }

                int Vids = 0;

                for (int i = 0; i < CARD_DIRECTORY_ENTRIES; ++i)
                {
                    Vids += DirectoryFileMatches(i, WantedFileType);
                }

                if (Vids != 0)
                {
                    int m = 0;

                    for (int i = 0; i < CARD_DIRECTORY_ENTRIES; ++i)
                    {
                        if (DirectoryFileMatches(i, WantedFileType))
                        {
                            SCardHead CardHead;
                            char *p;

                            Card_ReadFileHeader(
                                SLOT_DIR[i].name, &CardHead);
                            p = ASCIIName[m];
                            int j;
                            for (j = 0; j < CARD_NAME_LENGTH; ++j)
                            {
                                const int offset = CARD_TITLE_NAME_OFFSET + j * CARD_TITLE_CHAR_BYTES;
                                if (CardHead.Title[offset] == 0)
                                {
                                    *p++ = '\0';
                                    break;
                                }
                                if (CardHead.Title[offset] == SJIS_LETTER_LEAD)
                                {
                                    *p = CardHead.Title[offset + 1] - SJIS_LETTER_OFFSET;
                                }
                                else
                                {
                                    *p = ' ';
                                }
                                ++p;
                            }

                            VertMenuItem[m] = ASCIIName[m];
                            *p = '\0';
                            VertMenuItemIndex[m] = i;
                            ++m;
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

        case CARD_STATUS_NO_CARD:
            MCState = LVSTATUS_INSERTCARD;
            break;

        case CARD_STATUS_UNFORMATTED:
            MCState = LVSTATUS_UNFORMATTEDCARD;
            break;
        }
        break;

    case LVSTATUS_INSERTCARD:
        switch (CardStatus)
        {
        case CARD_STATUS_UNFORMATTED:
        case CARD_STATUS_READY:
        case CARD_STATUS_NEW:
            MCState = LVSTATUS_CHECKINGCARDPAUSE;
            break;
        }
        if (AnyButton != 0)
        {
            unsigned int sound = 145;
            if (GoBack != 0)
            {
                sound = 147;
            }
            SFX_PlayX(sound, RFRONT_SFX_VOLUME, 0);
            return SaveReturnState();
        }
        break;

    case LVSTATUS_NOFILES:
        if (AnyButton != 0)
        {
            unsigned int sound = 145;
            if (GoBack != 0)
            {
                sound = 147;
            }
            SFX_PlayX(sound, RFRONT_SFX_VOLUME, 0);
            return SaveReturnState();
        }
        break;

    case LVSTATUS_SELECTFILE:
        VertMenuTopChanged = 0;

        if ((Pad[0].Up.Triggered != 0) ||
            (Pad[1].Up.Triggered != 0))
        {
            Pad[0].Up.Triggered = 0;
            Pad[1].Up.Triggered = 0;
            if (pVertMenu->getSelected() > 0)
            {
                pVertMenu->up();
            }
            else
            {
                if (VertMenuTopIndex > 0)
                {
                    VertMenuTopIndex--;
                    VertMenuTopChanged = 1;
                }
            }
        }

        if ((Pad[0].Down.Triggered != 0) ||
            (Pad[1].Down.Triggered != 0))
        {
            Pad[0].Down.Triggered = 0;
            Pad[1].Down.Triggered = 0;
            if (VertMenuTopIndex < NumVertMenuItems - 5)
            {
                VertMenuTopIndex++;
                VertMenuTopChanged = 1;
            }
            else if (pVertMenu->getSelected() < 4)
            {
                pVertMenu->down();
            }
        }

        if (GoBack != 0 || CardStatus == CARD_STATUS_NO_CARD)
        {
            SFX_PlayX(147, RFRONT_SFX_VOLUME, 0);
            goto return_to_front_state;
        }

        if (Activated != 0)
        {
            Card_SetSelectedFile(
                SLOT_DIR[
                    VertMenuItemIndex[
                        VertMenuTopIndex +
                        pVertMenu->getSelected()]]
                    .name);
            SFX_PlayX(145, RFRONT_SFX_VOLUME, 0);
            MCState = LVSTATUS_LOADING;
        }
        break;

    case LVSTATUS_LOADING:
        GSoftResetEnabled = 0;
        switch (GLoadAction)
        {
        case LOAD_VIDEO:
        {
            VblankUpdateBar = 1;
            int loadError = Card_Load(
                THPS_VIDEO_FILE, GVInfo1.pBlockStart, 0);
            VblankUpdateBar = 0;
            if (loadError != 0)
            {
                MCState = LVSTATUS_LOADFAILED;
                break;
            }

            SVideoHead *VH = Card_VideoHeader(GVInfo1.pBlockStart);
            GVInfo1.NumFrames = VH->NumFrames;
            for (int i = 0; i < 5; ++i)
            {
                GVInfo1.Highlights[i] = VH->Highlights[i];
            }
            MCState = LVSTATUS_LOADCOMPLETED;
            break;
        }

        case LOAD_VIDEO_HEADER:
        {
            if (Card_Load(
                    THPS_VIDEO_HEADER, GVInfo1.pBlockStart, 0))
            {
                MCState = LVSTATUS_LOADFAILED;
                break;
            }

            SVideoHead *VH = Card_VideoHeader(GVInfo1.pBlockStart);
            GVideoRestart.NumSkaters = VH->NumSkaters;
            GVideoRestart.Skater = VH->Skater;
            GVideoRestart.Skater2 = VH->Skater2;
            GVideoRestart.Level = VH->Level;
            GVideoRestart.GGame = VH->GGame;
            GVInfo1.NumFrames = VH->NumFrames;
            for (int i = 0; i < 5; ++i)
            {
                GVInfo1.Highlights[i] = VH->Highlights[i];
            }
            MCState = LVSTATUS_LOADCOMPLETED;
            break;
        }

        case LOAD_GAME:
        {
            /* Read the full file for the checksum. Only the SCareer part
             * of its payload belongs in GCareer. */
            unsigned long *pTmp =
                static_cast<unsigned long *>(Mem_New(CARD_COMPLETE_FILE_SIZE, 1, 1));
            EMemCardState nextState;
            if (Card_Load(THPS_SAVE_FILE, pTmp, 0) != 0)
            {
                nextState = LVSTATUS_LOADFAILED;
            }
            else
            {
                memcpy(&GCareer, Card_Payload(pTmp), sizeof(GCareer));
                GHasCareerLoaded = 1;
                GLoadedCareerIsSaved = 0;
                SCardHead *head = reinterpret_cast<SCardHead *>(pTmp);
                Front_ExtractASCIINameFromSJIS(
                    head->Title + CARD_TITLE_NAME_OFFSET, StoredCareerName);
                nextState = LVSTATUS_LOADCOMPLETED;
            }
            MCState = nextState;
            Mem_Delete(pTmp);
            break;
        }

        default:
            break;
        }
        break;

    case LVSTATUS_LOADFAILED:
        if (AnyButton != 0)
        {
            unsigned int sound = 145;
            if (GoBack != 0)
            {
                sound = 147;
            }
            SFX_PlayX(sound, RFRONT_SFX_VOLUME, 0);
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
 * Clear the replay restart descriptor to its inactive sentinel state.
 */
void Front_ClearGVideoRestartData(void) {
    GVideoRestart.NumSkaters = 0;
    GVideoRestart.Skater = -1;
    GVideoRestart.Skater2 = -1;
    GVideoRestart.Level = -1;
    GVideoRestart.GGame = -1;
}
