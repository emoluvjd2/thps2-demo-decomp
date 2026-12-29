// PLAYERSELECT.cpp -- Player-select screen and its score, career, biography, skater, stats, and multiplayer elements.

#include "TYPES.h"
#include "globals.h"
#include "SCREENTOOLS.h"
#include "PRE.h"
#include "FRONTSCREENS.h"
#include "M3D.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "PSXREGION.h"
#include "PSXFILE.h"
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "SCAMERA.h"
#include "IMAGE.h"
#include "CSUPER.h"
#include "STATS.h"
#include "PLAYERSELECT_DATA.h"
#include "CBODY.h"
#include "PREMGR.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "MEM.h"
#include "PAD.h"
#include "PACK.h"
#include "STRLIB.h"
#include "UTILS.h"
#include "M3DINIT.h"
#include "MAIN.h"
#include "RFRONT.h"
#include <LIBGPU.H>
#include <STDIO.H>
#include <STRINGS.H>
#include "SPOOLER.h"
#include "PDOUBLEBUFFER.h"
#include "DB.h"
#include "FRONTEND2.h"
#include "CAREER.h"
#include "CREATE.h"
#include "SPOOL.h"
#include "PAL.h"
#include "M3DMATHS.h"
#include "FILEIO.h"
#include "ANGLE.h"
#include "DEFAULTANIMATIONS.h"

/** Part names from the hierarchy file of one model, and how many there are. */
struct hierarchyInfo {
    char *PSH_Hierarchy[MaxPartNames];
    Sint32 mPartCount;
};

/** Top-level player-select screen and its child panes. */
struct PlayerSelectScreen : ScreenElementList {
    /** What handlePress answers. */
    enum { ResultNone = 0, ResultDone = 1, ResultBack = 2 };
    /** Room for the elements that init builds. */
    enum { MAX_SCREEN_ELEMENT = 16 };

    /** Construct the player-select screen for one game mode. */
    PlayerSelectScreen(Sint32 gameMode);
    /** Release the player-select screen's owned resources. */
    ~PlayerSelectScreen();
    void init(Sint32 gameMode);
    void draw();
    void update();
    void refresh();
    Sint32 handlePress();

    Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
    Font mFont3;
    Sint32 mMulti;
    Sint32 mMaxPlayers;
    struct SkaterScreenElement *mpSkaterScreenElement;
    ScreenElement *mpCareerScreenElement;
    struct BioScreenElement *mpBioScreenElement;
    ScreenElement *mpMultiScreenElement;
};

/** Animated numeric score row. */
struct ScoreScreenElement : ScreenElementList {
    /** Largest score that has room. */
    enum { MaxShownScore = 9999999 };

    ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y);
    ~ScoreScreenElement();
    void draw(Sint32 x, Sint32 y);
    void setValue(Sint32 value);
    void update();

    Sint32 mTargetValue;
    Sint32 mValue;
    TextScreenElement *mpScoreElement;
    Font *mpFont;
};

#include "PROMPTSCREENELEMENT.h"
#include "CAREERSCREENELEMENT.h"

/** Scrollable biography pane for the selected skater. */
struct BioScreenElement : ScreenElementList {
    enum { BIO_MAX_TEXT = 16 };
    /** Window that the text moves in, and how the scroll bar moves beside it. */
    enum {
        BIO_TEXT_OFFSET_Y = 20,
        BIO_LINE_SIZE = 10,
        BIO_LAST_LINE_Y = 72,
        BIO_WINDOW_HEIGHT = 67,
        BIO_SCROLLWIDGET_OFFSET_Y = 16,
        BIO_SCROLLBAR_TRAVEL = 49
    };

    BioScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~BioScreenElement();
    void HandleDown();
    void HandleUp();
    void draw(Sint32 x, Sint32 y);
    void refresh();
    void update();

    Sint32 mSize;
    ScreenElement *mpBioText[BIO_MAX_TEXT];
    Sint32 mBioTextCount;
    Font *mpFont;
};

/** Model-and-animation presentation element for the active skater. */
struct SkaterScreenElement : ScreenElementList {
    SkaterScreenElement(Sint32 fullWindow, Font *pFont,
                        Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~SkaterScreenElement();
    void RotateSkater(Sint32 angle);
    void LoadAllIcons();
    void UpdateSpoolItems();
    void AddSpoolItems();
    void LoadAllSkaters();
    Uint32 *GetReducedPSXFile(char *modelFile);
    Sint32 GetReducedAnim(char *animFile);
    void refreshSkater();
    void update();
    void refresh();
    void draw(Sint32 x, Sint32 y);

    enum { LoadingLabelCount = 1 };

    /** Entries of mpIconSprite and mIconInfo. */
    enum {
        ICON_CUSTOM = 0,
        ICON_PRO = 1,
        ICON_STREET = 2,
        ICON_VERT = 3,
        ICON_ALLAROUND = 4,
        ICON_REGULAR = 5,
        ICON_GOOFY = 6,
        ICON_UNAVAILABLE = 7, // The notice for a skater who is not available.
        NUM_ICONS = 8
    };

    /** Angle by which a held L1 or R1 turns the skater in a frame. */
    enum { TurnStep = 30 };
    /** Angle by which the memory card turns in a frame. */
    enum { CardTurnStep = 60 };
    /** The arrows show for the first ARROW_ON_TIME of every ARROW_FLASH_TIME. */
    enum { ARROW_ON_TIME = 20, ARROW_FLASH_TIME = 40 };

    Sint32 mSkaterChanged;
    Sint32 mShowCard;
    CSuper *mpFrontEndSkater[SkaterStatsCount];
    Sint32 mFlash;
    ScreenElement *mpIcon[LoadingLabelCount];
    /** Model files, hierarchy files and portraits, each in roster order. */
    Sint32 mSpoolID[3 * SkaterStatsCount];
    Sprite2 *mpFaceSprite[SkaterStatsCount];
    Font *mpFont;
    Sint32 mFullWindow;
    ScreenElement *mpSkaterWindow;
    Sprite2 *mpIconSprite[NUM_ICONS];
    Sint32 mAnimRegion;
    Sint32 mModelRegionGeneric;
    Uint32 *mModelFile[SkaterStatsCount];
    Sint32 mVisibleSkater;
    Item mCardItem;
    Sint32 mCardRegion;
    hierarchyInfo mAnimHierInfo;
    hierarchyInfo mModelHierInfo[SkaterStatsCount];
    char *mpAnimHierData;
    char *mpModelHierData[SkaterStatsCount];
    Sint32 mSkaterLoaded[SkaterStatsCount];
};

/** Skills of the skater. */
struct StatsScreenElement : ScreenElementList {
    StatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~StatsScreenElement();
    void draw(Sint32 x, Sint32 y);
    void update();

    SpriteScreenElement *mpDots;
};

/** Multiplayer player-number prompt and selection state. */
struct MultiPlayerScreenElement : ScreenElementList {
    MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~MultiPlayerScreenElement();
    void ResetStartingLocation();
    void refresh();
    void update();

    Font *mpFont;
    Sint32 mFlash;
};

// Globals

/** The first skaters, the only ones whose files are on the disc. */
enum { SkatersOnDisc = 2 };

/** Projection bounds used by the front-end skater preview. */
static SViewport CreateViewport1 = {
    SCREENWIDTH, SCREENHEIGHT, 0, 0,
    DefaultHither, DefaultYon, FullViewTanHalf, 0,
    0, 0,
};

/** Standard and unavailable-skater lighting used by the preview models. */
static SLight Skater_CreateLight = {
    {{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}},
    0,
    {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}},
    0,
    {2176, 2176, 2176},
};
static SLight Skater_NotAvailableLight = {
    {{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}},
    0,
    {{320, 1472, 160}, {320, 1472, 160}, {320, 1472, 160}},
    0,
    {1088, 1088, 1088},
};

/** Skaters chosen so far in multiplayer, and whether the create-a-skater textures have spooled. */
Sint32 MultiPlayerListCount = 0;
Sint32 mCASTexturesSpooled = 0;
/** Viewport selected for the front-end skater preview. */
static SViewport *pViewport = &CreateViewport1;

// Prototypes
void SetClippingBox3(Sint32 x, Sint32 y, Sint32 w, Sint32 h);
char *Spool_LoadPSH2(char *pPSHBuffer, char *pPSHName, char **pHierarchyArray, Sint32 *pPartCount, Sint32 maxPartNames);
void Spool_StripAnimFile(char *pPSX);

// Functions

/**
 * Constructs the player-select screen as a full-screen element list and
 * builds its contents with init().
 *
 * @param gameMode  Front-end mode used to choose single- or multiplayer panes.
 */
PlayerSelectScreen::PlayerSelectScreen(Sint32 gameMode)
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    init(gameMode);
}

/**
 * Builds the player-select screen's fonts, prompts, information panes, and
 * skater preview for the selected game mode.
 *
 * The modes from the career to the single session are for one player: the
 * single session shows a full-window skater preview with no career pane, the
 * others a career pane.  Any other mode shows the multiplayer pane, for two
 * players in trick attack, graffiti and tag and for up to eight otherwise.
 *
 * @param gameMode  Front-end game mode used to select single/multiplayer panes.
 */
void PlayerSelectScreen::init(Sint32 gameMode)
{
    Spooler::SpoolMgr->Reset();
    mMulti = gameMode < GAME_CAREER || gameMode > GAME_SINGLE;
    if (PREMgr->inPRE("player.pre") == 0)
    {
        printf("loading pre file manually\n");
        PREMgr->loadPRE("player.pre");
    }

    mCASTexturesSpooled = 0;
    Create_InitSkaterFrontEnd();

    mFont1 = *FontManager::LoadFont("s2font2.fnt");
    mFont1.JustX = JUST_LEFT;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;

    mFont2 = *FontManager::LoadFont("s2font1.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.setRGB(128, 128, 128);
    mFont2.Shadow = false;
    mFont2.SpaceX = -1;
    mFont2.SpaceY = 0;
    mFont2.Scale = NormalTextScale;

    mFont3 = *FontManager::LoadFont("s2bio.fnt");
    mFont3.JustX = JUST_LEFT;
    mFont3.JustY = JUST_BASELINE;
    mFont3.setRGB(255, 255, 255);
    mFont3.Shadow = false;
    mFont3.SpaceX = 1;
    mFont3.SpaceY = 0;
    mFont3.Scale = NormalTextScale;
    mFont3.CharMap = Font::CHARMAP_LOWERCASE;

    mBackground = new Sprite2(
        "s2bgd1.bmp", 1, 64, 64);

    ScreenElement *item[MAX_SCREEN_ELEMENT];
    for (Sint32 i = 0; i < MAX_SCREEN_ELEMENT; ++i)
        item[i] = 0;

    item[0] = new PromptScreenElement(
        "s2prmpt4.bmp", "select",
        &mFont1, 54, PromptY, StartAtHome, HiddenPromptY);

    item[1] = new PromptScreenElement(
        "s2prmpt5.bmp", "scroll bio",
        &mFont1, 164, PromptY, StartAtHome, HiddenPromptY);

    item[2] = new PromptScreenElement(
        "s2prmpt1.bmp", "accept",
        &mFont1, 293, PromptY, StartAtHome, HiddenPromptY);

    item[3] = new PromptScreenElement(
        "s2prmpt2.bmp", "back",
        &mFont1, 395, PromptY, StartAtHome, HiddenPromptY);

    item[5] = new TextScreenElement("TEAM CHICKEN",
                &mFont2, 66, 35, StartAtHome, StartAtHome);

    item[6] = new StatsScreenElement(
        154, 45, StartAtHome, StartAtHome);

    mpMultiScreenElement = 0;
    mpBioScreenElement = 0;

    if (mMulti != 0)
    {
        mpMultiScreenElement = new MultiPlayerScreenElement(
            &mFont2, 270, 163, SCREENWIDTH, 163);

        if (gameMode == GAME_TRICK || gameMode == GAME_GRAFFITI ||
            gameMode == GAME_TAG)
        {
            mMaxPlayers = MaxSkatersInLevel;
        }
        else
        {
            mMaxPlayers = MAX_MULTIPLAYER;
        }
        item[7] = mpMultiScreenElement;
    }
    else if (gameMode != GAME_SINGLE)
    {
        mpCareerScreenElement = new CareerScreenElement(
            &mFont1, 244, 133, SCREENWIDTH, 133);
        item[7] = mpCareerScreenElement;
    }

    mpBioScreenElement = new BioScreenElement(
        &mFont3, 65, 127, -SCREENWIDTH, 127);
    item[8] = mpBioScreenElement;

    for (Sint32 i = 0; i < MAX_SCREEN_ELEMENT; ++i)
    {
        if (item[i])
            addItem(item[i]);
    }

    item[9] = new SkaterScreenElement(
        gameMode == GAME_SINGLE, &mFont1,
        340, 16, 340, -200);
    addItem(item[9]);
    mpSkaterScreenElement = (SkaterScreenElement *)item[9];

    Create_BeginSpooling();

    refresh();
    mpSkaterScreenElement->refreshSkater();
    PREMgr->unloadPRE("player.pre");
}

/**
 * Destroys the background, unloads the three fonts, frees the created
 * skater's front-end and build resources, unused textures and palettes, and
 * defragments memory, then destroys the fonts and element list.
 */
PlayerSelectScreen::~PlayerSelectScreen()
{
    delete mBackground;
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2bio.fnt");
    Create_FreeSkaterFrontEnd();
    Create_FreeSkater();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/**
 * Draw the player-select background and child screen elements.
 */
void PlayerSelectScreen::draw()
{
    ScreenElementList::draw(0, 0);
    mBackground->draw(0, 0, 1);
}

/**
 * Spools the created skater's textures until they are ready, then queues and
 * keeps collecting the skater element's spool loads, and updates the child
 * elements.
 */
void PlayerSelectScreen::update()
{
    if (mCASTexturesSpooled == 0)
    {
        mCASTexturesSpooled = Create_SpoolTextures();
        if (mCASTexturesSpooled != 0)
        {
            mpSkaterScreenElement->AddSpoolItems();
        }
    }
    else
    {
        mpSkaterScreenElement->UpdateSpoolItems();
    }

    ScreenElementList::update();
}

/**
 * Refresh the player-select child panes after a skater change.
 *
 * The name label shows "LOAD CHARACTER" while the memory-card entry is
 * selected, and otherwise the selected skater's name.
 */
void PlayerSelectScreen::refresh()
{
    if (mpSkaterScreenElement->mShowCard != 0)
    {
        ((TextScreenElement *)mpItem[4])
            ->setString("LOAD CHARACTER");
    }
    else
    {
        ((TextScreenElement *)mpItem[4])
            ->setString(Stats[SelectedSkater].Name);
    }

    if (mpCareerScreenElement != 0)
    {
        mpCareerScreenElement->refresh();
    }

    if (mpMultiScreenElement != 0)
    {
        mpMultiScreenElement->refresh();
    }

    mpBioScreenElement->refresh();

    mpSkaterScreenElement->refresh();
}

/**
 * Process controller input while the players choose their skaters.
 *
 * Up and down scroll the biography, L1 and R1 turn the skater, left and right
 * go through the skaters and the memory card behind the last one.  X takes the
 * skater, unless he is not available or his files are not on the disc; in a game
 * for one player the first skater takes the place of the created one.
 * Triangle goes back, in a multiplayer game to the player before.  Select ends
 * a multiplayer selection once two players have chosen.
 *
 * @return ResultDone when the selection is complete, ResultBack when it is
 *         canceled, or ResultNone while the screen remains active.
 */
Sint32 PlayerSelectScreen::handlePress()
{
    Sint32 SELECTED_CONTROLLER = 0;

    if (mMulti != 0 && MultiPlayerListCount > 0)
    {
        SELECTED_CONTROLLER = (mMaxPlayers == MaxSkatersInLevel);
    }

    if (Pad[SELECTED_CONTROLLER].Down.Pressed != 0)
    {
        mpBioScreenElement->HandleDown();
    }
    else if (Pad[SELECTED_CONTROLLER].Up.Pressed != 0)
    {
        mpBioScreenElement->HandleUp();
    }

    if (Pad[SELECTED_CONTROLLER].LeftOne.Pressed != 0)
    {
        mpSkaterScreenElement->RotateSkater(-SkaterScreenElement::TurnStep);
    }
    if (Pad[SELECTED_CONTROLLER].RightOne.Pressed != 0)
    {
        mpSkaterScreenElement->RotateSkater(SkaterScreenElement::TurnStep);
    }

    if (Pad[SELECTED_CONTROLLER].Left.Triggered != 0)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        Pad[SELECTED_CONTROLLER].Left.Triggered = 0;

        if (mpSkaterScreenElement->mShowCard != 0)
        {
            mpSkaterScreenElement->mShowCard = 0;
        }
        else
        {
            --SelectedSkater;
            if (SelectedSkater < 0)
            {
                SelectedSkater = CreatedSkater;
                mpSkaterScreenElement->mShowCard = 1;
            }
        }
        refresh();
    }
    else if (Pad[SELECTED_CONTROLLER].Right.Triggered != 0)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        Pad[SELECTED_CONTROLLER].Right.Triggered = 0;

        if (SelectedSkater == CreatedSkater &&
            mpSkaterScreenElement->mShowCard == 0)
        {
            mpSkaterScreenElement->mShowCard = 1;
        }
        else
        {
            ++SelectedSkater;
            if (SelectedSkater >= SkaterStatsCount)
            {
                SelectedSkater = 0;
                mpSkaterScreenElement->mShowCard = 0;
            }
        }
        refresh();
    }
    else if (mpSkaterScreenElement->mSkaterChanged != 0)
    {
        --mpSkaterScreenElement->mSkaterChanged;
        if (mpSkaterScreenElement->mSkaterChanged == 0)
        {
            mpSkaterScreenElement->refreshSkater();
        }
    }

    if (mMulti != 0)
    {
        if (MultiPlayerListCount >= mMaxPlayers)
        {
            SelectedSkater = MultiPlayerList[0];
            SelectedSkater2 = MultiPlayerList[1];
            return ResultDone;
        }

        if (Pad[SELECTED_CONTROLLER].X.Triggered != 0)
        {
            Pad[SELECTED_CONTROLLER].X.Triggered = 0;

            if (Stats[SelectedSkater].Available == 0)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ResultNone;
            }
            if (SelectedSkater >= SkatersOnDisc && SelectedSkater != CreatedSkater)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ResultNone;
            }
            if (mpSkaterScreenElement->mShowCard != 0)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ResultNone;
            }

            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            MultiPlayerList[MultiPlayerListCount] = SelectedSkater;
            ++MultiPlayerListCount;
            SelectedSkater = 0;
            ((MultiPlayerScreenElement *)mpMultiScreenElement)->ResetStartingLocation();
            refresh();
        }

        if (Pad[SELECTED_CONTROLLER].Triangle.Triggered != 0)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Pad[SELECTED_CONTROLLER].Triangle.Triggered = 0;

            if (--MultiPlayerListCount < 0)
            {
                if (SelectedSkater >= SkatersOnDisc)
                {
                    SelectedSkater = 0;
                }
                return ResultBack;
            }

            SelectedSkater = MultiPlayerList[MultiPlayerListCount];
            ((MultiPlayerScreenElement *)mpMultiScreenElement)->ResetStartingLocation();
            refresh();
        }

        if (Pad[SELECTED_CONTROLLER].Select.Triggered != 0)
        {
            Pad[SELECTED_CONTROLLER].Select.Triggered = 0;
            if (MultiPlayerListCount > 1)
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                if (SelectedSkater >= SkatersOnDisc)
                {
                    SelectedSkater = 0;
                }
                return ResultDone;
            }
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        }
    }
    else
    {
        if (Pad[0].X.Triggered != 0)
        {
            Pad[0].X.Triggered = 0;

            if (Stats[SelectedSkater].Available == 0)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ResultNone;
            }
            if (SelectedSkater >= SkatersOnDisc && SelectedSkater != CreatedSkater)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ResultNone;
            }
            if (mpSkaterScreenElement->mShowCard != 0)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ResultNone;
            }

            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            if (SelectedSkater >= SkatersOnDisc)
            {
                SelectedSkater = 0;
            }
            return ResultDone;
        }

        if (Pad[0].Triangle.Triggered != 0)
        {
            Pad[0].Triangle.Triggered = 0;
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            if (SelectedSkater >= SkatersOnDisc)
            {
                SelectedSkater = 0;
            }
            return ResultBack;
        }
    }

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    return ResultNone;
}

/**
 * Run the interactive player-select front-end.
 *
 * @param gameMode  Front-end mode used to choose single- or multiplayer panes.
 * @return MENU_BACK when selection is canceled; otherwise 0.
 */
Sint32 PlayerSelect_Main(Sint32 gameMode)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    PlayerSelectScreen *pPlayerSelectScreen =
        new PlayerSelectScreen(gameMode);

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 press;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        press = pPlayerSelectScreen->handlePress();
        if (press == PlayerSelectScreen::ResultDone || press == PlayerSelectScreen::ResultBack)
            break;

        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();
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

    Spooler::SpoolMgr->Reset();
    Db_SkyColor = oldSkyColor;
    delete pPlayerSelectScreen;

    if (press == PlayerSelectScreen::ResultBack)
        return MENU_BACK;
    return 0;
}

/**
 * Build a prompt row from a sprite and text label.
 *
 * The label's home X is set PROMPT_SPACING past the sprite and its home Y is
 * offset by 6.
 *
 * @param pFileName  Prompt sprite bitmap name.
 * @param pString    Prompt label text.
 * @param pFont      Font for the label.
 * @param homeX      Screen X the row moves toward and rests at.
 * @param homeY      Screen Y the row moves toward and rests at.
 * @param screenX    Starting screen X, or StartAtHome.
 * @param screenY    Starting screen Y, or StartAtHome.
 */
PromptScreenElement::PromptScreenElement(char *pFileName, char *pString, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[2];

    item[0] = new SpriteScreenElement(pFileName, 0, 0, StartAtHome, StartAtHome, JUST_CENTER, JUST_TOP);
    addItem(item[0]);

    item[1] = new TextScreenElement(pString, pFont, 0, 0, StartAtHome, StartAtHome);
    addItem(item[1]);

    item[1]->mHomeX = item[0]->mHomeX + item[0]->width() + PROMPT_SPACING;
    item[1]->mHomeY += 6;
    item[1]->SnapToHomeX();
}

/** Delete the prompt with its picture and text. */
PromptScreenElement::~PromptScreenElement()
{

}

/**
 * Returns the width of the whole prompt row: sprite, PROMPT_SPACING, and label.
 *
 * @return Text width plus sprite width plus PROMPT_SPACING.
 */
Sint32 PromptScreenElement::width()
{
    TextScreenElement *pTextElement = (TextScreenElement *)mpItem[1];
    SpriteScreenElement *pSpriteElement = (SpriteScreenElement *)mpItem[0];
    return pTextElement->width() + pSpriteElement->width() + PROMPT_SPACING;
}

/**
 * Build an animated numeric score row.
 *
 * The row starts by showing $0 and moves toward the target in update().
 *
 * @param value  Target score.
 * @param pFont  Font for the score text.
 * @param x      Home X of the row within its parent.
 * @param y      Home Y of the row within its parent.
 */
ScoreScreenElement::ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y)
    : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    char newString[32];
    ScreenElement *item[1];

    mValue = 0;
    mTargetValue = value;
    mpFont = pFont;
    sprintf(newString, "$%7d", 0);

    item[0] = new TextScreenElement(newString, pFont, 0, 0, StartAtHome, StartAtHome);
    addItem(item[0]);
    mpScoreElement = (TextScreenElement *)item[0];
}

/** Destroy the amount and its text. */
ScoreScreenElement::~ScoreScreenElement()
{

}

/**
 * Set the target score, clamped to MaxShownScore.
 *
 * @param value  New target score.
 */
void ScoreScreenElement::setValue(Sint32 value)
{
    if (value > MaxShownScore)
    {
        value = MaxShownScore;
    }
    mTargetValue = value;
}

/**
 * Draw the amount with digits of one width.
 *
 * @param x Horizontal offset added to the row's screen position.
 * @param y Vertical offset added to the row's screen position.
 */
void ScoreScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 oldFixedWidth = mpFont->FixedWidth;
    mpFont->FixedWidth = 1;
    ScreenElementList::draw(x, y);
    mpFont->FixedWidth = oldFixedWidth;
}

/**
 * Moves the displayed score halfway to the target each frame, snapping to it
 * when within one, and shows it as a dollar amount.
 */
void ScoreScreenElement::update()
{
    Sint32 diff = mTargetValue - mValue;
    mValue += diff >> 1;
    if (diff >= -1 && diff <= 1)
    {
        mValue = mTargetValue;
    }

    char newString[32];
    sprintf(newString, "$%7d", mValue);

    mpScoreElement->setString(newString);
    ScreenElement::update();
}

/**
 * Build the career summary UI: two score readouts, the backing sprite and
 * three medal icons, then refresh values and medal reveal delays from the
 * selected skater's career progress.
 *
 * @param pFont    Font for the two score readouts.
 * @param homeX    Screen X the pane moves toward and rests at.
 * @param homeY    Screen Y the pane moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 */
CareerScreenElement::CareerScreenElement(
    Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[3];

    item[0] = new ScoreScreenElement(50000, pFont, 170, 12);
    item[1] = new ScoreScreenElement(20, pFont, 170, 26);
    item[2] = new SpriteScreenElement("s2win4.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    for (Sint32 i = 0; i < 3; i++)
    {
        addItem(item[i]);
    }

    mpMedalIcons[0] = new SpriteScreenElement("s2medal1.bmp", 46, 46, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[1] = new SpriteScreenElement("s2medal2.bmp", 46, 46, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[2] = new SpriteScreenElement("s2medal3.bmp", 46, 46, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);

    refresh();
}

/** Destroy the medals and the list. */
CareerScreenElement::~CareerScreenElement()
{
    delete mpMedalIcons[0];
    delete mpMedalIcons[1];
    delete mpMedalIcons[2];
}

/**
 * Draw the career totals and earned medals.
 *
 * Each medal slot counts down its reveal delay before its icon
 * appears.  The icons are laid out in groups of three.
 *
 * @param x  Horizontal offset added to the pane's screen position.
 * @param y  Vertical offset added to the pane's screen position.
 */
void CareerScreenElement::draw(Sint32 x, Sint32 y)
{
    for (Sint32 i = 0; i < CareerMedalSlotCount; i++)
    {
        if (mDelay[i] > 0)
        {
            mDelay[i]--;
        }
        else
        {
            Sint32 space = (i / 3) * 7;
            switch (GCareer.CharacterProgress[SelectedSkater].Medals[i])
            {
                case MEDAL_BRONZE:
                    mpMedalIcons[2]->draw(mScreenX + x + space + i * 20, mScreenY + y);
                    break;
                case MEDAL_SILVER:
                    mpMedalIcons[1]->draw(mScreenX + x + space + i * 20, mScreenY + y);
                    break;
                case MEDAL_GOLD:
                    mpMedalIcons[0]->draw(mScreenX + x + space + i * 20, mScreenY + y);
                    break;
            }
        }
    }
    for (Sint32 i = 0; i < mCount; i++)
    {
        mpItem[i]->draw(mScreenX + x, mScreenY + y);
    }
}

/**
 * Updates the pane's child elements.
 */
void CareerScreenElement::update()
{
    ScreenElementList::update();
}

/**
 * Refresh the selected skater's career totals and medal reveal delays.
 *
 * The readouts take the skater's career earnings and cash.  Each medal the
 * skater has won is revealed MedalDelay frames after the one before.
 */
void CareerScreenElement::refresh()
{
    ((ScoreScreenElement *)mpItem[0])->setValue(
        GCareer.CharacterProgress[SelectedSkater].CareerEarnings);
    ((ScoreScreenElement *)mpItem[1])->setValue(
        GCareer.CharacterProgress[SelectedSkater].Cash);

    Sint32 delay = 0;
    for (Sint32 i = 0; i < CareerMedalSlotCount; i++)
    {
        if (GCareer.CharacterProgress[SelectedSkater].Medals[i] != MEDAL_NONE)
        {
            mDelay[i] = delay;
            delay += MedalDelay;
        }
        else
        {
            mDelay[i] = 0;
        }
    }
}

/**
 * Build the selected skater's scrollable biography pane: the scroll-bar and
 * window sprites, then the biography text lines.
 *
 * @param pFont    Font for the biography text.
 * @param homeX    Screen X the pane moves toward and rests at.
 * @param homeY    Screen Y the pane moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 */
BioScreenElement::BioScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mpFont = pFont;
    addItem(new SpriteScreenElement("s2scroll.bmp", 2, BIO_SCROLLWIDGET_OFFSET_Y, StartAtHome, StartAtHome,
                                    JUST_LEFT, JUST_TOP));
    addItem(new SpriteScreenElement("s2win3.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));

    mSize = 0;
    mBioTextCount = 0;
    for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
    {
        mpBioText[i] = 0;
    }

    refresh();
}

/** Delete the lines of the biography. */
BioScreenElement::~BioScreenElement()
{
    for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
    {
        delete mpBioText[i];
        mpBioText[i] = 0;
    }
}

/**
 * Draws the biography text lines and the pane's child elements, setting a
 * clipping box before each.
 *
 * @param x  Horizontal offset added to the pane's screen position.
 * @param y  Vertical offset added to the pane's screen position.
 */
void BioScreenElement::draw(Sint32 x, Sint32 y)
{
    SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT);
    for (Sint32 i = 0; i < mBioTextCount; i++)
    {
        mpBioText[i]->draw(mScreenX + x, mScreenY + y);
    }

    SetClippingBox2(mScreenX + 23, mScreenY + 10, 165, BIO_WINDOW_HEIGHT);
    ScreenElementList::draw(x, y);
}

/**
 * Positions the scroll-bar sprite from the text's scroll offset, updates
 * each biography line, then updates the child elements.
 */
void BioScreenElement::update()
{
    mpItem[0]->mHomeY = (BIO_TEXT_OFFSET_Y - mpBioText[0]->mHomeY) * BIO_SCROLLBAR_TRAVEL / (mSize + 5) +
        BIO_SCROLLWIDGET_OFFSET_Y;
    for (Sint32 i = 0; i < mBioTextCount; i++)
    {
        mpBioText[i]->update();
    }

    ScreenElementList::update();
}

/**
 * Rebuild the selected skater's biography text, and show the scroll bar only
 * when the text is too tall for the pane.
 *
 * Each non-empty biography line becomes a text element; lines are BIO_LINE_SIZE
 * apart, and empty lines still take up their space.
 */
void BioScreenElement::refresh()
{
    for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
    {
        delete mpBioText[i];
        mpBioText[i] = 0;
    }

    char **foo = Stats[SelectedSkater].BioText;
    Sint32 currY = BIO_TEXT_OFFSET_Y;
    mBioTextCount = 0;
    while (*foo != 0)
    {
        if (**foo != '\0')
        {
            ScreenElement *item = new TextScreenElement(*foo, mpFont, 23, currY, StartAtHome, StartAtHome);
            mpBioText[mBioTextCount++] = item;
        }
        foo++;
        currY += BIO_LINE_SIZE;
    }

    mSize = currY - (BIO_TEXT_OFFSET_Y + BIO_WINDOW_HEIGHT);
    if (mSize > 0)
    {
        mpItem[0]->mHide = 0;
    }
    else
    {
        mpItem[0]->mHide = 1;
    }
}

/** Move the biography up a pixel until its last line is in the window. */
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

/** Move the biography down a pixel until it starts at the top. */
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
 * Build the skater-select preview UI and seed its skater/model state.
 *
 * Creates the selector arrows (and, in the windowed layout, the preview
 * window), loads all skaters and the memory-card model, sets up the preview
 * camera, loads the first skater's model into the shared model region, sets
 * up the loading label and icon slots, and creates the portrait
 * sprites.
 *
 * @param fullWindow  Nonzero to use the full-window preview layout.
 * @param pFont       Font for the loading label.
 * @param homeX       Screen X the element moves toward and rests at.
 * @param homeY       Screen Y the element moves toward and rests at.
 * @param screenX     Starting screen X, or StartAtHome.
 * @param screenY     Starting screen Y, or StartAtHome.
 */
SkaterScreenElement::SkaterScreenElement(
    Sint32 fullWindow, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[4];

    mpFont = pFont;
    mFullWindow = fullWindow;
    if (fullWindow == 0)
    {
        item[0] = new SpriteScreenElement("s2arrow1.bmp",
            -68, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(item[0]);
        item[1] = new SpriteScreenElement("s2arrow2.bmp",
            150, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(item[1]);
    }
    else
    {
        item[0] = new SpriteScreenElement("s2arrow1.bmp",
            -68, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(item[0]);
        item[1] = new SpriteScreenElement("s2arrow2.bmp",
            80, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(item[1]);
    }
    mpSkaterWindow = 0;
    if (mFullWindow == 0)
    {
        item[3] = new SpriteScreenElement("s2win1.bmp",
            0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(item[3]);
        item[3]->mDrawFirst = 1;
        mpSkaterWindow = item[3];
    }

    mFlash = 0;
    mpAnimHierData = 0;
    mAnimHierInfo.mPartCount = 0;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        mpModelHierData[i] = 0;
        mModelHierInfo[i].mPartCount = 0;
        mSkaterLoaded[i] = 0;
    }

    LoadAllSkaters();
    mCardRegion = Spool_PSX("mem_card", FILE_PSX, 0, BIGHEAP);
    Spool_Sync();
    mShowCard = 0;

    Item *pItemList = &mCardItem;
    pItemList->Flags = 0;
    pItemList->Inquiry = 0;
    if (mFullWindow != 0)
    {
        pItemList->Position.vx = 115 * ONE;
        pItemList->Position.vy = -44 * ONE;
        pItemList->Position.vz = 36 * ONE;
    }
    else
    {
        pItemList->Position.vx = 232 * ONE;
        pItemList->Position.vy = -74 * ONE;
        pItemList->Position.vz = 168 * ONE;
    }
    pItemList->Angles.vx = 0;
    pItemList->Angles.vy = 0;
    pItemList->Angles.vz = 0;
    pItemList->Frame = 0;
    pItemList->TintIndex = 0;
    pItemList->Anim = 0;
    pItemList->Model = 0;
    pItemList->Region = mCardRegion;
    pItemList->RGB = 0xFF00;
    pItemList->NextItem = 0;

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = 0;
    MikeCamera[0].Position.vz = -300;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    PSXRegion[mModelRegionGeneric].pPSX =
        (Uint32 *)Mem_New(Mem_GetBlockSize(mModelFile[0]), SMALLHEAP, 1);
    Mem_Copy(PSXRegion[mModelRegionGeneric].pPSX,
             mModelFile[0],
             Mem_GetBlockSize(mModelFile[0]));
    ProcessNewPSX(mModelRegionGeneric);
    mSkaterLoaded[0] = 1;
    LoadAllIcons();

    Uint8 *bmpBuf = (Uint8 *)Mem_New(FileIO_Open("s2win2.bmp"), SMALLHEAP, 1);
    FileIO_Load(bmpBuf);
    FileIO_Sync();
    for (Sint32 i = 0; i < SkaterStatsCount; ++i)
        mpFaceSprite[i] = new Sprite2(bmpBuf, 1, 0, 0);
    Mem_Delete(bmpBuf);
}

/**
 * Release skater-select preview UI assets, clear the PSX regions used by
 * loaded skater and card data, and destroy the front-end skaters with their
 * model files and hierarchy data.
 */
SkaterScreenElement::~SkaterScreenElement()
{
    for (Sint32 i = 0; i < LoadingLabelCount; ++i)
        delete mpIcon[i];
    for (Sint32 i = 0; i < NUM_ICONS; ++i)
        delete mpIconSprite[i];
    for (Sint32 i = 0; i < SkaterStatsCount; ++i)
        delete mpFaceSprite[i];

    ClearRegion(mModelRegionGeneric, 1, 0);
    PSXRegion[mModelRegionGeneric].Filename[0] = 0;
    Mem_Delete(mpAnimHierData);

    for (Sint32 i = 0; i < SkaterStatsCount; ++i)
    {
        delete mpFrontEndSkater[i];
        if (mModelFile[i])
            Mem_Delete(mModelFile[i]);
        if (mpModelHierData[i])
            Mem_Delete(mpModelHierData[i]);
    }

    ClearRegion(mAnimRegion, 1, 0);
    PSXRegion[mAnimRegion].Filename[0] = 0;
    ClearRegion(mCardRegion, 1, 0);
    PSXRegion[mCardRegion].Filename[0] = 0;
}

/**
 * Add a yaw delta to the visible skater.
 *
 * @param angle  Signed yaw delta applied to the visible skater.
 */
void SkaterScreenElement::RotateSkater(Sint32 angle)
{
    mpFrontEndSkater[mVisibleSkater]->mAngles.vy += angle;
}

/**
 * Skater-select icons: bitmap, position, full-window offset, hidden flag and
 * spool ID.  See SkaterScreenElement::refresh() for which icons show when; the
 * last is the notice for a skater who is not available.
 */
ICON_INFO mIconInfo[SkaterScreenElement::NUM_ICONS] = {
    {"s2icon1.bmp", -63, 14, 154, 62, 1, 0},
    {"s2icon2.bmp", -60, 14, 154, 62, 1, 0},
    {"s2icon3.bmp", -48, 79, 154, 62, 1, 0},
    {"s2icon4.bmp", -34, 76, 154, 62, 1, 0},
    {"s2icon4.bmp", -34, 76, 154, 62, 1, 0},
    {"s2icon5.bmp", -52, 100, 154, 62, 1, 0},
    {"s2icon6.bmp", -44, 100, 154, 62, 1, 0},
    {"s2nademo.bmp", 36, 34, -53, 15, 1, 0},
};

/** Selected skaters for the current multiplayer setup. */
Sint32 MultiPlayerList[MAX_MULTIPLAYER] = {0};

/**
 * Build the loading label, clear the icon sprites, and hide every icon.
 */
void SkaterScreenElement::LoadAllIcons()
{
    if (mFullWindow)
        mpIcon[0] = new TextScreenElement("Loading...", mpFont, -15, 56, StartAtHome, StartAtHome);
    else
        mpIcon[0] = new TextScreenElement("Loading...", mpFont, 36, 56, StartAtHome, StartAtHome);

    for (Sint32 i = 0; i < NUM_ICONS; ++i)
    {
        mpIconSprite[i] = 0;
        mIconInfo[i].mHide = 1;
    }
}

/**
 * Emit a draw-area primitive for the preview viewport and link it into the OT.
 *
 * @param x  Screen X of the draw area's left edge.
 * @param y  Screen Y of the draw area's top edge, relative to the current
 *           buffer's top.
 * @param w  Width of the draw area in pixels.
 * @param h  Height of the draw area in pixels.
 */
void SetClippingBox3(Sint32 x, Sint32 y, Sint32 w, Sint32 h)
{
    RECT r;
    DR_AREA *pClip = (DR_AREA *)pPoly;
    r.x = x;
    r.y = pDoubleBuffer->Top + y;
    r.w = w;
    r.h = h;
    SetDrawArea(pClip, &r);
    addPrim(&pDoubleBuffer->OrderingTable[OTSIZE - 1], pClip);
    pPoly = (Uint32 *)(pClip + 1);
}

/**
 * Draw the active skater, selector icons, and portrait.
 *
 * @param x  Parent-provided horizontal draw offset.
 * @param y  Parent-provided vertical draw offset.
 */
void SkaterScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 DrawThisSkater;
    Sint32 fullWindowFaceOffsetX;
    Sint32 fullWindowFaceOffsetY;

    if (mSkaterChanged != 0)
    {
        DrawThisSkater = mVisibleSkater;
    }
    else
    {
        DrawThisSkater = SelectedSkater;
    }

    if (mSkaterLoaded[DrawThisSkater] != 0)
    {
        if (mCASTexturesSpooled != 0 || mVisibleSkater != CreatedSkater ||
            mShowCard != 0)
        {
            M3d_RenderSetup(
                MikeCamera, pViewport,
                pDoubleBuffer->OrderingTable);

            if (Stats[mVisibleSkater].Available != 0 ||
                mVisibleSkater == CreatedSkater)
            {
                // Nothing is drawn while the choice goes from the created skater to
                // the first one.
                if (mVisibleSkater != CreatedSkater || SelectedSkater != 0)
                {
                    if (mShowCard != 0)
                    {
                        M3d_Render(&mCardItem);
                    }
                    else
                    {
                        M3d_BuildTransform(mpFrontEndSkater[DrawThisSkater]);

                        Sint32 t1 = M3d_OTPushback;
                        Sint32 t2 = M3d_OTPushback2;
                        M3d_OTPushback = -32;
                        M3d_OTPushback2 = 32;
                        M3d_Render(mpFrontEndSkater[DrawThisSkater]);
                        M3d_OTPushback = t1;
                        M3d_OTPushback2 = t2;

                        if (mFullWindow == 0)
                        {
                            SetClippingBox3(
                                mScreenX + x + mpSkaterWindow->GetScreenX() + 6,
                                mScreenY + y + mpSkaterWindow->GetScreenY() + 15,
                                131, 112);
                        }
                    }
                }
            }
            M3d_RenderCleanup();
        }
    }

    for (Sint32 i = 0; i < LoadingLabelCount; ++i)
    {
        mpIcon[i]->draw(mScreenX + x, mScreenY + y);
    }

    fullWindowFaceOffsetX = 0;
    fullWindowFaceOffsetY = 0;
    if (mFullWindow != 0)
    {
        fullWindowFaceOffsetX = 132;
        fullWindowFaceOffsetY = 62;
    }

    for (Sint32 i = 0; i < NUM_ICONS; ++i)
    {
        if (mpIconSprite[i] != 0 && mIconInfo[i].mHide == 0)
        {
            if (mFullWindow == 0)
            {
                mpIconSprite[i]->draw(
                    mScreenX + x + mIconInfo[i].x,
                    mScreenY + y + mIconInfo[i].y,
                    0);
            }
            else
            {
                mpIconSprite[i]->draw(
                    mScreenX + x + mIconInfo[i].x + mIconInfo[i].fullOffsetX,
                    mScreenY + y + mIconInfo[i].y + mIconInfo[i].fullOffsetY,
                    0);
            }
        }
    }

    mpFaceSprite[SelectedSkater]->draw(
        mScreenX + x - 38 + fullWindowFaceOffsetX,
        mScreenY + y + 32 + fullWindowFaceOffsetY,
        0);

    ScreenElementList::draw(x, y);
}

/**
 * Parse the part names of an already-loaded PSH buffer.
 *
 * Null-terminates the heap block (using Mem_GetBlockSize) and lower-cases it.
 * For each occurrence of "<pPSHName>part_", stores a pointer to the part name,
 * which starts with the next '_' and is terminated in place at the next
 * whitespace; the rest of that line is skipped.
 *
 * @param pPSHBuffer       PSH text in a heap block; modified in place.
 * @param pPSHName         Base name used to build the part-name prefix.
 * @param pHierarchyArray  Receives pointers to the part names.
 * @param pPartCount       Receives the number of parts found.
 * @param maxPartNames     Capacity of pHierarchyArray (not checked).
 * @return The modified input buffer containing the extracted names.
 */
char *Spool_LoadPSH2(char *pPSHBuffer, char *pPSHName, char **pHierarchyArray, Sint32 *pPartCount, Sint32 maxPartNames)
{
    char filename[16];
    char prefixString[16];

    sprintf(filename, "%s.psh", pPSHName);
    sprintf(prefixString, "%spart_", pPSHName);
    LowerCase(prefixString);

    pPSHBuffer[Mem_GetBlockSize(pPSHBuffer) - 1] = '\0';
    LowerCase(pPSHBuffer);

    *pPartCount = 0;
    Sint32 prefixStringLength = strlen(prefixString);
    char *p = pPSHBuffer;
    while (*p != '\0')
    {
        p = strstr(p, prefixString);
        if (p == 0)
            break;
        p += prefixStringLength;

        while (*p != '_')
            p++;
        pHierarchyArray[*pPartCount] = p;

        while (!WhiteSpace(p))
            p++;
        *p++ = '\0';

        // Go on to the end of the line.
        while (*p != '\n')
            p++;

        (*pPartCount)++;
    }
    return pPSHBuffer;
}

/**
 * Consume completed skater-select spool entries and install their sprite,
 * model, hierarchy, and portrait data.
 *
 * Only the first two skaters keep their own model and hierarchy; files loaded
 * for the others are discarded.  When the selected skater's hierarchy arrives,
 * the preview is rebuilt.
 */
void SkaterScreenElement::UpdateSpoolItems()
{
    Spooler::SpoolMgr->Update();

    for (Sint32 i = 0; i < NUM_ICONS; ++i)
    {
        if (Spooler::SpoolMgr->IsFileLoaded(mIconInfo[i].mSpoolID))
        {
            Uint8 *theData = (Uint8 *)Spooler::SpoolMgr->GetFile(mIconInfo[i].mSpoolID);
            mpIconSprite[i] = new Sprite2(theData, 1, 0, 0);
            Mem_Delete(theData);
        }
    }

    for (Sint32 i = 0; i < SkaterStatsCount; ++i)
    {
        if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i + 2 * SkaterStatsCount]))
        {
            Uint8 *theData =
                (Uint8 *)Spooler::SpoolMgr->GetFile(mSpoolID[i + 2 * SkaterStatsCount]);
            mpFaceSprite[i]->setData(theData);
            Mem_Delete(theData);
            mpFaceSprite[i]->unpack();
            mpFaceSprite[i]->pack();
        }

        if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
        {
            Uint32 *theData = (Uint32 *)Spooler::SpoolMgr->GetFile(mSpoolID[i]);
            if (mModelFile[i] != 0)
            {
                Mem_Delete(mModelFile[i]);
                mModelFile[i] = 0;
            }
            if (i < SkatersOnDisc)
            {
                Spool_StripAnimFile((char *)theData);
                mModelFile[i] = theData;
            }
            else
            {
                Mem_Delete(theData);
            }
        }

        if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i + SkaterStatsCount]))
        {
            char *theData =
                (char *)Spooler::SpoolMgr->GetFile(mSpoolID[i + SkaterStatsCount]);
            if (mSkaterLoaded[i] == 0 && i < SkatersOnDisc && i != CreatedSkater)
            {
                mpModelHierData[i] = Spool_LoadPSH2(
                    theData,
                    Stats[i].PSXName,
                    mModelHierInfo[i].PSH_Hierarchy,
                    &mModelHierInfo[i].mPartCount,
                    MaxPartNames);
                mpFrontEndSkater[i]->CalculateAnimOrder(
                    mAnimHierInfo.PSH_Hierarchy,
                    mAnimHierInfo.mPartCount,
                    mModelHierInfo[i].PSH_Hierarchy,
                    mModelHierInfo[i].mPartCount);
                if (i == SelectedSkater)
                {
                    mSkaterChanged = 1;
                    refreshSkater();
                }
            }
            else
            {
                Mem_Delete(theData);
            }
            mSkaterLoaded[i] = 1;
        }
    }
}

/**
 * Flashes the selector arrows, shows the loading label until the visible
 * skater can be drawn, updates the child elements and all front-end
 * skaters, and spins the memory-card model.
 */
void SkaterScreenElement::update()
{
    ++mFlash;
    mpItem[0]->mHide = mFlash > ARROW_ON_TIME;
    mpItem[1]->mHide = mFlash > ARROW_ON_TIME;

    // Keep the loading label visible until the preview can be drawn.
    if (!mSkaterLoaded[mVisibleSkater] ||
        (!mCASTexturesSpooled && mVisibleSkater == CreatedSkater && !mShowCard))
        mpIcon[0]->mHide = 0;
    else
        mpIcon[0]->mHide = 1;

    if (mFlash >= ARROW_FLASH_TIME)
        mFlash = 0;

    for (Sint32 i = 0; i < LoadingLabelCount; ++i)
        mpIcon[i]->update();

    ScreenElementList::update();

    for (Sint32 i = 0; i < SkaterStatsCount; ++i)
        mpFrontEndSkater[i]->InterleaveAI();

    // Wrap the memory-card spin at one full turn.
    mCardItem.Angles.vy = (mCardItem.Angles.vy + CardTurnStep) & AngleMask;
}

/**
 * Marks the preview as changed and sets each icon's hidden flag from the
 * selected skater.
 *
 * One icon tells the created skater from the others, one his style and one his
 * stance; the icon for an all-round style stays hidden.  The last icon shows for an
 * unavailable skater or while the memory-card entry is shown.
 */
void SkaterScreenElement::refresh()
{
    mSkaterChanged = 1;
    mIconInfo[ICON_ALLAROUND].mHide = 1;
    mIconInfo[ICON_CUSTOM].mHide = SelectedSkater != CreatedSkater;
    mIconInfo[ICON_PRO].mHide = !mIconInfo[ICON_CUSTOM].mHide;
    mIconInfo[ICON_STREET].mHide = Stats[SelectedSkater].Ability[SkaterStyleSlot] != STYLE_STREET;
    mIconInfo[ICON_VERT].mHide = Stats[SelectedSkater].Ability[SkaterStyleSlot] != STYLE_VERT;
    mIconInfo[ICON_REGULAR].mHide = Stats[SelectedSkater].Ability[SkaterStanceSlot] != StanceRegular;
    mIconInfo[ICON_GOOFY].mHide = Stats[SelectedSkater].Ability[SkaterStanceSlot] != StanceGoofy;
    mIconInfo[ICON_UNAVAILABLE].mHide = Stats[SelectedSkater].Available && !mShowCard;
}

/**
 * Queue spool loads for the selected skater first, then the selector
 * icons, then every remaining skater, and start spooling.
 *
 * Each skater queues a model, a hierarchy and a portrait; skaters other than
 * the first two load the first skater's model and hierarchy files.
 */
void SkaterScreenElement::AddSpoolItems()
{
    Sint32 order[SkaterStatsCount];

    Spooler::SpoolMgr->Reset();
    Spooler::OrderHelper(order, SkaterStatsCount, SelectedSkater);

    {
        Sint32 num = order[0];
        char filename[32];

        if (num < SkatersOnDisc)
        {
            sprintf(filename, "%s.psx", Stats[num].PSXName);
        }
        else
        {
            sprintf(filename, "%s.psx", Stats[0].PSXName);
        }
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(filename, 1);

        if (num < SkatersOnDisc)
        {
            sprintf(filename, "%s.psh", Stats[num].PSXName);
        }
        else
        {
            sprintf(filename, "%s.psh", Stats[0].PSXName);
        }
        mSpoolID[num + SkaterStatsCount] = Spooler::SpoolMgr->AddFile(filename, 0);
        mSpoolID[num + 2 * SkaterStatsCount] =
            Spooler::SpoolMgr->AddFile(Stats[num].PortraitName, 0);
    }

    for (Sint32 i = 0; i < NUM_ICONS; i++)
    {
        mIconInfo[i].mSpoolID = Spooler::SpoolMgr->AddFile(mIconInfo[i].Name, 0);
    }

    for (Sint32 i = 1; i < SkaterStatsCount; i++)
    {
        Sint32 num = order[i];
        char filename[32];

        if (num < SkatersOnDisc)
        {
            sprintf(filename, "%s.psx", Stats[num].PSXName);
        }
        else
        {
            sprintf(filename, "%s.psx", Stats[0].PSXName);
        }
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(filename, 1);

        if (num < SkatersOnDisc)
        {
            sprintf(filename, "%s.psh", Stats[num].PSXName);
        }
        else
        {
            sprintf(filename, "%s.psh", Stats[0].PSXName);
        }
        mSpoolID[num + SkaterStatsCount] = Spooler::SpoolMgr->AddFile(filename, 0);
        mSpoolID[num + 2 * SkaterStatsCount] =
            Spooler::SpoolMgr->AddFile(Stats[num].PortraitName, 0);
    }

    Spooler::SpoolMgr->Spooool();
}

/**
 * Build the front-end skater objects and their shared animation/model region.
 *
 * The selection falls back to the first skater unless it is one of the first
 * two or the created skater.  All skaters share the front-end
 * animations and the first skater's model; unavailable skaters are lit more
 * dimly and count as already loaded, and the last skater is built as the
 * created skater.
 */
void SkaterScreenElement::LoadAllSkaters()
{
    if (SelectedSkater >= SkatersOnDisc && SelectedSkater != CreatedSkater)
    {
        SelectedSkater = 0;
    }

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (Stats[i].Available == 0 && i != CreatedSkater)
        {
            mSkaterLoaded[i] = 1;
        }
    }

    mAnimRegion = GetReducedAnim("anims_fe");
    mpAnimHierData = Spool_LoadPSH(
        "anims_fe",
        mAnimHierInfo.PSH_Hierarchy,
        &mAnimHierInfo.mPartCount,
        MaxPartNames);

    // Only the first skater's files are loaded here; the others are shown with them
    // until their own arrive.
    Sint32 firstSkater = 0;
    mpModelHierData[firstSkater] = Spool_LoadPSH(
        Stats[firstSkater].PSXName,
        mModelHierInfo[firstSkater].PSH_Hierarchy,
        &mModelHierInfo[firstSkater].mPartCount,
        MaxPartNames);

    mModelRegionGeneric = Spool_FreeRegion();
    Sint32 modelRegion = mModelRegionGeneric;
    PSXRegion[modelRegion].pAnimFile = 0;
    PSXRegion[modelRegion].pColourPulseData = 0;
    PSXRegion[modelRegion].pTexWibData = 0;
    PSXRegion[modelRegion].Protected = 0;
    PSXRegion[modelRegion].Usable = RegionEmpty;
    PSXRegion[modelRegion].pHooks = 0;
    PSXRegion[modelRegion].ppModels = 0;
    PSXRegion[modelRegion].Filename[0] = 'G';
    PSXRegion[modelRegion].Filename[1] = 'E';
    PSXRegion[modelRegion].Filename[2] = 'N';
    PSXRegion[modelRegion].Filename[3] = '\0';
    PSXRegion[modelRegion].TexturesInRAM = 0;
    PSXRegion[modelRegion].KeepTexturesInRAM = 0;
    PSXRegion[modelRegion].WhichHeap = BIGHEAP;

    Uint32 *pSpoolFile = GetReducedPSXFile(Stats[firstSkater].PSXName);

    for (Sint32 i = 0; i < SkaterStatsCount; ++i)
    {
        mpFrontEndSkater[i] = new CSuper;
        mpFrontEndSkater[i]->mpLight = &Skater_CreateLight;
        if (Stats[i].Available == 0)
        {
            mpFrontEndSkater[i]->mpLight = &Skater_NotAvailableLight;
        }

        if (mFullWindow != 0)
        {
            mpFrontEndSkater[i]->mPos.vx = 94 * ONE;
            mpFrontEndSkater[i]->mPos.vy = 60 * ONE;
            mpFrontEndSkater[i]->mPos.vz = -12 * ONE;
        }
        else
        {
            mpFrontEndSkater[i]->mPos.vx = 186 * ONE;
            mpFrontEndSkater[i]->mPos.vy = 2 * ONE;
            mpFrontEndSkater[i]->mPos.vz = 96 * ONE;
        }

        mpFrontEndSkater[i]->mAngles.vy = Stats[i].FrontEndOrientation;
        mModelFile[i] = 0;
        if (i == firstSkater)
        {
            mModelFile[i] = pSpoolFile;
        }

        mpFrontEndSkater[i]->CalculateAnimOrder(
            mAnimHierInfo.PSH_Hierarchy,
            mAnimHierInfo.mPartCount,
            mModelHierInfo[firstSkater].PSH_Hierarchy,
            mModelHierInfo[firstSkater].mPartCount);

        PSXRegion[mModelRegionGeneric].pHierarchy = PSXRegion[mAnimRegion].pHierarchy;
        PSXRegion[mModelRegionGeneric].pAnimFile = PSXRegion[mAnimRegion].pAnimFile;
        mpFrontEndSkater[i]->mRegion = mModelRegionGeneric;
        mpFrontEndSkater[i]->SetAnimSpeed(CSuper::AnimationFrameUnit);
        TimeScale = NormalTimeScale;
        mpFrontEndSkater[i]->CycleAnim(0, 1);
        mpFrontEndSkater[i]->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
    }

    Create_BuildSkater(mpFrontEndSkater[CreatedSkater]);
    mpFrontEndSkater[CreatedSkater]->CycleAnim(0, 1);
}

/**
 * Load a skater's model file and compact it to the data needed by the
 * front-end preview.
 *
 * @param modelFile  Model base name without the `.psx` suffix.
 * @return Heap buffer containing the compacted model file.
 */
Uint32 *SkaterScreenElement::GetReducedPSXFile(char *modelFile)
{
    char filename[16];
    sprintf(filename, "%s.psx", modelFile);
    char *pData = FileIO_OpenLoad(filename);
    Spool_StripAnimFile(pData);
    return (Uint32 *)pData;
}

/**
 * Make a loaded model file smaller by leaving out all of its chunks.
 *
 * The models in front of the chunks stay where they are. What follows the chunks is
 * moved to where they begin, behind an end mark: a checksum for each model, and four
 * tables with their lengths in front: checksums, small palettes of Palette16Words, large
 * palettes of Palette256Words, and the textures, whose offsets are corrected for the move.
 * Each texture has five words of header, then its pixels, which take half the space
 * with 16 colors; pixels that did not fill whole words of 4 bytes would lose their last
 * bytes. The file's memory block is then cut to the new size.
 *
 * @param pPSX  The file, at the start of its memory block.
 */
void Spool_StripAnimFile(char *pPSX)
{
    char *pAnim = pPSX + ((Uint32 *)pPSX)[CFILE_PACKETSOFFSET];
    Uint32 *pNumModels = (Uint32 *)(pPSX + CFILE_ITEMS * sizeof(Uint32) +
                                    ((Uint32 *)pPSX)[CFILE_NUMITEMS] * sizeof(SItem));
    Uint32 NumModels = *pNumModels;
    Uint32 *pStuff = Spool_SkipPackets((Uint32 *)pPSX);
    Uint32 *pDest = (Uint32 *)pAnim;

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
        *pDest = *pStuff - ((char *)pStuff - (char *)pDest);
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
        if (numColors == Palette16ColorCount)
            numBytes >>= 1;
        numBytes += 4 - (numBytes & 3);
        for (Sint32 j = 0; j < numBytes / 4 - 1; j++)
            *pDest++ = *pStuff++;
    }

    Mem_Shrink(pPSX, (char *)pDest - pPSX);
}

/**
 * Load and compact a front-end animation file into a PSX region.
 *
 * Copies anims_cs.psx from the loaded PRE into a free region named
 * anims_fe and strips it to the front-end animation list.
 *
 * @param animFile  Not used.
 * @return Index of the region holding the front-end animations.
 */
Sint32 SkaterScreenElement::GetReducedAnim(char *animFile)
{
    Sint32 size;
    char *preAnimFile = PREMgr->getFile("anims_cs.psx", &size);
    Sint32 AnimRegion = Spool_FreeRegion();

    PSXRegion[AnimRegion].pAnimFile = 0;
    PSXRegion[AnimRegion].pColourPulseData = 0;
    PSXRegion[AnimRegion].pTexWibData = 0;
    PSXRegion[AnimRegion].Protected = 0;
    PSXRegion[AnimRegion].Usable = RegionEmpty;
    PSXRegion[AnimRegion].pHooks = 0;
    PSXRegion[AnimRegion].ppModels = 0;

    sprintf(PSXRegion[AnimRegion].Filename, "%s", "anims_fe");

    PSXRegion[AnimRegion].TexturesInRAM = 0;
    PSXRegion[AnimRegion].KeepTexturesInRAM = 0;
    PSXRegion[AnimRegion].WhichHeap = BIGHEAP;
    PSXRegion[AnimRegion].pPSX = (Uint32 *)Mem_New(size, SMALLHEAP, 1);
    Mem_Copy(PSXRegion[AnimRegion].pPSX, preAnimFile, size);

    ProcessNewPSX(AnimRegion);

    Sint16 FrontEndAnimations[3] = {0, EndOfAnimations, EndOfAnimations};
    Spool_StripModel(AnimRegion, FrontEndAnimations);
    PSXRegion[AnimRegion].Usable = RegionAnimationsOnly;
    return AnimRegion;
}

/**
 * Rebuild the selected skater preview model and sync its visible state.
 *
 * The selected skater's own model file is used when it has one, otherwise
 * the first skater's.  Unused textures and palettes are freed before the model
 * is copied into the shared model region, and the skater is turned back to
 * its front-end orientation.
 */
void SkaterScreenElement::refreshSkater()
{
    Sint32 LoadThisSkater = 0;

    if (mModelFile[SelectedSkater] != 0)
    {
        LoadThisSkater = SelectedSkater;
    }

    if (mModelFile[LoadThisSkater] != 0)
    {
        DecrementTextureUsage(mModelRegionGeneric);
        Spool_RemoveUnusedTextures();
        Pal_RemoveUnusedPalettes();
        Pack_DefragmentFully();

        if (PSXRegion[mModelRegionGeneric].pPSX != 0)
        {
            Mem_Delete(PSXRegion[mModelRegionGeneric].pPSX);
        }

        PSXRegion[mModelRegionGeneric].pPSX =
            (Uint32 *)Mem_New(
                Mem_GetBlockSize(mModelFile[LoadThisSkater]),
                SMALLHEAP, 1);
        Mem_Copy(PSXRegion[mModelRegionGeneric].pPSX,
                 mModelFile[LoadThisSkater],
                 Mem_GetBlockSize(mModelFile[LoadThisSkater]));
        ProcessNewPSX(mModelRegionGeneric);

        PSXRegion[mAnimRegion].ppModels = PSXRegion[mModelRegionGeneric].ppModels;
        mVisibleSkater = SelectedSkater;
        mSkaterChanged = 0;
        mpFrontEndSkater[SelectedSkater]->mAngles.vy =
            Stats[SelectedSkater].FrontEndOrientation;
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
StatsScreenElement::StatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mpDots = new SpriteScreenElement("s2dots.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
}

/** Delete the dots. */
StatsScreenElement::~StatsScreenElement()
{
    delete mpDots;
}

/**
 * Draw the selected skater's ability meters using the dot sprite and a
 * clipping box scaled to each ability value.
 *
 * @param x  Horizontal offset added to the meters' screen position.
 * @param y  Vertical offset added to the meters' screen position; rows are
 *           8 pixels apart.
 */
void StatsScreenElement::draw(Sint32 x, Sint32 y)
{
    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT);
        mpDots->draw(mScreenX + x, mScreenY + y + i * 8);
        SetClippingBox2(mScreenX, 0, Stats[SelectedSkater].Ability[i] * 12, SCREENHEIGHT);
    }
}

/**
 * Updates the dot sprite.
 */
void StatsScreenElement::update()
{
    mpDots->update();
}

/**
 * Build the multiplayer player-number prompt.
 *
 * Starts a new multiplayer selection with no skaters chosen, and shows a
 * "player N" label above "choose skater".
 *
 * @param pFont    Font for the prompt text.
 * @param homeX    Screen X the prompt moves toward and rests at.
 * @param homeY    Screen Y the prompt moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 */
MultiPlayerScreenElement::MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    char test[128];

    MultiPlayerListCount = 0;
    mpFont = pFont;
    mFlash = 0;

    sprintf(test, "dummy");
    addItem(new TextScreenElement(test, mpFont, 64, 6, StartAtHome, StartAtHome));

    sprintf(test, "choose skater");
    addItem(new TextScreenElement(test, mpFont, 26, 22, StartAtHome, StartAtHome));
    refresh();
}

/** The list deletes the text. */
MultiPlayerScreenElement::~MultiPlayerScreenElement()
{

}

/**
 * Updates the prompt's child elements.
 */
void MultiPlayerScreenElement::update()
{
    ScreenElementList::update();
}

/**
 * Refresh the multiplayer player label to "player N" for the player now
 * choosing.
 */
void MultiPlayerScreenElement::refresh()
{
    char test[128];
    sprintf(test, "player %d", MultiPlayerListCount + 1);
    ((TextScreenElement *)mpItem[0])->setString(test);
}

/**
 * Put the text off the right edge of the screen, so that it slides in again.
 */
void MultiPlayerScreenElement::ResetStartingLocation()
{
    mScreenX = SCREENWIDTH;
}
