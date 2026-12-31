// FRONTEND2.cpp -- The loop through the menu screens, starting levels from them, the
// menu music, and starting the game over.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "PAD.h"
#include "RFRONT.h"
#include "MAIN.h"
#include "DEMOTIMER.h"
#include "DEMONAME.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "CAREER.h"
#include "COMPETITION.h"
#include "CCOMPETITION.h"
#include "SKATERVAB.h"
#include "INIT.h"
#include "STARTSCREEN.h"
#include "SVIEWPORT.h"
#include "SPOOLER.h"
#include "SPOOL.h"
#include "EDITORGLOBAL.h"
#include "PREAPI.h"
#include "PRE.h"
#include "PREMGR.h"
#include "DBAPI.h"
#include "UTILS.h"
#include "RELOC.h"
#include "REDBOOK.h"
#include "TRIG.h"
#include "STATS.h"
#include "STATSTABLE.h"
#include "LOCALTXT.h"
#include "FRONTFLOWSTATE.h"
#include "FRONTSTATUS.h"
#include "MEM.h"
#include "MEMCARD.h"
#include "PLAYERS.h"
#include "MENU.h"
#include "DIALOGBOX.h"
#include "IMAGE.h"
#include "SCREENTOOLS.h"
#include "CREDITSLINE.h"
#include "TRICKDATABASE.h"
#include "SCHARACTERPROGRESS.h"
#include "GAMEFMV.h"
#include "CUSTOMSKATER.h"
#include "LOADINGSCREEN.h"
#include "FRONTSCREENS.h"
#include "CREATE.h"
#include "CHARACTEREDITOR.h"
#include "CREATETEXTURESETDATABASE.h"
#include "EQUIPSEL.h"
#include "FRONTEND2STATE.h"
#include "FRONTEND2.h"

/** Polygon buffer sizes: for the menus, and for screens that load a lot themselves. */
enum { FRONTEND_POLYBUFFER = 40000, CREDITS_POLYBUFFER = 60000, EDITOR_POLYBUFFER = 101000 };

/** Vertical blanks that Select and Start are held before the game starts over. */
static const Sint32 SoftRebootTime = 220;

Sint32 FrontEnd2_PressXOnly = 0;
Sint32 FrontEnd2_ParkEditorRunning = 0;
Sint32 GReturnFromOptionsToMM = 0;
Sint32 GPlayerSelectStartsWithConfigMenu = 0;
Sint32 FrontEnd2_PlayFromEditor = 0;
Sint32 FrontEnd2_GoingIntoEditor = 0;

/** Nothing uses this one. */
static Sint32 UnusedState1 = 0;

Sint32 FrontEnd2_MusicLoopVoice = NoMusicLoop;

/** Nothing uses this one. */
static Sint32 UnusedState2 = 0;

Sint32 FrontEnd2_AutoloadCareer = 1;
Sint32 FrontEnd2_FirstCareerEver = 1;
CreateTextureSetDatabase *FrontEnd2_TextureSetDatabase = 0;
Sint32 FrontEnd2_CustomSkaterEditorState = 0;

/** Whether the game is to start over, and since when the buttons for it are held. */
static Sint32 SoftRebooting = 0;
Sint32 ExitingToHoffman = 0;
static Sint32 HoldStartTime = 0;

/** Part of the screen in which the skater being built stands. */
SViewport CreateViewport1 = {342, 120, 171, 0, DefaultHither, DefaultYon, FullViewTanHalf, 0, 0, 0};
SViewport *pViewport = &CreateViewport1;
Sint32 SelectedSet = 0;
Sint32 SelectedDeck = 0;
DeckMap DeckDisplay::sMap[DECKS_ON_SCREEN] = {
    {0, 0xF058C537},
    {820, 0xF443047B},
    {1639, 0x97E867F9},
    {2458, 0xC3AAFB5D},
    {3277, 0x8B810153},
};
/** Names of the settings of the trucks, in the order of ETrucks. */
char *TruckDisplay::sLabel[3] = {GameText.pTight, GameText.pMedium, GameText.pLoose};
Sint32 FrontEnd2_EnterCredits = 0;
Sint32 FrontEnd2_ReloadOptions = 0;

/** Whether LinkModuleFunctions has nothing to do, which is always so. */
static Sint32 ModuleFunctionsLinked = 1;
Sint32 gSelectedLevelSave = 0;

Sint32 FrontEnd2_MusicLoopCurrentVol;
Sint32 FrontEnd2_MusicLoopDesiredVol;
EWhichScreen WhichScreen;
EWhichScreen LastScreen;
Sint32 FrontEnd2_GameMode;
Sint32 FrontEnd2_SelectedLevel;
bool FrontEnd2_TwoPlayer;
Sint32 FrontEnd2_ContestNumPlayers;
Sint32 FrontEnd2_LastSkater[2];
Sint32 TheSkater;
Sint32 ThePlayer;
Sint32 IsCareerMode;
Sint32 gTheState;

/** Which skaters of the cheats could be chosen before a level. */
struct SSecretCharacterState
{
    Sint32 SpiderMan;
    Sint32 PrivateCarrera;
    Sint32 OfficerDick;
    Sint32 McSqueeb;
};

static void FrontEnd2_GetSecretCharacterState(SSecretCharacterState *pState);
static void FrontEnd2_ProcessSecretCharacterState(SSecretCharacterState *pState);
static void SwapReplayInfoIn(void);
static void SwapReplayInfoOut(void);
static void LaunchTheDamnGame(Sint32 selected_level, Sint32 mode);
static void SetUpBoards(void);
static void LinkModuleFunctions(void);

/**
 * Tells whether the game is to start over, or to exit to Hoffman. Holding Select
 * and Start on either pad for more than SoftRebootTime asks for a new start; the
 * memory card screen is closed and the screen cleared then.
 */
Sint32 SoftReboot(void)
{
    if (!SoftRebooting)
    {
        if ((Pad[0].Start.Pressed && Pad[0].Select.Pressed) || (Pad[1].Start.Pressed && Pad[1].Select.Pressed))
        {
            if (!HoldStartTime) HoldStartTime = Vblanks;
            if (Vblanks - HoldStartTime > SoftRebootTime)
            {
                if (MMU_IngameScreenExists()) MMU_FreeIngameScreen(MEMRESULT_BACK);
                Front_ClearScreen();
                SoftRebooting = 1;
            }
        }
        else
        {
            HoldStartTime = 0;
        }
    }
    return SoftRebooting || ExitingToHoffman;
}

/** Forgets that the game is to start over. */
void ClearSoftReboot(void)
{
    SoftRebooting = 0;
}

/** Starts the game over as if the players had asked for it. */
void ForceSoftReboot(void)
{
    SoftRebooting = 1;
}

/** Tells whether a level is to start with a replay from a memory card. */
Sint32 IsReplayMode(void)
{
    return GVideoRestart.NumSkaters > 0 && DemoTimer == 0;
}

/** Notes which of the cheats' skaters and costumes can be chosen. */
static void FrontEnd2_GetSecretCharacterState(SSecretCharacterState *pState)
{
    pState->SpiderMan = Career_CharacterIsUnlocked(SKATER_BLOODLESS);
    pState->PrivateCarrera = Career_CharacterIsUnlocked(SKATER_PRIVATE_CARRERA);
    pState->OfficerDick = Career_CharacterIsUnlocked(SKATER_OFFICER_DICK);
    pState->McSqueeb = Career_CharacterIsUnlocked(SKATER_MCSQUEEB);
}

/** Chooses the skater or costume that was added since the state was noted. */
static void FrontEnd2_ProcessSecretCharacterState(SSecretCharacterState *pState)
{
    SSecretCharacterState newState;
    FrontEnd2_GetSecretCharacterState(&newState);

    if (newState.SpiderMan != pState->SpiderMan)
    {
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            if (Stats[i].Flags & SKATER_BLOODLESS) FrontEnd2_SkaterManager.SetSkaterID(0, i);
        }
    }
    else if (newState.PrivateCarrera != pState->PrivateCarrera)
    {
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            if (Stats[i].Flags & SKATER_PRIVATE_CARRERA) FrontEnd2_SkaterManager.SetSkaterID(0, i);
        }
    }
    else if (newState.OfficerDick != pState->OfficerDick)
    {
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            if (Stats[i].Flags & SKATER_OFFICER_DICK) FrontEnd2_SkaterManager.SetSkaterID(0, i);
        }
    }
    else if (newState.McSqueeb != pState->McSqueeb)
    {
        FrontEnd2_SkaterManager.SetSkaterID(0, TonyHawk);
        FrontEnd2_SkaterManager.SetCostumeID(0, McSqueebCostume, 1);
    }
}

/**
 * Calls functions that otherwise only the code modules call. The calls are never
 * made, since ModuleFunctionsLinked is always set, and their arguments mean
 * nothing. A best guess at the purpose: the linker puts the functions into the
 * executable because of them.
 */
static void LinkModuleFunctions(void)
{
    if (!ModuleFunctionsLinked)
    {
        Pad_GetExtendedMode(0);

        VerticalMenu2 menu(0, 0, 0, 0, 0, 0, 0, false);
        menu.resetMenu();

        MMU_InitLoadCareerScreen(true, true, false);
        MMU_InitLoadVideoScreen(0);
        MemoryCardManager cards;
        cards.LatestFile();

        Career_LevelNeeds(0);
        Career_GetCheat(0);
        Career_CheatSkater(0);

        Spooler *pSpooler = new Spooler();
        pSpooler->IsSetDone();
        Spooler::OrderHelper(0, 0, 0);
        delete pSpooler;

        Sprite2 *pSprite = new Sprite2("", 1, 0, 0);
        pSprite->screenHeight();
        pSprite->GrayClut();
        delete pSprite;

        Uint8 *pPicture;
        pSprite = new Sprite2(pPicture, 1, 0, 0);
        delete pSprite;

        RECT area;
        MoveImage(&area, 0, 0);
        GameFMV_StartFMV(0);

        CustomSkater *pSkater = new CustomSkater(0, 0, 0);
        pSkater->SaveColors(0);
        pSkater->SetHSV(0, 0, 0, 0, 0);
        pSkater->GetRepresentativeHSV(0, 0, 0, 0, 0);
        pSkater->UpdateSpooling();
        delete pSkater;

        TextMenuProperties *pProperties = new TextMenuProperties();
        StatsMenuItem *pItem = new StatsMenuItem(0, 0, *pProperties, 0, 0, 0, 0);
        delete pItem;
        delete pProperties;

        CreateTextureSetDatabase *pTextureSets = new CreateTextureSetDatabase();
        pTextureSets->RootTextureSetID(0, 0);
        delete pTextureSets;

        PREMgr->inPRE(0);
        Create_ResetSpooling();
        Create_UpdateCustomSkaters(0, 0);
        SuperMem_CheckForLeaks();

        SCharacterProgress *pProgress = 0;
        Career_IsTrickPurchased(pProgress, 0);
        Career_PurchaseTrick(pProgress, 0, 0);
        Career_AnyoneGotGap(0);
        Career_KeepTricks(0);
        Career_RestoreSnapShot(0);

        TrickDatabase *pTricks = new TrickDatabase();
        pTricks->GetTrick(0);
        pTricks->GetTrickCount();
        pTricks->BuildComboList(0, 0, 0);
        pTricks->PrintWorstCaseTricks();
        delete pTricks;

        TextScreenElement *pText = new TextScreenElement(0, 0, 0, 0, StartAtHome, StartAtHome);
        pText->GetScreenX();
        pText->GetScreenY();
        delete pText;

        DialogBox *pDialog = new DialogBox(0, 0, 0, 0);
        pDialog->draw();
        pDialog->processPress(0, BothPads);
        pDialog->update();

        DrawLine(0, 0, 0, 0, 0);
        LightBar *pLightBar = new LightBar(0, 0, 5, 0);
        pLightBar->setValues(0, 0);
        Menu_GetAnyPress();
        Career_CountGoldMedals(0);
        Career_CountAllMedals(0);

        FrontEnd2_SkaterManager.EditThisSkater(0);
        FrontEnd2_SkaterManager.GetSkaterID();
        FrontEnd2_SkaterManager.GetCustomSkaterID();
        FrontEnd2_SkaterManager.GetCostumeID();
        FrontEnd2_SkaterManager.GetSkaterID(0);
        FrontEnd2_SkaterManager.GetCostumeID(0);
        FrontEnd2_SkaterManager.SetSkaterID(0);
        FrontEnd2_SkaterManager.SetSkaterID(0, 0);
        FrontEnd2_SkaterManager.SetCustomSlot(0, 0);
        FrontEnd2_SkaterManager.GetPreferredCostume(0);
        FrontEnd2_SkaterManager.PrintLoadBuffer();
        FrontEnd2_SkaterManager.ClearLoadBuffer();
        FrontEnd2_SkaterManager.ClearLoadBufferSlot();
        FrontEnd2_SkaterManager.SetLoadBuffer(0);
        FrontEnd2_SkaterManager.GetSkaterName(0, 0);
        FrontEnd2_SkaterManager.GetPortraitName(0);
        FrontEnd2_SkaterManager.UsesLoadBufferSlot(0);
        FrontEnd2_SkaterManager.GetSkaterName(0, 0);
        FrontEnd2_SkaterManager.GetPortraitName(0);

        CustomSkaterManager *pSkaters = new CustomSkaterManager();
        pSkaters->LoadForSelection(0);
        delete pSkaters;

        CreditsLine *pLine;
        pLine->setup(0);
        new CreditsTextLine(0, 0);
        new CreditsBitmapLine(0);
        new CreditsMusicLine(0, 0);

        Spooler::SpoolMgr->Pause();
        Spooler::SpoolMgr->Continue();
        Utils_StartFade(0, FADE_WHOLE);
        Utils_StopFade();
        LoadingScreen_UpdateProgressForRailGeneration(false);
    }
}

/**
 * Runs the menus until the game exits to Hoffman: goes from screen to screen,
 * loading each one's code module, and starts the chosen level.
 */
void FrontEnd2_Main(void)
{
    LinkModuleFunctions();
    FrontEnd2_GameMode = GAME_PRACTICE;
    WhichScreen = MAIN_MENU;
    FrontEnd2_SelectedLevel = 0;
    FrontEnd2_TwoPlayer = false;
    FrontEnd2_PlayFromEditor = 0;
    GEditedPark = 0;
    InFrontEnd = 1;

    Db_Reset();
    GenerateMapState = 0;
    EditorGlobal_ReserveMapMemory();
    sprintf(Levels[CUSTOMLEVEL].pLevelName, "empty park");
    SFX_Init("shell.vab");
    Db_AllocateBuffers(FRONTEND_POLYBUFFER, 1, false);
    FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = MaxSoundVolume;
    FrontEnd2_BeginMusicLoop();
    PRE_Init();
    Spooler::Init();
    Create_InitSystem();
    SetUpBoards();

    while (!ExitingToHoffman)
    {
        if (SoftReboot())
        {
            ClearSoftReboot();
            WhichScreen = MAIN_MENU;
        }
        Career_ApplyCheats();
        Status = STATUS_NORMAL;

        switch (WhichScreen)
        {
        case MAIN_MENU:
        {
            Uint32 choice;
            PlayerSelect_ClearState();
            FrontEnd2_SkaterManager.ClearLoadBuffer();
            Reloc_Load("mainmenu", BIGHEAP);
            Reloc_Call("mainmenu", 0, 0, &choice);
            Reloc_Unload("mainmenu");
            switch (choice)
            {
            case MENU_PRACTICE_MODE:
                FrontEnd2_GameMode = GAME_PRACTICE;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case MENU_CAREER_MODE:
                FrontEnd2_GameMode = GAME_CAREER;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = CAREER_SELECT;
                break;
            case MENU_LEVEL_EDITOR:
                FrontEnd2_TwoPlayer = false;
                WhichScreen = LEVEL_EDITOR;
                break;
            case MENU_CREATA_SKATA: WhichScreen = CREATE_SELECT; break;
            case MENU_LEVEL_SELECT: WhichScreen = LEVEL_SELECT; break;
            case MENU_EQUIPMENT_SELECT: WhichScreen = EQUIPMENT_SELECT; break;
            case MENU_MULTI_SELECT:
                FrontEnd2_TwoPlayer = true;
                WhichScreen = MULTI_SELECT;
                break;
            case MENU_SINGLE_SESSION:
                FrontEnd2_GameMode = GAME_SINGLE;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case MENU_DEMO_MODE:
                MMU_LoadVideoHeaderFromDisk(DemoName);
                FrontEnd2_TwoPlayer = GVideoRestart.NumSkaters == 2;
                FrontEnd2_LastSkater[0] = Get_Selected_Skater(0);
                FrontEnd2_LastSkater[1] = Get_Selected_Skater(1);
                Set_Selected_Skater(GVideoRestart.Skaters[0], 0);
                Set_Selected_Skater(GVideoRestart.Skaters[1], 1);
                FrontEnd2_SelectedLevel = GVideoRestart.Level;
                FrontEnd2_GameMode = GVideoRestart.GGame;
                DemoTimer = 1;
                GEditedPark = 0;
                WhichScreen = PLAY_GAME;
                FrontEnd2_PressXOnly = 0;
                break;
            case MENU_OPTIONS: WhichScreen = OPTIONS; break;
            }
            break;
        }

        case CAREER_SELECT:
        {
            Uint32 choice;
            Reloc_Load("carsel", BIGHEAP);
            Reloc_Call("carsel", 0, 0, &choice);
            Reloc_Unload("carsel");
            if (choice == MENU_BACK)
                WhichScreen = MAIN_MENU;
            else
                WhichScreen = SKATER_SELECT;
            break;
        }

        case SKATER_SELECT:
        {
            Uint32 mode;
            Uint32 choice;
            Db_FlipClear();
            Utils_StartFade(SquaresColorFadeFrames, FADE_SQUARES_COLOR);
            mode = FrontEnd2_GameMode;
            WhichScreen = LEVEL_SELECT;
            Reloc_Load("playsel", SMALLHEAP);
            Reloc_Call("playsel", 0, &mode, &choice);
            Reloc_Unload("playsel");
            if (!FrontEnd2_TextureSetDatabase) FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
            if (choice == MENU_BACK)
            {
                if (FrontEnd2_TwoPlayer)
                    WhichScreen = MULTI_SELECT;
                else if (FrontEnd2_GameMode == GAME_CAREER)
                    WhichScreen = CAREER_SELECT;
                else
                    WhichScreen = MAIN_MENU;
            }
            SetUpBoards();
            break;
        }

        case LEVEL_SELECT:
        {
            Uint32 choice;
            FrontEnd2_PressXOnly = 0;
            PREMgr->loadPRE("levelsel.pre");
            Reloc_Load("levelsel", BIGHEAP);
            Reloc_Call("levelsel", 0, 0, &choice);
            Reloc_Unload("levelsel");
            PREMgr->unloadPRE("levelsel.pre");
            if (choice != MENU_BACK)
            {
                WhichScreen = PLAY_GAME;
                FrontEnd2_SelectedLevel = choice;
                GEditedPark = choice == CUSTOMLEVEL;
            }
            else
            {
                if (OneSkaterAtATime(FrontEnd2_GameMode))
                    WhichScreen = SKATER_SELECT;
                else
                    WhichScreen = HANDICAP;
            }
            break;
        }

        case EQUIPMENT_SELECT:
        case NEW_SKATER_EQUIPMENT:
        {
            Uint32 args[2];
            Uint32 choice;
            if (WhichScreen == NEW_SKATER_EQUIPMENT)
                args[0] = GAME_CAREER;
            else
                args[0] = FrontEnd2_GameMode;
            args[1] = GActivePlayer;
            PREMgr->loadPRE("equipsel.pre");
            PREMgr->loadPRE("eqlogos.pre");
            Reloc_Load("EquipSel", BIGHEAP);
            Reloc_Call("EquipSel", 0, args, &choice);
            Reloc_Unload("EquipSel");
            if (WhichScreen == NEW_SKATER_EQUIPMENT)
            {
                if (choice == MENU_BACK)
                {
                    FrontEnd2_CustomSkaterEditorState = CharacterEditor::CREATE_EDITTRICKS;
                    WhichScreen = CREATA_SKATA;
                }
                else
                {
                    WhichScreen = SAVE_SKATER;
                }
            }
            else
            {
                WhichScreen = SKATER_SELECT;
            }
            break;
        }

        case CREATE_SELECT:
        {
            Uint32 choice;
            PREMgr->loadPRE("cresel.pre");
            Reloc_Load("cresel", BIGHEAP);
            Reloc_Call("cresel", 0, 0, &choice);
            Reloc_Unload("cresel");
            PREMgr->unloadPRE("cresel.pre");
            if (choice == MENU_BACK)
            {
                WhichScreen = MAIN_MENU;
            }
            else
            {
                FrontEnd2_CustomSkaterEditorState = CharacterEditor::CREATE_EDITPERSONALINFO;
                WhichScreen = CREATA_SKATA;
            }
            break;
        }

        case CREATA_SKATA:
        {
            Uint32 state = FrontEnd2_CustomSkaterEditorState;
            Uint32 choice;
            GEditExistingSkater = 0;
            Reloc_Load("creedit", BIGHEAP);
            Reloc_Call("creedit", 0, &state, &choice);
            Reloc_Unload("creedit");
            if (!FrontEnd2_TextureSetDatabase) FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
            if (choice == MENU_BACK)
                WhichScreen = CREATE_SELECT;
            else
                WhichScreen = NEW_SKATER_EQUIPMENT;
            SetUpBoards();
            break;
        }

        case SAVE_SKATER:
        {
            Uint32 choice;
            Reloc_Load("cresave", BIGHEAP);
            Reloc_Call("cresave", 0, 0, &choice);
            Reloc_Unload("cresave");
            if (choice == MENU_BACK)
                WhichScreen = NEW_SKATER_EQUIPMENT;
            else
                WhichScreen = MAIN_MENU;
            break;
        }

        case EDIT_SKATER:
        {
            Uint32 state = CharacterEditor::CREATE_EDITAPPEARANCE;
            Uint32 choice;
            GEditExistingSkater = 1;
            Reloc_Load("creedit", BIGHEAP);
            Reloc_Call("creedit", 0, &state, &choice);
            Reloc_Unload("creedit");
            if (!FrontEnd2_TextureSetDatabase) FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
            WhichScreen = SKATER_SELECT;
            break;
        }

        case STATS_EDITOR:
        {
            Uint32 choice;
            PREMgr->loadPRE("statedit.pre");
            Reloc_Load("statedit", BIGHEAP);
            Reloc_Call("statedit", 0, 0, &choice);
            Reloc_Unload("statedit");
            PREMgr->unloadPRE("statedit.pre");
            WhichScreen = SKATER_SELECT;
            break;
        }

        case TRICK_SELECT:
        {
            Uint32 choice;
            PREMgr->loadPRE("tricksel.pre");
            Reloc_Load("tricksel", BIGHEAP);
            Reloc_Call("tricksel", 0, 0, &choice);
            Reloc_Unload("tricksel");
            PREMgr->unloadPRE("tricksel.pre");
            WhichScreen = SKATER_SELECT;
            break;
        }

        case LEVEL_EDITOR:
            FrontEnd2_MusicLoopDesiredVol = 0;
            delete FrontEnd2_TextureSetDatabase;
            FrontEnd2_TextureSetDatabase = 0;
            Db_Reset();
            Db_Init(EDITOR_POLYBUFFER, 1, true, true);
            FrontEnd2_GoingIntoEditor = 1;
            LoadingScreen_StartLoading(LOADINGPROMPT_XONLY);
            if (EmptyCustomPark) SetParkNameOrEmpty("unsaved park", false);
            FrontEnd2_ParkEditorRunning = 1;
            EditorGlobal_LoadModule();
            EditorGlobal_CallModuleFunction(ED_LAUNCH_EDITOR, 0);
            EditorGlobal_UnloadModule();
            FrontEnd2_ParkEditorRunning = 0;
            Db_Reset();
            Db_Init(FRONTEND_POLYBUFFER, 1, true, false);
            FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
            FrontEnd2_MusicLoopDesiredVol = MaxSoundVolume;
            if (FrontEnd2_MusicLoopVoice != NoMusicLoop)
            {
                SFX_Stop(FrontEnd2_MusicLoopVoice);
                FrontEnd2_MusicLoopVoice = NoMusicLoop;
            }
            FrontEnd2_BeginMusicLoop();
            if (FrontEnd2_PlayFromEditor)
            {
                if (FrontEnd2_TwoPlayer)
                    FrontEnd2_GameMode = GAME_GRAFFITI;
                else
                    FrontEnd2_GameMode = GAME_PRACTICE;
                GEditedPark = 1;
                FrontEnd2_SelectedLevel = CUSTOMLEVEL;
                WhichScreen = PLAY_GAME;
                FrontEnd2_PressXOnly = 0;
            }
            else
            {
                GEditedPark = 0;
                WhichScreen = MAIN_MENU;
            }
            break;

        case PLAY_GAME:
        {
            SSecretCharacterState secrets;
            FrontEnd2_MusicLoopDesiredVol = 0;
            StartScreen = 0;
            delete FrontEnd2_TextureSetDatabase;
            FrontEnd2_TextureSetDatabase = 0;
            FrontEnd2_GetSecretCharacterState(&secrets);
            LaunchTheDamnGame(FrontEnd2_SelectedLevel, FrontEnd2_GameMode);
            if (DemoTimer)
            {
                Set_Selected_Skater(FrontEnd2_LastSkater[0], 0);
                Set_Selected_Skater(FrontEnd2_LastSkater[1], 1);
                DemoTimer = 0;
            }
            Front_ClearGVideoRestartData();
            // The answer is not looked at.
            IsReplayMode();
            if (FrontEnd2_PlayFromEditor)
            {
                WhichScreen = LEVEL_EDITOR;
            }
            else if (StartScreen == START_LEVEL)
            {
                WhichScreen = LEVEL_SELECT;
            }
            else if (StartScreen == START_EQUIPMENT)
            {
                WhichScreen = SKATER_SELECT;
                GPlayerSelectStartsWithConfigMenu = 1;
            }
            else if (StartScreen == START_GOALS)
            {
                WhichScreen = PLAY_GAME;
                FrontEnd2_PressXOnly = 1;
            }
            else if (StartScreen == START_CREDITS)
            {
                WhichScreen = CREDITS;
                StartScreen = 0;
            }
            else
            {
                FrontEnd2_ProcessSecretCharacterState(&secrets);
                WhichScreen = MAIN_MENU;
            }
            break;
        }

        case MULTI_SELECT:
        {
            Uint32 choice;
            gTheState = FrontEnd2_GameMode;
            Reloc_Load("multisel", BIGHEAP);
            Reloc_Call("multisel", 0, 0, &choice);
            Reloc_Unload("multisel");
            FrontEnd2_GameMode = gTheState;
            if (choice == MENU_BACK)
                WhichScreen = MAIN_MENU;
            else
                WhichScreen = SKATER_SELECT;
            break;
        }

        case HANDICAP:
        {
            Uint32 choice;
            Reloc_Load("handicap", BIGHEAP);
            Reloc_Call("handicap", 0, 0, &choice);
            Reloc_Unload("handicap");
            if (choice == MENU_BACK)
                WhichScreen = SKATER_SELECT;
            else
                WhichScreen = LEVEL_SELECT;
            break;
        }

        case OPTIONS:
        {
            Uint32 choice;
            Db_FlipClear();
            Utils_StartFade(SquaresColorFadeFrames, FADE_SQUARES_COLOR);
            Reloc_Load("options", BIGHEAP);
            Reloc_Call("options", 0, 0, &choice);
            Reloc_Unload("options");
            WhichScreen = MAIN_MENU;
            if (IsReplayMode())
            {
                WhichScreen = PLAY_GAME;
                FrontEnd2_PressXOnly = 0;
            }
            if (FrontEnd2_EnterCredits) WhichScreen = CREDITS;
            if (FrontEnd2_ReloadOptions) WhichScreen = OPTIONS;
            break;
        }

        case CREDITS:
        {
            Uint32 credits = FrontEnd2_EnterCredits - 1;
            FrontEnd2_MusicLoopDesiredVol = 0;
            delete FrontEnd2_TextureSetDatabase;
            FrontEnd2_TextureSetDatabase = 0;
            Db_Reset();
            Db_Init(CREDITS_POLYBUFFER, 1, true, true);
            Reloc_Load("credits", BIGHEAP);
            Reloc_Call("credits", 0, &credits, 0);
            Reloc_Unload("credits");
            Db_Init(FRONTEND_POLYBUFFER, 1, false, false);
            FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
            FrontEnd2_MusicLoopDesiredVol = MaxSoundVolume;
            if (FrontEnd2_MusicLoopVoice != NoMusicLoop)
            {
                SFX_Stop(FrontEnd2_MusicLoopVoice);
                FrontEnd2_MusicLoopVoice = NoMusicLoop;
            }
            FrontEnd2_BeginMusicLoop();
            if (GReturnFromOptionsToMM)
            {
                GReturnFromOptionsToMM = 0;
                WhichScreen = MAIN_MENU;
            }
            else
            {
                WhichScreen = OPTIONS;
            }
            break;
        }
        }
    }
}

/**
 * Gives the players the skaters, costumes and built skaters that a replay was
 * recorded with, and keeps their own in the replay's header meanwhile.
 */
static void SwapReplayInfoIn(void)
{
    for (Sint32 i = 0; i < GVideoRestart.NumSkaters; i++)
    {
        FrontEnd2_SkaterManager.EditThisSkater(i);
        Sint32 oldSkater = FrontEnd2_SkaterManager.GetSkaterID();
        Sint32 skater = GVideoRestart.Skaters[i];
        Sint32 costume = GVideoRestart.Costumes[i];
        FrontEnd2_SkaterManager.SetSkaterID(skater);
        Sint32 oldCostume = FrontEnd2_SkaterManager.GetCostumeID();
        FrontEnd2_SkaterManager.SetCostumeID(i, costume, 0);
        if (Stats[skater].Flags & SKATER_CUSTOM)
        {
            Mem_Swap(&GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(skater)], GVideoRestart.CustomSkater[i], sizeof(SCustomInfo));
        }
        GVideoRestart.Skaters[i] = oldSkater;
        GVideoRestart.Costumes[i] = oldCostume;
    }
}

/**
 * Gives the players their own skaters back once the replay's level has ended.
 * The number of skaters is negative by then: the level turns its sign around
 * when it takes up the replay.
 */
static void SwapReplayInfoOut(void)
{
    for (Sint32 i = 0; i < -GVideoRestart.NumSkaters; i++)
    {
        FrontEnd2_SkaterManager.EditThisSkater(i);
        Sint32 oldSkater = FrontEnd2_SkaterManager.GetSkaterID();
        Sint32 skater = GVideoRestart.Skaters[i];
        Sint32 costume = GVideoRestart.Costumes[i];
        FrontEnd2_SkaterManager.SetSkaterID(oldSkater);
        Sint32 oldCostume = FrontEnd2_SkaterManager.GetCostumeID();
        FrontEnd2_SkaterManager.SetCostumeID(i, costume, 0);
        if (Stats[oldSkater].Flags & SKATER_CUSTOM)
        {
            Mem_Swap(&GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(oldSkater)], GVideoRestart.CustomSkater[i], sizeof(SCustomInfo));
        }
        GVideoRestart.Skaters[i] = oldSkater;
        GVideoRestart.Costumes[i] = oldCostume;
        FrontEnd2_SkaterManager.SetSkaterID(skater);
    }
}

/**
 * Leaves the menus, plays a level, and gets the menus ready again.
 *
 * @param selected_level  Level to play, unless a replay waits.
 * @param mode            Game mode to play it in; the first three modes and the
 *                        contest have one player on the screen.
 */
static void LaunchTheDamnGame(Sint32 selected_level, Sint32 mode)
{
    bool replay = false;
    if (IsReplayMode())
    {
        replay = true;
        SwapReplayInfoIn();
        selected_level = GVideoRestart.Level;
        mode = GVideoRestart.GGame;
    }

    PRE_Cleanup();
    Spooler::Cleanup();

    Pad[0].Triangle.Triggered = 0;
    Pad[1].Triangle.Triggered = 0;
    Pad[0].Triangle.Pressed = 0;
    Pad[1].Triangle.Pressed = 0;

    StatsMode = 0;
    GGame = mode;
    GNumberOfPlayers = OneSkaterAtATime(GGame) ? 1 : 2;

    if (GEditedPark)
    {
        GapTricks = GeneratedGapTricks;
    }
    else
    {
        GapTricks = GameGapTricks;
        EditorGlobal_FreeMapMemory();
    }

    InFrontEnd = 0;
    if (Competition_InCompetition()) Competition_Init();
    kickIt(selected_level);
    InFrontEnd = 1;
    if (GEditedPark) ClearRegion(GenerateRegion, 0, 0);

    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    Db_Reset();
    if (!GenerateMapState)
    {
        EditorGlobal_ReserveMapMemory();
        sprintf(Levels[CUSTOMLEVEL].pLevelName, "empty park");
    }
    PRE_Init();
    Spooler::Init();
    SFX_Init("shell.vab");
    if (FrontEnd2_PlayFromEditor)
        Db_Init(EDITOR_POLYBUFFER, 1, true, true);
    else
        Db_Init(FRONTEND_POLYBUFFER, 1, false, false);
    FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = MaxSoundVolume;
    if (FrontEnd2_MusicLoopVoice != NoMusicLoop)
    {
        SFX_Stop(FrontEnd2_MusicLoopVoice);
        FrontEnd2_MusicLoopVoice = NoMusicLoop;
    }
    FrontEnd2_BeginMusicLoop();
    if (replay) SwapReplayInfoOut();
}

/**
 * Starts the menu music from its beginning. Its current volume is scaled by the
 * setting for the music and halved.
 */
void FrontEnd2_BeginMusicLoop(void)
{
    Sint32 savedLevel = SFXLEVEL;
    SFXLEVEL = MaxSoundVolume;
    FrontEnd2_MusicLoopVoice = SFX_PlayX(SND_MUSICLOOP1, FrontEnd2_MusicLoopCurrentVol * XALEVEL / XA_MAX_VOL >> 1, 0);
    SFXLEVEL = savedLevel;
}

/**
 * Takes over the boards of the skaters the players have chosen, and notes them
 * in the career.
 */
static void SetUpBoards(void)
{
    for (Sint32 i = 0; i < 2; i++)
    {
        Sint32 skater = FrontEnd2_SkaterManager.GetSkaterID(i);
        if (GPreferences.Skater[i] != skater)
        {
            GPreferences.Skater[i] = skater;
            GCareer.LastDeckSet[i] = GPreferences.DeckOwner[i] = GPreferences.SkaterDeckOwner[skater];
            GCareer.LastDeck[i] = GPreferences.Deck[i] = GPreferences.SkaterDeck[skater];
            GCareer.LastTrucks[i] = GPreferences.Trucks[i] = GPreferences.SkaterTrucks[skater];
        }
        else
        {
            GCareer.LastDeckSet[i] = GPreferences.DeckOwner[i];
            GCareer.LastDeck[i] = GPreferences.Deck[i];
            GCareer.LastTrucks[i] = GPreferences.Trucks[i];
        }
    }
}

/** Returns a board from the set of a skater; a built skater has extra ones after the first SkaterBoardCount. */
SBoard *GetBoardInfoPointer(Sint32 set, Sint32 deck)
{
    if (!(Stats[set].Flags & SKATER_CUSTOM)) return &Stats[set].Boards[deck];
    if (deck < SkaterBoardCount) return &Stats[set].Boards[deck];
    return &ExtraDecks[deck - SkaterBoardCount];
}
