// FRONTEND2.cpp -- The loop through the menu screens, starting levels from them, the
// menu music, and starting the game over.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <STRINGS.H>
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
#include "LEVELEDITOR.h"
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
#include "FILEIO.h"
#include "MEMCARD.h"
#include "PLAYERS.h"
#include "MENU.h"
#include "DIALOGBOX.h"
#include "IMAGE.h"
#include "SCREENTOOLS.h"
#include "TRICKDATABASE.h"
#include "SCHARACTERPROGRESS.h"
#include "GAMEFMV.h"
#include "FRONTPRE.h"
#include "COLORMENUITEM.h"
#include "SCREENELEMENTS.h"
#include "CUSTOMSKATER.h"
#include "LOADINGSCREEN.h"
#include "FRONTSCREENS.h"
#include "CREATE.h"
#include "CHARACTEREDITOR.h"
#include "CREATETEXTURESETDATABASE.h"
#include "CREDITS.h"
#include "EQUIPSEL.h"
#include "FRONTEND2STATE.h"
#include "FRONTEND2.h"

/** Polygon buffer sizes: for the menus, and for screens that load a lot themselves. */
enum { FRONTEND_POLYBUFFER = 40000, EDITOR_POLYBUFFER = 101000 };

/** Vertical blanks that Select and Start are held before the game starts over. */
static const Sint32 SoftRebootTime = 220;

/** Change of the shell music's volume in each call. */
static const Sint32 MusicLoopFadeStep = 136;

Sint32 GPlayerSelectStartsWithConfigMenu = 0;
Sint32 FrontEnd2_PlayFromEditor = 0;

/** Nothing uses this one. */
static Sint32 UnusedState = 0;

Sint32 FrontEnd2_MusicLoopVoice = NoMusicLoop;

/**
 * The automatic test tries every skater with every board instead of going through its parts.
 * Nothing sets this. The name is a best guess.
 */
static Sint32 AutoTestBoards = 0;

void *FrontEnd2_SkaterParts = 0;
CreateTextureSetDatabase *FrontEnd2_TextureSetDatabase = 0;
Sint32 FrontEnd2_CustomSkaterEditorState = 0;

/** Whether the game is to start over, and since when the buttons for it are held. */
static Sint32 SoftRebooting = 0;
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

/** Whether LinkModuleFunctions has nothing to do, which is always so. */
static Sint32 ModuleFunctionsLinked = 1;
Sint32 gSelectedLevelSave = 0;

/**
 * Parts of the automatic test, in their order; the parks are left out.
 * The names of the type and of its first and third parts are a best guess.
 */
enum EAutoTestMode { ALL_TEXTURES, ALL_1P_LEVELS, ALL_PARKS, ALL_2P_LEVELS, ALL_1P_SKATERS_ALL_1P_LEVELS, ALL_2P_SKATERS_ALL_2P_LEVELS };

/** Files of parks for the part of the automatic test that is left out, park0.prk to park9.prk. The name is a best guess. */
enum { TestParkCount = 10 };

/** Part that the automatic test is at. The name is a best guess. */
static Sint32 AutoTestMode = ALL_TEXTURES;

/** The two fonts of the credits, a small one and a large one. */
Font CreditsTextLine::sFont1;
Font CreditsTextLine::sFont2;

EWhichScreen WhichScreen;
EWhichScreen LastScreen;
Sint32 FrontEnd2_GameMode;
Sint32 FrontEnd2_SelectedLevel;
bool FrontEnd2_TwoPlayer;
Sint32 FrontEnd2_MusicLoopCurrentVol;
Sint32 FrontEnd2_MusicLoopDesiredVol;
Sint32 FrontEnd2_ContestNumPlayers;
Sint32 FrontEnd2_LastSkater[2];
Sint32 TheSkater;
Sint32 ThePlayer;
Sint32 IsCareerMode;
Sint32 gTheState;

static void SwapReplayInfoIn(void);
static void SwapReplayInfoOut(void);
static void LaunchTheDamnGame(Sint32 selected_level, Sint32 mode);
static void FrontEnd2_SetEquipment(void);
static void LinkModuleFunctions(void);

/**
 * Tells whether the game is to start over. Holding Select and Start on either pad
 * for more than SoftRebootTime asks for that; the screen is cleared then.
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
                Front_ClearScreen();
                SoftRebooting = 1;
            }
        }
        else
        {
            HoldStartTime = 0;
        }
    }
    return SoftRebooting;
}

/** Forgets that the game is to start over. It is declared with a result but gives none, and nobody asks for it. */
Sint32 ClearSoftReboot(void)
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

/** Vertical center of the pictures that the automatic test shows, and how many frames each of them stays. */
enum { TestPictureY = 120, TestPictureFrames = 2 };

/**
 * Shows a picture in the middle of the screen for a moment. The automatic test
 * looks at the pictures of the skaters in this way. The name is a best guess.
 *
 * @param pName           File of the picture.
 * @param bits_per_pixel  Not used; nor are the width and the height. That they
 *                        say what the picture should be like is a best guess.
 */
static void ShowTestPicture(char *pName, Sint32 bits_per_pixel, Sint32 width, Sint32 height)
{
    Sprite2 *pPicture = new Sprite2(pName, 1, 0, 0);
    pPicture->removeFromMemory();
    for (Sint32 i = 0; i < TestPictureFrames; i++)
    {
        Db_FlipClear();
        CalcPolyBufferEnd();
        pPicture->draw(SCREENWIDTH / 2 - pPicture->screenWidth() / 2, TestPictureY - pPicture->screenHeight() / 2, 0);
        DrawSync(0);
        Pause(1);
        Db_DisplayDraw();
    }
    delete pPicture;
}

/**
 * Chooses the next game of the automatic test, if that is on. The test first shows
 * the pictures of all skaters, and then plays every level with one player and with
 * two, every level with every skater, and every level with every pair of skaters,
 * though the last part sets the game up for one player. The name is a best guess.
 */
static void FrontEnd2_AutoTest(void)
{
    if (!GAutoTest) return;

    if (AutoTestBoards)
    {
        printf("****Autotesting skater %d board %d****\n", FrontEnd2_SkaterManager.GetSkaterID(), GCareer.LastDeck[0]);
        WhichScreen = PLAY_GAME;
        GCareer.LastDeck[0]++;
        if (GCareer.LastDeck[0] >= SkaterBoardCount)
        {
            GCareer.LastDeck[0] = 0;
            Change_Selected_Skater(1);
        }
        FrontEnd2_GameMode = GAME_CAREER;
        return;
    }

    FrontEnd2_SelectedLevel = GAutoLevel;
    Set_Selected_Skater(GAutoPlayer1, 0);
    Set_Selected_Skater(GAutoPlayer2, 1);
    printf("MODE = %d,  Level = %d,  Skater1 = %d, Skater 2 = %d\n",
           AutoTestMode,
           FrontEnd2_SelectedLevel,
           FrontEnd2_SkaterManager.GetSkaterID(0),
           FrontEnd2_SkaterManager.GetSkaterID(1));
    GEditedPark = 0;
    WhichScreen = PLAY_GAME;
    GActivePlayer = 1;

    switch (AutoTestMode)
    {
    case ALL_TEXTURES:
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            printf("\n\n%s\n------------------\n", Stats[i].Name);
            for (Sint32 board = 0; board < SkaterBoardCount; board++)
            {
                char name[24];
                printf("%s\n", Stats[i].Boards[board].BoardTexture);
                ShowTestPicture(Stats[i].Boards[board].BoardTexture, 8, 64, 256);
                sprintf(name, "%s", Stats[i].Boards[board].BoardTexture);
                // The names begin with "s2d" for the menus' pictures and "s2g" for the models'.
                name[2] = 'g';
                ShowTestPicture(name, 8, 64, 64);
            }
            printf("%s\n", Stats[i].PortraitName);
            ShowTestPicture(Stats[i].PortraitName, 8, 64, 47);

            for (char **ppLogo = Stats[i].LogoList; *ppLogo; ppLogo++)
            {
                Sint32 width;
                Sint32 height;
                char subDir[16];
                strcpy(subDir, FileIO_GetSubDir());
                FileIO_SetSubDir("logos\\");
                printf("%s\n", *ppLogo);
                // The digit in a logo's name tells its size.
                if ((*ppLogo)[7] == '1')
                {
                    width = 32;
                    height = 16;
                }
                else if ((*ppLogo)[7] == '2')
                {
                    width = 64;
                    height = 32;
                }
                else if ((*ppLogo)[7] == '3')
                {
                    width = 96;
                    height = 48;
                }
                else if ((*ppLogo)[7] == '4')
                {
                    width = 128;
                    height = 64;
                }
                ShowTestPicture(*ppLogo, 4, width, height);
                FileIO_SetSubDir(subDir);
            }
        }
        AutoTestMode = ALL_1P_LEVELS;
        break;

    case ALL_1P_LEVELS:
        FrontEnd2_TwoPlayer = false;
        FrontEnd2_GameMode = GAME_CAREER;
        GAutoLevel++;
        if (GAutoLevel == NUMLEVELS)
        {
            printf("End of ALL_1P_LEVELS\n");
            GAutoLevel = 0;
            AutoTestMode = ALL_2P_LEVELS;
            GAutoPlayer1 = 0;
            GAutoPlayer2 = 1;
        }
        break;

    case ALL_PARKS:
    {
        static Sint32 park = 0;
        char name[20];
        if (GAutoLevel == 0)
        {
            GAutoLevel = 1;
            park = 0;
        }
        sprintf(name, "park%d.prk", park);
        FileIO_Open(name);
        FileIO_Load(*GenerateMap);
        FileIO_Sync();
        GEditedPark = 1;
        GenerateMapState = MAP_PACKED;
        SetParkNameOrEmpty("blah blah", true);
        GLevel = FrontEnd2_SelectedLevel = CUSTOMLEVEL;
        park++;
        if (park == TestParkCount)
        {
            GAutoLevel = 0;
            AutoTestMode = ALL_2P_LEVELS;
        }
        break;
    }

    case ALL_2P_LEVELS:
        FrontEnd2_TwoPlayer = true;
        FrontEnd2_GameMode = GAME_TAG;
        GAutoLevel++;
        if (GAutoLevel == NUMLEVELS)
        {
            printf("End of ALL_2P_LEVELS\n");
            GAutoLevel = 0;
            AutoTestMode = ALL_1P_SKATERS_ALL_1P_LEVELS;
            GAutoPlayer1 = 0;
            GAutoPlayer2 = 0;
        }
        break;

    case ALL_1P_SKATERS_ALL_1P_LEVELS:
        FrontEnd2_GameMode = GAME_CAREER;
        FrontEnd2_TwoPlayer = false;
        GAutoPlayer1++;
        if (GAutoPlayer1 == SkaterStatsCount)
        {
            GAutoPlayer1 = 0;
            GAutoLevel++;
            if (GAutoLevel == NUMLEVELS)
            {
                GAutoLevel = 0;
                printf("End of ALL_1P_SKATERS_ALL_1P_LEVELS\n");
                AutoTestMode = ALL_2P_SKATERS_ALL_2P_LEVELS;
                GAutoPlayer1 = 0;
                GAutoPlayer2 = 0;
            }
        }
        break;

    case ALL_2P_SKATERS_ALL_2P_LEVELS:
        FrontEnd2_TwoPlayer = false;
        FrontEnd2_GameMode = GAME_CAREER;
        GAutoPlayer1++;
        if (GAutoPlayer1 == SkaterStatsCount)
        {
            GAutoPlayer1 = 0;
            GAutoPlayer2++;
            if (GAutoPlayer2 == SkaterStatsCount)
            {
                GAutoPlayer2 = 0;
                GAutoLevel++;
                if (GAutoLevel == NUMLEVELS)
                {
                    GAutoLevel = 0;
                    printf("End of ALL_2P_SKATERS_ALL_2P_LEVELS\n");
                    AutoTestMode = ALL_1P_LEVELS;
                    GAutoPlayer1 = 0;
                    GAutoPlayer2 = 0;
                }
            }
        }
        break;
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
        VerticalMenu2 menu(0, 0, 0, 0, 0, 0, 0, false);
        menu.resetMenu();

        FrontPreLoader *pLoader = new FrontPreLoader();
        pLoader->BeginLoad(0);
        pLoader->DoneLoading();
        delete pLoader;

        MMU_InitLoadCareerScreen(true, true);
        MMU_InitLoadVideoScreen(0);

        Career_MakeUpProgress();
        Career_LevelNeeds(0);
        Career_GetCheat(0);
        Career_CheatSkater(0);

        CareerScreenElement *pCareer = new CareerScreenElement(0, 0, 0, StartAtHome, StartAtHome);
        pCareer->GetScreenX();
        pCareer->GetScreenY();

        Spooler *pSpooler = new Spooler();
        pSpooler->IsSetDone();
        Spooler::OrderHelper(0, 0, 0);
        delete pSpooler;

        Sprite2 *pSprite = new Sprite2("foo", 1, 0, 0);
        pSprite->screenHeight();
        pSprite->GrayClut();
        delete pSprite;

        Uint8 *pPicture;
        pSprite = new Sprite2(pPicture, 1, 0, 0);
        delete pSprite;

        RECT area;
        MoveImage(&area, 0, 0);
        GameFMV_StartFMV(0);

        CustomSkater *pSkater = new CustomSkater(0, 0);
        pSkater->SaveColors(0);
        pSkater->SetHSV(0, 0, 0, 0, 0);
        pSkater->GetRepresentativeHSV(0, 0, 0, 0, 0);
        pSkater->UpdateSpooling();
        delete pSkater;

        TextMenuProperties *pProperties = new TextMenuProperties();
        NumberMenuItem *pNumber = new NumberMenuItem(0, "foo", 0, 0, 0, 0, *pProperties, pProperties, 0, 0);
        pNumber->getValue();
        pNumber->updateRepeat();
        delete pNumber;

        ColorMenuItem *pColor = new ColorMenuItem(0, 0, *pProperties, 0, 0, 0, 0);
        pColor->setVal(0);
        pColor->getVal();
        pColor->getColor(0, 0, 0);
        delete pColor;

        StatsMenuItem *pItem = new StatsMenuItem(0, "foo", *pProperties, 0, 0, 0, 0);
        pItem->setValue(0);
        delete pItem;

        SelectMenuItem *pSelect = new SelectMenuItem(0, *pProperties, 0, 0, 1);
        delete pSelect;
        delete pProperties;

        CreateTextureSetDatabase *pTextureSets = new CreateTextureSetDatabase();
        pTextureSets->RootTextureSetID(0, 0);
        delete pTextureSets;

        PREMgr->loadPRE("foo");
        PREMgr->inPRE("foo");
        PREMgr->unloadPRE("foo");

        Create_ResetSpooling();
        Create_UpdateCustomSkaters(0, 0);
        Spool_FindColorTable(0);
        SuperMem_CheckForLeaks();

        SCharacterProgress *pProgress = 0;
        Career_IsTrickPurchased(pProgress, 0);
        Career_PurchaseTrick(pProgress, 0, 0);
        Career_AnyoneGotGap(0);

        TrickDatabase *pTricks = new TrickDatabase();
        pTricks->GetTrick(0);
        pTricks->GetTrickCount();
        pTricks->BuildComboList(0, 0, 0);
        pTricks->PrintWorstCaseTricks();
        delete pTricks;

        FrontEnd2_UpdateMusicLoop();

        DialogBox *pDialog = new DialogBox(0, 0, 0, 0);
        pDialog->draw();
        pDialog->processPress(0, BothPads);
        pDialog->update();

        DrawLine(0, 0, 0, 0, 0);
        new NameScreenElement(0, 0, true, 0, 0, StartAtHome, StartAtHome);
        LightBar *pLightBar = new LightBar(0, 0, 5, 0);
        pLightBar->setValues(0, 0);
        Menu_GetAnyPress();
        Career_CountGoldMedals(0, 0);

        FrontEnd2_SkaterManager.EditThisSkater(0);
        FrontEnd2_SkaterManager.GetSkaterID();
        FrontEnd2_SkaterManager.GetCustomSkaterID();
        FrontEnd2_SkaterManager.GetCostumeID();
        FrontEnd2_SkaterManager.GetSkaterID(0);
        FrontEnd2_SkaterManager.GetCostumeID(0);
        FrontEnd2_SkaterManager.SetSkaterID(0);
        FrontEnd2_SkaterManager.SetSkaterID(0, 0);
        FrontEnd2_SkaterManager.SetCustomSlot(0, 0);
        FrontEnd2_SkaterManager.GetPlayerForMode(0);
        FrontEnd2_SkaterManager.GetPreferredCostume(0);
        FrontEnd2_SkaterManager.PrintLoadBuffer();
        FrontEnd2_SkaterManager.ClearLoadBuffer();
        FrontEnd2_SkaterManager.ClearLoadBufferSlot();
        FrontEnd2_SkaterManager.SetLoadBuffer(0);
        FrontEnd2_SkaterManager.GetSkaterName(0, 0);
        FrontEnd2_SkaterManager.GetPortraitName(0);
        FrontEnd2_SkaterManager.UsesLoadBufferSlot(0);
        FrontEnd2_SkaterManager.PrintLoadBuffer();
        FrontEnd2_SkaterManager.ClearLoadBuffer();
        FrontEnd2_SkaterManager.ClearLoadBufferSlot();
        FrontEnd2_SkaterManager.SetLoadBuffer(0);
        FrontEnd2_SkaterManager.GetSkaterName(0, 0);
        FrontEnd2_SkaterManager.GetPortraitName(0);
        FrontEnd2_SkaterManager.UsesLoadBufferSlot(0);

        M3dScreenElement *pModel = new M3dScreenElement(0, 0, 0, 0, 0, 0, 0);
        delete pModel;

        CustomSkaterManager *pSkaters = new CustomSkaterManager();
        pSkaters->LoadForSelection(0);
        delete pSkaters;
    }
}

/**
 * Runs the menus forever: goes from screen to screen, loading each one's code
 * module, and starts the chosen level.
 */
void FrontEnd2_Main(void)
{
    Uint32 args[2];

    LinkModuleFunctions();
    WhichScreen = MAIN_MENU;
    FrontEnd2_GameMode = GAME_PRACTICE;
    FrontEnd2_SelectedLevel = 0;
    FrontEnd2_TwoPlayer = false;
    FrontEnd2_PlayFromEditor = 0;
    GEditedPark = 0;

    Db_Reset();
    GenerateMapState = 0;
    EditorGlobal_ReserveMapMemory();
    sprintf(Levels[CUSTOMLEVEL].pLevelName, "empty park");
    SFX_Init("shell.vab");
    Db_AllocateBuffers(FRONTEND_POLYBUFFER, 1);
    FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
    FrontEnd2_SkaterParts = FileIO_OpenLoad("sk2def.psx", BIGHEAP);
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
    FrontEnd2_BeginMusicLoop();
    PRE_Init();
    Spooler::Init();
    Create_InitSystem();
    FrontEnd2_SetEquipment();

    while (true)
    {
        if (SoftReboot())
        {
            ClearSoftReboot();
            WhichScreen = MAIN_MENU;
        }
        FrontEnd2_AutoTest();

        switch (WhichScreen)
        {
        case MAIN_MENU:
        {
            Uint32 choice;
            GActivePlayer = 0;
            PlayerSelect_ClearState();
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
                printf("Loading demo...\n");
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
            if (choice != MENU_BACK)
                WhichScreen = SKATER_SELECT;
            else
                WhichScreen = MAIN_MENU;
            break;
        }

        case SKATER_SELECT:
        {
            printf("MultiPlayerListCount = %d\n", GActivePlayer);
            Uint32 mode = FrontEnd2_GameMode;
            Uint32 choice;
            WhichScreen = LEVEL_SELECT;
            Reloc_Load("playsel", SMALLHEAP);
            Reloc_Call("playsel", 0, &mode, &choice);
            Reloc_Unload("playsel");
            if (!FrontEnd2_TextureSetDatabase) FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
            FrontEnd2_SkaterParts = FileIO_OpenLoad("sk2def.psx", BIGHEAP);
            if (choice != MENU_BACK)
            {
                printf("MultiPlayerListCount = %d\n", GActivePlayer);
            }
            else
            {
                if (FrontEnd2_TwoPlayer)
                    WhichScreen = MULTI_SELECT;
                else if (FrontEnd2_GameMode == GAME_CAREER)
                    WhichScreen = CAREER_SELECT;
                else
                    WhichScreen = MAIN_MENU;
            }
            FrontEnd2_SetEquipment();
            break;
        }

        case LEVEL_SELECT:
        {
            Uint32 choice;
            Reloc_Load("levelsel", BIGHEAP);
            Reloc_Call("levelsel", 0, 0, &choice);
            Reloc_Unload("levelsel");
            if (choice != MENU_BACK)
            {
                WhichScreen = PLAY_GAME;
                FrontEnd2_SelectedLevel = choice;
                GEditedPark = choice == CUSTOMLEVEL;
                if (Competition_InCompetition()) Competition_Init();
            }
            else
            {
                WhichScreen = SKATER_SELECT;
                GActivePlayer = 0;
            }
            break;
        }

        case EQUIPMENT_SELECT:
        {
            Uint32 choice;
            args[0] = FrontEnd2_GameMode;
            args[1] = GActivePad;
            Reloc_Load("EquipSel", BIGHEAP);
            Reloc_Call("EquipSel", 0, args, &choice);
            Reloc_Unload("EquipSel");
            WhichScreen = SKATER_SELECT;
            break;
        }

        case CREATE_SELECT:
        {
            Uint32 choice;
            Reloc_Load("cresel", BIGHEAP);
            Reloc_Call("cresel", 0, 0, &choice);
            Reloc_Unload("cresel");
            if (choice != MENU_BACK)
            {
                FrontEnd2_CustomSkaterEditorState = CharacterEditor::CREATE_EDITPERSONALINFO;
                WhichScreen = CREATA_SKATA;
            }
            else
            {
                WhichScreen = MAIN_MENU;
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
            if (!FrontEnd2_SkaterParts) FrontEnd2_SkaterParts = FileIO_OpenLoad("sk2def.psx", BIGHEAP);
            if (choice == MENU_BACK)
                WhichScreen = CREATE_SELECT;
            else
                WhichScreen = NEW_SKATER_EQUIPMENT;
            break;
        }

        case NEW_SKATER_EQUIPMENT:
        {
            Uint32 choice;
            args[0] = FrontEnd2_GameMode;
            args[1] = GActivePad;
            Reloc_Load("equipsel", BIGHEAP);
            Reloc_Call("equipsel", 0, args, &choice);
            Reloc_Unload("equipsel");
            if (choice == MENU_BACK)
            {
                FrontEnd2_CustomSkaterEditorState = CharacterEditor::CREATE_EDITTRICKS;
                WhichScreen = CREATA_SKATA;
            }
            else
            {
                WhichScreen = SAVE_SKATER;
            }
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
            if (!FrontEnd2_SkaterParts) FrontEnd2_SkaterParts = FileIO_OpenLoad("sk2def.psx", BIGHEAP);
            WhichScreen = SKATER_SELECT;
            break;
        }

        case STATS_EDITOR:
        {
            Uint32 choice;
            Reloc_Load("statedit", BIGHEAP);
            Reloc_Call("statedit", 0, 0, &choice);
            Reloc_Unload("statedit");
            // Both ways out lead to the same screen.
            if (choice == MENU_BACK)
                WhichScreen = SKATER_SELECT;
            else
                WhichScreen = SKATER_SELECT;
            break;
        }

        case TRICK_SELECT:
        {
            Uint32 choice;
            Reloc_Load("tricksel", BIGHEAP);
            Reloc_Call("tricksel", 0, 0, &choice);
            Reloc_Unload("tricksel");
            // Both ways out lead to the same screen.
            if (choice == MENU_BACK)
                WhichScreen = SKATER_SELECT;
            else
                WhichScreen = SKATER_SELECT;
            break;
        }

        case LEVEL_EDITOR:
            FrontEnd2_MusicLoopDesiredVol = 0;
            Mem_Delete(FrontEnd2_SkaterParts);
            FrontEnd2_SkaterParts = 0;
            delete FrontEnd2_TextureSetDatabase;
            FrontEnd2_TextureSetDatabase = 0;
            Db_Reset();
            Db_Init(EDITOR_POLYBUFFER, 1);
            if (EmptyCustomPark) SetParkNameOrEmpty("unsaved park", false);
            EditorGlobal_LoadModule();
            EditorGlobal_CallModuleFunction(ED_LAUNCH_EDITOR, 0);
            EditorGlobal_UnloadModule();
            Db_Reset();
            Db_Init(FRONTEND_POLYBUFFER, 1);
            FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
            FrontEnd2_SkaterParts = FileIO_OpenLoad("sk2def.psx", BIGHEAP);
            FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
            if (FrontEnd2_MusicLoopVoice != NoMusicLoop)
            {
                SFX_Stop(FrontEnd2_MusicLoopVoice);
                FrontEnd2_MusicLoopVoice = NoMusicLoop;
            }
            FrontEnd2_BeginMusicLoop();
            if (FrontEnd2_PlayFromEditor)
            {
                if (FrontEnd2_TwoPlayer)
                    FrontEnd2_GameMode = GAME_HORSE;
                else
                    FrontEnd2_GameMode = GAME_PRACTICE;
                GEditedPark = 1;
                FrontEnd2_SelectedLevel = CUSTOMLEVEL;
                WhichScreen = PLAY_GAME;
            }
            else
            {
                GEditedPark = 0;
                WhichScreen = MAIN_MENU;
            }
            break;

        case PLAY_GAME:
        {
            FrontEnd2_MusicLoopDesiredVol = 0;
            StartScreen = 0;
            Mem_Delete(FrontEnd2_SkaterParts);
            FrontEnd2_SkaterParts = 0;
            delete FrontEnd2_TextureSetDatabase;
            FrontEnd2_TextureSetDatabase = 0;
            LaunchTheDamnGame(FrontEnd2_SelectedLevel, FrontEnd2_GameMode);
            if (DemoTimer)
            {
                Set_Selected_Skater(FrontEnd2_LastSkater[0], 0);
                Set_Selected_Skater(FrontEnd2_LastSkater[1], 1);
                DemoTimer = 0;
            }
            Front_ClearGVideoRestartData();
            if (IsReplayMode()) printf("Free replay buffers here\n");
            if (FrontEnd2_PlayFromEditor)
            {
                WhichScreen = LEVEL_EDITOR;
                break;
            }
            printf("StartScreen = %d\n", StartScreen);
            if (StartScreen == START_LEVEL)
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
            }
            else
            {
                WhichScreen = MAIN_MENU;
            }
            break;
        }

        case MULTI_SELECT:
        {
            Uint32 choice;
            GActivePlayer = 0;
            gTheState = FrontEnd2_GameMode;
            Reloc_Load("multisel", BIGHEAP);
            Reloc_Call("multisel", 0, 0, &choice);
            Reloc_Unload("multisel");
            FrontEnd2_GameMode = gTheState;
            if (choice != MENU_BACK)
                WhichScreen = SKATER_SELECT;
            else
                WhichScreen = MAIN_MENU;
            break;
        }

        case OPTIONS:
        {
            Uint32 choice;
            Reloc_Load("options", BIGHEAP);
            Reloc_Call("options", 0, 0, &choice);
            Reloc_Unload("options");
            WhichScreen = MAIN_MENU;
            if (IsReplayMode())
            {
                WhichScreen = PLAY_GAME;
            }
            if (FrontEnd2_EnterCredits) WhichScreen = CREDITS;
            break;
        }

        case CREDITS:
            Reloc_Load("credits", BIGHEAP);
            Reloc_Call("credits", 0, 0, 0);
            Reloc_Unload("credits");
            WhichScreen = OPTIONS;
            break;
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
            Sint32 slot = GetCustomSkaterSlotIndex(skater);
            printf("SWAPPING CUSTOM SKATER INFO IN, ID %d, slot %d\n", skater, slot);
            Mem_Swap(&GCareer.CustomSkaterInfo[slot], GVideoRestart.CustomSkater[i], sizeof(SCustomInfo));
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
            Sint32 slot = GetCustomSkaterSlotIndex(oldSkater);
            printf("SWAPPING CUSTOM SKATER INFO OUT, ID %d, slot %d\n", oldSkater, slot);
            Mem_Swap(&GCareer.CustomSkaterInfo[slot], GVideoRestart.CustomSkater[i], sizeof(SCustomInfo));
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

    kickIt(selected_level);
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
        Db_Init(EDITOR_POLYBUFFER, 1);
    else
        Db_Init(FRONTEND_POLYBUFFER, 1);
    FrontEnd2_TextureSetDatabase = new CreateTextureSetDatabase;
    FrontEnd2_SkaterParts = FileIO_OpenLoad("sk2def.psx", BIGHEAP);
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
    if (FrontEnd2_MusicLoopVoice != NoMusicLoop)
    {
        SFX_Stop(FrontEnd2_MusicLoopVoice);
        FrontEnd2_MusicLoopVoice = NoMusicLoop;
    }
    FrontEnd2_BeginMusicLoop();
    if (replay) SwapReplayInfoOut();
}

/** Starts the menu music from its beginning, at its current volume whatever the level of the sound effects. */
void FrontEnd2_BeginMusicLoop(void)
{
    Sint32 savedLevel = SFXLEVEL;
    SFXLEVEL = MaxSoundVolume;
    FrontEnd2_MusicLoopVoice = SFX_PlayX(SND_MUSICLOOP1, FrontEnd2_MusicLoopCurrentVol, 0);
    SFXLEVEL = savedLevel;
}

/**
 * Move the shell music's volume a step toward the volume wanted, and stop the
 * music once it has faded out.
 */
void FrontEnd2_UpdateMusicLoop(void)
{
    if (FrontEnd2_MusicLoopVoice == NoMusicLoop) return;

    if (FrontEnd2_MusicLoopCurrentVol == FrontEnd2_MusicLoopDesiredVol)
    {
        if (FrontEnd2_MusicLoopDesiredVol == 0)
        {
            SFX_Stop(FrontEnd2_MusicLoopVoice);
            FrontEnd2_MusicLoopVoice = NoMusicLoop;
        }
        return;
    }

    if (FrontEnd2_MusicLoopCurrentVol < FrontEnd2_MusicLoopDesiredVol)
    {
        FrontEnd2_MusicLoopCurrentVol += MusicLoopFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol) FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;

        SFX_ModifyVol(FrontEnd2_MusicLoopVoice, FrontEnd2_MusicLoopCurrentVol, FrontEnd2_MusicLoopCurrentVol);
    }
    else if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol)
    {
        FrontEnd2_MusicLoopCurrentVol -= MusicLoopFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol < FrontEnd2_MusicLoopDesiredVol) FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;

        SFX_ModifyVol(FrontEnd2_MusicLoopVoice, FrontEnd2_MusicLoopCurrentVol, FrontEnd2_MusicLoopCurrentVol);
    }
}

/**
 * Notes the boards of the players' skaters in the career. A player with another
 * skater than before starts with that skater's first board.
 */
static void FrontEnd2_SetEquipment(void)
{
    printf("in FrontEnd2_SetEquipment()\n");
    for (Sint32 i = 0; i < 2; i++)
    {
        Sint32 skater = FrontEnd2_SkaterManager.GetSkaterID(i);
        if (GPreferences.Skater[i] != skater)
        {
            printf("changing LastSkater[%d] from %d to %d\n", i, GPreferences.Skater[i], skater);
            GPreferences.Skater[i] = skater;
            GCareer.LastDeckSet[i] = GPreferences.DeckOwner[i] = skater;
            GCareer.LastDeck[i] = GPreferences.Deck[i] = 0;
        }
        else
        {
            GCareer.LastDeckSet[i] = GPreferences.DeckOwner[i];
            GCareer.LastDeck[i] = GPreferences.Deck[i];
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
