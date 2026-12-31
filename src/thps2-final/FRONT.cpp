// FRONT.cpp -- The pause menu, the screens after a run, and the loading of a
// level with its skaters.
//
// The calls of Front_NewThing pass __LINE__, and the game holds those numbers, so
// each call stands on its original line. Blank runs stand where the original file
// had lines that left no code. An edit has to leave every call on its line.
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
#include "CCAMERA.h"
#include "MESS.h"
#include "LEVELGENERATOR.h"
#include "PANEL.h"
#include "TRIG.h"
#include "SHELL.h"
#include "CARD.h"
#include "CAREER.h"
#include "FLASH.h"
#include "MIPS.h"
#include "UTILS.h"
#include <LIBSPU.H>
#include "IMAGE.h"
#include "SHELLUTILS.h"
#include "PROMPTSCREENELEMENT.h"
#include "DB.h"
#include "GAMEPREFERENCES.h"
#include "FRONTTIMERS.h"

#include "MAIN.h"
#include "COMPETITION.h"
#include <STDIO.H>
#include <MEMORY.H>
#include <STRINGS.H>
#include "RCOSSIN.h"
#include "RESTARTNAMETABLES.h"
#include "FILEIO.h"
#include "SPOOL.h"
#include "CREATE.h"
#include "RAIL.h"
#include "DEMONAME.h"
#include "M3DMATHS.h"
#include "SKATERVAB.h"
#include "CCOMPETITION.h"
#include "CUSTOMSKATER.h"
#include "PLAYERS.h"
#include "MENU.h"
#include "MEMCARD.h"
#include "MEM.h"
#include "TAG.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "LOADINGSCREEN.h"
#include "DYNAMICLOGO.h"
#include "EDITORGLOBAL.h"
#include "CAREERLOADSTATE.h"
#include "PREAPI.h"
#include "PRE.h"
#include "PREMGR.h"
#include "DBAPI.h"

// Globals

/** Replay file of the attract demo; the letter changes from one to the next. */
char *DemoName = "DemoA.rec";

/** Set once the HORSE penalty's letters have fallen off the screen. */
Sint32 GHorseSounded = 0;

/** Set when the letters of the HORSE penalty may fall off the screen. */
Sint32 GHorseContinue = 0;

/** Volumes of the MIDI music, the sound effects and the streamed music. */
Sint32 MIDILEVEL = SfxUnityGain;
Sint32 SFXLEVEL = SfxUnityGain;
Sint32 XALEVEL = XA_MAX_VOL / 2;

/** Time the title screen stays; nothing reads it. */
Sint32 TitleTimeout = TITLETIMEOUT_REGULAR;

/** The park being saved while the memory-card screen is open. */
char *SaveCustomParkBuffer = 0;

/** Set when the last competition is won, to leave the level for the credits. */
bool GRollCredits = false;

/** Line of the high-score table the player has just earned, or -1. */
Sint32 GHighScoreLineIndex = NoHighScoreLine;

/** Initials that a player enters for a high score. */
enum { InitialCount = 3 };

/** Which of the initials the player is entering. */
Sint32 GHighScoreInitialCursorPos = 0;

/** Keyboard for the HORSE word. */
NameControl *GNameControl = 0;

/** Whether Select and Start on the first pad quit the level; always set. */
Sint32 GSoftResetEnabled = 1;

/** The screen shown over the level, or STATUS_NORMAL while the game is played. */
EPausedStatus Status = STATUS_NORMAL;

/** Not 0 while the attract demo plays. */
Sint32 DemoTimer;

/** Set when a player leaves the loading screen for the menus. */
Sint32 BackOut;

/** Screen the menus open with after the level. */
Sint32 StartScreen;

/** Cleared when a level is started; nothing reads it. */
Sint32 StatsMode;

/** Set in the last competition once the closing words take the place of the prize money. */
Sint32 WinLoseState;

/** A cheat that nothing sets or tests. */
Sint32 Cheat_AllTapes;

/** Set once the sound of the HORSE penalty has been played. */
Sint32 GHorseWordSounded;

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

/** Where the music was when the sound menu was opened. */
SONG_POS Paused_SongPos;

/** Frames the current screen has been open; most wait MenuDelay before they react. */
Sint32 Front_OnTime;

/** Set when a career screen opens, for it to set itself up. */
Sint32 Front_FirstTime;

/** Whether Start was pressed on the first and on the second pad. */
Sint32 GStart1;
Sint32 GStart2;

/** Timers cleared at the end of a heat; nothing reads them. */
Uint32 JudgeTimer;
Uint32 LadderTimer;
Uint32 WinLoseTimer;

/** Screen that follows the ones for newly unlocked things. */
EPausedStatus GNextStatus;

/** The small font of the demo caption and of trick names in the menus. */
Font Front_DemoFont;

/** Lets the letters of a HORSE penalty fall off the screen. */
FallingTextEffect GHorseFallingText;

// Prototypes
static void InitStatsSwisch(void);
static void PrintPaused(void);
void Graffiti_Stats(CBruce *pSkater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 Win, Sint32 Lose, Sint32 Streak, Sint32 High, Sint32 Result);
static void CommonSwitchOnMenuCode(void);
static void Horse_DisplayPenalty(const char *pLine, const char *pWord, Sint32 *pScale, Uint32 Sound);
static void Front_LeaveUnlockScreen(void);

// The sound menu's volumes go up to 10 and the saved ones to 12, so a volume is
// saved as 6/5 of what the menu shows.
static const Sint32 MenuVolumeSteps = 10;
static Sint32 soundVol;
static Sint32 musicVol;

// Functions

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

/** Frames a screen has to be open before most of them show their menu and react. */
enum { MenuDelay = 11 };

/** Text scale of the cash and of the prompts at the bottom. */
enum { PromptTextScale = 192 };

/** Draws the skater's cash in the corner of the career's end-of-level menu. */
void Front_DisplayCash(void)
{
    static char Money[32];
    if (GGame == GAME_CAREER && Status == STATUS_ENDINGSCREEN)
    {
        Sint32 Cash = Career_GetCharacterProgress(GSkater[0]->mSkaterType)->Cash;
        Mess_SetTextJustify(RIGHTJUSTIFY);
        Mess_SetScale(PromptTextScale);
        Mess_SetRGB(128, 128, 32, 0);
        if (Cash < 0 || Cash > MaxShownCash)
        {
            Cash = MaxShownCash;
        }
        if (Cash < 1000)
        {
            sprintf(Money, "%s $%d", GameText.pCash, Cash);
        }
        else
        {
            sprintf(Money, "%s $%d,%03d", GameText.pCash, Cash / 1000, Cash % 1000);
        }
        Mess_DrawText(480, 32, Money, 0);
        Mess_SetTextJustify(CENTREJUSTIFY);
    }
}

/** Frames from one flash of the caption to the next, and those without it. */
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
            Front_DemoFont.draw(128, 20, GameText.pDemoMode, 0);
            Front_DemoFont.draw(384, 20, GameText.pDemoMode, 0);
        }
        else
        {
            Front_DemoFont.draw(256, 20, GameText.pDemoMode, 0);
        }
    }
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

/**
 * Clears the HORSE game state: the sounds played, the current player, mode,
 * score, start flag, restart point, both players' letter counts, the
 * word-entry cursor and the chosen-word flag.
 *
 * Sets GHorseClearInput2 so the game loop keeps clearing the second pad's
 * input, and starts a HORSE game at its first restart again.
 */
void Horse_Reset(void)
{
    GHorseSounded = 0;
    GHorseWordSounded = 0;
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
    if (GGame == GAME_HORSE)
    {
        Trig_SetRestart(HorseRestarts[0]);
    }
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
            Mess_DrawText(86, 32, GameText.pPlayer1, 0);
        }
        else
        {
            Mess_SetRGB(128, 80, 80, 0);
            Mess_DrawText(426, 32, GameText.pPlayer2, 0);
        }
        Mess_DrawText(426 - (1 - i) * 340, 48, Got, 0);
    }
}

/** Pixels the lines of the statistics and high scores move in a frame. */
enum { SLIDE_SPEED = 30 };

/** Horizontal positions of the statistics and high-score lines as they slide in. */
Sint32 StatsLeft[NUMHIGHSCORES] = {};
Sint32 StatsRight[NUMHIGHSCORES] = {};

/** The sound menu's entries for effects, music and the track being played. */
char soundBuf[24] = {};
char musicBuf[24] = {};
char trackBuf[24] = {};

/** Nothing uses this. */
const Uint32 *pSizeData = 0;

/** Whether the level stands still behind a menu. */
Sint32 GamePaused = 0;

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

/** The end of a heat, the next player's turn, the length of the game and the volumes. */
CMenu *pEHMenu = 0;
CMenu *pERMenu = 0;
CMenu *pTimeSelectMenu = 0;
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

/** How the pause menu swings after a cheat: its first width, what it loses in a frame, and its angle. */
enum { WOBBLE_INITIALAMPLITUDE = 32, WOBBLE_AMPLITUDEDROP = 2, WOBBLE_FREQ = 690 };

/**
 * Creates a front-end menu and initializes each entry's color and scale
 * animation state.
 *
 * @param x horizontal text position
 * @param y initial vertical text position
 * @param Justification text justification of the entries: CENTREJUSTIFY (the only
 *         one that draws the cursor arrows), LEFTJUSTIFY or RIGHTJUSTIFY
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
 * Shows the named entry dimmed and keeps the selection from stopping on it.
 *
 * @param pString text identifying the entry
 */
void CMenu::Disable(const char *pString)
{
    Sint32 idx = FindEntry(pString);
    mEntry[idx].Enabled = 0;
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

/** Renders the visible entries; the selected one pulses between two colors. */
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
                    Sint32 Pulse = (Vblanks * 2) % PulsePeriod;
                    if (Pulse > PulsePeriod / 2)
                    {
                        Pulse = PulsePeriod - Pulse;
                    }
                    Mess_SetRGB(mEntry[i].HiR + Pulse, mEntry[i].HiG - Pulse, mEntry[i].HiB, 0);
                    mEntry[i].FadeUpCounter = 0;
                }
                else
                {
                    if (mEntry[i].Enabled != 0)
                        mEntry[i].FadeUpCounter = EntryBrightness;
                    else
                        mEntry[i].FadeUpCounter = EntryBrightness / 2;
                    Mess_SetRGB((mEntry[i].LowR * mEntry[i].FadeUpCounter) >> 7, (mEntry[i].LowG * mEntry[i].FadeUpCounter) >> 7, (mEntry[i].LowB * mEntry[i].FadeUpCounter) >> 7,
                                0);

                    mEntry[i].FadeUpCounter += 60;
                    if (mEntry[i].FadeUpCounter > EntryBrightness) mEntry[i].FadeUpCounter = EntryBrightness;
                }

                if (mEntry[i].CurrentScale > mEntry[i].LowScale)
                    Mess_SetSort(0);
                else
                    Mess_SetSort(1);
                Mess_DrawText(mX, y, mEntry[i].pString, 0);
            }

            y += mLineSep;
        }
    }
}

/** Scale that an entry gains or loses in a frame when the cursor comes or goes. */
enum { MENUSCALEGROWRATE = 40 };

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

/**
 * Builds the yes/no, end-of-level, three replay, end-of-heat, next-player,
 * time-select and sound-level menus.
 *
 * The end-of-level menu gets every entry, and those that do not apply to the
 * game mode are hidden. The sound menu's texts are written when it is drawn.
 */
void Front_Init(void)
{
    pYesNoMenu = new CMenu(256, 0, CENTREJUSTIFY, 400, ZOOM_FULLSIZE_SCALE, MenuLineSep);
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
    pESMenu->AddEntry(GameText.pMainMenu);
    if (GGame != GAME_CAREER)
    {
        pESMenu->EntryOff(GameText.pSpendSomeCash);
        pESMenu->EntryOff(GameText.pSaveCareer);
    }
    if (GGame != GAME_CAREER || Competition_InCompetition() || GLevel >= LEVEL_CHOPPER_DROP)
    {
        pESMenu->EntryOff(GameText.pLevelGoals);
    }
    if (GGame != GAME_SINGLE)
    {
        pESMenu->EntryOff(GameText.pUpdateSaveFile);
    }
    if (GGame == GAME_PRACTICE || GGame == GAME_HORSE || GGame == GAME_MULTI_FREE_SKATE || GGame == GAME_TAG)
    {
        pESMenu->EntryOff(GameText.pWatchReplay);
    }
    if (FrontEnd2_PlayFromEditor)
    {
        pESMenu->EntryOff(GameText.pSelectLevel);
        pESMenu->EntryOff(GameText.pQuit);
    }
    else
    {
        pESMenu->EntryOff(GameText.pBackToEditor);
        pESMenu->EntryOff(GameText.pMainMenu);
    }
    pESMenu->CentreY();
    pESMenu->SetLine(pESMenu->FindEntry(Competition_InCompetition() ? GameText.pRestart : GameText.pRetry));

    pVSMenu = new CMenu;
    pVSMenu->AddEntry(GameText.pPlayReplay);
    pVSMenu->AddEntry(GameText.pHighlights);
    if (GEditedPark == 0)
    {
        pVSMenu->AddEntry(GameText.pSaveVideo);
    }
    pVSMenu->AddEntry(GameText.pExit);
    pVSMenu->CentreY();

    pVS2Menu = new CMenu;
    pVS2Menu->AddEntry(GameText.pPlayReplay);
    pVS2Menu->AddEntry(GameText.pHighlights);
    pVS2Menu->AddEntry(GameText.pExit);
    pVS2Menu->CentreY();

    pVS3Menu = new CMenu;
    pVS3Menu->AddEntry(GameText.pPlayReplay);
    pVS3Menu->AddEntry(GameText.pHighlights);
    if (GEditedPark == 0)
    {
        pVS3Menu->AddEntry(GameText.pSaveVideo);
    }
    pVS3Menu->AddEntry(GameText.pReturnToCompetition);
    pVS3Menu->CentreY();

    pEHMenu = new CMenu;
    pEHMenu->AddEntry(GameText.pNextHeat);
    pEHMenu->AddEntry(GameText.pWatchReplay);
    pEHMenu->AddEntry(GameText.pEndComp);
    pEHMenu->AddEntry(GameText.pQuit);
    pEHMenu->CentreY();

    pERMenu = new CMenu;
    pERMenu->AddEntry(GameText.pNextPlayer);
    pERMenu->AddEntry(GameText.pWatchReplay);
    pERMenu->AddEntry(GameText.pEndComp);
    pERMenu->AddEntry(GameText.pQuit);
    pERMenu->CentreY();

    pTimeSelectMenu = new CMenu;
    pTimeSelectMenu->AddEntry(GameText.pOneMinute);
    pTimeSelectMenu->AddEntry(GameText.pTwoMinutes);
    pTimeSelectMenu->AddEntry(GameText.pFiveMinutes);
    pTimeSelectMenu->AddEntry(GameText.pTenMinutes);
    pTimeSelectMenu->CentreY();
    pTimeSelectMenu->SetLine(pTimeSelectMenu->FindEntry(GameText.pTwoMinutes));

    pSoundMenu = new CMenu;
    soundVol = (GCareer.Options.SFXVolume + 1) * MenuVolumeSteps / MaxSavedVolume;
    pSoundMenu->AddEntry(soundBuf);
    musicVol = (GCareer.Options.MusicVolume + 1) * MenuVolumeSteps / MaxSavedVolume;
    sprintf(musicBuf, "TEMP");
    pSoundMenu->AddEntry(musicBuf);
    sprintf(trackBuf, "TRACK");
    pSoundMenu->AddEntry(trackBuf);
    pSoundMenu->AddEntry(GameText.pBackToMainMenu);
    if (GGame == GAME_HORSE)
    {
        pSoundMenu->Disable("TEMP");
        pSoundMenu->Disable("TRACK");
    }
    pSoundMenu->CentreY();
    GCompoSounded = 0;
    MMU_AlreadySavedCareer = 0;
}

/** The pause menu and its list of restarts. */
static CMenu *pPausedMenu = 0;
static CMenu *pRestartsMenu = 0;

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
    DeleteMenu(pTimeSelectMenu);
    DeleteMenu(pESMenu);
    DeleteMenu(pVSMenu);
    DeleteMenu(pVS2Menu);
    DeleteMenu(pVS3Menu);
    DeleteMenu(pEHMenu);
    DeleteMenu(pERMenu);
    DeleteMenu(pSoundMenu);
}

/** Draws the paused-screen sprite in the front-end ordering table. */
void PrintPaused(void)
{
    OT_entry = 1;
    pPausedSprite->draw(256, 40, 0);
}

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
 * Draws a prompt at the bottom center of the screen with a button to its left.
 *
 * @param Text   Prompt text to draw.
 * @param Button SelectButton or BackButton. Either is drawn as large as the first.
 */
void Front_PrintCentredPrompt(const char *Text, Sint32 Button)
{
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_SetScale(PromptTextScale);
    Mess_SetRGB(150, 100, 25, 0);
    Mess_DrawText(227, 222, Text, 0);
    POLY_FT4 *pAPoly = Panel_DrawTexturedPoly(ButtonsAnim + Button);
    if (pAPoly != 0)
    {
        Panel_SetStretchedScreenCoords(192, 219, pAPoly, ButtonsAnim);
    }
}

/** How a game of graffiti ended for a player. */
enum { ResultTie = -1, ResultLoser = 0, ResultWinner = 1 };

/**
 * Draws one player's graffiti results panel: who won, then a column of labels
 * with the values right-aligned beside them.
 *
 * Tags and steals are read from the skater; the other values are passed in.
 *
 * @param pSkater  Skater whose tag and steal counts are shown.
 * @param x  Screen X of the panel.
 * @param y  Screen Y of the first line; the other lines are drawn below it.
 * @param r  Red level of the text color (0-255).
 * @param g  Green level of the text color.
 * @param b  Blue level of the text color.
 * @param Win number of graffiti wins
 * @param Lose number of graffiti losses
 * @param Streak current win streak
 * @param High highest tag count
 * @param Result 1 for the winner, 0 for the loser, -1 for a tie
 */
void Graffiti_Stats(CBruce *pSkater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 Win, Sint32 Lose, Sint32 Streak, Sint32 High, Sint32 Result)
{
    char N[10];
    Sint32 Pulse = (Vblanks * 2) % PulsePeriod;
    if (Pulse > PulsePeriod / 2)
    {
        Pulse = PulsePeriod - Pulse;
    }
    Mess_SetTextJustify(CENTREJUSTIFY);
    if (Result == ResultWinner)
    {
        Mess_SetRGB(r + Pulse, g, b + PulsePeriod / 2 - Pulse, 0);
        Mess_SetScale(Pulse * 2 + ZOOM_FULLSIZE_SCALE);
        Mess_DrawText(x + 98, y - 22, GameText.pWinner, 0);
    }
    else if (Result == ResultLoser)
    {
        Mess_SetScale(224);
        Mess_SetRGB(r, g, b, 0);
        Mess_DrawText(x + 98, y - 22, GameText.pLoser, 0);
    }
    Mess_SetScale(224);
    Mess_SetRGB(r, g, b, 0);
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_DrawText(x + 20, y, GameText.pTags, 0);
    Mess_DrawText(x + 20, y + 17, GameText.pSteals, 0);
    Mess_DrawText(x + 20, y + 51, GameText.pHighScoreShort, 0);
    Mess_DrawText(x + 20, y + 68, GameText.pWins, 0);
    Mess_DrawText(x + 20, y + 85, GameText.pLosses, 0);
    Mess_DrawText(x + 20, y + 102, GameText.pStreak, 0);
    Mess_SetTextJustify(RIGHTJUSTIFY);
    sprintf(N, "%d", pSkater->mTags);
    Mess_DrawText(x + 156, y, N, 0);
    sprintf(N, "%d", pSkater->mSteals);
    Mess_DrawText(x + 156, y + 17, N, 0);
    sprintf(N, "%d", High);
    Mess_DrawText(x + 156, y + 51, N, 0);
    sprintf(N, "%d", Win);
    Mess_DrawText(x + 156, y + 68, N, 0);
    sprintf(N, "%d", Lose);
    Mess_DrawText(x + 156, y + 85, N, 0);
    sprintf(N, "%d", Streak);
    Mess_DrawText(x + 156, y + 102, N, 0);
}

/** Where the lines of the high scores and of the statistics stop. */
enum { HIGH_SCORE_LEFT = 180, HIGH_SCORE_RIGHT = 412, STATS_LEFT = 90, STATS_RIGHT = 410 };

/**
 * Draws the front-end screen selected by Status over the paused game.
 *
 * Covers the pause, quit and pad-unplugged screens, the statistics, high-score
 * and HORSE screens, the end-of-level, replay, save and sound-level menus, and
 * hands the competition screens to their display functions. A flat black panel
 * is drawn when Cheat_GameInfo is on. The restart-select, memory-card and
 * career screens are drawn by Front_Update.
 */
void Front_Display(void)
{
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
    if (Status != STATUS_NORMAL)
    {
        Front_DisplayCash();
    }
    Mess_SetTextJustify(CENTREJUSTIFY);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);

    switch (Status)
    {
    case STATUS_PAUSEDMENU: pPausedMenu->Display(); break;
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
        if (!GRollCredits && Front_OnTime >= MenuDelay)
        {
            pESMenu->Display();
            Front_PrintCentredPrompt(GameText.pToSelect);
        }
        break;
    case STATUS_VIDEOSCREEN:
        if (Front_OnTime >= MenuDelay)
        {
            pVSMenu->EntryOff(GameText.pHighlights);
            pVSMenu->CentreY();
            pVSMenu->Display();
            Front_PrintGoBackSelect();
        }
        break;
    case STATUS_TIMESELECT:
        Mess_SetScale(ZOOM_OVERSIZE_SCALE);
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 40, GameText.pSelectTime, 0);
        if (Front_OnTime >= MenuDelay)
        {
            pTimeSelectMenu->CentreY();
            pTimeSelectMenu->Display();
            Front_PrintGoBackSelect();
        }
        break;
    case STATUS_VIDEOSCREEN2:
        if (Front_OnTime >= MenuDelay)
        {
            pVS2Menu->EntryOff(GameText.pHighlights);
            pVS2Menu->CentreY();
            pVS2Menu->Display();
            Front_PrintGoBackSelect();
        }
        break;
    case STATUS_CHANGEHORSEWORD:
        Mess_SetTextJustify(CENTREJUSTIFY);
        GNameControl->draw(0, 0);
        Front_PrintCentredPrompt(GameText.pAccept);
        break;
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
                Mess_DrawText(256, 120, GameText.pPlayer1SetScore, 0);
            }
            else
            {
                Mess_DrawText(256, 120, GameText.pPlayer2SetScore, 0);
            }
        }
        else
        {
            char Score[10];
            if (GHorsePlayer == 0)
            {
                Mess_DrawText(256, 120, GameText.pPlayer1Match, 0);
            }
            else
            {
                Mess_DrawText(256, 120, GameText.pPlayer2Match, 0);
            }
            sprintf(Score, "%d", GHorseScore);
            Mess_DrawText(256, 140, Score, 0);
        }

        Horse_DisplayWords(GHorseLetters);
        Front_PrintCentredPrompt(GameText.pContinue);
        break;
    case STATUS_HIGHSCORE:
    {
        static char highScoreBuf[64];
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);

        Sint32 Level = GEditedPark ? CUSTOMLEVEL : GLevel;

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
            Mess_DrawText(StatsLeft[i] - 92, (i + 1) * 19 + 40, highScoreBuf, 0);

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
            Mess_DrawText(StatsLeft[i] - 66, (i + 1) * 19 + 40, highScoreBuf, 0);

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
                Mess_DrawText(StatsLeft[i] - 92 + GHighScoreInitialCursorPos * 26, (i + 1) * 19 + 48, highScoreBuf, 0);
            }

            sprintf(highScoreBuf, "%s", Stats[GCareer.HighScore[Level][i].Skater].ShortName);
            Mess_SetTextJustify(LEFTJUSTIFY);
            Mess_DrawText(StatsLeft[i], (i + 1) * 19 + 40, highScoreBuf, 0);

            sprintf(highScoreBuf, "%d", GCareer.HighScore[Level][i].Score);
            for (Sint32 j = strlen(highScoreBuf) - 1; j >= 0; j--)
            {
                char temp[2];
                temp[0] = highScoreBuf[j];
                temp[1] = '\0';
                Mess_SetTextJustify(CENTREJUSTIFY);
                Mess_DrawText(StatsRight[i] - (strlen(highScoreBuf) - 1 - j) * 18 + 12, (i + 1) * 19 + 40, temp, 0);
            }
        }
        Front_PrintCentredPrompt(GameText.pToAccept);
        break;
    }
    case STATUS_STATS:
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        G2PDoneStart = 0;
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
                Mess_DrawText(256, 40, GameText.pTimeIsUp, 0);
            }
            else
            {
                Mess_DrawText(256, 40, GameText.pGameOver, 0);
            }
        }

        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);

        if (GNumberOfPlayers == 1)
        {
            Mess_SetTextJustify(LEFTJUSTIFY);
            for (Sint32 i = 0; i < 5; i++)
            {
                StatsLeft[i] += SLIDE_SPEED;
                if (StatsLeft[i] > STATS_LEFT)
                {
                    StatsLeft[i] = STATS_LEFT;
                }
            }

            Sint32 Level = GEditedPark ? CUSTOMLEVEL : GLevel;

            Mess_DrawText(StatsLeft[0], 60, GameText.pTotalScore, 0);
            Mess_DrawText(StatsLeft[1], 78, GameText.pHighScore, 0);
            Mess_DrawText(StatsLeft[3], 96, GameText.pTricksLanded, 0);

            Mess_SetTextJustify(CENTREJUSTIFY);
            CBruce *pMan = SKATER_FIRST;
            Mess_SetTextJustify(RIGHTJUSTIFY);
            for (Sint32 i = 0; i < 5; i++)
            {
                StatsRight[i] -= SLIDE_SPEED;
                if (StatsRight[i] < STATS_RIGHT)
                {
                    StatsRight[i] = STATS_RIGHT;
                }
            }

            Line = 0;
            sprintf(Score1, "%d", pMan->mPanelData.mTotalScore);
            Mess_DrawText(StatsRight[0], Line++ * 18 + 60, Score1, 0);

            sprintf(Score2, "%d", GCareer.HighScore[Level][0].Score);
            Mess_DrawText(StatsRight[1], Line++ * 18 + 60, Score2, 0);

            sprintf(Tricks, "%ld", pMan->mPanelData.mNumTricksLanded);
            Mess_DrawText(StatsRight[3], Line * 18 + 60, Tricks, 0);

            if (StatsLeft[0] == STATS_LEFT)
            {
                Mess_SetTextJustify(CENTREJUSTIFY);
                if (pMan->mPanelData.mBestComboScore == 0)
                {
                    Mess_SetScale(220);
                    Mess_DrawText(256, 115, GameText.pBestCombo, 0);
                    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
                    Mess_DrawText(256, 140, GameText.pNone, 0);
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
                    for (Sint32 i = 0; i < 3; i++)
                    {
                        Mess_DrawText(256, i * 14 + 138, pMan->mPanelData.mBestComboName[i], 0);
                    }
                }
            }
        }
        else
        {
            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            Sint32 s1 = GSkater[0]->mPanelData.mTotalScore;
            Sint32 s2 = GSkater[1] != 0 ? GSkater[1]->mPanelData.mTotalScore : 0;

            char Score[40];

            switch (GGame)
            {
            case GAME_GRAFFITI:
            {
                Sint32 Result1 = ResultLoser;
                Sint32 Result2 = ResultLoser;
                if (GSkater[1]->mTags == GSkater[0]->mTags)
                {
                    Mess_DrawText(256, 64, GameText.pTie, 0);
                    Result1 = Result2 = ResultTie;
                }
                else if (GSkater[0]->mTags < GSkater[1]->mTags)
                {
                    Result2 = ResultWinner;
                }
                else
                {
                    Result1 = ResultWinner;
                }
                Graffiti_Stats(GSkater[0], 30, 86, 32, 32, 128, GWins1, GLosses1, GStreak1, GHighTags1, Result1);
                Graffiti_Stats(GSkater[1], 286, 86, 128, 32, 32, GWins2, GLosses2, GStreak2, GHighTags2, Result2);
                break;
            }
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
                        sprintf(Score, GameText.pScoreSetAt, GHorseScore);
                        Mess_DrawText(256, Line * 24 + 80, Score, 0);
                        NextHorseMode ^= HORSE_MATCH;
                        NextHorsePlayer ^= 1;
                    }
                    else
                    {
                        Mess_DrawText(256, Line * 24 + 80, GameText.pNoScoreSwitch, 0);
                        NextHorsePlayer ^= 1;
                    }
                }
                else
                {
                    sprintf(Score, GameText.pGoingFor, GHorseScore);
                    Mess_DrawText(256, Line++ * 24 + 80, Score, 0);

                    sprintf(Score, GameText.pYouScored, GSkater[0]->mPanelData.mLandedTotal);
                    Mess_DrawText(256, Line++ * 24 + 80, Score, 0);

                    if (GSkater[0]->mPanelData.mLandedTotal == GHorseScore)
                    {
                        Mess_DrawText(256, Line * 24 + 80, GameText.pPush, 0);
                        NextHorsePlayer ^= 1;
                    }
                    else if (GSkater[0]->mPanelData.mLandedTotal < GHorseScore)
                    {
                        NextHorseLetters[GHorsePlayer]++;
                        if (NextHorseLetters[GHorsePlayer] == GCareer.Options.HorseLen)
                        {
                            char YouAre[40];
                            if ((GCareer.Options.HorseWord[0] == 'A') || (GCareer.Options.HorseWord[0] == 'E') || (GCareer.Options.HorseWord[0] == 'I') ||
                                (GCareer.Options.HorseWord[0] == 'O') || (GCareer.Options.HorseWord[0] == 'U'))
                            {
                                sprintf(YouAre, GameText.pYouAreAn);
                            }
                            else
                            {
                                sprintf(YouAre, GameText.pYouAreA);
                            }

                            Horse_DisplayPenalty(YouAre, GCareer.Options.HorseWord, &GHorseScale, SND_HORSE_LOST);
                            Front_PrintCentredPrompt(GameText.pContinue);
                            NextHorseMode = HORSE_OVER;
                        }
                        else
                        {
                            char buf[10];
                            buf[0] = GCareer.Options.HorseWord[NextHorseLetters[GHorsePlayer] - 1];
                            buf[1] = '\0';

                            Horse_DisplayPenalty(GameText.pYouGetTheLetter, buf, &GHorseScale, SND_HORSE_LETTER);
                            GHorseContinue = 1;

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
                        Mess_DrawText(256, Line * 24 + 80, GameText.pSwitch, 0);
                        NextHorseScore = GSkater[0]->mPanelData.mLandedTotal;
                        NextHorsePlayer ^= 1;
                    }
                }

                Horse_DisplayWords(NextHorseLetters);
                break;
            case GAME_TAG: Tag_EndingScreen(); break;
            case GAME_TRICK:
            default:
                sprintf(Score1, GameText.pPlayerOneScore, s1);
                sprintf(Score2, GameText.pPlayerTwoScore, s2);
                Mess_DrawText(256, 75, Score1, 0);
                Mess_DrawText(256, 99, Score2, 0);

                if (s1 > s2)
                {
                    Mess_DrawText(256, 123, GameText.pPlayerOneWins, 0);
                }
                else if (s2 > s1)
                {
                    Mess_DrawText(256, 123, GameText.pPlayerTwoWins, 0);
                }
                else
                {
                    Mess_DrawText(256, 123, GameText.pDraw, 0);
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
            pERMenu->Display();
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
            pVS3Menu->EntryOff(GameText.pHighlights);
            pVS3Menu->CentreY();
            pVS3Menu->Display();
            Front_PrintGoBackSelect();
        }
        break;
    case STATUS_ENDGAME: TheCompetition.EndGameDisplay(); break;
    case STATUS_ENDHEATWINLOSE:
    case STATUS_MPC_WINNER: TheCompetition.WinLoseDisplay(); break;
    case STATUS_ENDHEATLADDER:
    case STATUS_MPC_LADDER:
    case STATUS_MPC_LADDERFINAL: TheCompetition.LadderDisplay(); break;
    case STATUS_ENDHEATREPLAY:
    case STATUS_MPC_JUDGES: TheCompetition.JudgeDisplay(); break;
    case STATUS_SETSOUNDLEVELS:
        sprintf(soundBuf, "%s: %d", GameText.pSFXLevel, soundVol);
        sprintf(musicBuf, "%s: %d", GameText.pMusicLevel, musicVol);
        if (Redbook_XACurrentTrack() > 0 && GCareer.Options.MusicVolume != 0)
        {
            sprintf(trackBuf, "%s: %d", GameText.pSkipTrack, Redbook_XACurrentTrack());
        }
        else
        {
            sprintf(trackBuf, "%s: ---", GameText.pSkipTrack);
        }
        pSoundMenu->Display();
        Front_PrintCentredPrompt(GameText.pToSelect);
        break;
    default: break;
    }
}

/** Move the skaters to Skatestreet's start place for replays. Never called. */
void Front_GoToReplayRestart(void)
{
    if (Levels[GLevel].isCompetition)
    {
        Sint32 Node = RestartNode;
        if (GLevel == LEVEL_SKATESTREET)
        {
            Trig_SetRestart("Replay Restart");
            Trig_ExecuteRestart();
        }
        RestartNode = Node;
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
        // Set when either pad's Start was triggered.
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
 * Pauses gameplay for a newly opened front-end screen, after the caller has
 * set Status.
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
 * playback on both skaters, goes to STATUS_ENDHEAT and pauses the game as
 * CommonSwitchOnMenuCode does, but leaves Front_OnTime unchanged.
 */
void Front_SwitchOnEndHeat(void)
{
    JudgeTimer = 0;
    LadderTimer = 0;
    WinLoseTimer = 0;
    CBruce *pSkater = SKATER_FIRST;
    CBruce *pSkater2 = SKATER_NEXT(pSkater);
    Video_Stop(pSkater);
    Video_Stop(pSkater2);
    Front_NewThing(__LINE__, STATUS_ENDHEAT);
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

/** Cash at which a skater who has spent none gets a reminder, and then a tip. */
enum { SpendReminderCash = 500, SpendTipCash = 2000 };

/** Frames that the result of a HORSE turn stays; a penalty waits for its letters to fall first. */
enum { HORSE_WAIT_TIME = 45 };

























/**
 * Opens the end-of-level screens when a run finishes.
 *
 * A competition goes on to the judges. Otherwise this stops any replay
 * recording or playback and picks the first screen: the level's goals for a
 * single player who reached some, a level or cheat that has been unlocked, a
 * reminder to spend cash, the ending menu for the modes without a score, or
 * the statistics. It enters the score in the level's high-score table in the
 * career and in single session, prepares the HORSE falling text, and pauses
 * the game with the statistics lines ready to slide in.
 */
void Front_SwitchOnEndLevelMenu(void)
{
    if (Competition_InCompetition())
    {
        if (GSkater[0]->mpCamera->mCameraMode == CAMERAMODE_COMPETITIONINTRO)
        {
            GSkater[0]->mpCamera->mCameraMode = CAMERAMODE_NORMAL;
        }
        if (Status != STATUS_ENDHEAT)
        {
            Front_SwitchOnEndHeat();
        }
        return;
    }

    GState = 0;
    if (Status != STATUS_DISPLAYGOALS && Status != STATUS_STATS && Status != STATUS_SPENDCASH && Status != STATUS_ALLGAPSFOUND && Status != STATUS_CHOPPERDROPUNLOCKED &&
        Status != STATUS_SKATEHEAVENUNLOCKED && Status != STATUS_CHEATUNLOCKED)
    {
        CBruce *pSkater = SKATER_FIRST;
        CBruce *pSkater2 = SKATER_NEXT(pSkater);
        Video_Stop(pSkater);
        Video_Stop(pSkater2);

        if (GSkater[0]->mSessionTapes != 0 && GNumberOfPlayers == 1)
        {
            Front_NewThing(__LINE__, STATUS_DISPLAYGOALS);
        }
        // Without a new goal the unlocked things come first, and then the cash.
        else if (!Front_ShowUnlocked(STATUS_TAPESAVE))
        {
            SCharacterProgress *pProgress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);

























            // A skater who has never spent any of the money is reminded of it at
            // 500 dollars and gets a tip on what to buy at 2000.
            if (GGame == GAME_CAREER && !(GCareer.Unlocked & UNLOCKED_SPEND_REMINDER) && pProgress->Cash >= SpendReminderCash && pProgress->Cash == pProgress->CareerEarnings)
            {
                GCareer.Unlocked |= UNLOCKED_SPEND_REMINDER;
                Front_NewThing(__LINE__, STATUS_SPENDCASH);
            }
            // The same screen shows the tip once its bit is set.
            else if (GGame == GAME_CAREER && !(GCareer.Unlocked & UNLOCKED_SPEND_TIP) && pProgress->Cash >= SpendTipCash && pProgress->Cash == pProgress->CareerEarnings)
            {

                // Set first, since the screen asks for it.
                GCareer.Unlocked |= UNLOCKED_SPEND_TIP;
                Front_NewThing(__LINE__, STATUS_SPENDCASH);
            }

            else if (GGame != GAME_PRACTICE && GGame != GAME_MULTI_FREE_SKATE && (GGame != GAME_TAG || TagMode == TAG_PLAYING))
                Front_NewThing(__LINE__, STATUS_STATS);
            else
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
        }

        if ((GGame == GAME_CAREER && Levels[GLevel].isCompetition == 0) || GGame == GAME_SINGLE)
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
                        GCareer.HighScore[Level][j].Name[0] = GCareer.HighScore[Level][j - 1].Name[0];
                        GCareer.HighScore[Level][j].Name[1] = GCareer.HighScore[Level][j - 1].Name[1];
                        GCareer.HighScore[Level][j].Name[2] = GCareer.HighScore[Level][j - 1].Name[2];
                    }
                    GCareer.HighScore[Level][i].Score = pSkater->mPanelData.mTotalScore;
                    GCareer.HighScore[Level][i].Skater = GSkater[0]->mSkaterType;
                    GCareer.HighScore[Level][i].Name[0] = GCareer.Options.LastHighScoreInitials[0];
                    GCareer.HighScore[Level][i].Name[1] = GCareer.Options.LastHighScoreInitials[1];
                    GCareer.HighScore[Level][i].Name[2] = GCareer.Options.LastHighScoreInitials[2];
                    GHighScoreLineIndex = i;
                    i = NUMHIGHSCORES;
                }
            }
        }

        if (GGame == GAME_HORSE)
        {
            GHorseFallingText.init();
            GHorseFallingText.SetBloodiness(0);
            GHorseFallingText.mStopsWithGame = 0;
            GHorseScale = 0;
            GHorseWaitTime = HORSE_WAIT_TIME;
            GHorseContinue = 0;
        }

        CommonSwitchOnMenuCode();
        InitStatsSwisch();
    }
}















/**
 * Opens the HORSE turn screen at the start of a go, pausing the game as
 * CommonSwitchOnMenuCode does. The word-entry keyboard is no longer needed.
 */
void Front_SwitchOnStartLevelMenu(void)
{
    Front_NewThing(__LINE__, STATUS_STARTHORSE);
    if (GNameControl != 0)
    {
        delete GNameControl;
        GNameControl = 0;
    }
    CommonSwitchOnMenuCode();
}






/** Opens the menu asking how long a two-player game should last. */
void Front_SwitchOnTimeSelectMenu(void)
{
    Front_NewThing(__LINE__, STATUS_TIMESELECT);
    CommonSwitchOnMenuCode();
}

/**
 * Draws a line of text and the letter or word below it for a HORSE player who
 * missed: they grow, then the letters fall off the screen.
 *
 * @param pLine   Text of the upper line.
 * @param pWord   The letter or word the player got.
 * @param pScale  Scale reached so far.
 * @param Sound   Sound played when the text has its full size.
 */
static void Horse_DisplayPenalty(const char *pLine, const char *pWord, Sint32 *pScale, Uint32 Sound)
{
    if (*pScale < ZOOM_FULLSIZE_SCALE * 2 || (GHorseSounded == 0 && GHorseContinue == 0))
    {
        *pScale += 32;
        if (*pScale >= ZOOM_FULLSIZE_SCALE * 2)
        {
            *pScale = ZOOM_FULLSIZE_SCALE * 2;
            if (GHorseWordSounded == 0)
            {
                SFX_PlayX(Sound, NormalSoundVolume, 0);
                GHorseWordSounded = 1;
            }
            Mess_SetRGB(255, 50, 50, 0);
        }
        Mess_SetScale(*pScale <= ZOOM_OVERSIZE_SCALE ? *pScale : ZOOM_OVERSIZE_SCALE);
        Mess_DrawText(256, 152, pLine, 0);
        Mess_SetScale(*pScale <= ZOOM_FULLSIZE_SCALE * 2 ? *pScale : ZOOM_FULLSIZE_SCALE * 2);
        Mess_DrawText(256, 188, pWord, 0);
        GHorseWaitTime = HORSE_WAIT_TIME;
    }
    else if (GHorseSounded == 0)
    {
        GHorseFallingText.update();
        GMessFont.Scale = 2 * ONE;
        GHorseFallingText.setScale(2 * ONE);
        GHorseFallingText.bind(&GMessFont);
        GMessFont.draw(256, 188, pWord, 0);
        GHorseFallingText.unbind(&GMessFont);
        GMessFont.Scale = 3 * ONE / 2;
        GHorseFallingText.setScale(3 * ONE / 2);
        GHorseFallingText.bind(&GMessFont);
        GMessFont.draw(256, 152, pLine, 0);
        GHorseFallingText.unbind(&GMessFont);
        if (GHorseFallingText.handleComplete() == 0)
        {
            GHorseWaitTime = HORSE_WAIT_TIME;
        }
        else
        {
            GHorseSounded = 1;
        }
    }
}




/**
 * Opens the keyboard on which the first HORSE player enters the word to play
 * for, pausing the game as CommonSwitchOnMenuCode does.
 */
void Front_SwitchOnHorseName(void)
{
    Front_NewThing(__LINE__, STATUS_CHANGEHORSEWORD);
    Mess_SetTextJustify(CENTREJUSTIFY);
    GNameControl = new NameControl(&GMessFont, MAX_HORSE_LETTERS, 256, 80, 256, 150, MIN_HORSE_LETTERS, false, false, false, false);
    GNameControl->LetterSpace = 30;
    GNameControl->SetDefaultName(GCareer.Options.HorseWord);
    GNameControl->SetHelpText(GameText.pEnterHorseWord, 256, 60);
    CommonSwitchOnMenuCode();
}

/** Puts the cursor of the three replay menus on playing the replay. */
void Front_ResetVideoMenus(void)
{
    pVSMenu->SetLine(pVSMenu->FindEntry(GameText.pPlayReplay));
    pVS2Menu->SetLine(pVS2Menu->FindEntry(GameText.pPlayReplay));
    pVS3Menu->SetLine(pVS3Menu->FindEntry(GameText.pPlayReplay));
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
    if (GVideoRestart.NumSkaters == 0 && Competition_InCompetition() && !TheCompetition.IsOver())
    {
        VideoScreenMode = STATUS_ENDHEATVIDEOMENU;
    }
    else
    {
        VideoScreenMode = GVideoRestart.NumSkaters == 0 ? STATUS_VIDEOSCREEN : STATUS_VIDEOSCREEN2;
    }
    Front_NewThing(__LINE__, VideoScreenMode);
    CommonSwitchOnMenuCode();
    Front_ResetVideoMenus();
}

/** Vertical blanks that Select and Start have to be held to quit the level. */
enum { SoftResetTime = 121 };

/** Vertical blanks in the career screens until the next line appears, and until the question. */
enum { GOAL_DELAY_BETWEEN_LINES = 20, GOAL_DELAY_BEFORE_QUESTION = 50 };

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
            ForceSoftReboot();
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
            if (GEditedPark)
            {
                Mem_Delete(SaveCustomParkBuffer);
                SaveCustomParkBuffer = 0;
            }
            Front_NewThing(__LINE__, NextStatus);
        }
        else
        {
            MMU_DrawIngameScreen();
            if (MMU_ShowBackPrompt() && MMU_ShowAcceptPrompt())
            {
                Front_PrintGoBackSelect();
            }
            else if (MMU_ShowBackPrompt())
            {
                Front_PrintCentredPrompt(GameText.pToGoBack, BackButton);
            }
            else if (MMU_ShowAcceptPrompt())
            {
                Front_PrintCentredPrompt(GameText.pAccept);
            }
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
            Video_Stop(pSkater2);
            Front_SwitchOnVideoScreen();
            break;
        }
    }
        if ((Start != 0 || Pad[0].Type == 0 || (GNumberOfPlayers == 2 && Pad[1].Type == 0)) && (DemoTimer == 0) && (GState != 1))
        {
            GamePaused = 1;
            GSkater[0]->mJumpInhibit = XFrames + 1;
            if (GSkater[1] != 0)
            {
                GSkater[1]->mJumpInhibit = XFrames + 1;
            }
            GSkater[0]->mRailInhibit = XFrames + 1;
            if (GSkater[1] != 0)
            {
                GSkater[1]->mRailInhibit = XFrames + 1;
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
            if (Cheat_RestartSkip == 0 || GNumberOfPlayers == 2)
            {
                pPausedMenu->EntryOff(GameText.pSkipToRestart);
            }
            pPausedMenu->AddEntry(GameText.pChangeSoundLevels);
            if (GGame == GAME_HORSE)
                pPausedMenu->AddEntry(GameText.pEndGame);
            else
                pPausedMenu->AddEntry(GameText.pEndRun);
            pPausedMenu->CentreY();
            pPausedMenu->mY += 13;



























            if ((Pad[0].Type != 0) && ((GNumberOfPlayers == 1) || (Pad[1].Type != 0)))
            {
                Front_NewThing(__LINE__, STATUS_PAUSEDMENU);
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
                Front_NewThing(__LINE__, STATUS_PADUNPLUGGED);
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































        if (GamePaused == 0)
        {
            SwitchOffPauseMode = 1;
        }
        if ((Pad[0].Type == 0) || ((GNumberOfPlayers == 2) && (Pad[1].Type == 0)))
        {
            Front_NewThing(__LINE__, STATUS_PADUNPLUGGED);
        }
        if (Pad[0].LeftOne.Pressed != 0)
        {
            if (Shell_DoCheatProcessing(1) != 0)
            {
                WobbleAmplitude = WOBBLE_INITIALAMPLITUDE;
                WobbleT = 0;
            }
            Pad_ClearTriggers(Pad);
            Pad_ClearTriggers(&Pad[1]);
            break;
        }

        CheatCheck = 0;
        CheatCheck1 = 0;
        if (Cheat_RestartSkip != 0 && GNumberOfPlayers == 1)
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
                for (Sint32 i = 0; i < 2; i++)
                {
                    if (GSkater[i] != 0)
                    {
                        GSkater[i]->mPanelData.mTotalScore += GSkater[i]->mPanelData.mLandedTotal;
                        GSkater[i]->mPanelData.mLandedTotal = 0;
                    }
                }
                Front_SwitchOnEndLevelMenu();
                GState = 1;
                GSpin = 1;
                for (Sint32 i = 0; i < 2; i++)
                {
                    if (GSkater[i] != 0)
                    {
                        GSkater[i]->mManual = 0;
                        GSkater[i]->mPanelData.mTotalScore += GSkater[i]->mPanelData.mLandedTotal;
                        GSkater[i]->mPanelData.mLandedTotal = 0;
                    }
                }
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
                Front_NewThing(__LINE__, STATUS_SKIPTORESTART);
            }
            // The pause menu has no entry with this text.
            if (pPausedMenu->ChoiceIs(GameText.pQuit) != 0)
            {
                SoundEffect = SFX_SELECT;
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
                Front_NewThing(__LINE__, STATUS_REALLYQUIT);
            }

            // The music goes on from the same place when the sound menu is left.
            if (pPausedMenu->ChoiceIs(GameText.pChangeSoundLevels) != 0)
            {
                SoundEffect = SFX_SELECT;
                Front_NewThing(__LINE__, STATUS_SETSOUNDLEVELS);
                Redbook_XARemember(&Paused_SongPos);
            }




            if (pPausedMenu->ChoiceIs(GameText.pEndGame) != 0)
            {
                SoundEffect = SFX_SELECT;
                Front_OnTime = 0;
                GHorseClearInput2 = 0;
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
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
            Front_NewThing(__LINE__, STATUS_PAUSEDMENU);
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
                Front_NewThing(__LINE__, STATUS_PAUSEDMENU);
                SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_NewThing(__LINE__, STATUS_PAUSEDMENU);
        }
        break;



    case STATUS_PADUNPLUGGED:
        if ((Pad[0].Type != 0) && ((GNumberOfPlayers == 1) || (Pad[1].Type != 0))) Front_NewThing(__LINE__, STATUS_PAUSEDMENU);
        break;



























    case STATUS_QUITSAVE:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                MMU_InitSaveCareerScreen(STATUS_QUITSAVE, STATUS_ENDLEVELFADESCREEN, 0);
                Front_NewThing(__LINE__, STATUS_MEMCARDMENUS);
            }
            else
            {
                Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
                SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
        }
        break;


    case STATUS_REALLYMAINMENU:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
                SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            }
            else
            {
                SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
                // The single & looks at the heat outside a competition too.
                if (Competition_InCompetition() & !TheCompetition.IsOver())
                {
                    Front_NewThing(__LINE__, STATUS_ENDHEATMENU);
                    pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
                }
                else
                    Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
            }
        }

        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            if (Competition_InCompetition() & !TheCompetition.IsOver())
            {
                Front_NewThing(__LINE__, STATUS_ENDHEATMENU);
                pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
            }
            else
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
        }

        break;
    case STATUS_ENDINGSCREEN:
        if (GRollCredits)
        {
            GRollCredits = false;
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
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
        if (pESMenu->ChoiceIs(GameText.pQuit) || pESMenu->ChoiceIs(GameText.pBackToEditor) || pESMenu->ChoiceIs(GameText.pMainMenu))
        {
            if (pESMenu->ChoiceIs(GameText.pMainMenu))
                FrontEnd2_PlayFromEditor = 0;
            else if (pESMenu->ChoiceIs(GameText.pBackToEditor))
            {
                FrontEnd2_PlayFromEditor = 1;
            }



            if (Levels[GLevel].isCompetition == 0 && pESMenu->IsEntryOn(GameText.pSaveCareer) && MMU_AlreadySavedCareer == 0)
            {
                Front_NewThing(__LINE__, STATUS_QUITSAVE);
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
            }
            else
            {
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
                Front_NewThing(__LINE__, STATUS_REALLYMAINMENU);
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
            Front_ResetVideoMenus();
            Front_NewThing(__LINE__, STATUS_VIDEOSCREEN);
        }
        // Both ways of saving ask first whether to do it.
        else if (pESMenu->ChoiceIs(GameText.pSaveCareer) != 0)
        {
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
            Front_NewThing(__LINE__, STATUS_SAVEGAME);
        }
        else if (pESMenu->ChoiceIs(GameText.pUpdateSaveFile) != 0)
        {
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
            Front_NewThing(__LINE__, STATUS_SAVEGAME);
        }
        // The menus open with the screen in StartScreen once the level is left.
        else if (pESMenu->ChoiceIs(GameText.pSelectLevel) != 0)
        {
            StartScreen = START_LEVEL;
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
        }
        // This one opens the store, where stats and tricks are bought.
        else if (pESMenu->ChoiceIs(GameText.pSpendSomeCash) != 0)
        {
            StartScreen = START_EQUIPMENT;
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
        }
        else if (pESMenu->ChoiceIs(GameText.pLevelGoals) != 0)
        {
            StartScreen = START_GOALS;
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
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
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
            }
            else
            {
                if (pVSMenu->ChoiceIs(GameText.pPlayReplay) != 0)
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
                    Front_NewThing(__LINE__, STATUS_MEMCARDMENUS);
                }
                else if (pVSMenu->ChoiceIs(GameText.pSaveVideoToDisk) != 0) // No menu has this entry.
                {
                    MMU_SaveVideoToDisk("demo.rec");
                    Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
                }
            }
        }

        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
        }
        break;




















    case STATUS_TIMESELECT:
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pTimeSelectMenu->Update();
        if (Activated != 0)
        {
            Sint32 PlayTime; // In 60ths of a second, with half a second to spare.
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            if (pTimeSelectMenu->ChoiceIs(GameText.pOneMinute) != 0)
            {
                PlayTime = CBruce::PlayTicksPerMinute + CBruce::PlayTimeOffset;
            }
            else if (pTimeSelectMenu->ChoiceIs(GameText.pTwoMinutes) != 0)
            {
                PlayTime = 2 * CBruce::PlayTicksPerMinute + CBruce::PlayTimeOffset;
            }
            else if (pTimeSelectMenu->ChoiceIs(GameText.pFiveMinutes) != 0)
                PlayTime = 5 * CBruce::PlayTicksPerMinute + CBruce::PlayTimeOffset;
            else if (pTimeSelectMenu->ChoiceIs(GameText.pTenMinutes) != 0)
            {
                PlayTime = 10 * CBruce::PlayTicksPerMinute + CBruce::PlayTimeOffset;
            }
            GSkater[0]->mPlayTime = PlayTime;
            GSkater[1]->mPlayTime = PlayTime;
            G2PTime = PlayTime;
            pESMenu->EntryOn(GameText.pWatchReplay);
            if (PlayTime > 2 * CBruce::PlayTicksPerMinute + CBruce::PlayTimeOffset || GGame == GAME_TAG)
            {
                pESMenu->EntryOff(GameText.pWatchReplay);
            }
            SwitchOffPauseMode = 1;
        }
        else if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            StartScreen = START_LEVEL;
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
        }
        break;













    case STATUS_VIDEOSCREEN2:
        if (DemoTimer != 0)
        {
            Video_Cleanup();
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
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
                Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
            }
            else
            {
                if (pVS2Menu->ChoiceIs(GameText.pPlayReplay) != 0)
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
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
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
                Front_NewThing(__LINE__, STATUS_ENDHEATMENU);
                pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
            }
            // The replay as a whole. The entry for its highlights is always hidden.
            else if (pVS3Menu->ChoiceIs(GameText.pPlayReplay) != 0)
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
                Front_NewThing(__LINE__, STATUS_MEMCARDMENUS);
            }
            else if (pVS3Menu->ChoiceIs(GameText.pSaveVideoToDisk) != 0) // No menu has this entry.
            {
                MMU_SaveVideoToDisk("demo.rec");
                Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
            }
        }


        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_NewThing(__LINE__, STATUS_ENDHEATMENU);
            pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
        }
        break;

#include "FRONTCAREER.h"

    case STATUS_CHANGEHORSEWORD:
    {
        GHorseClearInput2 = 0;
        Sint32 UpDown = GetUpDown();
        Sint32 Press = Menu_GetAnyPress();
        if (UpDown == -1)
        {
            Press = PressUp;
        }
        else if (UpDown == 1)
        {
            Press = PressDown;
        }
        if (Activated != 0)
        {
            Pad[0].X.Triggered = 1;
        }
        if (GNameControl->processPress(Press) == NAME_ENTERED)
        {
            strcpy(GCareer.Options.HorseWord, GNameControl->GetName());
            GCareer.Options.HorseLen = strlen(GCareer.Options.HorseWord);
            strcpy(GPreferences.Options.HorseWord, GCareer.Options.HorseWord);
            GHorseWordChosen = 1;
            GHorseDoneStart = 0;
            GPreferences.Options.HorseLen = GCareer.Options.HorseLen;
        }
        break;
    }

    case STATUS_STARTHORSE:
        GHorseClearInput2 = 1;
        GSkater[0]->mJumpInhibit = XFrames + 1;
        if (Activated != 0) SwitchOffPauseMode = 1;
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
                Front_NewThing(__LINE__, STATUS_MEMCARDMENUS);
            }
            else
                Front_NewThing(__LINE__, STATUS_STATS);
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_NewThing(__LINE__, STATUS_DISPLAYGOALS);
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
                    SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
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
                    SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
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
                for (Sint32 i = 0; i < InitialCount; i++)
                {
                    GCareer.Options.LastHighScoreInitials[i] = GCareer.HighScore[Level][GHighScoreLineIndex].Name[i];
                    GPreferences.Options.LastHighScoreInitials[i] = GCareer.HighScore[Level][GHighScoreLineIndex].Name[i];
                }
                GHighScoreLineIndex = NoHighScoreLine;
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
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
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
            }
        }






        if (Activated == 0)
        {
            break;
        }
        GCompoSounded = 0;
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        GHorseWordSounded = 0;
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
            Front_NewThing(__LINE__, STATUS_HIGHSCORE);
            InitStatsSwisch();
            break;
        }
        Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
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
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
            Front_NewThing(__LINE__, STATUS_REALLYMAINMENU);
        }
        // The next heat starts the level again.
        else if (pEHMenu->ChoiceIs(GameText.pNextHeat) != 0)
        {
            SwitchOffPauseMode = 1;
            EndCode = ENDCODE_TWEAKJUMP;
        }
        else if (pEHMenu->ChoiceIs(GameText.pEndComp) != 0)
        {
            WinLoseState = 0;
            Front_NewThing(__LINE__, STATUS_ENDHEATWINLOSE);
        }
        else if (pEHMenu->ChoiceIs(GameText.pWatchReplay) != 0)
        {
            Front_ResetVideoMenus();
            Front_NewThing(__LINE__, STATUS_ENDHEATVIDEOMENU);
        }
        break;



    case STATUS_ENDROUNDMENU:
        if (Front_OnTime < MenuDelay)
        {
            Front_OnTime++;
            break;
        }
        pERMenu->Update();
        if (Activated == 0)
        {
            break;
        }
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        Flash_Fade(SlowFadeFrames, 1);
        if (pERMenu->ChoiceIs(GameText.pQuit) != 0)
        {
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
            Front_NewThing(__LINE__, STATUS_REALLYMAINMENU);
        }
        // The next player skates the same heat, for which the level starts again.
        else if (pERMenu->ChoiceIs(GameText.pNextPlayer) != 0)
        {
            SwitchOffPauseMode = 1;
            EndCode = ENDCODE_TWEAKJUMP;
        }




        // Leaving early goes to the results.
        else if (pERMenu->ChoiceIs(GameText.pEndComp) != 0)
        {
            WinLoseState = 0;
            Front_NewThing(__LINE__, STATUS_ENDHEATWINLOSE);
        }
        else if (pERMenu->ChoiceIs(GameText.pWatchReplay) != 0)
        {
            Front_ResetVideoMenus();
            Front_NewThing(__LINE__, STATUS_ENDHEATVIDEOMENU);
        }
        break;

    case STATUS_ENDGAME: TheCompetition.EndGameLogic(Status, Activated); break;

    case STATUS_ENDHEATWINLOSE: TheCompetition.WinLoseLogic(Status, Activated); break;





























    case STATUS_MEDALSAVE:
        pYesNoMenu->Update();
        if (Activated != 0)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            Flash_Fade(SlowFadeFrames, 1);
            if (pYesNoMenu->ChoiceIs(GameText.pYes) != 0)
            {
                MMU_InitSaveCareerScreen(STATUS_MEDALSAVE, STATUS_ENDINGSCREEN, 0);
                Front_NewThing(__LINE__, STATUS_MEMCARDMENUS);
            }
            else
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            if (GGame == GAME_CAREER && !Competition_InCompetition())
            {
                Front_NewThing(__LINE__, STATUS_DISPLAYGOALS);
            }
            else
            {
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
            }
        }
        break;
















    case STATUS_ENDHEATLADDER:
        TheCompetition.LadderLogic();
        if (Activated != 0)
        {
            if (TheCompetition.LadderFullyDisplayed())
            {
                Video_Stop(SKATER_FIRST);
                GamePaused = 1;
                Redbook_XAStop();
                SFX_StopAll();
                if (TheCompetition.NextPlayer())
                {
                    Front_NewThing(__LINE__, STATUS_ENDROUNDMENU);
                    pERMenu->SetLine(pERMenu->FindEntry(GameText.pNextPlayer));
                }
                else if (TheCompetition.NewHeat())
                {

                    pEHMenu->SetLine(pEHMenu->FindEntry(GameText.pNextHeat));
                    if (!Front_ShowUnlocked(STATUS_ENDHEATMENU)) Front_NewThing(__LINE__, STATUS_ENDHEATMENU);
                }
                else
                {
                    // That was the last heat: the results are next, after anything the
                    // medal has unlocked.



                    WinLoseState = 0;
                    if (!Front_ShowUnlocked(STATUS_ENDHEATWINLOSE))
                    {
                        Front_NewThing(__LINE__, STATUS_ENDHEATWINLOSE);
                    }
                }
            }
            else
            {
                TheCompetition.FullyDisplayLadder();
                SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
            }
        }
        break;


    case STATUS_ENDHEATREPLAY:
        TheCompetition.JudgeLogic();
        if (Front_OnTime >= MenuDelay)
        {
            if (Activated != 0)
            {
                if (TheCompetition.JudgeFullyDisplayed())
                {
                    SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
                    Front_NewThing(__LINE__, STATUS_ENDHEATLADDER);
                    GVideoReplay = ReplayWholeRun;
                    SwitchOffPauseMode = 1;
                    EndCode = ENDCODE_TWEAKJUMP;
                    Video_SortAndMerge();
                }
                else
                {
                    TheCompetition.FullyDisplayJudge();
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
        Front_NewThing(__LINE__, STATUS_ENDHEATREPLAY);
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
                if (GEditedPark)
                {
                    Uint32 Park[2];
                    FileIO_LoadHed();
                    EditorGlobal_LoadModule();
                    EditorGlobal_CallModuleFunction(ED_GENERATE_SAVE_BUFFER, Park);
                    EditorGlobal_UnloadModule();
                    FileIO_UnloadHed();
                    SaveCustomParkBuffer = (char *)Park[0];
                    MMU_InitSaveParkScreen(SaveCustomParkBuffer, Park[1], 0, true);
                    Front_NewThing(__LINE__, STATUS_MEMCARDMENUS);
                }
                else
                {
                    MMU_InitSaveCareerScreen(STATUS_SAVEGAME, STATUS_ENDINGSCREEN, 0);
                    Front_NewThing(__LINE__, STATUS_MEMCARDMENUS);
                }
            }
            else
                Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_NewThing(__LINE__, STATUS_ENDINGSCREEN);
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
        XALEVEL = ((pSoundMenu->ChoiceIs(musicBuf) != 0) || (pSoundMenu->ChoiceIs(trackBuf) != 0)) ? GPreferences.Options.MusicVolume * CareerMusicLevelPerVolume : 0;
        Redbook_XAUpdateVolume();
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
            }
            else if (pSoundMenu->ChoiceIs(trackBuf) != 0)
            {
                Redbook_XANextTrack(-1);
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
            }
            else if (pSoundMenu->ChoiceIs(trackBuf) != 0)
            {
                Redbook_XANextTrack(1);
            }
        }
        if (((pSoundMenu->ChoiceIs(musicBuf) != 0) || (pSoundMenu->ChoiceIs(trackBuf) != 0)) && XALEVEL != 0)
        {
            Redbook_XAPause(false);
        }
        else
            Redbook_XAPause(true);
        if (Activated != 0)
        {
            if (pSoundMenu->ChoiceIs(trackBuf) != 0)
            {
                Redbook_XANextTrack(1);
            }
            else if (pSoundMenu->ChoiceIs(GameText.pBackToMainMenu) != 0)
            {
                GoBack = 1;
            }
        }
        if (GoBack != 0)
        {
            SFX_PlayX(SFX_GOBACK, NormalSoundVolume, 0);
            Front_NewThing(__LINE__, STATUS_PAUSEDMENU);
            Redbook_XAPause(true);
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
        if (Status != STATUS_ENDHEATLADDER)
        {
            Front_NewThing(__LINE__, STATUS_NORMAL);
        }
        delete pPausedMenu;
        pPausedMenu = 0;
        if (EndCode != ENDCODE_PLAYERQUIT && EndCode != ENDCODE_ENDLEVELDOSAVE && EndCode != ENDCODE_ENDLEVELNOSAVE)
        {
            SFX_Unpause();
        }
        GSkater[0]->mJumpInhibit = XFrames + 1;
        if (GSkater[1] != 0)
        {
            GSkater[1]->mJumpInhibit = XFrames + 1;
        }
    }
}

/**
 * Loads a player's skater: a built one that visits from another card, one of
 * the career's built skaters, or a skater of the game in the chosen costume.
 *
 * @param Player      Player whose skater to load.
 * @param SmallModel  Load the models with less detail for two players.
 */
void Front_LoadSkater(Sint32 Player, Sint32 SmallModel)
{
    Sint32 Skater = FrontEnd2_SkaterManager.GetSkaterID(Player);
    if (FrontEnd2_SkaterManager.UsesLoadBufferSlot(Player))
    {
        FrontEnd2_SkaterManager.SwapLoadBuffer(Player);
        Set_Selected_Skater(GetCustomSkaterIndex(Player), Player);
        Sint32 Offset = Spool_GetChecksumOffset(Player, GetCustomSkaterIndex(Player));
        CustomSkaterManager *pManager = new CustomSkaterManager;
        pManager->LoadForEditor(Player, SmallModel, Offset);
        delete pManager;
        GCustomSkater[Player] = Create_InitCustomSkater(Player, Offset, 0, 0, 0, SmallModel);
        GSkaterRegion[Player] = GCustomSkater[Player]->GetRegion();
        FrontEnd2_SkaterManager.SwapLoadBuffer(Player);
    }
    else if (Stats[Skater].Flags & SKATER_CUSTOM)
    {
        CustomSkaterManager *pManager = new CustomSkaterManager;
        Sint32 Offset = Spool_GetChecksumOffset(Player, Skater);
        pManager->LoadForEditor(GetCustomSkaterSlotIndex(Skater), SmallModel, Offset);
        delete pManager;
        GCustomSkater[Player] = Create_InitCustomSkater(GetCustomSkaterSlotIndex(Skater), Offset, 0, 0, 0, SmallModel);
        GSkaterRegion[Player] = GCustomSkater[Player]->GetRegion();
    }
    else if (SmallModel)
    {
        GSkaterRegion[Player] = Spool_GetReducedSkater(Skater_GetCostumeName2(Skater, FrontEnd2_SkaterManager.GetCostumeID(Player)), Player);
    }
    else
    {
        GSkaterRegion[Player] = Spool_GetReducedSkater(GetPSXName(Skater, FrontEnd2_SkaterManager.GetCostumeID(Player)), Player);
    }
}

/**
 * Lets a skater's region use the shared animations.
 *
 * @param Region      Region of the skater.
 * @param AnimRegion  Region of the animation file.
 * @param PatchPSX    Whether the skater's own file is gone, as for built ones.
 */
void Front_PatchAnimRegion(Sint32 Region, Sint32 AnimRegion, Sint32 PatchPSX)
{
    PSXRegion[Region].pHierarchy = PSXRegion[AnimRegion].pHierarchy;
    PSXRegion[Region].pAnimFile = PSXRegion[AnimRegion].pAnimFile;
    PSXRegion[AnimRegion].ppModels = PSXRegion[Region].ppModels;
    if (PatchPSX)
    {
        PSXRegion[Region].pPSX = PSXRegion[AnimRegion].pPSX;
    }
}

/**
 * Reads the pads while loading and tells whether a player wants to go back to
 * the menus: 1 once one has asked for it, 0 before.
 *
 * @param xOnly  Ignore Triangle because only X is offered.
 */
Sint32 Front_CheckBackOut(bool xOnly)
{
    Pad_Update();
    if ((Pad[0].Triangle.Triggered && !xOnly) || SoftReboot())
    {
        BackOut = 1;
        Pad[0].Triangle.Triggered = 0;
    }
    if (GNumberOfPlayers == 2 && ((Pad[1].Triangle.Triggered && !xOnly) || SoftReboot()))
    {
        BackOut = 1;
        Pad[1].Triangle.Triggered = 0;
    }
    return BackOut;
}

/** Vertical blanks counted while a file loads, and while none does. */
Sint32 LoadingTime = 0;
Sint32 ProcessingTime = 0;

/** Both counts for the last level loaded; nothing reads them. */
Sint32 GLoadingTime = 0;
Sint32 GProcessingTime = 0;

/**
 * Loads the level, its sounds and items, and the skaters, and starts them off.
 * Built skaters are loaded before those of the game. A player can go back to the
 * menus while it loads.
 */
void Front_LoadGame(void)
{
    GAllowSmoothCheat = 1;
    LoadingTime = 0;
    ProcessingTime = 0;
    Pad[0].Triangle.Triggered = 0;
    Db_Init(0, 0, true, false);
    LoadingScreen_StartLoading(0);
    if (Video_Loading())
    {
        return;
    }

    if (GAutoTest != 0)
    {
        DumpAutoTest();
    }
    if (GEditedPark)
    {
        Db_Reset();
    }
    TrigFileName = Levels[GLevel].pTRGName;
    Utils_InitialRand(RANDSEED);
    FileIO_SetSectorsPerFrame(LoadingSectorsPerFrame);
    SFX_Init(Skater_GetVab());
    SFX_SpoolInLevelSFX(Levels[GLevel].pVab);
    SFX_SetReverbType(SPU_REV_MODE_OFF);
    FileIO_SetSectorsPerFrame(PlayingSectorsPerFrame);

    Sint32 NumSkaters = GNumberOfPlayers == 2 && GGame != GAME_CONTEST ? 2 : 1;
    GAllowSmoothCheat = 0;
    Sint32 LoadingRegion = NoRegion; // Never set. That a loading picture was in it is a best guess.
    for (Sint32 i = 0; i < NumSkaters; i++)
    {
        if (Stats[Get_Selected_Skater(i != 0)].Flags & SKATER_CUSTOM)
        {
            Front_LoadSkater(i, NumSkaters > 1 && GGame != GAME_HORSE);
        }
    }
    if (LoadingRegion != NoRegion)
    {
        ClearRegion(LoadingRegion, 1, 0);
    }
    for (Sint32 i = 0; i < NumSkaters; i++)
    {
        if (!(Stats[Get_Selected_Skater(i != 0)].Flags & SKATER_CUSTOM))
        {
            Front_LoadSkater(i, NumSkaters > 1 && GGame != GAME_HORSE);
        }
    }
    GAllowSmoothCheat = 1;
    CurrentItemsFileRegion = Spool_PSX("items", FILE_PSX, 0, BIGHEAP);
    CurrentBitsFileRegion = Spool_PSX("bits", FILE_PSX, 0, BIGHEAP);
    CurrentObjFileRegion = NoPSXRegion;
    Spool_Sync();
    if (Levels[GLevel].isCompetition)
    {
        CurrentMedalsFileRegion = Spool_PSX("SkMedals", FILE_PSX, 0, BIGHEAP);
        Spool_Sync();
    }
    if (GEditedPark)
    {
        EditorGlobal_LoadModule();
        EditorGlobal_CallModuleFunction(ED_GENERATE_PARK, 0);
        EditorGlobal_UnloadModule();
        Trig_ParseTRGFile();
        Rail_CreateRails();
        if (GGame == GAME_HORSE)
        {
            Trig_SetRestart(HorseRestarts[GHorseRestart]);
        }
        else
        {
            Trig_SetRestart("HO_1P");
        }
    }
    if (GVideoRestart.NumSkaters)
    {
        Video_ScanAnimations();
    }
    Sint32 AnimRegion = Spool_GetReducedAnim("sk2anim", 1);
    for (Sint32 i = 0; i < NumSkaters; i++)
    {
        Front_PatchAnimRegion(GSkaterRegion[i], AnimRegion, Stats[Get_Selected_Skater(i)].Flags & SKATER_CUSTOM);
    }
    Competition_InCompetition(); // Nothing uses the answer.
    FileIO_SetSectorsPerFrame(LoadingSectorsPerFrame);
    if (GEditedPark == 0)
    {
        Trig_LoadTRG(TrigFileName);
        Trig_InitialParseTRGFile();
        Trig_ParseTRGFile();
        Rail_CreateRails();
    }

    PRE_Init();
    PREMgr->loadPRE("panel.pre", BIGHEAP);
    pScoreSprite = new Sprite2("scorep.bmp", 1, 64, 64);
    pScoreSprite->removeFromMemory();
    pScoreSprite->Shaded = 1;
    pBarSprite = new Sprite2("spec_bar.bmp", 1, 64, 64);
    pBarSprite->removeFromMemory();
    pBarSprite->Shaded = 1;
    pPausedSprite = new Sprite2("paused.bmp", 1, 64, 64);
    pPausedSprite->removeFromMemory();
    pPausedSprite->JustX = JUST_CENTER;
    Panel_Init();
    PREMgr->unloadPRE("panel.pre");
    PRE_Cleanup();
    Bit_Init();
    FileIO_SetSectorsPerFrame(PlayingSectorsPerFrame);
    GAllowSmoothCheat = 0;
    if (BackOut == 0)
    {
        CreateSkatersAndCameras();
        DynamicLogo_Replace();
        Trig_ExecuteRestart();
        GLoadingTime = LoadingTime;
        GProcessingTime = ProcessingTime;
        Pad_ClearAll();
        LoadingScreen_EndLoading();
        if (GEditedPark)
        {
            Uint32 SkyColor = Db_SkyColor;
            Db_Init(0, 0, true, false);
            Db_SkyColor = SkyColor;
            Db_UpdateSky();
        }
        Front_CheckBackOut(false);
    }
}

















































































































































































/**
 * Goes to a screen for something that has just been unlocked: a level, every
 * gap found, a cheat or one of the two levels for finishing the career.
 *
 * @param NextStatus  Screen to go to after that one.
 * @return Whether there was something to show.
 */
bool Front_ShowUnlocked(EPausedStatus NextStatus)
{
    GNextStatus = NextStatus;
    if (Career_StartHighestOpenLevel != Career_HighestOpenLevel(GAME_CAREER) && Career_HighestOpenLevel(GAME_CAREER) < LEVEL_CHOPPER_DROP)
    {
        Career_StartHighestOpenLevel = Career_HighestOpenLevel(GAME_CAREER);
        Front_NewThing(__LINE__, STATUS_NEWLEVEL);
        return true;
    }














    // Finding every gap brings the secret skater.
    if (GEditedPark == 0 && Career_GotAllGaps() && !(GCareer.Unlocked & UNLOCKED_SKATER))
    {
        GCareer.Unlocked |= UNLOCKED_SKATER;
        Career_UnlockCharacter(SKATER_PRIVATE_CARRERA);
        Front_NewThing(__LINE__, STATUS_ALLGAPSFOUND);
        SFX_PlayX(SND_UNLOCKED, NormalSoundVolume, 0);
        return true;
    }







































    // Chopper Drop opens when all skaters of the game but the secret one, and a built
    // one, have three gold medals, and Skate Heaven when they have finished the career.
    bool AllGold = true;
    bool CustomGold = false;
    bool AllFinished = true;
    bool CustomFinished = false;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        SCharacterProgress *pProgress = Career_GetCharacterProgress(i);
        if (Career_GameCleared(i))
        {
            UnlockingSkater = i;
            if (Stats[i].Flags & SKATER_CUSTOM)
            {
                if (!(GCareer.Unlocked & UNLOCKED_CUSTOM_CHEAT))
                {
                    GCareer.Unlocked |= UNLOCKED_CUSTOM_CHEAT;
                    Front_NewThing(__LINE__, STATUS_CHEATUNLOCKED);
                    return true;
                }
            }

















            else if (!(pProgress->NumBronze & CareerCheatGivenBit))
            {
                pProgress->NumBronze |= CareerCheatGivenBit;
                Front_NewThing(__LINE__, STATUS_CHEATUNLOCKED);
                return true;
            }
        }












        if (Stats[i].Flags & SKATER_CUSTOM)
        {
            if (pProgress->NumGold == NUMCOMPETITIONS)
            {
                CustomGold = true;
            }
            if (Career_GameCleared(i))
            {
                CustomFinished = true;
            }
        }
        else if (!(Stats[i].Flags & SKATER_PRIVATE_CARRERA))
        {
            if (pProgress->NumGold != NUMCOMPETITIONS)
            {
                AllGold = false;
            }
            if (!Career_GameCleared(i))
            {
                AllFinished = false;
            }
        }
    }
    if (!CustomFinished)
    {
        AllFinished = false;
    }
    if (!CustomGold)
    {
        AllGold = false;
    }
    if (AllGold && !(GCareer.Unlocked & UNLOCKED_LEVEL_9))
    {
        GCareer.Unlocked |= UNLOCKED_LEVEL_9;
        Front_NewThing(__LINE__, STATUS_CHOPPERDROPUNLOCKED);
        return true;
    }





    if (AllFinished && !(GCareer.Unlocked & UNLOCKED_LEVEL_10))
    {
        GCareer.Unlocked |= UNLOCKED_LEVEL_10;
        Front_NewThing(__LINE__, STATUS_SKATEHEAVENUNLOCKED);
        return true;
    }
    return false;
}




/** Leaves a cheat screen for the next unlock, or for what was to follow it. */
static void Front_LeaveUnlockScreen(void)
{
    if (!Front_ShowUnlocked(GNextStatus))
    {
        Front_NewThing(__LINE__, GNextStatus);
    }
}
