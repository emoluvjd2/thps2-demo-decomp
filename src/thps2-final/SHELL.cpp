// SHELL.cpp -- Cheat codes entered with the buttons of the pads

#include "TYPES.h"
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "SHELL.h"

#include "CAREER.h"
#include "CBRUCE.h"
#include "FRONT.h"
#include "MAIN.h"
#include "PAD.h"
#include "PANEL.h"
#include "PHYSICS.h"
#include "PLAYERS.h"
#include "PSXREGION.h"
#include "STATS.h"

/** The buttons pressed so far, mixed into two numbers. */
Uint32 CheatCheck = 0;
Uint32 CheatCheck1 = 0;

/** Nothing uses these two. */
static DR_TPAGE tpage;
static POLY_F4 pauseBox;

/** Nothing uses this one. */
static Sint32 UnusedState;

/** Money and points given by the cash code. */
static const Sint32 CheatCash = 5000;

/** Score given by the code that ends the run. */
static const Sint32 CheatScore = 100000;

/** Weights of the codes for a fat and a thin skater, out of 100. */
static const Sint32 CheatFatWeight = 150;
static const Sint32 CheatThinWeight = 67;

/**
 * What CheatCheck has become when a code is complete. Some codes have a second
 * number, which CheatCheck1 has to match.
 */
enum ECheatCode {
    CODE_END_RUN = 0x6083C9B6,
    CODE_FASTER = 0xFB29F028,
    CODE_DOUBLE_MOON = 0x943ED118,
    CODE_JET_PACK = 0x5DF28F1E,
    CODE_CLEAR_GAME_WITH_EVERYONE = 0xA8A606AD,
    CODE_CASH = 0x0517F426,
    CODE_FAT = 0x33523575,
    CODE_THIN = 0xC0A8F966,
    CODE_30 = 0x70153315,
    CODE_LEVEL_SELECT = 0x8112BF6A,
    CODE_STATS_13 = 0x763A0DAE,
    CODE_MOON_PHYSICS = 0x87AE8F70,
    CODE_BIG_HEAD = 0xDEBF473A,
    CODE_LEVEL_FLIP = 0xA3E2DCE2,
    CODE_STUD = 0xA9411EE9,
    CODE_STATS_5 = 0x5B445BB0,
    CODE_STATS_6 = 0xF4301A14,
    CODE_STATS_7 = 0x17B941B1,
    CODE_STATS_8 = 0x522A8B6C,
    CODE_STATS_9 = 0xAB93B12C,
    CODE_SKIP_TO_RESTART = 0x39BEDF78,
    CODE_KID = 0xC0998C91,
    CODE_CLEAR_GAME = 0x2AB86343,
    CODE_ALL_GAPS = 0xB130BFC4,
    CODE_PERFECT_BALANCE = 0x5EE13E0D,
    CODE_SLOW_NIC = 0x6DC02D1E,
    CODE_WIREFRAME = 0x209FB3AD,
    CODE_SMOOTH = 0x0E2B0DC3,
    CODE_SKATE_TEAM = 0x9B70C632,
    CODE_ALL_SKATERS = 0x317F1F9D,
    CODE_SIM = 0x31E3487B,
    CODE_ALWAYS_SPECIAL = 0x46F27698,
    CODE_DISCO = 0x2B85A8DF,
    CODE_BLOOD = 0x45A930EF,
    CODE_BIG_SCORE = 0xD7DDA9E0
};

/** The second numbers. */
enum ECheatCode1 {
    CODE1_DOUBLE_MOON = 0xDDBA0D98,
    CODE1_JET_PACK = 0x20C49738,
    CODE1_CLEAR_GAME_WITH_EVERYONE = 0x8786EF73,
    CODE1_FAT = 0x34AB2931,
    CODE1_THIN = 0xDFA4B839,
    CODE1_LEVEL_SELECT = 0x1A348CCC,
    CODE1_LEVEL_FLIP = 0x7A6115CE,
    CODE1_SKIP_TO_RESTART = 0xACAE70A1,
    CODE1_CLEAR_GAME = 0xE94E5FA1,
    CODE1_ALL_GAPS = 0x7CFF03F2,
    CODE1_ALL_SKATERS = 0x553DC48B,
    CODE1_BIG_SCORE = 0x8F37160D
};

/** Mix a button into the two numbers of the buttons pressed so far. */
void frug(Uint32 n, Uint32 n1)
{
    CheatCheck ^= n;
    CheatCheck = (CheatCheck << 1) ^ (CheatCheck >> 31);
    CheatCheck *= 521;

    CheatCheck1 ^= n1;
    CheatCheck1 ^= CheatCheck >> 8;
    CheatCheck1 = (CheatCheck1 << 1) ^ (CheatCheck1 >> 31);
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
 * Mix the button just pressed on the first pad into the numbers of the code
 * being entered, and carry out the code if it is complete.
 *
 * @param inGame  Whether a level is being played.
 * @return 1 if a code was completed, or 0.
 */
Sint32 Shell_DoCheatProcessing(Sint32 inGame)
{
    Sint32 found = 1;

    if (Pad[0].Up.Triggered)
        frug(0x01234567, 0x34859F3A);
    else if (Pad[0].Right.Triggered)
        frug(0xAB432901, 0x88D3A109);
    else if (Pad[0].Down.Triggered)
        frug(0x776643D1, 0x0901D3E8);
    else if (Pad[0].Left.Triggered)
        frug(0x93FE1682, 0x92551072);
    else if (Pad[0].Triangle.Triggered)
        frug(0x31415926, 0x7720DE42);
    else if (Pad[0].Circle.Triggered)
        frug(0xDEADBEEF, 0xFE3010F3);
    else if (Pad[0].X.Triggered)
        frug(0xB87610DB, 0xDE098401);
    else if (Pad[0].Square.Triggered)
        frug(0x03185332, 0x80FE4187);
    else
        return 0;

    switch (CheatCheck)
    {
    // End the run with a fixed score.
    case CODE_END_RUN:
        if (inGame)
        {
            Front_SwitchOnEndLevelMenu();
            GSkater[0]->mPanelData.mTotalScore = CheatScore;
            GState = RUN_ENDING;
            GSpin = 1;
            GSkater[0]->mPanelData.mTQStack = 0;
        }
        break;
    case CODE_FASTER: Cheat_Faster ^= 1; break;
    case CODE_DOUBLE_MOON:
        if (CheatCheck1 == CODE1_DOUBLE_MOON) Cheat_DoubleMoon ^= 1;
        break;
    case CODE_JET_PACK:
        if (CheatCheck1 == CODE1_JET_PACK) Cheat_JetPack ^= 1;
        break;
    case CODE_CLEAR_GAME_WITH_EVERYONE:
        if (CheatCheck1 == CODE1_CLEAR_GAME_WITH_EVERYONE) Career_ClearGameWithEveryone();
        break;
    case CODE_CASH:
    {
        SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
        pProgress->CareerEarnings += CheatCash;
        pProgress->Cash += CheatCash;
        break;
    }
    case CODE_FAT:
        if (CheatCheck1 == CODE1_FAT && inGame)
        {
            GSkater[0]->Fatten(CheatFatWeight, 0, OrdinaryBuild);
            if (GSkater[1]) GSkater[1]->Fatten(CheatFatWeight, 0, OrdinaryBuild);
        }
        break;
    case CODE_THIN:
        if (CheatCheck1 == CODE1_THIN && inGame)
        {
            GSkater[0]->Fatten(CheatThinWeight, 0, OrdinaryBuild);
            if (GSkater[1]) GSkater[1]->Fatten(CheatThinWeight, 0, OrdinaryBuild);
        }
        break;
    case CODE_30: Cheat_30 ^= 1; break;
    case CODE_LEVEL_SELECT:
        if (CheatCheck1 == CODE1_LEVEL_SELECT) Cheat_LevelSelect ^= 1;
        break;
    case CODE_STATS_13: ToggleStatsOverride(13); break;
    case CODE_MOON_PHYSICS: Career_ToggleCheat(CHEAT_MOON_PHYSICS, 0); break;
    case CODE_BIG_HEAD: Career_ToggleCheat(CHEAT_BIG_HEAD, inGame != 0); break;
    case CODE_LEVEL_FLIP:
        if (CheatCheck1 == CODE1_LEVEL_FLIP) Career_ToggleCheat(CHEAT_LEVEL_FLIP, 0);
        break;
    case CODE_STUD: Career_ToggleCheat(CHEAT_STUD, 0); break;
    case CODE_STATS_5: ToggleStatsOverride(5); break;
    case CODE_STATS_6: ToggleStatsOverride(6); break;
    case CODE_STATS_7: ToggleStatsOverride(7); break;
    case CODE_STATS_8: ToggleStatsOverride(8); break;
    case CODE_STATS_9: ToggleStatsOverride(9); break;
    case CODE_SKIP_TO_RESTART:
        if (CheatCheck1 == CODE1_SKIP_TO_RESTART) Career_ToggleCheat(CHEAT_SKIP_TO_RESTART, inGame != 0);
        break;
    case CODE_KID: Career_ToggleCheat(CHEAT_KID, inGame != 0); break;
    case CODE_CLEAR_GAME:
        if (CheatCheck1 == CODE1_CLEAR_GAME && GGame == GAME_CAREER) Career_ClearGame(Get_Selected_Skater(0));
        break;
    // Find every gap of every level.
    case CODE_ALL_GAPS:
        if (CheatCheck1 == CODE1_ALL_GAPS)
        {
            for (Sint32 level = 0; level < GapLevelCount; level++)
            {
                for (Sint32 word = 0; word < NUMGAPWORDS; word++)
                    GCareer.GapMask[level][word] = 0xFFFFFFFF;
            }
        }
        break;
    case CODE_PERFECT_BALANCE: Career_ToggleCheat(CHEAT_PERFECT_BALANCE, 0); break;
    case CODE_SLOW_NIC: Career_ToggleCheat(CHEAT_SLOW_NIC, 0); break;
    case CODE_WIREFRAME: Career_ToggleCheat(CHEAT_WIREFRAME, 0); break;
    case CODE_SMOOTH: Career_ToggleCheat(CHEAT_SMOOTH, 0); break;
    case CODE_SKATE_TEAM: Cheat_SkateTeam ^= 1; break;
    // Open every skater, with every costume.
    case CODE_ALL_SKATERS:
        if (CheatCheck1 == CODE1_ALL_SKATERS && !inGame)
        {
            for (Sint32 i = 0; i < SkaterStatsCount; i++)
            {
                Stats[i].Available = 1;
                if (Stats[i].Flags & SKATER_COSTUME3_LOCKED) Stats[i].Flags &= ~SKATER_COSTUME3_LOCKED;
                if (Stats[i].Flags & SKATER_COSTUME4_LOCKED) Stats[i].Flags &= ~SKATER_COSTUME4_LOCKED;
            }
        }
        break;
    case CODE_SIM: Career_ToggleCheat(CHEAT_SIM, 0); break;
    case CODE_ALWAYS_SPECIAL: Career_ToggleCheat(CHEAT_ALWAYS_SPECIAL, 0); break;
    case CODE_DISCO: Career_ToggleCheat(CHEAT_DISCO, 0); break;
    case CODE_BLOOD: Cheat_Blood ^= 1; break;
    case CODE_BIG_SCORE:
        if (CheatCheck1 == CODE1_BIG_SCORE) Cheat_BigScore ^= 1;
        break;
    default: found = 0; break;
    }
    return found;
}
