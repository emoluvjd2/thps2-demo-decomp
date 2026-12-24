// PLAYERSELECT.cpp -- Player-select screen and its score, career, biography, skater, stats, and multiplayer elements.

#include "TYPES.h"
#include "globals.h"
#include "SCREENTOOLS.h"
#include "CITEM.h"
#include "PRE.h"
#include "FRONTSCREENS.h"
#include "M3D.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "PSXREGION.h"
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "SCAMERA.h"
#include "IMAGE.h"
#include "CSUPER.h"
#include "STATS.h"
#include "PLAYERSELECT_DATA.h"
#include "OB.h"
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

/** Hierarchy pointers and active part count loaded for one model. */
struct hierarchyInfo {
    char *PSH_Hierarchy[32];
    Sint32 mPartCount;
};

/** Top-level player-select screen and its child panes. */
struct PlayerSelectScreen : ScreenElementList {
    /** Construct the player-select screen for one game mode. */
    PlayerSelectScreen(Sint32 gameMode);
    /** Release the player-select screen's owned resources. */
    ~PlayerSelectScreen();
    void init(Sint32 gameMode);
    void draw();
    void update();
    void refresh();
    Sint32 handlePress();

    struct Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
    Font mFont3;
    Sint32 mMulti;
    Sint32 mMaxPlayers;
    struct SkaterScreenElement *mpSkaterScreenElement;
    struct ScreenElement *mpCareerScreenElement;
    struct BioScreenElement *mpBioScreenElement;
    struct ScreenElement *mpMultiScreenElement;
};

/** Animated numeric score row. */
struct ScoreScreenElement : ScreenElementList {
    ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y);
    ~ScoreScreenElement();
    void draw(Sint32 x, Sint32 y);
    void setValue(Sint32 value);
    void update();

    Sint32 mTargetValue;
    Sint32 mValue;
    struct TextScreenElement *mpScoreElement;
    struct Font *mpFont;
};

#include "PROMPTSCREENELEMENT.h"
#include "CAREERSCREENELEMENT.h"

/** Scrollable biography pane for the selected skater. */
struct BioScreenElement : ScreenElementList {
    BioScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~BioScreenElement();
    void HandleDown();
    void HandleUp();
    void draw(Sint32 x, Sint32 y);
    void refresh();
    void update();

    Sint32 mSize;
    struct ScreenElement *mpBioText[16];
    Sint32 mBioTextCount;
    struct Font *mpFont;
};

/** Model-and-animation presentation element for the active skater. */
struct SkaterScreenElement : ScreenElementList {
    SkaterScreenElement(Sint32 fullWindow, struct Font *pFont,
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

    enum { LoadingLabelCount = 1, IconCount = 8 };

    Sint32 mSkaterChanged;
    Sint32 mShowCard;
    struct CSuper *mpFrontEndSkater[SkaterStatsCount];
    Sint32 mFlash;
    struct ScreenElement *mpIcon[LoadingLabelCount];
    /** Model files, hierarchy files and portraits, each in roster order. */
    Sint32 mSpoolID[3 * SkaterStatsCount];
    struct Sprite2 *mpFaceSprite[SkaterStatsCount];
    struct Font *mpFont;
    Sint32 mFullWindow;
    struct ScreenElement *mpSkaterWindow;
    struct Sprite2 *mpIconSprite[IconCount];
    Sint32 mAnimRegion;
    Sint32 mModelRegionGeneric;
    Uint32 *mModelFile[SkaterStatsCount];
    Sint32 mVisibleSkater;
    struct Item mCardItem;
    Sint32 mCardRegion;
    struct hierarchyInfo mAnimHierInfo;
    struct hierarchyInfo mModelHierInfo[SkaterStatsCount];
    char *mpAnimHierData;
    char *mpModelHierData[SkaterStatsCount];
    Sint32 mSkaterLoaded[SkaterStatsCount];
};

/** Ten-meter ability display for the selected skater. */
struct StatsScreenElement : ScreenElementList {
    StatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~StatsScreenElement();
    void draw(Sint32 x, Sint32 y);
    void update();

    struct SpriteScreenElement *mpDots;
};

/** Multiplayer player-number prompt and selection state. */
struct MultiPlayerScreenElement : ScreenElementList {
    MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~MultiPlayerScreenElement();
    void ResetStartingLocation();
    void refresh();
    void update();

    struct Font *mpFont;
    Sint32 mFlash;
};

// Globals

/** The last slot is reserved for the skater built by Create_BuildSkater. */
static const Sint32 CreatedSkaterIndex = SkaterStatsCount - 1;

/** Projection bounds used by the front-end skater preview. */
static SViewport CreateViewport1 = {
    DbScreenWidth, DbScreenHeight, 0, 0,
    10, 30000, 3413, 0,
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
char *Spool_LoadPSH2(char *fileBuffer, char *baseName, char **nameList, Sint32 *nameCount, Sint32 unused);
void Spool_StripAnimFile(char *fileData);

// Functions

/**
 * Constructs the player-select screen as a full-screen element list and
 * builds its contents with init().
 *
 * @param gameMode  Front-end mode used to choose single- or multiplayer panes.
 */
PlayerSelectScreen::PlayerSelectScreen(Sint32 gameMode)
    : ScreenElementList(0, 0, -1, -1)
{
    init(gameMode);
}

/**
 * Builds the player-select screen's fonts, prompts, information panes, and
 * skater preview for the selected game mode.
 *
 * Game modes 1 to 3 are single-player: mode 3 shows a full-window skater
 * preview with no career pane, the others a career pane.  Any other mode shows
 * the multiplayer pane, choosing two players in modes 5, 8 and 9 and up to
 * eight otherwise.
 *
 * @param gameMode  Front-end game mode used to select single/multiplayer panes.
 */
void PlayerSelectScreen::init(Sint32 gameMode)
{
    Spooler::SpoolMgr->Reset();
    mMulti = gameMode < GAME_CAREER || gameMode > GAME_SINGLE_SESSION;
    if (PREMgr->inPRE("player.pre") == 0)
    {
        printf("loading pre file manually\n");
        PREMgr->loadPRE("player.pre");
    }

    mCASTexturesSpooled = 0;
    Create_InitSkaterFrontEnd();

    mFont1 = *FontManager::LoadFont("s2font2.fnt");
    mFont1.JustX = 0;
    mFont1.JustY = 3;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = ONE;

    mFont2 = *FontManager::LoadFont("s2font1.fnt");
    mFont2.JustX = 0;
    mFont2.JustY = 3;
    mFont2.setRGB(128, 128, 128);
    mFont2.Shadow = false;
    mFont2.SpaceX = -1;
    mFont2.SpaceY = 0;
    mFont2.Scale = ONE;

    mFont3 = *FontManager::LoadFont("s2bio.fnt");
    mFont3.JustX = 0;
    mFont3.JustY = 3;
    mFont3.setRGB(255, 255, 255);
    mFont3.Shadow = false;
    mFont3.SpaceX = 1;
    mFont3.SpaceY = 0;
    mFont3.Scale = ONE;
    mFont3.CharMap = 2;

    mBackground = new Sprite2(
        "s2bgd1.bmp", 1, 64, 64);

    ScreenElement *item[16];
    for (Sint32 i = 0; i < 16; ++i)
        item[i] = 0;

    item[0] = new PromptScreenElement(
        "s2prmpt4.bmp", "select",
        &mFont1, 54, 220, -1, 260);

    item[1] = new PromptScreenElement(
        "s2prmpt5.bmp", "scroll bio",
        &mFont1, 164, 220, -1, 260);

    item[2] = new PromptScreenElement(
        "s2prmpt1.bmp", "accept",
        &mFont1, 293, 220, -1, 260);

    item[3] = new PromptScreenElement(
        "s2prmpt2.bmp", "back",
        &mFont1, 395, 220, -1, 260);

    item[5] = new TextScreenElement("TEAM CHICKEN",
                &mFont2, 66, 35, -1, -1);

    item[6] = new StatsScreenElement(
        154, 45, -1, -1);

    mpMultiScreenElement = 0;
    mpBioScreenElement = 0;

    if (mMulti != 0)
    {
        mpMultiScreenElement = new MultiPlayerScreenElement(
            &mFont2, 270, 163, DbScreenWidth, 163);

        if (gameMode == GAME_TRICK_ATTACK || gameMode == GAME_GRAFFITI ||
            gameMode == GAME_TAG)
        {
            mMaxPlayers = 2;
        }
        else
        {
            mMaxPlayers = 8;
        }
        item[7] = mpMultiScreenElement;
    }
    else if (gameMode != GAME_SINGLE_SESSION)
    {
        mpCareerScreenElement = new CareerScreenElement(
            &mFont1, 244, 133, DbScreenWidth, 133);
        item[7] = mpCareerScreenElement;
    }

    mpBioScreenElement = new BioScreenElement(
        &mFont3, 65, 127, -DbScreenWidth, 127);
    item[8] = mpBioScreenElement;

    for (Sint32 i = 0; i < 16; ++i)
    {
        if (item[i])
            addItem(item[i]);
    }

    item[9] = new SkaterScreenElement(
        gameMode == GAME_SINGLE_SESSION, &mFont1,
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
 * Process controller input while choosing one or two skaters.
 *
 * @return 1 when the selection is accepted, 2 when it is cancelled, or 0
 *         while the screen remains active.
 */
Sint32 PlayerSelectScreen::handlePress()
{
    Sint32 SELECTED_CONTROLLER = 0;

    if (mMulti != 0 && MultiPlayerListCount > 0)
    {
        SELECTED_CONTROLLER = (mMaxPlayers == 2);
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
        mpSkaterScreenElement->RotateSkater(-30);
    }
    if (Pad[SELECTED_CONTROLLER].RightOne.Pressed != 0)
    {
        mpSkaterScreenElement->RotateSkater(30);
    }

    if (Pad[SELECTED_CONTROLLER].Left.Triggered != 0)
    {
        SFX_PlayX(144, MenuSoundVolume, 0);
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
                SelectedSkater = CreatedSkaterIndex;
                mpSkaterScreenElement->mShowCard = 1;
            }
        }
        refresh();
    }
    else if (Pad[SELECTED_CONTROLLER].Right.Triggered != 0)
    {
        SFX_PlayX(144, MenuSoundVolume, 0);
        Pad[SELECTED_CONTROLLER].Right.Triggered = 0;

        if (SelectedSkater == CreatedSkaterIndex &&
            mpSkaterScreenElement->mShowCard == 0)
        {
            mpSkaterScreenElement->mShowCard = 1;
        }
        else
        {
            ++SelectedSkater;
            if (SelectedSkater >= SkaterStatsCount)
            {
                mpSkaterScreenElement->mShowCard =
                    SelectedSkater = 0;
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
            return 1;
        }

        if (Pad[SELECTED_CONTROLLER].X.Triggered != 0)
        {
            Pad[SELECTED_CONTROLLER].X.Triggered = 0;

            if (Stats[SelectedSkater].Available == 0)
            {
                SFX_PlayX(146, MenuSoundVolume, 0);
                return 0;
            }
            if (SelectedSkater > 1 && SelectedSkater != CreatedSkaterIndex)
            {
                SFX_PlayX(146, MenuSoundVolume, 0);
                return 0;
            }
            if (mpSkaterScreenElement->mShowCard != 0)
            {
                SFX_PlayX(146, MenuSoundVolume, 0);
                return 0;
            }

            SFX_PlayX(145, MenuSoundVolume, 0);
            MultiPlayerList[MultiPlayerListCount] = SelectedSkater;
            ++MultiPlayerListCount;
            SelectedSkater = 0;
            ((MultiPlayerScreenElement *)mpMultiScreenElement)->ResetStartingLocation();
            refresh();
        }

        if (Pad[SELECTED_CONTROLLER].Triangle.Triggered != 0)
        {
            SFX_PlayX(147, MenuSoundVolume, 0);
            Pad[SELECTED_CONTROLLER].Triangle.Triggered = 0;

            if (--MultiPlayerListCount < 0)
            {
                if (SelectedSkater < 2)
                {
                    return 2;
                }
                SelectedSkater = 0;
                return 2;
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
                SFX_PlayX(145, MenuSoundVolume, 0);
                if (SelectedSkater < 2)
                {
                    return 1;
                }
                SelectedSkater = 0;
                return 1;
            }
            SFX_PlayX(146, MenuSoundVolume, 0);
        }
    }
    else
    {
        if (Pad[0].X.Triggered != 0)
        {
            Pad[0].X.Triggered = 0;

            if (Stats[SelectedSkater].Available == 0)
            {
                SFX_PlayX(146, MenuSoundVolume, 0);
                return 0;
            }
            if (SelectedSkater > 1 && SelectedSkater != CreatedSkaterIndex)
            {
                SFX_PlayX(146, MenuSoundVolume, 0);
                return 0;
            }
            if (mpSkaterScreenElement->mShowCard != 0)
            {
                SFX_PlayX(146, MenuSoundVolume, 0);
                return 0;
            }

            SFX_PlayX(145, MenuSoundVolume, 0);
            if (SelectedSkater < 2)
            {
                return 1;
            }
            SelectedSkater = 0;
            return 1;
        }

        if (Pad[0].Triangle.Triggered != 0)
        {
            Pad[0].Triangle.Triggered = 0;
            SFX_PlayX(147, MenuSoundVolume, 0);
            if (SelectedSkater < 2)
            {
                return 2;
            }
            SelectedSkater = 0;
            return 2;
        }
    }

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    return 0;
}

/**
 * Run the interactive player-select front-end.
 *
 * @param gameMode  Front-end mode used to choose single- or multiplayer panes.
 * @return -1 when selection is cancelled; otherwise 0.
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
        if (press == 1 || press == 2)
            break;

        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();
        pPlayerSelectScreen->update();
        pPlayerSelectScreen->draw();
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + 2)
        {
        }
        Db_DisplayDraw();
        PollHost();
    }

    Spooler::SpoolMgr->Reset();
    Db_SkyColor = oldSkyColor;
    delete pPlayerSelectScreen;

    if (press == 2)
        return -1;
    return 0;
}

/**
 * Build a prompt row from a sprite and text label.
 *
 * The label's home X is set 4 past the sprite's width and its home Y is
 * offset by 6.
 *
 * @param pFileName  Prompt sprite bitmap name.
 * @param pString    Prompt label text.
 * @param pFont      Font for the label.
 * @param homeX      Screen X the row moves towards and rests at.
 * @param homeY      Screen Y the row moves towards and rests at.
 * @param screenX    Starting screen X, or -1 to start at home.
 * @param screenY    Starting screen Y, or -1 to start at home.
 */
PromptScreenElement::PromptScreenElement(char *pFileName, char *pString, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[2];
    ScreenElement *element;
    Sint32 width;

    element = new SpriteScreenElement(pFileName, 0, 0, -1, -1, 1, 0);
    item[0] = element;
    addItem(item[0]);

    element = new TextScreenElement(pString, pFont, 0, 0, -1, -1);
    item[1] = element;
    addItem(item[1]);

    width = item[0]->width();
    item[1]->mHomeX = item[0]->mHomeX + width + 4;
    item[1]->mHomeY += 6;
    item[1]->SnapToHomeX();
}

/**
 * Destroy the prompt row and its child elements.
 */
PromptScreenElement::~PromptScreenElement()
{

}

/**
 * Returns the width of the whole prompt row: sprite, a 4-pixel gap, and label.
 *
 * @return Text width plus sprite width plus 4.
 */
Sint32 PromptScreenElement::width()
{
    TextScreenElement *pTextElement = (TextScreenElement *)mpItem[1];
    SpriteScreenElement *pSpriteElement = (SpriteScreenElement *)mpItem[0];
    return pTextElement->width() + pSpriteElement->width() + 4;
}

/**
 * Build an animated numeric score row.
 *
 * The row starts by showing $0 and moves towards the target in update().
 *
 * @param value  Target score.
 * @param pFont  Font for the score text.
 * @param x      Home X of the row within its parent.
 * @param y      Home Y of the row within its parent.
 */
ScoreScreenElement::ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y)
    : ScreenElementList(x, y, -1, -1)
{
    char newString[32];
    TextScreenElement *text;

    mValue = 0;
    mTargetValue = value;
    mpFont = pFont;
    sprintf(newString, "$%7d", 0);

    text = new TextScreenElement(newString, pFont, 0, 0, -1, -1);
    addItem(text);
    mpScoreElement = text;
}

/**
 * Destroy the score row and its text element.
 */
ScoreScreenElement::~ScoreScreenElement()
{

}

/**
 * Set the target score, clamped to 9,999,999.
 *
 * @param value  New target score.
 */
void ScoreScreenElement::setValue(Sint32 value)
{
    if (value > 9999999)
    {
        value = 9999999;
    }
    mTargetValue = value;
}

/**
 * Draw the score with fixed-width digits, restoring the font's previous
 * spacing mode afterwards.
 *
 * @param x  Horizontal offset added to the row's screen position.
 * @param y  Vertical offset added to the row's screen position.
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
    char newString[32];

    {
        Sint32 target = mTargetValue;
        Sint32 diff = target - mValue;
        Sint32 current = mValue;
        Sint32 step = diff >> 1;
        current = current + step;
        mValue = current;
        if (diff >= -1 && diff <= 1)
        {
            mValue = target;
        }
    }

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
 * @param homeX    Screen X the pane moves towards and rests at.
 * @param homeY    Screen Y the pane moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
CareerScreenElement::CareerScreenElement(
    Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[3];
    Sint32 i;
    ScreenElement **ptr;
    ScoreScreenElement *obj;

    obj = new ScoreScreenElement(50000, pFont, 170, 12);
    item[0] = obj;

    obj = new ScoreScreenElement(20, pFont, 170, 26);
    item[1] = obj;

    {
        SpriteScreenElement *spriteObj = new SpriteScreenElement("s2win4.bmp", 0, 0, -1, -1, 0, 0);
        item[2] = spriteObj;
    }

    i = 0;
    ptr = item;
    do
    {
        addItem(*ptr);
        ptr++;
        i++;
    } while (i < 3);

    {
        SpriteScreenElement *spriteObj = new SpriteScreenElement("s2medal1.bmp",
                46, 46, -1, -1, 0, 0);
        mpMedalIcons[0] = spriteObj;
    }

    {
        SpriteScreenElement *spriteObj = new SpriteScreenElement("s2medal2.bmp",
                46, 46, -1, -1, 0, 0);
        mpMedalIcons[1] = spriteObj;
    }

    {
        SpriteScreenElement *spriteObj = new SpriteScreenElement("s2medal3.bmp",
                46, 46, -1, -1, 0, 0);
        mpMedalIcons[2] = spriteObj;
    }

    refresh();
}

/**
 * Destroys the three medal icons and the element list.
 */
CareerScreenElement::~CareerScreenElement()
{
    delete mpMedalIcons[0];
    delete mpMedalIcons[1];
    delete mpMedalIcons[2];

}

/**
 * Draw the career totals and earned medals.
 *
 * Each of the nine medal slots counts down its reveal delay before its icon
 * appears; medal values 5, 6 and 7 draw the first, second and third medal
 * icon, laid out in groups of three.
 *
 * @param x  Horizontal offset added to the pane's screen position.
 * @param y  Vertical offset added to the pane's screen position.
 */
void CareerScreenElement::draw(Sint32 x, Sint32 y)
{
    for (Sint32 i = 0; i < 9; i++)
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
                case 7:
                    mpMedalIcons[2]->draw(mScreenX + x + space + i * 20, mScreenY + y);
                    break;
                case 6:
                    mpMedalIcons[1]->draw(mScreenX + x + space + i * 20, mScreenY + y);
                    break;
                case 5:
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
 * The readouts take the skater's career earnings and cash.  Each medal slot
 * whose value is not 8 is revealed 5 frames after the previous such slot.
 */
void CareerScreenElement::refresh()
{
    SCareer *career = &GCareer;
    Sint32 delay;

    ((ScoreScreenElement *)mpItem[0])->setValue(
        career->CharacterProgress[SelectedSkater].CareerEarnings);
    ((ScoreScreenElement *)mpItem[1])->setValue(
        career->CharacterProgress[SelectedSkater].Cash);
    // The medals a skater still lacks come in one after another.
    delay = 0;
    for (Sint32 i = 0; i < 9; i++)
    {
        if (career->CharacterProgress[SelectedSkater].Medals[i] != 8)
        {
            mDelay[i] = delay;
            delay += 5;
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
 * @param homeX    Screen X the pane moves towards and rests at.
 * @param homeY    Screen Y the pane moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
BioScreenElement::BioScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    SpriteScreenElement *obj;
    Sint32 i;
    ScreenElement **ptr;

    mpFont = pFont;

    obj = new SpriteScreenElement("s2scroll.bmp", 2, 16, -1, -1, 0, 0);
    addItem(obj);

    obj = new SpriteScreenElement("s2win3.bmp", 0, 0, -1, -1, 0, 0);
    addItem(obj);

    mSize = 0;
    mBioTextCount = 0;
    i = 0;
    ptr = mpBioText;
    do
    {
        *ptr = 0;
        i++;
        ptr++;
    } while (i < 16);

    this->refresh();
}

/**
 * Destroys the biography text elements and the element list.
 */
BioScreenElement::~BioScreenElement()
{
    Sint32 i = 0;
    ScreenElement **ptr = mpBioText;
    do
    {
        ScreenElement *obj = *ptr;
        delete obj;
        *ptr = 0;
        i++;
        ptr++;
    } while (i < 16);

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
    Sint32 drawX = x;
    Sint32 drawY = y;
    Sint32 i;
    ScreenElement **entry;

    SetClippingBox2(0, 0, DbScreenWidth, DbScreenHeight);

    if (mBioTextCount > 0)
    {
        i = 0;
        entry = mpBioText;
        do
        {
            ScreenElement *item;

            item = *entry;
            entry++;
            item->draw(mScreenX + drawX,
                mScreenY + drawY);
            i++;
        } while (i < mBioTextCount);
    }

    SetClippingBox2(
        mScreenX + 23,
        mScreenY + 10, 165, 67);
    ScreenElementList::draw(drawX, drawY);
}

/**
 * Positions the scroll-bar sprite from the text's scroll offset, updates
 * each biography line, then updates the child elements.
 */
void BioScreenElement::update()
{
    ScreenElement *elem0;
    Sint32 counter;
    Sint32 val;
    Sint32 i;

    elem0 = mpBioText[0];
    counter = elem0->mHomeY;
    val = 20 - counter;
    mpItem[0]->mHomeY =
        ((val * 2 + val) * 16 + val) / (mSize + 5) + 16;

    i = mBioTextCount;
    if (i > 0)
    {
        ScreenElement **elemPtr;
        Sint32 j;
        j = 0;
        elemPtr = mpBioText;
        do
        {
            ScreenElement *elem = *elemPtr;
            elem->update();
            elemPtr++;
            j++;
        } while (j < mBioTextCount);
    }

    ScreenElementList::update();
}

/**
 * Rebuild the selected skater's biography text, and show the scroll bar only
 * when the text is too tall for the pane.
 *
 * Each non-empty biography line becomes a text element; lines are 10 pixels
 * apart, and empty lines still take up their space.
 */
void BioScreenElement::refresh()
{
    Sint32 i = 0;
    ScreenElement **bioText = mpBioText;
    ScreenElement **entry = bioText;

    do
    {
        ScreenElement *item = *entry;
        delete item;
        *entry = 0;
        i++;
        entry++;
    } while (i < 16);

    char **foo = Stats[SelectedSkater].BioText;
    mBioTextCount = 0;
    Sint32 currY = 20;
    while (*foo != 0)
    {
        if (**foo != '\0')
        {
            ScreenElement *item = new TextScreenElement(*foo,
                    mpFont,
                    23,
                    currY,
                    -1,
                    -1);
            ScreenElement **slot = bioText;
            *(slot += mBioTextCount++) = item;
        }
        foo++;
        currY += 10;
    }

    mSize = currY - 87;
    if (mSize > 0)
    {
        mpItem[0]->mHide = 0;
    }
    else
    {
        mpItem[0]->mHide = 1;
    }
}

/**
 * Scrolls the biography one pixel towards its end by moving every line up,
 * unless the last line's home Y has already reached 0x48.
 */
void BioScreenElement::HandleDown()
{
    if (mpBioText[mBioTextCount - 1]->mHomeY > 72)
    {
        for (Sint32 i = 0; i < mBioTextCount; i++)
        {
            mpBioText[i]->mHomeY--;
        }
    }
}

/**
 * Scrolls the biography one pixel towards its start by moving every line down,
 * unless the first line's home Y is already back at 0x14.
 */
void BioScreenElement::HandleUp()
{
    if (mpBioText[0]->mHomeY < 20)
    {
        for (Sint32 i = 0; i < mBioTextCount; i++)
        {
            mpBioText[i]->mHomeY = mpBioText[i]->mHomeY + 1;
        }
    }
}

/**
 * Build the skater-select preview UI and seed its skater/model state.
 *
 * Creates the selector arrows (and, in the windowed layout, the preview
 * window), loads all skaters and the memory-card model, sets up the preview
 * camera, loads the first skater's model into the shared model region, sets
 * up the loading label and icon slots, and creates the fourteen portrait
 * sprites.
 *
 * @param fullWindow  Nonzero to use the full-window preview layout.
 * @param pFont       Font for the loading label.
 * @param homeX       Screen X the element moves towards and rests at.
 * @param homeY       Screen Y the element moves towards and rests at.
 * @param screenX     Starting screen X, or -1 to start at home.
 * @param screenY     Starting screen Y, or -1 to start at home.
 */
SkaterScreenElement::SkaterScreenElement(
    Sint32 fullWindow, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[4];
    Item *pItemList;
    Uint8 *bmpBuf;

    mpFont = pFont;
    mFullWindow = fullWindow;
    if (fullWindow == 0)
    {
        item[0] = new SpriteScreenElement("s2arrow1.bmp",
            -68, 40, -1, -1, 0, 0);
        addItem(item[0]);
        item[1] = new SpriteScreenElement("s2arrow2.bmp",
            150, 40, -1, -1, 0, 0);
        addItem(item[1]);
    }
    else
    {
        item[0] = new SpriteScreenElement("s2arrow1.bmp",
            -68, 40, -1, -1, 0, 0);
        addItem(item[0]);
        item[1] = new SpriteScreenElement("s2arrow2.bmp",
            80, 40, -1, -1, 0, 0);
        addItem(item[1]);
    }
    mpSkaterWindow = 0;
    if (mFullWindow == 0)
    {
        item[3] = new SpriteScreenElement("s2win1.bmp",
            0, 0, -1, -1, 0, 0);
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
    mCardRegion = Spool_PSX(
        "mem_card", 0, 0, 1);
    Spool_Sync();
    mShowCard = 0;

    pItemList = &mCardItem;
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

    {
        M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
        MikeCamera[0].Position.vx = 0;
        MikeCamera[0].Position.vy = 0;
        MikeCamera[0].Position.vz = -300;
        TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
        M3dInit_SetFoggingParams(10, M3dDefaultFogMinimum, M3dDefaultFogRange);
        M3dInit_InitAtStart();

        Uint32 size = Mem_GetBlockSize(mModelFile[0]);
        PSXRegion[mModelRegionGeneric].pPSX =
            (Uint32 *)Mem_New(size, 0, 1);

        Sint32 copySize = Mem_GetBlockSize(mModelFile[0]);
        Mem_Copy(
            PSXRegion[mModelRegionGeneric].pPSX,
            mModelFile[0], copySize);
        ProcessNewPSX(mModelRegionGeneric);
        mSkaterLoaded[0] = 1;
        LoadAllIcons();

        Uint32 fileSize =
            FileIO_Open("s2win2.bmp");
        bmpBuf = (Uint8 *)Mem_New(fileSize, 0, 1);
        FileIO_Load(bmpBuf);
        FileIO_Sync();
        for (Sint32 i = 0; i < SkaterStatsCount; ++i)
            mpFaceSprite[i] = new Sprite2(bmpBuf, 1, 0, 0);
        Mem_Delete(bmpBuf);
    }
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
    for (Sint32 i = 0; i < IconCount; ++i)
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
ICON_INFO mIconInfo[SkaterScreenElement::IconCount] = {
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
Sint32 MultiPlayerList[8] = {0};

/**
 * Build the loading label, clear the icon sprites, and hide every icon.
 */
void SkaterScreenElement::LoadAllIcons()
{
    if (mFullWindow)
        mpIcon[0] = new TextScreenElement("Loading...", mpFont, -15, 56, -1, -1);
    else
        mpIcon[0] = new TextScreenElement("Loading...", mpFont, 36, 56, -1, -1);

    for (Sint32 i = 0; i < IconCount; ++i)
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
    DR_AREA *pClip = (DR_AREA *)pPoly;
    RECT r;
    r.x = x;
    r.y =
        pDoubleBuffer->Top + y;
    r.w = w;
    r.h = h;
    SetDrawArea(pClip, &r);
    addPrim(&pDoubleBuffer->OrderingTable[DbViewportEntries - 1], pClip);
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

    if (mSkaterLoaded[DrawThisSkater] != 0 &&
        (mCASTexturesSpooled != 0 || mVisibleSkater != CreatedSkaterIndex ||
         mShowCard != 0))
    {
        M3d_RenderSetup(
            MikeCamera, pViewport,
            pDoubleBuffer->OrderingTable);

        if ((Stats[mVisibleSkater].Available != 0 ||
             mVisibleSkater == CreatedSkaterIndex) &&
            (mVisibleSkater != CreatedSkaterIndex ||
             SelectedSkater != 0))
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
                    Sint32 clipX =
                        mScreenX + x +
                        mpSkaterWindow->GetScreenX() + 6;
                    SetClippingBox3(
                        clipX,
                        mScreenY + y +
                            mpSkaterWindow->GetScreenY() + 15,
                        131, 112);
                }
            }
        }
        M3d_RenderCleanup();
    }

    {
        Sint32 i = 0;
        ScreenElement **icon = mpIcon;
        do
        {
            ScreenElement *element = *icon;
            ++icon;
            ++i;
            element->draw(mScreenX + x,
                mScreenY + y);
        } while (i <= 0);
    }

    fullWindowFaceOffsetX = 0;
    fullWindowFaceOffsetY = 0;
    if (mFullWindow != 0)
    {
        fullWindowFaceOffsetX = 132;
        fullWindowFaceOffsetY = 62;
    }

    {
        Sint32 i;
        for (i = 0; i < IconCount; ++i)
        {
            if (mpIconSprite[i] != 0 && mIconInfo[i].mHide == 0)
            {
                if (mFullWindow == 0)
                {
                    mpIconSprite[i]->draw(
                        mScreenX + x +
                            mIconInfo[i].x,
                        mScreenY + y +
                            mIconInfo[i].y,
                        0);
                }
                else
                {
                    mpIconSprite[i]->draw(
                        mScreenX + x +
                            mIconInfo[i].x + mIconInfo[i].fullOffsetX,
                        mScreenY + y +
                            mIconInfo[i].y + mIconInfo[i].fullOffsetY,
                        0);
                }
            }
        }
    }

    {
        Sint32 faceX = mScreenX + x;
        Sint32 faceOffsetX = fullWindowFaceOffsetX - 38;
        Sprite2 *face = mpFaceSprite[SelectedSkater];
        Sint32 faceY = mScreenY + y;
        Sint32 faceOffsetY = fullWindowFaceOffsetY + 32;
        face->draw(
            faceX + faceOffsetX,
            faceY + faceOffsetY,
            0);
    }

    ScreenElementList::draw(x, y);
}

/**
 * Parse the part names of an already-loaded PSH buffer.
 *
 * Null-terminates the heap block (using Mem_GetBlockSize) and lower-cases it.
 * For each occurrence of "<pPSHName>part_", stores a pointer to the part name,
 * which starts at the next '_' and is terminated in place at the next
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
    Sint32 prefixStringLength;
    Sint32 matchPos;
    char *p;
    char filename[16];
    char prefixString[16];

    // Build PSH filename and search pattern
    sprintf(filename, "%s.psh", pPSHName);
    sprintf(prefixString, "%spart_", pPSHName);
    LowerCase(prefixString);

    // Null-terminate and lowercase the pre-loaded buffer
    pPSHBuffer[Mem_GetBlockSize(pPSHBuffer) + -1] = '\0';
    LowerCase(pPSHBuffer);

    *pPartCount = 0;
    prefixStringLength = strlen(prefixString);
    p = pPSHBuffer;

    // Parse loop: find each occurrence of the part pattern
    while (*p != '\0')
    {
        // Search for pattern in remaining text
        p = strstr(p, prefixString);
        if (p == 0)
            break; // No more matches
        p = p + prefixStringLength;

        // Advance to the '_' separator (start of the actual part name)
        if (*p != '_')
        {
            do
            {
                p = p + 1;
            } while (*p != '_');
        }

        // Store pointer to this name in the output array
        pHierarchyArray[*pPartCount] = p;

        // Find end of name: scan forward to first whitespace character
        while (matchPos = WhiteSpace(p), matchPos == 0)
        {
            p = p + 1;
        }

        // Null-terminate the name at the whitespace
        *p = '\0';
        p = p + 1;

        // Skip remaining data on this line (advance past newline)
        if (*p != '\n')
        {
            do
            {
                p = p + 1;
            } while (*p != '\n');
        }

        *pPartCount = *pPartCount + 1;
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

    {
        Sint32 i;
        for (i = 0; i < IconCount; ++i)
        {
            if (Spooler::SpoolMgr->IsFileLoaded(mIconInfo[i].mSpoolID))
            {
                Uint8 *theData = (Uint8 *)
                    Spooler::SpoolMgr->GetFile(mIconInfo[i].mSpoolID);
                mpIconSprite[i] = new Sprite2(theData, 1, 0, 0);
                Mem_Delete(theData);
            }
        }
    }

    {
        Sint32 i = 0;
        for (; i < SkaterStatsCount; ++i)
        {
            if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i + 2 * SkaterStatsCount]))
            {
                Uint8 *theData = (Uint8 *)
                    Spooler::SpoolMgr->GetFile(mSpoolID[i + 2 * SkaterStatsCount]);
                mpFaceSprite[i]->setData(
                    theData);
                Mem_Delete(theData);
                mpFaceSprite[i]->unpack();
                mpFaceSprite[i]->pack();
            }

            if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
            {
                Uint32 *theData =
                    (Uint32 *)Spooler::SpoolMgr->GetFile(mSpoolID[i]);
                if (mModelFile[i] != 0)
                {
                    Mem_Delete(mModelFile[i]);
                    mModelFile[i] = 0;
                }
                if (i < 2)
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
                if (mSkaterLoaded[i] == 0 &&
                    i < 2 && i != CreatedSkaterIndex)
                {
                    mpModelHierData[i] =
                        Spool_LoadPSH2(
                            theData,
                            Stats[i].PSXName,
                            mModelHierInfo[i].PSH_Hierarchy,
                            &mModelHierInfo[i].mPartCount,
                            32);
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

}

/**
 * Flashes the selector arrows, shows the loading label until the visible
 * skater can be drawn, updates the child elements and all 14 front-end
 * skaters, and spins the memory-card model.
 */
void SkaterScreenElement::update()
{
    ++mFlash;
    mpItem[0]->mHide = mFlash > 20;
    mpItem[1]->mHide = mFlash > 20;

    // Keep the loading label visible until the preview can be drawn.
    if (!mSkaterLoaded[mVisibleSkater] ||
        (!mCASTexturesSpooled && mVisibleSkater == CreatedSkaterIndex && !mShowCard))
        mpIcon[0]->mHide = 0;
    else
        mpIcon[0]->mHide = 1;

    if (mFlash >= 40)
        mFlash = 0;

    for (Sint32 i = 0; i < LoadingLabelCount; ++i)
        mpIcon[i]->update();

    ScreenElementList::update();

    for (Sint32 i = 0; i < SkaterStatsCount; ++i)
        mpFrontEndSkater[i]->InterleaveAI();

    // Wrap the memory-card spin at one full turn.
    mCardItem.Angles.vy = (mCardItem.Angles.vy + 60) & 0xFFF;
}

/**
 * Marks the preview as changed and sets each icon's hidden flag from the
 * selected skater.
 *
 * Icon 0 shows for the created skater (index 13) and icon 1 for any other;
 * icons 2 and 3 follow ability 10, icons 5 and 6 follow ability 11, and icon 4
 * stays hidden.  The last icon shows for an unavailable skater or while the
 * memory-card entry is shown.
 */
void SkaterScreenElement::refresh()
{
    mSkaterChanged = 1;
    mIconInfo[4].mHide = 1;
    mIconInfo[0].mHide = SelectedSkater != CreatedSkaterIndex;
    mIconInfo[1].mHide = !mIconInfo[0].mHide;
    mIconInfo[2].mHide = Stats[SelectedSkater].Ability[10] != 1;
    mIconInfo[3].mHide = Stats[SelectedSkater].Ability[10] != 0;
    mIconInfo[5].mHide = Stats[SelectedSkater].Ability[SkaterStanceSlot] != 0;
    mIconInfo[6].mHide = Stats[SelectedSkater].Ability[SkaterStanceSlot] != 1;
    mIconInfo[7].mHide = Stats[SelectedSkater].Available && !mShowCard;
}

/**
 * Queue spool loads for the selected skater first, then the eight selector
 * icons, then every remaining skater, and start spooling.
 *
 * Each skater queues a model, a hierarchy and a portrait; skaters other than
 * the first two load the first skater's model and hierarchy files.
 */
void SkaterScreenElement::AddSpoolItems()
{
    Sint32 order[SkaterStatsCount];
    char filename[32];

    Spooler::SpoolMgr->Reset();
    Spooler::OrderHelper(order, SkaterStatsCount, SelectedSkater);

    {
        Sint32 num = order[0];

        if (num < 2)
        {
            sprintf(filename, "%s.psx", Stats[num].PSXName);
        }
        else
        {
            sprintf(filename, "%s.psx", Stats[0].PSXName);
        }
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(filename, 1);

        if (num < 2)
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

    {
        Sint32 i;
        for (i = 0; i < IconCount; i++)
        {
            mIconInfo[i].mSpoolID =
                Spooler::SpoolMgr->AddFile(mIconInfo[i].Name, 0);
        }
    }

    {
        for (Sint32 i = 1; i < SkaterStatsCount; i++)
        {
            Sint32 num = order[i];

            if (num < 2)
            {
                sprintf(filename, "%s.psx", Stats[num].PSXName);
            }
            else
            {
                sprintf(filename, "%s.psx", Stats[0].PSXName);
            }
            mSpoolID[num] =
                Spooler::SpoolMgr->AddFile(filename, 1);

            if (num < 2)
            {
                sprintf(filename, "%s.psh", Stats[num].PSXName);
            }
            else
            {
                sprintf(filename, "%s.psh", Stats[0].PSXName);
            }
            mSpoolID[num + SkaterStatsCount] =
                Spooler::SpoolMgr->AddFile(filename, 0);
            mSpoolID[num + 2 * SkaterStatsCount] =
                Spooler::SpoolMgr->AddFile(Stats[num].PortraitName, 0);
        }
    }

    Spooler::SpoolMgr->Spooool();

}

/**
 * Build the front-end skater objects and their shared animation/model region.
 *
 * The selection falls back to the first skater unless it is one of the first
 * two or the created skater.  All fourteen skaters share the front-end
 * animations and the first skater's model; unavailable skaters are lit more
 * dimly and count as already loaded, and the last skater is built as the
 * created skater.
 */
void SkaterScreenElement::LoadAllSkaters()
{
    Uint32 *pSpoolFile;

    if (SelectedSkater > 1 && SelectedSkater != CreatedSkaterIndex)
    {
        SelectedSkater = 0;
    }

    {
        Sint32 i;
        for (i = 0; i < SkaterStatsCount; i++)
        {
            if (Stats[i].Available == 0 && i != CreatedSkaterIndex)
            {
                mSkaterLoaded[i] = 1;
            }
        }
    }

    mAnimRegion = GetReducedAnim("anims_fe");
    mpAnimHierData = Spool_LoadPSH(
        "anims_fe",
        mAnimHierInfo.PSH_Hierarchy,
        &mAnimHierInfo.mPartCount,
        32);
    mpModelHierData[0] = Spool_LoadPSH(
        Stats[0].PSXName,
        mModelHierInfo[0].PSH_Hierarchy,
        &mModelHierInfo[0].mPartCount,
        32);

    Sint32 modelRegion = Spool_FreeRegion();
    mModelRegionGeneric = modelRegion;
    PSXRegion[modelRegion].pAnimFile = 0;
    PSXRegion[modelRegion].pColourPulseData = 0;
    PSXRegion[modelRegion].pTexWibData = 0;
    PSXRegion[modelRegion].Protected = 0;
    PSXRegion[modelRegion].Usable = 0;
    PSXRegion[modelRegion].pHooks = 0;
    PSXRegion[modelRegion].ppModels = 0;
    PSXRegion[modelRegion].Filename[0] = 'G';
    PSXRegion[modelRegion].Filename[1] = 'E';
    PSXRegion[modelRegion].Filename[2] = 'N';
    PSXRegion[modelRegion].Filename[3] = '\0';
    PSXRegion[modelRegion].TexturesInRAM = 0;
    PSXRegion[modelRegion].KeepTexturesInRAM = 0;
    PSXRegion[modelRegion].WhichHeap = 1;

    pSpoolFile = GetReducedPSXFile(Stats[0].PSXName);

    {
        Sint32 i = 0;
        /* The first skater owns the generic model file and hierarchy shared by
         * every front-end skater. */
        Sint32 firstSkater = 0;
        do
        {
            mpFrontEndSkater[i] = new CSuper;

            mpFrontEndSkater[i]->mpLight =
                &Skater_CreateLight;
            if (Stats[i].Available == 0)
            {
                mpFrontEndSkater[i]->mpLight =
                    &Skater_NotAvailableLight;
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

            mpFrontEndSkater[i]->mAngles.vy =
                Stats[i].FrontEndOrientation;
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

            PSXRegion[mModelRegionGeneric].pHierarchy =
                PSXRegion[mAnimRegion].pHierarchy;
            PSXRegion[mModelRegionGeneric].pAnimFile =
                PSXRegion[mAnimRegion].pAnimFile;
            mpFrontEndSkater[i]->mRegion =
                mModelRegionGeneric;
            mpFrontEndSkater[i]->SetAnimSpeed(CSuper::AnimationFrameUnit);
            TimeScale = 256;
            mpFrontEndSkater[i]->CycleAnim(0, 1);
            mpFrontEndSkater[i]->mExtraFlags |= CSuper::Mirrored;

            ++i;
        } while (i < SkaterStatsCount);
    }

    Create_BuildSkater(mpFrontEndSkater[CreatedSkaterIndex]);
    mpFrontEndSkater[CreatedSkaterIndex]->CycleAnim(0, 1);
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
 * Compact a PSX file in place.
 *
 * Copies the data that follows the file's packets to the header's data
 * offset, after a -1 marker word. The data moved is a table of model words,
 * four counted tables (entries of 1, 9, 129, and 1 words; the last holds
 * offsets that are rebased for the move), and one record per offset: five
 * header words plus pixel data sized from the fifth word (width in its high
 * half, height in its low half; halved when the second word is 0x10). The
 * heap block is then shrunk to the compacted size.
 *
 * @param pPSX  PSX file data in a heap block; compacted in place.
 */
void Spool_StripAnimFile(char *pPSX)
{
    char *pAnim;
    Uint32 *pNumModels;
    Uint32 NumModels;
    Uint32 *pStuff;
    Uint32 *pDest;
    Uint32 count;
    Sint32 i;
    Sint32 j;
    /* The second header word is the data offset; the third counts the
     * 36-byte directory rows, the last of which holds the model count. */
    pAnim = pPSX + ((Uint32 *)pPSX)[1];

    pNumModels = (Uint32 *)(((Uint32 *)pPSX)[2] * 36 + (Uint32)pPSX);
    NumModels = pNumModels[3];

    /* Data following the packets. */
    pStuff = Spool_SkipPackets((Uint32 *)pPSX);
    pDest = (Uint32 *)pAnim;

    /* Write sentinel */
    *pDest = (Uint32)-1;
    pDest++;

    /* Block 1: copy NumModels words */
    for (i = 0; i < NumModels; pStuff++, i++, pDest++)
    {
        *pDest = *pStuff;
    }

    /* Block 2: read count, copy count words */
    count = *pStuff;
    pStuff++;
    *pDest = count;
    pDest++;

    for (i = 0; i < (Sint32)count; pStuff++, i++, pDest++)
    {
        *pDest = *pStuff;
    }

    /* Block 3: read count, then 9 words per entry */
    count = *pStuff;
    pStuff++;
    *pDest = count;
    pDest++;

    j = 0;
    if ((Sint32)count > 0)
    {
        i = 0;
        do
        {
            *pDest = *pStuff;
            pStuff++;
            i++;
            pDest++;
        } while (i < 9 || (j++, i = 0, j < (Sint32)count));
    }

    /* Block 4: read count, then 129 words per entry */
    count = *pStuff;
    pStuff++;
    *pDest = count;
    pDest++;

    j = 0;
    if ((Sint32)count > 0)
    {
        i = 0;
        do
        {
            *pDest = *pStuff;
            pStuff++;
            i++;
            pDest++;
        } while (i < 129 || (j++, i = 0, j < (Sint32)count));
    }

    /* Block 5: read count, then count pointer-relocated words */
    count = *pStuff;
    pStuff++;
    *pDest = count;
    pDest++;

    i = 0;
    while (i < (Sint32)count)
    {
        Uint32 reloc = (Uint32)((char *)pStuff - (char *)pDest);
        Uint32 value = *pStuff;
        pStuff++;
        i++;
        *pDest = value - reloc;
        pDest++;
    }

    /* Block 6: for each block-5 entry, copy 5 header words + pixel data */
    {
        Sint32 i = 0;

        if ((Sint32)count > 0)
        {
            Uint32 mask = 0xFFFF0000;

            do
            {
                Uint32 word0, word1, word2, word3, word4;
                Sint32 width, height;
                Sint32 pixelSize;

                /* Copy 5 header words (20 bytes) */
                word0 = *pStuff;
                pStuff++;
                *pDest = word0;
                pDest++;
                word1 = *pStuff;
                pStuff++;
                *pDest = word1;
                pDest++;
                word2 = *pStuff;
                pStuff++;
                *pDest = word2;
                pDest++;
                word3 = *pStuff;
                pStuff++;
                *pDest = word3;
                pDest++;
                word4 = *pStuff;
                *pDest = word4;

                /* Extract dimensions from word4: upper 16 = width, lower 16 = height */
                width = (word4 & mask) >> 16;
                height = word4 & 0xFFFF;
                pixelSize = width * height;
                pStuff++;
                pDest++;

                /* Halve the pixel data size when word1 is 0x10. */
                if (word1 == 16)
                {
                    pixelSize >>= 1;
                }

                /* Align pixel data size: add 4 then subtract remainder */
                {
                    Sint32 numBytes = pixelSize + 4;
                    pixelSize = numBytes - (pixelSize & 3);
                }

                /* Copy pixel data words */
                {
                    Sint32 j = 0;
                    while (j < pixelSize / 4 - 1)
                    {
                        *pDest = *pStuff;
                        pStuff++;
                        pDest++;
                        j++;
                    }
                }

                i++;
            } while (i < (Sint32)count);
        }
    }

    /* Shrink allocation to actual used size */
    Mem_Shrink(pPSX, (Uint32)((char *)pDest - pPSX));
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
    PSXRegion[AnimRegion].Usable = 0;
    PSXRegion[AnimRegion].pHooks = 0;
    PSXRegion[AnimRegion].ppModels = 0;

    sprintf(PSXRegion[AnimRegion].Filename, "%s", "anims_fe");

    PSXRegion[AnimRegion].TexturesInRAM = 0;
    PSXRegion[AnimRegion].KeepTexturesInRAM = 0;
    PSXRegion[AnimRegion].WhichHeap = 1;
    PSXRegion[AnimRegion].pPSX = (Uint32 *)Mem_New(size, 0, 1);
    Mem_Copy(PSXRegion[AnimRegion].pPSX, preAnimFile, size);

    ProcessNewPSX(AnimRegion);

    Sint16 FrontEndAnimations[3] = {0, -1, -1};
    Spool_StripModel(AnimRegion, FrontEndAnimations);
    PSXRegion[AnimRegion].Usable = 2;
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
                0, 1);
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
 * Creates the dot sprite used to draw the ability meters.
 *
 * @param homeX    Screen X the meters move towards and rest at.
 * @param homeY    Screen Y the meters move towards and rest at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
StatsScreenElement::StatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{

    SpriteScreenElement *obj = new SpriteScreenElement("s2dots.bmp", 0, 0, -1, -1, 0, 0);
    mpDots = obj;
}

/**
 * Destroys the dot sprite and the element list.
 */
StatsScreenElement::~StatsScreenElement()
{
    delete mpDots;

}

/**
 * Draw the selected skater's ten ability meters using the dot sprite and a
 * clipping box scaled to each ability value.
 *
 * @param x  Horizontal offset added to the meters' screen position.
 * @param y  Vertical offset added to the meters' screen position; rows are
 *           8 pixels apart.
 */
void StatsScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 i = 0;

    do
    {
        SetClippingBox2(0, 0, DbScreenWidth, DbScreenHeight);
        mpDots->draw(
            mScreenX + x,
            mScreenY + y + i * 8);
        SetClippingBox2(
            mScreenX,
            0,
            (Uint32)Stats[SelectedSkater].Ability[i] * 12,
            240);
        i = i + 1;
    } while (i < 10);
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
 * @param homeX    Screen X the prompt moves towards and rests at.
 * @param homeY    Screen Y the prompt moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
MultiPlayerScreenElement::MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    char test[128];
    TextScreenElement *obj;

    MultiPlayerListCount = 0;
    mpFont = pFont;
    mFlash = 0;

    sprintf(test, "dummy");
    obj = new TextScreenElement(test, mpFont, 64, 6, -1, -1);
    addItem(obj);

    sprintf(test, "choose skater");
    obj = new TextScreenElement(test, mpFont, 26, 22, -1, -1);
    addItem(obj);
    this->refresh();
}

/**
 * Destroy the multiplayer prompt and its child elements.
 */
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
 * Moves the prompt to screen X 512, off the right edge, so it slides back in
 * to its home position.
 */
void MultiPlayerScreenElement::ResetStartingLocation()
{
    this->mScreenX = DbScreenWidth;
}
