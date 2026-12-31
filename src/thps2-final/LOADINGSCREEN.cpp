// LOADINGSCREEN.cpp -- The picture, text and progress bar shown while a level loads.

#include "TYPES.h"
#include <STDLIB.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "LOADINGSCREEN.h"
#include "CAREER.h"
#include "DB.h"
#include "DBAPI.h"
#include "DEMOTIMER.h"
#include "FONTTOOLS.h"
#include "FRONT.h"
#include "FRONTEND2STATE.h"
#include "GLEVEL.h"
#include "IMAGE.h"
#include "M3DMATHS.h"
#include "EDITORGLOBAL.h"
#include "MAIN.h"
#include "MEM.h"
#include "PAD.h"
#include "RFRONT.h"
#include "SFX.h"
#include "STATS.h"
#include "UTILS.h"
#include "VIDEO.h"

/** Places of the text and the prompt, and place and size of the progress bar. */
enum {
    LoadingTitleY = 60,
    LoadingFirstLineY = 90,
    LoadingLineHeight = 15,
    LoadingTextScale = 0x1100,
    /** Vertical blanks from one flash of the prompt to the next, and those it is shown for. */
    LoadingPromptPeriod = 96,
    LoadingPromptShown = 85,
    LoadingBarTop = 210,
    LoadingBarWidth = 200,
    LoadingBarHeight = 3
};

/** When loading started, in vertical blanks. */
Uint32 StartVblanks = 0;
/** How far loading has got, the same a step before, and the whole, in blanks. */
Uint32 TotalProgress = 0;
Uint32 OldTotalProgress = 0;
Uint32 TotalSize = 0;
/** Whether the progress bar is being drawn. */
Sint32 GaugeOn = 0;
/** For the pictures that have their text in them. */
char *pNoText[] = {""};

/**
 * Draw a picture with a title, lines of text and the prompt over it, into both
 * screen buffers. Only the second one gets the prompt.
 */
void LoadingScreen_Text(char *picture, char **lines, Uint8 prompt)
{
    Font titleFont;
    Font textFont;

    bool titleLoaded = FontManager::IsFontLoaded("s2font1.fnt");
    if (!titleLoaded) FontManager::LoadFont("s2font1.fnt");
    titleFont = *FontManager::GetFont("s2font1.fnt");
    titleFont.JustX = JUST_CENTER;
    titleFont.JustY = JUST_TOP;
    titleFont.Shadow = true;
    titleFont.SpaceX = 3;
    titleFont.Scale = NormalTextScale;
    titleFont.SpaceY = 1;
    titleFont.ShadowDx = 2;
    titleFont.ShadowDy = 2;
    titleFont.R = 128;
    titleFont.G = 128;
    titleFont.B = 150;

    bool textLoaded = FontManager::IsFontLoaded("s2skata1.fnt");
    if (!textLoaded) FontManager::LoadFont("s2skata1.fnt");
    textFont = *FontManager::GetFont("s2skata1.fnt");
    textFont.JustX = JUST_LEFT;
    textFont.JustY = JUST_TOP;
    textFont.Shadow = true;
    textFont.SpaceX = 3;
    textFont.Scale = LoadingTextScale;
    textFont.SpaceY = 1;
    textFont.ShadowDx = 2;
    textFont.ShadowDy = 1;
    textFont.R = 175;
    textFont.G = 175;
    textFont.B = 175;

    Sprite2 *background = new Sprite2(picture, 1, 0, 0);
    Sprite2 *button;
    switch (prompt)
    {
    case LOADINGPROMPT_XONLY: button = new Sprite2("s2press3.bmp", 1, 0, 0); break;
    case LOADINGPROMPT_BACKOUTONLY: button = new Sprite2("s2press2.bmp", 1, 0, 0); break;
    default: button = new Sprite2("s2pressx.bmp", 1, 0, 0); break;
    }
    background->removeFromMemory();

    for (Sint32 pass = 0; pass < 2; pass++)
    {
        Db_FlipClear();
        CalcPolyBufferEnd();
        if (pass == 1) button->draw(SCREENWIDTH / 2 - button->screenWidth() / 2, 213, 0);

        Sint32 y = LoadingTitleY;
        for (char **line = lines; **line != 0; line++)
        {
            if (y == LoadingTitleY)
            {
                titleFont.draw(SCREENWIDTH / 2, y, *line, 0);
                y = LoadingFirstLineY;
            }
            else
            {
                textFont.draw(26, y, *line, 0);
                y += LoadingLineHeight;
            }
        }
        background->draw(0, 0, 0);
        DrawSync(0);
        Pause(1);
        Db_DisplayDraw();
    }

    delete button;
    delete background;
    if (!titleLoaded) FontManager::UnloadFont("s2font1.fnt");
    if (!textLoaded) FontManager::UnloadFont("s2skata1.fnt");
}

/** Green of the bar, which stays 0. */
Uint32 LoadingBar_Green = 0;

/** Nothing uses this one. */
static Uint32 UnusedBarColor = 0;

/** Place of the bar on the screen. */
Sint32 LoadingBar_X;
Sint32 LoadingBar_Y;
Sint32 LoadingBar_W;
Sint32 LoadingBar_H;

/** Clear the bar's place and start filling it over a number of seconds. */
static void StartGauge(Sint32 seconds, Sint32 y, Sint32 width, Sint32 height)
{
    RECT rect;

    GaugeOn = 1;
    LoadingBar_W = width;
    LoadingBar_X = SCREENWIDTH / 2 - width / 2;
    LoadingBar_Y = y;
    LoadingBar_H = height;
    TotalProgress = 0;
    TotalSize = seconds * FramesPerSecond;
    StartVblanks = Vblanks;
    rect.x = LoadingBar_X;
    rect.y = LoadingBar_Y;
    rect.w = LoadingBar_W;
    rect.h = LoadingBar_H;
    ClearImage(&rect, 0, 0, 0);
}

/** Stop the progress bar where it stands. */
void LoadingScreen_GaugeOff(void)
{
    GaugeOn = 0;
}

/**
 * Draw the progress bar for the time that has gone by. It is full after the time
 * that StartGauge was given, also when loading takes longer. The blue bar is for
 * a time of zero, which no screen asks for.
 */
void LoadingScreen_UpdateProgress(void)
{
    RECT rect;

    if (BackOut || !GaugeOn) return;
    TotalProgress = Vblanks - StartVblanks;
    if (TotalProgress > TotalSize) TotalProgress = TotalSize;
    rect.x = LoadingBar_X;
    rect.y = LoadingBar_Y;
    rect.w = 0; // Set again below in both cases.
    rect.h = LoadingBar_H;
    if (TotalSize == 0 || TotalProgress > TotalSize)
    {
        rect.w = LoadingBar_W;
        ClearImage(&rect, 0, 0, 255);
    }
    else
    {
        rect.w = LoadingBar_W * TotalProgress / TotalSize;
        ClearImage(&rect, 150, LoadingBar_Green, 0);
    }
    LoadingBar_Green = 0;
}

/**
 * Draw the progress bar. The slower one adds the time since the last call to the
 * whole, less two blanks, so that the bar hardly moves while rails are made.
 */
void LoadingScreen_UpdateProgressForRailGeneration(bool slower)
{
    LoadingScreen_UpdateProgress();
    if (slower && TotalProgress > OldTotalProgress)
    {
        TotalSize += TotalProgress - OldTotalProgress - 2;
    }
    OldTotalProgress = TotalProgress;
}

/** Copy the picture without its progress bar over the one with it. */
void LoadingScreen_RemoveBar(void)
{
    RECT rect;

    rect.x = LoadingBar_X;
    rect.y = LoadingBar_Y + DbFrameBufferHeight;
    rect.w = LoadingBar_W;
    rect.h = LoadingBar_H;
    unsigned long *image = (unsigned long *)Mem_New(rect.w * rect.h * 2, SMALLHEAP, 1);
    DrawSync(0);
    StoreImage(&rect, image);
    DrawSync(0);
    rect.y -= DbFrameBufferHeight;
    LoadImage(&rect, image);
    DrawSync(0);
    Mem_Delete(image);
}

/** What the prompt under the picture asks for, one of ELoadingPrompt. */
Uint8 gLoadingPromptStyle;

/**
 * Show the loading screen of the level and game about to start, and the bar with
 * the seconds that kind of level takes to load.
 */
void LoadingScreen_StartLoading(Uint8 prompt)
{
    gLoadingPromptStyle = prompt;
    BackOut = 0;
    if (FrontEnd2_GoingIntoEditor)
    {
        LoadingScreen_Text("load_fre.bmp", pLevelEditorPlayText, LOADINGPROMPT_XONLY);
        StartGauge(10, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
    }
    else if (DemoTimer || GVideoRestart.NumSkaters != 0)
    {
        LoadingScreen_Text("loadingt.bmp", pNoText, LOADINGPROMPT_BACKOUT);
        if (Abs(GVideoRestart.NumSkaters) == 1)
            StartGauge(12, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
        else
            StartGauge(17, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
    }
    else if (GGame != GAME_CAREER || Levels[GLevel].isCompetition)
    {
        if (FrontEnd2_PlayFromEditor)
        {
            LoadingScreen_Text("load_fre.bmp", pLoadingTestPlayText, prompt);
            StartGauge(16, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
        }
        else if (Levels[GLevel].isCompetition && GGame == GAME_CAREER)
        {
            switch (GLevel)
            {
            case LEVEL_MARSEILLE: LoadingScreen_Text("s2bgd7.bmp", pNoText, prompt); break;
            case LEVEL_SKATESTREET: LoadingScreen_Text("s2bgd8.bmp", pNoText, prompt); break;
            case LEVEL_BULLRING: LoadingScreen_Text("s2bgd9.bmp", pNoText, prompt); break;
            }
            StartGauge(13, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
        }
        else
        {
            switch (GGame)
            {
            case GAME_PRACTICE:
            case GAME_MULTI_FREE_SKATE: LoadingScreen_Text("load_fre.bmp", pLoadingPracticeText, LOADINGPROMPT_BACKOUT); break;
            case GAME_SINGLE: LoadingScreen_Text("load_sin.bmp", pLoadingSingleText, LOADINGPROMPT_BACKOUT); break;
            case GAME_TRICK: LoadingScreen_Text("load_trk.bmp", pLoadingTrickText, LOADINGPROMPT_BACKOUT); break;
            case GAME_HORSE: LoadingScreen_Text("load_hor.bmp", pLoadingHorseText, LOADINGPROMPT_BACKOUT); break;
            case GAME_GRAFFITI: LoadingScreen_Text("loadingg.bmp", pLoadingGraffitiText, LOADINGPROMPT_BACKOUT); break;
            case GAME_TAG: LoadingScreen_Text("load_tag.bmp", pLoadingTagText, LOADINGPROMPT_BACKOUT); break;
            case GAME_CONTEST: LoadingScreen_Text("load_con.bmp", pLoadingContestText, LOADINGPROMPT_BACKOUT); break;
            }
            if (GEditedPark)
                StartGauge(17, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
            else
                StartGauge(13, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
        }
    }
    else
    {
        if (GLevel == LEVEL_CHOPPER_DROP)
        {
            LoadingScreen_Text("s2bgd12.bmp", pNoText, LOADINGPROMPT_BACKOUT);
        }
        else if (GLevel == LEVEL_SKATE_HEAVEN)
        {
            LoadingScreen_Text("s2bgd11.bmp", pNoText, LOADINGPROMPT_BACKOUT);
        }
        else
        {
            if (FrontEnd2_PressXOnly) prompt = LOADINGPROMPT_XONLY;
            Career_LoadingScreen(prompt);
        }
        StartGauge(13, LoadingBarTop, LoadingBarWidth, LoadingBarHeight);
    }
}

/**
 * Take the bar away and wait for a button, except for a replay and in the
 * automatic test.  The prompt blinks meanwhile: the two screen buffers differ in
 * it.  Then fade, unless the player backs out.
 */
void LoadingScreen_EndLoading(void)
{
    LoadingScreen_GaugeOff();
    if (!Cheat_AutoTest && GVideoRestart.NumSkaters == 0)
    {
        LoadingScreen_RemoveBar();
        Sint32 frame = 0;
        Db_FlipScreens();
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        while (true)
        {
            if (gLoadingPromptStyle != LOADINGPROMPT_BACKOUTONLY && (Pad[0].X.Triggered || (Pad[1].X.Triggered && GNumberOfPlayers == 2)))
            {
                SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
                break;
            }
            if (Front_CheckBackOut(gLoadingPromptStyle == LOADINGPROMPT_XONLY || FrontEnd2_PressXOnly))
            {
                SFX_PlayX(SND_BOX_BACK, NormalSoundVolume, 0);
                return;
            }
            frame++;
            if (frame >= LoadingPromptPeriod) frame = 0;
            Pause(1);
            Pad_Update();
            if (frame == 0 || frame == LoadingPromptShown) Db_FlipScreens();
        }
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }
    Utils_StartFade(52, FADE_SQUARES);
}
