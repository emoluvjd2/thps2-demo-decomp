// PLAYERSELECT.cpp -- The skater selection: the skater on show with name, biography,
// skills and career, and the menu for one skater

#include "PLAYERSELECT.h"
#include "SCREENELEMENTS.h"
#include "PROMPTSCREENELEMENT.h"
#include "CAREERSCREENELEMENT.h"
#include "PLAYERSELECTPANES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>
#include <STRINGS.H>
#include "ANGLE.h"
#include "CAREER.h"
#include "CBODY.h"
#include "CREATE.h"
#include "CSUPER.h"
#include "CUSTOMSKATER.h"
#include "DB.h"
#include "DEFAULTANIMATIONS.h"
#include "FILEIO.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "FRONTSCREENS.h"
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
#include "PLAYERSELECT_DATA.h"
#include "PRE.h"
#include "PREMGR.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "RELOC.h"
#include "RFRONT.h"
#include "SCAMERA.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "SLIGHT.h"
#include "SOUNDLEVELS.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "SKATERANIMS.h"
#include "STATS.h"
#include "STRLIB.h"
#include "SVIEWPORT.h"
#include "TYPES.h"
#include "UTILS.h"

Sint16 FrontEndAnimations[5] = {SKATER_ANIM_IDLE, SKATER_ANIM_KICK_OFF, EndOfAnimations, EndOfAnimations, 9999};

Sint32 MultiPlayerListCount = 0;

/** What was on screen when the selection was left: choosing, or the menu of a skater. */
static Sint32 KeptState = PlayerSelectScreen::STATE_SELECTPLAYER;

Sint32 GActivePlayer = 0;

/** What the entry of the built skater showed for each player. */
static Sint32 MultiPlayerSelected[MAX_MULTIPLAYER] = {0};

/** View of the skater on show. */
static SViewport CreateViewport1 = {SCREENWIDTH, SCREENHEIGHT, 0, 0, DefaultHither, DefaultYon, FullViewTanHalf, 0, 0, 0};
static SViewport *pViewport = &CreateViewport1;

/** Light on the skater on show. */
static SLight Skater_CreateLight = {
    {{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}},
    0,
    {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}},
    0,
    {2176, 2176, 2176},
};

/** Space between the picture of a button and the text of its prompt. */
enum { PROMPT_SPACING = 4 };

/**
 * Remember whether the player chooses a skater or uses the menu for one.
 */
void PlayerSelectScreen::SaveState()
{
    KeptState = mState;
}

/**
 * Go back to what was on screen last time.
 */
void PlayerSelectScreen::LoadState()
{
    mState = KeptState;
}

/**
 * Start with choosing a skater, by the first player.
 */
void PlayerSelect_ClearState(void)
{
    MultiPlayerListCount = 0;
    KeptState = PlayerSelectScreen::STATE_SELECTPLAYER;
}

/**
 * Go through the list of textures after the selection. Nothing is done with them. Best
 * guess: what was once done with them is gone from the game. The name is a best guess too.
 */
void PlayerSelect_WalkTextureList(void)
{
    GotoStartOfTextureList();
    while (NextTexture())
    {
    }
}

/**
 * Report whether the skater that is chosen was built by the player. The name is a best guess.
 */
bool CustomSkaterIsSelected(void)
{
    return SelectedSkater == SKATER_CUSTOM;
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
 * Builds the player-select screen's fonts, prompts, information panes, and
 * skater preview for the selected game mode.
 *
 * The modes from the career to the single session are for one player: the
 * career shows a career pane, free skate and the single session a full-window
 * skater preview instead.  Any other mode shows the multiplayer pane: trick,
 * graffiti, tag and Horse for two players, the rest for up to eight.
 *
 * @param gameMode  Front-end game mode used to select single/multiplayer panes.
 */
void PlayerSelectScreen::init(Sint32 gameMode)
{
    Spooler::SpoolMgr->Reset();
    mMulti = !OneSkaterAtATime(gameMode);
    if (gameMode == GAME_CONTEST) mMulti = 1;
    mState = STATE_SELECTPLAYER;
    LoadState();
    if (GPlayerSelectStartsWithConfigMenu)
    {
        GPlayerSelectStartsWithConfigMenu = 0;
        mState = STATE_CONFIGPLAYER;
    }
    if (PREMgr->inPRE("player.pre") == 0)
    {
        printf("loading pre file manually\n");
        PREMgr->loadPRE("player.pre", BIGHEAP);
    }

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

    mFont3 = *FontManager::GetFont("s2bio.fnt");
    mFont3.JustX = JUST_LEFT;
    mFont3.JustY = JUST_BASELINE;
    mFont3.setRGB(255, 255, 255);
    mFont3.Shadow = false;
    mFont3.SpaceX = 1;
    mFont3.SpaceY = 0;
    mFont3.Scale = NormalTextScale;
    mFont3.CharMap = Font::CHARMAP_LOWERCASE;

    mBackground = new Sprite2("s2bgd1.bmp", 1, 64, 64);
    mBackground->removeFromMemory();

    ScreenElement *item[MAX_SCREEN_ELEMENT];
    for (Sint32 i = 0; i < MAX_SCREEN_ELEMENT; ++i)
        item[i] = 0;

    item[0] = new PromptScreenElement("s2prmpt4.bmp", "select", &mFont1, 15, PromptY, StartAtHome, HiddenPromptY);
    item[1] = new PromptScreenElement("s2prmpt5.bmp", "scroll bio", &mFont1, 106, PromptY, StartAtHome, HiddenPromptY);
    item[2] = new PromptScreenElement("s2prmpt3.bmp", "/", &mFont1, 218, PromptY, StartAtHome, HiddenPromptY);
    item[3] = new PromptScreenElement("s2prmpt0.bmp", "rotate", &mFont1, 259, PromptY, StartAtHome, HiddenPromptY);
    item[11] = new PromptScreenElement("s2prmpt1.bmp", "accept", &mFont1, 345, PromptY, StartAtHome, HiddenPromptY);
    item[6] = new PromptScreenElement("s2prmpt2.bmp", "back", &mFont1, 431, PromptY, StartAtHome, HiddenPromptY);

    item[4] = new TextScreenElement("TEAM CHICKEN", &mFont2, 66, 35, StartAtHome, StartAtHome);
    mpNameElement = (TextScreenElement *)item[4];

    item[5] = new StatsScreenElement(154, 45, StartAtHome, StartAtHome);

    mpMultiScreenElement = 0;
    mpBioScreenElement = 0;
    mpMenuScreenElement = 0;

    if (mMulti != 0)
    {
        mpMultiScreenElement = new MultiPlayerScreenElement(&mFont2, 270, 163, SCREENWIDTH, 163);

        if (gameMode == GAME_TRICK || gameMode == GAME_GRAFFITI || gameMode == GAME_TAG || gameMode == GAME_HORSE)
        {
            mMaxPlayers = MaxSkatersInLevel;
        }
        else
        {
            mMaxPlayers = MAX_MULTIPLAYER;
        }
        item[7] = mpMultiScreenElement;
    }
    else if (gameMode != GAME_PRACTICE && gameMode != GAME_SINGLE)
    {
        mpCareerScreenElement = new CareerScreenElement(&mFont1, 244, 144, SCREENWIDTH, 144);
        item[7] = mpCareerScreenElement;
    }

    mpBioScreenElement = new BioScreenElement(&mFont3, 65, 127, -SCREENWIDTH, 127);
    item[8] = mpBioScreenElement;

    mpMenuScreenElement = new MenuScreenElement(&mFont2, 65, 127);
    item[9] = mpMenuScreenElement;

    for (Sint32 i = 0; i < MAX_SCREEN_ELEMENT; ++i)
    {
        if (item[i]) addItem(item[i]);
    }

    mpLayoutTool = new ScreenLayoutTool(this);

    item[10] = new SkaterScreenElement(gameMode == GAME_PRACTICE || gameMode == GAME_SINGLE, &mFont1, 340, 16, 340, -200);
    addItem(item[10]);
    mpSkaterScreenElement = (SkaterScreenElement *)item[10];

    PREMgr->unloadPRE("player.pre");
    refresh();
}

/**
 * Release the background and everything the skaters needed.
 */
PlayerSelectScreen::~PlayerSelectScreen()
{
    delete mBackground;
    delete mpLayoutTool;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/**
 * Show the panes for what the player is doing, then draw the screen and its
 * background.
 */
void PlayerSelectScreen::draw()
{
    if (mState == STATE_SELECTPLAYER)
    {
        mpBioScreenElement->mHide = 0;
        mpMenuScreenElement->mHide = 1;
        if (mpMultiScreenElement) mpMultiScreenElement->mHide = 0;
        mpSkaterScreenElement->HideArrows(0);
    }
    else
    {
        mpBioScreenElement->mHide = 1;
        mpMenuScreenElement->mHide = 0;
        if (mpMultiScreenElement) mpMultiScreenElement->mHide = 1;
        mpSkaterScreenElement->HideArrows(1);
    }

    ScreenElementList::draw(0, 0);
    mBackground->draw(0, 0, 1);
}

/**
 * Show the skater's name and the letter of his style, go on loading, and update the
 * panes.
 */
void PlayerSelectScreen::update()
{
    if (mpSkaterScreenElement->LoadIsSelected())
    {
        mpNameElement->setString("LOAD CHARACTER");
    }
    else if (CustomSkaterIsSelected())
    {
        mpNameElement->setString(GCareer.CustomSkater[SelectedCustomSkater].Name);
    }
    else
    {
        mpNameElement->setString(Stats[SelectedSkater].Name);
    }

    mpMenuScreenElement->SetStyleText(mpSkaterScreenElement->SecondCostume());
    mpLayoutTool->update(&mFont1);
    mpSkaterScreenElement->UpdateSpoolItems();
    ScreenElementList::update();
}

/**
 * Put the skater that was chosen on show.
 */
void PlayerSelectScreen::refresh()
{
    mpSkaterScreenElement->refresh();
}

/**
 * Handle the buttons while the player goes through the skaters: Up and Down scroll the
 * biography, Left and Right show another skater, X takes him and Triangle goes back to
 * the player before, or leaves the screen. The skater built by the player has a second
 * entry behind it, the memory card to load one from.
 *
 * @return ResultDone when a skater was taken, ResultBack when the first player went
 *         back, or ResultNone.
 */
Sint32 PlayerSelectScreen::handle_selectplayer_press()
{
    if (Pad[GActivePlayer].Down.Pressed)
        mpBioScreenElement->HandleDown();
    else if (Pad[GActivePlayer].Up.Pressed)
        mpBioScreenElement->HandleUp();

    if (Pad[GActivePlayer].Left.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        Pad[GActivePlayer].Left.Triggered = 0;
        if (CustomSkaterIsSelected())
        {
            mpSkaterScreenElement->mSelected--;
            if (mpSkaterScreenElement->mSelected < 0) SelectedSkater--;
        }
        else
        {
            SelectedSkater--;
            if (SelectedSkater < 0)
            {
                SelectedSkater = SKATER_CUSTOM;
                mpSkaterScreenElement->mSelected = SkaterScreenElement::SELECTED_CARD;
            }
        }
        refresh();
    }
    else if (Pad[GActivePlayer].Right.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        Pad[GActivePlayer].Right.Triggered = 0;
        if (CustomSkaterIsSelected())
        {
            mpSkaterScreenElement->mSelected++;
            if (mpSkaterScreenElement->mSelected > SkaterScreenElement::SELECTED_CARD) SelectedSkater = 0;
        }
        else
        {
            SelectedSkater++;
            if (CustomSkaterIsSelected()) mpSkaterScreenElement->mSelected = SkaterScreenElement::SELECTED_SKATER;
        }
        refresh();
    }

    if (Pad[GActivePlayer].X.Triggered)
    {
        Pad[GActivePlayer].X.Triggered = 0;
        if (!Stats[SelectedSkater].Available)
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            return ResultNone;
        }
        if (mpSkaterScreenElement->LoadIsSelected())
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            return ResultNone;
        }
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        return ResultDone;
    }

    if (mMulti)
    {
        if (Pad[GActivePlayer].Triangle.Triggered)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Pad[GActivePlayer].Triangle.Triggered = 0;
            MultiPlayerListCount--;
            if (MultiPlayerListCount < 0)
            {
                MultiPlayerListCount = 0;
                if (!Stats[SelectedSkater].Available) SelectedSkater = 0;
                MultiPlayerSelected[0] = 0;
                MultiPlayerSelected[1] = 0;
                return ResultBack;
            }
            SelectedSkater = MultiPlayerList[MultiPlayerListCount];
            mpSkaterScreenElement->mSelected = MultiPlayerSelected[MultiPlayerListCount];
            mpMultiScreenElement->ResetStartingLocation();
            refresh();
            return ResultNone;
        }
    }
    else if (Pad[0].Triangle.Triggered)
    {
        Pad[0].Triangle.Triggered = 0;
        // The entry is remembered for nothing: it is forgotten again just below.
        MultiPlayerSelected[0] = mpSkaterScreenElement->mSelected;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        if (!Stats[SelectedSkater].Available) SelectedSkater = 0;
        MultiPlayerSelected[0] = 0;
        MultiPlayerSelected[1] = 0;
        return ResultBack;
    }

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    return ResultNone;
}

/**
 * Handle the menu for one skater: go on with him, change his looks or skills, or go to
 * the skateshop. In a multiplayer game the next player chooses then.
 *
 * @return ResultDone when another screen comes next, ResultBack to choose a skater
 *         again, or ResultNone.
 */
Sint32 PlayerSelectScreen::handle_configplayer_press()
{
    Sint32 selection = mpMenuScreenElement->getSelection();
    if (selection != MenuScreenElement::MENU_NONE)
    {
        switch (selection)
        {
        case MenuScreenElement::MENU_CONTINUE:
            if (mMulti)
            {
                MultiPlayerList[MultiPlayerListCount] = SelectedSkater;
                MultiPlayerSelected[MultiPlayerListCount] = mpSkaterScreenElement->mSelected;
                MultiPlayerCostume[MultiPlayerListCount] = mpSkaterScreenElement->SecondCostume();
                MultiPlayerListCount++;
                SelectedSkater = 0;
                mpSkaterScreenElement->mSelected = SkaterScreenElement::SELECTED_SKATER;
                mpMultiScreenElement->ResetStartingLocation();
                if (MultiPlayerListCount >= mMaxPlayers)
                {
                    SelectedSkater = MultiPlayerList[0];
                    SelectedSkater2 = MultiPlayerList[1];
                    MultiPlayerListCount = mMaxPlayers - 1;
                    SaveState();
                    WhichScreen = LEVEL_SELECT;
                    break;
                }
                refresh();
                return ResultBack;
            }
            SaveState();
            WhichScreen = LEVEL_SELECT;
            if (!Stats[SelectedSkater].Available) SelectedSkater = 0;
            MultiPlayerSelected[0] = mpSkaterScreenElement->mSelected;
            MultiPlayerSelected[1] = mpSkaterScreenElement->mSelected;
            MultiPlayerCostume[0] = mpSkaterScreenElement->SecondCostume();
            break;

        case MenuScreenElement::MENU_APPEARANCE:
            if (SelectedSkater == SKATER_CUSTOM)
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
            break;

        case MenuScreenElement::MENU_EDITTRICKS: printf("going to TRICK EDITOR\n"); return ResultNone;

        case MenuScreenElement::MENU_SKATESHOP:
            WhichScreen = EQUIPMENT_SELECT;
            SaveState();
            break;
        }
        return ResultDone;
    }

    if (Pad[GActivePlayer].Triangle.Triggered)
    {
        Pad[GActivePlayer].Triangle.Triggered = 0;
        return ResultBack;
    }
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    return ResultNone;
}

/**
 * Handle the buttons: Square and Circle turn the skater, Select leaves the selection of a
 * multiplayer game, and the others depend on what the player is doing.
 *
 * @return ResultDone when another screen comes next, ResultBack when the player
 *         left the screen, or ResultNone.
 */
Sint32 PlayerSelectScreen::handlePress()
{
    Sint32 player = 0;
    if (mMulti && MultiPlayerListCount > 0) player = mMaxPlayers == MaxSkatersInLevel;
    GActivePlayer = player;

    if (mMulti && Pad[GActivePlayer].Select.Triggered)
    {
        Pad[GActivePlayer].Select.Triggered = 0;
        if (MultiPlayerListCount > 1)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            return ResultDone;
        }
        SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
    }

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
    }
    return ResultNone;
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

/**
 * Delete the prompt with its picture and text.
 */
PromptScreenElement::~PromptScreenElement()
{
}

/**
 * Get the width of the picture, the text and the space between them.
 *
 * @return Width in screen pixels.
 */
Sint32 PromptScreenElement::width()
{
    ScreenElement *pTextElement = mpItem[1];
    ScreenElement *pSpriteElement = mpItem[0];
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
ScoreScreenElement::ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y) : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    char newString[32];
    ScreenElement *item[1];

    mValue = 0;
    mTargetValue = value;
    mpFont = pFont;
    sprintf(newString, "$%6d", 0);

    item[0] = new TextScreenElement(newString, pFont, 0, 0, StartAtHome, StartAtHome);
    addItem(item[0]);
    mpScoreElement = (TextScreenElement *)item[0];
}

/** Destroy the amount and its text. */
ScoreScreenElement::~ScoreScreenElement()
{
}

/** Set the amount to move to, at most MaxShownCash. */
void ScoreScreenElement::setValue(Sint32 value)
{
    if (value > MaxShownCash) value = MaxShownCash;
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
 * Move the amount shown halfway to the target, or onto it from one away. A
 * negative target shows dashes.
 */
void ScoreScreenElement::update()
{
    Sint32 diff = mTargetValue - mValue;

    mValue += diff >> 1;
    if (diff >= -1 && diff <= 1) mValue = mTargetValue;

    char newString[32];
    if (mTargetValue >= 0)
        sprintf(newString, "$%6d", mValue);
    else
        sprintf(newString, "$   ---", mValue);
    mpScoreElement->setString(newString);
    ScreenElement::update();
}

/**
 * Build the summary of the chosen skater's career: earnings and cash over
 * their background, and the three medals.
 *
 * @param pFont    Font of the amounts.
 * @param homeX    Screen X to rest at.
 * @param homeY    Screen Y to rest at.
 * @param screenX  Starting screen X, or StartAtHome to start at home.
 * @param screenY  Starting screen Y, or StartAtHome to start at home.
 */
CareerScreenElement::CareerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[3];

    item[0] = new ScoreScreenElement(0, pFont, 166, 14);
    addItem(item[0]);
    item[1] = new ScoreScreenElement(0, pFont, 166, 26);
    addItem(item[1]);
    item[2] = new SpriteScreenElement("s2win4.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(item[2]);
    mpMedalIcons[0] = new SpriteScreenElement("s2medal1.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[1] = new SpriteScreenElement("s2medal2.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[2] = new SpriteScreenElement("s2medal3.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
}

/** Destroy the medals and the list. */
CareerScreenElement::~CareerScreenElement()
{
    delete mpMedalIcons[0];
    delete mpMedalIcons[1];
    delete mpMedalIcons[2];
}

/**
 * Draw the medal won in each competition, then the background and amounts.
 *
 * @param x  Horizontal offset of the parent.
 * @param y  Vertical offset of the parent.
 */
void CareerScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 competition = 0;

    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition)
        {
            Uint16 goals = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater)->GoalMask[i];
            if (goals & GOLD_MEDAL_MASK)
                mpMedalIcons[0]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            else if (goals & SILVER_MEDAL_MASK)
                mpMedalIcons[1]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            else if (goals & BRONZE_MEDAL_MASK)
                mpMedalIcons[2]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            competition++;
        }
    }
    for (Sint32 i = 0; i < mCount; i++)
        mpItem[i]->draw(mScreenX + x, mScreenY + y);
}

/**
 * Show the money that was earned and what is left of it.
 */
void CareerScreenElement::update()
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    ((ScoreScreenElement *)mpItem[0])->setValue(pProgress->CareerEarnings);
    ((ScoreScreenElement *)mpItem[1])->setValue(pProgress->Cash);
    ScreenElementList::update();
}

/**
 * Build the selected skater's scrollable biography pane: the scroll-bar and
 * window sprites. The first update writes the biography.
 *
 * @param pFont    Font for the biography text.
 * @param homeX    Screen X the pane moves toward and rests at.
 * @param homeY    Screen Y the pane moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 */
BioScreenElement::BioScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mSkater = -1;
    mpFont = pFont;
    addItem(new SpriteScreenElement("s2scroll.bmp", 2, BIO_SCROLLWIDGET_OFFSET_Y, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));
    addItem(new SpriteScreenElement("s2win3.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));

    mSize = 0;
    mBioTextCount = 0;
    for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
    {
        mpBioText[i] = 0;
    }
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
 * Write the biography again when the skater has changed, and put the scroll bar where the text is.
 */
void BioScreenElement::update()
{
    if (mSkater != SelectedSkater)
    {
        for (Sint32 i = 0; i < BIO_MAX_TEXT; i++)
        {
            delete mpBioText[i];
            mpBioText[i] = 0;
        }

        char **ppLine = Stats[SelectedSkater].BioText;
        Sint32 currY = BIO_TEXT_OFFSET_Y;
        mBioTextCount = 0;
        while (*ppLine)
        {
            if (**ppLine)
            {
                TextScreenElement *pLine = new TextScreenElement(*ppLine, mpFont, 23, currY, StartAtHome, StartAtHome);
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
        mSkater = SelectedSkater;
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
 * Build the skater on show: the arrows, the window, the body and the memory card.
 * Without the window he is shown larger.
 *
 * @param fullWindow  Whether there is no window around the skater.
 * @param pFont       Font for the loading label.
 * @param homeX       Screen X the element moves toward and rests at.
 * @param homeY       Screen Y the element moves toward and rests at.
 * @param screenX     Starting screen X, or StartAtHome.
 * @param screenY     Starting screen Y, or StartAtHome.
 */
SkaterScreenElement::SkaterScreenElement(Sint32 fullWindow, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mSkaterDataCache.SetScreenElement(this);
    mpFont = pFont;
    mFullWindow = fullWindow;
    mAnimRegion = -1;
    mSpoolingCustomSkater = 1;

    Sint32 rightArrowX = 80;
    if (!mFullWindow) rightArrowX = 150;

    ScreenElement *item[4];
    item[0] = new SpriteScreenElement("s2arrow1.bmp", -68, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(item[0]);
    item[1] = new SpriteScreenElement("s2arrow2.bmp", rightArrowX, 40, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(item[1]);

    mpSkaterWindow = 0;
    if (!mFullWindow)
    {
        item[3] = new SpriteScreenElement("s2win1.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(item[3]);
        item[3]->mDrawFirst = 1;
        mpSkaterWindow = item[3];
    }

    mFlash = 0;
    mpAnimHierData = 0;
    mAnimHierInfo.mPartCount = 0;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        mModelHierInfo[i].mPartCount = 0;
    for (Sint32 i = 0; i < CustomSkatersShown; i++)
        mpCustomSkater[i] = 0;
    mSelected = SELECTED_SKATER;

    LoadAllSkaters();
    mCardRegion = Spool_PSX("mem_card", FILE_PSX, 0, SMALLHEAP);
    Spool_Sync();

    Item *pItemList = &mCardItem;
    pItemList->Flags = 0;
    pItemList->Inquiry = 0;
    pItemList->Position.vx = 0;
    pItemList->Position.vy = -80 * ONE;
    pItemList->Position.vz = 60 * ONE;
    pItemList->Angles.vx = 0;
    pItemList->Angles.vy = 0;
    pItemList->Angles.vz = 0;
    pItemList->Frame = 0;
    pItemList->TintIndex = 0;
    pItemList->Anim = 0;
    pItemList->Model = 0;
    pItemList->Region = mCardRegion;
    pItemList->RGB = DefaultItemRGB;
    pItemList->NextItem = 0;

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    if (mFullWindow)
    {
        MikeCamera[0].Position.vx = 0;
        MikeCamera[0].Position.vy = -74;
        MikeCamera[0].Position.vz = -284;
        pViewport->TanHalf = 1706;
    }
    else
    {
        MikeCamera[0].Position.vx = 0;
        MikeCamera[0].Position.vy = -64;
        MikeCamera[0].Position.vz = -404;
        pViewport->TanHalf = 873;
    }
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    LoadAllIcons();

    mpDefaultFaceSprite = new Sprite2("s2face0.bmp", 1, 0, 0);
    mpDefaultFaceSprite->removeFromMemory();
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        mpFaceSprite[i] = 0;
    mAlwaysHideArrows = 0;
}

/**
 * Hide or show the arrows beside the skater.
 */
void SkaterScreenElement::HideArrows(Sint32 hide)
{
    mAlwaysHideArrows = hide;
}

/**
 * Delete the skaters, their pictures and the regions they are in.
 */
SkaterScreenElement::~SkaterScreenElement()
{
    for (Sint32 i = 0; i < CustomSkatersShown; i++)
    {
        Create_FreeCustomSkater(mpCustomSkater[i]);
        mpCustomSkater[i] = 0;
    }
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        delete mpFaceSprite[i];
    delete mpDefaultFaceSprite;

    if (PSXRegion[mModelRegionGeneric].Usable) ClearRegion(mModelRegionGeneric, 1, 0);
    PSXRegion[mModelRegionGeneric].Filename[0] = 0;
    Mem_Delete(mpAnimHierData);
    delete mpFrontEndSkater;
    ClearRegion(mAnimRegion, 1, 0);
    PSXRegion[mAnimRegion].Filename[0] = 0;
    ClearRegion(mCardRegion, 1, 0);
    PSXRegion[mCardRegion].Filename[0] = 0;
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

/** Bitmap and place of each icon, and what is added to the place in the large window. */
ICON_INFO mIconInfo[SkaterScreenElement::ICON_LOADING] = {
    {"s2icon1.bmp", -63, 14, 154, 62},
    {"s2icon2.bmp", -60, 14, 154, 62},
    {"s2icon3.bmp", -52, 79, 154, 62},
    {"s2icon4.bmp", -53, 76, 154, 62},
    {"s2icon7.bmp", -62, 76, 154, 62},
    {"s2icon5.bmp", -52, 100, 154, 62},
    {"s2icon6.bmp", -54, 100, 154, 62},
};

Sint32 MultiPlayerList[MAX_MULTIPLAYER] = {0};
Sint32 MultiPlayerCostume[MAX_MULTIPLAYER] = {0};

/**
 * Build the loading text and the icons.
 */
void SkaterScreenElement::LoadAllIcons()
{
    if (mFullWindow)
        mpIcon[ICON_LOADING] = new TextScreenElement("Loading...", mpFont, -15, 56, StartAtHome, StartAtHome);
    else
        mpIcon[ICON_LOADING] = new TextScreenElement("Loading...", mpFont, 36, 56, StartAtHome, StartAtHome);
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
    if (mSkaterDataCache.IsSkaterLoaded(SelectedSkater) && (!mSpoolingCustomSkater || SelectedSkater != SKATER_CUSTOM || LoadIsSelected()))
    {
        if (mFullWindow)
        {
            pViewport->yT = 5;
            pViewport->yB = 215;
            pViewport->xL = 226;
            pViewport->xR = 482;
        }
        else
        {
            pViewport->xL = mScreenX + x + mpSkaterWindow->GetScreenX() + 6;
            pViewport->xR = pViewport->xL + 131;
            pViewport->yT = mScreenY + y + mpSkaterWindow->GetScreenY() + 15;
            pViewport->yB = pViewport->yT + 112;
        }

        M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
        if (LoadIsSelected())
        {
            M3d_Render(&mCardItem);
        }
        else
        {
            M3d_BuildTransform(mpFrontEndSkater);
            Sint32 t1 = M3d_OTPushback;
            Sint32 t2 = M3d_OTPushback2;
            M3d_OTPushback = -32;
            M3d_OTPushback2 = 32;
            M3d_Render(mpFrontEndSkater);
            M3d_OTPushback = t1;
            M3d_OTPushback2 = t2;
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
    if (mpFaceSprite[SelectedSkater])
        mpFaceSprite[SelectedSkater]->draw(mScreenX + x - 38 + fullWindowFaceOffsetX, mScreenY + y + 32 + fullWindowFaceOffsetY, 0);
    else
        mpDefaultFaceSprite->draw(mScreenX + x - 38 + fullWindowFaceOffsetX, mScreenY + y + 32 + fullWindowFaceOffsetY, 0);
    ScreenElementList::draw(x, y);
}

/**
 * Return the name of the model of a skater in his first costume.
 */
char *GetPSXName(Sint32 skater)
{
    return Stats[skater].Costumes[0].PSXName;
}

/**
 * Return the name of the model of a skater in one of his costumes.
 */
char *GetPSXName(Sint32 skater, Sint32 costume)
{
    if (costume != 0) return Stats[skater].Costumes[1].PSXName;
    return Stats[skater].Costumes[0].PSXName;
}

/**
 * Return the name of the smaller model of a skater, for two players. The name is a best guess.
 */
char *GetPSXName2(Sint32 skater, Sint32 costume)
{
    if (costume != 0) return Stats[skater].Costumes[1].PSXName2;
    return Stats[skater].Costumes[0].PSXName2;
}

/**
 * Go on loading: first the textures of the skaters built by the player, then the
 * other skaters.
 */
void SkaterScreenElement::UpdateSpoolItems()
{
    if (mSpoolingCustomSkater)
    {
        mSpoolingCustomSkater = Create_UpdateCustomSkaters(CustomSkatersShown, mpCustomSkater) == 0;
    }
    else
    {
        mSkaterDataCache.Update(SelectedSkater);
    }
}

/**
 * Blink the arrows, show the loading text until the skater can be drawn, show the icons
 * for his origin, style and stance, and run his animation. The memory card turns.
 */
void SkaterScreenElement::update()
{
    mFlash++;
    if (mAlwaysHideArrows)
    {
        mpItem[0]->mHide = 1;
        mpItem[1]->mHide = 1;
    }
    else
    {
        mpItem[0]->mHide = mFlash > ARROW_ON_TIME;
        mpItem[1]->mHide = mFlash > ARROW_ON_TIME;
    }

    if (mSpoolingCustomSkater && SelectedSkater == SKATER_CUSTOM)
        mpIcon[ICON_LOADING]->mHide = 0;
    else if (!mSkaterDataCache.IsSkaterLoaded(SelectedSkater) && Stats[SelectedSkater].Available)
        mpIcon[ICON_LOADING]->mHide = 0;
    else
        mpIcon[ICON_LOADING]->mHide = 1;

    if (mFlash >= ARROW_FLASH_TIME) mFlash = 0;

    mpIcon[ICON_CUSTOM]->mHide = !CustomSkaterIsSelected();
    mpIcon[ICON_PRO]->mHide = !mpIcon[ICON_CUSTOM]->mHide;
    mpIcon[ICON_STREET]->mHide = Stats[SelectedSkater].Ability[SkaterStyleSlot] != STYLE_STREET;
    mpIcon[ICON_VERT]->mHide = Stats[SelectedSkater].Ability[SkaterStyleSlot] != STYLE_VERT;
    mpIcon[ICON_ALLAROUND]->mHide = Stats[SelectedSkater].Ability[SkaterStyleSlot] != STYLE_ALLAROUND;
    mpIcon[ICON_REGULAR]->mHide = Stats[SelectedSkater].Ability[SkaterStanceSlot] != StanceRegular;
    mpIcon[ICON_GOOFY]->mHide = Stats[SelectedSkater].Ability[SkaterStanceSlot] != StanceGoofy;

    ScreenElementList::update();
    mpFrontEndSkater->InterleaveAI();
    mCardItem.Angles.vy = (mCardItem.Angles.vy + CardTurnStep) & AngleMask;
}

/**
 * Put the chosen skater on show.
 */
void SkaterScreenElement::refresh()
{
    ShowSkater();
}

/**
 * Test whether the entry that loads a skater is on show.
 */
bool SkaterScreenElement::LoadIsSelected()
{
    return mSelected == SELECTED_CARD;
}

/**
 * Build the body that shows every skater, with the animations for the menus. The
 * skaters built by the player use the same animations.
 */
void SkaterScreenElement::LoadAllSkaters()
{
    if (!Stats[SelectedSkater].Available) SelectedSkater = 0;

    mpFrontEndSkater = new CSuper;
    mAnimRegion = Spool_GetReducedAnim("anims_fe", 0);
    Create_InitCustomSkaters(mAnimRegion, CustomSkatersShown, mpCustomSkater);

    mpAnimHierData = Spool_LoadPSH("anims_fe", mAnimHierInfo.PSH_Hierarchy, 0, &mAnimHierInfo.mPartCount, MaxPartNames);

    mModelRegionGeneric = Spool_InitRegion();
    strcpy(PSXRegion[mModelRegionGeneric].Filename, "GENERIC");
    PSXRegion[mModelRegionGeneric].pHierarchy = PSXRegion[mAnimRegion].pHierarchy;
    PSXRegion[mModelRegionGeneric].pAnimFile = PSXRegion[mAnimRegion].pAnimFile;

    mpFrontEndSkater->mpLight = &Skater_CreateLight;
    mpFrontEndSkater->mPos.vx = 0;
    mpFrontEndSkater->mPos.vy = 0;
    mpFrontEndSkater->mPos.vz = 0;
    mpFrontEndSkater->mAngles.vy = Stats[0].FrontEndOrientation;
    mpFrontEndSkater->mRegion = mModelRegionGeneric;
    mpFrontEndSkater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    TimeScale = NormalTimeScale;
    mpFrontEndSkater->CycleAnim(0, 1);
    mpFrontEndSkater->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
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
 * Put the model of the chosen skater in the region of the one on show, and turn and
 * animate the body as he stands in the menus. The name is a best guess.
 */
void SkaterScreenElement::ShowSkater()
{
    if (SelectedSkater != SKATER_CUSTOM)
        mSkaterDataCache.SetPSXRegion(mModelRegionGeneric, SelectedSkater);
    else
        mSkaterDataCache.SetPSXRegion(mModelRegionGeneric, 0);

    mpFrontEndSkater->mAngles.vy = Stats[SelectedSkater].FrontEndOrientation;
    if (!LoadIsSelected())
    {
        if (CustomSkaterIsSelected())
        {
            Create_BuildCustomSkater(mpCustomSkater[mSelected], mpFrontEndSkater);
        }
        else
        {
            mpFrontEndSkater->mRegion = mModelRegionGeneric;
            mSkaterDataCache.PatchAnimOrder(mpFrontEndSkater, SelectedSkater);
        }
    }

    mpFrontEndSkater->mpLight = &Skater_CreateLight;
    mpFrontEndSkater->CycleAnim(Stats[SelectedSkater].FrontEndAnim, 1);
}

/**
 * Give the skater the other costume.
 */
void SkaterScreenElement::AlternateCostume()
{
    mSkaterDataCache.UpdateCostume();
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
    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        SetClippingBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 0);
        mpDots->draw(mScreenX + x, mScreenY + y + i * 8);
        SetClippingBox2(mScreenX, 0, Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater)->Stats[i] * 12, SCREENHEIGHT, 0);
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
 * Shows a "player N" label above "choose skater".
 *
 * @param pFont    Font for the prompt text.
 * @param homeX    Screen X the prompt moves toward and rests at.
 * @param homeY    Screen Y the prompt moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 */
MultiPlayerScreenElement::MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    char test[32];

    mpFont = pFont;

    sprintf(test, "dummy");
    addItem(new TextScreenElement(test, mpFont, 64, 6, StartAtHome, StartAtHome));

    sprintf(test, "choose skater");
    addItem(new TextScreenElement(test, mpFont, 26, 22, StartAtHome, StartAtHome));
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
    char text[32];
    sprintf(text, "player %d", MultiPlayerListCount + 1);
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
 * Build the menu. The skills can be changed in the career; the item for the tricks
 * cannot be chosen.
 */
MenuScreenElement::MenuScreenElement(Font *pFont, Sint32 x, Sint32 y) : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    if (FrontEnd2_GameMode == GAME_CAREER)
        mpMenu = new ScrollingMenu2(39, 130, 256, 100, JUST_CENTER, 3, 2, true);
    else
        mpMenu = new ScrollingMenu2(39, 140, 256, 100, JUST_CENTER, 3, 2, true);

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

    mpMenuItem[0] = new TextMenuItem(MENU_CONTINUE, "continue", *mpProps);
    mpMenuItem[1] = new TextMenuItem(MENU_APPEARANCE, "appearance", *mpProps);
    if (FrontEnd2_GameMode == GAME_CAREER) mpMenuItem[2] = new TextMenuItem(MENU_EDITSTATS, "edit stats", *mpProps);
    mpMenuItem[3] = new TextMenuItem(MENU_EDITTRICKS, "edit tricks", *mpProps);
    mpMenuItem[3]->Selectable = false;
    mpMenuItem[4] = new TextMenuItem(MENU_SKATESHOP, "skateshop", *mpProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i]) mpMenu->addItem(mpMenuItem[i]);
    }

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
}

/**
 * Go back to the first item.
 */
void MenuScreenElement::ResetChoice()
{
    mpMenu->setHighlighted(MENU_CONTINUE);
}

/**
 * Draw the menu and handle its buttons.
 */
void MenuScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mHide) return;

    mpMenu->draw();
    mpMenu->processPress(Menu_GetPress(GActivePlayer));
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
 * Name the item for the skater's looks: a style with a letter, or the appearance of a
 * skater built by the player. The name is a best guess.
 *
 * @param costume  Whether the skater wears his second costume.
 */
void MenuScreenElement::SetStyleText(Sint32 costume)
{
    char text[32];

    if (CustomSkaterIsSelected())
        sprintf(text, "appearance");
    else
        sprintf(text, "style %s", costume == 0 ? "A" : "B");
    mpMenuItem[1]->setText(text);
}

/**
 * Report whether the skater on show wears his second costume. The name is a best guess.
 */
bool SkaterScreenElement::SecondCostume()
{
    return mSkaterDataCache.mAlternateCostume[SelectedSkater] != 0;
}

/**
 * Run the skater selection until every player has a skater, another screen is asked for,
 * or the first player goes back.
 *
 * @param gameMode  Game mode the skaters are for.
 * @return MENU_BACK when the player went back, otherwise 0.
 */
Sint32 PlayerSelect_Main(Uint32 gameMode)
{
    for (Sint32 i = 0; i < MAX_MULTIPLAYER; i++)
    {
        MultiPlayerCostume[i] = 0;
        MultiPlayerSelected[i] = 0;
    }

    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2bio.fnt");

    PlayerSelectScreen *pPlayerSelectScreen = new PlayerSelectScreen(gameMode);

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 press;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        press = pPlayerSelectScreen->handlePress();
        if (press == PlayerSelectScreen::ResultDone || press == PlayerSelectScreen::ResultBack) break;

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

    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2bio.fnt");
    PlayerSelect_WalkTextureList();
    SuperMem_CheckForLeaks();

    if (press == PlayerSelectScreen::ResultBack) return MENU_BACK;
    return 0;
}
