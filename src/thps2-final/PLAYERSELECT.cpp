// PLAYERSELECT.cpp -- The skater selection: the skater on show with name, biography,
// skills and career, the menu for one skater, and the window that takes a skater
// from another career.

#include "TYPES.h"
#include "CAREER.h"
#include "CREATE.h"
#include "CSUPER.h"
#include "CUSTOMSKATER.h"
#include "DB.h"
#include "FILEIO.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "M3D.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MEM.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "PDOUBLEBUFFER.h"
#include "PLAYERS.h"
#include "PLAYERSELECT_DATA.h"
#include "PRE.h"
#include "PREMGR.h"
#include "PROMPTSCREENELEMENT.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "RELOC.h"
#include "SCAMERA.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "SLIGHT.h"
#include "SOUNDLEVELS.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "STATS.h"
#include "SVIEWPORT.h"
#include "UTILS.h"
#include <LIBGPU.H>
#include <LIBGTE.H>
#include <STDIO.H>
#include <STRINGS.H>
#include "M3DSCREENELEMENT.h"
#include "SCREENELEMENTS.h"
#include "MENUITEMS.h"
#include "FRONTTOOLS.h"

/** Entry behind the last skater, which loads a skater from another career. */
static const Sint32 LoadSkaterEntry = SkaterStatsCount;

/** Models kept in memory at most. */
static const Sint32 MaxLoadedModels = 7;

/** Bytes to make room for when the model of a skater is loaded. */
static const Sint32 SkaterSize = 0x10800;

/** Slots for 256-color palettes while the skaters are chosen. */
static const Sint32 Menu256Slots = 96;

/** Part names from the hierarchy file of one model, and how many there are. */
struct hierarchyInfo
{
    char *PSH_Hierarchy[MaxPartNames];
    Sint32 mPartCount;
};

struct BioScreenElement;
struct LoadCustomSkaterWindow;
struct MenuScreenElement;
struct MultiPlayerScreenElement;
struct SkaterScreenElement;
struct StatsScreenElement;

/** Loads models and portraits of the skaters in the background and keeps the nearest. */
class SkaterDataCache
{
public:
    /** Start without models. */
    SkaterDataCache();
    /** Delete the models and portraits. */
    ~SkaterDataCache();
    /** Get cleared memory for a cache. */
    static void *operator new(Uint32 size) throw();
    /** Give back the memory of a cache. */
    static void operator delete(void *storage);
    /** Replace the model of a skater. */
    void SetSkaterData(Sint32 skaterNum, Uint32 *skaterData);
    /** Return the portrait of a skater, or null. */
    char *GetPortrait(Sint32 skater);
    /** Test whether a skater can be shown. */
    bool IsSkaterLoaded(Sint32 skaterNum);
    /** Put the model of a skater in a region. */
    void SetPSXRegion(Sint32 regionNum, Sint32 skaterNum);
    /** Find the animated part that each part of a skater's model belongs to. */
    void CalculateAnimOrder(Sint32 skaterNum, char **ppAnimHierarchy, Sint32 animPartCount, char **ppModelHierarchy, Sint32 modelPartCount);
    /** Give a body the part order of a skater. */
    void PatchAnimOrder(CSuper *pSuper, Sint32 skater);
    /** Count the models in memory. */
    Sint32 count_loaded();
    /** Forget the files on their way. */
    void Reset();
    /** Go on loading, starting with the skater on show. */
    void Update(Sint32 skaterNum);
    /** Test whether files are on their way. */
    bool still_spooling();
    /** Set the element to refresh when a file has arrived. */
    void SetScreenElement(SkaterScreenElement *pScreen);
    /** Load the model of the costume just chosen. */
    void UpdateCostume();

private:
    /** Take in the files that have arrived. */
    void continue_spooling();
    /** Send for the files of the nearest skater that is not loaded. */
    void calculate_next_spool_item(Sint32 skaterNum);

    /** Models in memory, or null. */
    Uint32 *mpModelFile[SkaterStatsCount];
    /** Never used. */
    Sint32 mUnusedModel;
    /** Animated part that each part of a skater's model belongs to. */
    Sint32 mAnimOrder[CREATE_PARTS][SkaterStatsCount];
    /** Stands for no request. */
    enum { NotRequested = -1 };
    /** Requests for the model, its part names and the portrait on their way. */
    Sint32 mPSXSpoolID;
    Sint32 mPSHSpoolID;
    Sint32 mBMPSpoolID;
    /** Skater whose files are on their way. */
    Sint32 mSkaterNum;
    /** Whether all files of a skater have arrived. */
    Sint32 mSkaterLoaded[SkaterStatsCount];
    /** Whether the portrait has arrived, or there is none. */
    Sint32 mBMPLoaded[SkaterStatsCount];
    /** Portraits in memory, or null. */
    char *mpPortrait[SkaterStatsCount];
    /** Costume each model was loaded for. */
    Sint32 mAlternateCostume[SkaterStatsCount];
    /** Element to refresh when a file has arrived. */
    SkaterScreenElement *mpElement;
};

/** The skater selection. */
struct PlayerSelectScreen : ScreenElementList
{
    /** Build the screen for one game mode. */
    PlayerSelectScreen(Uint32 gameMode);
    /** Release the background and everything the skaters needed. */
    ~PlayerSelectScreen();
    /** Remember whether a skater or its menu is on screen. */
    void SaveState();
    /** Go back to what was on screen last time. */
    void LoadState();
    /** Build the panes for one game mode. */
    void init(Uint32 gameMode);
    /** Show or hide every prompt. */
    void ShowPrompts(bool show);
    /** Show the panes and prompts for the state, then draw the screen. */
    void draw();
    /** Show the skater's name, go on loading, and update the panes. */
    void update();
    /** Handle the buttons while the player goes through the skaters. */
    Sint32 handle_selectplayer_press();
    /** Handle the menu for one skater. */
    Sint32 handle_configplayer_press();
    /** Handle the window that loads a skater. */
    Sint32 handle_loadskater_press();
    /** Let the next player choose. Returns 0 when every player has a skater. */
    Sint32 goto_next_skater();
    /** Handle the buttons and return an EResult. */
    Sint32 handlePress();

    /** What the player is doing. */
    enum EState { STATE_SELECTPLAYER = 0, STATE_CONFIGPLAYER = 1, STATE_LOADSKATER = 2 };
    /** What a press did. */
    enum EResult { ResultNone = 0, ResultDone = 1, ResultBack = 2 };
    /** Prompts for the buttons, along the bottom of the screen. */
    enum EPrompt { PromptSelectSkater, PromptSelectItem, PromptBio, PromptChangeStyle, PromptRotate, PromptAccept, PromptBack, PromptCount };

    /** What the player is doing, an EState. */
    Sint32 mState;
    /** Picture behind the panes. */
    Sprite2 *mBackground;
    /** Fonts of the panes. */
    Font mFont1;
    Font mFont2;
    Font mFont3;
    /** Whether the game is for several players. */
    Sint32 mMulti;
    /** Number of players who choose a skater. */
    Sint32 mMaxPlayers;
    /** Panes of the screen. Those a game mode does not show are null. */
    SkaterScreenElement *mpSkaterScreenElement;
    CareerScreenElement *mpCareerScreenElement;
    BioScreenElement *mpBioScreenElement;
    MultiPlayerScreenElement *mpMultiScreenElement;
    MenuScreenElement *mpMenuScreenElement;
    TextScreenElement *mpNameElement;
    LoadCustomSkaterWindow *mpLoadWindow;
    PromptScreenElement *mpPrompt[PromptCount];
    /** Skills of the skater. */
    StatsScreenElement *mpStatsScreenElement;
};

/** Loads another career and lets the player take one of its skaters. */
struct LoadCustomSkaterWindow : ScreenElementList
{
    /** What the window shows. */
    enum EState { StateClosed = 0, StateLoading = 1, StateChoosing = 2 };
    /** What a press did. */
    enum EResult { ResultNone = 0, ResultChosen = 1, ResultBack = 2 };
    /** Menu items beside the four skaters. */
    enum EItemID { ItemBack = -1, ItemTitle = -2 };

    /** Build the window with a menu of the four skaters a career can hold. */
    LoadCustomSkaterWindow(Sint32 x, Sint32 y);
    /** Put the player's own career back and delete the menu. */
    ~LoadCustomSkaterWindow();
    /** Open the memory card screen for a career. */
    void LoadCareer();
    /** Handle the memory card screen, then the menu. Returns an EResult. */
    Sint32 handlePress();
    /** Draw the memory card screen or the menu. */
    void draw(Sint32 x, Sint32 y);
    /** Write the names of the skaters in the menu. */
    void update();
    /** Put the player's own career away. */
    void SaveCareer();
    /** Bring the player's own career back. */
    void RestoreCareer();
    /** Take a skater from the career that was loaded. */
    void SetGuest(Sint32 slot);
    /** Test whether the menu of the skaters is open. */
    bool IsChoosing();

    /** What the window shows, an EState. */
    Sint32 mState;
    /** The player's own career while the other is in memory. */
    SCareer *mpCareer;
    /** Menu of the skaters, its items and their looks. */
    VerticalMenu2 *mpMenu;
    TextMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpProperties;
    TextMenuProperties *mpTitleProperties;
    /** Arrows beside the highlighted item. */
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
};

/** Biography of the skater, with a scroll bar. */
struct BioScreenElement : ScreenElementList
{
    /** Build the scroll bar, the window and the font. */
    BioScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the lines of the biography. */
    ~BioScreenElement();
    /** Draw the lines inside the window, then the window and its scroll bar. */
    void draw(Sint32 x, Sint32 y);
    /** Scroll, and write the biography again when the skater has changed. */
    void update();
    /** Move the biography up a pixel until its last line is in the window. */
    void HandleDown();
    /** Move the biography down a pixel until it starts at the top. */
    void HandleUp();

    /** Most lines of a biography. */
    enum { BIO_MAX_TEXT = 16 };
    /** Window that the text moves in, and how the scroll bar moves beside it. */
    enum { BIO_TEXT_OFFSET_Y = 20, BIO_LINE_SIZE = 10, BIO_LAST_LINE_Y = 72, BIO_WINDOW_HEIGHT = 67, BIO_SCROLLWIDGET_OFFSET_Y = 16, BIO_SCROLLBAR_TRAVEL = 49 };

    /** Height that does not fit. */
    Sint32 mSize;
    /** Lines of the biography. */
    ScreenElement *mpBioText[BIO_MAX_TEXT];
    /** Number of lines. */
    Sint32 mBioTextCount;
    /** Font of the biography. */
    Font mFont;
    /** Skater whose biography is shown. */
    Sint32 mSkater;
};

/** The skater on show, between two arrows, with icons and portrait. */
struct SkaterScreenElement : ScreenElementList
{
    /** Build the skater on show, in its window or larger without one. */
    SkaterScreenElement(Sint32 fullWindow, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the skaters, their pictures and the regions they are in. */
    ~SkaterScreenElement();
    /** Hide or show the arrows beside the skater. */
    void HideArrows(Sint32 hide);
    /** Turn the skater. */
    void RotateSkater(Sint32 angle);
    /** Build the loading text and the icons. */
    void LoadAllIcons();
    /** Draw the skater, or the memory card, and the portrait. */
    void draw(Sint32 x, Sint32 y);
    /** Go on loading textures and models. */
    void UpdateSpoolItems();
    /** Put the chosen skater on show. */
    void refresh();
    /** Blink the arrows, show the icons and run the animation. */
    void update();
    /** Build the body that shows every skater. */
    void LoadAllSkaters();
    /** Give the skater the next costume. */
    void AlternateCostume();
    /** Test whether the entry that loads a skater is on show. */
    bool LoadIsSelected();
    /** Turn of the skater in each frame while a button is held. */
    enum { TurnStep = 30 };
    /** Show the next skater, or with -1 the one before. */
    void NextSkater(Sint32 incVal);

    /** Entries of mpIcon. */
    enum { ICON_CUSTOM = 0, ICON_PRO = 1, ICON_STREET = 2, ICON_VERT = 3, ICON_ALLAROUND = 4, ICON_REGULAR = 5, ICON_GOOFY = 6, ICON_LOADING = 7, NUM_ICONS = 8 };

    /** Body that shows every skater. */
    CSuper *mpFrontEndSkater;
    /** Whether the arrows are hidden. */
    Sint32 mAlwaysHideArrows;
    /** The icons, and the text shown while the skater loads. */
    ScreenElement *mpIcon[NUM_ICONS];
    /** Font of the loading text. */
    Font *mpFont;
    /** Whether the skater is shown larger, without the window. */
    Sint32 mFullWindow;
    /** Frame around the skater. */
    ScreenElement *mpSkaterWindow;
    /** Models and portraits in memory. */
    SkaterDataCache mSkaterDataCache;
    /** Pictures for skaters without a portrait of their own. */
    char *mpDefaultFaceSprite;
    char *mpMcSqueebFace;
    char *mpCustomFace;
    /** Portrait on show. */
    Sprite2 *mpFaceSprite;
    /** Arrows beside the skater. */
    ScreenElement *mpLeftArrow;
    ScreenElement *mpRightArrow;
    /** Skater on show, or LoadSkaterEntry. */
    Sint32 mSelected;
    /** Regions of the animations and of the model on show. */
    Sint32 mAnimRegion;
    Sint32 mModelRegionGeneric;
    /** Memory card shown for the entry that loads a skater. */
    M3dScreenElement *mpMemoryCard;
    /** Part names of the animations and of each model. */
    hierarchyInfo mAnimHierInfo;
    hierarchyInfo mModelHierInfo[SkaterStatsCount];
    /** File with the part names of the animations. */
    char *mpAnimHierData;
    /** Skaters built by the player. */
    CustomSkaterManager *mpCustomSkater;
    /** Never used. */
    Sint32 mUnusedSpool[4];
    /** Whether the skaters built by the player still wait for textures. */
    Sint32 mSpoolingCustomSkater;
    /** Camera and light for the skater. */
    SViewport mViewport;
    SLight mLight;
    /** Set to -1 at the start; nothing reads it. */
    Sint32 mUnused;
};

/** Skills of the skater. */
struct StatsScreenElement : ScreenElementList
{
    /** Build the dots that show the skills. */
    StatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the dots. */
    ~StatsScreenElement();
    /** Draw a row of dots for each skill, as many as it has points. */
    void draw(Sint32 x, Sint32 y);
    /** Update the dots. */
    void update();

    /** Picture of a full row of dots. */
    SpriteScreenElement *mpDots;
};

/** Tells which player chooses. */
struct MultiPlayerScreenElement : ScreenElementList
{
    /** Build the two lines of text. */
    MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** The list deletes the text. */
    ~MultiPlayerScreenElement();
    /** Write the number of the player who chooses. */
    void update();
    /** Put the text off the right edge of the screen, so that it slides in again. */
    void ResetStartingLocation();

    /** Font of the text. */
    Font *mpFont;
};

/** Menu for the skater that was chosen. */
struct MenuScreenElement : ScreenElementList
{
    /** What can be done with the skater. */
    enum EChoice { MENU_NONE = 0, MENU_CONTINUE = 1, MENU_APPEARANCE = 2, MENU_EDITSTATS = 3, MENU_EDITTRICKS = 4, MENU_SKATESHOP = 5 };

    /** Build the menu for a game mode. */
    MenuScreenElement(Sint32 multi, Font *pFont, Sint32 x, Sint32 y);
    /** Delete the menu and what it shows. */
    ~MenuScreenElement();
    /** Go back to the first item. */
    void ResetChoice();
    /** Draw the menu and handle its buttons. */
    void draw(Sint32 x, Sint32 y);
    /** Return what was chosen when the menu was last drawn. */
    Sint32 getSelection();

    /** The menu, its items and their looks. */
    VerticalMenu2 *mpMenu;
    TextMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpProps;
    /** What was chosen, an EChoice. */
    Sint32 mSelection;
    /** Arrows beside the highlighted item. */
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
};

/** Run the skater selection until it is done. */
Sint32 PlayerSelect_Main(Uint32 gameMode);
/** Release the module. Nothing is left to release. */
void PlayerSelect_CleanUpModule(void);
/** Run the skater selection for the main program. */
void PlayerSelect_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);
/** Drop the models from a file of animations and keep its textures. */
void Spool_StripAnimFile(Uint32 *pPSX);

/**
 * Tell the main program which functions of this module it can call. The main
 * program calls the start of the module's code, so this is its first function.
 */
void PlayerSelect_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = PlayerSelect_CleanUpModule;
    pModule->user_functions[0] = PlayerSelect_DoMainMenu;
}

/**
 * Nothing is left to release when the module goes.
 */
void PlayerSelect_CleanUpModule(void)
{
}

/**
 * Run the skater selection for the main program.
 *
 * @param p_in   Game mode the skaters are for.
 * @param p_out  Receives -1 when the player went back, or 0.
 */
void PlayerSelect_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = PlayerSelect_Main(*p_in);
}

/**
 * Remember whether a skater or its menu is on screen, for when the player comes
 * back from another screen.
 */
void PlayerSelectScreen::SaveState()
{
    PlayerSelect_State = mState;
}

/**
 * Go back to what was on screen last time.
 */
void PlayerSelectScreen::LoadState()
{
    mState = PlayerSelect_State;
}

/**
 * Build the screen for one game mode.
 *
 * @param gameMode Front-end mode used to choose single- or multiplayer panes.
 */
PlayerSelectScreen::PlayerSelectScreen(Uint32 gameMode) : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    init(gameMode);
}

/**
 * Build the fonts, prompts and panes. Career, free skate and single session
 * are for one player; a contest has as many as were set, every other
 * game two. The two player modes and the contest say whose turn it is, and only the
 * career shows the career so far. Free skate and single session show the
 * skater larger, without a window. Skaters taken from other careers are given back.
 *
 * @param gameMode  Game mode the skaters are for.
 */
void PlayerSelectScreen::init(Uint32 gameMode)
{
    Create_ResetSpooling();

    mFont1 = *FontManager::GetFont("s2font2.fnt");
    mFont1.JustX = JUST_LEFT;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;

    mFont2 = *FontManager::GetFont("s2font1.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.setRGB(128, 128, 128);
    mFont2.Shadow = false;
    mFont2.SpaceX = -1;
    mFont2.SpaceY = 0;
    mFont2.Scale = NormalTextScale;

    mFont3 = *FontManager::GetFont("s2font3.fnt");
    mFont3.JustX = JUST_LEFT;
    mFont3.JustY = JUST_BASELINE;
    mFont3.setRGB(128, 128, 128);
    mFont3.Shadow = false;
    mFont3.SpaceX = 0;
    mFont3.SpaceY = 0;
    mFont3.Scale = NormalTextScale;

    ScreenElement *item[MAX_SCREEN_SLOTS];
    for (Sint32 i = 0; i < MAX_SCREEN_SLOTS; i++)
        item[i] = 0;

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (Stats[i].Flags & SKATER_CUSTOM) Stats[i].Available = GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(i)].IsBuilt;
    }

    mMulti = !OneSkaterAtATime(gameMode);
    if (gameMode == GAME_CONTEST) mMulti = 1;

    mState = STATE_SELECTPLAYER;
    LoadState();
    if (GPlayerSelectStartsWithConfigMenu)
    {
        GPlayerSelectStartsWithConfigMenu = 0;
        mState = STATE_CONFIGPLAYER;
    }

    mpSkaterScreenElement = new SkaterScreenElement(gameMode == GAME_PRACTICE || gameMode == GAME_SINGLE, &mFont1, 340, 16, 340, -200);
    addItem(mpSkaterScreenElement);

    if (!PREMgr->inPRE("player.pre")) PREMgr->loadPRE("player.pre", BIGHEAP);

    mpLoadWindow = new LoadCustomSkaterWindow(0, 0);
    addItem(mpLoadWindow);

    mpPrompt[PromptSelectSkater] = new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptSelect, &mFont1, 21, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PromptSelectItem] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont1, 37, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PromptBio] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptBio, &mFont1, 127, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PromptChangeStyle] = new PromptScreenElement("s2prmpt3.bmp", "/", &mFont1, 186, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PromptRotate] = new PromptScreenElement("s2prmpt0.bmp", GameText.pPromptRotate, &mFont1, 226, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PromptAccept] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont1, 324, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PromptBack] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont1, 423, PromptY, StartAtHome, HiddenPromptY);
    for (Sint32 i = 0; i < PromptCount; i++)
        addItem(mpPrompt[i]);

    item[7] = mpNameElement = new TextScreenElement("SKATER NAME HERE", &mFont2, 66, 35, StartAtHome, StartAtHome);
    item[8] = mpStatsScreenElement = new StatsScreenElement(154, 45, StartAtHome, StartAtHome);

    mpMultiScreenElement = 0;
    mMaxPlayers = 1;

    Sint32 hadGuest[MaxSkatersInLevel];
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        hadGuest[i] = FrontEnd2_SkaterManager.UsesLoadBufferSlot(i) != 0;
        if (hadGuest[i]) Set_Selected_Skater(0, i);
    }
    FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);
    FrontEnd2_SkaterManager.ClearLoadBufferSlot();

    if (mMulti)
    {
        mpMultiScreenElement = new MultiPlayerScreenElement(&mFont2, 270, 163, SCREENWIDTH, 163);
        if (gameMode == GAME_TRICK || gameMode == GAME_GRAFFITI || gameMode == GAME_TAG || gameMode == GAME_HORSE || gameMode == GAME_MULTI_FREE_SKATE)
            mMaxPlayers = 2;
        else
            mMaxPlayers = FrontEnd2_ContestNumPlayers;
        item[9] = mpMultiScreenElement;
    }
    else if (gameMode != GAME_PRACTICE && gameMode != GAME_SINGLE)
    {
        item[9] = mpCareerScreenElement = new CareerScreenElement(&mFont3, 244, 144, SCREENWIDTH, 144);
    }

    item[10] = mpBioScreenElement = new BioScreenElement(65, 127, -SCREENWIDTH, 127);
    item[11] = mpMenuScreenElement = new MenuScreenElement(mMulti, &mFont2, 25, 108);

    for (Sint32 i = 0; i < MAX_SCREEN_SLOTS; i++)
    {
        if (item[i]) addItem(item[i]);
    }

    mpSkaterScreenElement->refresh();
    if (hadGuest[0])
        mpSkaterScreenElement->mSelected = LoadSkaterEntry;
    else
        mpSkaterScreenElement->mSelected = FrontEnd2_SkaterManager.GetSkaterID();

    mBackground = new Sprite2("s2bgd1.bmp", 1, 64, 64);
    mBackground->removeFromMemory();
    PREMgr->unloadPRE("player.pre");
}

/**
 * Release the background and everything the skaters needed.
 */
PlayerSelectScreen::~PlayerSelectScreen()
{
    delete mBackground;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/**
 * Show or hide every prompt.
 */
void PlayerSelectScreen::ShowPrompts(bool show)
{
    for (Sint32 i = 0; i < PromptCount; i++)
        mpPrompt[i]->mHide = !show;
}

/**
 * Show the panes and prompts for what the player is doing, then draw the screen
 * and its background.
 */
void PlayerSelectScreen::draw()
{
    mpBioScreenElement->mHide = 1;
    mpMenuScreenElement->mHide = 1;
    mpSkaterScreenElement->HideArrows(1);
    mpStatsScreenElement->mHide = 1;
    mpNameElement->mHide = 1;
    ShowPrompts(false);
    mpPrompt[PromptSelectSkater]->mHomeY = HiddenPromptY;
    mpPrompt[PromptSelectItem]->mHomeY = HiddenPromptY;
    mpPrompt[PromptBio]->mHomeY = HiddenPromptY;
    mpPrompt[PromptChangeStyle]->mHomeY = HiddenPromptY;
    mpPrompt[PromptRotate]->mHomeY = HiddenPromptY;
    if (mpMultiScreenElement) mpMultiScreenElement->mHide = 1;
    mpLoadWindow->mHide = 1;

    switch (mState)
    {
    case STATE_SELECTPLAYER:
        mpBioScreenElement->mHide = mpSkaterScreenElement->LoadIsSelected();
        if (mpMultiScreenElement) mpMultiScreenElement->mHide = 0;
        mpSkaterScreenElement->HideArrows(0);
        ShowPrompts(true);
        mpPrompt[PromptSelectSkater]->mHomeY = PromptY;
        if (!mpSkaterScreenElement->LoadIsSelected())
        {
            mpPrompt[PromptBio]->mHomeY = PromptY;
            mpPrompt[PromptChangeStyle]->mHomeY = PromptY;
            mpPrompt[PromptRotate]->mHomeY = PromptY;
        }
        mpStatsScreenElement->mHide = 0;
        mpNameElement->mHide = 0;
        break;

    case STATE_CONFIGPLAYER:
        mpMenuScreenElement->mHide = 0;
        ShowPrompts(true);
        mpPrompt[PromptSelectItem]->mHomeY = PromptY;
        mpPrompt[PromptChangeStyle]->mHomeY = PromptY;
        mpPrompt[PromptRotate]->mHomeY = PromptY;
        mpStatsScreenElement->mHide = 0;
        mpNameElement->mHide = 0;
        break;

    case STATE_LOADSKATER: mpLoadWindow->mHide = 0; break;
    }

    if (mState == STATE_LOADSKATER && mpLoadWindow->IsChoosing())
    {
        ShowPrompts(true);
        mpPrompt[PromptSelectItem]->mHomeY = PromptY;
        mpPrompt[PromptAccept]->mHomeY = PromptY;
        mpPrompt[PromptBack]->mHomeY = PromptY;
        mpPrompt[PromptSelectItem]->draw(0, 0);
        mpPrompt[PromptAccept]->draw(0, 0);
        mpPrompt[PromptBack]->draw(0, 0);
    }

    ScreenElementList::draw(0, 0);
    mBackground->draw(0, 0, 1);
}

/**
 * Show the name of the skater on show, go on loading, and update the panes. The
 * first skater takes the place of one that is not available.
 */
void PlayerSelectScreen::update()
{
    char name[64];

    FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);
    if (!Stats[FrontEnd2_SkaterManager.GetSkaterID()].Available) FrontEnd2_SkaterManager.SetSkaterID(0);

    if (mpSkaterScreenElement->LoadIsSelected())
    {
        strcpy(name, GameText.pLoadCharacter);
    }
    else
    {
        FrontEnd2_SkaterManager.GetSkaterName(GActivePlayer, name);
        mFont2.getTruncatedString(name, 230);
    }
    mpNameElement->setString(name);

    mpSkaterScreenElement->UpdateSpoolItems();
    ScreenElementList::update();
}

/**
 * Handle the buttons while the player goes through the skaters: left and right
 * change the skater, X chooses it, and Triangle goes back to the player before or
 * leaves the screen.
 *
 * @return ResultDone, ResultBack or ResultNone.
 */
Sint32 PlayerSelectScreen::handle_selectplayer_press()
{
    if (Pad[GActivePlayer].Left.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        Pad[GActivePlayer].Left.Triggered = 0;
        mpSkaterScreenElement->NextSkater(-1);
        mpSkaterScreenElement->refresh();
    }
    else if (Pad[GActivePlayer].Right.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        Pad[GActivePlayer].Right.Triggered = 0;
        mpSkaterScreenElement->NextSkater(1);
        mpSkaterScreenElement->refresh();
    }

    if (Pad[GActivePlayer].X.Triggered)
    {
        Pad[GActivePlayer].X.Triggered = 0;
        if (!mpSkaterScreenElement->LoadIsSelected() && !Stats[FrontEnd2_SkaterManager.GetSkaterID()].Available)
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            return ResultNone;
        }
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        return ResultDone;
    }

    if (Pad[GActivePlayer].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[GActivePlayer].Triangle.Triggered = 0;

        if (mpSkaterScreenElement->mSelected == LoadSkaterEntry) Set_Selected_Skater(0, GActivePlayer);

        GActivePlayer--;
        if (GActivePlayer < 0)
        {
            GActivePlayer = 0;
            return ResultBack;
        }

        mpMultiScreenElement->ResetStartingLocation();
        FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);
        if (FrontEnd2_SkaterManager.UsesLoadBufferSlot(GActivePlayer))
            mpSkaterScreenElement->mSelected = LoadSkaterEntry;
        else
            mpSkaterScreenElement->mSelected = FrontEnd2_SkaterManager.GetSkaterID();
        FrontEnd2_SkaterManager.ClearLoadBufferSlot();
        mpSkaterScreenElement->refresh();
        return ResultNone;
    }

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    return ResultNone;
}

/**
 * Handle the menu for one skater. Continue goes on to the next player.
 * Appearance opens the skater editor, or changes the costume of a skater that
 * was not built by the player. The other choices lead to other screens.
 *
 * @return ResultDone when another screen comes next, ResultBack when the skater is
 *         to be chosen again, or ResultNone.
 */
Sint32 PlayerSelectScreen::handle_configplayer_press()
{
    Sint32 choice = mpMenuScreenElement->getSelection();

    if (choice)
    {
        switch (choice)
        {
        case MenuScreenElement::MENU_CONTINUE:
            if (goto_next_skater()) return ResultBack;
            return ResultDone;

        case MenuScreenElement::MENU_APPEARANCE:
            if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
            {
                SaveState();
                WhichScreen = EDIT_SKATER;
                break;
            }
            mpSkaterScreenElement->AlternateCostume();
            return ResultNone;

        case MenuScreenElement::MENU_EDITSTATS:
            WhichScreen = STATS_EDITOR;
            SaveState();
            return ResultDone;

        case MenuScreenElement::MENU_EDITTRICKS:
            WhichScreen = TRICK_SELECT;
            SaveState();
            return ResultDone;

        case MenuScreenElement::MENU_SKATESHOP:
            WhichScreen = EQUIPMENT_SELECT;
            SaveState();
            return ResultDone;
        }
        return ResultDone;
    }

    if (Pad[GActivePlayer].Triangle.Triggered)
    {
        Pad[GActivePlayer].Triangle.Triggered = 0;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        return ResultBack;
    }

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    return ResultNone;
}

/**
 * Let the window that loads a skater take the buttons, and return its result.
 */
Sint32 PlayerSelectScreen::handle_loadskater_press()
{
    return mpLoadWindow->handlePress();
}

/**
 * Let the next player choose. After the last one, the levels or, in a game for
 * several players, the handicaps come next.
 *
 * @return 0 when every player has a skater.
 */
Sint32 PlayerSelectScreen::goto_next_skater()
{
    GActivePlayer++;
    if (GActivePlayer >= mMaxPlayers)
    {
        if (mMulti)
            WhichScreen = HANDICAP;
        else
            WhichScreen = LEVEL_SELECT;
        return 0;
    }

    FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);
    if (FrontEnd2_SkaterManager.UsesLoadBufferSlot(GActivePlayer))
        mpSkaterScreenElement->mSelected = LoadSkaterEntry;
    else
        mpSkaterScreenElement->mSelected = FrontEnd2_SkaterManager.GetSkaterID();
    FrontEnd2_SkaterManager.ClearLoadBufferSlot();
    mpMultiScreenElement->ResetStartingLocation();
    mpSkaterScreenElement->refresh();
    return 1;
}

/**
 * Handle the buttons: Square and Circle turn the skater, the others depend on what
 * the player is doing.
 *
 * @return ResultDone when another screen comes next, ResultBack when the player
 *         left the screen, or ResultNone.
 */
Sint32 PlayerSelectScreen::handlePress()
{
    if (Pad[GActivePlayer].Circle.Pressed) mpSkaterScreenElement->RotateSkater(-SkaterScreenElement::TurnStep);
    if (Pad[GActivePlayer].Square.Pressed) mpSkaterScreenElement->RotateSkater(SkaterScreenElement::TurnStep);

    Sint32 result;
    switch (mState)
    {
    case STATE_SELECTPLAYER:
        result = handle_selectplayer_press();
        if (result == ResultDone)
        {
            mpMenuScreenElement->ResetChoice();
            if (mpSkaterScreenElement->LoadIsSelected())
            {
                mState = STATE_LOADSKATER;
                mpLoadWindow->LoadCareer();
                return ResultNone;
            }
            mState = STATE_CONFIGPLAYER;
        }
        else if (result == ResultBack)
        {
            return ResultBack;
        }
        break;

    case STATE_CONFIGPLAYER:
        result = handle_configplayer_press();
        if (result == ResultDone) return ResultDone;
        if (result == ResultBack) mState = STATE_SELECTPLAYER;
        break;

    case STATE_LOADSKATER:
        result = handle_loadskater_press();
        if (result == LoadCustomSkaterWindow::ResultChosen)
        {
            if (!goto_next_skater()) return ResultDone;
            mState = STATE_SELECTPLAYER;
        }
        else if (result == LoadCustomSkaterWindow::ResultBack)
        {
            mState = STATE_SELECTPLAYER;
        }
        break;
    }
    return ResultNone;
}

/**
 * Build the scroll bar, the window and the font of the biography. The text follows
 * when the element is first updated.
 */
BioScreenElement::BioScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mSkater = NoSkater;
    addItem(new SpriteScreenElement("s2scroll.bmp", 2, BIO_SCROLLWIDGET_OFFSET_Y, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));
    addItem(new SpriteScreenElement("s2win3.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));

    mSize = 0;
    mBioTextCount = 0;
    for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
        mpBioText[i] = 0;

    mFont = *FontManager::GetFont("s2bio.fnt");
    mFont.JustX = JUST_LEFT;
    mFont.JustY = JUST_BASELINE;
    mFont.setRGB(255, 255, 255);
    mFont.Shadow = false;
    mFont.SpaceX = 1;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;
    mFont.SetCharMap(Font::CHARMAP_LOWERCASE);
}

/**
 * Delete the lines of the biography.
 */
BioScreenElement::~BioScreenElement()
{
    for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
    {
        delete mpBioText[i];
        mpBioText[i] = 0;
    }
}

/**
 * Draw the lines of the biography inside the window, then the window and its
 * scroll bar.
 *
 * @param x Horizontal offset added to the pane's screen position.
 * @param y Vertical offset added to the pane's screen position.
 */
void BioScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mHide) return;

    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
    for (Sint32 i = 0; i < mBioTextCount; i++)
        mpBioText[i]->draw(mScreenX + x, mScreenY + y);
    SetClippingBox2(mScreenX + 23, mScreenY + 10, 165, BIO_WINDOW_HEIGHT, 0);
    ScreenElementList::draw(x, y);
}

/**
 * Scroll with up and down, write the biography again when the skater has changed,
 * and put the scroll bar where the text is.
 */
void BioScreenElement::update()
{
    if (Pad[GActivePlayer].Down.Pressed)
        HandleDown();
    else if (Pad[GActivePlayer].Up.Pressed)
        HandleUp();

    if (mSkater != FrontEnd2_SkaterManager.GetSkaterID())
    {
        for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
        {
            delete mpBioText[i];
            mpBioText[i] = 0;
        }

        char **ppLine = Stats[FrontEnd2_SkaterManager.GetSkaterID()].BioText;
        Sint32 currY = BIO_TEXT_OFFSET_Y;
        mBioTextCount = 0;
        while (*ppLine)
        {
            if (**ppLine)
            {
                TextScreenElement *pLine = new TextScreenElement(*ppLine, &mFont, 23, currY, StartAtHome, StartAtHome);
                mpBioText[mBioTextCount++] = pLine;
            }
            ppLine++;
            currY += BIO_LINE_SIZE;
        }

        mSize = currY - (BIO_TEXT_OFFSET_Y + BIO_WINDOW_HEIGHT);
        if (mSize > 0)
            mpItem[0]->mHide = 0;
        else
            mpItem[0]->mHide = 1;
        mSkater = FrontEnd2_SkaterManager.GetSkaterID();
    }

    mpItem[0]->mHomeY = (BIO_TEXT_OFFSET_Y - mpBioText[0]->mHomeY) * BIO_SCROLLBAR_TRAVEL / (mSize + 5) + BIO_SCROLLWIDGET_OFFSET_Y;
    for (Sint32 i = 0; i < mBioTextCount; i++)
        mpBioText[i]->update();
    ScreenElementList::update();
}

/**
 * Move the biography up a pixel until its last line is in the window.
 */
void BioScreenElement::HandleDown()
{
    if (mpBioText[mBioTextCount - 1]->mHomeY > BIO_LAST_LINE_Y)
    {
        for (Sint32 i = 0; i < mBioTextCount; i++)
        {
            mpBioText[i]->mHomeY--;
        }
    }
}

/**
 * Move the biography down a pixel until it starts at the top.
 */
void BioScreenElement::HandleUp()
{
    if (mpBioText[0]->mHomeY < BIO_TEXT_OFFSET_Y)
    {
        for (Sint32 i = 0; i < mBioTextCount; i++)
        {
            mpBioText[i]->mHomeY++;
        }
    }
}

/**
 * Build the skater on show: camera, light, arrows, the memory card shown for the
 * entry that loads a skater, and the window unless the skater fills it.
 *
 * @param fullWindow  Show the skater larger, without the window.
 * @param pFont       Font of the loading text.
 */
SkaterScreenElement::SkaterScreenElement(Sint32 fullWindow, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    // Only one of these is used, for the window. That the others were for elements
    // which are gone, and that there were six, is a best guess.
    ScreenElement *item[6];

    mpFont = pFont;
    mFullWindow = fullWindow;
    LoadAllIcons();
    PREMgr->loadPRE("player2.pre", BIGHEAP);
    mpCustomSkater = new CustomSkaterManager;
    mpCustomSkater->LoadForSelection(0);
    mSelected = FrontEnd2_SkaterManager.GetSkaterID();
    mUnused = -1;

    mViewport.xR = SCREENWIDTH;
    mViewport.yB = SCREENHEIGHT;
    mViewport.xL = 0;
    mViewport.yT = 0;
    mViewport.Hither = DefaultHither;
    mViewport.Yon = DefaultYon;
    if (mFullWindow)
    {
        MikeCamera[0].Position.vx = 0;
        MikeCamera[0].Position.vy = -74;
        MikeCamera[0].Position.vz = -284;
        mViewport.TanHalf = ModelViewTanHalf;
    }
    else
    {
        MikeCamera[0].Position.vx = 0;
        MikeCamera[0].Position.vy = -64;
        MikeCamera[0].Position.vz = -404;
        mViewport.TanHalf = SmallModelViewTanHalf;
    }

    FrontEnd2_SetSkaterLight(&mLight);
    mSkaterDataCache.SetScreenElement(this);
    mAnimRegion = NoRegion;
    mSpoolingCustomSkater = 1;

    if (mFullWindow)
    {
        mpLeftArrow = new SpriteScreenElement("s2arrow1.bmp", -68, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        mpRightArrow = new SpriteScreenElement("s2arrow2.bmp", 80, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    }
    else
    {
        mpLeftArrow = new SpriteScreenElement("s2arrow8.bmp", -68, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        mpRightArrow = new SpriteScreenElement("s2arrow9.bmp", 150, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    }
    addItem(mpLeftArrow);
    addItem(mpRightArrow);

    mpMemoryCard = new M3dScreenElement("mem_card", MikeCamera, &mViewport, &mLight, 0, -80, 60);
    addItem(mpMemoryCard);

    mpSkaterWindow = 0;
    if (!mFullWindow)
    {
        item[3] = new SpriteScreenElement("s2win1.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(item[3]);
        item[3]->mDrawFirst = 1;
        mpSkaterWindow = item[3];
    }

    mpAnimHierData = 0;
    mAnimHierInfo.mPartCount = 0;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        mModelHierInfo[i].mPartCount = 0;

    LoadAllSkaters();

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mpDefaultFaceSprite = FileIO_OpenLoad("s2face14.bmp", BIGHEAP);
    mpMcSqueebFace = FileIO_OpenLoad("s2face17.bmp", BIGHEAP);
    mpCustomFace = FileIO_OpenLoad("s2face0.bmp", BIGHEAP);
    mpFaceSprite = 0;
    mAlwaysHideArrows = 0;
    PREMgr->unloadPRE("player2.pre");
}

/**
 * Delete the skaters, their pictures and the regions they are in.
 */
SkaterScreenElement::~SkaterScreenElement()
{
    delete mpCustomSkater;
    Mem_Delete(mpDefaultFaceSprite);
    Mem_Delete(mpMcSqueebFace);
    Mem_Delete(mpCustomFace);
    delete mpFaceSprite;

    if (PSXRegion[mModelRegionGeneric].Usable) ClearRegion(mModelRegionGeneric, 1, 0);
    PSXRegion[mModelRegionGeneric].Filename[0] = 0;
    Mem_Delete(mpAnimHierData);
    delete mpFrontEndSkater;
    ClearRegion(mAnimRegion, 1, 0);
    PSXRegion[mAnimRegion].Filename[0] = 0;
}

/**
 * Hide or show the arrows beside the skater.
 */
void SkaterScreenElement::HideArrows(Sint32 hide)
{
    mAlwaysHideArrows = hide;
}

/**
 * Turn the skater.
 *
 * @param angle Signed yaw delta applied to the visible skater.
 */
void SkaterScreenElement::RotateSkater(Sint32 angle)
{
    mpFrontEndSkater->mAngles.vy += angle;
}

/**
 * Build the loading text and the icons.
 */
void SkaterScreenElement::LoadAllIcons()
{
    if (mFullWindow)
        mpIcon[ICON_LOADING] = new TextScreenElement(GameText.pLoading, mpFont, -15, 56, StartAtHome, StartAtHome);
    else
        mpIcon[ICON_LOADING] = new TextScreenElement(GameText.pLoading, mpFont, 36, 56, StartAtHome, StartAtHome);
    addItem(mpIcon[ICON_LOADING]);

    for (Sint32 i = 0; i < NUM_ICONS; i++)
    {
        if (i != ICON_LOADING)
        {
            Sint32 iconX = mIconInfo[i].x;
            Sint32 iconY = mIconInfo[i].y;
            if (mFullWindow)
            {
                iconX += mIconInfo[i].fullOffsetX;
                iconY += mIconInfo[i].fullOffsetY;
            }
            mpIcon[i] = new SpriteScreenElement(mIconInfo[i].Name, iconX, iconY, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
            addItem(mpIcon[i]);
        }
    }
}

/**
 * Draw the skater, or the memory card, inside the window, and the portrait beside
 * it. A skater built by the player is drawn once all textures have arrived.
 */
void SkaterScreenElement::draw(Sint32 x, Sint32 y)
{
    SViewport *pViewport = &mViewport;
    if (mFullWindow)
    {
        pViewport->xL = 226;
        pViewport->xR = 482;
        pViewport->yT = 5;
        pViewport->yB = 215;
    }
    else
    {
        pViewport->xL = mScreenX + x + mpSkaterWindow->GetScreenX() + 6;
        pViewport->xR = pViewport->xL + 131;
        pViewport->yT = mScreenY + y + mpSkaterWindow->GetScreenY() + 15;
        pViewport->yB = pViewport->yT + 112;
    }

    if (mSkaterDataCache.IsSkaterLoaded(FrontEnd2_SkaterManager.GetSkaterID()) &&
        (!mSpoolingCustomSkater || !(Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM) || LoadIsSelected()))
    {
        M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
        if (!LoadIsSelected())
        {
            M3d_BuildTransform(mpFrontEndSkater);
            Sint32 t1 = M3d_OTPushback;
            Sint32 t2 = M3d_OTPushback2;
            Sint32 t3 = M3d_OTPushback3;
            M3d_OTPushback = -32;
            M3d_OTPushback2 = 32;
            M3d_OTPushback3 = 64;
            M3d_Render(mpFrontEndSkater);
            M3d_OTPushback = t1;
            M3d_OTPushback2 = t2;
            M3d_OTPushback3 = t3;
        }
        M3d_RenderCleanup();
    }

    Sint32 fullWindowFaceOffsetX = 0;
    Sint32 fullWindowFaceOffsetY = 0;
    if (mFullWindow)
    {
        fullWindowFaceOffsetX = 132;
        fullWindowFaceOffsetY = 62;
    }
    if (!LoadIsSelected())
    {
        mpFaceSprite->draw(mScreenX + x - 38 + fullWindowFaceOffsetX, mScreenY + y + 32 + fullWindowFaceOffsetY, 0);
    }
    ScreenElementList::draw(x, y);
}

/**
 * Go on loading: first the textures of the skaters built by the player, then the
 * other skaters.
 */
void SkaterScreenElement::UpdateSpoolItems()
{
    if (mSpoolingCustomSkater)
    {
        mSpoolingCustomSkater = Create_UpdateCustomSkaters(CustomSkaterCount, mpCustomSkater->mpSkater) == 0;
    }
    else
    {
        mSkaterDataCache.Update(FrontEnd2_SkaterManager.GetSkaterID());
    }
}

/**
 * Put the chosen skater on show: model, pose, board pictures and portrait.
 */
void SkaterScreenElement::refresh()
{
    if (!(Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM))
        mSkaterDataCache.SetPSXRegion(mModelRegionGeneric, FrontEnd2_SkaterManager.GetSkaterID());
    else
        mSkaterDataCache.SetPSXRegion(mModelRegionGeneric, 0);

    if (!LoadIsSelected())
    {
        if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
        {
            Sint32 slot = GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID());
            Create_BuildCustomSkater(mpCustomSkater->mpSkater[slot], mpFrontEndSkater);
        }
        else
        {
            mpFrontEndSkater->mRegion = mModelRegionGeneric;
            mSkaterDataCache.PatchAnimOrder(mpFrontEndSkater, FrontEnd2_SkaterManager.GetSkaterID());
        }
    }

    mpFrontEndSkater->mAngles.vy = Stats[FrontEnd2_SkaterManager.GetSkaterID()].FrontEndOrientation;
    mpFrontEndSkater->CycleAnim(Stats[FrontEnd2_SkaterManager.GetSkaterID()].FrontEndAnim, 1);

    if (!LoadIsSelected() && mSkaterDataCache.IsSkaterLoaded(FrontEnd2_SkaterManager.GetSkaterID()))
    {
        Uint32 checksum;
        if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
        {
            checksum = mpCustomSkater->mpSkater[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())]->mBoardChecksum;
        }
        else
        {
            checksum = Spool_GetBoardTextureChecksum(FrontEnd2_SkaterManager.GetSkaterID(), mpFrontEndSkater);
        }
        if (checksum) Spool_ApplyBoardTextures(checksum, FrontEnd2_SkaterManager.GetSkaterID(), GActivePlayer);
    }

    delete mpFaceSprite;
    char *pFace;
    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
    {
        pFace = mpCustomFace;
    }
    else if (FrontEnd2_SkaterManager.GetSkaterID() == TonyHawk && FrontEnd2_SkaterManager.GetCostumeID() == McSqueebCostume)
    {
        pFace = mpMcSqueebFace;
    }
    else
    {
        pFace = mSkaterDataCache.GetPortrait(FrontEnd2_SkaterManager.GetSkaterID());
    }
    if (!pFace) pFace = mpDefaultFaceSprite;
    mpFaceSprite = new Sprite2((Uint8 *)pFace, 1, 0, 0);
    mpFaceSprite->removeFromMemory();
}

/**
 * Blink the arrows, show the loading text and the icons for the skater on show, and
 * run its animation. The model is mirrored for a skater with the left foot in
 * front, except for those built by the player.
 */
void SkaterScreenElement::update()
{
    if (mAlwaysHideArrows)
    {
        mpLeftArrow->mHide = 1;
        mpRightArrow->mHide = 1;
    }
    else
    {
        mpLeftArrow->mHide = Xblanks % ArrowBlinkPeriod > ArrowBlinkPeriod / 2;
        mpRightArrow->mHide = Xblanks % ArrowBlinkPeriod > ArrowBlinkPeriod / 2;
    }

    if (mSpoolingCustomSkater && (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM))
        mpIcon[ICON_LOADING]->mHide = 0;
    else if (!mSkaterDataCache.IsSkaterLoaded(FrontEnd2_SkaterManager.GetSkaterID()) && Stats[FrontEnd2_SkaterManager.GetSkaterID()].Available)
        mpIcon[ICON_LOADING]->mHide = 0;
    else
        mpIcon[ICON_LOADING]->mHide = 1;

    mpIcon[ICON_CUSTOM]->mHide = !(Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM);
    mpIcon[ICON_PRO]->mHide = !mpIcon[ICON_CUSTOM]->mHide;

    Sint32 style;
    Sint32 stance;
    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
    {
        style = GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].Style;
        stance = GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].Stance;
    }
    else
    {
        style = Stats[FrontEnd2_SkaterManager.GetSkaterID()].Ability[SkaterStyleSlot];
        stance = Stats[FrontEnd2_SkaterManager.GetSkaterID()].Ability[SkaterStanceSlot];
    }
    mpIcon[ICON_STREET]->mHide = style != STYLE_STREET;
    mpIcon[ICON_VERT]->mHide = style != STYLE_VERT;
    mpIcon[ICON_ALLAROUND]->mHide = style != STYLE_ALLAROUND;
    mpIcon[ICON_REGULAR]->mHide = stance != StanceRegular;
    mpIcon[ICON_GOOFY]->mHide = stance != StanceGoofy;
    if (LoadIsSelected())
    {
        for (Sint32 i = 0; i < NUM_ICONS; i++)
            mpIcon[i]->mHide = 1;
    }

    mpMemoryCard->mHide = !LoadIsSelected();
    mpFrontEndSkater->InterleaveAI();
    if (!(Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM) && Stats[FrontEnd2_SkaterManager.GetSkaterID()].Ability[SkaterStanceSlot] == StanceRegular)
        mpFrontEndSkater->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
    else
        mpFrontEndSkater->mExtraFlags &= ~CSuper::EXTRAFLAGS_FLIPANIM;

    ScreenElementList::update();
}

/**
 * Build the body that shows every skater, with the animations for the menus. The
 * skaters built by the player get the same animations.
 */
void SkaterScreenElement::LoadAllSkaters()
{
    if (!Stats[FrontEnd2_SkaterManager.GetSkaterID()].Available) FrontEnd2_SkaterManager.SetSkaterID(0);

    mpFrontEndSkater = new CSuper;
    mAnimRegion = Spool_GetReducedAnim("anims_fe", 0);
    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        if (mpCustomSkater->mpSkater[i]) Front_PatchAnimRegion(mpCustomSkater->mpSkater[i]->GetRegion(), mAnimRegion, 1);
    }

    mpAnimHierData = Spool_LoadPSH("anims_fe", mAnimHierInfo.PSH_Hierarchy, 0, &mAnimHierInfo.mPartCount, MaxPartNames);

    mModelRegionGeneric = Spool_InitRegion();
    strcpy(PSXRegion[mModelRegionGeneric].Filename, "GENERIC");
    PSXRegion[mModelRegionGeneric].pHierarchy = PSXRegion[mAnimRegion].pHierarchy;
    PSXRegion[mModelRegionGeneric].pAnimFile = PSXRegion[mAnimRegion].pAnimFile;

    mpFrontEndSkater->mpLight = &mLight;
    mpFrontEndSkater->mPos.vx = 0;
    mpFrontEndSkater->mPos.vy = 0;
    mpFrontEndSkater->mPos.vz = 0;
    mpFrontEndSkater->mAngles.vy = Stats[0].FrontEndOrientation;
    mpFrontEndSkater->mRegion = mModelRegionGeneric;
    mpFrontEndSkater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    TimeScale = NormalTimeScale;
    mpFrontEndSkater->CycleAnim(0, 1);
    SuperMem_CheckForLeaks();
}

/**
 * Make a loaded model file smaller by leaving out all of its chunks except the
 * color table.
 *
 * The models in front of the chunks stay where they are. What is kept is moved to
 * where the chunks begin: the chunk with the color table if there is one, the end
 * mark, a checksum for each model, and four tables with their lengths in front:
 * checksums, small palettes of 9 words, large palettes of 129 words, and the
 * textures, whose offsets are corrected for the move. Each texture has five words of
 * header, then its pixels, which take half the space with 16 colors. Pixels that
 * did not fill whole words of 4 bytes would lose their last bytes.
 *
 * @param pPSX  The file.
 */
void Spool_StripAnimFile(Uint32 *pPSX)
{
    Uint32 *pAnim = PSXFile_Packets(pPSX);
    Uint32 *pNumModels = PSXFile_ModelCountWord(pPSX, PSXFile_ItemCount(pPSX));
    Uint32 NumModels = *pNumModels;
    Uint32 *pStuff = Spool_SkipPackets(pPSX);
    Uint32 *pDest = pAnim;

    Uint32 *pColors = Spool_FindColorTable(pDest);
    if (pColors)
    {
        Sint32 numColors = pColors[-1] / 4;
        *pDest++ = pColors[-2];
        *pDest++ = pColors[-1];
        for (Sint32 i = 0; i < numColors; i++)
            *pDest++ = *pColors++;
    }
    *pDest++ = PK_END;

    for (Sint32 i = 0; i < NumModels; i++)
        *pDest++ = *pStuff++;

    Sint32 NumTextures = *pStuff++;
    *pDest++ = NumTextures;
    for (Sint32 i = 0; i < NumTextures; i++)
        *pDest++ = *pStuff++;

    Sint32 NumPalettes = *pStuff++;
    *pDest++ = NumPalettes;
    for (Sint32 i = 0; i < NumPalettes; i++)
    {
        for (Sint32 j = 0; j < Palette16Words; j++)
            *pDest++ = *pStuff++;
    }

    NumPalettes = *pStuff++;
    *pDest++ = NumPalettes;
    for (Sint32 i = 0; i < NumPalettes; i++)
    {
        for (Sint32 j = 0; j < Palette256Words; j++)
            *pDest++ = *pStuff++;
    }

    NumTextures = *pStuff++;
    *pDest++ = NumTextures;
    for (Sint32 i = 0; i < NumTextures; i++)
    {
        *pDest = *pStuff - (pStuff - pDest) * 4;
        pDest++;
        pStuff++;
    }

    for (Sint32 i = 0; i < NumTextures; i++)
    {
        *pDest++ = *pStuff++;
        Sint32 numColors = *pStuff++;
        *pDest++ = numColors;
        *pDest++ = *pStuff++;
        *pDest++ = *pStuff++;
        Sint32 width = (*pStuff & 0xFFFF0000) >> 16;
        Sint32 height = *pStuff & 0xFFFF;
        *pDest++ = *pStuff++;
        Sint32 numBytes = width * height;
        if (numColors == Palette16ColorCount) numBytes >>= 1;
        numBytes += 4 - (numBytes & 3);
        for (Sint32 j = 0; j < numBytes / 4 - 1; j++)
            *pDest++ = *pStuff++;
    }
}

/**
 * Give the skater the next costume; the first follows the last.
 */
void SkaterScreenElement::AlternateCostume()
{
    Sint32 costume = FrontEnd2_SkaterManager.GetCostumeID() + 1;
    if (costume >= num_costumes(FrontEnd2_SkaterManager.GetSkaterID())) costume = 0;
    FrontEnd2_SkaterManager.SetCostumeID(GActivePlayer, costume, 1);
}

/**
 * Test whether the entry that loads a skater from another career is on show.
 */
bool SkaterScreenElement::LoadIsSelected()
{
    return mSelected == LoadSkaterEntry;
}

/**
 * Choose the next skater that is available. The entry that loads a skater lies behind
 * the last one and is left out in games for one player.
 *
 * @param incVal  1 for the next, -1 for the one before.
 */
void SkaterScreenElement::NextSkater(Sint32 incVal)
{
    while (1)
    {
        mSelected += incVal;
        if (mSelected > LoadSkaterEntry) mSelected = 0;
        if (mSelected < 0) mSelected = LoadSkaterEntry;

        if (mSelected == LoadSkaterEntry)
            FrontEnd2_SkaterManager.SetSkaterID(GetCustomSkaterIndex(FrontEnd2_SkaterManager.GetCustomSkaterID()));
        else
            FrontEnd2_SkaterManager.SetSkaterID(mSelected);

        if (mSelected != LoadSkaterEntry && Stats[FrontEnd2_SkaterManager.GetSkaterID()].Available) break;

        // A contest has several players too.
        Sint32 multi = !OneSkaterAtATime(FrontEnd2_GameMode) || FrontEnd2_GameMode == GAME_CONTEST;
        if (mSelected == LoadSkaterEntry && multi) break;
    }
}

/**
 * Build the dots that show the skills.
 *
 * @param homeX Screen X the meters move toward and rest at.
 * @param homeY Screen Y the meters move toward and rest at.
 * @param screenX Starting screen X, or StartAtHome.
 * @param screenY Starting screen Y, or StartAtHome.
 */
StatsScreenElement::StatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mpDots = new SpriteScreenElement("s2dots.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
}

/**
 * Delete the dots.
 */
StatsScreenElement::~StatsScreenElement()
{
    delete mpDots;
}

/**
 * Draw a row of dots for each skill of the career, as many as it has points.
 *
 * @param x Horizontal offset added to the meters' screen position.
 * @param y Vertical offset added to the meters' screen position; rows are 8
 *         pixels apart.
 */
void StatsScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mHide) return;

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
        mpDots->draw(mScreenX + x, mScreenY + y + i * 8);
        SetClippingBox2(mScreenX, 0, Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Stats[i] * 12, SCREENHEIGHT, 0);
    }
}

/**
 * Update the dots.
 */
void StatsScreenElement::update()
{
    if (!mHide) mpDots->update();
}

/**
 * Build the two lines of text.
 */
MultiPlayerScreenElement::MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mpFont = pFont;
    addItem(new TextScreenElement("DUMMY", mpFont, 64, 6, StartAtHome, StartAtHome));
    addItem(new TextScreenElement(GameText.pChooseSkater, mpFont, 26, 22, StartAtHome, StartAtHome));
    update();
}

/**
 * The list deletes the text.
 */
MultiPlayerScreenElement::~MultiPlayerScreenElement()
{
}

/**
 * Write the number of the player who chooses.
 */
void MultiPlayerScreenElement::update()
{
    char text[64];
    sprintf(text, "%s %d", GameText.pPlayer, GActivePlayer + 1);
    ((TextScreenElement *)mpItem[0])->setString(text);
    ScreenElementList::update();
}

/**
 * Put the text off the right edge of the screen, so that it slides in again.
 */
void MultiPlayerScreenElement::ResetStartingLocation()
{
    mScreenX = SCREENWIDTH;
}

/**
 * Build the menu. In the career skills and tricks can be bought; in the other games
 * for one player the tricks can be changed.
 */
MenuScreenElement::MenuScreenElement(Sint32 multi, Font *pFont, Sint32 x, Sint32 y) : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    if (FrontEnd2_GameMode == GAME_CAREER)
        mpMenu = new VerticalMenu2(x, y, 256, 120, JUST_CENTER, JUST_CENTER, 2);
    else
        mpMenu = new VerticalMenu2(x, y, 256, 120, JUST_CENTER, JUST_CENTER, 3);

    mpProps = new TextMenuProperties;
    mpProps->TheFont = *pFont;
    mpProps->TheFont.R = 128;
    mpProps->TheFont.G = 128;
    mpProps->TheFont.B = 128;
    mpProps->TheFont.Scale = NormalTextScale;
    mpProps->BigScale = ONE * 5 / 4;
    mpProps->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    mpMenuItem[0] = new TextMenuItem(MENU_CONTINUE, GameText.pRosterContinue, *mpProps);
    mpMenuItem[1] = new TextMenuItem(MENU_APPEARANCE, GameText.pAppearance, *mpProps);
    if (FrontEnd2_GameMode == GAME_CAREER)
    {
        mpMenuItem[2] = new TextMenuItem(MENU_EDITSTATS, GameText.pBuyStats, *mpProps);
        mpMenuItem[3] = new TextMenuItem(MENU_EDITTRICKS, GameText.pBuyTricks, *mpProps);
    }
    else if (!multi)
    {
        mpMenuItem[3] = new TextMenuItem(MENU_EDITTRICKS, GameText.pEditTricks, *mpProps);
    }
    mpMenuItem[4] = new TextMenuItem(MENU_SKATESHOP, GameText.pSkateShop, *mpProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i]) mpMenu->addItem(mpMenuItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMenu->activate();
    mSelection = MENU_NONE;
}

/**
 * Delete the menu and what it shows.
 */
MenuScreenElement::~MenuScreenElement()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mpProps;
    delete mpMenu;
    delete mpLeftArrow;
    delete mpRightArrow;
}

/**
 * Go back to the first item.
 */
void MenuScreenElement::ResetChoice()
{
    mpMenu->setHighlighted(MENU_CONTINUE);
}

/**
 * Draw the menu and handle its buttons. A skater that was not built by the player
 * has a style with a letter in place of an appearance.
 */
void MenuScreenElement::draw(Sint32 x, Sint32 y)
{
    char text[64];
    char letter[2];

    if (mHide) return;

    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
    {
        sprintf(text, GameText.pAppearance);
    }
    else
    {
        letter[0] = FrontEnd2_SkaterManager.GetCostumeID() + 'A';
        letter[1] = 0;
        sprintf(text, "%s %s", GameText.pStyle, letter);
    }
    mpMenuItem[1]->setText(text);

    if (Pad[GActivePlayer].Up.Triggered || Pad[GActivePlayer].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    mpMenu->activate();
    mpMenu->draw();
    mpMenu->processPress(Menu_GetPress(GActivePlayer, false));
    mpMenu->update();

    mSelection = MENU_NONE;
    if (Pad[GActivePlayer].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[GActivePlayer].X.Triggered = 0;
        mSelection = mpMenu->getHighlighted();
    }
    ScreenElementList::draw(x, y);
}

/**
 * Return what was chosen when the menu was last drawn.
 */
Sint32 MenuScreenElement::getSelection()
{
    return mSelection;
}

/**
 * Run the skater selection until every player has a skater or the first one goes
 * back. Where the next screen is about one skater, that skater stays the current
 * one.
 *
 * @param gameMode  Game mode the skaters are for.
 * @return MENU_BACK when the player went back, or 0 when the skaters are chosen or
 *         the game starts over.
 */
Sint32 PlayerSelect_Main(Uint32 gameMode)
{
    Pal_Cleanup();
    Pal_Init(Palette16SlotCount, Menu256Slots);

    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font3.fnt");
    FontManager::LoadFont("s2bio.fnt");
    FontManager::LoadFont("s2tricks.fnt");

    PlayerSelectScreen *pPlayerSelectScreen = new PlayerSelectScreen(gameMode);

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    Utils_StopFade();

    Sint32 press;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        press = pPlayerSelectScreen->handlePress();
        if (press == PlayerSelectScreen::ResultDone || press == PlayerSelectScreen::ResultBack) break;

        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();
        if (SoftReboot()) break;
        pPlayerSelectScreen->update();
        pPlayerSelectScreen->draw();
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }
        Db_DisplayDraw();
        PollHost();
    }

    Create_ResetSpooling();
    Db_SkyColor = oldSkyColor;
    delete pPlayerSelectScreen;
    if (press != PlayerSelectScreen::ResultBack) Utils_StartFade(SquaresColorFadeFrames, FADE_SQUARES_COLOR);

    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2font3.fnt");
    FontManager::UnloadFont("s2bio.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    SuperMem_CheckForLeaks();

    for (Sint32 i = 0; i < SkaterManager::MAX_MULTIPLAYER; i++)
    {
        if (!Stats[FrontEnd2_SkaterManager.GetSkaterID(i)].Available) FrontEnd2_SkaterManager.SetSkaterID(i, 0);
    }
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
        MultiPlayerList[i] = FrontEnd2_SkaterManager.GetSkaterID(i);
    FrontEnd2_SkaterManager.PrintLoadBuffer();

    switch (WhichScreen)
    {
    case EQUIPMENT_SELECT:
    case EDIT_SKATER: break;
    case LEVEL_SELECT:
        PlayerSelect_ClearState();
        // Fall through.
    default: GActivePlayer = 0; break;
    }
    FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);

    Pal_Cleanup();
    Pal_Init(Palette16SlotCount, Default256Slots);
    GCareer.Options.Handicap[0] = 0;
    GCareer.Options.Handicap[1] = 0;

    if (press == PlayerSelectScreen::ResultBack) return MENU_BACK;
    return 0;
}

/**
 * Start without models. The skaters built by the player have no portrait to wait
 * for.
 */
SkaterDataCache::SkaterDataCache()
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        mpModelFile[i] = 0;
        mpPortrait[i] = 0;
        mBMPLoaded[i] = 0;
        if (Stats[i].Flags & SKATER_CUSTOM) mBMPLoaded[i] = 1;
        mAlternateCostume[i] = FrontEnd2_SkaterManager.GetPreferredCostume(i);
    }
    mpElement = 0;
    Reset();
}

/**
 * Delete the models and portraits.
 */
SkaterDataCache::~SkaterDataCache()
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (mpModelFile[i])
        {
            Mem_Delete(mpModelFile[i]);
            mpModelFile[i] = 0;
        }
        if (mpPortrait[i])
        {
            Mem_Delete(mpPortrait[i]);
            mpPortrait[i] = 0;
        }
    }
    Reset();
}

/**
 * Keep a model for a skater in place of the one before.
 */
void SkaterDataCache::SetSkaterData(Sint32 skaterNum, Uint32 *skaterData)
{
    if (mpModelFile[skaterNum]) Mem_Delete(mpModelFile[skaterNum]);
    mpModelFile[skaterNum] = skaterData;
}

/**
 * Return the portrait of a skater, or null when it has not arrived.
 */
char *SkaterDataCache::GetPortrait(Sint32 skater)
{
    return mpPortrait[skater];
}

/**
 * Test whether the model of a skater is there. Those built by the player do not
 * come from here.
 */
bool SkaterDataCache::IsSkaterLoaded(Sint32 skaterNum)
{
    return mpModelFile[skaterNum] || (Stats[skaterNum].Flags & SKATER_CUSTOM);
}

/**
 * Copy the model of a skater into a region, in place of the one there.
 */
void SkaterDataCache::SetPSXRegion(Sint32 regionNum, Sint32 skaterNum)
{
    if (IsSkaterLoaded(skaterNum))
    {
        if (PSXRegion[regionNum].pPSX)
        {
            DecrementTextureUsage(regionNum);
            Spool_RemoveUnusedTextures();
            Pal_RemoveUnusedPalettes();
            Pack_DefragmentFully();
            Mem_Delete(PSXRegion[regionNum].pPSX);
            PSXRegion[regionNum].pPSX = 0;
        }

        Sint32 size = Mem_GetBlockSize(mpModelFile[skaterNum]);
        PSXRegion[regionNum].pPSX = (Uint32 *)Mem_New(size, SMALLHEAP, 1, 0);
        Mem_Copy(PSXRegion[regionNum].pPSX, mpModelFile[skaterNum], size);
        ProcessNewPSX(regionNum);
    }
}

/**
 * Find the place of each part of a skater's model among the parts of the
 * animations, by name.
 */
void SkaterDataCache::CalculateAnimOrder(Sint32 skaterNum, char **ppAnimHierarchy, Sint32 animPartCount, char **ppModelHierarchy, Sint32 modelPartCount)
{
    for (Sint32 i = 0; i < modelPartCount; i++)
    {
        for (Sint32 j = 0; j < animPartCount; j++)
        {
            if (strcmp(ppModelHierarchy[i], ppAnimHierarchy[j]) == 0)
            {
                mAnimOrder[i][skaterNum] = j;
                break;
            }
        }
    }
}

/**
 * Give a body the order of the parts of a skater.
 */
void SkaterDataCache::PatchAnimOrder(CSuper *pSuper, Sint32 skater)
{
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
        pSuper->SetAnimOrder(i, mAnimOrder[i][skater]);
}

/**
 * Count the skaters whose model is in memory.
 */
Sint32 SkaterDataCache::count_loaded()
{
    Sint32 count = 0;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (mpModelFile[i]) count++;
    }
    return count;
}

/**
 * Forget the files on their way. The skaters of the players before keep the
 * costumes they were given.
 */
void SkaterDataCache::Reset()
{
    Spooler::SpoolMgr->Reset();
    mPSXSpoolID = NotRequested;
    mPSHSpoolID = NotRequested;
    mBMPSpoolID = NotRequested;

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        mSkaterLoaded[i] = 0;
        for (Sint32 j = 0; j < GActivePlayer; j++)
        {
            if (FrontEnd2_SkaterManager.GetSkaterID(j) == i) mAlternateCostume[i] = FrontEnd2_SkaterManager.GetCostumeID(j);
        }
    }
}

/**
 * Take in what has arrived and send for the next files, those of the skater on
 * show first.
 */
void SkaterDataCache::Update(Sint32 skaterNum)
{
    if (mAlternateCostume[FrontEnd2_SkaterManager.GetSkaterID()] != FrontEnd2_SkaterManager.GetCostumeID()) UpdateCostume();

    Spooler::SpoolMgr->Update();
    if (still_spooling()) continue_spooling();
    if (!still_spooling()) calculate_next_spool_item(skaterNum);
}

/**
 * Take in the files that have arrived: portrait, model and part names. The screen is
 * refreshed when they are for the skater on show.
 */
void SkaterDataCache::continue_spooling()
{
    if (mBMPSpoolID != NotRequested && Spooler::SpoolMgr->IsFileLoaded(mBMPSpoolID))
    {
        mpPortrait[mSkaterNum] = (char *)Spooler::SpoolMgr->GetFile(mBMPSpoolID);
        if (mSkaterNum == FrontEnd2_SkaterManager.GetSkaterID()) mpElement->refresh();
        mBMPSpoolID = NotRequested;
        mBMPLoaded[mSkaterNum] = 1;
    }

    if (mPSXSpoolID != NotRequested && Spooler::SpoolMgr->IsFileLoaded(mPSXSpoolID))
    {
        Uint32 *pModel = (Uint32 *)Spooler::SpoolMgr->GetFile(mPSXSpoolID);
        Spool_StripAnimFile(pModel);
        SetSkaterData(mSkaterNum, pModel);
        if (mSkaterNum == FrontEnd2_SkaterManager.GetSkaterID()) mpElement->refresh();
        mPSXSpoolID = NotRequested;
    }

    if (mPSHSpoolID != NotRequested && Spooler::SpoolMgr->IsFileLoaded(mPSHSpoolID))
    {
        char *pHierarchy = (char *)Spooler::SpoolMgr->GetFile(mPSHSpoolID);
        Spool_LoadPSHBuffer(pHierarchy,
                            GetPSXName(mSkaterNum, mAlternateCostume[mSkaterNum]),
                            mpElement->mModelHierInfo[mSkaterNum].PSH_Hierarchy,
                            0,
                            &mpElement->mModelHierInfo[mSkaterNum].mPartCount,
                            MaxPartNames);
        CalculateAnimOrder(mSkaterNum,
                           mpElement->mAnimHierInfo.PSH_Hierarchy,
                           mpElement->mAnimHierInfo.mPartCount,
                           mpElement->mModelHierInfo[mSkaterNum].PSH_Hierarchy,
                           mpElement->mModelHierInfo[mSkaterNum].mPartCount);
        Mem_Delete(pHierarchy);
        mPSHSpoolID = NotRequested;
    }

    if (!still_spooling()) mSkaterLoaded[mSkaterNum] = 1;
}

/**
 * Send for the files of the first skater that is not loaded, among the one on show and
 * the five nearest to it. When seven models are in memory, those of the skaters farther
 * away than the nearest seven are deleted first.
 *
 * By mistake, a skater built by the player never counts as loaded, though nothing is
 * sent for: the skaters behind him in the order wait until another one is on show.
 */
void SkaterDataCache::calculate_next_spool_item(Sint32 skaterNum)
{
    Sint32 order[SkaterStatsCount];
    char filename[32];

    Spooler::SpoolMgr->Reset();
    mPSXSpoolID = NotRequested;
    mPSHSpoolID = NotRequested;
    mBMPSpoolID = NotRequested;

    Spooler::OrderHelper(order, SkaterStatsCount, skaterNum);
    if (count_loaded() >= MaxLoadedModels)
    {
        for (Sint32 i = MaxLoadedModels; i < SkaterStatsCount; i++)
        {
            Sint32 oldSkater = order[i];
            SetSkaterData(oldSkater, 0);
            mSkaterLoaded[oldSkater] = 0;
        }
    }

    for (Sint32 i = 0; i < MaxLoadedModels - 1; i++)
    {
        if (i >= SkaterStatsCount) break;

        Sint32 nextSkater = order[i];
        if (!mSkaterLoaded[nextSkater])
        {
            if (!(Stats[nextSkater].Flags & SKATER_CUSTOM))
            {
                sprintf(filename, "%s.psh", GetPSXName(nextSkater, mAlternateCostume[nextSkater]));
                mPSHSpoolID = Spooler::SpoolMgr->AddFile(filename, 0, SMALLHEAP);
                sprintf(filename, "%s.psx", GetPSXName(nextSkater, mAlternateCostume[nextSkater]));
                mPSXSpoolID = Spooler::SpoolMgr->AddFile(filename, 1, BIGHEAP, SkaterSize);
            }
            mSkaterNum = nextSkater;
            if (!mBMPLoaded[nextSkater]) mBMPSpoolID = Spooler::SpoolMgr->AddFile(Stats[nextSkater].PortraitName, 0, SMALLHEAP);
            break;
        }
    }

    if (still_spooling()) Spooler::SpoolMgr->Spooool();
}

/**
 * Test whether files are on their way.
 */
bool SkaterDataCache::still_spooling()
{
    return mPSXSpoolID != NotRequested || mPSHSpoolID != NotRequested || mBMPSpoolID != NotRequested;
}

/**
 * Set the element that shows what is loaded.
 */
void SkaterDataCache::SetScreenElement(SkaterScreenElement *pScreen)
{
    mpElement = pScreen;
}

/**
 * Throw away the model of the skater on show, so that the one of the costume just
 * chosen is loaded.
 */
void SkaterDataCache::UpdateCostume()
{
    mAlternateCostume[FrontEnd2_SkaterManager.GetSkaterID()] = FrontEnd2_SkaterManager.GetCostumeID();
    SetSkaterData(FrontEnd2_SkaterManager.GetSkaterID(), 0);

    Spooler::SpoolMgr->Reset();
    mPSXSpoolID = NotRequested;
    mPSHSpoolID = NotRequested;
    mBMPSpoolID = NotRequested;
    mSkaterLoaded[FrontEnd2_SkaterManager.GetSkaterID()] = 0;
}

/**
 * Get cleared memory for a cache.
 */
void *SkaterDataCache::operator new(Uint32 size) throw()
{
    void *storage = Mem_New(size, SMALLHEAP, 1, 0);
    Uint32 *pClear = (Uint32 *)storage;
    for (Uint32 i = 0; i < (size + 3) / 4; i++)
        *pClear++ = 0;
    return storage;
}

/**
 * Give back the memory of a cache.
 */
void SkaterDataCache::operator delete(void *storage)
{
    Mem_Delete(storage);
}

/**
 * Build the window with a menu of the four skaters a career can hold.
 */
LoadCustomSkaterWindow::LoadCustomSkaterWindow(Sint32 x, Sint32 y) : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    mState = StateClosed;
    mpCareer = (SCareer *)Mem_New(sizeof(SCareer), SMALLHEAP, 1, 0);
    SaveCareer();

    mpProperties = new TextMenuProperties;
    mpProperties->TheFont = *FontManager::GetFont("s2tricks.fnt");
    mpProperties->TheFont.JustX = JUST_CENTER;
    mpProperties->TheFont.setRGB(128, 128, 128);
    mpProperties->TheFont.Scale = SmallTextScale;
    mpProperties->BigScale = SmallTextScale;
    mpProperties->NormalScale = SmallTextScale;

    mpTitleProperties = new TextMenuProperties;
    *mpTitleProperties = *mpProperties;
    mpTitleProperties->SelectedR = TitleRed;
    mpTitleProperties->SelectedG = TitleGreen;
    mpTitleProperties->SelectedB = TitleBlue;

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    mpMenu = new VerticalMenu2(0, 0, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);
    Sint32 numItems = 0;
    mpMenuItem[numItems] = new TitleMenuItem(ItemTitle, GameText.pChooseASkaterToLoad, *mpTitleProperties, true);
    mpMenu->addItem(mpMenuItem[numItems]);
    numItems++;
    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        mpMenuItem[numItems] = new TextMenuItem(i, "TEMP", *mpProperties);
        mpMenu->addItem(mpMenuItem[numItems]);
        numItems++;
    }
    mpMenuItem[numItems] = new TextMenuItem(ItemBack, GameText.pRosterBack, *mpProperties);
    mpMenu->addItem(mpMenuItem[numItems]);

    mpMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMenu->activate();
}

/**
 * Open the memory card screen for a career, and put the player's own away.
 */
void LoadCustomSkaterWindow::LoadCareer()
{
    Spooler::SpoolMgr->Pause();
    MMU_InitLoadCareerScreen(true, false, true);
    Spooler::SpoolMgr->Continue();
    SaveCareer();
    mState = StateLoading;
}

/**
 * Put the player's own career back and delete the menu.
 */
LoadCustomSkaterWindow::~LoadCustomSkaterWindow()
{
    RestoreCareer();
    Mem_Delete(mpCareer);
    delete mpLeftArrow;
    delete mpRightArrow;
    delete mpProperties;
    delete mpTitleProperties;
    delete mpMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
}

/**
 * Handle the memory card screen, then the menu of the skaters in the career that
 * was loaded.
 *
 * @return ResultChosen when the player took a skater, ResultBack to close the
 *         window, or ResultNone.
 */
Sint32 LoadCustomSkaterWindow::handlePress()
{
    switch (mState)
    {
    case StateClosed: break;
    case StateLoading:
    {
        Sint32 result = MMU_UpdateIngameScreen();
        if (result == MEMRESULT_DONE)
        {
            MMU_FreeIngameScreen(MEMRESULT_DONE);
            mState = StateChoosing;
        }
        else if (result == MEMRESULT_BACK)
        {
            MMU_FreeIngameScreen(MEMRESULT_BACK);
            RestoreCareer();
            mState = StateClosed;
            return ResultBack;
        }
        break;
    }

    case StateChoosing:
        mpMenu->processPress(Menu_GetPress(GActivePlayer, false));
        if (Pad[GActivePlayer].X.Triggered)
        {
            Pad[GActivePlayer].X.Triggered = 0;
            switch (mpMenu->getHighlighted())
            {
            case ItemBack:
            case ItemTitle: RestoreCareer(); return ResultBack;

            default:
                if (GCareer.CustomSkaterInfo[mpMenu->getHighlighted()].IsBuilt)
                {
                    SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                    SetGuest(mpMenu->getHighlighted());
                    return ResultChosen;
                }
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                break;
            }
        }
        else if (Pad[GActivePlayer].Triangle.Triggered)
        {
            Pad[GActivePlayer].Triangle.Triggered = 0;
            RestoreCareer();
            LoadCareer();
        }
        break;
    }
    return ResultNone;
}

/**
 * Draw the memory card screen or the menu, over the darkened screen.
 */
void LoadCustomSkaterWindow::draw(Sint32 x, Sint32 y)
{
    if (mHide) return;

    switch (mState)
    {
    case StateClosed: break;
    case StateLoading: MMU_DrawIngameScreen(); break;
    case StateChoosing: mpMenu->draw(); break;
    }
    ScreenElementList::draw(x, y);
    DrawTransparentBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 96, 96, 96);
}

/**
 * Write the names of the skaters in the menu.
 */
void LoadCustomSkaterWindow::update()
{
    char text[64];

    if (mHide) return;

    if (mState == StateChoosing)
    {
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpMenuItem[i] && !(mpMenuItem[i]->ID == ItemBack || mpMenuItem[i]->ID == ItemTitle))
            {
                if (GCareer.CustomSkaterInfo[mpMenuItem[i]->ID].IsBuilt)
                    sprintf(text, "%s", GCareer.CustomSkaterInfo[mpMenuItem[i]->ID].Name);
                else
                    sprintf(text, "<%s>", GameText.pEmptySkaterSlot);
                mpMenuItem[i]->setText(text);
            }
        }
        mpMenu->activate();
        mpMenu->update();
    }
    ScreenElementList::update();
}

/**
 * Put the player's own career away.
 */
void LoadCustomSkaterWindow::SaveCareer()
{
    Mem_Copy(mpCareer, &GCareer, sizeof(SCareer));
}

/**
 * Bring the player's own career back.
 */
void LoadCustomSkaterWindow::RestoreCareer()
{
    Mem_Copy(&GCareer, mpCareer, sizeof(SCareer));
}

/**
 * Take a skater from the career that was loaded, then bring the own one back.
 */
void LoadCustomSkaterWindow::SetGuest(Sint32 slot)
{
    FrontEnd2_SkaterManager.SetLoadBuffer(slot);
    RestoreCareer();
}

/**
 * Test whether the menu of the skaters is open.
 */
bool LoadCustomSkaterWindow::IsChoosing()
{
    return mState == StateChoosing;
}

// The rest of the module.
#include "FRONTTOOLS.cpp"
