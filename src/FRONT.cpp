// FRONT.cpp -- Front-end menus, pause flow, and level-loading coordination.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "FRONT.h"
#include "M3DINIT.h"
#include "INIT.h"
#include "PHYSICS.h"
#include "BIT.h"
#include "RFRONT.h"
#include "VIDEO.h"
#include "STATS.h"
#include "STARTUPGAMESTATE.h"
#include "FRONTFLOWSTATE.h"
#include "STARTSCREEN.h"
#include "DEMOTIMER.h"
#include "SOUNDLEVELS.h"
#include "FRONTSTATUS.h"
#include "YESNOMENU.h"
#include "CURRENTGAMELEVEL.h"
#include "GLEVEL.h"
#include "VIDEOINFO.h"
#include "OTENTRY.h"
#include "PDOUBLEBUFFER.h"
#include "CMENU.h"
#include "FONTTOOLS.h"
#include "TEXTEFFECTS.h"
#include "PAD.h"
#include "PSXREGION.h"
#include <LIBGPU.H>
#include "LOCALTXT.h"
#include "SVIDEOINFO.h"
#include "SCREENTOOLS.h"
#include "CBRUCE.h"
#include "CTAPE.h"
#include "SANIMFRAME.h"
#include "SFX.h"
#include "LEVELEDITOR.h"
#include "MESS.h"
#include "LEVELGENERATOR.h"
#include "PANEL.h"
#include "TAPES.h"
#include "TRIG.h"
#include "SHELL.h"
#include "CARD.h"
#include "CAREER.h"
#include "FLASH.h"
#include "MIPS.h"
#include "UTILS.h"
#include "FONT.h"
#include "MECHLIST.h"
#include "IMAGE.h"
#include "SHELLUTILS.h"
#include "PROMPTSCREENELEMENT.h"
#include "DB.h"
#include "GAMEPREFERENCES.h"
#include "FRONTTIMERS.h"

/* Collected-tape objects and the HORSE falling-text effect. */
#include "GTAPE.h"
#include "MAIN.h"
#include "COMPETITION.h"
#include <STDIO.H>
#include <MEMORY.H>
#include <STRINGS.H>
#include "GSKATER_STATE.h"
#include "RCOSSIN.h"
#include "RESTARTNAMETABLES.h"
#include "FILEIO.h"
#include "SPOOL.h"
#include "CREATE.h"
#include "RAIL.h"
#include "DEMONAME.h"

struct SFrontBackground {
    char *pLibName;
    char *pEnvName;
    char *pSizesName;
    VECTOR Focus;
    Sint32 HorizDist;
    Sint32 Altitude;
};

// Globals

/** Cheat, competition and HORSE menu state. */
Sint32 Cheat_AllTapes;
Sint32 GHorseSounded;
Sint32 GHorseScale;
Sint32 GCompoSounded;
Sint32 NextHorseMode;
Sint32 NextHorsePlayer;
Sint32 NextHorseScore;
Sint32 NextHorseRestart;
Sint32 NextHorseLetters[2];

#include "REDBOOK.h"

/**
 * Loading-screen main loop, run before a level loads; does nothing.
 */
void LoadingScreen_Main(void)
{
}

/*
 * Front-end settings and timers.
 */
Sint32 GHorseContinue = 0;
Sint32 MIDILEVEL = SfxUnityGain;
Sint32 SFXLEVEL = SfxUnityGain;
Sint32 XALEVEL = XaMaxLevel / 2;
Sint32 TitleTimeout = 20;
bool GRollCredits = false;
Sint32 GHighScoreLineIndex = -1;
Sint32 GHighScoreInitialCursorPos = 0;
Sint32 GSoftResetEnabled = 1;
EPausedStatus Status = STATUS_NORMAL;

/** Front-end transition flags and timers for demos, pauses and competitions. */
Sint32 BackOut;
Sint32 StartScreen;
Sint32 DemoTimer;
SONG_POS Paused_SongPos;
Sint32 Front_OnTime;
Sint32 StatsMode;
Sint32 GStart1;
Sint32 GStart2;
Uint32 JudgeTimer;
Uint32 LadderTimer;
Uint32 WinLoseTimer;

/**
 * Save-game state for a new game: trigger file skul_t from its Re_Start_School
 * restart, with 100 health, 3 smart bombs, 5 lives and default preferences.
 */
const SSaveGame DefaultGameState = {
    0,
    {
        "skul_t",
        "Re_Start_School",
        0,
        0,
        0,
        1,
        0,
        {0, 0, 0, 0, 0, 0, 0, 0},
        100,
        3,
        5,
    },
    {
        1,
        SfxUnityGain / 2,
        48,
        180,
        1,
        4,
        8,
        2,
        1,
        4,
        8,
        2,
    },
};

CTape *GTape[CareerOrdinaryGoalCount] = {};
FallingTextEffect GHorseFallingText;

// Prototypes
Uint32 Front_CalculateGameChecksum(SSaveGame &game);
static void InitStatsSwisch(void);
static void PrintPaused(void);
Sint32 Graffiti_Stats(CBruce *pSkater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 Win, Sint32 Lose, Sint32 Streak, Sint32 High);
static void CommonSwitchOnMenuCode(void);

// Globals
// The menu has ten steps. Saving uses the reduced ratio 12/10 = 6/5.
static const Sint32 MenuVolumeSteps = 10;
static Sint32 soundVol;
static Sint32 musicVol;

// Functions

/**
 * Soft-reset clear, called before the front end launches a level; does nothing.
 */
void ClearSoftReset(void)
{
}

/**
 * Tells the loading screen which level is about to load; does nothing.
 *
 * @param a  Level about to load; ignored.
 * @param b  Loading-screen mode, 1 when launched from the front end; ignored.
 * @param c  Ignored; the front end passes 0.
 */
void LoadingScreen_SetCurrentLevel(Sint32 a, Sint32 b, Sint32 c)
{
}

/**
 * Flicker synchronisation, called before each hi-res frame is drawn; does
 * nothing.
 */
void FlickerSync(void)
{
}

/**
 * Flashes the "demo mode" caption while a demo is running.
 *
 * demo_tick counts down over a 48-frame cycle and the caption is drawn for
 * all but the last 12 frames of it, once per half of the screen in a
 * two-player game.
 */
void Front_PrintDemo(void)
{
    static Sint32 demo_tick = 48;
    if (--demo_tick == 0)
    {
        demo_tick = 48;
    }
    if (demo_tick >= 13)
    {
        if (GNumberOfPlayers == 2)
        {
            Mess_SetTextJustify(0);
            Mess_SetScale(255);
            Mess_SetRGB(150, 100, 25, 0);
            Mess_DrawText(128, 35, "demo mode", 1, 0, 256, 0);
            Mess_DrawText(384, 35, "demo mode", 1, 0, 256, 0);
        }
        else
        {
            Mess_SetTextJustify(0);
            Mess_SetScale(255);
            Mess_SetRGB(150, 100, 25, 0);
            Mess_DrawText(256, 35, "demo mode", 1, 0, 256, 0);
        }
    }
}

/**
 * Draws a temporary full-screen sprite into both display buffers, then deletes
 * it.
 *
 * The int result is never set, so callers must not use it.
 *
 * @param pName  Name of the sprite image to display.
 */
Sint32 Front_DisplayScreen(char *pName)
{
    Sprite2 *pBackground = new Sprite2(pName, 1, 0, 0);
    for (Sint32 i = 0; i < 2; i++)
    {
        Db_FlipClear();
        CalcPolyBufferEnd();
        pBackground->draw(0, 0, 0);
        DrawSync(0);
        Pause(1);
        Db_DisplayDraw();
    }
    if (pBackground != 0)
    {
        delete pBackground;
    }
}

/**
 * Clears the HORSE game state: the letter-sound-played flag, current player,
 * mode, score, start flag, restart point, both players' letter counts, the
 * word-entry cursor and the chosen-word flag.
 *
 * Sets GHorseClearInput2 so the game loop keeps clearing the second pad's
 * input.
 */
void Horse_Reset(void)
{
    GHorseSounded = 0;
    GHorsePlayer = 0;
    GHorseMode = 0;
    GHorseScore = 0;
    GHorseDoneStart = 0;
    GHorseRestart = 0;
    GHorseLetters[0] = 0;
    GHorseLetters[1] = 0;
    GHorseCursorPos = 0;
    GHorseWordChosen = 0;
    GHorseClearInput2 = 1;
}

/**
 * Draws both players' HORSE labels and the HORSE word, showing each earned
 * letter and a dash for each letter not yet earned.
 *
 * @param pNumLetters  Earned-letter counts for players one and two.
 */
void Horse_DisplayWords(Sint32 *pNumLetters)
{
    char Got[30];
    Mess_SetScale(256);
    Mess_SetTextJustify(0);
    Sint32 i = 0;
    // Cursor over the players' letter counts.
    Sint32 *pNums = pNumLetters;
    do
    {
        char *pLetter = GCareer.Options.HorseWord;
        Sint32 Letters = *pNums;
        char *pGot = Got;
        Uint8 Letter = *pLetter;
        if (Letter != 0)
        {
            char Dash = '-';
            do
            {
                if (Letters != 0)
                {
                    Letters--;
                    *pGot++ = *pLetter++;
                }
                else
                {
                    *pGot++ = Dash;
                    pLetter++;
                }
                Letter = *pLetter;
            } while (Letter != 0);
        }
        *pGot = 0;
        if (i == 0)
        {
            Mess_SetRGB(80, 80, 128, 0);
            Mess_DrawText(86, 32, "PLAYER 1", 0, 0, 256, 0);
        }
        else
        {
            Mess_SetRGB(128, 80, 80, 0);
            Mess_DrawText(426, 32, "PLAYER 2", 0, 0, 256, 0);
        }
        Sint32 off = (1 - i) * 340;
        Sint32 x = 426 - off;
        Mess_DrawText(x, 48, Got, 0, 0, 256, 0);
        i++;
        pNums++;
    } while (i < 2);
}

/*
 * Front-end backgrounds, saved game states, the demo name, stats-line
 * positions and the sound menu's level text.
 */
Sint32 CurrentFrontBackground = 0;
SFrontBackground FrontBackgrounds[3] = {
        {
            "roof_lib",
            "roof_1",
            "roofback",
            {7374, -1181, 5332, 0},
            1744,
            768,
        },
        {
            "sewr_lib",
            "sewr_4",
            "sewrback",
            {-11280, 10930, 86269, 0},
            3536,
            2304,
        },
        {
            "",
            "",
            "",
            {0, 0, 0, 0},
            0,
            0,
        },
    };
SSaveGame LastGameState = {};
SSaveGame StartupGameState = {};
char DemoName[30] = {};
Sint32 StatsLeft[8] = {};
Sint32 StatsRight[8] = {};
char soundBuf[24] = {};
char musicBuf[24] = {};

/*
 * Level size data, pause state, menu wobble and auto-repeat timers, the
 * buttons animation and the menu pointers.
 */
const Uint32 *pSizeData = 0;
Sint32 GamePaused = 0;

static Sint32 WobbleAmplitude = 0;
static Sint32 WobbleT = 0;
static Sint32 UpDownAutoRepeatTimer = 0;

Sint32 LeftRightAutoRepeatTimer = 0;
SAnimFrame *ButtonsAnim = 0;
Sint32 VoiceLevelGotFocus = 0;

CMenu *pYesNoMenu = 0;
CMenu *pESMenu = 0;
CMenu *pVSMenu = 0;
CMenu *pVS2Menu = 0;
CMenu *pVS3Menu = 0;
CMenu *pEHMenu = 0;
CMenu *pERMMenu = 0;
CMenu *pSoundMenu = 0;

/**
 * Moves the eight lines of the statistics screen off screen ready to slide in.
 *
 * StatsLeft starts left of the screen and StatsRight right of it, each line
 * 30 pixels further out than the one below it, so the lines arrive in turn.
 */
static void InitStatsSwisch(void)
{
    for (Sint32 i = 0; i < 8; i++)
    {
        StatsLeft[i] = -100 - (4 - i) * 30;
        StatsRight[i] = (4 - i) * 30 + 612;
    }
}

/**
 * Tells whether the current level is a competition being played in the
 * single-player career game (GGame 1).
 *
 * @return true during a single-player competition, otherwise false.
 */
bool InCompetition(void)
{
    if (Levels[GLevel].isCompetition != 0 && GGame == GAME_CAREER)
        return true;
    return false;
}

/**
 * Creates a front-end menu and initializes each entry's color and scale
 * animation state.
 *
 * @param x horizontal text position
 * @param y initial vertical text position
 * @param Justification text justification of the entries: 0 centred (the
 *                      only mode that draws the cursor arrows), 1 left, 2 right
 * @param HiScale scale used by the selected entry
 * @param LowScale scale used by unselected entries
 * @param LineSep vertical separation between visible entries
 */
CMenu::CMenu(Sint32 x, Sint32 y, Uint8 Justification, Sint32 HiScale, Sint32 LowScale, Sint32 LineSep)
{
    mX = x;
    mY = y;
    mJustification = Justification;
    mLineSep = LineSep;
    for (Sint32 i = 0; i < 15; i++)
    {
        mEntry[i].HiR = 182;
        mEntry[i].HiG = 132;
        mEntry[i].HiB = 36;
        mEntry[i].LowR = 122;
        mEntry[i].LowG = 122;
        mEntry[i].LowB = 122;
        mEntry[i].FadeUpCounter = 128;
        mEntry[i].HiScale = HiScale;
        mEntry[i].LowScale = LowScale;
    }
    SetLine(0);
}

/** Each menu entry borrows its display text from the caller. */
CMenu::~CMenu()
{
}

/** Centers the visible menu entries vertically on the 240-line display. */
void CMenu::CentreY()
{
    Sint32 totalclearance = 0;
    Sint32 numactivelines = 0;
    for (Sint32 i = 0; i < mNumLines; i++)
    {
        if (mEntry[i].Visible != 0)
        {
            totalclearance += mEntry[i].Clearance;
            numactivelines++;
        }
    }
    Sint32 menuheight = (numactivelines - 1) * mLineSep + totalclearance;
    mY = (240 - menuheight) / 2;
}

/**
 * Selects a menu line and resets every entry's current and target scale.
 *
 * @param Line selected entry index
 */
void CMenu::SetLine(Uint8 Line)
{
    mLine = Line;
    for (Sint32 i = 0; i < 15; i++)
    {
        Uint16 val;
        if (i == mLine)
        {
            val = mEntry[i].HiScale;
        }
        else
        {
            val = mEntry[i].LowScale;
        }
        mEntry[i].TargetScale = val;
        mEntry[i].CurrentScale = val;
    }
}

/**
 * Finds a menu entry by its displayed text.
 *
 * @param pString text to find
 * @return matching entry index, or zero when no entry matches
 */
Sint32 CMenu::FindEntry(const char *pString)
{
    Sint32 i = 0;
    if (mNumLines == 0)
        return 0;
    do
    {
        if (Utils_CompareStrings(pString, mEntry[i].pString,
                                 (Uint32)-1) != 0)
        {
            return i;
        }
        i++;
        if (i >= mNumLines)
            break;
    } while (1);
    return 0;
}

/**
 * Appends a visible, enabled menu entry.
 *
 * @param pString text displayed for the new entry
 */
void CMenu::AddEntry(const char *pString)
{
    mEntry[mNumLines].pString = (char *)pString;
    mEntry[mNumLines].Visible = 1;
    mEntry[mNumLines].Enabled = 1;
    mEntry[mNumLines].Clearance = 0;
    mNumLines++;
}

/**
 * Makes the named entry visible.
 *
 * @param pString text identifying the entry
 */
void CMenu::EntryOn(const char *pString)
{
    Sint32 idx = FindEntry(pString);
    mEntry[idx].Visible = 1;
}

/**
 * Hides the named entry.
 *
 * @param pString text identifying the entry
 */
void CMenu::EntryOff(const char *pString)
{
    Sint32 idx = FindEntry(pString);
    mEntry[idx].Visible = 0;
}

/**
 * Reports whether the named entry is visible.
 *
 * @param pString text identifying the entry
 * @return one when visible, otherwise zero
 */
Sint32 CMenu::IsEntryOn(const char *pString)
{
    Sint32 idx = FindEntry(pString);
    return mEntry[idx].Visible == 1;
}

/**
 * Compares text with the currently selected entry.
 *
 * @param pString text to compare
 * @return nonzero when the selected entry has the requested text
 */
Sint32 CMenu::ChoiceIs(const char *pString)
{
    return Utils_CompareStrings(
        pString, mEntry[mLine].pString, (Uint32)-1);
}

/** Renders the visible entries and highlights the current selection. */
void CMenu::Display()
{
    Mess_SetTextJustify(mJustification);
    Sint32 y = mY;

    for (Sint32 i = 0; i < mNumLines; i++)
    {
        y += mEntry[i].Clearance;
        if (mEntry[i].Visible != 0)
        {
            if (mEntry[i].CurrentScale > 0)
            {
                Mess_SetScale(mEntry[i].CurrentScale);
                if (i == mLine)
                {
                    Mess_SetRGB(mEntry[i].HiR, mEntry[i].HiG,
                        mEntry[i].HiB, 0);
                    mEntry[i].FadeUpCounter = 0;
                }
                else
                {
                    if (mEntry[i].Enabled != 0)
                        mEntry[i].FadeUpCounter = 128;
                    else
                        mEntry[i].FadeUpCounter = 64;
                    Mess_SetRGB(
                        (mEntry[i].LowR *
                                         mEntry[i].FadeUpCounter) >> 7,
                        (mEntry[i].LowG *
                                         mEntry[i].FadeUpCounter) >> 7,
                        (mEntry[i].LowB *
                                         mEntry[i].FadeUpCounter) >> 7, 0);

                    mEntry[i].FadeUpCounter += 60;
                    if (mEntry[i].FadeUpCounter > 128)
                        mEntry[i].FadeUpCounter = 128;
                }

                if (mEntry[i].CurrentScale > mEntry[i].LowScale)
                    Mess_SetSort(0);
                else
                    Mess_SetSort(1);
                Sint32 length = Mess_DrawText(mX, y, mEntry[i].pString,
                    0, 0, 0, 0);
                if (mHasCursor != 0 && i == mCursorLine &&
                    mJustification == 0)
                {
                    Sint32 off =
                        length * mEntry[i].CurrentScale / 512 +
                        mEntry[i].CurrentScale * 14 / 256;

                    POLY_F3 *leftpoly = (POLY_F3 *)pPoly;
                    POLY_F3 *rightpoly = leftpoly + 1;
                    Uint8 *newppoly =
                        (Uint8 *)(rightpoly + 1);
                    if (newppoly <= PolyBufferEnd)
                    {
                        pPoly = (Uint32 *)newppoly;
                        setPolyF3(leftpoly);
                        setPolyF3(rightpoly);
                        setRGB0(leftpoly, 255, 0, 0);
                        leftpoly->x0 = mX - off;
                        leftpoly->y0 = y;
                        leftpoly->x1 = leftpoly->x0 - 20;
                        leftpoly->y1 = y - 6;
                        leftpoly->x2 = leftpoly->x1;
                        leftpoly->y2 = y + 6;
                        setRGB0(rightpoly, 255, 0, 0);
                        rightpoly->x0 = mX + off;
                        rightpoly->y0 = y;
                        rightpoly->x1 = rightpoly->x0 + 20;
                        rightpoly->y1 = y - 6;
                        rightpoly->x2 = rightpoly->x1;
                        rightpoly->y2 = y + 6;
                        addPrim(pDoubleBuffer->PanelOT, leftpoly);
                        addPrim(pDoubleBuffer->PanelOT, rightpoly);
                    }
                }
            }

            y += mLineSep;
        }
    }
}

/**
 * Advances the visible menu selection from controller input and eases every
 * entry toward its selected or unselected display scale.
 */
void CMenu::Update()
{
    while (mEntry[mLine].Visible == 0)
    {
        mEntry[mLine].TargetScale = mEntry[mLine].LowScale;
        mEntry[mLine].CurrentScale = mEntry[mLine].LowScale;
        mLine++;
        if (mNumLines <= mLine)
            mLine = 0;
        mEntry[mLine].TargetScale = mEntry[mLine].HiScale;
        mEntry[mLine].CurrentScale = mEntry[mLine].LowScale;
    }

    if (Pad[0].Up.Pressed != 0 || Pad[0].Down.Pressed != 0 || Pad[1].Up.Pressed != 0 || Pad[1].Down.Pressed != 0)
    {
        if (UpDownAutoRepeatTimer == 0 || (UpDownAutoRepeatTimer > 15 && (UpDownAutoRepeatTimer & 3) == 0))
        {
            if (Pad[0].Up.Pressed != 0 || Pad[1].Up.Pressed != 0)
            {
                mEntry[mLine].TargetScale = mEntry[mLine].LowScale;
                do
                {
                    if (mLine != 0)
                    {
                        mLine--;
                    }
                    else
                    {
                        mLine = mNumLines - 1;
                    }
                } while (mEntry[mLine].Visible == 0 || mEntry[mLine].Enabled == 0);
                mEntry[mLine].TargetScale = mEntry[mLine].HiScale;
                SFX_PlayX(6, MenuSoundVolume, 0);
            }

            if (Pad[0].Down.Pressed != 0 || Pad[1].Down.Pressed != 0)
            {
                mEntry[mLine].TargetScale = mEntry[mLine].LowScale;
                do
                {
                    mLine++;
                    if (mNumLines <= mLine)
                        mLine = 0;
                } while (mEntry[mLine].Visible == 0 || mEntry[mLine].Enabled == 0);
                mEntry[mLine].TargetScale = mEntry[mLine].HiScale;
                SFX_PlayX(6, MenuSoundVolume, 0);
            }
        }
        UpDownAutoRepeatTimer++;
    }
    else
    {
        UpDownAutoRepeatTimer = 0;
    }

    Sint32 i = 0;
    while (i < mNumLines)
    {
        if (mEntry[i].CurrentScale < mEntry[i].TargetScale)
        {
            mEntry[i].CurrentScale += 40;
            if (mEntry[i].CurrentScale > mEntry[i].TargetScale)
            {
                mEntry[i].CurrentScale = mEntry[i].TargetScale;
            }
        }
        if (mEntry[i].CurrentScale > mEntry[i].TargetScale)
        {
            mEntry[i].CurrentScale -= 40;
            if (mEntry[i].CurrentScale < mEntry[i].TargetScale)
            {
                mEntry[i].CurrentScale = mEntry[i].TargetScale;
            }
        }
        i++;
    }
}

/**
 * Clears video memory to black and resets GameFade.
 *
 * The 511-line area is cleared first and then the last line, waiting for
 * each clear to finish.
 */
void Front_ClearScreen(void)
{
    GameFade = 0;
    RECT screen = {0, 0, 512, 511};
    ClearImage(&screen, 0, 0, 0);
    DrawSync(0);
    screen.y = 511;
    screen.h = 1;
    ClearImage(&screen, 0, 0, 0);
    DrawSync(0);
}

/** The demo retains the loading gauge state but never draws the gauge. */
static Sint32 GaugeOn = 0;
static Uint32 TotalProgress = 0;
static Uint32 TotalSize = 0;

// The earlier front end copies these rectangles to the stack. A flag
// remembers a pending read so its size counts once when loading finishes.
// The names of these four entries are inferred from the earlier code.
static RECT GaugeFrame = {106, 200, 300, 12};
static RECT GaugeInterior = {108, 201, 296, 10};
static Sint32 GaugeWasLoading = 0;
static RECT GaugeProgress = {108, 201, 0, 10};

static CMenu *pPausedMenu = 0;
static CMenu *pRestartsMenu = 0;

/**
 * Stores the current preferences in a save record; does nothing.
 *
 * @param Pref  Preferences of the save record being written; left unchanged.
 */
void Front_SavePreferences(SPreferences &Pref)
{
}

/**
 * Applies a save record's preferences to the game; does nothing.
 *
 * @param Pref  Preferences to apply; ignored.
 */
void Front_SetPreferences(const SPreferences &Pref)
{
}

/**
 * Sets up the front end for a level: points pSizeData at the sizes file, resets
 * StartupGameState and LastGameState to DefaultGameState, and builds the
 * yes/no, end-of-level, three replay, end-of-heat, next-player and sound-level
 * menus.
 *
 * The end-of-level menu offers Retry (Restart in a career competition), Level
 * Hints in a career non-competition level, Save Career in the career game, and
 * Quit; its other entries are always hidden.  The sound menu shows the sound
 * effect and music volumes on a 0-10 scale.
 */
void Front_Init(void)
{
    pSizeData = (const Uint32 *)&SizesFile;

    StartupGameState = DefaultGameState;
    LastGameState = DefaultGameState;

    pYesNoMenu = new CMenu;
    pYesNoMenu->AddEntry(GameText.pYes);
    pYesNoMenu->AddEntry(GameText.pNo);

    pESMenu = new CMenu;
    pESMenu->AddEntry(GameText.pUpdateSaveFile);
    pESMenu->AddEntry(
        ((Levels[GLevel].isCompetition != 0) && (GGame == GAME_CAREER))
            ? GameText.pRestart
            : GameText.pRetry);
    pESMenu->AddEntry(GameText.pLevelHints);
    pESMenu->AddEntry(GameText.pSelectLevel);
    pESMenu->AddEntry(GameText.pEquipmentSelect);
    pESMenu->AddEntry(GameText.pWatchReplay);
    pESMenu->AddEntry(GameText.pSaveCareer);
    pESMenu->AddEntry(GameText.pQuit);
    if (GGame != GAME_CAREER)
    {
        pESMenu->EntryOff(GameText.pSaveCareer);
    }
    if (GGame != GAME_CAREER || Levels[GLevel].isCompetition)
    {
        pESMenu->EntryOff(GameText.pLevelHints);
    }
    if (GGame != GAME_SINGLE_SESSION)
    {
        pESMenu->EntryOff(GameText.pUpdateSaveFile);
    }
    if ((GGame == GAME_FREE_SKATE) || (GGame == GAME_HORSE))
    {
        pESMenu->EntryOff(GameText.pWatchReplay);
    }
    // The demo hides Watch Replay here in every game mode.
    pESMenu->EntryOff(GameText.pWatchReplay);
    pESMenu->EntryOff(GameText.pEquipmentSelect);
    pESMenu->EntryOff(GameText.pUpdateSaveFile);
    pESMenu->EntryOff(GameText.pSelectLevel);
    pESMenu->CentreY();
    pESMenu->SetLine(pESMenu->FindEntry(
        ((Levels[GLevel].isCompetition != 0) && (GGame == GAME_CAREER))
            ? GameText.pRestart
            : GameText.pRetry));

    pVSMenu = new CMenu;
    pVSMenu->AddEntry(GameText.pFullReplay);
    pVSMenu->AddEntry(GameText.pHighlights);
    pVSMenu->AddEntry(GameText.pSaveVideo);
    pVSMenu->AddEntry(GameText.pExit);
    pVSMenu->CentreY();

    pVS2Menu = new CMenu;
    pVS2Menu->AddEntry(GameText.pFullReplay);
    pVS2Menu->AddEntry(GameText.pHighlights);
    pVS2Menu->AddEntry(GameText.pExit);
    pVS2Menu->CentreY();

    pVS3Menu = new CMenu;
    pVS3Menu->AddEntry(GameText.pFullReplay);
    pVS3Menu->AddEntry(GameText.pHighlights);
    pVS3Menu->AddEntry(GameText.pSaveVideo);
    pVS3Menu->AddEntry(GameText.pReturnToCompetition);
    pVS3Menu->CentreY();

    pEHMenu = new CMenu;
    pEHMenu->AddEntry(GameText.pNextHeat);
    pEHMenu->AddEntry(GameText.pWatchReplay);
    pEHMenu->AddEntry(GameText.pEndComp);
    pEHMenu->AddEntry(GameText.pQuit);
    pEHMenu->CentreY();

    pERMMenu = new CMenu;
    pERMMenu->AddEntry(GameText.pNextPlayer);
    pERMMenu->AddEntry(GameText.pWatchReplay);
    pERMMenu->AddEntry(GameText.pEndComp);
    pERMMenu->AddEntry(GameText.pQuit);
    pERMMenu->CentreY();

    pSoundMenu = new CMenu;
    soundVol =
        ((GCareer.Options.SFXVolume + 1) * MenuVolumeSteps) / MaxSavedVolume;
    sprintf(soundBuf, GameText.pSFXLevel, soundVol);
    pSoundMenu->AddEntry(soundBuf);
    musicVol =
        ((GCareer.Options.MusicVolume + 1) * MenuVolumeSteps) / MaxSavedVolume;
    sprintf(musicBuf, GameText.pMusicLevel, musicVol);
    pSoundMenu->AddEntry(musicBuf);
    pSoundMenu->AddEntry(GameText.pSkipTrack);
    pSoundMenu->AddEntry(GameText.pBackToMainMenu);
    pSoundMenu->CentreY();
    GCompoSounded = 0;
}

/** Draws the paused-screen sprite in the front-end ordering table. */
void PrintPaused(void)
{
    OT_entry = 1;
    ((Sprite2 *)pPausedSprite)->draw(256, 40, 0);
}

/**
 * Draws the "to go back" prompt at the bottom left of the screen, with the
 * back-button icon beside it.
 */
void Front_PrintGoBack(void)
{
    Mess_SetTextJustify(1);
    Mess_SetScale(192);
    Mess_SetRGB(150, 100, 25, 0);
    Mess_DrawText(92, 214, GameText.pToGoBack, 0, 0, 256, 0);
    Mess_SetTextJustify(0);
    POLY_FT4 *pAPoly = Panel_DrawTexturedPoly(ButtonsAnim + 1);
    if (pAPoly != 0)
    {
        Panel_SetStretchedScreenCoords(64, 211, pAPoly, ButtonsAnim + 1);
    }
}

/**
 * Draws the "to select" prompt at the bottom right of the screen, with the
 * select-button icon beside it.
 */
void Front_PrintSelect(void)
{
    Mess_SetTextJustify(1);
    Mess_SetScale(192);
    Mess_SetRGB(150, 100, 25, 0);
    Mess_DrawText(348, 214, GameText.pToSelect, 0, 0, 256, 0);
    Mess_SetTextJustify(0);
    POLY_FT4 *pAPoly = Panel_DrawTexturedPoly(ButtonsAnim);
    if (pAPoly != 0)
    {
        Panel_SetStretchedScreenCoords(320, 211, pAPoly, ButtonsAnim);
    }
}

/**
 * Draws both the "to go back" and "to select" prompts.
 */
void Front_PrintGoBackSelect(void)
{
    Front_PrintGoBack();
    Front_PrintSelect();
}

/**
 * Draws a prompt at the bottom centre of the screen with the select-button
 * icon to its left.
 *
 * @param Text prompt text to draw
 */
void Front_PrintCentredPrompt(const char *Text)
{
    Mess_SetTextJustify(1);
    Mess_SetScale(192);
    Mess_SetRGB(150, 100, 25, 0);
    Mess_DrawText(227, 214, Text, 0, 0, 256, 0);
    POLY_FT4 *pAPoly = Panel_DrawTexturedPoly(ButtonsAnim);
    if (pAPoly != 0)
    {
        Panel_SetStretchedScreenCoords(192, 211, pAPoly, ButtonsAnim);
    }
}

/**
 * Draws one player's graffiti results panel: a column of TAGS, STEALS, HIGH,
 * WINS, LOSSES and STREAK labels with the values right-aligned beside them.
 *
 * Tags and steals are read from the skater; the other values are passed in.
 *
 * @param pSkater  Skater whose tag and steal counts are shown.
 * @param x  Screen X of the panel; labels start 20 pixels right of it and
 *           values end 136 pixels right of it.
 * @param y  Screen Y of the TAGS line; the other lines are drawn below it.
 * @param r  Red level of the text colour (0-255).
 * @param g  Green level of the text colour.
 * @param b  Blue level of the text colour.
 * @param Win number of graffiti wins
 * @param Lose number of graffiti losses
 * @param Streak current win streak
 * @param High highest tag count
 */
Sint32 Graffiti_Stats(CBruce *pSkater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 Win, Sint32 Lose, Sint32 Streak, Sint32 High)
{
    char N[10];
    Sint32 scale = 256;
    Mess_SetRGB(r & 0xff, g, b, 0);
    Mess_SetTextJustify(1);
    Sint32 drawX = x + 20;
    Mess_DrawText(drawX, y, "TAGS", 0, 0, scale, 0);
    Sint32 y2 = y + 17;
    Mess_DrawText(drawX, y2, "STEALS", 0, 0, scale, 0);
    Sint32 y3 = y + 51;
    Mess_DrawText(drawX, y3, "HIGH", 0, 0, scale, 0);
    Sint32 y4 = y + 68;
    Mess_DrawText(drawX, y4, "WINS", 0, 0, scale, 0);
    Sint32 y5 = y + 85;
    Mess_DrawText(drawX, y5, "LOSSES", 0, 0, scale, 0);
    Sint32 y6 = y + 102;
    Mess_DrawText(drawX, y6, "STREAK", 0, 0, scale, 0);
    Mess_SetTextJustify(2);
    const char *fmt = "%d";
    sprintf(N, fmt, pSkater->mTags);
    Sint32 drawX2 = x + 136;
    Mess_DrawText(drawX2, y, N, 0, 0, scale, 0);
    sprintf(N, fmt, pSkater->mSteals);
    Mess_DrawText(drawX2, y2, N, 0, 0, scale, 0);
    sprintf(N, fmt, High);
    Mess_DrawText(drawX2, y3, N, 0, 0, scale, 0);
    sprintf(N, fmt, Win);
    Mess_DrawText(drawX2, y4, N, 0, 0, scale, 0);
    sprintf(N, fmt, Lose);
    Mess_DrawText(drawX2, y5, N, 0, 0, scale, 0);
    sprintf(N, fmt, Streak);
    Mess_DrawText(drawX2, y6, N, 0, 0, scale, 0);
}

/**
 * Draws the front-end screen selected by Status over the paused game.
 *
 * Covers the pause, restart-select, quit and pad-unplugged screens, the
 * collected-tape, statistics, high-score and HORSE screens, the end-of-level,
 * replay, save and sound-level menus, and hands the competition screens to
 * their Competition_ display functions.  A flat black panel is drawn when
 * Cheat_GameInfo is on, and Shell_PauseScreen runs while the game is paused.
 */
void Front_Display(void)
{
    CBruce *pMan;
    /** Static text buffers used by Front_Display. */
    static char Score1[20];
    static char Score2[20];
    // MAIN.SYM gives Tapes five bytes. The last digit and terminator of
    // "0 of 5" land in the alignment gap before Tricks in the demo.
    static char Tapes[5];
    static char Tricks[8];
    static char Bails[8];
    static char BestCombo[40];
    Sint32 Line;
    const Sint32 generatedLevelSlot = 8;

    if (Cheat_GameInfo != 0)
    {
        Panel_DrawFlatShadedPoly(19, 190, 194, 42, 0, 0, 0, 0);
    }
    if (GamePaused != 0)
    {
        Shell_PauseScreen();
    }
    Mess_SetTextJustify(0);
    Mess_SetScale(256);

    switch (Status)
    {
    case STATUS_MEMCARDMENUS:
        Front_MemCardDisplay();
        break;
    case STATUS_PAUSEDMENU:
        PrintPaused();
        if (Cheat_GameInfo != 0)
        {
            Front_PrintSelect();
        }
        else
        {
            Front_PrintGoBackSelect();
        }
        if (WobbleAmplitude != 0)
        {
            WobbleAmplitude -= 2;
            WobbleT += 690;
            if (WobbleAmplitude < 0)
            {
                WobbleAmplitude = 0;
                WobbleT = 0;
            }
        }
        pPausedMenu->mX =
            WobbleAmplitude * SinCosTable[WobbleT & SinCosAngleMask].Cos / ONE + 256;
        pPausedMenu->Display();
        break;
    case STATUS_SKIPTORESTART:
        if (pRestartsMenu != 0)
        {
            pRestartsMenu->Display();
        }
        break;
    case STATUS_REALLYQUIT:
        PrintPaused();
        Front_PrintGoBackSelect();
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 95, GameText.pReallyQuit, 0, 0, 256, 0);
        pYesNoMenu->mY = 135;
        pYesNoMenu->Display();
        break;
    case STATUS_PADUNPLUGGED:
        PrintPaused();
        Mess_SetRGB(180, 10, 10, 0);
        if (((TTime / 10) & 1) != 0)
        {
            Mess_DrawText(256, 184, GameText.pPleaseReinsertController, 0, 0, 256, 0);
        }
        break;
    case STATUS_ENDLEVELFADESCREEN:
    case STATUS_DOSAVEFADESCREEN:
    case STATUS_NOSAVEFADESCREEN:
        break;
    case STATUS_GOTTAPE:
        {
            Sint32 NumTapes = GSkater[0]->mSessionTapes;
            if (GTape[0] == 0)
            {
                SFX_PlayX(19, MenuSoundVolume, 0);
                // The tapes move across the screen at a fixed depth and settle at quarter scale.
                const Sint32 depth = 140;
                const Sint32 endScale = ONE / 4;
                switch (NumTapes)
                {
                case 1:
                    GTape[0] = Tape_Create(
                        0, 0, depth, 2304, -80, 0, depth, endScale);
                    break;
                case 2:
                    GTape[0] = Tape_Create(
                        -50, 0, depth, 2176, -80, -25, depth, endScale);
                    GTape[1] = Tape_Create(
                        50, 0, depth, 2176, -80, 25, depth, endScale);
                    break;
                case 3:
                    GTape[0] = Tape_Create(
                        0, 0, depth, 2304, -80, -40, depth, endScale);
                    GTape[1] = Tape_Create(
                        -60, 0, depth, 1792, -80, 0, depth, endScale);
                    GTape[2] = Tape_Create(
                        60, 0, depth, 1792, -80, 40, depth, endScale);
                    break;
                case 4:
                    GTape[0] = Tape_Create(
                        -45, -25, depth, 1792, -80, -50, depth, endScale);
                    GTape[1] = Tape_Create(
                        45, -25, depth, 1792, -70, -20, depth, endScale);
                    GTape[2] = Tape_Create(
                        -45, 25, depth, 1792, -80, 10, depth, endScale);
                    GTape[3] = Tape_Create(
                        45, 25, depth, 1792, -70, 40, depth, endScale);
                    break;
                case 5:
                    GTape[0] = Tape_Create(
                        0, 0, depth, 2304, -80, -50, depth, endScale);
                    GTape[1] = Tape_Create(
                        -55, -25, depth, 1536, -70, -25, depth, endScale);
                    GTape[2] = Tape_Create(
                        55, -25, depth, 1536, -80, 0, depth, endScale);
                    GTape[3] = Tape_Create(
                        -55, 25, depth, 1536, -70, 25, depth, endScale);
                    GTape[4] = Tape_Create(
                        55, 25, depth, 1536, -80, 50, depth, endScale);
                    break;
                }
            }
            for (Sint32 i = 0; i < CareerOrdinaryGoalCount; i++)
            {
                if (GTape[i] != 0)
                {
                    GTape[i]->mTapeNum =
                        GCareer.CharacterProgress[
                            GSkater[0]->mSkaterType].NumTapes -
                        (NumTapes - i);
                    GTape[i]->mSessionTapeNum = i;
                }
            }
            for (Sint32 i = 0; i < CareerOrdinaryGoalCount; i++)
            {
                if (GTape[i] != 0)
                {
                    GTape[i]->AI(
                        GCareer.CharacterProgress[
                            GSkater[0]->mSkaterType].NumTapes -
                            (NumTapes - i));
                }
            }
            Mess_SetScale(256);
            Mess_SetRGB(122, 122, 122, 0);
            if (CTape::DisplayTitle() != 0)
            {
                if (NumTapes == 1)
                {
                    Mess_DrawText(256, 40,
                                  GameText.pYouGotATape,
                                  0, 0, 256, 0);
                }
                else
                {
                    static char GotATape[25];
                    sprintf(GotATape, GameText.pYouGotNTapes, NumTapes);
                    Mess_DrawText(256, 40, GotATape,
                                  0, 0, 256, 0);
                }
            }
            if (CTape::DisplayContinueButton() != 0)
            {
                Front_PrintCentredPrompt(GameText.pContinue);
            }
        }
        break;
    case STATUS_QUITSAVE:
    case STATUS_MEDALSAVE:
    case STATUS_TAPESAVE:
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 80, GameText.pSaveCareerQM, 0, 0, 256, 0);
        pYesNoMenu->mY = 130;
        pYesNoMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    case STATUS_REALLYMAINMENU:
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 80, GameText.pAreYouSure, 0, 0, 256, 0);
        pYesNoMenu->mY = 130;
        pYesNoMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    case STATUS_ENDINGSCREEN:
        if ((!GRollCredits) && (Front_OnTime >= 11))
        {
            pESMenu->Display();
            Front_PrintCentredPrompt(GameText.pToSelect);
        }
        break;
    case STATUS_VIDEOSCREEN:
        if (Front_OnTime >= 11)
        {
            if (GNumberOfPlayers == 2)
            {
                pVSMenu->EntryOff(GameText.pHighlights);
            }
            else
            {
                pVSMenu->EntryOn(GameText.pHighlights);
            }
            pVSMenu->CentreY();
            pVSMenu->Display();
            Front_PrintGoBackSelect();
        }
        break;
    case STATUS_VIDEOSCREEN2:
        if (Front_OnTime >= 11)
        {
            if (GNumberOfPlayers == 2)
            {
                pVS2Menu->EntryOff(GameText.pHighlights);
            }
            else
            {
                pVS2Menu->EntryOn(GameText.pHighlights);
            }
            pVS2Menu->CentreY();
            pVS2Menu->Display();
            Front_PrintGoBackSelect();
        }
        break;
    case STATUS_CHANGEHORSEWORD:
        {
            char horseBuf[2];
            Sint32 termFound = 0;
            Mess_SetTextJustify(0);
            Mess_SetRGB(122, 122, 122, 0);
            Mess_DrawText(256, 80, GameText.pHorsePlayTo, 0, 0, 256, 0);
            horseBuf[1] = '\0';
            for (Sint32 i = 0; i < 10; i++)
            {
                if (SizeUp > 0)
                {
                    SizeUp--;
                }
                if (GCareer.Options.HorseWord[i] == '\0')
                {
                    termFound = 1;
                }
                horseBuf[0] = GCareer.Options.HorseWord[i];
                if (i == GHorseCursorPos)
                {
                    Mess_SetRGB(182, 132, 36, 0);
                    Mess_SetScale(SizeUp * 6 + 256);
                }
                else
                {
                    Mess_SetRGB(122, 122, 122, 0);
                    Mess_SetScale(256);
                }
                if (termFound == 0)
                {
                    Mess_DrawText(i * 20 + 156, 120, horseBuf,
                                  0, 0, 256, 0);
                }
                horseBuf[0] = '_';
                Mess_SetScale(256);
                Mess_DrawText(i * 20 + 156, 130, horseBuf,
                              0, 0, 256, 0);
            }
            Front_PrintCentredPrompt(GameText.pToAccept);
        }
        break;
    case STATUS_STARTHORSE:
        Mess_SetScale(256);
        if (GHorsePlayer == 0)
        {
            Mess_SetRGB(80, 80, 128, 0);
        }
        else
        {
            Mess_SetRGB(128, 80, 80, 0);
        }
        if (GHorseMode == 0)
        {
            if (GHorsePlayer == 0)
            {
                Mess_DrawText(256, 120,
                              "PLAYER 1 SET SCORE",
                              0, 0, 256, 0);
            }
            else
            {
                Mess_DrawText(256, 120,
                              "PLAYER 2 SET SCORE",
                              0, 0, 256, 0);
            }
        }
        else
        {
            char Score[10];
            if (GHorsePlayer == 0)
            {
                Mess_DrawText(256, 120,
                              "PLAYER 1 MATCH",
                              0, 0, 256, 0);
            }
            else
            {
                Mess_DrawText(256, 120,
                              "PLAYER 2 MATCH",
                              0, 0, 256, 0);
            }
            sprintf(Score, "%d", GHorseScore);
            Mess_DrawText(256, 140, Score,
                          0, 0, 256, 0);
        }

        Horse_DisplayWords(GHorseLetters);
        Front_PrintCentredPrompt(GameText.pContinue);
        break;
    case STATUS_LOADSUCCESS:
    case STATUS_LOADFAILED:
        break;
    case STATUS_HIGHSCORE:
        static char highScoreBuf[64];
        Sint32 Level;
        Mess_SetScale(256);

        Level = GenerateLevel ? generatedLevelSlot : GLevel;

        {
            Sint32 i;
            sprintf(highScoreBuf, GameText.pHighScores, Levels[Level].pLevelName);
            Mess_SetRGB(182, 132, 36, 0);
            Mess_DrawText(256, 40, highScoreBuf, 0, 0, 256, 0);
            Mess_SetRGB(122, 122, 122, 0);

            for (i = 0; i < 8; i++)
            {
                StatsLeft[i] += 30;
                if (StatsLeft[i] > 180)
                {
                    StatsLeft[i] = 180;
                }

                StatsRight[i] -= 30;
                if (StatsRight[i] < 412)
                {
                    StatsRight[i] = 412;
                }

                if (i == GHighScoreLineIndex)
                {
                    Mess_SetRGB(182, 132, 36, 0);
                }
                else
                {
                    Mess_SetRGB(122, 122, 122, 0);
                }

                if (SizeUp > 0)
                {
                    SizeUp--;
                }

                highScoreBuf[0] =
                    GCareer.HighScore[Level][i].Name[0];
                highScoreBuf[1] = 0;
                Mess_SetTextJustify(0);
                if ((i == GHighScoreLineIndex) &&
                    (GHighScoreInitialCursorPos == 0))
                {
                    Mess_SetScale(SizeUp * 6 + 256);
                }
                else
                {
                    Mess_SetScale(256);
                }
                Mess_DrawText(StatsLeft[i] - 80,
                              (i + 1) * 19 + 40, highScoreBuf,
                              0, 0, 256, 0);

                Mess_SetScale(256);
                highScoreBuf[0] =
                    GCareer.HighScore[Level][i].Name[1];
                Mess_SetTextJustify(0);
                if ((i == GHighScoreLineIndex) &&
                    (GHighScoreInitialCursorPos == 1))
                {
                    Mess_SetScale(SizeUp * 6 + 256);
                }
                else
                {
                    Mess_SetScale(256);
                }
                Mess_DrawText(StatsLeft[i] - 60,
                              (i + 1) * 19 + 40, highScoreBuf,
                              0, 0, 256, 0);

                Mess_SetScale(256);
                highScoreBuf[0] =
                    GCareer.HighScore[Level][i].Name[2];
                Mess_SetTextJustify(0);
                if ((i == GHighScoreLineIndex) &&
                    (GHighScoreInitialCursorPos == 2))
                {
                    Mess_SetScale(SizeUp * 6 + 256);
                }
                else
                {
                    Mess_SetScale(256);
                }
                Mess_DrawText(StatsLeft[i] - 40,
                              (i + 1) * 19 + 40, highScoreBuf,
                              0, 0, 256, 0);

                Mess_SetScale(256);
                if ((i == GHighScoreLineIndex) &&
                    (((TTime / 10) & 1) != 0))
                {
                    sprintf(highScoreBuf,
                            "_");
                    Mess_SetTextJustify(0);
                    const Sint32 cursorOffset =
                        GHighScoreInitialCursorPos * 20 - 80;
                    Mess_DrawText(StatsLeft[i] + cursorOffset,
                                  (i + 1) * 19 + 48,
                                  highScoreBuf, 0, 0, 256, 0);
                }

                sprintf(highScoreBuf,
                        "%s",
                        Stats[GCareer.HighScore[Level][i].Skater]
                            .Name);
                char *p = highScoreBuf;
                while (*p != 0)
                {
                    if (*p == ' ')
                    {
                        *p = 0;
                        break;
                    }
                    p++;
                }

                Mess_SetTextJustify(1);
                Mess_DrawText(StatsLeft[i],
                              (i + 1) * 19 + 40, highScoreBuf,
                              0, 0, 256, 0);

                sprintf(highScoreBuf, "%d",
                        GCareer.HighScore[Level][i].Score);
                for (Sint32 j = strlen(highScoreBuf) - 1; j >= 0; j--)
                {
                    char temp[2];
                    temp[0] = highScoreBuf[j];
                    temp[1] = '\0';
                    Mess_SetTextJustify(0);
                    const Sint32 digitsToRight = strlen(highScoreBuf) - (j + 1);
                    Mess_DrawText(StatsRight[i] - digitsToRight * 18,
                                  (i + 1) * 19 + 40, temp,
                                  0, 0, 256, 0);
                }
            }

            Front_PrintCentredPrompt(GameText.pToAccept);
        }
        break;
    case STATUS_STATS:
        Mess_SetScale(256);
        if (GNumberOfPlayers == 1)
        {
            Mess_SetRGB(182, 132, 36, 0);
            Mess_DrawText(256, 40, GameText.pStatistics,
                          0, 0, 256, 0);
        }
        else
        {
            Mess_SetRGB(182, 132, 36, 0);
            if (GGame == GAME_HORSE)
            {
                Mess_DrawText(256, 40,
                              "TIME IS UP!",
                              0, 0, 256, 0);
            }
            else
            {
                Mess_DrawText(256, 40,
                              "GAME OVER",
                              0, 0, 256, 0);
            }
        }

        Mess_SetRGB(122, 122, 122, 0);
        Mess_SetScale(256);

        if (GNumberOfPlayers == 1)
        {
            Sint32 Line;
            Sint32 Level;
            Mess_SetTextJustify(1);
            for (Sint32 i = 0; i < 5; i++)
            {
                StatsLeft[i] += 30;
                if (StatsLeft[i] > 90)
                {
                    StatsLeft[i] = 90;
                }
            }

            Level = GenerateLevel ? generatedLevelSlot : GLevel;

            Mess_DrawText(StatsLeft[0], 60, GameText.pTotalScore,
                          0, 0, 256, 0);
            Line = 2;
            Mess_DrawText(StatsLeft[1], 78, GameText.pHighScore,
                          0, 0, 256, 0);
            if (GGame == GAME_CAREER)
            {
                Line = 3;
                Mess_DrawText(StatsLeft[2], 96,
                              GameText.pTapesCollected,
                              0, 0, 256, 0);
            }
            Mess_DrawText(StatsLeft[3], Line++ * 18 + 60,
                          GameText.pTricksLanded,
                          0, 0, 256, 0);
            Mess_DrawText(StatsLeft[4], Line * 18 + 60,
                          GameText.pBails, 0, 0, 256, 0);

            Mess_SetTextJustify(0);
            pMan = (CBruce *)MechList;
            Mess_SetTextJustify(2);
            for (Sint32 i = 0; i < 5; i++)
            {
                StatsRight[i] -= 30;
                if (StatsRight[i] < 410)
                {
                    StatsRight[i] = 410;
                }
            }

            sprintf(Score1, "%d",
                    pMan->mPanelData.mTotalScore);
            Line = 2;
            Mess_DrawText(StatsRight[0], 60, Score1,
                          0, 0, 256, 0);

            sprintf(Score2, "%d",
                    GCareer.HighScore[Level][0].Score);
            Mess_DrawText(StatsRight[1], 78, Score2,
                          0, 0, 256, 0);

            if (GGame == GAME_CAREER)
            {
                Line = 3;
                const long NumTapes = Career_LevelTapes(GLevel);
                const long TotalTapes = CareerOrdinaryGoalCount;
                sprintf(Tapes, "%ld of %ld", NumTapes, TotalTapes);
                Mess_DrawText(StatsRight[2], 96, Tapes,
                              0, 0, 256, 0);
            }

            const long TricksLanded = pMan->mPanelData.mNumTricksLanded;
            sprintf(Tricks, "%ld", TricksLanded);
            Mess_DrawText(StatsRight[3], Line++ * 18 + 60,
                          Tricks,
                          0, 0, 256, 0);

            const long NumBails = pMan->mPanelData.mNumBails;
            sprintf(Bails, "%ld", NumBails);
            Mess_DrawText(StatsRight[4],
                          Line * 18 + 60, Bails,
                          0, 0, 256, 0);

            if (StatsLeft[0] == 90)
            {
                Mess_SetTextJustify(0);
                if (pMan->mPanelData.mBestComboScore == 0)
                {
                    Mess_SetScale(220);
                    Mess_DrawText(256, 151, GameText.pBestCombo,
                                  0, 0, 256, 0);
                    Mess_SetScale(256);
                    Mess_DrawText(256, 168, GameText.pNone,
                                  0, 0, 256, 0);
                }
                else
                {
                    if (pMan->mPanelData.mNumTricksInCombo == 1)
                    {
                        sprintf(
                            BestCombo,
                            GameText.pBestComboNTrickNPoints,
                            pMan->mPanelData.mNumTricksInCombo,
                            pMan->mPanelData.mBestComboScore);
                    }
                    else
                    {
                        sprintf(
                            BestCombo,
                            GameText.pBestComboNTricksNPoints,
                            pMan->mPanelData.mNumTricksInCombo,
                            pMan->mPanelData.mBestComboScore);
                    }

                    // The Big Score Competition is switched off in the demo. Its
                    // prompts, font and score code survive. The threshold and
                    // the positions are not recorded and are inferred.
                    const bool BigScoreCompetition = false;
                    if (BigScoreCompetition)
                    {
                        const Sint32 QualifyingScore = 1;
                        if (pMan->mPanelData.mTotalScore < QualifyingScore)
                        {
                            Mess_DrawText(256, 208, "You didn't make the cut...",
                                          0, 0, 256, 0);
                            Mess_DrawText(256, 220, "Try again to earn a passcode",
                                          0, 0, 256, 0);
                            Mess_DrawText(256, 232, "for the {Big Score Competition!}",
                                          0, 0, 256, 0);
                        }
                        else
                        {
                            Mess_DrawText(256, 208, "Congrats! Enter your score and passcode",
                                          0, 0, 256, 0);
                            Mess_DrawText(256, 220, "online at {activision.com}. You could win",
                                          0, 0, 256, 0);
                            Mess_DrawText(256, 232, "huge prizes in the {Big Score Competition!}",
                                          0, 0, 256, 0);

                            Font Font1(*FontManager::GetFont("s2tricks.fnt"));
                            sprintf(Score1, "PASSCODE : %s", Code_String);
                            Font1.draw(256, 194, Score1, 0);
                        }
                    }

                    Mess_SetScale(220);
                    Mess_DrawText(256, 151, BestCombo,
                                  0, 0, 256, 0);
                    Mess_SetScale(188);
                    Mess_DrawText(256, 166,
                                  pMan->mPanelData.mBestComboName,
                                  0, 0, 256, 0);
                    Mess_DrawText(256, 180,
                                  pMan->mPanelData.mBestComboName2,
                                  0, 0, 256, 0);
                    Mess_DrawText(256, 194,
                                  pMan->mPanelData.mBestComboName3,
                                  0, 0, 256, 0);
                }
            }
        }
        else
        {
            Mess_SetScale(256);
            Sint32 s1 = GSkater[0]->mPanelData.mTotalScore;
            Sint32 s2 = 0;
            if (GSkater[1] != 0)
            {
                s2 = GSkater[1]->mPanelData.mTotalScore;
            }

            switch (GGame)
            {
                char Score[40];

            case GAME_GRAFFITI:
                if (GSkater[1]->mTags == GSkater[0]->mTags)
                {
                    Mess_DrawText(256, 64,
                                  "TIE",
                                  0, 0, 256, 0);
                }
                else if (GSkater[0]->mTags < GSkater[1]->mTags)
                {
                    Mess_DrawText(256, 64,
                                  "PLAYER TWO WINS",
                                  0, 0, 256, 0);
                }
                else
                {
                    Mess_DrawText(256, 64,
                                  "PLAYER ONE WINS",
                                  0, 0, 256, 0);
                }
                Mess_SetScale(224);
                Graffiti_Stats(GSkater[0], 30, 86,
                               32, 32, 128,
                               GWins1, GLosses1,
                               GStreak1, GHighTags1);
                Graffiti_Stats(GSkater[1], 286, 86,
                               128, 32, 32,
                               GWins2, GLosses2,
                               GStreak2, GHighTags2);
                break;
            case GAME_HORSE:
                NextHorseMode = GHorseMode;
                NextHorsePlayer = GHorsePlayer;
                NextHorseScore = GHorseScore;
                NextHorseRestart = GHorseRestart;
                NextHorseLetters[0] = GHorseLetters[0];
                NextHorseLetters[1] = GHorseLetters[1];

                Line = 0;
                if (GHorsePlayer == 0)
                {
                    Mess_SetRGB(80, 80, 128, 0);
                }
                else
                {
                    Mess_SetRGB(128, 80, 80, 0);
                }

                if (GHorseMode == 0)
                {
                    GHorseScore = GSkater[0]->mPanelData.mLandedTotal;
                    if (GHorseScore)
                    {
                        sprintf(Score,
                                "SCORE SET AT %d",
                                GHorseScore);
                        Mess_DrawText(256, Line * 24 + 80, Score,
                                      0, 0, 256, 0);
                        NextHorseMode ^= 1;
                        NextHorsePlayer ^= 1;
                    }
                    else
                    {
                        Mess_DrawText(
                            256, Line * 24 + 80,
                            "NO SCORE   SWITCH",
                            0, 0, 256, 0);
                        NextHorsePlayer ^= 1;
                    }
                }
                else
                {
                    sprintf(Score, "GOING FOR %d",
                            GHorseScore);
                    Mess_DrawText(256, Line++ * 24 + 80, Score,
                                  0, 0, 256, 0);

                    sprintf(Score, "YOU SCORED %d",
                            GSkater[0]->mPanelData.mLandedTotal);
                    Mess_DrawText(256, Line++ * 24 + 80, Score,
                                  0, 0, 256, 0);

                    if (GSkater[0]->mPanelData.mLandedTotal ==
                        GHorseScore)
                    {
                        Mess_DrawText(256, Line * 24 + 80,
                                      "PUSH",
                                      0, 0, 256, 0);
                        NextHorsePlayer ^= 1;
                    }
                    else if (GSkater[0]->mPanelData.mLandedTotal <
                             GHorseScore)
                    {
                        const Sint32 maxWordScale = 512;
                        const Sint32 maxPromptScale = 384;
                        NextHorseLetters[GHorsePlayer]++;
                        if (NextHorseLetters[GHorsePlayer] ==
                            GCareer.Options.HorseLen)
                        {
                            char YouAre[40];
                            char firstLetter =
                                GCareer.Options.HorseWord[0];
                            if ((firstLetter == 'A') ||
                                (firstLetter == 'E') ||
                                (firstLetter == 'I') ||
                                (firstLetter == 'O') ||
                                (firstLetter == 'U'))
                            {
                                sprintf(YouAre,
                                        "YOU ARE AN");
                            }
                            else
                            {
                                sprintf(YouAre,
                                        "YOU ARE A");
                            }

                            if (GHorseContinue == 0)
                            {
                                GHorseScale += 32;
                                if (GHorseScale > maxWordScale)
                                {
                                    Mess_SetRGB(255, 48, 48, 0);
                                    GHorseScale = maxWordScale;
                                }

                                Mess_SetScale(GHorseScale);
                                Mess_DrawText(256, 152, YouAre,
                                              0, 0, 256, 0);

                                Mess_SetScale(
                                    GHorseScale <= maxWordScale
                                        ? GHorseScale
                                        : maxWordScale);
                                Mess_DrawText(
                                    256, 188,
                                    GCareer.Options.HorseWord,
                                    0, 0, 256, 0);
                                GHorseWaitTime = 45;
                                Front_PrintCentredPrompt(
                                    GameText.pContinue);
                            }
                            else
                            {
                                if (GHorseSounded == 0)
                                {
                                    SFX_PlayX(42, MenuSoundVolume, 0);
                                    GHorseSounded = 1;
                                }

                                GHorseFallingText.update();
                                GHorseFallingText.bind(
                                    &GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.Scale = 2 * ONE;
                                GSkater[0]->mPanelData.mTrickFont.draw(
                                        256, 152, YouAre, 0);
                                if (GHorseFallingText
                                        .handleComplete() == 0)
                                {
                                    GHorseWaitTime = 45;
                                }
                                GHorseFallingText.unbind(
                                    &GSkater[0]->mPanelData.mTrickFont);

                                GHorseFallingText.bind(
                                    &GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.draw(
                                        256, 188,
                                        GCareer.Options.HorseWord,
                                        0);
                                GHorseFallingText.unbind(
                                    &GSkater[0]->mPanelData.mTrickFont);
                            }
                            NextHorseMode = 2;
                        }
                        else
                        {
                            char buf[32];
                            buf[0] =
                                GCareer.Options.HorseWord[
                                    NextHorseLetters[GHorsePlayer] - 1];
                            buf[1] = '\0';

                            if (GHorseScale < maxWordScale)
                            {
                                GHorseScale += 32;
                                if (GHorseScale > maxWordScale)
                                {
                                    GHorseScale = maxWordScale;
                                }

                                Mess_SetScale(
                                    GHorseScale <= maxPromptScale
                                        ? GHorseScale
                                        : maxPromptScale);
                                Mess_DrawText(
                                    256, 152,
                                    GameText.pYouGetTheLetter,
                                    0, 0, 256, 0);

                                Mess_SetScale(
                                    GHorseScale <= maxWordScale
                                        ? GHorseScale
                                        : maxWordScale);
                                Mess_DrawText(256, 188, buf,
                                              0, 0, 256, 0);
                                GHorseWaitTime = 45;
                            }
                            else
                            {
                                if (GHorseSounded == 0)
                                {
                                    SFX_PlayX(42, MenuSoundVolume, 0);
                                    GHorseSounded = 1;
                                }

                                GHorseFallingText.update();
                                GSkater[0]->mPanelData.mTrickFont.Scale = 3 * ONE / 2;
                                GHorseFallingText.bind(
                                    &GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.draw(
                                        256, 152,
                                        GameText.pYouGetTheLetter,
                                        0);
                                if (GHorseFallingText
                                        .handleComplete() == 0)
                                {
                                    GHorseWaitTime = 45;
                                }
                                GHorseFallingText.unbind(
                                    &GSkater[0]->mPanelData.mTrickFont);

                                GSkater[0]->mPanelData.mTrickFont.Scale = 2 * ONE;
                                GHorseFallingText.bind(
                                    &GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.draw(
                                        256, 188, buf, 0);
                                GHorseFallingText.unbind(
                                    &GSkater[0]->mPanelData.mTrickFont);
                            }

                            NextHorseRestart++;
                            if (NextHorseRestart ==
                                NumHorseRestarts)
                            {
                                NextHorseRestart = 0;
                            }
                            NextHorsePlayer ^= 1;
                            NextHorseMode ^= 1;
                        }
                    }
                    else
                    {
                        Mess_DrawText(256, Line * 24 + 80,
                                      "SWITCH",
                                      0, 0, 256, 0);
                        NextHorseScore =
                            GSkater[0]->mPanelData.mLandedTotal;
                        NextHorsePlayer ^= 1;
                    }
                }

                Horse_DisplayWords(NextHorseLetters);
                break;
            case GAME_TRICK_ATTACK:
            default:
                sprintf(Score1, "PLAYER ONE %d", s1);
                sprintf(Score2, "PLAYER TWO %d", s2);
                Mess_DrawText(256, 75, Score1,
                              0, 0, 256, 0);
                Mess_DrawText(256, 99, Score2,
                              0, 0, 256, 0);

                if (s1 > s2)
                {
                    Mess_DrawText(256, 123,
                                  "PLAYER ONE WINS",
                                  0, 0, 256, 0);
                }
                else if (s2 > s1)
                {
                    Mess_DrawText(256, 123,
                                  "PLAYER TWO WINS",
                                  0, 0, 256, 0);
                }
                else
                {
                    Mess_DrawText(256, 123,
                                  "DRAW",
                                  0, 0, 256, 0);
                }
                break;
            }
        }

        if ((GGame != GAME_HORSE) && (Front_OnTime >= 11))
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;
    case STATUS_SAVEGAME:
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 103, GameText.pSave, 0, 0, 256, 0);
        pYesNoMenu->mY = 143;
        pYesNoMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    case STATUS_ENDHEATMENU:
        if (Front_OnTime >= 11)
        {
            pEHMenu->Display();
            Front_PrintCentredPrompt(GameText.pToSelect);
        }
        break;
    case STATUS_ENDHEATVIDEOMENU:
        if (Front_OnTime >= 11)
        {
            if (GNumberOfPlayers == 2)
            {
                pVS3Menu->EntryOff(GameText.pHighlights);
            }
            else
            {
                pVS3Menu->EntryOn(GameText.pHighlights);
            }
            pVS3Menu->CentreY();
            pVS3Menu->Display();
            Front_PrintGoBackSelect();
        }
        break;
    case STATUS_ENDGAME:
        Competition_EndGameDisplay();
        break;
    case STATUS_ENDHEATWINLOSE:
    case STATUS_MPC_WINNER:
        Competition_WinLoseDisplay();
        break;
    case STATUS_ENDHEATLADDER:
    case STATUS_MPC_LADDER:
    case STATUS_MPC_LADDERFINAL:
        Competition_LadderDisplay();
        break;
    case STATUS_ENDHEATREPLAY:
    case STATUS_MPC_JUDGES:
        Competition_JudgeDisplay();
        break;
    case STATUS_ENDHEAT:
    case STATUS_ENDHEATJUDGES:
    case STATUS_BEGINHEAT:
    case STATUS_MPC_BEGIN:
    case STATUS_MPC_BEGINHEAT:
    case STATUS_MPC_SWITCH:
    case STATUS_MPC_ENDHEAT:
    case STATUS_ENDGAMEALLGOLD:
    case STATUS_ENDGAMEPLAYERMOVIE:
    case STATUS_ENDGAMEBAILMOVIE:
    case STATUS_ENDGAMESAVE:
    case STATUS_ENDGAMECREDITS:
        break;
    case STATUS_SETSOUNDLEVELS:
        pSoundMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    default:
        break;
    }

    return;
}

/**
 * Reads the menu buttons from both pads, clearing each trigger so a press is
 * acted on once, and records in GStart1/GStart2 which pad pressed Start.
 *
 * X or Start activates (overriding go-back), Triangle goes back, and any
 * face, shoulder or Select button counts as a press; Start is ignored while
 * the screenshot cheat has the game frozen.
 *
 * @param Activated receives whether confirm or start was pressed
 * @param GoBack receives whether cancel was pressed
 * @param AnyButton receives whether any handled menu button was pressed
 * @param Start receives whether either start button was pressed
 */
void Front_GetButtons(Sint32 &Activated, Sint32 &GoBack, Sint32 &AnyButton, Sint32 &Start)
{
    if (Cheat_ScreenShots == 0 || GameFrozen == 0)
    {
        // Set when either pad's Start was triggered.
        Sint32 back = 0;
        if (Pad[0].Start.Triggered != 0 || Pad[1].Start.Triggered != 0)
        {
            back = 1;
        }
        Start = back;
        // Record the Start triggers; player two's is recorded only when player
        // one's is clear.
        Sint32 s1 = Pad[0].Start.Triggered;
        GStart1 = s1;
        if (s1 == 0)
        {
            Sint32 s2 = Pad[1].Start.Triggered;
            GStart2 = s2;
        }
        else
        {
            GStart2 = 0;
        }
        Pad[0].Start.Triggered = 0;
        Pad[1].Start.Triggered = 0;
    }
    else
    {
        Start = 0;
    }

    Activated = Pad[0].X.Triggered != 0 ||
                Pad[1].X.Triggered != 0 || Start != 0;
    Pad[0].X.Triggered = 0;
    Pad[1].X.Triggered = 0;
    GoBack = Pad[0].Triangle.Triggered != 0 ||
             Pad[1].Triangle.Triggered != 0;
    Pad[0].Triangle.Triggered = 0;
    Pad[1].Triangle.Triggered = 0;
    AnyButton = GoBack | Activated;

    if (Pad[0].Square.Triggered != 0)
    {
        Pad[0].Square.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[0].Circle.Triggered != 0)
    {
        Pad[0].Circle.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[0].Select.Triggered != 0)
    {
        Pad[0].Select.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[0].LeftOne.Triggered != 0)
    {
        Pad[0].LeftOne.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[0].LeftTwo.Triggered != 0)
    {
        Pad[0].LeftTwo.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[0].RightOne.Triggered != 0)
    {
        Pad[0].RightOne.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[0].RightTwo.Triggered != 0)
    {
        Pad[0].RightTwo.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[1].Square.Triggered != 0)
    {
        Pad[1].Square.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[1].Circle.Triggered != 0)
    {
        Pad[1].Circle.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[1].Select.Triggered != 0)
    {
        Pad[1].Select.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[1].LeftOne.Triggered != 0)
    {
        Pad[1].LeftOne.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[1].LeftTwo.Triggered != 0)
    {
        Pad[1].LeftTwo.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[1].RightOne.Triggered != 0)
    {
        Pad[1].RightOne.Triggered = 0;
        AnyButton = 1;
    }
    if (Pad[1].RightTwo.Triggered != 0)
    {
        Pad[1].RightTwo.Triggered = 0;
        AnyButton = 1;
    }

    if (Activated != 0)
    {
        GoBack = 0;
    }
}

/**
 * Pauses gameplay for a newly opened front-end screen, after the caller has
 * set Status.
 *
 * Clears both pads' triggers, puts the yes/no menu cursor on "No", removes
 * on-screen messages, stops pad vibration, pauses sound effects, plays sound 2,
 * and restarts Front_OnTime, which holds off the new menu's display and input
 * for its first frames.
 */
static void CommonSwitchOnMenuCode(void)
{
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    GamePaused = 1;
    Sint32 idx = pYesNoMenu->FindEntry(
        GameText.pNo);
    pYesNoMenu->SetLine(idx & 0xff);
    Mess_DeleteAll();
    Pad_ActuatorOff(0, 0);
    Pad_ActuatorOff(0, 1);
    SFX_Pause();
    SFX_PlayX(2, MenuSoundVolume / 2, 0);
    Front_OnTime = 0;
}

/**
 * Starts the end-of-heat sequence.
 *
 * Resets the judge, ladder and win/lose timers, stops any replay recording or
 * playback on both skaters, sets Status to STATUS_ENDHEAT and pauses the game
 * as CommonSwitchOnMenuCode does, but leaves Front_OnTime unchanged.
 */
void Front_SwitchOnEndHeat(void)
{
    CBruce *pSkater = (CBruce *)MechList;
    JudgeTimer = 0;
    LadderTimer = 0;
    WinLoseTimer = 0;
    CBruce *pSkater2 =
        (CBruce *)pSkater->mNextItem;
    if (GVInfo1.VideoMode != 0)
    {
        Video_Stop(pSkater);
    }
    if (pSkater2 != 0)
    {
        if (GVInfo2.VideoMode != 0)
        {
            Video_Stop(pSkater2);
        }
    }
    Status = STATUS_ENDHEAT;
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    GamePaused = 1;
    Sint32 idx = pYesNoMenu->FindEntry(
        GameText.pNo);
    pYesNoMenu->SetLine(idx & 0xff);
    Mess_DeleteAll();
    Pad_ActuatorOff(0, 0);
    Pad_ActuatorOff(0, 1);
    SFX_Pause();
    SFX_PlayX(2, MenuSoundVolume / 2, 0);
}

/**
 * Opens the end-of-level screens when a run finishes.
 *
 * Always clears GState and encodes the run's score check code.  Unless the
 * collected-tape or statistics screen is already up, it then stops any replay
 * recording or playback, picks the first screen (collected tapes for a single
 * player who found tapes, the ending menu in game mode 2, otherwise
 * statistics), enters the score in the level's eight-place high-score table in
 * the career (outside competitions) and in game mode 3, prepares the HORSE
 * falling text in game mode 7, and pauses the game with the statistics lines
 * ready to slide in.
 */
void Front_SwitchOnEndLevelMenu(void)
{
    // Reads the expansion port, where a cheat cartridge would sit; the name
    // printed below is the programmers' own.
    const Uint8 *expansionPort = (Uint8 *)(0x1F << 24);
    Uint32 gs = expansionPort[3] == 0x1F;

    GState = 0;

    printf("gs = %d\n", gs);
    CheckSum_Encode(GSkater[0]->mPanelData.mTotalScore,
                    Rnd(0xff) + 1, gs);

    if (Status != STATUS_GOTTAPE && Status != STATUS_STATS)
    {
        CBruce *pSkater = (CBruce *)MechList;
        CBruce *pSkater2 =
            (CBruce *)pSkater->mNextItem;

        if (GVInfo1.VideoMode != 0)
        {
            Video_Stop(pSkater);
        }
        if (pSkater2 != 0 && GVInfo2.VideoMode != 0)
        {
            Video_Stop(pSkater2);
        }

        if (GSkater[0]->mSessionTapes != 0 && GNumberOfPlayers == 1)
        {
            SFX_PlayX(19, MenuSoundVolume, 0);
            Status = STATUS_GOTTAPE;
        }
        else
        {
            if (GGame == GAME_FREE_SKATE)
            {
                Status = STATUS_ENDINGSCREEN;
            }
            else
            {
                Status = STATUS_STATS;
            }
        }

        if (((GGame == GAME_CAREER) && (Levels[GLevel].isCompetition == 0)) || GGame == GAME_SINGLE_SESSION)
        {
            GHighScoreLineIndex = -1;
            GHighScoreInitialCursorPos = 0;

            for (Sint32 i = 0; i < 8; i++)
            {
                Sint32 score = pSkater->mPanelData.mTotalScore;
                Sint32 Level = 8;
                if (GenerateLevel == 0)
                {
                    Level = GLevel;
                }

                if ((Uint32)GCareer.HighScore[Level][i].Score <= score)
                {
                    if (i < 7)
                    {
                        for (Sint32 j = 7; i < j; j--)
                        {
                            GCareer.HighScore[Level][j].Score = GCareer.HighScore[Level][j - 1].Score;
                            GCareer.HighScore[Level][j].Skater = GCareer.HighScore[Level][j - 1].Skater;
                            char *dst = GCareer.HighScore[Level][j].Name;
                            Sint32 k = 3;
                            char *src = GCareer.HighScore[Level][j - 1].Name;
                            for (; k != -1; k--)
                            {
                                *dst = *src;
                                src++;
                                dst++;
                            }
                        }
                    }
                    GCareer.HighScore[Level][i].Score =
                        pSkater->mPanelData.mTotalScore;
                    GCareer.HighScore[Level][i].Skater =
                        GSkater[0]->mSkaterType;
                    sprintf(GCareer.HighScore[Level][i].Name, GCareer.Options.LastHighScoreInitials);
                    GHighScoreLineIndex = i;
                    i = 8;
                }
            }
        }

        if (GGame == GAME_HORSE)
        {
            GHorseFallingText.init();
            GHorseFallingText.SetBloodiness(0);
            GHorseScale = 0;
            GHorseWaitTime = 45;
            GHorseContinue = 0;
        }

        CommonSwitchOnMenuCode();
        InitStatsSwisch();
    }

}

/**
 * Opens the HORSE turn screen (STATUS_STARTHORSE) at the start of a go,
 * pausing the game as CommonSwitchOnMenuCode does.
 */
void Front_SwitchOnStartLevelMenu(void)
{
    Status = STATUS_STARTHORSE;
    CommonSwitchOnMenuCode();
}

/**
 * Opens the HORSE word-entry screen (STATUS_CHANGEHORSEWORD), pausing the game
 * as CommonSwitchOnMenuCode does.
 */
void Front_PrintHorseLetters(void)
{
    Status = STATUS_CHANGEHORSEWORD;
    CommonSwitchOnMenuCode();
}

/**
 * Opens the menu shown when a replay finishes.
 *
 * The screen is STATUS_VIDEOSCREEN2 when GVideoRestart names skaters to
 * restart with; otherwise it is STATUS_ENDHEATVIDEOMENU during a career
 * competition that is not yet over, or STATUS_VIDEOSCREEN.
 */
void Front_SwitchOnVideoScreen(void)
{
    EPausedStatus VideoScreenMode;
    if (GVideoRestart.NumSkaters == 0 &&
        Levels[GLevel].isCompetition != 0 &&
        GGame == GAME_CAREER &&
        Competition_IsOver() == 0)
    {
        VideoScreenMode = STATUS_ENDHEATVIDEOMENU;
    }
    else
    {
        VideoScreenMode = STATUS_VIDEOSCREEN2;
        if (GVideoRestart.NumSkaters == 0)
        {
            VideoScreenMode = STATUS_VIDEOSCREEN;
        }
    }
    Status = VideoScreenMode;
    CommonSwitchOnMenuCode();
}

/**
 * On level 8, executes the RE_START_FRIG restart while leaving RestartNode
 * unchanged; called before an end-of-heat replay is played.
 */
void RestartCompFrig(void)
{
    if (GLevel == 8)
    {
        Sint32 t = RestartNode;
        Trig_SetRestart("RE_START_FRIG");
        Trig_ExecuteRestart();
        RestartNode = t;
    }
}

/**
 * Runs one frame of the front-end screen selected by Status.
 *
 * Reads the menu buttons, quits the level when Select and Start are held for
 * 121 vblanks, and then handles the current screen: during play, opening the
 * pause menu on Start or when a pad is unplugged and the replay menu when a
 * playing replay is stopped; the pause, restart-select, quit, save,
 * end-of-level, replay, collected-tape, statistics, high-score, HORSE,
 * end-of-heat and sound-level screens; and the fades that end a level.  When a
 * screen returns to play, the game is unpaused, the pause menu is destroyed and
 * sound effects resume unless the level is being quit or ended.
 */
void Front_Update(void)
{
    Sint32 SoundEffect = -1;
    Sint32 SwitchOffPauseMode = 0;
    Sint32 Activated;
    Sint32 GoBack;
    Sint32 AnyButton;
    Sint32 Start;
    // Menu buttons are not read while L1 is held on the pause menu (cheat
    // entry) or while the memory-card menus are running.
    if (((Pad[0].LeftOne.Pressed == 0) || (Status != STATUS_PAUSEDMENU)) &&
        (Status != STATUS_MEMCARDMENUS))
    {
        Front_GetButtons(Activated, GoBack, AnyButton, Start);
    }
    if (Status != STATUS_NORMAL)
    {
        Card_CheckStatus(0, 0);
    }

    static Sint32 StartSelectPressed = 0;
    static Uint32 VblanksWhenStartSelectFirstPressed = 0;

    // Holding Select and Start on either pad quits the level; GSoftResetEnabled
    // gates only the first pad's chord.
    if (((GSoftResetEnabled != 0) && (Pad[0].Select.Pressed != 0) &&
         (Pad[0].Start.Pressed != 0)) ||
        ((Pad[1].Select.Pressed != 0) && (Pad[1].Start.Pressed != 0)))
    {
        if (StartSelectPressed == 0)
        {
            StartSelectPressed = 1;
            VblanksWhenStartSelectFirstPressed =
                Vblanks;
        }
        if ((Vblanks -
             VblanksWhenStartSelectFirstPressed) >= 121)
        {
            StartSelectPressed = 0;
            EndCode = ENDCODE_PLAYERQUIT;
            Horse_Reset();
            SwitchOffPauseMode = 1;
        }
    }
    else
    {
        StartSelectPressed = 0;
    }

    GSoftResetEnabled = 1;
    switch (Status)
    {
    case STATUS_MEMCARDMENUS:
    {
        Status = Front_MemCardUpdate();
        break;
    }

    case STATUS_NORMAL:
    {
        {
            CBruce *pSkater = (CBruce *)MechList;
            CBruce *pSkater2 =
                (CBruce *)pSkater->mNextItem;
            SVideoInfo *VInfo = &GVInfo1;
            if (VInfo->VideoMode == 2 && Activated != 0)
            {
                VInfo->PlaybackFrozen = 0;
                GameFrozen = 0;
                Video_Stop(pSkater);
                if (pSkater2 != 0)
                {
                    Video_Stop(pSkater2);
                }
                Front_SwitchOnVideoScreen();
                break;
            }
        }
        if ((((Start != 0) || (Pad[0].Type == 0)) ||
             ((GNumberOfPlayers == 2) && (Pad[1].Type == 0))) &&
            (DemoTimer != 0) && (GState != 1))
        {
            {
                CBruce *pSkater = GSkater[0];
                pSkater->mJumpInhibit = XFrames;
                GamePaused = 1;
                CBruce *pSkater2 = GSkater[1];
                if (pSkater2 != 0)
                {
                    pSkater2->mJumpInhibit = XFrames;
                }
            }
            {
                CBruce *pSkater = GSkater[0];
                pSkater->mRailInhibit = XFrames;
                CBruce *pSkater2 = GSkater[1];
                if (pSkater2 != 0)
                {
                    pSkater2->mRailInhibit = XFrames;
                }
            }
            Mess_DeleteAll();
            Pad_ClearTriggers(Pad);
            Pad_ClearTriggers(&Pad[1]);
            WobbleAmplitude = 0;
            SFX_Pause();
            SFX_PlayX(2, MenuSoundVolume / 2, 0);
            Pad_ActuatorOff(0, 0);
            Pad_ActuatorOff(0, 1);

            pPausedMenu = new CMenu;

            pPausedMenu->AddEntry(GameText.pContinue);
            pPausedMenu->AddEntry(
                ((Levels[GLevel].isCompetition != 0) && (GGame == GAME_CAREER))
                    ? GameText.pRestart
                    : GameText.pRetry);
            pPausedMenu->AddEntry(GameText.pSkipToRestart);
            if (Cheat_RestartSkip == 0)
            {
                pPausedMenu->EntryOff(GameText.pSkipToRestart);
            }
            pPausedMenu->AddEntry(GameText.pChangeSoundLevels);
            if (GGame == GAME_HORSE)
            {
                pPausedMenu->AddEntry(GameText.pEndGame);
            }
            else
            {
                pPausedMenu->AddEntry(GameText.pEndRun);
            }
            pPausedMenu->CentreY();
            pPausedMenu->mY += 13;

            if ((Pad[0].Type != 0) &&
                ((GNumberOfPlayers == 1) || (Pad[1].Type != 0)))
            {
                Status = STATUS_PAUSEDMENU;
                if ((GStart1 != 0) && (GStart2 != 0))
                {
                    GClear1 = 0;
                    GClear2 = 0;
                }
                else if (GGame != GAME_HORSE)
                {
                    GClear1 = GStart2;
                    GClear2 = GStart1;
                }
            }
            else
            {
                Status = STATUS_PADUNPLUGGED;
            }
        }
        break;
    }

    case STATUS_PAUSEDMENU:
    {
        if (GamePaused == 0)
        {
            SwitchOffPauseMode = 1;
        }
        if ((Pad[0].Type == 0) || ((GNumberOfPlayers == 2) && (Pad[1].Type == 0)))
        {
            Status = STATUS_PADUNPLUGGED;
        }
        if (Pad[0].LeftOne.Pressed != 0)
        {
            if (Shell_DoCheatProcessing() != 0)
            {
                WobbleAmplitude = 32;
                WobbleT = 0;
            }
            Pad_ClearTriggers(Pad);
            Pad_ClearTriggers(&Pad[1]);
            break;
        }

        CheatCheck = 0;
        if (Cheat_RestartSkip != 0)
        {
            pPausedMenu->EntryOn(GameText.pSkipToRestart);
        }
        else
        {
            pPausedMenu->EntryOff(GameText.pSkipToRestart);
        }

        pPausedMenu->Update();
        if (Activated != 0)
        {
            LocalText *menuText = &GameText;
            if (pPausedMenu->ChoiceIs(menuText->pEndRun) != 0)
            {
                SoundEffect = 5;
                Game_Over();
                SwitchOffPauseMode = 1;
                GState = 1;
                GSpin = 1;
            }
            if (pPausedMenu->ChoiceIs(menuText->pContinue) != 0)
            {
                SoundEffect = 5;
                SwitchOffPauseMode = 1;
            }

            if (pPausedMenu->ChoiceIs(
                    ((Levels[GLevel].isCompetition != 0) && (GGame == GAME_CAREER))
                        ? menuText->pRestart
                        : GameText.pRetry) != 0)
            {
                SwitchOffPauseMode = 1;
                Horse_Reset();
                EndCode = ENDCODE_TWEAKJUMP;
                Competition_Init();
            }
            menuText = &GameText;
            if (pPausedMenu->ChoiceIs(menuText->pSkipToRestart) != 0)
            {
                SoundEffect = 5;
                Status = STATUS_SKIPTORESTART;
            }
            if (pPausedMenu->ChoiceIs(menuText->pQuit) != 0)
            {
                SoundEffect = 5;
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(menuText->pNo));
                Status = STATUS_REALLYQUIT;
            }
            if (pPausedMenu->ChoiceIs(menuText->pChangeSoundLevels) != 0)
            {
                Status = STATUS_SETSOUNDLEVELS;
                SoundEffect = 5;
                Redbook_XARemember(&Paused_SongPos);
            }
            if (pPausedMenu->ChoiceIs(menuText->pEndGame) != 0)
            {
                SoundEffect = 5;
                Front_OnTime = 0;
                GHorseClearInput2 = 0;
                Status = STATUS_ENDINGSCREEN;
            }
        }
        if (GoBack != 0)
        {
            SoundEffect = 5;
            SwitchOffPauseMode = 1;
        }
        SFX_PlayX(SoundEffect, MenuSoundVolume / 2, 0);
        break;
    }

    case STATUS_SKIPTORESTART:
    {
        if (pRestartsMenu == 0)
        {
            pRestartsMenu = new CMenu;
            pRestartsMenu->mLineSep = 18;

            Sint32 i;
            for (i = 0; i < NumCheatRestarts; i++)
            {
                char head[4];
                head[0] = CheatRestarts[i][0];
                head[1] = CheatRestarts[i][1];
                head[2] = CheatRestarts[i][2];
                head[3] = 0;
                if (Utils_CompareStrings(head, "de_", -1) == 0)
                {
                    pRestartsMenu->AddEntry(CheatRestarts[i]);
                }
            }
            pRestartsMenu->CentreY();
        }

        pRestartsMenu->Update();
        if (Activated != 0)
        {
            Trig_SetRestart(
                pRestartsMenu->mEntry[pRestartsMenu->mLine].pString);
            delete pRestartsMenu;
            SwitchOffPauseMode = 1;
            pRestartsMenu = 0;
            EndCode = ENDCODE_TWEAKJUMP;
            SFX_PlayX(5, MenuSoundVolume, 0);
        }
        if (GoBack != 0)
        {
            delete pRestartsMenu;
            pRestartsMenu = 0;
            Status = STATUS_PAUSEDMENU;
            SFX_PlayX(2, MenuSoundVolume, 0);
        }
        break;
    }

    case STATUS_REALLYQUIT:
    {
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            char *yesText = GameText.pYes;
            if (pYesNoMenu->ChoiceIs(yesText) != 0)
            {
                EndCode = ENDCODE_PLAYERQUIT;
                SwitchOffPauseMode = 1;
                Horse_Reset();
                SFX_PlayX(5, MenuSoundVolume, 0);
            }
            else
            {
                Status = STATUS_PAUSEDMENU;
                SFX_PlayX(2, MenuSoundVolume, 0);
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Status = STATUS_PAUSEDMENU;
        }
        break;
    }

    case STATUS_PADUNPLUGGED:
    {
        if ((Pad[0].Type != 0) && ((GNumberOfPlayers == 1) || (Pad[1].Type != 0)))
        {
            Status = STATUS_PAUSEDMENU;
        }
        break;
    }

    case STATUS_QUITSAVE:
    {
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                SFX_PlayX(5, MenuSoundVolume, 0);
                Front_SetSaveAction(SAVE_GAME);
                Front_InitMemCardMenus(
                    512, SVSTATUS_CHECKINGCARDPAUSE, STATUS_ENDINGSCREEN);
                Status = STATUS_MEMCARDMENUS;
            }
            else
            {
                Status = STATUS_ENDLEVELFADESCREEN;
                SFX_PlayX(2, MenuSoundVolume, 0);
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Status = STATUS_ENDINGSCREEN;
        }
        break;
    }

    case STATUS_REALLYMAINMENU:
    {
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                Status = STATUS_ENDLEVELFADESCREEN;
                SFX_PlayX(5, MenuSoundVolume, 0);
            }
            else
            {
                SFX_PlayX(2, MenuSoundVolume, 0);
                // Both exit paths check the heat even outside competition levels.
                if (InCompetition() & !Competition_IsOver())
                {
                    Status = STATUS_ENDHEATMENU;
                    pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
                }
                else
                {
                    Status = STATUS_ENDINGSCREEN;
                }
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            if (InCompetition() & !Competition_IsOver())
            {
                Status = STATUS_ENDHEATMENU;
                pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
            }
            else
            {
                Status = STATUS_ENDINGSCREEN;
            }
        }
        break;
    }

    case STATUS_ENDINGSCREEN:
    {
        if (GRollCredits)
        {
            Status = STATUS_ENDLEVELFADESCREEN;
            break;
        }
        if (Front_OnTime < 11)
        {
            Front_OnTime++;
            break;
        }
        pESMenu->Update();
        if (Activated == 0)
        {
            break;
        }
        SFX_PlayX(5, MenuSoundVolume, 0);
        Flash_Fade(16, 1);
        if (pESMenu->ChoiceIs(GameText.pQuit) != 0)
        {
            if ((Levels[GLevel].isCompetition != 0) ||
                (pESMenu->IsEntryOn(GameText.pSaveCareer) == 0) ||
                (GLoadedCareerIsSaved != 0))
            {
                Status = STATUS_REALLYMAINMENU;
            }
            else
            {
                Status = STATUS_QUITSAVE;
                pYesNoMenu->SetLine(
                    pYesNoMenu->FindEntry(GameText.pYes));
            }
        }
        else if (pESMenu->ChoiceIs(
                     ((Levels[GLevel].isCompetition != 0) && (GGame == GAME_CAREER))
                         ? GameText.pRestart
                         : GameText.pRetry) != 0)
        {
            EndCode = ENDCODE_TWEAKJUMP;
            SwitchOffPauseMode = 1;
            Competition_Init();
            Horse_Reset();
        }
        else if (pESMenu->ChoiceIs(GameText.pWatchReplay) != 0)
        {
            Status = STATUS_VIDEOSCREEN;
        }
        else if ((pESMenu->ChoiceIs(GameText.pSaveCareer) != 0) ||
                 (pESMenu->ChoiceIs(
                      GameText.pUpdateSaveFile) != 0))
        {
            pYesNoMenu->SetLine(
                pYesNoMenu->FindEntry(GameText.pYes));
            Status = STATUS_SAVEGAME;
        }
        else
        {
            if (pESMenu->ChoiceIs(
                    GameText.pSelectLevel) != 0)
            {
                StartScreen = 1;
                Status = STATUS_ENDLEVELFADESCREEN;
            }
            else if (pESMenu->ChoiceIs(
                         GameText.pEquipmentSelect) != 0)
            {
                StartScreen = 2;
                Status = STATUS_ENDLEVELFADESCREEN;
            }
            else if (pESMenu->ChoiceIs(
                         GameText.pLevelHints) != 0)
            {
                StartScreen = 6;
                Status = STATUS_ENDLEVELFADESCREEN;
            }
            else
            {
                break;
            }
        }
        break;
    }

    case STATUS_VIDEOSCREEN:
    {
        if (Front_OnTime < 11)
        {
            Front_OnTime++;
            break;
        }
        Front_SetSaveAction(SAVE_VIDEO);
        pVSMenu->Update();
        if (Activated != 0)
        {
            GVideoReplay = 0;
            SFX_PlayX(5, MenuSoundVolume, 0);
            Flash_Fade(32, 1);
            if (pVSMenu->ChoiceIs(GameText.pExit) != 0)
            {
                Video_Cleanup();
                Status = STATUS_ENDINGSCREEN;
            }
            else
            {
                if (pVSMenu->ChoiceIs(GameText.pFullReplay) != 0)
                {
                    GVideoReplay = -1;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVSMenu->ChoiceIs(GameText.pHighlights) != 0)
                {
                    GVideoReplay = 1;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVSMenu->ChoiceIs(GameText.pSaveVideo) != 0)
                {
                    Front_InitMemCardMenus(
                        512, SVSTATUS_CHECKINGCARDPAUSE, STATUS_VIDEOSCREEN);
                    Status = STATUS_MEMCARDMENUS;
                }
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Status = STATUS_ENDINGSCREEN;
        }
        break;
    }

    case STATUS_VIDEOSCREEN2:
    {
        if (DemoTimer == 0)
        {
            Video_Cleanup();
            Status = STATUS_ENDLEVELFADESCREEN;
        }
        if (Front_OnTime < 11)
        {
            Front_OnTime++;
            break;
        }
        Front_SetSaveAction(SAVE_VIDEO);
        pVS2Menu->Update();
        if (Activated != 0)
        {
            GVideoReplay = 0;
            SFX_PlayX(5, MenuSoundVolume, 0);
            Flash_Fade(32, 1);
            if (pVS2Menu->ChoiceIs(GameText.pExit) != 0)
            {
                Video_Cleanup();
                Status = STATUS_ENDLEVELFADESCREEN;
            }
            else
            {
                if (pVS2Menu->ChoiceIs(GameText.pFullReplay) != 0)
                {
                    GVideoReplay = -1;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVS2Menu->ChoiceIs(GameText.pHighlights) != 0)
                {
                    GVideoReplay = 1;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Video_Cleanup();
            Status = STATUS_ENDLEVELFADESCREEN;
        }
        break;
    }

    case STATUS_ENDHEATVIDEOMENU:
    {
        if (Front_OnTime < 11)
        {
            Front_OnTime++;
            break;
        }
        Front_SetSaveAction(SAVE_VIDEO);
        pVS3Menu->Update();
        if (Activated != 0)
        {
            GVideoReplay = 0;
            SFX_PlayX(5, MenuSoundVolume, 0);
            Flash_Fade(32, 1);
            if (pVS3Menu->ChoiceIs(GameText.pReturnToCompetition) != 0)
            {
                Video_Cleanup();
                Status = STATUS_ENDHEATMENU;
                pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
            }
            else
            {
                if (pVS3Menu->ChoiceIs(GameText.pFullReplay) != 0)
                {
                    GVideoReplay = -1;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVS3Menu->ChoiceIs(GameText.pHighlights) != 0)
                {
                    GVideoReplay = 1;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVS3Menu->ChoiceIs(GameText.pSaveVideo) != 0)
                {
                    Front_InitMemCardMenus(
                        512, SVSTATUS_CHECKINGCARDPAUSE,
                        STATUS_ENDHEATVIDEOMENU);
                    Status = STATUS_MEMCARDMENUS;
                }
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Status = STATUS_ENDHEATMENU;
            pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
        }
        break;
    }

    case STATUS_GOTTAPE:
    {
        if (Front_OnTime < 11)
        {
            Front_OnTime++;
            break;
        }
        if (Activated == 0 || CTape::DisplayContinueButton() == 0)
        {
            break;
        }
        SFX_PlayX(5, MenuSoundVolume, 0);
        Sint32 i;
        for (i = 0; i < CareerOrdinaryGoalCount; i++)
        {
            if (GTape[i] != 0)
            {
                delete GTape[i];
            }
            GTape[i] = 0;
        }
        Status = STATUS_TAPESAVE;
        pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
        break;
    }

    case STATUS_CHANGEHORSEWORD:
    {
        GHorseClearInput2 = 0;
        Sint32 UpDown = GetUpDown();
        char lastAlpha = 'Z';
        char firstAlpha = 'A';
        if ((GCareer.Options.HorseLen - 1 <= GHorseCursorPos) &&
            (GCareer.Options.HorseLen > 3))
        {
            lastAlpha = ' ';
            firstAlpha = ' ';
        }
        if (UpDown == -1)
        {
            SizeUp = 16;
            SFX_PlayX(17, MenuSoundVolume, 0);
            if ((GCareer.Options.HorseWord[GHorseCursorPos] == ' ') ||
                (GCareer.Options.HorseWord[GHorseCursorPos] == 0))
            {
                GCareer.Options.HorseWord[GHorseCursorPos] = 'A';
            }
            else
            {
                GCareer.Options.HorseWord[GHorseCursorPos]++;
                if (GCareer.Options.HorseWord[GHorseCursorPos] > 'Z')
                {
                    GCareer.Options.HorseWord[GHorseCursorPos] = firstAlpha;
                }
            }
        }
        if (UpDown == 1)
        {
            SizeUp = 16;
            SFX_PlayX(17, MenuSoundVolume, 0);
            if ((GCareer.Options.HorseWord[GHorseCursorPos] == ' ') ||
                (GCareer.Options.HorseWord[GHorseCursorPos] == 0))
            {
                GCareer.Options.HorseWord[GHorseCursorPos] = 'Z';
            }
            else
            {
                GCareer.Options.HorseWord[GHorseCursorPos]--;
                if (GCareer.Options.HorseWord[GHorseCursorPos] < 'A')
                {
                    GCareer.Options.HorseWord[GHorseCursorPos] = lastAlpha;
                }
            }
        }

        GCareer.Options.HorseLen = 10;
        for (Sint32 i = 0; i < 10; i++)
        {
            if ((GCareer.Options.HorseWord[i] == ' ') ||
                (GCareer.Options.HorseWord[i] == 0))
            {
                GCareer.Options.HorseLen = i;
                break;
            }
        }

        if ((Pad[0].Left.Triggered != 0) || (Pad[1].Left.Triggered != 0))
        {
            SizeUp = 16;
            SFX_PlayX(5, MenuSoundVolume, 0);
            Pad[0].Left.Triggered = 0;
            Pad[1].Left.Triggered = 0;
            GHorseCursorPos--;
            if (GHorseCursorPos < 0)
            {
                GHorseCursorPos = GCareer.Options.HorseLen;
            }
            if (GHorseCursorPos > 9)
            {
                GHorseCursorPos = 9;
            }
        }
        if ((Pad[0].Right.Triggered != 0) || (Pad[1].Right.Triggered != 0))
        {
            SizeUp = 16;
            SFX_PlayX(5, MenuSoundVolume, 0);
            Pad[0].Right.Triggered = 0;
            Pad[1].Right.Triggered = 0;
            GHorseCursorPos++;
            if (GCareer.Options.HorseLen < GHorseCursorPos)
            {
                GHorseCursorPos = 0;
            }
            if (GHorseCursorPos > 9)
            {
                GHorseCursorPos = 0;
            }
        }
        if (Activated != 0)
        {
            Sint32 i = 0;
            while (i < 10)
            {
                if (GCareer.Options.HorseWord[i] == ' ')
                {
                    GCareer.Options.HorseWord[i] = 0;
                    break;
                }
                i++;
            }
            sprintf(GPreferences.Options.HorseWord, GCareer.Options.HorseWord);
            GHorseWordChosen = 1;
            GHorseDoneStart = 0;
            GPreferences.Options.HorseLen = GCareer.Options.HorseLen;
            SFX_PlayX(5, MenuSoundVolume, 0);
        }
        break;
    }

    case STATUS_STARTHORSE:
    {
        CBruce *pSkater = GSkater[0];
        GHorseClearInput2 = 1;
        pSkater->mJumpInhibit = XFrames;
        if (Activated != 0)
        {
            SwitchOffPauseMode = 1;
        }
        break;
    }

    case STATUS_TAPESAVE:
    {
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            SFX_PlayX(5, MenuSoundVolume, 0);
            Flash_Fade(32, 1);
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                Front_SetSaveAction(SAVE_GAME);
                Front_InitMemCardMenus(
                    512, SVSTATUS_CHECKINGCARDPAUSE, STATUS_STATS);
                Status = STATUS_MEMCARDMENUS;
            }
            else
            {
                Status = STATUS_STATS;
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Status = STATUS_GOTTAPE;
        }
        break;
    }

    case STATUS_HIGHSCORE:
    {
        if (Front_OnTime > 10)
        {
            if (GHighScoreLineIndex != -1)
            {
                Sint32 Level = 8;
                if (GenerateLevel == 0)
                {
                    Level = GLevel;
                }
                Sint32 UpDown = GetUpDown();
                if (UpDown == -1)
                {
                    SizeUp = 16;
                    SFX_PlayX(17, MenuSoundVolume, 0);
                    if ((GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] == ' ') ||
                        (GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] == 0))
                    {
                        GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] = 'A';
                    }
                    else
                    {
                        GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos]++;
                        if (GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] > 'Z')
                        {
                            GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] = ' ';
                        }
                    }
                }
                if (UpDown == 1)
                {
                    SizeUp = 16;
                    SFX_PlayX(17, MenuSoundVolume, 0);
                    if ((GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] == ' ') ||
                        (GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] == 0))
                    {
                        GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] = 'Z';
                    }
                    else
                    {
                        GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos]--;
                        if (GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] < 'A')
                        {
                            GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] = ' ';
                        }
                    }
                }
                if ((Pad[0].Left.Triggered != 0) || (Pad[1].Left.Triggered != 0))
                {
                    SizeUp = 16;
                    SFX_PlayX(5, MenuSoundVolume, 0);
                    Pad[0].Left.Triggered = 0;
                    Pad[1].Left.Triggered = 0;
                    GHighScoreInitialCursorPos--;
                    if (GHighScoreInitialCursorPos < 0)
                    {
                        GHighScoreInitialCursorPos = 2;
                    }
                }
                if ((Pad[0].Right.Triggered != 0) || (Pad[1].Right.Triggered != 0))
                {
                    SizeUp = 16;
                    SFX_PlayX(5, MenuSoundVolume, 0);
                    Pad[0].Right.Triggered = 0;
                    Pad[1].Right.Triggered = 0;
                    GHighScoreInitialCursorPos++;
                    if (GHighScoreInitialCursorPos > 2)
                    {
                        GHighScoreInitialCursorPos = 0;
                    }
                }
            }
            if (Activated != 0)
            {
                SFX_PlayX(18, MenuSoundVolume, 0);
                Sint32 Level = 8;
                if (GenerateLevel == 0)
                {
                    Level = GLevel;
                }
                sprintf(GCareer.Options.LastHighScoreInitials,
                        GCareer.HighScore[Level][GHighScoreLineIndex].Name);
                GHighScoreLineIndex = -1;
                Status = STATUS_ENDINGSCREEN;
            }
        }
        break;
    }

    case STATUS_STATS:
    {
        if (Front_OnTime < 11)
        {
            Front_OnTime++;
            break;
        }
        if (GGame == GAME_HORSE)
        {
            GHorseClearInput2 = 0;
            GHorseWaitTime--;
            if ((GHorseWaitTime < 1) && (NextHorseMode != 2))
            {
                Activated = 1;
            }
            if ((NextHorseMode == 2) && (GHorseContinue != 0) &&
                (GHorseFallingText.handleComplete() != 0))
            {
                Front_OnTime = 0;
                Status = STATUS_ENDINGSCREEN;
            }
        }

        if (Activated == 0)
        {
            break;
        }
        GCompoSounded = 0;
        SFX_PlayX(5, MenuSoundVolume, 0);
        Sint32 game = GGame;
        GHorseSounded = 0;
        if (GGame == GAME_HORSE)
        {
            if (NextHorseMode == 2)
            {
                GHorseContinue = 1;
                GHorseRestart = 0;
                Trig_SetRestart(HorseRestarts[0]);
            }
            else
            {
                GHorseMode = NextHorseMode;
                GHorseRestart = NextHorseRestart;
                GHorseScore = NextHorseScore;
                GHorsePlayer = NextHorsePlayer;
                GHorseLetters[0] = NextHorseLetters[0];
                GHorseLetters[1] = NextHorseLetters[1];
                Trig_SetRestart(HorseRestarts[NextHorseRestart]);
                SwitchOffPauseMode = 1;
                EndCode = (EEndCode)game;
            }
            break;
        }
        if (GHighScoreLineIndex != -1)
        {
            Status = STATUS_HIGHSCORE;
            InitStatsSwisch();
            break;
        }
        Status = STATUS_ENDINGSCREEN;
        break;
    }

    case STATUS_ENDHEATMENU:
    {
        if (Front_OnTime < 11)
        {
            Front_OnTime++;
            break;
        }
        pEHMenu->Update();
        if (Activated == 0)
        {
            break;
        }
        SFX_PlayX(5, MenuSoundVolume, 0);
        Flash_Fade(32, 1);
        if (pEHMenu->ChoiceIs(GameText.pQuit) != 0)
        {
            Status = STATUS_REALLYMAINMENU;
        }
        else if (pEHMenu->ChoiceIs(GameText.pNextHeat) != 0)
        {
            SwitchOffPauseMode = 1;
            EndCode = ENDCODE_TWEAKJUMP;
        }
        else if (pEHMenu->ChoiceIs(GameText.pEndComp) != 0)
        {
            Status = STATUS_ENDHEATWINLOSE;
        }
        else if (pEHMenu->ChoiceIs(GameText.pWatchReplay) != 0)
        {
            Status = STATUS_ENDHEATVIDEOMENU;
        }
        break;
    }

    case STATUS_ENDGAME:
    {
        Competition_EndGameLogic(Status, Activated);
        break;
    }

    case STATUS_ENDHEATWINLOSE:
    {
        Competition_WinLoseLogic(Status, Activated);
        break;
    }

    case STATUS_MEDALSAVE:
    {
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            SFX_PlayX(5, MenuSoundVolume, 0);
            Flash_Fade(32, 1);
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                Front_SetSaveAction(SAVE_GAME);
                Front_InitMemCardMenus(
                    512, SVSTATUS_CHECKINGCARDPAUSE, STATUS_ENDINGSCREEN);
                Status = STATUS_MEMCARDMENUS;
                break;
            }
            Status = STATUS_ENDINGSCREEN;
        }
        break;
    }

    case STATUS_ENDHEATLADDER:
    {
        Competition_LadderLogic();
        if (Activated == 0)
        {
            break;
        }
        if (Competition_LadderFullyDisplayed() != 0)
        {
            Video_Stop((CBruce *)MechList);
            GamePaused = 1;
            SFX_StopAll();
            if (Competition_NewHeat() != 0)
            {
                Status = STATUS_ENDHEATMENU;
                pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
            }
            else
            {
                Status = STATUS_ENDHEATWINLOSE;
            }
            break;
        }
        Competition_FullyDisplayLadder();
        SFX_PlayX(52, MenuSoundVolume, 0);
        break;
    }

    case STATUS_ENDHEATREPLAY:
    {
        Competition_JudgeLogic();
        if (Front_OnTime >= 11)
        {
            if (Activated != 0)
            {
                if (Competition_JudgeFullyDisplayed() != 0)
                {
                    SFX_PlayX(5, MenuSoundVolume, 0);
                    Status = STATUS_ENDHEATLADDER;
                    GVideoReplay = -1;
                    RestartCompFrig();
                    delete pPausedMenu;
                    pPausedMenu = 0;
                    if ((EndCode != ENDCODE_PLAYERQUIT) &&
                        (EndCode != ENDCODE_ENDLEVELDOSAVE) &&
                        (EndCode != ENDCODE_ENDLEVELNOSAVE))
                    {
                        SFX_Unpause();
                    }
                    Video_SortAndMerge();
                    if (GVInfo1.NumFrames > 90)
                    {
                        CBruce *pSkater =
                            (CBruce *)MechList;
                        CBruce *pSkater2 =
                            (CBruce *)pSkater->mNextItem;
                        GamePaused = 0;
                        GVideoReplay = 0;
                        GVInfo1.ReplayHighlight = 0;
                        GVInfo2.ReplayHighlight = 0;
                        Video_Start(
                            pSkater, VIDEO_PLAYBACK, 1, VideoNoEndFrame);
                        if (pSkater2 != 0)
                        {
                            Video_Start(
                                pSkater2, VIDEO_PLAYBACK, 1, VideoNoEndFrame);
                    }
                    GState = 0;
                    Flash_Reset();
                    {
                        CBruce *pSkater =
                            (CBruce *)MechList;
                        CBruce *pSkater2 =
                            (CBruce *)pSkater->mNextItem;
                        pSkater->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
                        if (pSkater2 != 0)
                        {
                            pSkater2->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
                        }
                    }
                }
                }
                else
                {
                    Competition_FullyDisplayJudge();
                    SFX_PlayX(52, MenuSoundVolume, 0);
                }
            }
        }
        else
        {
            Front_OnTime++;
        }
        break;
    }

    case STATUS_ENDHEAT:
    {
        Status = STATUS_ENDHEATREPLAY;
        Front_OnTime++;
        break;
    }

    case STATUS_SAVEGAME:
    {
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            SFX_PlayX(5, MenuSoundVolume, 0);
            Flash_Fade(32, 1);
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                Front_SetSaveAction(SAVE_GAME);
                Front_InitMemCardMenus(
                    512, SVSTATUS_CHECKINGCARDPAUSE, STATUS_ENDINGSCREEN);
                Status = STATUS_MEMCARDMENUS;
            }
            else
            {
                Status = STATUS_ENDINGSCREEN;
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Status = STATUS_ENDINGSCREEN;
        }
        break;
    }

    case STATUS_ENDLEVELFADESCREEN:
    {
        Flash_Update();
        if (Flash_FadeFinished() != 0)
        {
            EndCode = ENDCODE_PLAYERQUIT;
            SwitchOffPauseMode = 1;
            Horse_Reset();
        }
        break;
    }

    case STATUS_DOSAVEFADESCREEN:
    case STATUS_NOSAVEFADESCREEN:
    {
        Flash_Update();
        if (Flash_FadeFinished() != 0)
        {
            if (Status == STATUS_DOSAVEFADESCREEN)
            {
                EndCode = ENDCODE_ENDLEVELDOSAVE;
            }
            else
            {
                EndCode = ENDCODE_ENDLEVELNOSAVE;
            }
            SwitchOffPauseMode = 1;
        }
        break;
    }

    case STATUS_SETSOUNDLEVELS:
    {
        pSoundMenu->Update();
        XALEVEL =
            ((pSoundMenu->ChoiceIs(musicBuf) != 0) ||
             (pSoundMenu->ChoiceIs(GameText.pSkipTrack) != 0))
                ? GPreferences.Options.MusicVolume * CareerMusicLevelPerVolume
                : 0;
        Redbook_XAUpdateVolume();

        if ((pSoundMenu->ChoiceIs(musicBuf) != 0) ||
            (pSoundMenu->ChoiceIs(GameText.pSkipTrack) != 0))
        {
            Redbook_XAPause(false);
        }
        else
        {
            Redbook_XAPause(true);
        }

        if ((Pad[0].Left.Triggered != 0) || (Pad[1].Left.Triggered != 0))
        {
            Pad[0].Left.Triggered = 0;
            Pad[1].Left.Triggered = 0;
            if (pSoundMenu->ChoiceIs(soundBuf) != 0)
            {
                if (soundVol > 0)
                {
                    soundVol--;
                }
                GCareer.Options.SFXVolume =
                    (soundVol * 6) / 5;
                GPreferences.Options.SFXVolume =
                    GCareer.Options.SFXVolume;
                sprintf(soundBuf, GameText.pSFXLevel, soundVol);
                SFXLEVEL = GCareer.Options.SFXVolume * CareerSfxLevelPerVolume;
                SFX_PlayX(5, MenuSoundVolume, 0);
            }
            else if (pSoundMenu->ChoiceIs(musicBuf) != 0)
            {
                if (musicVol > 0)
                {
                    musicVol--;
                }
                GCareer.Options.MusicVolume =
                    (musicVol * 6) / 5;
                GPreferences.Options.MusicVolume =
                    GCareer.Options.MusicVolume;
                sprintf(musicBuf, GameText.pMusicLevel, musicVol);
            }
        }
        if ((Pad[0].Right.Triggered != 0) || (Pad[1].Right.Triggered != 0))
        {
            Pad[0].Right.Triggered = 0;
            Pad[1].Right.Triggered = 0;
            if (pSoundMenu->ChoiceIs(soundBuf) != 0)
            {
                if (soundVol < MenuVolumeSteps)
                {
                    soundVol++;
                }
                GCareer.Options.SFXVolume =
                    (soundVol * 6) / 5;
                GPreferences.Options.SFXVolume =
                    GCareer.Options.SFXVolume;
                sprintf(soundBuf, GameText.pSFXLevel, soundVol);
                SFXLEVEL = GCareer.Options.SFXVolume * CareerSfxLevelPerVolume;
                SFX_PlayX(5, MenuSoundVolume, 0);
            }
            else if (pSoundMenu->ChoiceIs(musicBuf) != 0)
            {
                if (musicVol < MenuVolumeSteps)
                {
                    musicVol++;
                }
                GCareer.Options.MusicVolume =
                    (musicVol * 6) / 5;
                GPreferences.Options.MusicVolume =
                    GCareer.Options.MusicVolume;
                sprintf(musicBuf, GameText.pMusicLevel, musicVol);
            }
        }
        if (Activated != 0)
        {
            if (pSoundMenu->ChoiceIs(GameText.pSkipTrack) != 0)
            {
                Redbook_XANextTrack();
            }
            else if (pSoundMenu->ChoiceIs(GameText.pBackToMainMenu) != 0)
            {
                GoBack = 1;
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(2, MenuSoundVolume, 0);
            Status = STATUS_PAUSEDMENU;
            XALEVEL = GCareer.Options.MusicVolume * CareerMusicLevelPerVolume;
            Redbook_XAUpdateVolume();
            Redbook_XARestore(&Paused_SongPos);
        }
        break;
    }

    case STATUS_ENDHEATJUDGES:
    {
        break;
    }

    case STATUS_BEGINHEAT:
    {
        break;
    }

    case STATUS_MPC_BEGIN:
    {
        break;
    }

    case STATUS_MPC_BEGINHEAT:
    {
        break;
    }

    case STATUS_MPC_JUDGES:
    {
        break;
    }

    case STATUS_MPC_LADDER:
    {
        break;
    }

    case STATUS_MPC_LADDERFINAL:
    {
        break;
    }

    case STATUS_MPC_SWITCH:
    {
        break;
    }

    case STATUS_MPC_ENDHEAT:
    {
        break;
    }

    case STATUS_MPC_WINNER:
    {
        break;
    }

    case STATUS_ENDGAMEALLGOLD:
    {
        break;
    }

    case STATUS_ENDGAMEPLAYERMOVIE:
    {
        break;
    }

    case STATUS_ENDGAMEBAILMOVIE:
    {
        break;
    }

    case STATUS_ENDGAMESAVE:
    {
        break;
    }

    case STATUS_ENDGAMECREDITS:
    {
        break;
    }

    case STATUS_LOADSUCCESS:
    {
        break;
    }

    case STATUS_LOADFAILED:
    {
        break;
    }

    default:
        break;
    }

switch_end:
    // Tear down pause mode after a state requests gameplay to resume.
    if (SwitchOffPauseMode != 0)
    {
        GamePaused = 0;
        GClear1 = 0;
        GClear2 = 0;
        Status = STATUS_NORMAL;
        delete pPausedMenu;
        pPausedMenu = 0;
        if (EndCode != ENDCODE_PLAYERQUIT &&
            EndCode != ENDCODE_ENDLEVELDOSAVE &&
            EndCode != ENDCODE_ENDLEVELNOSAVE)
        {
            SFX_Unpause();
        }
    }
}

/**
 * Looks up a level by its trigger filename, comparing without regard to case.
 *
 * The search stops at the first entry with an empty name or after 41 entries;
 * on a match CurrentGameLevel is set to that entry's index.
 *
 * @param pTRGName Trigger filename to search for in the level table.
 * @return Matching level record, or null when the name is absent.
 */
SLevel *Front_FindLevel(char *pTRGName)
{
    SLevel *pLevel = 0;
    Sint32 k = 0;
    while (*Levels[k].pTRGName != 0)
    {
        if (Utils_CompareStrings(Levels[k].pTRGName, pTRGName,
                                 (Uint32)-1) != 0)
        {
            CurrentGameLevel = k;
            pLevel = &Levels[k];
            break;
        }
        if (++k >= 41)
            break;
    }
    return pLevel;
}

/**
 * Records the game in progress in LastGameState: the trigger filename, the
 * name of the current restart node, the first skater's health (clearing
 * WeaponsGot) and the current preferences, then stores a fresh checksum.
 */
void Front_SaveGameState(void)
{
    char *pSource = TrigFileName;
    char *pDest = LastGameState.State.TrigFileName;
    while (*pSource != '\0')
    {
        *pDest++ = *pSource++;
    }
    *pDest = '\0';

    CVector Dummy;
    CSVector *pAngles =
        (CSVector *)Trig_GetPosition(Dummy, RestartNode);
    pSource = (char *)(pAngles + 1);
    pDest = LastGameState.State.RestartName;
    while (*pSource != '\0')
    {
        *pDest++ = *pSource++;
    }
    *pDest = '\0';

    CBruce *pBruce = (CBruce *)MechList;
    if (pBruce != 0)
    {
        // Save the first skater's health and clear WeaponsGot.
        LastGameState.State.Health = pBruce->mHealth;
        LastGameState.State.WeaponsGot = 0;
    }

    Front_SavePreferences(LastGameState.Preferences);
    LastGameState.Checksum = Front_CalculateGameChecksum(LastGameState);
}

/**
 * XORs the saved state and preferences, excluding the checksum.
 *
 * @param Game save record to checksum
 * @return nonzero XOR checksum
 */
Uint32 Front_CalculateGameChecksum(SSaveGame &Game)
{
    Uint32 chksum = 0;
    Sint32 i;
    Uint32 word;
    const Uint32 *source;

    // Skip the checksum and read each aligned word of the complete save.
    for (i = 1; (size_t)i < sizeof(Game) / sizeof(word); i++)
    {
        source = (const Uint32 *)((const char *)&Game + i * sizeof(word));
        memcpy(&word, source, sizeof(word));
        chksum ^= word;
    }
    return chksum | 1;
}

#include "FRONTSPLASH.h"

/**
 * Loads the level described by a save record and holds on a "to continue"
 * prompt until the first pad's X is pressed.
 *
 * Shows the s2demo2 loading picture, seeds the random numbers, loads the sound
 * banks, panel sprites, bits and items (and medals in a career competition),
 * loads each on-screen skater, then generates the park or loads and parses the
 * level's trigger file and builds the rails.  Unless the game is backing out
 * to the front end, it creates the skaters and cameras, starts them at the
 * save's restart, records LastGameState and shows the flashing prompt.
 *
 * @param pGame  Save record naming the trigger file and restart to start at;
 *               for a generated park its restart name is replaced.
 */
void Front_LoadGame(SSaveGame *pGame)
{
    Sint32 r;
    Sint32 NumberOfOnscreenSkaters;

    enum { LoadingSectorsPerFrame = 2000, NormalSectorsPerFrame = 4 };

    FRONT_SHOW_SPLASH("s2demo2.bmp", 0);

    TrigFileName = pGame->State.TrigFileName;

    Utils_InitialRand(0x12a6cc58);
    FileIO_SetSectorsPerFrame(LoadingSectorsPerFrame);
    SFX_Init("skate2.vab");

    // Spool in the level's sound effects.
    SFX_SpoolInLevelSFX(Levels[GLevel].pVab);

    SFX_SetReverbType(0);
    printf("Loading some sprites\n");

    // Create sprites (score, special, bar, paused)
    pScoreSprite = new Sprite("scorep.bmp", 1, 256, 256);
    pSpecialSprite = new Sprite("special.bmp", 1, 256, 256);
    pBarSprite = new Sprite("spec_bar.bmp", 1, 256, 256);
    Sprite2 *const paused = new Sprite2("paused.bmp", 1, 64, 256);
    pPausedSprite = (Sprite *)paused;
    paused->JustX = 1;

    r = Spool_PSX("bits", 0, 0, 1);
    PSXRegion[r].Protected = 1;
    r = Spool_PSX("items", 0, 0, 1);
    PSXRegion[r].Protected = 1;
    CurrentItemsFileRegion = r;
    Spool_Sync();

    FileIO_SetSectorsPerFrame(NormalSectorsPerFrame);
    Panel_Init();
    Font_Init();
    Bit_Init();
    Spool_ClearAllPSXs();

    if (Levels[GLevel].isCompetition != 0 && GGame == GAME_CAREER)
    {
        r = Spool_PSX("SkMedals", 0, 0, 1);
    }
    CurrentMedalsFileRegion = r;

    NumberOfOnscreenSkaters = 1;
    if (GNumberOfPlayers == 2 && GGame != GAME_HORSE)
    {
        NumberOfOnscreenSkaters = 2;
    }

    for (Sint32 i = 0; i < NumberOfOnscreenSkaters; i++)
    {
        Sint32 selectedSkater;
        if (i == 0)
        {
            selectedSkater = SelectedSkater;
        }
        else
        {
            selectedSkater = SelectedSkater2;
        }

        if (Cheat_BigHead != 0)
        {
            GHeadPart = Stats[selectedSkater].Head;
            GHeadUp = Stats[selectedSkater].Neck;
        }

        if (Create_UseSkater(selectedSkater) != 0)
        {
            Create_InitSkater(1);
        }
        else if (NumberOfOnscreenSkaters >= 2)
        {
            GSkaterRegion[i] = Spool_GetReducedSkater(
                    Stats[selectedSkater].PSXName2,
                    "sk2anim");
        }
        else
        {
            GSkaterRegion[i] = Spool_GetReducedSkater(
                    Stats[selectedSkater].PSXName,
                    "sk2anim");
        }

        GHeadPart = NoSkaterPart;
    }

    if (Front_FindLevel(TrigFileName) != 0)
    {
        SFX_MIDIStop();
        SFX_SpoolOutMIDI();
    }

    FileIO_SetSectorsPerFrame(LoadingSectorsPerFrame);
    if (GenerateLevel != 0)
    {
        LevelGenerator *ed = new LevelGenerator(true);

        char theme_name[10];
        Sint32 region;
        sprintf(theme_name, "SkEd%d", GenerateThemeNumber + 1);
        ed->LoadModels(theme_name);
        ed->CreatePSX(&region, true);
        ed->FakeTrig();
        if (ed != 0)
        {
            delete ed;
        }
        memcpy(pGame->State.RestartName, "ack", sizeof("ack"));
    }
    else
    {
        Trig_LoadTRG(TrigFileName);
        Trig_InitialParseTRGFile();
        Trig_ParseTRGFile();
    }

    Rail_CreateRails();
    FileIO_SetSectorsPerFrame(NormalSectorsPerFrame);

    if (BackOut != 0)
    {
        return;
    }

    CreateSkatersAndCameras();

    if (pGame->State.RestartName[0] != 0)
    {
        Trig_SetRestart(pGame->State.RestartName);
    }
    Trig_ExecuteRestart();
    Front_SaveGameState();

    Font promptFont(*FontManager::GetFont("s2tricks.fnt"));
    promptFont.Scale = ONE / 2;
    promptFont.JustX = 0;
    promptFont.JustY = 3;

    PromptScreenElement *pElement = new PromptScreenElement(
        "s2prmpt1.bmp", "to continue", &promptFont, 189, 218,
        -1, -1);

    Uint32 oldDb_SkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    Sint32 flash = 0;
    while (Pad[0].X.Triggered == 0)
    {
        RECT oldClipRect;
        RECT newClipRect = {163, 203, 186, 35};
        Db_FlipClear();

        oldClipRect = pDoubleBuffer->Draw.clip;
        newClipRect.y += pDoubleBuffer->Draw.clip.y;
        pDoubleBuffer->Draw.clip = newClipRect;

        if (flash > 40)
        {
            pElement->draw(0, 0);
        }

        flash++;
        if (flash > 80)
        {
            flash = 0;
        }

        DrawSync(0);
        Pause(1);
        Db_DisplayDraw();
        Pad_Update();

        pDoubleBuffer->Draw.clip = oldClipRect;
    }

    if (pElement != 0)
    {
        delete pElement;
    }
    Db_SkyColor = oldDb_SkyColor;
    Db_UpdateSky();
    Pad[0].X.Triggered = 0;
}
