// SHELL.cpp -- Cheat codes entered with the buttons of the pads

#include "TYPES.h"
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "SHELL.h"
#include "CAREER.h"
#include "CBRUCE.h"
#include "FRONT.h"
#include "MAIN.h"
#include "EDITORGLOBAL.h"
#include "ENVIROLIST.h"
#include "PAD.h"
#include "PANEL.h"
#include "PHYSICS.h"
#include "PLAYERS.h"
#include "TRICKOB.h"
#include "RFRONT.h"
#include "UTILS.h"
#include <STDIO.H>
#include "PSXREGION.h"
#include "STATS.h"
#include <STDDEF.H>

/** The buttons pressed so far, mixed into one number. */
Uint32 CheatCheck = 0;

/** Nothing uses these two. */
static DR_TPAGE tpage;
static POLY_F4 pauseBox;

/** Never used; its name is a best guess. */
static Sint32 UnusedState;

/** Weights of the codes for a fat and a thin skater, out of 100. */
static const Sint32 CheatFatWeight = 150;
static const Sint32 CheatThinWeight = 67;

/** Score of a run that a code ends. */
static const Sint32 CheatWinScore = 150000;
/** Money that a code gives to the skater of the career. */
static const Sint32 CheatCash = 2000;

/** What CheatCheck has become when a code is complete. */
enum ECheatCode {
    CODE_STATS_13 = 0x02647941,
    CODE_FPS = 0x03991E38,
    CODE_VIDEO_TO_DISK = 0x06CA00B4,
    CODE_WIN_RUN = 0x0F245051,
    CODE_STATS_7 = 0x17B941B1,
    CODE_END_RUN = 0x34A3362F,
    CODE_CLEAR_CAREER = 0x3B19A9D7,
    CODE_BLOOD = 0x45A930EF,
    CODE_PANEL = 0x4A10BE62,
    CODE_GAME_INFO = 0x51B08439,
    CODE_STATS_8 = 0x522A8B6C,
    CODE_ALWAYS_SPECIAL = 0x582F10DE,
    CODE_STATS_5 = 0x5B445BB0,
    CODE_FLIP_SCREEN = 0x627B8619,
    CODE_THIN = 0x63056692,
    CODE_ALL_SKATERS = 0x64121F7B,
    CODE_PERFECT_BALANCE = 0x723A98AC,
    CODE_DISCO = 0x79C52917,
    CODE_SLOW_MO = 0x89C85AE7,
    CODE_SCREEN_SHOTS = 0x8CED399A,
    CODE_30 = 0x9030082C,
    CODE_AUTO_TEST = 0x9A40C6BC,
    CODE_STATS_9 = 0xAB93B12C,
    CODE_LEVEL_SELECT = 0xB03D3E66,
    CODE_RESTART_SKIP = 0xB2C4AD35,
    CODE_BIG_SCORE = 0xB3887263,
    CODE_CLEAR_EVERY_CAREER = 0xBAA46C96,
    CODE_LIGHT = 0xBE5E5072,
    CODE_CASH = 0xC19EDB4F,
    CODE_EDITOR = 0xC62C73F7,
    CODE_SCREEN_SHOTS_2 = 0xC8488025,
    CODE_STATS_3 = 0xE1B9395C,
    CODE_STUD = 0xE6AA4EAD,
    CODE_FAT = 0xEA1B5AFB,
    CODE_STATS_6 = 0xF4301A14,
    CODE_KID = 0xFA5D685A
};

/**
 * Mix a button into the number of the buttons pressed so far.
 *
 * @param n  Constant that stands for the button.
 */
void frug(Uint32 n)
{
    CheatCheck ^= n;
    CheatCheck = (CheatCheck << 1) ^ (CheatCheck >> 31);
    CheatCheck *= 521;
    CheatCheck += arccos(CheatCheck);
}

/** Give every skater statistic one value, or the skater's own again. */
static inline void ToggleStatsOverride(Sint32 value)
{
    if (Cheat_StatsOverride == value)
        Cheat_StatsOverride = 0;
    else
        Cheat_StatsOverride = value;
}

/**
 * Mix the button just pressed on the first pad into the number of the code
 * being entered, and carry out the code if it is complete.
 *
 * @param inGame  Whether a game is being played; some codes work only then.
 * @return 1 if a code was completed, or 0.
 */
Sint32 Shell_DoCheatProcessing(Sint32 inGame)
{
    Sint32 completed = 1;

    if (Pad[0].Up.Triggered)
        frug(0x01234567);
    else if (Pad[0].Right.Triggered)
        frug(0xAB432901);
    else if (Pad[0].Down.Triggered)
        frug(0x776643D1);
    else if (Pad[0].Left.Triggered)
        frug(0x93FE1682);
    else if (Pad[0].Triangle.Triggered)
        frug(0x31415926);
    else if (Pad[0].Circle.Triggered)
        frug(0xDEADBEEF);
    else if (Pad[0].X.Triggered)
        frug(0xB87610DB);
    else if (Pad[0].Square.Triggered)
        frug(0x03185332);
    else
        return 0;

    switch (CheatCheck)
    {
    case CODE_GAME_INFO: Cheat_GameInfo ^= 1; break;
    // End the run at once with a score that is hard to beat.
    case CODE_WIN_RUN:
        if (inGame)
        {
            Front_SwitchOnEndLevelMenu();
            GSkater[0]->mPanelData.mTotalScore = CheatWinScore;
            GState = RUN_ENDING;
            GSpin = 1;
            GSkater[0]->mPanelData.mTQStack = 0;
        }
        break;
    case CODE_CLEAR_EVERY_CAREER: Career_ClearGameWithEveryone(); break;
    case CODE_CASH:
    {
        SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
        pProgress->CareerEarnings += CheatCash;
        pProgress->Cash += CheatCash;
        break;
    }
    case CODE_FAT:
        if (inGame) GSkater[0]->Fatten(CheatFatWeight, 0);
        break;
    case CODE_THIN:
        if (inGame) GSkater[0]->Fatten(CheatThinWeight, 0);
        break;
    case CODE_SLOW_MO: Cheat_SlowMo ^= 1; break;
    case CODE_FLIP_SCREEN: Cheat_FlipScreen ^= 1; break;
    case CODE_30: Cheat_30 ^= 1; break;
    case CODE_STATS_5: ToggleStatsOverride(5); break;
    case CODE_STATS_6: ToggleStatsOverride(6); break;
    case CODE_STATS_7: ToggleStatsOverride(7); break;
    case CODE_STATS_8: ToggleStatsOverride(8); break;
    case CODE_STATS_9: ToggleStatsOverride(9); break;
    case CODE_LEVEL_SELECT: Cheat_LevelSelect ^= 1; break;
    case CODE_STATS_13: ToggleStatsOverride(13); break;
    case CODE_RESTART_SKIP: Career_ToggleCheat(CHEAT_SKIP_TO_RESTART, inGame != 0); break;
    case CODE_KID: Career_ToggleCheat(CHEAT_KID, inGame != 0); break;
    case CODE_CLEAR_CAREER:
        if (GGame == GAME_CAREER) Career_ClearGame(Get_Selected_Skater(0));
        break;
    case CODE_PERFECT_BALANCE: Career_ToggleCheat(CHEAT_PERFECT_BALANCE, 0); break;
    case CODE_ALWAYS_SPECIAL: Career_ToggleCheat(CHEAT_ALWAYS_SPECIAL, 0); break;
    case CODE_STUD: Career_ToggleCheat(CHEAT_STUD, 0); break;
    case CODE_PANEL: Cheat_PanelOn ^= 1; break;
    case CODE_SCREEN_SHOTS: Cheat_ScreenShots ^= 1; break;
    case CODE_FPS: Cheat_FPS ^= 1; break;
    // End the run in a moment.
    case CODE_END_RUN:
        if (inGame) ((CBruce *)MechList)->mPlayTime = Xblanks + 10;
        break;
    case CODE_STATS_3: ToggleStatsOverride(3); break;
    case CODE_BLOOD: Cheat_Blood ^= 1; break;
    case CODE_BIG_SCORE: Cheat_BigScore ^= 1; break;
    case CODE_VIDEO_TO_DISK:
        VideoToDisk ^= 1;
        if (VideoToDisk)
            printf("Videos will be saved to disk\n");
        else
            printf("Videos will be saved to memory card\n");
        break;
    case CODE_SCREEN_SHOTS_2: Cheat_ScreenShots ^= 2; break;
    case CODE_LIGHT:
        Cheat_Light ^= 1;
        Cheat_ScreenShots = Cheat_Light;
        break;
    case CODE_AUTO_TEST: GAutoTest ^= 1; break;
    // Let every skater be chosen, in all clothes.
    case CODE_ALL_SKATERS:
        if (!inGame)
        {
            for (Sint32 i = 0; i < SkaterStatsCount; i++)
            {
                Stats[i].Available = 1;
                if (Stats[i].Flags & SKATER_COSTUME3_LOCKED) Stats[i].Flags &= ~SKATER_COSTUME3_LOCKED;
                if (Stats[i].Flags & SKATER_COSTUME4_LOCKED) Stats[i].Flags &= ~SKATER_COSTUME4_LOCKED;
            }
        }
        break;
    // Light everything that can be tricked on, and score it all.
    case CODE_DISCO:
        Cheat_Disco ^= 1;
        if (inGame)
        {
            for (Item *pItem = EnviroList; pItem != 0; pItem = pItem->NextItem)
            {
                if (Cheat_Disco) TrickOb_TrickedOnItem(pItem, GSkater[0], Rnd(1000) + 1000);
            }
        }
        break;
    case CODE_EDITOR: GShowEditorResources ^= 1; break;
    default: completed = 0; break;
    }
    return completed;
}
