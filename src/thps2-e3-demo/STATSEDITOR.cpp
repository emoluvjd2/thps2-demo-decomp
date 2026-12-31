// STATSEDITOR.cpp -- The screen where skill points are bought for a skater.

#include "TYPES.h"
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "STATSEDITOR.h"
#include "CAREER.h"
#include "CREATE.h"
#include "CSUPER.h"
#include "CUSTOMSKATER.h"
#include "DB.h"
#include "DBAPI.h"
#include "DIALOGBOX.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "IMAGE.h"
#include "LEVELUPWINDOW.h"
#include "M3D.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MEM.h"
#include "PAD.h"
#include "PDOUBLEBUFFER.h"
#include "PLAYERSELECT_DATA.h"
#include "PROMPTSCREENELEMENT.h"
#include "RFRONT.h"
#include "SCAMERA.h"
#include "SFX.h"
#include "SLIGHT.h"
#include "SOUNDLEVELS.h"
#include "SPOOL.h"
#include "STATS.h"
#include "SVIEWPORT.h"
#include "UTILS.h"

/** How far the skater turns in a frame while a button is held. */
static const Sint32 TurnSpeed = 60;

/** Menu item that leaves the list of skills, and the number of items with it. */
static const Sint32 ContinueItem = -1;
static const Sint32 StatsMenuItemCount = NUMSTATS + 1;

/** Y of the first line of the list of skills, and the way to the next line. */
static const Sint32 FirstSkillY = 47;
static const Sint32 SkillLineHeight = 13;

/** Place of the skater, right of the menu. */
static const Sint32 SkaterX = 150 * ONE;

/** View of the skater. */
static SViewport CreateViewport1 = {SCREENWIDTH, SCREENHEIGHT, 0, 0, DefaultHither, DefaultYon, FullViewTanHalf, 0, 0, 0};
static SViewport *pViewport = &CreateViewport1;

/** Light on the skater. */
static SLight Skater_CreateLight = {
    {{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}},
    0,
    {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}},
    0,
    {2176, 2176, 2176},
};

/** Build the screen: the skater, the menu of skills, the title, the prompts and the panel with the cash. */
StatsEditor::StatsEditor() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mpDots = new Sprite2("s2dots.bmp", 1, 0, 0);

    mpLeftArrow = new Sprite2("s2arrow6.bmp", 1, 0, 0);
    mpLeftArrow->JustX = JUST_RIGHT;
    mpLeftArrow->JustY = JUST_CENTER;

    mpRightArrow = new Sprite2("s2arrow7.bmp", 1, 0, 0);
    mpRightArrow->JustX = JUST_LEFT;
    mpRightArrow->JustY = JUST_CENTER;

    set_up_3d();
    set_up_fonts();
    set_up_menu();

    char *pName;
    if (SelectedSkater == SKATER_CUSTOM)
        pName = GCareer.CustomSkater[0].Name;
    else
        pName = Stats[SelectedSkater].Name;

    ScreenElement *pElement;
    pElement = new TextScreenElement(pName, &mTitleFont, 170, 35, StartAtHome, StartAtHome);
    addItem(pElement);
    pElement = new SpriteScreenElement("s2crskw1.bmp", 32, 42, -256, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(pElement);
    mpTitle = (SpriteScreenElement *)pElement;
    pElement = new PromptScreenElement("s2prmpt5.bmp", "select", &mPromptFont, 63, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt4.bmp", "change", &mPromptFont, 158, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt1.bmp", "accept", &mPromptFont, 276, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt2.bmp", "back", &mPromptFont, 382, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);

    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();

    mpLevelUpWindow = new LevelUpWindow(&mMenuFont, &mPromptFont, 301, 161, StartAtHome, StartAtHome);
    addItem(mpLevelUpWindow);
    mpDialogBox = 0;
}

/** Delete the skater, its regions, the menu and the pictures. */
StatsEditor::~StatsEditor()
{
    ClearRegion(mAnimRegion, 1, 0);
    delete mpBuildSkater;
    delete mpBackground;
    delete mpMenu;
    delete mpProperties;
    delete mpMenuProps;
    delete mpValueProperties;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mpDialogBox;
    delete mpDots;
    delete mpLeftArrow;
    delete mpRightArrow;
    if (SelectedSkater == SKATER_CUSTOM)
    {
        Create_FreeCustomSkater(GCustomSkater[0]);
        GCustomSkater[0] = 0;
    }
    else
    {
        ClearRegion(mModelRegion, 1, 0);
        // The animations are already gone; clearing them again is harmless.
        ClearRegion(mAnimRegion, 1, 0);
    }
}

/** Copy the fonts of the title, the values, the prompts and the menu. */
void StatsEditor::set_up_fonts()
{
    mTitleFont = *FontManager::GetFont("s2font1.fnt");
    mTitleFont.JustX = JUST_CENTER;
    mTitleFont.JustY = JUST_BASELINE;
    mTitleFont.setRGB(128, 128, 128);
    mTitleFont.Shadow = false;
    mTitleFont.SpaceX = 0;
    mTitleFont.SpaceY = 0;
    mTitleFont.Scale = NormalTextScale;

    mFont = *FontManager::GetFont("s2skata2.fnt");
    mFont.JustX = JUST_LEFT;
    mFont.JustY = JUST_BASELINE;
    mFont.setRGB(128, 128, 128);
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;

    mPromptFont = *FontManager::GetFont("s2font2.fnt");
    mPromptFont.JustX = JUST_LEFT;
    mPromptFont.JustY = JUST_BASELINE;
    mPromptFont.setRGB(128, 128, 128);
    mPromptFont.Shadow = false;
    mPromptFont.SpaceX = 0;

    mMenuFont = *FontManager::GetFont("s2menu1.fnt");
    mMenuFont.JustX = JUST_LEFT;
    mMenuFont.JustY = JUST_BASELINE;
    mMenuFont.setRGB(128, 128, 128);
    mMenuFont.Shadow = false;
    mMenuFont.SpaceX = 0;
    mMenuFont.SpaceY = 0;
    mMenuFont.Scale = NormalTextScale;
}

/**
 * Place the camera and load the current player's skater: one built by the
 * player from its parts, any other in the first costume. The skater shows its
 * first animation.
 */
void StatsEditor::set_up_3d()
{
    mAnimRegion = Spool_GetReducedAnim("anims_fe", 0);
    TimeScale = NormalTimeScale;

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = -50;
    MikeCamera[0].Position.vz = -300;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mpBuildSkater = new CSuper;
    mpBuildSkater->mpLight = &Skater_CreateLight;
    mpBuildSkater->mPos.vx = SkaterX;

    if (SelectedSkater == SKATER_CUSTOM)
    {
        GCustomSkater[0] = Create_InitCustomSkater(mAnimRegion, 0);
        mModelRegion = GCustomSkater[0]->GetRegion();
        Create_BuildCustomSkater(GCustomSkater[0], mpBuildSkater);
    }
    else
    {
        mModelRegion = Spool_GetReducedSkater(GetPSXName(SelectedSkater), mAnimRegion);
        mpBuildSkater->InitItem(GetPSXName(SelectedSkater));

        char *animParts[MaxPartNames];
        char *skaterParts[MaxPartNames];
        Sint32 numAnimParts = 0;
        Sint32 numSkaterParts = 0;
        char *pAnimFile = Spool_LoadPSH("sk2anim", animParts, 0, &numAnimParts, MaxPartNames);
        char *pSkaterFile = Spool_LoadPSH(GetPSXName(SelectedSkater), skaterParts, 0, &numSkaterParts, MaxPartNames);
        mpBuildSkater->CalculateAnimOrder(animParts, numAnimParts, skaterParts, numSkaterParts);
        Mem_Delete(pAnimFile);
        Mem_Delete(pSkaterFile);
    }

    mpBuildSkater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    mpBuildSkater->CycleAnim(0, 1);
}

/** Build the menu: one item for each skill and one to continue. */
void StatsEditor::set_up_menu()
{
    mpMenu = new ScrollingMenu2(42, FirstSkillY, 239, 150, JUST_LEFT, 3, 6, true);

    mpProperties = new TextMenuProperties;
    mpProperties->TheFont = *FontManager::GetFont("s2font1.fnt");
    mpProperties->TheFont.JustX = JUST_LEFT;
    mpProperties->TheFont.JustY = JUST_BASELINE;
    mpProperties->TheFont.setRGB(128, 128, 128);
    mpProperties->TheFont.Shadow = false;
    mpProperties->TheFont.SpaceX = 0;
    mpProperties->TheFont.SpaceY = 0;
    mpProperties->BigScale = NormalTextScale;
    mpProperties->NormalScale = NormalTextScale;

    mpMenuProps = new TextMenuProperties;
    mpMenuProps->TheFont = *FontManager::GetFont("s2menu1.fnt");
    mpMenuProps->TheFont.JustX = JUST_RIGHT;
    mpMenuProps->TheFont.JustY = JUST_BASELINE;
    mpMenuProps->TheFont.setRGB(255, 96, 32);
    mpMenuProps->TheFont.Shadow = false;
    mpMenuProps->TheFont.SpaceX = 0;
    mpMenuProps->TheFont.SpaceY = 0;
    mpMenuProps->BigScale = LargeTextScale;
    mpMenuProps->NormalScale = NormalTextScale;

    mpValueProperties = new TextMenuProperties;
    mpValueProperties->TheFont = *FontManager::GetFont("s2skata2.fnt");
    mpValueProperties->TheFont.JustX = JUST_CENTER;
    mpValueProperties->TheFont.JustY = JUST_BASELINE;
    mpValueProperties->TheFont.setRGB(255, 96, 32);
    mpValueProperties->TheFont.Shadow = false;
    mpValueProperties->TheFont.SpaceX = 0;
    mpValueProperties->TheFont.SpaceY = 0;
    mpValueProperties->BigScale = LargeTextScale;
    mpValueProperties->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    mpMenuItem[0] = new StatsMenuItem(STATS_AIR, "air", *mpMenuProps, mpDots, pProgress->Stats[STATS_AIR], mpLeftArrow, mpRightArrow);
    mpMenuItem[1] = new StatsMenuItem(STATS_HANGTIME, "hang time", *mpMenuProps, mpDots, pProgress->Stats[STATS_HANGTIME], mpLeftArrow, mpRightArrow);
    mpMenuItem[2] = new StatsMenuItem(STATS_OLLIE, "ollie", *mpMenuProps, mpDots, pProgress->Stats[STATS_OLLIE], mpLeftArrow, mpRightArrow);
    mpMenuItem[3] = new StatsMenuItem(STATS_SPEED, "speed", *mpMenuProps, mpDots, pProgress->Stats[STATS_SPEED], mpLeftArrow, mpRightArrow);
    mpMenuItem[4] = new StatsMenuItem(STATS_SPIN, "spin", *mpMenuProps, mpDots, pProgress->Stats[STATS_SPIN], mpLeftArrow, mpRightArrow);
    mpMenuItem[5] = new StatsMenuItem(STATS_LANDING, "landing", *mpMenuProps, mpDots, pProgress->Stats[STATS_LANDING], mpLeftArrow, mpRightArrow);
    mpMenuItem[6] = new StatsMenuItem(STATS_SWITCH, "switch", *mpMenuProps, mpDots, pProgress->Stats[STATS_SWITCH], mpLeftArrow, mpRightArrow);
    mpMenuItem[7] = new StatsMenuItem(STATS_RAILBALANCE, "rail bal", *mpMenuProps, mpDots, pProgress->Stats[STATS_RAILBALANCE], mpLeftArrow, mpRightArrow);
    mpMenuItem[8] = new StatsMenuItem(STATS_LIPBALANCE, "lip bal", *mpMenuProps, mpDots, pProgress->Stats[STATS_LIPBALANCE], mpLeftArrow, mpRightArrow);
    mpMenuItem[9] = new StatsMenuItem(STATS_MANUALS, "manuals", *mpMenuProps, mpDots, pProgress->Stats[STATS_MANUALS], mpLeftArrow, mpRightArrow);
    mpMenuItem[10] = new TextMenuItem(ContinueItem, "         continue", *mpMenuProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0) mpMenu->addItem(mpMenuItem[i]);
    }

    mpMenu->activate();

    for (Sint32 i = 0; i < MaxMenuItems - 1; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            if (mpMenuItem[i]->ID == ContinueItem)
                mpMenuItem[i]->setXY(mpMenuItem[i]->X + 60, 60 + i * SkillLineHeight);
            else
                mpMenuItem[i]->setXY(mpMenuItem[i]->X, FirstSkillY + i * SkillLineHeight);
        }
    }
}

/** Draw the skater, an open question, the menu with a line under each item, the other elements and the background. */
void StatsEditor::draw(Sint32 x, Sint32 y)
{
    M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
    M3d_BuildTransform(mpBuildSkater);
    M3d_Render(mpBuildSkater);
    M3d_RenderCleanup();
    if (mpDialogBox != 0) mpDialogBox->draw();
    for (Sint32 i = 0; i < StatsMenuItemCount; i++)
    {
        Sint32 lineX = mpMenuItem[i]->X;
        Sint32 lineY = mpMenuItem[i]->Y + mpMenuItem[i]->H + 2;
        DrawColoredBox2(lineX, lineY, 224, 1, 64, 64, 128);
    }
    mpMenu->draw();
    ScreenElementList::draw(mScreenX + x, mScreenY + y);
    if (mpBackground != 0) mpBackground->draw(0, 0, 1);
}

/** Turn the skater with L1 and R1, and move through the menu while no question is open. */
void StatsEditor::update()
{
    mpBuildSkater->InterleaveAI();
    if (Pad[0].LeftOne.Pressed) mpBuildSkater->mAngles.vy += TurnSpeed;
    if (Pad[0].RightOne.Pressed) mpBuildSkater->mAngles.vy -= TurnSpeed;
    mpBuildSkater->mPos.vx = SkaterX;
    if (mpDialogBox == 0)
    {
        if (Pad[0].Left.Triggered || Pad[0].Right.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        mpMenu->processPress(Menu_GetPress(0));
        mpMenu->update();
        mpLevelUpWindow->refresh();
    }
    ScreenElementList::update();
}

/**
 * Handle the answer to an open question, or the X and Triangle buttons. X on the last
 * item asks first when points were bought; on a skill it moves on to the next one.
 * Triangle gives the points back and leaves the screen.
 *
 * @return ResultNone while the screen goes on, ResultDone when it is done and ResultBack to go back.
 */
Sint32 StatsEditor::handlePress()
{
    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    if (mpDialogBox != 0)
    {
        Sint32 answer = mpDialogBox->processPress(Menu_GetPress(0));
        if (answer == DIALOG_YES) return ResultDone;
        if (answer == DIALOG_NO)
        {
            delete mpDialogBox;
            mpDialogBox = 0;
        }
        return ResultNone;
    }

    if (Pad[0].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        if (mpMenu->getHighlighted() == ContinueItem)
        {
            if (!mpLevelUpWindow->PointsChanged()) return ResultDone;
            mpDialogBox = new DialogBox(&mTitleFont, mpLevelUpWindow->GetConfirmationMessage(), 256, 120);
        }
        else
        {
            mpMenu->processPress(PressDown);
        }
    }
    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        mpLevelUpWindow->RestorePoints();
        return ResultBack;
    }
    return ResultNone;
}

/**
 * Show the screen for the chosen skater, on a black background, until the player
 * leaves it.
 *
 * @return MENU_BACK when the player went back, otherwise 0.
 */
Sint32 StatsEditor_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2menu1.fnt");
    FontManager::LoadFont("s2skata2.fnt");

    StatsEditor *pEditor = new StatsEditor;
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 result;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();
        result = pEditor->handlePress();
        if (result == StatsEditor::ResultDone || result == StatsEditor::ResultBack) break;
        pEditor->update();
        pEditor->draw(0, 0);
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }
        Db_DisplayDraw();
        PollHost();
    }

    Db_SkyColor = oldSkyColor;
    delete pEditor;
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2menu1.fnt");
    FontManager::UnloadFont("s2skata2.fnt");
    SuperMem_CheckForLeaks();

    if (result == StatsEditor::ResultBack) return MENU_BACK;
    return 0;
}
