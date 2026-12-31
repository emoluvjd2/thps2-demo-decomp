// FRONT.cpp -- Front-end menus, pause flow, and level-loading coordination.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "DEMOTIMER.h"
#include "FRONT.h"
#include "STARTSCREEN.h"
#include "FRONTFLOWSTATE.h"
#include "M3DINIT.h"
#include "INIT.h"
#include "PHYSICS.h"
#include "BIT.h"
#include "RFRONT.h"
#include "VIDEO.h"
#include "STATS.h"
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
#include <LIBSPU.H>
#include "LOCALTXT.h"
#include "SVIDEOINFO.h"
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
#include "IMAGE.h"
#include "SHELLUTILS.h"
#include "PROMPTSCREENELEMENT.h"
#include "DB.h"
#include "GAMEPREFERENCES.h"
#include "FRONTTIMERS.h"
#include "MEM.h"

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

// Globals

/** A cheat that a pad code sets; nothing tests it. */
Sint32 Cheat_AllTapes;

/** Set once the sound of a HORSE penalty has been played. */
Sint32 GHorseSounded;

/** Text scale the HORSE penalty has grown to. */
Sint32 GHorseScale;

/** Cleared with the menus and after the statistics; nothing reads it. */
Sint32 GCompoSounded;

/** The HORSE game as it goes on once the statistics screen is left. */
Sint32 NextHorseMode;
Sint32 NextHorsePlayer;
Sint32 NextHorseScore;
Sint32 NextHorseRestart;
Sint32 NextHorseLetters[2];

#include "REDBOOK.h"
#include "SCREENTOOLS.h"
#include "CCAMERA.h"
#include "M3DMATHS.h"
#include "SKATERVAB.h"
#include "PLAYERSELECT_DATA.h"
#include "CUSTOMSKATER.h"
#include "MENU.h"
#include "MEMCARD.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "LOADINGSCREEN.h"
#include "EDITORGLOBAL.h"
#include "CAREERLOADSTATE.h"
#include "PREAPI.h"
#include "PRE.h"
#include "PREMGR.h"
#include "DBAPI.h"

/** Replay file of the attract demo; its letter changes from one to the next. */
char *DemoName = "DemoA.rec";

/** Set when the word that ends a HORSE game may fall off the screen. */
Sint32 GHorseContinue = 0;

/** Volumes of the MIDI music, the sound effects and the streamed music. */
Sint32 MIDILEVEL = SfxUnityGain;
Sint32 SFXLEVEL = SfxUnityGain;
Sint32 XALEVEL = XA_MAX_VOL / 2;

/** Time the title screen stays; nothing reads it. */
Sint32 TitleTimeout = TITLETIMEOUT_REGULAR;

/** Set when the last competition is won, to leave the level for the credits. */
bool GRollCredits = false;

/** Line of the high-score table the player has just earned, or -1. */
Sint32 GHighScoreLineIndex = NoHighScoreLine;

/** Initials that a player enters for a high score. */
enum { InitialCount = 3 };

/** Which of the initials the player is entering. */
Sint32 GHighScoreInitialCursorPos = 0;

/** Whether Select and Start on the first pad quit the level; cleared while the menus run. */
Sint32 GSoftResetEnabled = 1;

/** The screen shown over the level, or STATUS_NORMAL while the game is played. */
EPausedStatus Status = STATUS_NORMAL;

/** Would leave a level for the menus once it is loaded; nothing sets it. */
Sint32 BackOut;

/** Screen the menus are to open with after the level. */
Sint32 StartScreen;

/** 0 while the attract demo plays. */
Sint32 DemoTimer;

/** Where the streamed music goes on after the sound menu. */
SONG_POS Paused_SongPos;

/** Frames that a screen has to be open before most of them show their menu and react. */
enum { MenuDelay = 11 };

/** Frames the current screen has been open; most wait MenuDelay before they react. */
Sint32 Front_OnTime;

/** Set when a career screen opens, for it to set itself up. */
Sint32 Front_FirstTime;

/** Whether Start was pressed on the first and on the second pad. */
Sint32 GStart1;
Sint32 GStart2;

/** The small font of the demo caption and of trick names in the menus. */
Font Front_DemoFont;

/** How a game of graffiti ended for a player. */
enum { ResultTie = -1, ResultLoser = 0, ResultWinner = 1 };

/**
 * Goes to another front-end screen and lets it set itself up.
 *
 * @param Line      Source line of the caller; not used.
 * @param NewStatus Screen to go to.
 */
void Front_NewThing(Sint32 Line, EPausedStatus NewStatus)
{
    Front_FirstTime = 1;
    Status = NewStatus;
}

/** Frames from one flash of the caption to the next, and how many of them it is not shown. */
enum { DemoCaptionPeriod = 48, DemoCaptionHidden = 12 };

/**
 * Flashes the "demo mode" caption while a demo is running.
 *
 * demo_tick counts down over DemoCaptionPeriod frames and the caption is drawn
 * for all but the last DemoCaptionHidden of them, once per half of the screen
 * in a two-player game.
 */
void Front_PrintDemo(void)
{
    static Sint32 demo_tick = DemoCaptionPeriod;
    if (--demo_tick == 0)
    {
        demo_tick = DemoCaptionPeriod;
    }
    if (demo_tick > DemoCaptionHidden)
    {
        if (GNumberOfPlayers == 2)
        {
            Front_DemoFont.draw(128, 20, "demo mode", 0);
            Front_DemoFont.draw(384, 20, "demo mode", 0);
        }
        else
        {
            Front_DemoFont.draw(256, 20, "demo mode", 0);
        }
    }
}

/** Goes to another screen of the front end. The name is a best guess. */
static inline void Front_SetStatus(EPausedStatus NewStatus)
{
    Front_NewThing(__LINE__, NewStatus);
}

/**
 * Draws a temporary full-screen sprite into both display buffers, then deletes
 * it.
 *
 * Nothing is returned, and no caller uses the result.
 *
 * @param pName  Name of the sprite image to display.
 */
Sint32 Front_DisplayScreen(char *pName)
{
    Sprite2 *pBackground = new Sprite2(pName, 1, 0, 0);
    pBackground->removeFromMemory();
    for (Sint32 i = 0; i < 2; i++)
    {
        Db_FlipClear();
        CalcPolyBufferEnd();
        pBackground->draw(0, 0, 0);
        DrawSync(0);
        Pause(1);
        Db_DisplayDraw();
    }
    delete pBackground;
}

/** Cleared when a level is started; nothing reads it. */
Sint32 StatsMode;

/** Timers cleared at the end of a heat; nothing reads them. */
Uint32 JudgeTimer;
Uint32 LadderTimer;
Uint32 WinLoseTimer;

/** Lets the letters of a HORSE penalty fall off the screen. */
FallingTextEffect GHorseFallingText;

// Prototypes
static void InitStatsSwisch(void);
static void PrintPaused(void);
Sint32 Graffiti_Stats(CBruce *pSkater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 Win, Sint32 Lose, Sint32 Streak, Sint32 High);
static void CommonSwitchOnMenuCode(void);

/** Scale that an entry gains or loses in a frame when the cursor comes or goes. */
enum { MENUSCALEGROWRATE = 40 };

/** Size to which the word and the letters of the HORSE game grow, and the frames they stay after that. */
enum { HORSE_WORD_SCALE = 2 * ZOOM_FULLSIZE_SCALE, HORSE_WAIT_TIME = 45 };

/** Vertical blanks that Select and Start have to be held to quit the level. */
enum { SoftResetTime = 121 };

/** Frames that the "to continue" prompt is hidden, and then shown. */
enum { PromptFlashFrames = 40 };

// The sound menu's volumes go up to 10 and the saved ones to 12, so a volume is
// saved as 6/5 of what the menu shows.
static const Sint32 MenuVolumeSteps = 10;
static Sint32 soundVol;
static Sint32 musicVol;

/**
 * Clears the HORSE game state: the penalty-sound-played flag, current player,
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
    GHorseMode = HORSE_SET;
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
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    Mess_SetTextJustify(CENTREJUSTIFY);
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        char Got[30];
        char *pLetter = GCareer.Options.HorseWord;
        char *pGot = Got;
        Sint32 Letters = pNumLetters[i];
        while (*pLetter != 0)
        {
            if (Letters != 0)
            {
                Letters--;
                *pGot++ = *pLetter++;
            }
            else
            {
                *pGot++ = '-';
                pLetter++;
            }
        }
        *pGot = 0;
        if (i == 0)
        {
            Mess_SetRGB(80, 80, 128, 0);
            Mess_DrawText(86, 32, "PLAYER 1", 0);
        }
        else
        {
            Mess_SetRGB(128, 80, 80, 0);
            Mess_DrawText(426, 32, "PLAYER 2", 0);
        }
        Mess_DrawText(426 - (1 - i) * 340, 48, Got, 0);
    }
}

/**
 * Where the names and the values of the high scores and of the statistics come to
 * rest, and how far they slide in each frame.
 */
enum { HIGH_SCORE_LEFT = 180, HIGH_SCORE_RIGHT = 412, STATS_LEFT = 90, STATS_RIGHT = 410, SLIDE_SPEED = 30 };

/** Horizontal positions of the statistics and high-score lines as they slide in. */
Sint32 StatsLeft[NUMHIGHSCORES] = {};
Sint32 StatsRight[NUMHIGHSCORES] = {};

/** The sound menu's entries for the effects and the music. */
char soundBuf[24] = {};
char musicBuf[24] = {};

/** The lists of file sizes in MIPS.S; nothing reads this. */
const Uint32 *pSizeData = 0;

/** Whether the level stands still behind a menu. */
Sint32 GamePaused = 0;

/** How the pause menu swings after a cheat: its first width, what it loses in a frame, and its angle. */
enum { WOBBLE_INITIALAMPLITUDE = 32, WOBBLE_AMPLITUDEDROP = 2, WOBBLE_FREQ = 690 };

/** Swing and angle of the pause menu as it wobbles after a cheat is entered. */
static Sint32 WobbleAmplitude = 0;
static Sint32 WobbleT = 0;

/** Frames that up or down, and left or right, have been held in a menu. */
static Sint32 UpDownAutoRepeatTimer = 0;
Sint32 LeftRightAutoRepeatTimer = 0;

/** Pictures of the pad's buttons, drawn beside the prompts. */
SAnimFrame *ButtonsAnim = 0;

/**
 * The menus with yes and no, at the end of the level, and after a replay: of the
 * run just played, of one loaded from a card, and of a competition's heat.
 */
CMenu *pYesNoMenu = 0;
CMenu *pESMenu = 0;
CMenu *pVSMenu = 0;
CMenu *pVS2Menu = 0;
CMenu *pVS3Menu = 0;

/** The end of a heat, the next player's turn and the volumes. */
CMenu *pEHMenu = 0;
CMenu *pERMMenu = 0;
CMenu *pSoundMenu = 0;

/**
 * Moves the eight lines of the statistics screen off screen ready to slide in.
 *
 * StatsLeft starts left of the screen and StatsRight right of it, each line
 * one frame's slide further out than the one below it, so the lines arrive in turn.
 */
static void InitStatsSwisch(void)
{
    for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
    {
        StatsLeft[i] = -100 - (4 - i) * SLIDE_SPEED;
        StatsRight[i] = (4 - i) * SLIDE_SPEED + SCREENWIDTH + 100;
    }
}

/**
 * Creates a front-end menu and initializes each entry's color and scale
 * animation state.
 *
 * @param x horizontal text position
 * @param y initial vertical text position
 * @param Justification text justification of the entries: CENTREJUSTIFY (the
 *                      only one that draws the cursor arrows), LEFTJUSTIFY or
 *                      RIGHTJUSTIFY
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
    for (Sint32 i = 0; i < MAXMENUENTRIES; i++)
    {
        mEntry[i].HiR = GoldRed;
        mEntry[i].HiG = GoldGreen;
        mEntry[i].HiB = GoldBlue;
        mEntry[i].LowR = GrayLevel;
        mEntry[i].LowG = GrayLevel;
        mEntry[i].LowB = GrayLevel;
        mEntry[i].FadeUpCounter = EntryBrightness;
        mEntry[i].HiScale = HiScale;
        mEntry[i].LowScale = LowScale;
    }
    SetLine(0);
}

/** Deletes the menu. The texts of its entries belong to the caller and stay. */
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
    mY = (SCREENHEIGHT - menuheight) / 2;
}

/**
 * Selects a menu line and resets every entry's current and target scale.
 *
 * @param Line selected entry index
 */
void CMenu::SetLine(Uint8 Line)
{
    mLine = Line;
    for (Sint32 i = 0; i < MAXMENUENTRIES; i++)
    {
        mEntry[i].TargetScale = i == mLine ? mEntry[i].HiScale : mEntry[i].LowScale;
        mEntry[i].CurrentScale = mEntry[i].TargetScale;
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
    for (Sint32 i = 0; i < mNumLines; i++)
    {
        if (Utils_CompareStrings(pString, mEntry[i].pString, CompareWholeString) != 0)
        {
            return i;
        }
    }
    return 0;
}

/**
 * Appends a visible, enabled menu entry.
 *
 * @param pString text displayed for the new entry
 */
void CMenu::AddEntry(const char *pString)
{
    mEntry[mNumLines].pString = pString;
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
    return Utils_CompareStrings(pString, mEntry[mLine].pString, CompareWholeString);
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
                    Mess_SetRGB(mEntry[i].HiR, mEntry[i].HiG, mEntry[i].HiB, 0);
                    mEntry[i].FadeUpCounter = 0;
                }
                else
                {
                    if (mEntry[i].Enabled != 0)
                        mEntry[i].FadeUpCounter = EntryBrightness;
                    else
                        mEntry[i].FadeUpCounter = EntryBrightness / 2;
                    Mess_SetRGB(
                        (mEntry[i].LowR * mEntry[i].FadeUpCounter) >> 7, (mEntry[i].LowG * mEntry[i].FadeUpCounter) >> 7, (mEntry[i].LowB * mEntry[i].FadeUpCounter) >> 7, 0);

                    mEntry[i].FadeUpCounter += 60;
                    if (mEntry[i].FadeUpCounter > EntryBrightness) mEntry[i].FadeUpCounter = EntryBrightness;
                }

                if (mEntry[i].CurrentScale > mEntry[i].LowScale)
                    Mess_SetSort(0);
                else
                    Mess_SetSort(1);
                Sint32 length = Mess_DrawText(mX, y, mEntry[i].pString, 0);
                if (mHasCursor != 0 && i == mCursorLine && mJustification == CENTREJUSTIFY)
                {
                    Sint32 off = length * mEntry[i].CurrentScale / 512 + mEntry[i].CurrentScale * 14 / 256;

                    POLY_F3 *leftpoly = (POLY_F3 *)pPoly;
                    POLY_F3 *rightpoly = leftpoly + 1;
                    Uint8 *newppoly = (Uint8 *)(rightpoly + 1);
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
        if (mLine >= mNumLines) mLine = 0;
        mEntry[mLine].TargetScale = mEntry[mLine].HiScale;
        mEntry[mLine].CurrentScale = mEntry[mLine].LowScale;
    }

    if (Pad[0].Up.Pressed != 0 || Pad[0].Down.Pressed != 0 || Pad[1].Up.Pressed != 0 || Pad[1].Down.Pressed != 0)
    {
        if (UpDownAutoRepeatTimer == 0 || (UpDownAutoRepeatTimer > AUTOREPEATPAUSE && (UpDownAutoRepeatTimer & (AUTOREPEATRATE - 1)) == 0))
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
                SFX_PlayX(SFX_MENUCHANGEFOCUS, NormalSoundVolume, 0);
            }

            if (Pad[0].Down.Pressed != 0 || Pad[1].Down.Pressed != 0)
            {
                mEntry[mLine].TargetScale = mEntry[mLine].LowScale;
                do
                {
                    mLine++;
                    if (mLine >= mNumLines) mLine = 0;
                } while (mEntry[mLine].Visible == 0 || mEntry[mLine].Enabled == 0);
                mEntry[mLine].TargetScale = mEntry[mLine].HiScale;
                SFX_PlayX(SFX_MENUCHANGEFOCUS, NormalSoundVolume, 0);
            }
        }
        UpDownAutoRepeatTimer++;
    }
    else
    {
        UpDownAutoRepeatTimer = 0;
    }

    for (Sint32 i = 0; i < mNumLines; i++)
    {
        if (mEntry[i].CurrentScale < mEntry[i].TargetScale)
        {
            mEntry[i].CurrentScale += MENUSCALEGROWRATE;
            if (mEntry[i].CurrentScale > mEntry[i].TargetScale)
            {
                mEntry[i].CurrentScale = mEntry[i].TargetScale;
            }
        }
        if (mEntry[i].CurrentScale > mEntry[i].TargetScale)
        {
            mEntry[i].CurrentScale -= MENUSCALEGROWRATE;
            if (mEntry[i].CurrentScale < mEntry[i].TargetScale)
            {
                mEntry[i].CurrentScale = mEntry[i].TargetScale;
            }
        }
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
    RECT screen = {0, 0, SCREENWIDTH, 511};
    ClearImage(&screen, 0, 0, 0);
    DrawSync(0);
    screen.y = 511;
    screen.h = 1;
    ClearImage(&screen, 0, 0, 0);
    DrawSync(0);
}

/** The pause menu and the list of restarts, while they are open. */
static CMenu *pPausedMenu = 0;
static CMenu *pRestartsMenu = 0;

/**
 * Sets up the front end for a level: builds the yes/no, end-of-level, three
 * replay, end-of-heat, next-player and sound-level menus.
 *
 * The end-of-level menu offers what the kind of game allows: only the career, outside
 * its competitions, has goals and a place to spend cash, and a park of the player's own leads back
 * to the park editor instead of to the choice of levels. The sound menu shows the
 * sound effect and music volumes on a 0-10 scale.
 */
void Front_Init(void)
{
    pYesNoMenu = new CMenu;
    pYesNoMenu->AddEntry(GameText.pYes);
    pYesNoMenu->AddEntry(GameText.pNo);

    pESMenu = new CMenu;
    pESMenu->AddEntry(GameText.pUpdateSaveFile);
    pESMenu->AddEntry(Competition_InCompetition() ? GameText.pRestart : GameText.pRetry);
    pESMenu->AddEntry(GameText.pLevelGoals);
    pESMenu->AddEntry(GameText.pSelectLevel);
    pESMenu->AddEntry(GameText.pBackToEditor);
    pESMenu->AddEntry(GameText.pSpendSomeCash);
    pESMenu->AddEntry(GameText.pWatchReplay);
    pESMenu->AddEntry(GameText.pSaveCareer);
    pESMenu->AddEntry(GameText.pQuit);
    if (GGame != GAME_CAREER)
    {
        pESMenu->EntryOff(GameText.pSaveCareer);
    }
    if (GGame != GAME_CAREER || Competition_InCompetition())
    {
        pESMenu->EntryOff(GameText.pSpendSomeCash);
        pESMenu->EntryOff(GameText.pLevelGoals);
    }
    if (GGame != GAME_SINGLE)
    {
        pESMenu->EntryOff(GameText.pUpdateSaveFile);
    }
    if ((GGame == GAME_PRACTICE) || (GGame == GAME_HORSE))
    {
        pESMenu->EntryOff(GameText.pWatchReplay);
    }
    if (GEditedPark)
    {
        pESMenu->EntryOff(GameText.pSelectLevel);
        pESMenu->EntryOff(GameText.pQuit);
    }
    else
    {
        pESMenu->EntryOff(GameText.pBackToEditor);
    }
    pESMenu->CentreY();
    pESMenu->SetLine(pESMenu->FindEntry(Competition_InCompetition() ? GameText.pRestart : GameText.pRetry));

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
    soundVol = (GCareer.Options.SFXVolume + 1) * MenuVolumeSteps / MaxSavedVolume;
    sprintf(soundBuf, GameText.pSFXLevel, soundVol);
    pSoundMenu->AddEntry(soundBuf);
    musicVol = (GCareer.Options.MusicVolume + 1) * MenuVolumeSteps / MaxSavedVolume;
    sprintf(musicBuf, GameText.pMusicLevel, musicVol);
    pSoundMenu->AddEntry(musicBuf);
    pSoundMenu->AddEntry(GameText.pSkipTrack);
    pSoundMenu->AddEntry(GameText.pBackToMainMenu);
    pSoundMenu->CentreY();
    GCompoSounded = 0;
}

/** Deletes a menu, if there is one, and forgets it. */
static void DeleteMenu(CMenu *&pMenu)
{
    if (pMenu != 0)
    {
        delete pMenu;
        pMenu = 0;
    }
}

/** Deletes the menus made by Front_Init. */
void Front_Cleanup(void)
{
    DeleteMenu(pYesNoMenu);
    DeleteMenu(pESMenu);
    DeleteMenu(pVSMenu);
    DeleteMenu(pVS2Menu);
    DeleteMenu(pVS3Menu);
    DeleteMenu(pEHMenu);
    DeleteMenu(pERMMenu);
    DeleteMenu(pSoundMenu);
}

/** Draws the pause picture. */
void PrintPaused(void)
{
    OT_entry = 1;
    pPausedSprite->draw(256, 40, 0);
}

/** Scale of the prompts at the bottom of the screen. */
enum { PromptTextScale = 192 };

/**
 * Draws the "to go back" prompt at the bottom left of the screen, with the
 * back-button icon beside it.
 */
void Front_PrintGoBack(void)
{
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_SetScale(PromptTextScale);
    Mess_SetRGB(150, 100, 25, 0);
    Mess_DrawText(92, 214, GameText.pToGoBack, 0);
    Mess_SetTextJustify(CENTREJUSTIFY);
    POLY_FT4 *pAPoly = Panel_DrawTexturedPoly(ButtonsAnim + BackButton);
    if (pAPoly != 0)
    {
        Panel_SetStretchedScreenCoords(64, 211, pAPoly, ButtonsAnim + BackButton);
    }
}

/**
 * Draws the "to select" prompt at the bottom right of the screen, with the
 * select-button icon beside it.
 */
void Front_PrintSelect(void)
{
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_SetScale(PromptTextScale);
    Mess_SetRGB(150, 100, 25, 0);
    Mess_DrawText(348, 214, GameText.pToSelect, 0);
    Mess_SetTextJustify(CENTREJUSTIFY);
    POLY_FT4 *pAPoly = Panel_DrawTexturedPoly(ButtonsAnim + SelectButton);
    if (pAPoly != 0)
    {
        Panel_SetStretchedScreenCoords(320, 211, pAPoly, ButtonsAnim + SelectButton);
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
 * Draws a prompt at the bottom center of the screen with the select-button
 * icon to its left.
 *
 * @param Text prompt text to draw
 */
void Front_PrintCentredPrompt(const char *Text)
{
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_SetScale(PromptTextScale);
    Mess_SetRGB(150, 100, 25, 0);
    Mess_DrawText(227, 222, Text, 0);
    POLY_FT4 *pAPoly = Panel_DrawTexturedPoly(ButtonsAnim + SelectButton);
    if (pAPoly != 0)
    {
        Panel_SetStretchedScreenCoords(192, 219, pAPoly, ButtonsAnim + SelectButton);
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
 * @param r  Red level of the text color (0-255).
 * @param g  Green level of the text color.
 * @param b  Blue level of the text color.
 * @param Win number of graffiti wins
 * @param Lose number of graffiti losses
 * @param Streak current win streak
 * @param High highest tag count
 * @return Nothing is returned, and no caller uses the result.
 */
Sint32 Graffiti_Stats(CBruce *pSkater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 Win, Sint32 Lose, Sint32 Streak, Sint32 High)
{
    char N[10];
    Mess_SetRGB(r, g, b, 0);
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_DrawText(x + 20, y, "TAGS", 0);
    Mess_DrawText(x + 20, y + 17, "STEALS", 0);
    Mess_DrawText(x + 20, y + 51, "HIGH", 0);
    Mess_DrawText(x + 20, y + 68, "WINS", 0);
    Mess_DrawText(x + 20, y + 85, "LOSSES", 0);
    Mess_DrawText(x + 20, y + 102, "STREAK", 0);
    Mess_SetTextJustify(RIGHTJUSTIFY);
    sprintf(N, "%d", pSkater->mTags);
    Mess_DrawText(x + 136, y, N, 0);
    sprintf(N, "%d", pSkater->mSteals);
    Mess_DrawText(x + 136, y + 17, N, 0);
    sprintf(N, "%d", High);
    Mess_DrawText(x + 136, y + 51, N, 0);
    sprintf(N, "%d", Win);
    Mess_DrawText(x + 136, y + 68, N, 0);
    sprintf(N, "%d", Lose);
    Mess_DrawText(x + 136, y + 85, N, 0);
    sprintf(N, "%d", Streak);
    Mess_DrawText(x + 136, y + 102, N, 0);
}

/**
 * Draws the front-end screen selected by Status over the paused game.
 *
 * Covers the quit and pad-unplugged screens, the statistics, high-score and HORSE
 * screens, the end-of-level, replay, save and sound-level menus, and hands the
 * competition screens to their Competition_ display functions.  A flat black panel
 * is drawn when Cheat_GameInfo is on.
 */
void Front_Display(void)
{
    CBruce *pMan;
    // Texts of the statistics screen. Nothing uses Tapes and Bails.
    static char Score1[20];
    static char Score2[20];
    static char Tapes[5];
    static char Tricks[8];
    static char Bails[8];
    static char BestCombo[40];
    Sint32 Line;

    if (Cheat_GameInfo != 0)
    {
        Panel_DrawFlatShadedPoly(19, 190, 194, 42, 0, 0, 0, 0);
    }
    Mess_SetTextJustify(CENTREJUSTIFY);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);

    switch (Status)
    {
    case STATUS_REALLYQUIT:
        PrintPaused();
        Front_PrintGoBackSelect();
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 95, GameText.pReallyQuit, 0);
        pYesNoMenu->mY = 135;
        pYesNoMenu->Display();
        break;
    case STATUS_PADUNPLUGGED:
        PrintPaused();
        Mess_SetRGB(180, 10, 10, 0);
        if (((TTime / 10) & 1) != 0)
        {
            Mess_DrawText(256, 184, GameText.pPleaseReinsertController, 0);
        }
        break;
    case STATUS_ENDLEVELFADESCREEN:
    case STATUS_DOSAVEFADESCREEN:
    case STATUS_NOSAVEFADESCREEN: break;

    case STATUS_QUITSAVE:
    case STATUS_MEDALSAVE:
    case STATUS_TAPESAVE:
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 80, GameText.pSaveCareerQM, 0);
        pYesNoMenu->mY = 130;
        pYesNoMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    case STATUS_REALLYMAINMENU:
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 80, GameText.pAreYouSure, 0);
        pYesNoMenu->mY = 130;
        pYesNoMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    case STATUS_ENDINGSCREEN:
        if ((!GRollCredits) && (Front_OnTime >= MenuDelay))
        {
            pESMenu->Display();
            Front_PrintCentredPrompt(GameText.pToSelect);
        }
        break;
    case STATUS_VIDEOSCREEN:
        if (Front_OnTime >= MenuDelay)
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
        if (Front_OnTime >= MenuDelay)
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
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        Mess_DrawText(256, 80, GameText.pHorsePlayTo, 0);
        horseBuf[1] = '\0';
        for (Sint32 i = 0; i < MAX_HORSE_LETTERS; i++)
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
                Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                Mess_SetScale(SizeUp * 6 + ZOOM_FULLSIZE_SCALE);
            }
            else
            {
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            }
            if (termFound == 0)
            {
                Mess_DrawText(i * 20 + 156, 120, horseBuf, 0);
            }
            horseBuf[0] = '_';
            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            Mess_DrawText(i * 20 + 156, 130, horseBuf, 0);
        }
        Front_PrintCentredPrompt(GameText.pToAccept);
        break;
    }
    case STATUS_STARTHORSE:
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        if (GHorsePlayer == 0)
        {
            Mess_SetRGB(80, 80, 128, 0);
        }
        else
        {
            Mess_SetRGB(128, 80, 80, 0);
        }
        if (GHorseMode == HORSE_SET)
        {
            if (GHorsePlayer == 0)
            {
                Mess_DrawText(256, 120, "PLAYER 1 SET SCORE", 0);
            }
            else
            {
                Mess_DrawText(256, 120, "PLAYER 2 SET SCORE", 0);
            }
        }
        else
        {
            char Score[10];
            if (GHorsePlayer == 0)
            {
                Mess_DrawText(256, 120, "PLAYER 1 MATCH", 0);
            }
            else
            {
                Mess_DrawText(256, 120, "PLAYER 2 MATCH", 0);
            }
            sprintf(Score, "%d", GHorseScore);
            Mess_DrawText(256, 140, Score, 0);
        }

        Horse_DisplayWords(GHorseLetters);
        Front_PrintCentredPrompt(GameText.pContinue);
        break;
    case STATUS_LOADSUCCESS:
    case STATUS_LOADFAILED: break;
    case STATUS_HIGHSCORE:
        static char highScoreBuf[64];
        Sint32 Level;
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);

        Level = GEditedPark ? CUSTOMLEVEL : GLevel;

        sprintf(highScoreBuf, GameText.pHighScores, Levels[Level].pLevelName);
        Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
        Mess_DrawText(256, 40, highScoreBuf, 0);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);

        for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
        {
            StatsLeft[i] += SLIDE_SPEED;
            if (StatsLeft[i] > HIGH_SCORE_LEFT)
            {
                StatsLeft[i] = HIGH_SCORE_LEFT;
            }

            StatsRight[i] -= SLIDE_SPEED;
            if (StatsRight[i] < HIGH_SCORE_RIGHT)
            {
                StatsRight[i] = HIGH_SCORE_RIGHT;
            }

            if (i == GHighScoreLineIndex)
            {
                Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            }
            else
            {
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            }

            if (SizeUp > 0)
            {
                SizeUp--;
            }

            highScoreBuf[0] = GCareer.HighScore[Level][i].Name[0];
            highScoreBuf[1] = 0;
            Mess_SetTextJustify(CENTREJUSTIFY);
            if ((i == GHighScoreLineIndex) && (GHighScoreInitialCursorPos == 0))
            {
                Mess_SetScale(SizeUp * 6 + ZOOM_FULLSIZE_SCALE);
            }
            else
            {
                Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            }
            Mess_DrawText(StatsLeft[i] - 80, (i + 1) * 19 + 40, highScoreBuf, 0);

            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            highScoreBuf[0] = GCareer.HighScore[Level][i].Name[1];
            Mess_SetTextJustify(CENTREJUSTIFY);
            if ((i == GHighScoreLineIndex) && (GHighScoreInitialCursorPos == 1))
            {
                Mess_SetScale(SizeUp * 6 + ZOOM_FULLSIZE_SCALE);
            }
            else
            {
                Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            }
            Mess_DrawText(StatsLeft[i] - 60, (i + 1) * 19 + 40, highScoreBuf, 0);

            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            highScoreBuf[0] = GCareer.HighScore[Level][i].Name[2];
            Mess_SetTextJustify(CENTREJUSTIFY);
            if ((i == GHighScoreLineIndex) && (GHighScoreInitialCursorPos == InitialCount - 1))
            {
                Mess_SetScale(SizeUp * 6 + ZOOM_FULLSIZE_SCALE);
            }
            else
            {
                Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            }
            Mess_DrawText(StatsLeft[i] - 40, (i + 1) * 19 + 40, highScoreBuf, 0);

            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            if ((i == GHighScoreLineIndex) && (((TTime / 10) & 1) != 0))
            {
                sprintf(highScoreBuf, "_");
                Mess_SetTextJustify(CENTREJUSTIFY);
                Mess_DrawText(StatsLeft[i] - 80 + GHighScoreInitialCursorPos * 20, (i + 1) * 19 + 48, highScoreBuf, 0);
            }

            sprintf(highScoreBuf, "%s", Stats[GCareer.HighScore[Level][i].Skater].Name);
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

            Mess_SetTextJustify(LEFTJUSTIFY);
            Mess_DrawText(StatsLeft[i], (i + 1) * 19 + 40, highScoreBuf, 0);

            sprintf(highScoreBuf, "%d", GCareer.HighScore[Level][i].Score);
            for (Sint32 j = strlen(highScoreBuf) - 1; j >= 0; j--)
            {
                char temp[2];
                temp[0] = highScoreBuf[j];
                temp[1] = '\0';
                Mess_SetTextJustify(CENTREJUSTIFY);
                Mess_DrawText(StatsRight[i] - (strlen(highScoreBuf) - 1 - j) * 18, (i + 1) * 19 + 40, temp, 0);
            }
        }

        Front_PrintCentredPrompt(GameText.pToAccept);
        break;
    case STATUS_STATS:
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        if (GNumberOfPlayers == 1)
        {
            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            Mess_DrawText(256, 40, GameText.pStatistics, 0);
        }
        else
        {
            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            if (GGame == GAME_HORSE)
            {
                Mess_DrawText(256, 40, "TIME IS UP!", 0);
            }
            else
            {
                Mess_DrawText(256, 40, "GAME OVER", 0);
            }
        }

        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);

        if (GNumberOfPlayers == 1)
        {
            Sint32 Level;
            Mess_SetTextJustify(LEFTJUSTIFY);
            for (Sint32 i = 0; i < 5; i++)
            {
                StatsLeft[i] += SLIDE_SPEED;
                if (StatsLeft[i] > STATS_LEFT)
                {
                    StatsLeft[i] = STATS_LEFT;
                }
            }

            Level = GEditedPark ? CUSTOMLEVEL : GLevel;

            Mess_DrawText(StatsLeft[0], 60, GameText.pTotalScore, 0);
            Mess_DrawText(StatsLeft[1], 78, GameText.pHighScore, 0);
            Mess_DrawText(StatsLeft[3], 96, GameText.pTricksLanded, 0);

            Mess_SetTextJustify(CENTREJUSTIFY);
            pMan = SKATER_FIRST;
            Mess_SetTextJustify(RIGHTJUSTIFY);
            for (Sint32 i = 0; i < 5; i++)
            {
                StatsRight[i] -= SLIDE_SPEED;
                if (StatsRight[i] < STATS_RIGHT)
                {
                    StatsRight[i] = STATS_RIGHT;
                }
            }

            sprintf(Score1, "%d", pMan->mPanelData.mTotalScore);
            Mess_DrawText(StatsRight[0], 60, Score1, 0);

            sprintf(Score2, "%d", GCareer.HighScore[Level][0].Score);
            Mess_DrawText(StatsRight[1], 78, Score2, 0);

            sprintf(Tricks, "%ld", pMan->mPanelData.mNumTricksLanded);
            Mess_DrawText(StatsRight[3], 96, Tricks, 0);

            // The best combo has a title and, below it, up to five lines with its tricks,
            // or a single word when there was no combo.
            Sint32 Line = 1;
            if (StatsLeft[0] == STATS_LEFT)
            {
                Mess_SetTextJustify(CENTREJUSTIFY);
                if (pMan->mPanelData.mBestComboScore == 0)
                {
                    Mess_SetScale(220);
                    Mess_DrawText(256, 115, GameText.pBestCombo, 0);
                    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
                    Mess_DrawText(256, 115 + Line * 25, GameText.pNone, 0);
                }
                else
                {
                    if (pMan->mPanelData.mNumTricksInCombo == 1)
                    {
                        sprintf(BestCombo, GameText.pBestComboNTrickNPoints, pMan->mPanelData.mNumTricksInCombo, pMan->mPanelData.mBestComboScore);
                    }
                    else
                    {
                        sprintf(BestCombo, GameText.pBestComboNTricksNPoints, pMan->mPanelData.mNumTricksInCombo, pMan->mPanelData.mBestComboScore);
                    }

                    Mess_SetScale(220);
                    Mess_DrawText(256, 115, BestCombo, 0);
                    Mess_SetScale(188);
                    for (Sint32 i = 0; i < CPanelData::TrickLines; i++)
                        Mess_DrawText(256, 138 + i * 14, pMan->mPanelData.mBestComboName[i], 0);
                }
            }
        }
        else
        {
            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            Sint32 s1 = GSkater[0]->mPanelData.mTotalScore;
            Sint32 s2 = GSkater[1] != 0 ? GSkater[1]->mPanelData.mTotalScore : 0;

            switch (GGame)
            {
                char Score[40];

            case GAME_GRAFFITI:
                if (GSkater[1]->mTags == GSkater[0]->mTags)
                {
                    Mess_DrawText(256, 64, "TIE", 0);
                }
                else if (GSkater[0]->mTags < GSkater[1]->mTags)
                {
                    Mess_DrawText(256, 64, "PLAYER TWO WINS", 0);
                }
                else
                {
                    Mess_DrawText(256, 64, "PLAYER ONE WINS", 0);
                }
                Mess_SetScale(224);
                Graffiti_Stats(GSkater[0], 30, 86, 32, 32, 128, GWins1, GLosses1, GStreak1, GHighTags1);
                Graffiti_Stats(GSkater[1], 286, 86, 128, 32, 32, GWins2, GLosses2, GStreak2, GHighTags2);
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

                if (GHorseMode == HORSE_SET)
                {
                    GHorseScore = GSkater[0]->mPanelData.mLandedTotal;
                    if (GHorseScore)
                    {
                        sprintf(Score, "SCORE SET AT %d", GHorseScore);
                        Mess_DrawText(256, Line * 24 + 80, Score, 0);
                        NextHorseMode ^= HORSE_MATCH;
                        NextHorsePlayer ^= 1;
                    }
                    else
                    {
                        Mess_DrawText(256, Line * 24 + 80, "NO SCORE   SWITCH", 0);
                        NextHorsePlayer ^= 1;
                    }
                }
                else
                {
                    sprintf(Score, "GOING FOR %d", GHorseScore);
                    Mess_DrawText(256, Line++ * 24 + 80, Score, 0);

                    sprintf(Score, "YOU SCORED %d", GSkater[0]->mPanelData.mLandedTotal);
                    Mess_DrawText(256, Line++ * 24 + 80, Score, 0);

                    if (GSkater[0]->mPanelData.mLandedTotal == GHorseScore)
                    {
                        Mess_DrawText(256, Line * 24 + 80, "PUSH", 0);
                        NextHorsePlayer ^= 1;
                    }
                    else if (GSkater[0]->mPanelData.mLandedTotal < GHorseScore)
                    {
                        NextHorseLetters[GHorsePlayer]++;
                        if (NextHorseLetters[GHorsePlayer] == GCareer.Options.HorseLen)
                        {
                            char YouAre[40];
                            if (GCareer.Options.HorseWord[0] == 'A' || GCareer.Options.HorseWord[0] == 'E' || GCareer.Options.HorseWord[0] == 'I' ||
                                GCareer.Options.HorseWord[0] == 'O' || GCareer.Options.HorseWord[0] == 'U')
                            {
                                sprintf(YouAre, "YOU ARE AN");
                            }
                            else
                            {
                                sprintf(YouAre, "YOU ARE A");
                            }

                            if (GHorseContinue == 0)
                            {
                                GHorseScale += 32;
                                if (GHorseScale > HORSE_WORD_SCALE)
                                {
                                    Mess_SetRGB(255, 48, 48, 0);
                                    GHorseScale = HORSE_WORD_SCALE;
                                }

                                Mess_SetScale(GHorseScale);
                                Mess_DrawText(256, 152, YouAre, 0);

                                Mess_SetScale(GHorseScale <= HORSE_WORD_SCALE ? GHorseScale : HORSE_WORD_SCALE);
                                Mess_DrawText(256, 188, GCareer.Options.HorseWord, 0);
                                GHorseWaitTime = HORSE_WAIT_TIME;
                                Front_PrintCentredPrompt(GameText.pContinue);
                            }
                            else
                            {
                                if (GHorseSounded == 0)
                                {
                                    SFX_PlayX(SND_GLASS1, NormalSoundVolume, 0);
                                    GHorseSounded = 1;
                                }

                                GHorseFallingText.update();
                                GHorseFallingText.bind(&GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.Scale = 2 * ONE;
                                GSkater[0]->mPanelData.mTrickFont.draw(256, 152, YouAre, 0);
                                if (GHorseFallingText.handleComplete() == 0)
                                {
                                    GHorseWaitTime = HORSE_WAIT_TIME;
                                }
                                GHorseFallingText.unbind(&GSkater[0]->mPanelData.mTrickFont);

                                GHorseFallingText.bind(&GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.draw(256, 188, GCareer.Options.HorseWord, 0);
                                GHorseFallingText.unbind(&GSkater[0]->mPanelData.mTrickFont);
                            }
                            NextHorseMode = HORSE_OVER;
                        }
                        else
                        {
                            char buf[32];
                            buf[0] = GCareer.Options.HorseWord[NextHorseLetters[GHorsePlayer] - 1];
                            buf[1] = '\0';

                            if (GHorseScale < HORSE_WORD_SCALE)
                            {
                                GHorseScale += 32;
                                if (GHorseScale > HORSE_WORD_SCALE)
                                {
                                    GHorseScale = HORSE_WORD_SCALE;
                                }

                                Mess_SetScale(GHorseScale <= ZOOM_OVERSIZE_SCALE ? GHorseScale : ZOOM_OVERSIZE_SCALE);
                                Mess_DrawText(256, 152, GameText.pYouGetTheLetter, 0);

                                Mess_SetScale(GHorseScale <= HORSE_WORD_SCALE ? GHorseScale : HORSE_WORD_SCALE);
                                Mess_DrawText(256, 188, buf, 0);
                                GHorseWaitTime = HORSE_WAIT_TIME;
                            }
                            else
                            {
                                if (GHorseSounded == 0)
                                {
                                    SFX_PlayX(SND_GLASS1, NormalSoundVolume, 0);
                                    GHorseSounded = 1;
                                }

                                GHorseFallingText.update();
                                GSkater[0]->mPanelData.mTrickFont.Scale = 3 * ONE / 2;
                                GHorseFallingText.bind(&GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.draw(256, 152, GameText.pYouGetTheLetter, 0);
                                if (GHorseFallingText.handleComplete() == 0)
                                {
                                    GHorseWaitTime = HORSE_WAIT_TIME;
                                }
                                GHorseFallingText.unbind(&GSkater[0]->mPanelData.mTrickFont);

                                GSkater[0]->mPanelData.mTrickFont.Scale = 2 * ONE;
                                GHorseFallingText.bind(&GSkater[0]->mPanelData.mTrickFont);
                                GSkater[0]->mPanelData.mTrickFont.draw(256, 188, buf, 0);
                                GHorseFallingText.unbind(&GSkater[0]->mPanelData.mTrickFont);
                            }

                            NextHorseRestart++;
                            if (NextHorseRestart == NumHorseRestarts)
                            {
                                NextHorseRestart = 0;
                            }
                            NextHorsePlayer ^= 1;
                            NextHorseMode ^= HORSE_MATCH;
                        }
                    }
                    else
                    {
                        Mess_DrawText(256, Line * 24 + 80, "SWITCH", 0);
                        NextHorseScore = GSkater[0]->mPanelData.mLandedTotal;
                        NextHorsePlayer ^= 1;
                    }
                }

                Horse_DisplayWords(NextHorseLetters);
                break;
            case GAME_TRICK:
            default:
                sprintf(Score1, "PLAYER ONE %d", s1);
                sprintf(Score2, "PLAYER TWO %d", s2);
                Mess_DrawText(256, 75, Score1, 0);
                Mess_DrawText(256, 99, Score2, 0);

                if (s1 > s2)
                {
                    Mess_DrawText(256, 123, "PLAYER ONE WINS", 0);
                }
                else if (s2 > s1)
                {
                    Mess_DrawText(256, 123, "PLAYER TWO WINS", 0);
                }
                else
                {
                    Mess_DrawText(256, 123, "DRAW", 0);
                }
                break;
            }
        }

        if ((GGame != GAME_HORSE) && (Front_OnTime >= MenuDelay))
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }
        break;
    case STATUS_SAVEGAME:
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 103, GameText.pSave, 0);
        pYesNoMenu->mY = 143;
        pYesNoMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    case STATUS_ENDROUNDMENU:
        if (Front_OnTime >= MenuDelay)
        {
            pERMMenu->Display();
            Front_PrintCentredPrompt(GameText.pToSelect);
        }
        break;
    case STATUS_ENDHEATMENU:
        if (Front_OnTime >= MenuDelay)
        {
            pEHMenu->Display();
            Front_PrintCentredPrompt(GameText.pToSelect);
        }
        break;
    case STATUS_ENDHEATVIDEOMENU:
        if (Front_OnTime >= MenuDelay)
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
    case STATUS_ENDGAME: Competition_EndGameDisplay(); break;
    case STATUS_ENDHEATWINLOSE:
        if (Spool_Busy()) break;
        // Falls through once the pictures are there.
    case STATUS_MPC_WINNER: Competition_WinLoseDisplay(); break;
    case STATUS_ENDHEATLADDER:
    case STATUS_MPC_LADDER:
    case STATUS_MPC_LADDERFINAL: Competition_LadderDisplay(); break;
    case STATUS_ENDHEATREPLAY:
    case STATUS_MPC_JUDGES: Competition_JudgeDisplay(); break;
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
    case STATUS_ENDGAMECREDITS: break;
    case STATUS_SETSOUNDLEVELS:
        pSoundMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    }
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
        Start = Pad[0].Start.Triggered != 0 || Pad[1].Start.Triggered != 0;
        // Record the Start triggers; player two's is recorded only when player
        // one's is clear.
        GStart1 = Pad[0].Start.Triggered;
        if (GStart1 == 0)
        {
            GStart2 = Pad[1].Start.Triggered;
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

    Activated = Pad[0].X.Triggered != 0 || Pad[1].X.Triggered != 0 || Start != 0;
    Pad[0].X.Triggered = 0;
    Pad[1].X.Triggered = 0;
    GoBack = Pad[0].Triangle.Triggered != 0 || Pad[1].Triangle.Triggered != 0;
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
 * Pauses gameplay for a newly opened front-end screen, after the caller has set
 * Status.
 *
 * Clears both pads' triggers, puts the yes/no menu cursor on "No", removes
 * on-screen messages, stops the first pad's motors, pauses sound effects, plays a sound,
 * and restarts Front_OnTime, which holds off the new menu's display and input
 * for its first frames.
 */
static void CommonSwitchOnMenuCode(void)
{
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    GamePaused = 1;
    pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
    Mess_DeleteAll();
    Pad_ActuatorOff(0, SmallMotor);
    Pad_ActuatorOff(0, LargeMotor);
    SFX_Pause();
    SFX_PlayX(SFX_GOBACK, NormalSoundVolume / 2, 0);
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
    JudgeTimer = 0;
    LadderTimer = 0;
    WinLoseTimer = 0;

    CBruce *pSkater = SKATER_FIRST;
    CBruce *pSkater2 = SKATER_NEXT(pSkater);

    if (GVInfo1.VideoMode != VIDEO_OFF)
    {
        Video_Stop(pSkater);
    }
    if (pSkater2 != 0 && GVInfo2.VideoMode != VIDEO_OFF)
    {
        Video_Stop(pSkater2);
    }
    Front_SetStatus(STATUS_ENDHEAT);
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    GamePaused = 1;
    pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
    Mess_DeleteAll();
    Pad_ActuatorOff(0, SmallMotor);
    Pad_ActuatorOff(0, LargeMotor);
    SFX_Pause();
    SFX_PlayX(SFX_GOBACK, NormalSoundVolume / 2, 0);
}

/**
 * Opens the end-of-level screens when a run finishes.
 *
 * Always sets GState to RUN_GOING.  Unless the collected-tape or statistics
 * screen is already up, it then stops any replay recording or playback, picks the
 * first screen (the levels a medal opened, collected tapes for a single player who
 * found tapes, the ending menu in free skate, otherwise the statistics), enters the
 * score in the level's eight-place high-score table in the career (outside
 * competitions) and in a single session, prepares the falling text in HORSE, and
 * pauses the game with the statistics lines ready to slide in.
 */
void Front_SwitchOnEndLevelMenu(void)
{
    GState = RUN_GOING;

    if (Status == STATUS_GOTTAPE || Status == STATUS_STATS) return;

    CBruce *pSkater = SKATER_FIRST;
    CBruce *pSkater2 = SKATER_NEXT(pSkater);

    if (GVInfo1.VideoMode != VIDEO_OFF)
    {
        Video_Stop(pSkater);
    }
    if (pSkater2 != 0 && GVInfo2.VideoMode != VIDEO_OFF)
    {
        Video_Stop(pSkater2);
    }

    if (GSkater[0]->mSessionMedals != 0)
    {
        SFX_PlayX(SND_COLLECT70, NormalSoundVolume, 0);
        Front_SetStatus(STATUS_NEWLEVEL);
    }
    else if (GSkater[0]->mSessionTapes != 0 && GNumberOfPlayers == 1)
    {
        SFX_PlayX(SND_COLLECT70, NormalSoundVolume, 0);
        Front_SetStatus(STATUS_GOTTAPE);
    }
    else
    {
        if (GGame != GAME_PRACTICE)
        {
            Front_SetStatus(STATUS_STATS);
        }
        else
        {
            Front_SetStatus(STATUS_ENDINGSCREEN);
        }
    }

    if (((GGame == GAME_CAREER) && (Levels[GLevel].isCompetition == 0)) || GGame == GAME_SINGLE)
    {
        GHighScoreLineIndex = NoHighScoreLine;
        GHighScoreInitialCursorPos = 0;

        for (Sint32 i = 0; i < NUMHIGHSCORES; i++)
        {
            Sint32 Level = GEditedPark ? CUSTOMLEVEL : GLevel;
            if (pSkater->mPanelData.mTotalScore >= GCareer.HighScore[Level][i].Score)
            {
                for (Sint32 j = NUMHIGHSCORES - 1; j > i; j--)
                {
                    GCareer.HighScore[Level][j].Score = GCareer.HighScore[Level][j - 1].Score;
                    GCareer.HighScore[Level][j].Skater = GCareer.HighScore[Level][j - 1].Skater;
                    GCareer.HighScore[Level][j].Name = GCareer.HighScore[Level][j - 1].Name;
                }
                GCareer.HighScore[Level][i].Score = pSkater->mPanelData.mTotalScore;
                GCareer.HighScore[Level][i].Skater = GSkater[0]->mSkaterType;
                sprintf(GCareer.HighScore[Level][i].Name, GCareer.Options.LastHighScoreInitials);
                GHighScoreLineIndex = i;
                i = NUMHIGHSCORES;
            }
        }
    }

    if (GGame == GAME_HORSE)
    {
        GHorseFallingText.init();
        GHorseFallingText.SetBloodiness(0);
        GHorseScale = 0;
        GHorseWaitTime = HORSE_WAIT_TIME;
        GHorseContinue = 0;
    }

    CommonSwitchOnMenuCode();
    InitStatsSwisch();
}

/**
 * Opens the HORSE turn screen at the start of a go, pausing the game as
 * CommonSwitchOnMenuCode does.
 */
void Front_SwitchOnStartLevelMenu(void)
{
    Front_SetStatus(STATUS_STARTHORSE);
    CommonSwitchOnMenuCode();
}

/** Opens the screen on which the players spell the word of a game of HORSE. */
void Front_SwitchOnHorseName(void)
{
    Front_SetStatus(STATUS_CHANGEHORSEWORD);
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
    if (GVideoRestart.NumSkaters == 0 && Competition_InCompetition() && !Competition_IsOver())
    {
        VideoScreenMode = STATUS_ENDHEATVIDEOMENU;
    }
    else
    {
        VideoScreenMode = GVideoRestart.NumSkaters == 0 ? STATUS_VIDEOSCREEN : STATUS_VIDEOSCREEN2;
    }
    Front_SetStatus(VideoScreenMode);
    CommonSwitchOnMenuCode();
}

/**
 * In the competition at Skate Street, executes the Replay Restart restart while leaving RestartNode
 * unchanged; called before an end-of-heat replay is played.
 */
void RestartCompFrig(void)
{
    if (Levels[GLevel].isCompetition)
    {
        Sint32 t = RestartNode;
        if (GLevel == LEVEL_SKATESTREET)
        {
            Trig_SetRestart("Replay Restart");
            Trig_ExecuteRestart();
        }
        RestartNode = t;
    }
}

/** Vertical blanks in the career screens until the next line appears. */
enum { GOAL_DELAY_BETWEEN_LINES = 20 };

/** Vertical blanks for which a new line pulses, and how much it grows. */
enum { PULSE_TIME = 20, PULSE_SIZE = 40 };

/** Vertical blanks for which the cash is counted, and until all goals and the cash are shown. */
enum { MONEY_COUNTUP_TIME = 120, TOTAL_GOALS_TIME = NUMLEVELGOALS * GOAL_DELAY_BETWEEN_LINES + MONEY_COUNTUP_TIME };

/**
 * Runs one frame of the front-end screen selected by Status.
 *
 * Reads the menu buttons, quits the level when Select and Start are held for
 * SoftResetTime vblanks, and then handles the current screen: during play, opening the
 * pause menu on Start or when a pad is unplugged and the replay menu when a
 * playing replay is stopped; the pause, restart-select, quit, save,
 * end-of-level, replay, career, statistics, high-score, HORSE, end-of-heat and
 * sound-level screens; and the fades that end a level. When a screen returns
 * to play, the game is unpaused, the pause menu is destroyed and sound effects
 * resume unless the level is being quit or ended.
 */
void Front_Update(void)
{
    Sint32 SoundEffect = SFX_UNKNOWN;
    Sint32 SwitchOffPauseMode = 0;
    Sint32 Activated;
    Sint32 GoBack;
    Sint32 AnyButton;
    Sint32 Start;
    // Menu buttons are not read while L1 is held on the pause menu (cheat
    // entry) or while the memory-card menus are running.
    if (((Pad[0].LeftOne.Pressed == 0) || (Status != STATUS_PAUSEDMENU)) && (Status != STATUS_MEMCARDMENUS))
    {
        Front_GetButtons(Activated, GoBack, AnyButton, Start);
    }

    static Sint32 StartSelectPressed = 0;
    static Uint32 VblanksWhenStartSelectFirstPressed = 0;

    // Holding Select and Start on either pad quits the level; GSoftResetEnabled
    // gates only the first pad's chord.
    if (((GSoftResetEnabled != 0) && (Pad[0].Select.Pressed != 0) && (Pad[0].Start.Pressed != 0)) || ((Pad[1].Select.Pressed != 0) && (Pad[1].Start.Pressed != 0)))
    {
        if (StartSelectPressed == 0)
        {
            StartSelectPressed = 1;
            VblanksWhenStartSelectFirstPressed = Vblanks;
        }
        if ((Vblanks - VblanksWhenStartSelectFirstPressed) >= SoftResetTime)
        {
            SwitchOffPauseMode = 1;
            StartSelectPressed = 0;
            EndCode = ENDCODE_PLAYERQUIT;
            Horse_Reset();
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
        Sint32 Result = MMU_UpdateIngameScreen();
        if (Result != 0)
        {
            EPausedStatus NextStatus = MMU_FreeIngameScreen(Result);
            Front_SetStatus(NextStatus);
        }
        else
        {
            MMU_DrawIngameScreen();
        }
        break;
    }

    case STATUS_NORMAL:
    {
        CBruce *pSkater = SKATER_FIRST;
        CBruce *pSkater2 = SKATER_NEXT(pSkater);
        SVideoInfo *VInfo = &GVInfo1;
        if (VInfo->VideoMode == VIDEO_PLAYBACK && Activated != 0)
        {
            VInfo->PlaybackFrozen = 0;
            GameFrozen = 0;
            Video_Stop(pSkater);
            if (pSkater2) Video_Stop(pSkater2);
            Front_SwitchOnVideoScreen();
            break;
        }
    }
        if ((Start != 0 || Pad[0].Type == CTRL_NONE || (GNumberOfPlayers == 2 && Pad[1].Type == CTRL_NONE)) && (DemoTimer == 0) && (GState != RUN_ENDING))
        {
            GamePaused = 1;
            GSkater[0]->mJumpInhibit = XFrames;
            if (GSkater[1] != 0)
            {
                GSkater[1]->mJumpInhibit = XFrames;
            }
            GSkater[0]->mRailInhibit = XFrames;
            if (GSkater[1] != 0)
            {
                GSkater[1]->mRailInhibit = XFrames;
            }
            Mess_DeleteAll();
            Pad_ClearTriggers(Pad);
            Pad_ClearTriggers(&Pad[1]);
            WobbleAmplitude = 0;
            SFX_Pause();
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume / 2, 0);
            Pad_ActuatorOff(0, SmallMotor);
            Pad_ActuatorOff(0, LargeMotor);

            pPausedMenu = new CMenu;

            pPausedMenu->AddEntry(GameText.pContinue);
            pPausedMenu->AddEntry(Competition_InCompetition() ? GameText.pRestart : GameText.pRetry);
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

            if ((Pad[0].Type != CTRL_NONE) && ((GNumberOfPlayers == 1) || (Pad[1].Type != CTRL_NONE)))
            {
                Front_SetStatus(STATUS_PAUSEDMENU);
                // The player who pressed Start works the menu: the input of the other
                // pad is cleared, but not in HORSE.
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

            // A missing pad has its own screen, which goes on to the pause menu once
            // the pad is back.
            else
            {
                Front_SetStatus(STATUS_PADUNPLUGGED);
            }
        }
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
            WobbleAmplitude -= WOBBLE_AMPLITUDEDROP;
            WobbleT += WOBBLE_FREQ;
            if (WobbleAmplitude < 0)
            {
                WobbleAmplitude = 0;
                WobbleT = 0;
            }
        }
        pPausedMenu->mX = WobbleAmplitude * Cosine(WobbleT) / ONE + 256;
        pPausedMenu->Display();

        if (GamePaused == 0)
        {
            SwitchOffPauseMode = 1;
        }
        if ((Pad[0].Type == CTRL_NONE) || ((GNumberOfPlayers == 2) && (Pad[1].Type == CTRL_NONE)))
        {
            Front_SetStatus(STATUS_PADUNPLUGGED);
        }
        if (Pad[0].LeftOne.Pressed != 0)
        {
            if (Shell_DoCheatProcessing() != 0)
            {
                WobbleAmplitude = WOBBLE_INITIALAMPLITUDE;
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
            if (pPausedMenu->ChoiceIs(GameText.pEndRun) != 0)
            {
                SoundEffect = SFX_SELECT;
                Game_Over();
                SwitchOffPauseMode = 1;
                GState = RUN_ENDING;
                GSpin = 1;
            }
            if (pPausedMenu->ChoiceIs(GameText.pContinue) != 0)
            {
                SoundEffect = SFX_SELECT;
                SwitchOffPauseMode = 1;
            }
            if (pPausedMenu->ChoiceIs(Competition_InCompetition() ? GameText.pRestart : GameText.pRetry) != 0)
            {
                Horse_Reset();
                SwitchOffPauseMode = 1;
                EndCode = ENDCODE_TWEAKJUMP;
                Competition_Init();
            }
            if (pPausedMenu->ChoiceIs(GameText.pSkipToRestart) != 0)
            {
                SoundEffect = SFX_SELECT;
                Front_SetStatus(STATUS_SKIPTORESTART);
            }
            // The pause menu has no entry with this text.
            if (pPausedMenu->ChoiceIs(GameText.pQuit) != 0)
            {
                SoundEffect = SFX_SELECT;
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
                Front_SetStatus(STATUS_REALLYQUIT);
            }

            // The music goes on from the same place when the sound menu is left.
            if (pPausedMenu->ChoiceIs(GameText.pChangeSoundLevels) != 0)
            {
                SoundEffect = SFX_SELECT;
                Front_SetStatus(STATUS_SETSOUNDLEVELS);
                Redbook_XARemember(&Paused_SongPos);
            }

            if (pPausedMenu->ChoiceIs(GameText.pEndGame) != 0)
            {
                SoundEffect = SFX_SELECT;
                Front_OnTime = 0;
                GHorseClearInput2 = 0;
                Front_SetStatus(STATUS_ENDINGSCREEN);
            }
        }
        if (GoBack != 0)
        {
            SoundEffect = SFX_SELECT;
            SwitchOffPauseMode = 1;
        }
        SFX_PlayX(SoundEffect, NormalSoundVolume / 2, 0);
        break;

    case STATUS_SKIPTORESTART:
        if (pRestartsMenu == 0)
        {
            pRestartsMenu = new CMenu;
            pRestartsMenu->mLineSep = 18;

            // Restarts whose names start with "de_" are left out.
            for (Sint32 i = 0; i < NumCheatRestarts; i++)
            {
                char head[4];
                head[0] = CheatRestarts[i][0];
                head[1] = CheatRestarts[i][1];
                head[2] = CheatRestarts[i][2];
                head[3] = 0;
                if (Utils_CompareStrings(head, "de_", CompareWholeString) == 0)
                {
                    pRestartsMenu->AddEntry(CheatRestarts[i]);
                }
            }
            pRestartsMenu->CentreY();
        }

        pRestartsMenu->Update();
        if (Activated != 0)
        {
            Trig_SetRestart(pRestartsMenu->GetChoice());
            delete pRestartsMenu;
            SwitchOffPauseMode = 1;
            pRestartsMenu = 0;
            EndCode = ENDCODE_TWEAKJUMP;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        }
        if (GoBack != 0)
        {
            delete pRestartsMenu;
            pRestartsMenu = 0;
            Front_SetStatus(STATUS_PAUSEDMENU);
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
        }
        if (pRestartsMenu != 0)
        {
            pRestartsMenu->Display();
        }
        break;
    case STATUS_REALLYQUIT:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                SwitchOffPauseMode = 1;
                EndCode = ENDCODE_PLAYERQUIT;
                Horse_Reset();
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            }
            else
            {
                Front_SetStatus(STATUS_PAUSEDMENU);
                SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_PAUSEDMENU);
        }
        break;

    case STATUS_PADUNPLUGGED:
        if ((Pad[0].Type != CTRL_NONE) && ((GNumberOfPlayers == 1) || (Pad[1].Type != CTRL_NONE))) Front_SetStatus(STATUS_PAUSEDMENU);
        break;

    case STATUS_QUITSAVE:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                MMU_InitSaveCareerScreen(STATUS_QUITSAVE, STATUS_REALLYMAINMENU, 0);
                Front_SetStatus(STATUS_MEMCARDMENUS);
            }
            else
            {
                Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
                SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_ENDINGSCREEN);
        }
        break;

    case STATUS_REALLYMAINMENU:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            }
            else
            {
                SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
                // The single & looks at the heat outside a competition too.
                if (Competition_InCompetition() & !Competition_IsOver())
                {
                    Front_SetStatus(STATUS_ENDHEATMENU);
                    pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
                }
                else
                    Front_SetStatus(STATUS_ENDINGSCREEN);
            }
        }

        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            if (Competition_InCompetition() & !Competition_IsOver())
            {
                Front_SetStatus(STATUS_ENDHEATMENU);
                pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
            }
            else
                Front_SetStatus(STATUS_ENDINGSCREEN);
        }

        break;
    case STATUS_ENDINGSCREEN:
        if (GRollCredits)
        {
            Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
            break;
        }
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pESMenu->Update();
        if (Activated == 0) break;
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        Flash_Fade(QuickFadeFrames, 1);
        if (pESMenu->ChoiceIs(GameText.pQuit) || pESMenu->ChoiceIs(GameText.pBackToEditor))
        {
            if (Levels[GLevel].isCompetition == 0 && pESMenu->IsEntryOn(GameText.pSaveCareer) && GLoadedCareerIsSaved == 0)
            {
                Front_SetStatus(STATUS_QUITSAVE);
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
            }
            else
            {
                Front_SetStatus(STATUS_REALLYMAINMENU);
            }
        }
        else if (pESMenu->ChoiceIs(Competition_InCompetition() ? GameText.pRestart : GameText.pRetry) != 0)
        {
            SwitchOffPauseMode = 1;
            EndCode = ENDCODE_TWEAKJUMP;
            Competition_Init();
            Horse_Reset();
        }
        else if (pESMenu->ChoiceIs(GameText.pWatchReplay) != 0)
        {
            Front_SetStatus(STATUS_VIDEOSCREEN);
        }
        // Both ways of saving ask first whether to do it.
        else if (pESMenu->ChoiceIs(GameText.pSaveCareer) || pESMenu->ChoiceIs(GameText.pUpdateSaveFile))
        {
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
            Front_SetStatus(STATUS_SAVEGAME);
        }
        // The menus open with the screen in StartScreen once the level is left.
        else if (pESMenu->ChoiceIs(GameText.pSelectLevel) != 0)
        {
            StartScreen = START_LEVEL;
            Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
        }
        // This one opens the store, where stats and tricks are bought.
        else if (pESMenu->ChoiceIs(GameText.pSpendSomeCash) != 0)
        {
            StartScreen = START_EQUIPMENT;
            Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
        }
        else if (pESMenu->ChoiceIs(GameText.pLevelGoals) != 0)
        {
            StartScreen = START_GOALS;
            Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
        }
        break;

    case STATUS_VIDEOSCREEN:
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pVSMenu->Update();
        if (Activated != 0)
        {
            GVideoReplay = 0;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Flash_Fade(SlowFadeFrames, 1);
            if (pVSMenu->ChoiceIs(GameText.pExit) != 0)
            {
                Video_Cleanup();
                Front_SetStatus(STATUS_ENDINGSCREEN);
            }
            else
            {
                if (pVSMenu->ChoiceIs(GameText.pFullReplay) != 0)
                {
                    GVideoReplay = ReplayWholeRun;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVSMenu->ChoiceIs(GameText.pHighlights) != 0)
                {
                    GVideoReplay = ReplayFirstHighlight;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVSMenu->ChoiceIs(GameText.pSaveVideo) != 0)
                {
                    MMU_InitSaveVideoScreen(STATUS_VIDEOSCREEN, STATUS_ENDINGSCREEN, GNumberOfPlayers, 0);
                    Front_SetStatus(STATUS_MEMCARDMENUS);
                }
                else if (pVSMenu->ChoiceIs(GameText.pSaveVideoToDisk) != 0) // No menu has this entry.
                {
                    MMU_SaveVideoToDisk("demo.rec");
                    Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
                }
            }
        }

        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_ENDINGSCREEN);
        }
        break;

    case STATUS_VIDEOSCREEN2:
        if (DemoTimer != 0)
        {
            Video_Cleanup();
            Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
        }
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pVS2Menu->Update();
        if (Activated != 0)
        {
            GVideoReplay = 0;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Flash_Fade(SlowFadeFrames, 1);
            if (pVS2Menu->ChoiceIs(GameText.pExit) != 0)
            {
                Video_Cleanup();
                Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
            }
            else
            {
                if (pVS2Menu->ChoiceIs(GameText.pFullReplay) != 0)
                {
                    GVideoReplay = ReplayWholeRun;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else if (pVS2Menu->ChoiceIs(GameText.pHighlights) != 0)
                {
                    GVideoReplay = ReplayFirstHighlight;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Video_Cleanup();
            Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
        }
        break;

    case STATUS_ENDHEATVIDEOMENU:
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pVS3Menu->Update();
        if (Activated != 0)
        {
            GVideoReplay = 0;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Flash_Fade(SlowFadeFrames, 1);
            if (pVS3Menu->ChoiceIs(GameText.pReturnToCompetition) != 0)
            {
                Video_Cleanup();
                Front_SetStatus(STATUS_ENDHEATMENU);
                pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
            }
            // The replay as a whole. The entry for its highlights is always hidden.
            else if (pVS3Menu->ChoiceIs(GameText.pFullReplay) != 0)
            {
                GVideoReplay = ReplayWholeRun;
                SwitchOffPauseMode = 1;
                EndCode = ENDCODE_TWEAKJUMP;
                Video_SortAndMerge();
            }
            else if (pVS3Menu->ChoiceIs(GameText.pHighlights) != 0)
            {
                GVideoReplay = ReplayFirstHighlight;
                SwitchOffPauseMode = 1;
                EndCode = ENDCODE_TWEAKJUMP;
                Video_SortAndMerge();
            }
            else if (pVS3Menu->ChoiceIs(GameText.pSaveVideo) != 0)
            {
                MMU_InitSaveVideoScreen(STATUS_ENDHEATVIDEOMENU, STATUS_ENDHEATVIDEOMENU, GNumberOfPlayers, 0);
                Front_SetStatus(STATUS_MEMCARDMENUS);
            }
            else if (pVS3Menu->ChoiceIs(GameText.pSaveVideoToDisk) != 0) // No menu has this entry.
            {
                MMU_SaveVideoToDisk("demo.rec");
                Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
            }
        }

        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_ENDHEATMENU);
            pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
        }
        break;

    // The level's goals, with the cash of those reached in this run counted up
    // one after the other and the skater's career total below. The first press
    // finishes the count, the next goes on.
    case STATUS_DISPLAYGOALS:
    {
        static Uint32 Goals_Time;
        static Sint32 Goals_Mode;
        static char LevelGoals[32];
        static char GoalValues[NUMLEVELGOALS][8];
        static char CareerTotal[12];

        // A goal of this run swells as it appears, and its color pulses every twenty blanks.
        enum { GoalSwellTime = 10, GoalPulseTime = 10, GoalTextScale = 192 };

        // Frames that the screen has to be seen before it can be left.
        enum { NO_ZIP_TIME = 30 };

        if (Front_FirstTime)
        {
            Front_FirstTime = 0;
            Goals_Mode = 0;
            Pad[0].X.Triggered = 0;
            Goals_Time = Vblanks;
        }

        sprintf(LevelGoals, "%s LEVEL GOALS", Levels[GLevel].pLevelName);
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetScale(255);
        Mess_SetRGB(128, 128, 0, 0);
        Mess_DrawText(256, 25, LevelGoals, 0);

        Sint32 Earnings = Career_GetCharacterProgress(GSkater[0]->mSkaterType, GSkater[0]->mCustomSkaterID)->CareerEarnings;
        Sint32 i;
        for (i = 0; i < NUMLEVELGOALS; i++)
        {
            Sint32 Cash = Levels[GLevel].Goal[i].Value;
            Sint32 Start = i * GOAL_DELAY_BETWEEN_LINES + GOAL_DELAY_BETWEEN_LINES;
            Sint32 Time = Vblanks - Goals_Time;
            Time = Start - Time;
            if (Career_JustGot(i))
            {
                if (Time < 0)
                {
                    if (Time > -MONEY_COUNTUP_TIME)
                    {
                        Sint32 Counted = Cash * -Time / MONEY_COUNTUP_TIME;
                        Earnings -= Cash - Counted;
                        Cash = Counted;
                    }
                    Time = 0;
                }
                else
                {
                    Earnings -= Cash;
                    Cash = 0;
                }
            }

            if (Time < GOAL_DELAY_BETWEEN_LINES)
            {
                Mess_SetRGB(96, 32, 32, 0);
                Mess_SetScale(GoalTextScale);
                if (Career_Got(i))
                {
                    if (Career_JustGot(i))
                    {
                        Mess_SetScale((GoalSwellTime - Abs(GoalSwellTime - Time)) * 16 + GoalTextScale);
                        Sint32 Pulse = Vblanks % (2 * GoalPulseTime);
                        Pulse = GoalPulseTime - Abs(GoalPulseTime - Pulse);
                        Mess_SetRGB(128 - Pulse * 6, 128, 128 + Pulse * 3, 0);
                    }
                    else
                    {
                        Mess_SetRGB(64, 64, 64, 0);
                    }
                }
                Mess_SetTextJustify(LEFTJUSTIFY);
                Mess_DrawText(30, i * 15 + 45, Levels[GLevel].Goal[i].pLongDescription, 0);
                if (Career_JustGot(i))
                {
                    sprintf(GoalValues[i], "$%d", Cash);
                }
                else if (Career_Got(i))
                {
                    sprintf(GoalValues[i], "DONE");
                }
                else
                {
                    sprintf(GoalValues[i], "$%d", Cash);
                }
                Mess_SetTextJustify(RIGHTJUSTIFY);
                Mess_DrawText(482, i * 15 + 45, GoalValues[i], 0);
            }
        }

        Mess_SetRGB(128, 128, 128, 0);
        Mess_SetScale(255);
        Mess_SetTextJustify(LEFTJUSTIFY);
        Mess_DrawText(30, i * 15 + 53, "CAREER TOTAL", 0);
        sprintf(CareerTotal, "$%d", Earnings);
        Mess_SetTextJustify(RIGHTJUSTIFY);
        Mess_DrawText(482, i * 15 + 53, CareerTotal, 0);

        if (Vblanks - Goals_Time > TOTAL_GOALS_TIME)
        {
            Front_PrintCentredPrompt(GameText.pContinue);
            Goals_Time = Vblanks - (TOTAL_GOALS_TIME + 1);
        }
        else if (Activated != 0)
        {
            Activated = 0;
            Goals_Time = Vblanks - (TOTAL_GOALS_TIME + 1);
        }

        if (Front_OnTime > NO_ZIP_TIME)
        {
            if (Activated != 0)
            {
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                if (Career_StartHighestOpenLevel != Career_HighestOpenLevel())
                {
                    Front_SetStatus(STATUS_NEWLEVEL);
                    pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
                }
                else
                {
                    Front_SetStatus(STATUS_TAPESAVE);
                    pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
                }
            }
        }
        else
        {
            Front_OnTime++;
            Activated = 0;
        }
        break;
    }

    // A level that has just opened, with an offer to go there.
    case STATUS_NEWLEVEL:
    {
        static Uint32 NewLevelTime;
        static char Name[40];

        if (Front_FirstTime)
        {
            Front_FirstTime = 0;
            NewLevelTime = Vblanks;
        }

        Sint32 Level = Career_HighestOpenLevel();
        Sint32 Time = Vblanks - NewLevelTime;
        Sint32 Line = 0;
        if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
        {
            Mess_SetTextJustify(CENTREJUSTIFY);
            Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_OVERSIZE_SCALE);
            Mess_SetRGB(128, 128, 128, 0);
            Mess_DrawText(256, Line * 25 + 40, "CONGRATULATIONS", 0);
        }
        Line++;
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
        {
            Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
            Mess_DrawText(256, Line * 25 + 40, "YOU OPENED A NEW LEVEL", 0);
        }
        Line++;
        if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
        {
            sprintf(Name, "%s, %s", Levels[Level].pLevelName, Levels[Level].pCityName);
            Mess_SetRGB(128, 128, 0, 0);
            Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
            Mess_DrawText(256, Line * 25 + 40, Name, 0);
        }
        Line++;
        if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
        {
            Mess_SetRGB(128, 128, 128, 0);
            Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
            Mess_DrawText(256, Line * 25 + 40, "GO THERE NOW?", 0);
            pYesNoMenu->mY = Line * 25 + 80;
            pYesNoMenu->Update();
            pYesNoMenu->Display();
        }

        if (Time < Line * GOAL_DELAY_BETWEEN_LINES)
        {
            if (Activated != 0)
            {
                NewLevelTime = Vblanks - Line * GOAL_DELAY_BETWEEN_LINES;
            }
            Activated = 0;
        }
        else
        {
            Front_PrintCentredPrompt(GameText.pContinue);
        }

        if (Activated != 0)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            if (pYesNoMenu->ChoiceIs(GameText.pYes))
            {
                FrontEnd2_SelectedLevel = Level;
                SelectedLevel = Level;
                StartScreen = START_LEVEL;
                Front_SetStatus(STATUS_ENDLEVELFADESCREEN);
            }
            else
            {
                Front_SetStatus(STATUS_TAPESAVE);
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_DISPLAYGOALS);
        }
        break;
    }

    case STATUS_CHANGEHORSEWORD:
    {
        GHorseClearInput2 = 0;
        Sint32 UpDown = GetUpDown();
        char lastAlpha = 'Z';
        char firstAlpha = 'A';
        if ((GCareer.Options.HorseLen - 1 <= GHorseCursorPos) && (GCareer.Options.HorseLen > MIN_HORSE_LETTERS))
        {
            firstAlpha = lastAlpha = ' ';
        }
        if (UpDown == -1)
        {
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SND_COUNTDING, NormalSoundVolume, 0);
            if ((GCareer.Options.HorseWord[GHorseCursorPos] == ' ') || (GCareer.Options.HorseWord[GHorseCursorPos] == 0))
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
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SND_COUNTDING, NormalSoundVolume, 0);
            if ((GCareer.Options.HorseWord[GHorseCursorPos] == ' ') || (GCareer.Options.HorseWord[GHorseCursorPos] == 0))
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

        GCareer.Options.HorseLen = MAX_HORSE_LETTERS;
        for (Sint32 i = 0; i < MAX_HORSE_LETTERS; i++)
        {
            if ((GCareer.Options.HorseWord[i] == ' ') || (GCareer.Options.HorseWord[i] == 0))
            {
                GCareer.Options.HorseLen = i;
                break;
            }
        }

        if ((Pad[0].Left.Triggered != 0) || (Pad[1].Left.Triggered != 0))
        {
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Pad[0].Left.Triggered = 0;
            Pad[1].Left.Triggered = 0;
            GHorseCursorPos--;
            if (GHorseCursorPos < 0)
            {
                GHorseCursorPos = GCareer.Options.HorseLen;
            }
            if (GHorseCursorPos > MAX_HORSE_LETTERS - 1)
            {
                GHorseCursorPos = MAX_HORSE_LETTERS - 1;
            }
        }
        if ((Pad[0].Right.Triggered != 0) || (Pad[1].Right.Triggered != 0))
        {
            SizeUp = SIZEUPTIME;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Pad[0].Right.Triggered = 0;
            Pad[1].Right.Triggered = 0;
            GHorseCursorPos++;
            if (GCareer.Options.HorseLen < GHorseCursorPos)
            {
                GHorseCursorPos = 0;
            }
            if (GHorseCursorPos > MAX_HORSE_LETTERS - 1)
            {
                GHorseCursorPos = 0;
            }
        }
        if (Activated != 0)
        {
            for (Sint32 i = 0; i < MAX_HORSE_LETTERS; i++)
            {
                if (GCareer.Options.HorseWord[i] == ' ')
                {
                    GCareer.Options.HorseWord[i] = 0;
                    break;
                }
            }
            sprintf(GPreferences.Options.HorseWord, GCareer.Options.HorseWord);
            GPreferences.Options.HorseLen = GCareer.Options.HorseLen;

            GHorseWordChosen = 1;
            GHorseDoneStart = 0;
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        }
        break;
    }

    case STATUS_STARTHORSE:
        GHorseClearInput2 = 1;
        GSkater[0]->mJumpInhibit = XFrames;
        if (Activated != 0)
        {
            SwitchOffPauseMode = 1;
        }
        break;

    case STATUS_TAPESAVE:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Flash_Fade(SlowFadeFrames, 1);
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                MMU_InitSaveCareerScreen(STATUS_TAPESAVE, STATUS_STATS, 0);
                Front_SetStatus(STATUS_MEMCARDMENUS);
            }
            else
                Front_SetStatus(STATUS_STATS);
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_DISPLAYGOALS);
        }

        break;
    case STATUS_HIGHSCORE:
        if (Front_OnTime >= MenuDelay)
        {
            if (GHighScoreLineIndex != NoHighScoreLine)
            {
                Sint32 Level = GEditedPark ? CUSTOMLEVEL : GLevel;
                Sint32 UpDown = GetUpDown();
                if (UpDown == -1)
                {
                    SizeUp = SIZEUPTIME;
                    SFX_PlayX(SND_COUNTDING, NormalSoundVolume, 0);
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
                    SizeUp = SIZEUPTIME;
                    SFX_PlayX(SND_COUNTDING, NormalSoundVolume, 0);
                    if ((GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] == ' ') ||
                        (GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] == 0))
                    {
                        GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] = 'Z';
                    }
                    else
                    {
                        GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos]--;
                        if (GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] < 'A')
                            GCareer.HighScore[Level][GHighScoreLineIndex].Name[GHighScoreInitialCursorPos] = ' ';
                    }
                }
                if ((Pad[0].Left.Triggered != 0) || (Pad[1].Left.Triggered != 0))
                {
                    SizeUp = SIZEUPTIME;
                    SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                    Pad[0].Left.Triggered = 0;
                    Pad[1].Left.Triggered = 0;
                    GHighScoreInitialCursorPos--;
                    if (GHighScoreInitialCursorPos < 0) GHighScoreInitialCursorPos = InitialCount - 1;
                }
                if ((Pad[0].Right.Triggered != 0) || (Pad[1].Right.Triggered != 0))
                {
                    SizeUp = SIZEUPTIME;
                    SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                    Pad[0].Right.Triggered = 0;
                    Pad[1].Right.Triggered = 0;
                    GHighScoreInitialCursorPos++;
                    if (GHighScoreInitialCursorPos >= InitialCount) GHighScoreInitialCursorPos = 0;
                }
            }
            if (Activated != 0)
            {
                SFX_PlayX(SND_COLLECT56, NormalSoundVolume, 0);
                Sint32 Level = GEditedPark ? CUSTOMLEVEL : GLevel;
                sprintf(GCareer.Options.LastHighScoreInitials, GCareer.HighScore[Level][GHighScoreLineIndex].Name);
                GHighScoreLineIndex = NoHighScoreLine;
                Front_SetStatus(STATUS_ENDINGSCREEN);
            }
        }
        break;

    case STATUS_STATS:
    {
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        if (GGame == GAME_HORSE)
        {
            GHorseClearInput2 = 0;
            GHorseWaitTime--;
            if ((GHorseWaitTime < 1) && (NextHorseMode != HORSE_OVER))
            {
                Activated = 1;
            }
            if ((NextHorseMode == HORSE_OVER) && (GHorseContinue != 0) && (GHorseFallingText.handleComplete() != 0))
            {
                Front_OnTime = 0;
                Front_SetStatus(STATUS_ENDINGSCREEN);
            }
        }

        if (Activated == 0)
        {
            break;
        }
        GCompoSounded = 0;
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        GHorseSounded = 0;
        if (GGame == GAME_HORSE)
        {
            if (NextHorseMode == HORSE_OVER)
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
                EndCode = ENDCODE_TWEAKJUMP;
            }
            break;
        }
        if (GHighScoreLineIndex != NoHighScoreLine)
        {
            Front_SetStatus(STATUS_HIGHSCORE);
            InitStatsSwisch();
            break;
        }
        Front_SetStatus(STATUS_ENDINGSCREEN);
        break;
    }

    case STATUS_ENDHEATMENU:
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pEHMenu->Update();
        if (Activated == 0)
        {
            break;
        }
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        Flash_Fade(SlowFadeFrames, 1);
        if (pEHMenu->ChoiceIs(GameText.pQuit) != 0)
        {
            Front_SetStatus(STATUS_REALLYMAINMENU);
        }
        // The next heat starts the level again.
        else if (pEHMenu->ChoiceIs(GameText.pNextHeat) != 0)
        {
            SwitchOffPauseMode = 1;
            EndCode = ENDCODE_TWEAKJUMP;
        }
        else if (pEHMenu->ChoiceIs(GameText.pEndComp) != 0)
        {
            if (CurrentMedalsFileRegion == NoPSXRegion)
            {
                CurrentMedalsFileRegion = Spool_PSX("SkMedals", FILE_PSX, 0, BIGHEAP);
                Spool_Sync();
            }
            Front_SetStatus(STATUS_ENDHEATWINLOSE);
        }
        else if (pEHMenu->ChoiceIs(GameText.pWatchReplay) != 0)
        {
            Front_SetStatus(STATUS_ENDHEATVIDEOMENU);
        }
        break;

    case STATUS_ENDROUNDMENU:
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pERMMenu->Update();
        if (Activated == 0)
        {
            break;
        }
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        Flash_Fade(SlowFadeFrames, 1);
        if (pERMMenu->ChoiceIs(GameText.pQuit) != 0)
        {
            Front_SetStatus(STATUS_REALLYMAINMENU);
        }
        // The next player skates the same heat, for which the level starts again.
        else if (pERMMenu->ChoiceIs(GameText.pNextPlayer) != 0)
        {
            SwitchOffPauseMode = 1;
            EndCode = ENDCODE_TWEAKJUMP;
        }

        // Leaving early goes to the results.
        else if (pERMMenu->ChoiceIs(GameText.pEndComp) != 0)
        {
            if (CurrentMedalsFileRegion == NoPSXRegion)
            {
                CurrentMedalsFileRegion = Spool_PSX("SkMedals", FILE_PSX, 0, BIGHEAP);
                Spool_Sync();
            }
            Front_SetStatus(STATUS_ENDHEATWINLOSE);
        }
        else if (pERMMenu->ChoiceIs(GameText.pWatchReplay) != 0)
        {
            Front_SetStatus(STATUS_ENDHEATVIDEOMENU);
        }
        break;

    case STATUS_ENDGAME: Competition_EndGameLogic(Status, Activated); break;

    case STATUS_ENDHEATWINLOSE:
        if (CurrentMedalsFileRegion == NoPSXRegion)
        {
            CurrentMedalsFileRegion = Spool_PSX("SkMedals", FILE_PSX, 0, BIGHEAP);
            Spool_Sync();
        }
        Competition_WinLoseLogic(Status, Activated);
        break;

    case STATUS_MEDALSAVE:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Flash_Fade(SlowFadeFrames, 1);
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                MMU_InitSaveCareerScreen(STATUS_MEDALSAVE, STATUS_ENDINGSCREEN, 0);
                Front_SetStatus(STATUS_MEMCARDMENUS);
            }
            else
                Front_SetStatus(STATUS_ENDINGSCREEN);
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_DISPLAYGOALS);
        }
        break;

    case STATUS_ENDHEATLADDER:
        Competition_LadderLogic();
        if (Activated != 0)
        {
            if (Competition_LadderFullyDisplayed())
            {
                Video_Stop(SKATER_FIRST);
                GamePaused = 1;
                SFX_StopAll();
                if (Competition_NextPlayer())
                {
                    Front_SetStatus(STATUS_ENDROUNDMENU);
                    pERMMenu->SetLine(pERMMenu->FindEntry(GameText.pNextPlayer));
                }
                else if (Competition_NewHeat())
                {
                    Front_SetStatus(STATUS_ENDHEATMENU);
                    pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
                }
                // That was the last heat: the results are next.
                else
                {
                    if (CurrentMedalsFileRegion == NoPSXRegion)
                    {
                        CurrentMedalsFileRegion = Spool_PSX("SkMedals", FILE_PSX, 0, BIGHEAP);
                        Spool_Sync();
                    }
                    Front_SetStatus(STATUS_ENDHEATWINLOSE);
                }
            }
            else
            {
                Competition_FullyDisplayLadder();
                SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
            }
        }
        break;

    case STATUS_ENDHEATREPLAY:
        Competition_JudgeLogic();
        if (Front_OnTime >= MenuDelay)
        {
            if (Activated != 0)
            {
                if (Competition_JudgeFullyDisplayed())
                {
                    SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                    Front_SetStatus(STATUS_ENDHEATLADDER);
                    GVideoReplay = ReplayWholeRun;
                    RestartCompFrig();
                    delete pPausedMenu;
                    pPausedMenu = 0;
                    if (EndCode != ENDCODE_PLAYERQUIT && EndCode != ENDCODE_ENDLEVELDOSAVE && EndCode != ENDCODE_ENDLEVELNOSAVE)
                    {
                        SFX_Unpause();
                    }
                    Video_SortAndMerge();
                    // The replay of a longer run plays behind the ladder.
                    if (GVInfo1.NumFrames > 90)
                    {
                        CBruce *pSkater = SKATER_FIRST;
                        CBruce *pSkater2 = SKATER_NEXT(pSkater);
                        GamePaused = 0;
                        GVideoReplay = 0;
                        GVInfo1.ReplayHighlight = 0;
                        GVInfo2.ReplayHighlight = 0;
                        Video_Start(pSkater, VIDEO_PLAYBACK, 1, VideoNoEndFrame);
                        if (pSkater2 != 0)
                        {
                            Video_Start(pSkater2, VIDEO_PLAYBACK, 1, VideoNoEndFrame);
                        }
                        GState = RUN_GOING;
                        Flash_Reset();
                        SKATER_FIRST->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
                        if (MechList->mNextItem != 0)
                        {
                            SKATER_NEXT(MechList)->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
                        }
                    }
                }
                else
                {
                    Competition_FullyDisplayJudge();
                    SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
                }
            }
        }
        else
        {
            Front_OnTime++;
        }
        break;

    case STATUS_ENDHEAT:
        Front_SetStatus(STATUS_ENDHEATREPLAY);
        Front_OnTime++;
        break;

    case STATUS_SAVEGAME:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Flash_Fade(SlowFadeFrames, 1);
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                MMU_InitSaveCareerScreen(STATUS_SAVEGAME, STATUS_ENDINGSCREEN, 0);
                Front_SetStatus(STATUS_MEMCARDMENUS);
            }
            else
                Front_SetStatus(STATUS_ENDINGSCREEN);
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_ENDINGSCREEN);
        }

        break;
    case STATUS_ENDLEVELFADESCREEN:
        Flash_Update();
        if (Flash_FadeFinished() != 0)
        {
            EndCode = ENDCODE_PLAYERQUIT;
            Horse_Reset();
            SwitchOffPauseMode = 1;
        }
        break;
    case STATUS_DOSAVEFADESCREEN:
    case STATUS_NOSAVEFADESCREEN:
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
    case STATUS_SETSOUNDLEVELS:
        pSoundMenu->Update();
        XALEVEL = ((pSoundMenu->ChoiceIs(musicBuf) != 0) || (pSoundMenu->ChoiceIs(GameText.pSkipTrack) != 0)) ? GPreferences.Options.MusicVolume * CareerMusicLevelPerVolume : 0;
        Redbook_XAUpdateVolume();
        if ((pSoundMenu->ChoiceIs(musicBuf) != 0) || (pSoundMenu->ChoiceIs(GameText.pSkipTrack) != 0))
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
                GCareer.Options.SFXVolume = (soundVol * 6) / 5;
                GPreferences.Options.SFXVolume = GCareer.Options.SFXVolume;
                sprintf(soundBuf, GameText.pSFXLevel, soundVol);
                SFXLEVEL = GCareer.Options.SFXVolume * CareerSfxLevelPerVolume;
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            }
            else if (pSoundMenu->ChoiceIs(musicBuf) != 0)
            {
                if (musicVol > 0)
                {
                    musicVol--;
                }
                GCareer.Options.MusicVolume = (musicVol * 6) / 5;
                GPreferences.Options.MusicVolume = GCareer.Options.MusicVolume;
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
                GCareer.Options.SFXVolume = (soundVol * 6) / 5;
                GPreferences.Options.SFXVolume = GCareer.Options.SFXVolume;
                sprintf(soundBuf, GameText.pSFXLevel, soundVol);
                SFXLEVEL = GCareer.Options.SFXVolume * CareerSfxLevelPerVolume;
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            }
            else if (pSoundMenu->ChoiceIs(musicBuf) != 0)
            {
                if (musicVol < MenuVolumeSteps)
                {
                    musicVol++;
                }
                GCareer.Options.MusicVolume = (musicVol * 6) / 5;
                GPreferences.Options.MusicVolume = GCareer.Options.MusicVolume;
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
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_SetStatus(STATUS_PAUSEDMENU);
            XALEVEL = GCareer.Options.MusicVolume * CareerMusicLevelPerVolume;
            Redbook_XAUpdateVolume();
            Redbook_XARestore(&Paused_SongPos);
        }
        break;

    default: break;
    }

    // Tear down pause mode after a state requests gameplay to resume.
    if (SwitchOffPauseMode != 0)
    {
        GamePaused = 0;
        GClear1 = 0;
        GClear2 = 0;
        Front_SetStatus(STATUS_NORMAL);
        delete pPausedMenu;
        pPausedMenu = 0;
        if (EndCode != ENDCODE_PLAYERQUIT && EndCode != ENDCODE_ENDLEVELDOSAVE && EndCode != ENDCODE_ENDLEVELNOSAVE)
        {
            SFX_Unpause();
        }
    }
}

/**
 * Loads a player's skater: that of the first competitor of a contest, a built one,
 * or a skater of the game in the chosen costume.
 *
 * With the cheat for big heads the loader of the models is told which part the head is.
 *
 * @param Player      Player whose skater to load.
 * @param SmallModel  Load the model with less detail for two players.
 * @param AnimRegion  Region of the animations that move the skater.
 */
void Front_LoadSkater(Sint32 Player, Sint32 SmallModel, Sint32 AnimRegion)
{
    Sint32 Skater = Player == 0 ? SelectedSkater : SelectedSkater2;
    if (Cheat_BigHead)
    {
        GHeadPart = Stats[Skater].Head;
        GHeadUp = Stats[Skater].Neck;
    }

    if (Competition_InMultiplayerContest)
    {
        Competition_LoadFirstSkater(AnimRegion);
    }
    else if (Create_UseSkater(Skater))
    {
        GCustomSkater[Player] = Create_InitCustomSkater(AnimRegion, 0);
        GSkaterRegion[Player] = GCustomSkater[Player]->GetRegion();
    }
    else if (SmallModel)
    {
        GSkaterRegion[Player] = Spool_GetReducedSkater(GetPSXName2(Skater, MultiPlayerCostume[Player]), AnimRegion);
    }
    else
    {
        GSkaterRegion[Player] = Spool_GetReducedSkater(GetPSXName(Skater, MultiPlayerCostume[Player]), AnimRegion);
    }
    GHeadPart = NoSkaterPart;
}

/** Vertical blanks for the prompt to appear and go again, and how many of them it is shown. */
enum { PromptFlashTime = 64, PromptShowTime = 53 };

/**
 * Loads the level, its sounds and items, and the skaters, and starts them off.
 *
 * A level of the career shows its goals while it loads, a competition a picture of
 * its own and any other level the same picture. Built skaters are loaded before
 * those of the game. The goals then stay until the player presses X.
 */
void Front_LoadGame(void)
{
    if (GGame != GAME_CAREER || Levels[GLevel].isCompetition)
    {
        if (Levels[GLevel].isCompetition && GGame == GAME_CAREER)
        {
            switch (GLevel)
            {
            case LEVEL_MARSEILLE: Front_DisplayScreen("s2bgd7.bmp"); break;
            case LEVEL_SKATESTREET: Front_DisplayScreen("s2bgd8.bmp"); break;
            case LEVEL_BULLRING: Front_DisplayScreen("s2bgd9.bmp"); break;
            }
        }
        else
        {
            Front_DisplayScreen("loadingt.bmp");
        }
        LoadingScreen_StartGauge(13, 214, 200, 3);
    }
    else
    {
        Career_LoadingScreen();
        LoadingScreen_StartGauge(GEditedPark ? 17 : 13, 210, 200, 3);
    }

    TrigFileName = Levels[GLevel].pTRGName;
    Utils_InitialRand(RANDSEED);
    FileIO_SetSectorsPerFrame(LoadingSectorsPerFrame);
    SFX_Init(Skater_GetVab());
    SFX_SpoolInLevelSFX(Levels[GLevel].pVab);
    SFX_SetReverbType(SPU_REV_MODE_OFF);
    FileIO_SetSectorsPerFrame(PlayingSectorsPerFrame);

    if (GEditedPark)
    {
        Db_Reset();
        EditorGlobal_LoadModule();
        EditorGlobal_CallModuleFunction(ED_GENERATE_PARK);
        EditorGlobal_UnloadModule();
        Trig_SetRestart("ack");
        Trig_ParseTRGFile();
        Rail_CreateRails();
    }

    CurrentMedalsFileRegion = NoPSXRegion;
    Sint32 NumSkaters = GNumberOfPlayers == 2 && GGame != GAME_CONTEST ? 2 : 1;
    if (Competition_InCompetition())
    {
        NumSkaters = 1;
    }

    Sint32 AnimRegion = Spool_GetReducedAnim("sk2anim", 1);
    Sint32 CustomRegion = NoRegion;
    for (Sint32 i = 0; i < NumSkaters; i++)
    {
        Sint32 Skater = i == 0 ? SelectedSkater : SelectedSkater2;
        if (Skater == SKATER_CUSTOM)
        {
            CustomRegion = Spool_PSX("sk2def", FILE_PSX, 0, BIGHEAP);
            Spool_Sync();
            Front_LoadSkater(i, NumSkaters > 1 && GGame != GAME_HORSE, AnimRegion);
        }
    }
    if (CustomRegion != NoRegion)
    {
        ClearRegion(CustomRegion, 1, 0);
    }
    for (Sint32 i = 0; i < NumSkaters; i++)
    {
        Sint32 Skater = i == 0 ? SelectedSkater : SelectedSkater2;
        if (Skater != SKATER_CUSTOM)
        {
            Front_LoadSkater(i, NumSkaters > 1 && GGame != GAME_HORSE, AnimRegion);
        }
    }

    printf("Loading some sprites\n");
    pScoreSprite = new Sprite2("scorep.bmp", 1, 64, 64);
    pScoreSprite->removeFromMemory();
    pSpecialSprite = new Sprite2("special.bmp", 1, 64, 64);
    pSpecialSprite->removeFromMemory();
    pBarSprite = new Sprite2("spec_bar.bmp", 1, 64, 64);
    pBarSprite->removeFromMemory();
    pPausedSprite = new Sprite2("paused.bmp", 1, 64, 64);
    pPausedSprite->removeFromMemory();
    pPausedSprite->JustX = JUST_CENTER;

    Spool_PSX("bits", FILE_PSX, 0, BIGHEAP);
    CurrentItemsFileRegion = Spool_PSX("items", FILE_PSX, 0, BIGHEAP);
    Spool_Sync();
    Panel_Init();
    Font_Init();
    Bit_Init();
    FileIO_SetSectorsPerFrame(LoadingSectorsPerFrame);
    if (!GEditedPark)
    {
        Trig_LoadTRG(TrigFileName);
        Trig_InitialParseTRGFile();
        Trig_ParseTRGFile();
        Rail_CreateRails();
    }
    FileIO_SetSectorsPerFrame(PlayingSectorsPerFrame);
    if (BackOut) return;

    CreateSkatersAndCameras();
    Trig_ExecuteRestart();
    LoadingScreen_GaugeOff();
    if (GGame == GAME_CAREER && !Levels[GLevel].isCompetition && !Cheat_AutoTest)
    {
        // One of the two screens has a prompt under the goals and the other does not.
        Uint32 FlashTime; // It starts with whatever is there.
        LoadingScreen_RemoveBar();
        Db_FlipScreens();
        Pad[0].X.Triggered = 0;
        do
        {
            FlashTime++;
            FlashTime &= PromptFlashTime - 1;
            Pause(1);
            Pad_Update();
            if (FlashTime == 0 || FlashTime == PromptShowTime)
            {
                Db_FlipScreens();
            }
        } while (!Pad[0].X.Triggered);
        while (Pad[0].X.Pressed)
        {
            Pad_Update();
        }
        Pad[0].X.Triggered = 0;
    }
    if (GEditedPark)
    {
        Db_Init(0, 0);
    }
}
