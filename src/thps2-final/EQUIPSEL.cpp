// EQUIPSEL.cpp -- The equipment screen: a window with the skater's boards on turning
// barrels or with the trucks, the qualities of the board, and the cash to buy it with.

#include "CAREER.h"
#include "DB.h"
#include "DBAPI.h"
#include "DIALOGBOX.h"
#include "FILEIO.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "GAMEPREFERENCES.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "M3D.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MEM.h"
#include "MENU.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "PANEL.h"
#include "PDOUBLEBUFFER.h"
#include "PLAYERS.h"
#include "PRE.h"
#include "PREMGR.h"
#include "PROMPTSCREENELEMENT.h"
#include "PSXREGION.h"
#include "RELOC.h"
#include "SCAMERA.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "SPOOL.h"
#include "SVIEWPORT.h"
#include "UTILS.h"
#include <LIBGPU.H>
#include <LIBGTE.H>
#include <STDIO.H>
#include "M3DSCREENELEMENT.h"
#include "EQUIPSCREEN.h"
#include "EQUIPSEL.h"
#include "MENUITEMS.h"
#include "SCREENELEMENTS.h"
#include "FRONTTOOLS.h"

/** Skaters whose boards a built skater can look at. */
static const Sint32 ProfessionalCount = 13;

/** Boards of a built skater that do not make the next one dearer: all but one of the ten he starts with. */
static const Sint32 FreeCustomDecks = 9;

/** Where a prompt that is out of use on this screen moves to. */
enum { LoweredPromptY = 280 };

/** Columns a hidden logo and the shown one move to. */
static const Sint32 HiddenLogoX = 800;
static const Sint32 LogoX = 462;

/** Distance a selector slides in or out. */
static const Sint32 OUTSIDE_DISTANCE = 600;

/** Distance between two barrels. */
static const Sint32 SET_WINDOW_SIZE = 2000;

/** Boards whose pictures are kept in memory. */
static const Sint32 MAX_DECKS_IN_MEMORY = 24;

/** Each board that a skater has makes the next one dearer by this. */
static const Sint32 DeckPriceStep = 250;

/** Place of the two letters of the sponsor in the name of a board's picture. */
enum { SponsorLetters = 3 };

/** Column of the cash window when it is out of sight. */
enum { HiddenCashX = -180 };

/** The arrows are hidden in this many frames at the end of a blink. */
enum { ArrowHiddenTime = 10 };

/** Letters that are looked through for the end of a first name. */
enum { MaxFirstNameLength = 10 };

/** Distance a selector slides in each frame. */
enum { INCREMENT = 55 };

/** Turn of a barrel in each frame, far from its target and close to it, and its climb. */
enum { FAST_WHEEL_INCREMENT = 0x80, WHEEL_INCREMENT = 0x40, SET_WINDOW_INC = 100 };

/** Turn of the trucks in each frame. */
enum { TruckTurn = 16 };

/** Color of the frame around the window, packed as 0x00BBGGRR: a green. */
enum { FrameColor = 0xA000 };

/** The tool over the trucks: its two heights and its speeds. */
enum { TOOL_HIGH = -75, TOOL_LOW = 5, TOOL_Y_INC = 15, TOOL_ROT_INC = 160 };

/** For what has not been shown yet, for no board that is to be shown next, and for a board with no price. */
enum { NothingShown = -1, NoNextBoard = -1, NoPrice = -1 };

/** Texture for DeckAllocator::Show that keeps the one it has. */
enum { SameTexture = -1 };

/** File shown for a board without a picture. */
#define DEFAULT_DECK_PICTURE "s2d__00z.bmp"

/** Rows of the board's qualities; the last one is not shown. */
enum EBoardStat { BOARD_OLLIE, BOARD_SPEED, BOARD_BALANCE, BOARD_TRUCKS, BOARD_UNUSED };

/** A board of a skater, and its picture while that is in memory. */
class DeckAllocator
{
public:
    DeckAllocator(char *filename, char *pDefault, bool locked);
    ~DeckAllocator();
    void PutInMemory(char *pBuf);
    void Clear();
    /** Ask for the board to be put on the barrel or taken off it; SameTexture keeps the texture. */
    void RequestVramPlacement(bool in, Uint32 checksum);
    /** Put the picture on the barrel if that has to change. */
    void UpdateVram();
    /** Test whether this picture is to be loaded no later than another. */
    bool HigherPriorityThan(DeckAllocator *pOtherDeck);

    /** Boards and barrels between this board and the one in front. */
    Sint8 mDeckDistance;
    Sint8 mSetDistance;
    char *mpData;
    char mFilename[16];
    Sint32 mInMemory;
    Sint32 mLocked;
    Sint32 mInVramRequest;
    Sint32 mOutVramRequest;
    Sint32 mInVram;
    /** Whether the barrel has this picture, not the default one. */
    Sint32 mMainImageInVram;
    char *mpDefaultBmp;
    Uint32 mChecksum;
};

/** One entry in the list of pictures to load. */
struct AllocatorStackItem
{
    DeckAllocator *deck;
    AllocatorStackItem *next;
};

/** Loads the pictures of the boards in the background, nearest first. */
class DeckSpooler
{
public:
    enum EState {
        STATE_IDLE,
        STATE_LOADING,
        /** The list has been replaced while a picture is on its way. */
        STATE_NEW_LIST
    };

    DeckSpooler(Sint32 maxLoaded);
    ~DeckSpooler();
    void Clear();
    /** Put a board into the list, by its distance. */
    void Add(DeckAllocator *pDeck);
    /** Start loading the list, and free what is too far away. */
    void Spool();
    void BeginSpoolingCurrentItem();
    /** Go on with the next picture once one has arrived; return false until then. */
    bool Update();
    void List();

    Sint32 mMaxInMemory;
    AllocatorStackItem *mpStack;
    AllocatorStackItem *mpSpoolingItem;
    /** First entry that is not to be loaded. */
    AllocatorStackItem *mpSpoolStopItem;
    char *mpSpoolBuf;
    Sint32 mSpoolState;
};

void EquipSel_CleanUpModule(void);
void EquipSel_DoEquipSel_(const Uint32 *p_in, Uint32 *p_out);
Sint32 EquipSel_Main(Sint32 gameMode, Sint32 player);

/**
 * Tell the main program which functions of this module it can call. This has to
 * be the first function of the module.
 */
void EquipSel_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = EquipSel_CleanUpModule;
    pModule->user_functions[0] = EquipSel_DoEquipSel_;
}

/** Nothing has to be cleaned up before the module is thrown away. */
void EquipSel_CleanUpModule(void)
{
}

/** Run the screen for the main program, for a game mode and a player. */
void EquipSel_DoEquipSel_(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = EquipSel_Main(p_in[0], p_in[1]);
}

/**
 * Let a player choose a board and trucks, until the choice is accepted or left.
 *
 * @return 1 when a board has been chosen or the game is started over, or MENU_BACK.
 */
Sint32 EquipSel_Main(Sint32 gameMode, Sint32 player)
{
    FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);
    TheSkater = FrontEnd2_SkaterManager.GetSkaterID();
    ThePlayer = player;
    SelectedSet = GCareer.LastDeckSet[player];
    SelectedDeck = GCareer.LastDeck[player];
    IsCareerMode = gameMode == GAME_CAREER;

    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    // Fill the video memory for textures, right of the picture, with dark red.
    RECT hidden;
    setRECT(&hidden, SCREENWIDTH, 0, SCREENWIDTH, PageSize);
    ClearImage(&hidden, 128, 0, 0);

    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2menu1.fnt");

    EquipScreen *pScreen = new EquipScreen;
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    PREMgr->unloadPRE("equipsel.pre");
    PREMgr->unloadPRE("eqlogos.pre");

    Sint32 result = MENU_BACK;
    Utils_StopFade();
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        if (pScreen->isDone(&result)) break;

        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        pScreen->update();
        pScreen->draw();
        DrawSync(0);
        Pause(1);

        // Show each picture for at least two vertical blanks.
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }

        Db_DisplayDraw();
        PollHost();
        if (SoftReboot()) break;
    }

    Db_FlipClear();
    Db_SkyColor = oldSkyColor;
    delete pScreen;
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2menu1.fnt");
    return result;
}

static bool OwnsDeck(Sint32 skater, Sint32 deck);

/**
 * Return the cost of a board: more for each board the skater has, without the free ones of a
 * built skater, and 0 if this is one of them.
 */
static Sint32 GetDeckPrice(Sint32 set, Sint32 deck)
{
    Sint32 owned = 0;
    for (Sint32 i = 0; i < EXTENDED_DECKS_IN_BARREL; i++)
    {
        if (OwnsDeck(set, i)) owned++;
    }

    Sint32 price;
    if (Stats[set].Flags & SKATER_CUSTOM)
        price = owned < FreeCustomDecks ? 0 : (owned - FreeCustomDecks) * DeckPriceStep;
    else
        price = owned * DeckPriceStep;
    if (OwnsDeck(set, deck)) return 0;
    return price;
}

/** Pay for a board and give it to the skater. */
static void BuyDeck(Sint32 skater, Sint32 deck)
{
    Career_GetCharacterProgress(skater)->Cash -= GetDeckPrice(skater, deck);
    Career_GetCharacterProgress(skater)->PurchasedDecks |= 1 << deck;
}

/** Test whether a skater has a board. */
static bool OwnsDeck(Sint32 skater, Sint32 deck)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(skater);
    Sint32 mask = 1 << deck;
    return (progress->PurchasedDecks & mask) != 0;
}

/** Test whether a board is one of the skater's own, which are the only ones for sale. */
static bool IsOwnDeck(Sint32 skater, Sint32 deck)
{
    return TheSkater == skater;
}

/** Test whether the skater can buy a board and has the cash for it. */
static bool CanBuyDeck(Sint32 skater, Sint32 deck)
{
    if (!IsOwnDeck(skater, deck)) return false;
    return Career_GetCharacterProgress(TheSkater)->Cash >= GetDeckPrice(skater, deck);
}

/** Allocate cleared memory for what has no class of its own for that. */
void *operator new(Uint32 size) throw()
{
    void *storage = Mem_New(size, SMALLHEAP, 1, 0);
    Uint32 *pClear = (Uint32 *)storage;
    Uint32 numWords = (size + 3) / 4;
    for (Uint32 i = 0; i < numWords; i++)
        *pClear++ = 0;
    return storage;
}

/** Free such memory. */
void operator delete(void *storage) throw()
{
    Mem_Delete(storage);
}

/** Load the background, and make the prompts, the logos and the parts of the screen. */
EquipScreen::EquipScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mBackground = new Sprite2("s2bgd5.bmp", 1, 0, 0);
    mBackground->removeFromMemory();

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.SpaceY = 0;
    mFont2.Scale = NormalTextScale;

    mFont1 = *FontManager::GetFont("s2font1.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;

    mPromptItem[PROMPT_SELECT] = new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptSelect, &mFont2, 33, PromptY, StartAtHome, HiddenPromptY);
    mPromptItem[PROMPT_SPONSOR] = new PromptScreenElement("s2prmpt5.bmp", GameText.pSponsor, &mFont2, 131, PromptY, StartAtHome, HiddenPromptY);
    mPromptItem[PROMPT_TRUCKS] = new PromptScreenElement("s2prmpt0.bmp", GameText.pTrucks, &mFont2, 230, PromptY, StartAtHome, HiddenPromptY);
    mPromptItem[PROMPT_ACCEPT] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 321, PromptY, StartAtHome, HiddenPromptY);
    mPromptItem[PROMPT_BACK] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 412, PromptY, StartAtHome, HiddenPromptY);
    mPromptItem[PROMPT_DECKS] = new PromptScreenElement("s2prmpt0.bmp", GameText.pDeck, &mFont2, 230, LoweredPromptY, StartAtHome, StartAtHome);
    for (Sint32 i = 0; i < NUM_PROMPTS; i++)
        addItem(mPromptItem[i]);

    BoardStatsScreenElement *pBoardStats = new BoardStatsScreenElement(146, 46, StartAtHome, StartAtHome);
    mDeckName = new DeckNameScreenElement(61, 36, StartAtHome, StartAtHome);
    mCashWindow = new CashWindow(75, 164, HiddenCashX, 164);
    mCashWindow->SetOnScreen(IsCareerMode);
    mModelsWindow = new ModelScreenElement(370, 112, StartAtHome, StartAtHome);

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (!(Stats[i].Flags & SKATER_SECRET) && !(Stats[i].Flags & SKATER_CUSTOM))
        {
            char code[3];
            char name[16];
            code[0] = Stats[i].Boards[0].BoardTexture[SponsorLetters];
            code[1] = Stats[i].Boards[0].BoardTexture[SponsorLetters + 1];
            code[2] = 0;
            sprintf(name, "s2logo%s.bmp", code);
            mpLogo[i] = new SpriteScreenElement(name, HiddenLogoX, 57, StartAtHome, StartAtHome, JUST_CENTER, JUST_CENTER);
            addItem(mpLogo[i]);
        }
        else
        {
            mpLogo[i] = 0;
        }
    }

    addItem(mCashWindow);
    addItem(mModelsWindow);
    addItem(pBoardStats);
    addItem(mDeckName);
    mAsking = 0;
    mpDialog = 0;
    mIsDone = 0;
    mWhichSelector = MODE_DECKS;
}

/** Free the background; the list frees the rest. */
EquipScreen::~EquipScreen()
{
    delete mBackground;
}

/** Draw the question if there is one, the parts of the screen, and the background. */
void EquipScreen::draw()
{
    if (mpDialog) mpDialog->draw();
    ScreenElementList::draw(0, 0);
    mBackground->draw(0, 0, 1);
}

/**
 * Handle the answer to the question whether to buy a board, then the buttons:
 * the directions go to the model on show, Circle changes between the boards and
 * the trucks, and X goes back from the trucks, takes a board or asks whether to
 * buy it, as Start does. Move the parts of the screen after that.
 */
void EquipScreen::update()
{
    if (mAsking == 1)
    {
        mpDialog->update();
        Sint32 press = Menu_GetPress(0, false);
        Sint32 answer = mpDialog->processPress(press, ThePlayer);
        if (answer != DIALOG_WAITING)
        {
            if (answer == DIALOG_YES)
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                mModelsWindow->UnlockDeck(SelectedSet, SelectedDeck);
                BuyDeck(SelectedSet, SelectedDeck);
            }
            else
            {
                SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            }
            delete mpDialog;
            mpDialog = 0;
            mAsking = 0;
        }
    }

    if (Pad[ThePlayer].Left.Triggered)
    {
        Pad[ThePlayer].Left.Triggered = 0;
        mModelsWindow->handleInput(EQUIP_LEFT);
    }
    if (Pad[ThePlayer].Right.Triggered)
    {
        Pad[ThePlayer].Right.Triggered = 0;
        mModelsWindow->handleInput(EQUIP_RIGHT);
    }
    if (Pad[ThePlayer].Up.Triggered)
    {
        Pad[ThePlayer].Up.Triggered = 0;
        mModelsWindow->handleInput(EQUIP_UP);
    }
    if (Pad[ThePlayer].Down.Triggered)
    {
        Pad[ThePlayer].Down.Triggered = 0;
        mModelsWindow->handleInput(EQUIP_DOWN);
    }

    if (Pad[ThePlayer].Circle.Triggered || (mWhichSelector == MODE_TRUCKS && Pad[ThePlayer].X.Triggered))
    {
        Pad[ThePlayer].Circle.Triggered = 0;
        Pad[ThePlayer].X.Triggered = 0;
        if (++mWhichSelector == NUM_MODES) mWhichSelector = MODE_DECKS;

        switch (mWhichSelector)
        {
        case MODE_DECKS:
            mPromptItem[PROMPT_SPONSOR]->mHomeY = PromptY;
            mPromptItem[PROMPT_TRUCKS]->mHomeY = PromptY;
            mPromptItem[PROMPT_DECKS]->mHomeY = LoweredPromptY;
            if (IsCareerMode) mCashWindow->SetOnScreen(true);
            break;
        case MODE_TRUCKS:
            mPromptItem[PROMPT_SPONSOR]->mHomeY = LoweredPromptY;
            mPromptItem[PROMPT_TRUCKS]->mHomeY = LoweredPromptY;
            mPromptItem[PROMPT_DECKS]->mHomeY = PromptY;
            if (IsCareerMode) mCashWindow->SetOnScreen(false);
            break;
        }
        mModelsWindow->Select(mWhichSelector);
    }

    if (!mAsking && mWhichSelector == MODE_DECKS && (Pad[ThePlayer].X.Triggered || Pad[ThePlayer].Start.Triggered))
    {
        Pad[ThePlayer].X.Triggered = 0;
        Pad[ThePlayer].Start.Triggered = 0;
        if (OwnsDeck(SelectedSet, SelectedDeck))
        {
            GPreferences.Skater[ThePlayer] = TheSkater;
            GCareer.LastDeck[ThePlayer] = SelectedDeck;
            GPreferences.Deck[ThePlayer] = SelectedDeck;
            GPreferences.SkaterDeck[TheSkater] = SelectedDeck;
            GCareer.LastDeckSet[ThePlayer] = SelectedSet;
            GPreferences.DeckOwner[ThePlayer] = SelectedSet;
            GPreferences.SkaterDeckOwner[TheSkater] = SelectedSet;
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            mIsDone = 1;
        }
        else if (IsCareerMode)
        {
            if (CanBuyDeck(SelectedSet, SelectedDeck))
            {
                char question[32];
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                sprintf(question, GameText.pSpendOnDeck, GetDeckPrice(SelectedSet, SelectedDeck));
                mAsking = 1;
                mpDialog = new DialogBox(&mFont1, question, 256, 120);
            }
            else
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            }
        }
        else
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }

    mDeckName->update(SelectedSet, SelectedDeck);

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (mpLogo[i]) mpLogo[i]->mHomeX = HiddenLogoX;
    }
    if (mpLogo[SelectedSet]) mpLogo[SelectedSet]->mHomeX = LogoX;

    ScreenElementList::update();
}

/** Nothing has to be refreshed. */
void EquipScreen::refresh()
{
}

/**
 * Report whether the screen is done: with the result 1 after a board was taken, and with
 * MENU_BACK for the triangle button, unless a question is on show.
 */
Sint32 EquipScreen::isDone(Sint32 *pResult)
{
    *pResult = 1;
    if (Pad[ThePlayer].Triangle.Triggered && !mAsking)
    {
        Pad[ThePlayer].Triangle.Triggered = 0;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        *pResult = MENU_BACK;
        mIsDone = 1;
    }
    return mIsDone;
}

/** Load the dots and make the rows. */
BoardStatsScreenElement::BoardStatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElement(homeX, homeY, screenX, screenY)
{
    mpBarSprite = new Sprite2("s2dots2.bmp", 1, 0, 0);
    for (Sint32 i = 0; i < NUM_BARS; i++)
        mpLightBar[i] = new LightBar(0, mpBarSprite, i + 4, 5);
    mUnusedStat = -1;
    mUnusedValue = mUnusedOldValue = -1;
}

/** Free the rows and the dots. */
BoardStatsScreenElement::~BoardStatsScreenElement()
{
    for (Sint32 i = 0; i < NUM_BARS; i++)
        delete mpLightBar[i];
    delete mpBarSprite;
}

/** Draw the rows below each other. */
void BoardStatsScreenElement::draw(Sint32 x, Sint32 y)
{
    for (Sint32 i = 0; i < NUM_BARS; i++)
        mpLightBar[i]->draw(mScreenX + x, mScreenY + y + i * 8);
}

/**
 * Show the qualities that go with the number of boards the skater has, whichever they are.
 * Mark those of one board more while one of his boards that is still for sale is in front.
 */
void BoardStatsScreenElement::update()
{
    for (Sint32 i = 0; i < NUM_BARS; i++)
    {
        Sint32 owned = CountDecks();
        Sint32 value = GetBoardStat(i, TheSkater, owned - 1);
        Sint32 next = OwnsDeck(SelectedSet, SelectedDeck) || SelectedSet != TheSkater ? value : GetBoardStat(i, SelectedSet, owned);
        mpLightBar[i]->setValues(value, next);
    }
    ScreenElement::update();
}

/**
 * Return the ollie, speed or balance of a board, or how loose the trucks are. Nothing is
 * returned for a row that does not exist.
 */
Sint32 BoardStatsScreenElement::GetBoardStat(Sint32 stat, Sint32 skater, Sint32 deck)
{
    switch (stat)
    {
    case BOARD_OLLIE: return GetBoardInfoPointer(skater, deck)->ollie;
    case BOARD_SPEED: return GetBoardInfoPointer(skater, deck)->speed;
    case BOARD_BALANCE: return GetBoardInfoPointer(skater, deck)->balance;
    case BOARD_TRUCKS: return GCareer.LastTrucks[ThePlayer] * 2 + 1;
    case BOARD_UNUSED: return GetBoardInfoPointer(skater, deck)->unused[1];
    }
}

/** Count the boards the skater has. */
Sint32 BoardStatsScreenElement::CountDecks()
{
    Sint32 owned = 0;
    for (Sint32 i = 0; i < EXTENDED_DECKS_IN_BARREL; i++)
    {
        if (OwnsDeck(TheSkater, i)) owned++;
    }
    return owned;
}

/** Make the two lines and the window behind them. */
CashWindow::CashWindow(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mOrigHomeX = homeX;

    mFont = *FontManager::GetFont("s2menu1.fnt");
    mFont.JustX = JUST_LEFT;
    mFont.JustY = JUST_BASELINE;
    mFont.setRGB(128, 128, 128);
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.setRGB(128, 128, 128);
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;

    Sint32 y = 12;
    mpText[0] = new TextScreenElement(GameText.pCash, &mFont, 0, y, StartAtHome, StartAtHome);
    mpScore[0] = new ScoreScreenElement(0, &mFont2, 84, y);
    y += 12;
    mpText[1] = new TextScreenElement(GameText.pCost, &mFont, 0, y, StartAtHome, StartAtHome);
    mpScore[1] = new ScoreScreenElement(0, &mFont2, 84, y);
    mpBackground = new SpriteScreenElement("s2win6.bmp", -20, -10, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);

    for (Sint32 i = 0; i < LineCount; i++)
    {
        addItem(mpText[i]);
        addItem(mpScore[i]);
    }
    addItem(mpBackground);

    mSet = mDeck = NothingShown;
    mCash = NothingShown;
}

/** The list frees the lines. */
CashWindow::~CashWindow()
{
}

/** Show other amounts when the board or the cash has changed. */
void CashWindow::update()
{
    if (mSet != SelectedSet || mDeck != SelectedDeck || mCash != Career_GetCharacterProgress(TheSkater)->Cash)
    {
        mCash = Career_GetCharacterProgress(TheSkater)->Cash;
        mSet = SelectedSet;
        mDeck = SelectedDeck;
        mpScore[0]->setValue(Career_GetCharacterProgress(TheSkater)->Cash);
        if (IsOwnDeck(SelectedSet, SelectedDeck))
            mpScore[1]->setValue(GetDeckPrice(SelectedSet, SelectedDeck));
        else
            mpScore[1]->setValue(NoPrice);
    }
    ScreenElementList::update();
}

/** Give the window its place in the screen or one to the left of it. */
void CashWindow::SetOnScreen(Sint32 onscreen)
{
    if (onscreen)
        mHomeX = mOrigHomeX;
    else
        mHomeX = HiddenCashX;
    mOnScreen = onscreen;
}

/** Load the arrows and both models, and put the camera in front of them. */
ModelScreenElement::ModelScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElement(homeX, homeY, screenX, screenY)
{
    mpArrow[0] = new Sprite2("s2arrow1.bmp", 1, 0, 0);
    mpArrow[1] = new Sprite2("s2arrow2.bmp", 1, 0, 0);
    mpArrow[2] = new Sprite2("s2arrow4.bmp", 1, 0, 0);
    mpArrow[3] = new Sprite2("s2arrow5.bmp", 1, 0, 0);
    for (Sint32 i = 0; i < ArrowCount; i++)
    {
        mpArrow[i]->JustX = JUST_CENTER;
        mpArrow[i]->JustY = JUST_CENTER;
    }
    mArrowTimer = 0;

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = 0;
    MikeCamera[0].Position.vz = -300;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mWidth = 250;
    mHeight = 180;
    mpSelector[MODE_DECKS] = new DeckDisplay;
    mpSelector[MODE_TRUCKS] = new TruckDisplay;
    Select(MODE_DECKS);
}

/** Free both models and the arrows. */
ModelScreenElement::~ModelScreenElement()
{
    for (Sint32 i = 0; i < NUM_MODES; i++)
        delete mpSelector[i];
    for (Sint32 i = 0; i < ArrowCount; i++)
        delete mpArrow[i];
}

/** Move both models. */
void ModelScreenElement::update()
{
    for (Sint32 i = 0; i < NUM_MODES; i++)
        mpSelector[i]->update();
    ScreenElement::update();
}

/** Draw the blinking arrows and the models inside the window. */
void ModelScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 left = mScreenX + x - (mWidth >> 1);
    Sint32 top = mScreenY + y - (mHeight >> 1);
    Sint32 right = left + mWidth;
    Sint32 bottom = top + mHeight;
    Sint32 innerLeft = left + 30;
    Sint32 innerRight = right - 30;
    Sint32 innerTop = top - 8;
    Sint32 innerBottom = bottom + 8;

    if (mArrowTimer == 0) mArrowTimer = ArrowBlinkTime;
    if (mArrowTimer > ArrowHiddenTime)
    {
        Sint32 middleY = (top + bottom) >> 1;
        mpArrow[0]->draw(innerLeft, middleY, 0);
        mpArrow[1]->draw(innerRight, middleY, 0);
        if (!mpSelector[mWhichSelector]->mSingle)
        {
            Sint32 middleX = (left + right) >> 1;
            mpArrow[2]->draw(middleX, top - 2, 0);
            mpArrow[3]->draw(middleX, innerBottom, 0);
        }
    }
    mArrowTimer--;

    pViewport->xL = left;
    pViewport->yT = top;
    pViewport->xR = right;
    pViewport->yB = bottom;
    M3d_RenderSetup(&MikeCamera[0], pViewport, pDoubleBuffer->OrderingTable);
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
    for (Sint32 i = 0; i < NUM_MODES; i++)
        mpSelector[i]->draw(mScreenX + x, mScreenY + y);
    SetClippingBox2(innerLeft, innerTop, innerRight - innerLeft, innerBottom - innerTop, 1);
    M3d_RenderCleanup();

    // Nothing ever hides this element, so there is no frame: it looks like a mistake of the
    // original.
    Sint32 color = FrameColor;
    if (mHide)
    {
        DrawLine(left, top, right, top, color);
        DrawLine(left, bottom, right, bottom, color);
        DrawLine(left, top, left, bottom, color);
        DrawLine(right, top, right, bottom, color);
    }
}

/** Pass a press on to the model in the window. */
void ModelScreenElement::handleInput(Sint32 press)
{
    mpSelector[mWhichSelector]->handleInput(press);
}

/** Slide the boards or the trucks in, and the other out. */
void ModelScreenElement::Select(Sint32 mode)
{
    mWhichSelector = mode;
    for (Sint32 i = 0; i < NUM_MODES; i++)
        mpSelector[i]->Select(i == mWhichSelector);
}

/** Show a board that has just been bought. */
void ModelScreenElement::UnlockDeck(Sint32 set, Sint32 deck)
{
    ((DeckDisplay *)mpSelector[MODE_DECKS])->UnlockDeck(set, deck);
}

/** Start without a name. */
DeckNameScreenElement::DeckNameScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mFont = *FontManager::GetFont("s2font1.fnt");
    mFont.JustX = JUST_LEFT;
    mFont.JustY = JUST_BASELINE;
    mFont.R = 128;
    mFont.G = 128;
    mFont.B = 128;
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;

    mpName = new NameScreenElement(" ", &mFont, false, -262, 0, StartAtHome, StartAtHome);
    mOriginalHomeX = mHomeX;
    addItem(mpName);
    mTargetSet = NoNextBoard;
    mTargetDeck = NoNextBoard;
}

/** The list frees the name. */
DeckNameScreenElement::~DeckNameScreenElement()
{
}

/**
 * Show the name of a board. For another skater's board that he has not got yet, and outside
 * the career for one of the skater's own, show how it can be had instead.
 */
void DeckNameScreenElement::update(Sint32 set, Sint32 deck)
{
    if (set != mTargetSet || deck != mTargetDeck)
    {
        mTargetSet = set;
        mTargetDeck = deck;
        // Far enough to the left for the longer one of the two names.
        Sint32 width = mFont.width(GetBoardInfoPointer(mSet, mDeck)->BoardName);
        Sint32 nextWidth = mFont.width(GetBoardInfoPointer(mTargetSet, mTargetDeck)->BoardName);
        mpName->mHomeX = (nextWidth < width ? -width : -nextWidth) - mScreenX - 10;
        mState = STATE_LEAVING;
    }

    switch (mState)
    {
    case STATE_CHANGE:
        mSet = mTargetSet;
        mDeck = mTargetDeck;
        mpName->mHomeX = 0;
        if (mSet != TheSkater && !OwnsDeck(mSet, mDeck))
        {
            char firstName[16];
            char text[48];
            CopyFirstName(mSet, firstName);
            sprintf(text, GameText.pUnlockWith, firstName);
            mpName->setString(text);
        }
        else if (!IsCareerMode && !OwnsDeck(mSet, mDeck))
        {
            mpName->setString(GameText.pUnlockInCareerMode);
        }
        else
        {
            mpName->setString(GetBoardInfoPointer(mSet, mDeck)->BoardName);
        }
        mHomeX = mOriginalHomeX;
        mScreenX = mOriginalHomeX;
        mState = STATE_SHOWN;
        break;
    case STATE_LEAVING:
        if (mpName->mAtHome) mState = STATE_CHANGE;
        break;
    }
    ScreenElementList::update();
}

/**
 * Copy the name of a skater up to the first space, or MaxFirstNameLength characters of it. A
 * mistake of the original: in the second case the copy has no end.
 */
void DeckNameScreenElement::CopyFirstName(Sint32 skater, char *pName)
{
    for (Sint32 i = 0; i < MaxFirstNameLength; i++)
    {
        pName[i] = Stats[skater].Name[i];
        if (pName[i] == ' ')
        {
            pName[i] = 0;
            return;
        }
    }
}

/** Start outside the window. */
EquipSelector::EquipSelector()
{
    mWindowState = OUTSIDE_WINDOW;
    mWindowX = OUTSIDE_DISTANCE;
    mTargetWindowX = 0;
    mSelected = 0;
}

/** Nothing has to be freed. */
EquipSelector::~EquipSelector()
{
}

/** Start to slide in from the right, or out to the left. */
void EquipSelector::Select(bool selected)
{
    mSelected = selected;
    if (selected)
    {
        if (mWindowState == OUTSIDE_WINDOW)
        {
            mWindowState = ENTERING_WINDOW;
            mTargetWindowX = 0;
        }
    }
    else if (mWindowState != OUTSIDE_WINDOW)
    {
        mWindowState = LEAVING_WINDOW;
        mTargetWindowX = -OUTSIDE_DISTANCE;
    }
}

/** Slide a step; what has left on one side comes back from the other. */
void EquipSelector::update()
{
    if (mWindowState == INSIDE_WINDOW || mWindowState == OUTSIDE_WINDOW) return;

    mWindowX -= INCREMENT;
    if (mWindowX > mTargetWindowX) return;

    mWindowX = mTargetWindowX;
    switch (mWindowState)
    {
    case ENTERING_WINDOW: mWindowState = INSIDE_WINDOW; break;
    case LEAVING_WINDOW:
        // Start over outside the window; come back at once if it was selected again meanwhile.
        mWindowState = OUTSIDE_WINDOW;
        mWindowX = OUTSIDE_DISTANCE;
        mTargetWindowX = 0;
        if (mSelected)
            mWindowState = ENTERING_WINDOW;
        else
            mWindowState = OUTSIDE_WINDOW;
        mSelected = 0;
        break;
    }
}

/** Load the icons, the barrel and the default picture, and start with the skater's last board. */
DeckDisplay::DeckDisplay()
{
    mIconLocked = new Sprite2("s2eqicn1.bmp", 1, 0, 0);
    mIconLocked->JustX = JUST_CENTER;
    mIconLocked->JustY = JUST_CENTER;
    mIconPurchase = new Sprite2("s2eqicn2.bmp", 1, 0, 0);
    mIconPurchase->JustX = JUST_CENTER;
    mIconPurchase->JustY = JUST_CENTER;
    mIconCantAfford = new Sprite2("s2eqicn3.bmp", 1, 0, 0);
    mIconCantAfford->JustX = JUST_CENTER;
    mIconCantAfford->JustY = JUST_CENTER;

    mDecksRegion = Spool_PSX("barrel", FILE_PSX, 0, BIGHEAP);
    Spool_Sync();
    SlotDegrees = FullTurn / DECKS_ON_SCREEN;

    for (Sint32 i = 0; i < EquipItemCount; i++)
    {
        mDeckItem[i].Flags = 0;
        mDeckItem[i].Inquiry = 0;
        mDeckItem[i].Position.vx = 0;
        mDeckItem[i].Position.vy = 0;
        mDeckItem[i].Position.vz = 230 << FRACBITS;
        mDeckItem[i].Angles.vx = 0;
        mDeckItem[i].Angles.vy = 0;
        mDeckItem[i].Angles.vz = 0;
        mDeckItem[i].Frame = 0;
        mDeckItem[i].TintIndex = 0;
        mDeckItem[i].Anim = 0;
        mDeckItem[i].Model = i;
        mDeckItem[i].Region = mDecksRegion;
        mDeckItem[i].RGB = DefaultItemRGB;
        if (i < EquipItemCount - 1)
            mDeckItem[i].NextItem = &mDeckItem[i + 1];
        else
            mDeckItem[i].NextItem = 0;
    }

    mpLockedBmp = (char *)Mem_New(FileIO_Open(DEFAULT_DECK_PICTURE), SMALLHEAP, 1, 0);
    FileIO_Load(mpLockedBmp);
    FileIO_Sync();

    mTargetSlot = mDisplaySlot = 0;
    mCurrentRot = mTargetRot = sMap[0].angle;
    mSingle = 0;
    SetupDeckInfo();
    mpSpooler = new DeckSpooler(MAX_DECKS_IN_MEMORY);
    mNeedsInitialization = 1;
    mCurrentDeck = SelectedDeck;
    mTargetY = mCurrentY = mCurrentSet * SET_WINDOW_SIZE;
}

/** Free the boards, the pictures and the barrel. */
DeckDisplay::~DeckDisplay()
{
    delete mpSpooler;
    for (Sint32 i = 0; i < mNumDeckSets; i++)
    {
        for (Sint32 j = 0; j < mDeckSet[i].numDecks; j++)
            delete mDeckSet[i].pAllocator[j];
    }
    Mem_Delete(mpLockedBmp);
    ClearRegion(mDecksRegion, 1, 0);
    PSXRegion[mDecksRegion].Filename[0] = 0;
    delete mIconLocked;
    delete mIconPurchase;
    delete mIconCantAfford;
}

/**
 * A professional sees the boards of every skater with the same sponsor. A built skater sees
 * the skater's own boards and then those of all professionals.
 */
void DeckDisplay::SetupDeckInfo()
{
    Sint32 count = 0;
    Sint32 skater = TheSkater;
    bool isCustom = (Stats[skater].Flags & SKATER_CUSTOM) != 0;
    char sponsor[2];
    SBoard *pBoard = GetBoardInfoPointer(skater, 0);
    sponsor[0] = pBoard->BoardTexture[SponsorLetters];
    sponsor[1] = pBoard->BoardTexture[SponsorLetters + 1];

    if (!isCustom)
    {
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            pBoard = GetBoardInfoPointer(i, 0);
            if (sponsor[0] == pBoard->BoardTexture[SponsorLetters] && sponsor[1] == pBoard->BoardTexture[SponsorLetters + 1])
            {
                if (i == SelectedSet) mCurrentSet = mTargetSet = count;
                mDeckSet[count].numDecks = SkaterBoardCount;
                mDeckSet[count].lastSelected = 0;
                mDeckSet[count].skaterNumber = i;
                count++;
            }
        }
    }
    else
    {
        // The boards looked up here and in the loop below are not used.
        pBoard = GetBoardInfoPointer(skater, 0);
        mCurrentSet = mTargetSet = 0;
        mDeckSet[0].numDecks = EXTENDED_DECKS_IN_BARREL;
        mDeckSet[0].lastSelected = 0;
        mDeckSet[0].skaterNumber = skater;
        count = 1;
        for (Sint32 i = 0; i < ProfessionalCount; i++)
        {
            pBoard = GetBoardInfoPointer(i, 0);
            if (i == SelectedSet) mCurrentSet = mTargetSet = count;
            mDeckSet[count].numDecks = SkaterBoardCount;
            mDeckSet[count].lastSelected = 0;
            mDeckSet[count].skaterNumber = i;
            count++;
        }
    }

    mNumDeckSets = count;
    if (count == 1) mSingle = 1;

    for (Sint32 i = 0; i < mNumDeckSets; i++)
    {
        Sint32 owner = mDeckSet[i].skaterNumber;
        for (Sint32 j = 0; j < mDeckSet[i].numDecks; j++)
        {
            bool locked = !OwnsDeck(owner, j);
            mDeckSet[i].pAllocator[j] = new DeckAllocator(GetBoardInfoPointer(owner, j)->BoardTexture, mpLockedBmp, locked);
        }
    }
}

/** Load pictures, turn the barrel and move between barrels, and follow which board is in front. */
void DeckDisplay::update()
{
    if (mNeedsInitialization)
    {
        // This is no direction, so nothing turns.
        RotateTargetSelection(-1);
        ChangeSelection(0);
        mNeedsInitialization = 0;
    }

    EquipSelector::update();
    mpSpooler->Update();
    for (Sint32 i = 0; i < mNumDeckSets; i++)
    {
        for (Sint32 j = 0; j < mDeckSet[i].numDecks; j++)
            mDeckSet[i].pAllocator[j]->UpdateVram();
    }

    Sint32 left = mTargetRot - mCurrentRot;
    if (left < -QuarterTurn)
        mCurrentRot -= FAST_WHEEL_INCREMENT;
    else if (left > QuarterTurn)
        mCurrentRot += FAST_WHEEL_INCREMENT;
    else if (left < -WHEEL_INCREMENT)
        mCurrentRot -= WHEEL_INCREMENT;
    else if (left > WHEEL_INCREMENT)
        mCurrentRot += WHEEL_INCREMENT;
    else
        mCurrentRot = mTargetRot;

    if (mCurrentRot >= FullTurn)
    {
        mCurrentRot -= FullTurn;
        mTargetRot -= FullTurn;
    }
    if (mCurrentRot < 0)
    {
        mCurrentRot += FullTurn;
        mTargetRot += FullTurn;
    }

    left = mTargetY - mCurrentY;
    if (left < -SET_WINDOW_INC / 2)
        mCurrentY -= SET_WINDOW_INC;
    else if (left > SET_WINDOW_INC / 2)
        mCurrentY += SET_WINDOW_INC;
    else
        mCurrentY = mTargetY;

    if (mCurrentY < -SET_WINDOW_SIZE / 2)
    {
        mCurrentY += mNumDeckSets * SET_WINDOW_SIZE;
        mTargetY += mNumDeckSets * SET_WINDOW_SIZE;
    }
    else if (mCurrentY >= mNumDeckSets * SET_WINDOW_SIZE - SET_WINDOW_SIZE / 2)
    {
        mCurrentY -= mNumDeckSets * SET_WINDOW_SIZE;
        mTargetY -= mNumDeckSets * SET_WINDOW_SIZE;
    }

    Sint32 y = (mCurrentSet * SET_WINDOW_SIZE - mCurrentY) << FRACBITS;
    for (Sint32 i = 0; i < EquipItemCount; i++)
    {
        mDeckItem[i].Angles.vy = (mCurrentRot - SlotDegrees * i) & AngleMask;
        mDeckItem[i].Position.vy = y;
        mDeckItem[i].Position.vx = mWindowX << FRACBITS;
    }

    // Find the side that is in front.
    Sint32 side = mDisplaySlot;
    Sint32 oldSide = side;
    Sint32 angle = mCurrentRot;
    Sint32 half = SlotDegrees >> 1;
    if (angle >= sMap[DECKS_ON_SCREEN - 1].angle + half) angle -= FullTurn;
    for (Sint32 i = 0; i < DECKS_ON_SCREEN; i++)
    {
        if (angle >= sMap[i].angle - half && angle < sMap[i].angle + half)
        {
            side = i;
            break;
        }
    }
    if (side != oldSide)
    {
        Sint32 change = 0;
        if (side == DECKS_ON_SCREEN - 1 && oldSide == 0)
            change = -1;
        else if (side == 0 && oldSide == DECKS_ON_SCREEN - 1)
            change = 1;
        else if (side < oldSide)
            change = -1;
        else if (side > oldSide)
            change = 1;
        ChangeSelection(change);
    }

    // Find the barrel that is in the window.
    Sint32 oldSet = mCurrentSet;
    Sint32 set = mCurrentSet;
    for (Sint32 i = 0; i < mNumDeckSets; i++)
    {
        if (mCurrentY > i * SET_WINDOW_SIZE - SET_WINDOW_SIZE / 2 && mCurrentY < i * SET_WINDOW_SIZE + SET_WINDOW_SIZE / 2)
        {
            set = i;
            break;
        }
    }
    if (oldSet != set)
    {
        mDeckSet[oldSet].lastSelected = mCurrentDeck;
        mCurrentSet = set;
        mCurrentDeck = mDeckSet[set].lastSelected;
        ChangeSelection(0);
    }
}

/** Draw the barrel, and an icon over a board that the skater has not got once it stands still. */
void DeckDisplay::draw(Sint32 x, Sint32 y)
{
    if (mWindowState == INSIDE_WINDOW && mCurrentRot == mTargetRot && mCurrentY == mTargetY)
    {
        Sint32 skater = mDeckSet[mCurrentSet].skaterNumber;
        if (IsCareerMode)
        {
            if (OwnsDeck(skater, mCurrentDeck) || IsOwnDeck(skater, mCurrentDeck))
            {
                if (!OwnsDeck(skater, mCurrentDeck))
                {
                    if (CanBuyDeck(skater, mCurrentDeck))
                        mIconPurchase->draw(x, y, 0);
                    else
                        mIconCantAfford->draw(x, y, 0);
                }
            }
            else
            {
                mIconLocked->draw(x, y, 0);
            }
        }
        else if (!OwnsDeck(skater, mCurrentDeck))
        {
            mIconLocked->draw(x, y, 0);
        }
    }
    M3d_Render(mDeckItem);
}

/** Turn the barrel for left and right, or go to another barrel for up and down. */
void DeckDisplay::handleInput(Sint32 press)
{
    if (mSingle && (press == EQUIP_UP || press == EQUIP_DOWN)) return;
    if (press == EQUIP_RIGHT || press == EQUIP_LEFT) SFX_PlayX(SND_SELECTWHEEL, NormalSoundVolume, 0);
    if (press == EQUIP_UP || press == EQUIP_DOWN) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    RotateTargetSelection(press);
}

/**
 * Turn to the next side with a board, or to the next skater's barrel with the same side in
 * front.
 */
void DeckDisplay::RotateTargetSelection(Sint32 dir)
{
    switch (dir)
    {
    case EQUIP_LEFT:
        if (--mTargetSlot < 0) mTargetSlot = DECKS_ON_SCREEN - 1;
        mTargetRot = sMap[mTargetSlot].angle;
        if (mCurrentRot < mTargetRot) mTargetRot -= FullTurn;
        break;
    case EQUIP_RIGHT:
        if (++mTargetSlot >= DECKS_ON_SCREEN) mTargetSlot = 0;
        mTargetRot = sMap[mTargetSlot].angle;
        if (mCurrentRot > mTargetRot) mTargetRot += FullTurn;
        break;
    case EQUIP_UP:
        mTargetSlot = mDisplaySlot;
        mCurrentRot = mTargetRot = sMap[mTargetSlot].angle;
        if (--mTargetSet < 0) mTargetSet = mNumDeckSets - 1;
        mTargetY -= SET_WINDOW_SIZE;
        break;
    case EQUIP_DOWN:
        mTargetSlot = mDisplaySlot;
        mCurrentRot = mTargetRot = sMap[mTargetSlot].angle;
        if (++mTargetSet >= mNumDeckSets) mTargetSet = 0;
        mTargetY += SET_WINDOW_SIZE;
        break;
    }
}

/**
 * Go a number of boards further, put the five boards around it on the barrel, and load the
 * nearest pictures first.
 */
void DeckDisplay::ChangeSelection(Sint32 dir)
{
    mDisplaySlot += dir;
    if (mDisplaySlot < 0)
        mDisplaySlot = DECKS_ON_SCREEN - 1;
    else if (mDisplaySlot >= DECKS_ON_SCREEN)
        mDisplaySlot = 0;

    mCurrentDeck += dir;
    if (mCurrentDeck < 0)
        mCurrentDeck = mDeckSet[mCurrentSet].numDecks - 1;
    else if (mCurrentDeck >= mDeckSet[mCurrentSet].numDecks)
        mCurrentDeck = 0;

    for (Sint32 i = 0; i < mNumDeckSets; i++)
    {
        for (Sint32 j = 0; j < mDeckSet[i].numDecks; j++)
            mDeckSet[i].pAllocator[j]->RequestVramPlacement(false, SameTexture);
    }

    for (Sint32 i = mDisplaySlot - 2; i < mDisplaySlot + 3; i++)
    {
        Sint32 side = i;
        if (side >= DECKS_ON_SCREEN) side -= DECKS_ON_SCREEN;
        if (side < 0) side += DECKS_ON_SCREEN;

        Sint32 deck = mCurrentDeck + i - mDisplaySlot;
        if (deck >= mDeckSet[mCurrentSet].numDecks) deck -= mDeckSet[mCurrentSet].numDecks;
        if (deck < 0) deck += mDeckSet[mCurrentSet].numDecks;
        mDeckSet[mCurrentSet].pAllocator[deck]->RequestVramPlacement(true, sMap[side].checksum);
    }

    // List every board by its distance, counted both ways around.
    mpSpooler->Clear();
    for (Sint32 i = 0; i < mNumDeckSets; i++)
    {
        Sint32 before;
        Sint32 after;
        if (i >= mCurrentSet)
        {
            before = mCurrentSet + mNumDeckSets - i;
            after = i - mCurrentSet;
        }
        else
        {
            before = mCurrentSet - i;
            after = i + mNumDeckSets - mCurrentSet;
        }

        for (Sint32 j = 0; j < mDeckSet[i].numDecks; j++)
        {
            Sint32 selected;
            if (i == mCurrentSet)
                selected = mCurrentDeck;
            else
                selected = mDeckSet[i].lastSelected;

            Sint32 decksBefore;
            Sint32 decksAfter;
            if (j >= selected)
            {
                decksBefore = selected + mDeckSet[i].numDecks - j;
                decksAfter = j - selected;
            }
            else
            {
                decksBefore = selected - j;
                decksAfter = j + mDeckSet[i].numDecks - selected;
            }

            if (decksBefore < decksAfter)
                mDeckSet[i].pAllocator[j]->mDeckDistance = decksBefore;
            else
                mDeckSet[i].pAllocator[j]->mDeckDistance = decksAfter;
            if (before < after)
                mDeckSet[i].pAllocator[j]->mSetDistance = before;
            else
                mDeckSet[i].pAllocator[j]->mSetDistance = after;
            mpSpooler->Add(mDeckSet[i].pAllocator[j]);
        }
    }
    mpSpooler->Spool();

    SelectedDeck = mCurrentDeck;
    SelectedSet = mDeckSet[mCurrentSet].skaterNumber;
}

/** Let the barrel show the picture of a board. */
void DeckDisplay::UnlockDeck(Sint32 set, Sint32 deck)
{
    for (Sint32 i = 0; i < mNumDeckSets; i++)
    {
        if (mDeckSet[i].skaterNumber == set) mDeckSet[i].pAllocator[deck]->mLocked = 0;
    }
}

/** Remember the name of the picture and what to show without it. */
DeckAllocator::DeckAllocator(char *filename, char *pDefault, bool locked)
{
    sprintf(mFilename, "%s", filename);
    mpDefaultBmp = pDefault;
    mLocked = locked;
    mpData = 0;
    mInVram = 0;
    mMainImageInVram = 0;
    mInVramRequest = 0;
    mOutVramRequest = 0;
    mInMemory = 0;
}

/** Free the picture. */
DeckAllocator::~DeckAllocator()
{
    Clear();
}

/** Take over a picture that has been loaded. */
void DeckAllocator::PutInMemory(char *pBuf)
{
    mpData = pBuf;
    mInMemory = 1;
}

/** Free the picture. */
void DeckAllocator::Clear()
{
    if (mpData) Mem_Delete(mpData);
    mpData = 0;
    mInMemory = 0;
}

/** Ask for the board to be put on the barrel or taken off it. */
void DeckAllocator::RequestVramPlacement(bool in, Uint32 checksum)
{
    if (checksum != SameTexture) mChecksum = checksum;
    mInVramRequest = in;
    mOutVramRequest = !in;
}

/**
 * Put the picture, or the default one while it is locked or missing, on the barrel if that
 * has changed.
 */
void DeckAllocator::UpdateVram()
{
    if (mInVram)
    {
        if (mpData && !mMainImageInVram && !mLocked)
        {
            ReplaceTextureData(mChecksum, mpData, mFilename);
            mMainImageInVram = 1;
        }
        else if (!mpData && mMainImageInVram)
        {
            ReplaceTextureData(mChecksum, mpDefaultBmp, DEFAULT_DECK_PICTURE);
            mMainImageInVram = 0;
        }
    }

    if (!mInVram && mInVramRequest)
    {
        if (mpData && !mLocked)
        {
            ReplaceTextureData(mChecksum, mpData, mFilename);
            mMainImageInVram = 1;
        }
        else
        {
            ReplaceTextureData(mChecksum, mpDefaultBmp, DEFAULT_DECK_PICTURE);
            mMainImageInVram = 0;
        }
        mInVram = 1;
    }
    else if (mInVram && mOutVramRequest)
    {
        mInVram = 0;
        mMainImageInVram = 0;
    }

    mInVramRequest = 0;
    mOutVramRequest = 0;
}

/** Test whether this board is no further away than another; another barrel counts twice. */
bool DeckAllocator::HigherPriorityThan(DeckAllocator *pOtherDeck)
{
    Sint32 distance = mDeckDistance + mSetDistance * 2;
    Sint32 otherDistance = pOtherDeck->mDeckDistance + pOtherDeck->mSetDistance * 2;
    return distance <= otherDistance;
}

/** Start with an empty list. */
DeckSpooler::DeckSpooler(Sint32 maxLoaded)
{
    mMaxInMemory = maxLoaded;
    mpStack = 0;
    mpSpoolingItem = 0;
    mpSpoolBuf = 0;
    mSpoolState = STATE_IDLE;
}

/** Wait for the file that is on its way, and free it and the list. */
DeckSpooler::~DeckSpooler()
{
    FileIO_Sync();
    if (mpSpoolBuf) Mem_Delete(mpSpoolBuf);
    mpSpoolBuf = 0;
    mSpoolState = STATE_IDLE;
    mpSpoolingItem = 0;
    Clear();
}

/** Free the list, except the entry whose picture is on its way. */
void DeckSpooler::Clear()
{
    AllocatorStackItem *pNode = mpStack;
    while (pNode)
    {
        AllocatorStackItem *pNext = pNode->next;
        if (pNode != mpSpoolingItem) Mem_Delete(pNode);
        pNode = pNext;
    }
    mpStack = 0;
    if (mSpoolState != STATE_IDLE) mSpoolState = STATE_NEW_LIST;
}

/**
 * Put a board behind all that are no further away, unless its picture is on its way. While
 * none is, the test reads through a null pointer: a mistake of the original.
 */
void DeckSpooler::Add(DeckAllocator *pDeck)
{
    AllocatorStackItem *pNew = (AllocatorStackItem *)Mem_New(sizeof(AllocatorStackItem), SMALLHEAP, 1, 0);
    pNew->deck = pDeck;
    pNew->next = 0;
    if (pDeck == mpSpoolingItem->deck)
    {
        Mem_Delete(pNew);
        return;
    }

    AllocatorStackItem *pPrevious = 0;
    AllocatorStackItem *pNode = mpStack;
    while (pNode && pNode->deck->HigherPriorityThan(pDeck))
    {
        pPrevious = pNode;
        pNode = pNode->next;
    }
    pNew->next = pNode;
    if (pPrevious)
        pPrevious->next = pNew;
    else
        mpStack = pNew;
}

/** Free the pictures that are too far away and start to load, or go on with the new list. */
void DeckSpooler::Spool()
{
    Sint32 count = 0;
    mpSpoolStopItem = 0;
    for (AllocatorStackItem *pNode = mpStack; pNode; pNode = pNode->next, count++)
    {
        if (count >= mMaxInMemory)
        {
            pNode->deck->Clear();
            if (!mpSpoolStopItem) mpSpoolStopItem = pNode;
        }
    }

    if (mSpoolState == STATE_IDLE)
    {
        mSpoolState = STATE_LOADING;
        mpSpoolingItem = mpStack;
        BeginSpoolingCurrentItem();
    }
    else if (mSpoolState == STATE_NEW_LIST)
    {
        mpSpoolingItem->next = mpStack;
        mSpoolState = STATE_LOADING;
        mpStack = mpSpoolingItem;
    }
}

/** Go to the next picture that is not in memory and start to load it. */
void DeckSpooler::BeginSpoolingCurrentItem()
{
    while (mpSpoolingItem->deck->mInMemory)
    {
        mpSpoolingItem = mpSpoolingItem->next;
        if (mpSpoolingItem == mpSpoolStopItem || !mpSpoolingItem)
        {
            mpSpoolingItem = 0;
            mSpoolState = STATE_IDLE;
            return;
        }
    }

    mpSpoolBuf = (char *)Mem_New(FileIO_Open(mpSpoolingItem->deck->mFilename), SMALLHEAP, 1, 0);
    FileIO_Load(mpSpoolBuf);
}

/**
 * Hand over a picture that has arrived and go on with the next one. Return false while the
 * picture is still on its way.
 */
bool DeckSpooler::Update()
{
    if (mSpoolState != STATE_IDLE)
    {
        FileIO_Continue();
        if (Loading) return false;

        mpSpoolingItem->deck->PutInMemory(mpSpoolBuf);
        mpSpoolBuf = 0;
        mpSpoolingItem = mpSpoolingItem->next;
        if (mpSpoolingItem != mpSpoolStopItem && mpSpoolingItem)
        {
            BeginSpoolingCurrentItem();
            return true;
        }
        mpSpoolingItem = 0;
        mSpoolState = STATE_IDLE;
    }
    return true;
}

/** Go through the list. Nothing is done with the entries. */
void DeckSpooler::List()
{
    AllocatorStackItem *pNode = mpStack;
    while (pNode)
        pNode = pNode->next;
}

/** Load the truck and its tool, and start with the player's setting. */
TruckDisplay::TruckDisplay()
{
    mTrucksRegion = Spool_PSX("truck", FILE_PSX, 0, BIGHEAP);
    Spool_Sync();

    for (Sint32 i = 0; i < 2; i++)
    {
        mTruckItem[i].Flags = 0;
        mTruckItem[i].Inquiry = 0;
        mTruckItem[i].Position.vx = 0;
        mTruckItem[i].Position.vz = -120 << FRACBITS;
        mTruckItem[i].Angles.vx = 0;
        mTruckItem[i].Angles.vy = 0;
        mTruckItem[i].Angles.vz = 0;
        mTruckItem[i].Frame = 0;
        mTruckItem[i].TintIndex = 0;
        mTruckItem[i].Anim = 0;
        mTruckItem[i].Model = i;
        mTruckItem[i].Region = mTrucksRegion;
        mTruckItem[i].RGB = DefaultItemRGB;
        switch (i)
        {
        case 0:
            mTruckItem[0].Position.vy = TOOL_HIGH << FRACBITS;
            mTruckItem[0].NextItem = &mTruckItem[1];
            break;
        case 1:
            mTruckItem[1].Position.vy = 0;
            mTruckItem[1].NextItem = 0;
            break;
        }
    }

    mFont = *FontManager::GetFont("s2font2.fnt");
    mFont.JustX = JUST_CENTER;
    mFont.JustY = JUST_CENTER;
    mFont.setRGB(255, 255, 255);
    mFont.Shadow = false;
    mFont.SpaceX = 1;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;

    mLastTrucks = mTrucks = GCareer.LastTrucks[ThePlayer];
    mSingle = 1;
    mAnimState = ANIM_SPINNING;
    mToolY = TOOL_HIGH;
    mRot = 0;
    mToolRot = 0;
}

/** Free the models of the truck and the tool. */
TruckDisplay::~TruckDisplay()
{
    ClearRegion(mTrucksRegion, 1, 0);
    PSXRegion[mTrucksRegion].Filename[0] = 0;
}

/** Remember the setting, and turn the truck or let the tool change the setting. */
void TruckDisplay::update()
{
    EquipSelector::update();
    for (Sint32 i = 0; i < 2; i++)
    {
        mTruckItem[i].Position.vx = mWindowX << FRACBITS;
        mTruckItem[i].Angles.vy = mRot & AngleMask;
    }
    mTruckItem[0].Position.vy = mToolY << FRACBITS;
    mTruckItem[0].Angles.vy = (mTruckItem[0].Angles.vy + mToolRot) & AngleMask;

    GCareer.LastTrucks[ThePlayer] = mTrucks;
    GPreferences.Trucks[ThePlayer] = mTrucks;
    GPreferences.SkaterTrucks[TheSkater] = mTrucks;

    switch (mAnimState)
    {
    case ANIM_SPINNING:
        mRot += TruckTurn;
        if (mRot >= HalfTurn) mRot -= FullTurn;
        break;
    case ANIM_CENTERING:
        mRot >>= 1;
        if (mRot == 0 || mRot == -1) mAnimState = ANIM_COMING_DOWN;
        break;
    case ANIM_COMING_DOWN:
        mToolY += TOOL_Y_INC;
        if (mToolY >= TOOL_LOW)
        {
            mToolY = TOOL_LOW;
            mAnimState = ANIM_TURNING;
        }
        break;
    case ANIM_TURNING:
    {
        Sint32 turns = 1;
        if (mTrucks == mLastTrucks)
        {
            mToolRot = 0;
            mAnimState = ANIM_GOING_UP;
        }
        else
        {
            if (mTrucks > mLastTrucks)
            {
                if (mLastTrucks == mTrucks - 2) turns = 2;
                mToolRot += TOOL_ROT_INC;
            }
            else
            {
                if (mTrucks == mLastTrucks - 2) turns = 2;
                mToolRot -= TOOL_ROT_INC;
            }
            if (mToolRot >= HalfTurn << turns || mToolRot <= -HalfTurn << turns)
            {
                mToolRot = 0;
                mAnimState = ANIM_GOING_UP;
                mLastTrucks = mTrucks;
            }
        }
        break;
    }
    case ANIM_GOING_UP:
        mToolY -= TOOL_Y_INC;
        if (mToolY <= TOOL_HIGH)
        {
            mToolY = TOOL_HIGH;
            mAnimState = ANIM_SPINNING;
        }
        break;
    }
}

/** Draw the truck, with the name of the setting below it. */
void TruckDisplay::draw(Sint32 x, Sint32 y)
{
    if (mWindowState == INSIDE_WINDOW) mFont.draw(x, y + 48, sLabel[mTrucks], 0);
    M3d_Render(mTruckItem);
}

/** Choose the next or previous setting. */
void TruckDisplay::handleInput(Sint32 press)
{
    if (press == EQUIP_RIGHT)
    {
        SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
        if (++mTrucks == SettingCount) mTrucks = 0;
        if (mAnimState == ANIM_SPINNING) mAnimState = ANIM_CENTERING;
    }
    if (press == EQUIP_LEFT)
    {
        SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
        if (--mTrucks < 0) mTrucks = SettingCount - 1;
        if (mAnimState == ANIM_SPINNING) mAnimState = ANIM_CENTERING;
    }
}

// The rest of the module.
#include "FRONTTOOLS.cpp"
