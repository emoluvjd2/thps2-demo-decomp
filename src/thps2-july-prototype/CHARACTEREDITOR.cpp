// CHARACTEREDITOR.cpp -- The screen where the player builds or changes a skater.

#include "TYPES.h"
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CHARACTEREDITOR.h"
#include "APPEARANCEWINDOW.h"
#include "BIOWINDOW.h"
#include "CAREER.h"
#include "CREATE.h"
#include "CREATETEXTURESETDATABASE.h"
#include "CSUPER.h"
#include "CUSTOMSKATER.h"
#include "DB.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "M3D.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "FRONTEND2STATE.h"
#include "MAIN.h"
#include "MEM.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "PDOUBLEBUFFER.h"
#include "PLAYERS.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCAMERA.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "STATS.h"
#include "STATSWINDOW.h"
#include "TRICKDATABASE.h"
#include "TRICKWINDOW.h"
#include "UTILS.h"

/** Column of the title, and the one outside the screen that it comes in from. */
enum { TitleX = 32, HiddenTitleX = -256 };

/** Turn of the skater in each frame that Square or Circle is held. */
static const Sint32 TurnStep = 60;

/** Build the screen: the skater, its windows, the title and the prompts. */
CharacterEditor::CharacterEditor(Sint32 window, Sint32 existing) : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    Spooler::SpoolMgr->Reset();
    Create_ResetSpooling();
    mAnimRegion = Spool_GetReducedAnim("anims_fe", 0);

    mpBioWindow = new BioWindow(0, 0);
    addItem(mpBioWindow);
    mpStatsWindow = new StatsWindow(0, 0);
    addItem(mpStatsWindow);
    mpTrickWindow = new TrickWindow(0, 0);
    addItem(mpTrickWindow);

    CustomSkaterManager *pManager = new CustomSkaterManager;
    pManager->LoadForEditor(FrontEnd2_SkaterManager.GetCustomSkaterID());
    delete pManager;
    mpCustomSkater = new CustomSkater(FrontEnd2_SkaterManager.GetCustomSkaterID(), 0);
    mpCustomSkater->mForEditor = 1;
    mpCustomSkater->LoadColors(FrontEnd2_SkaterManager.GetCustomSkaterID());

    mpAppearanceWindow = new AppearanceWindow(mpCustomSkater, 0, 0);
    addItem(mpAppearanceWindow);

    mpTitle = new SpriteScreenElement("s2crskw1.bmp", TitleX, 42, HiddenTitleX, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(mpTitle);

    mViewport.xR = SCREENWIDTH;
    mViewport.yB = SCREENHEIGHT;
    mViewport.xL = 0;
    mViewport.yT = 0;
    mViewport.Hither = DefaultHither;
    mViewport.Yon = DefaultYon;
    mViewport.TanHalf = ModelViewTanHalf;
    // One lamp straight below, a stronger one straight above and a weak one along the view.
    mLight.LightMatrix[0][0] = 0;
    mLight.LightMatrix[0][1] = ONE;
    mLight.LightMatrix[0][2] = 0;
    mLight.LightMatrix[1][0] = 0;
    mLight.LightMatrix[1][1] = -ONE;
    mLight.LightMatrix[1][2] = 0;
    mLight.LightMatrix[2][0] = 0;
    mLight.LightMatrix[2][1] = 0;
    mLight.LightMatrix[2][2] = ONE;
    mLight.ColorMatrix[0][0] = 640;
    mLight.ColorMatrix[0][1] = 2944;
    mLight.ColorMatrix[0][2] = 320;
    mLight.ColorMatrix[1][0] = 640;
    mLight.ColorMatrix[1][1] = 2944;
    mLight.ColorMatrix[1][2] = 320;
    mLight.ColorMatrix[2][0] = 640;
    mLight.ColorMatrix[2][1] = 2944;
    mLight.ColorMatrix[2][2] = 320;
    mLight.BackColor[0] = 2176;
    mLight.BackColor[1] = 2176;
    mLight.BackColor[2] = 2176;

    mWindow = window;
    mExisting = existing;
    set_up_3d();
    set_up_fonts();

    mpName = new TextScreenElement(CURRENT_CUSTOM_SKATER.Name, &mTitleFont, 170, 35, StartAtHome, StartAtHome);
    addItem(mpName);

    mpPrompt[0] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mPromptFont, 30, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[0]);
    mpPrompt[1] = new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptChange, &mPromptFont, 105, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[1]);
    mpPrompt[2] = new PromptScreenElement("s2prmpt3.bmp", "/", &mPromptFont, 203, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[2]);
    mpPrompt[3] = new PromptScreenElement("s2prmpt0.bmp", GameText.pPromptRotate, &mPromptFont, 244, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[3]);
    mpPrompt[4] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mPromptFont, 330, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[4]);
    mpPrompt[5] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mPromptFont, 416, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[5]);

    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();

    mWeight = CURRENT_CUSTOM_SKATER.Weight;
    mStyle = CURRENT_CUSTOM_SKATER.Style;
}

/** Delete the skater and the background, and keep the colors in the career. */
CharacterEditor::~CharacterEditor()
{
    ClearRegion(mAnimRegion, 1, 0);
    delete mpSkater;
    mpCustomSkater->SaveColors(FrontEnd2_SkaterManager.GetCustomSkaterID());
    delete mpBackground;
    delete mpCustomSkater;
}

/**
 * Place the camera, put the chosen head, clothes and shoes on the skater, and
 * show it with its first animation.
 */
void CharacterEditor::set_up_3d()
{
    TimeScale = NormalTimeScale;

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = -140;
    MikeCamera[0].Position.vz = -130;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mpCustomSkater->Init(FrontEnd2_SkaterManager.GetCustomSkaterID());
    mpCustomSkater->SetTextures(HEAD_BODY_GROUP, mpAppearanceWindow->mPart[HEAD_BODY_GROUP], mpAppearanceWindow->mSkinTone);
    mpCustomSkater->SynchronizeFace(
        mpAppearanceWindow->mPart[UPPER_LOGO], mpAppearanceWindow->mPart[LOWER_BODY_GROUP], mpAppearanceWindow->mPart[SHIN_BODY_GROUP], mpAppearanceWindow->mSkinTone);
    mpCustomSkater->SetTextures(SHOE_BODY_GROUP, mpAppearanceWindow->mPart[SHOE_BODY_GROUP], mpAppearanceWindow->mSkinTone);

    mpSkater = new CSuper;
    mpSkater->mpLight = &mLight;
    mpSkater->mPos.vx = 0;
    mpSkater->mPos.vy = 0;
    mpSkater->InitItem(mpCustomSkater->GetRegionName());
    Front_PatchAnimRegion(mpCustomSkater->GetRegion(), mAnimRegion, 1);
    mpCustomSkater->PatchAnimationOrder(mpSkater);
    mpSkater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    mpSkater->CycleAnim(0, 1);
    mpCustomSkater->Fatten(mpSkater);
}

/** Copy the fonts of the name and the prompts. */
void CharacterEditor::set_up_fonts()
{
    mTitleFont = *FontManager::GetFont("s2font1.fnt");
    mTitleFont.JustX = JUST_CENTER;
    mTitleFont.JustY = JUST_BASELINE;
    mTitleFont.setRGB(128, 128, 128);
    mTitleFont.Shadow = false;
    mTitleFont.SpaceX = 0;
    mTitleFont.SpaceY = 0;
    mTitleFont.Scale = NormalTextScale;

    mPromptFont = *FontManager::GetFont("s2font2.fnt");
    mPromptFont.JustX = JUST_LEFT;
    mPromptFont.JustY = JUST_BASELINE;
    mPromptFont.setRGB(128, 128, 128);
    mPromptFont.Shadow = false;
    mPromptFont.SpaceX = 0;
}

/** Go to a window. The title slides in again and every menu starts at its top. */
void CharacterEditor::SetWindow(Sint32 window)
{
    mpTitle->mHomeX = HiddenTitleX;
    mpTitle->SnapToHomeX();
    mpTitle->mHomeX = TitleX;
    mWindow = window;
    mpBioWindow->ResetMenu();
    mpStatsWindow->ResetMenu();
    mpTrickWindow->reset_menus();
    mpAppearanceWindow->ResetMenu();
    mpAppearanceWindow->UpdateColors();
}

/**
 * Turn the skater with Square and Circle, load its textures, show the parts of
 * the present window, and put a new name, style or weight on the screen. The
 * skater is not turned among the tricks.
 */
void CharacterEditor::update()
{
    mpSkater->InterleaveAI();
    if (mWindow != CREATE_EDITTRICKS)
    {
        if (Pad[0].Square.Pressed) mpSkater->mAngles.vy += TurnStep;
        if (Pad[0].Circle.Pressed) mpSkater->mAngles.vy -= TurnStep;
    }

    mWasLoading = mLoading;
    mLoading = !CustomSkater::UpdateSpooling();
    if (!mLoading && mWasLoading) mpAppearanceWindow->UpdateColors();

    mpName->setString(CURRENT_CUSTOM_SKATER.Name);

    mpStatsWindow->mHide = 1;
    mpBioWindow->mHide = 1;
    mpTrickWindow->mHide = 1;
    mpAppearanceWindow->mHide = 1;
    mpTitle->mHide = 0;
    mpName->mHide = 0;
    show_prompts(true);

    switch (mWindow)
    {
    case CREATE_EDITPERSONALINFO:
        mpBioWindow->mHide = 0;
        mpTitle->mHide = mpBioWindow->IsEnteringName();
        mpName->mHide = mpBioWindow->IsEnteringName();
        show_prompts(!mpBioWindow->IsEnteringName());
        break;
    case CREATE_EDITAPPEARANCE: mpAppearanceWindow->mHide = 0; break;
    case CREATE_EDITSTATS: mpStatsWindow->mHide = 0; break;
    case CREATE_EDITTRICKS:
        mpTrickWindow->mHide = 0;
        show_prompts(false);
        break;
    }

    if (mStyle != CURRENT_CUSTOM_SKATER.Style)
    {
        if (CURRENT_CUSTOM_SKATER.HasPoints) mpStatsWindow->ChangeStyle();
        mStyle = CURRENT_CUSTOM_SKATER.Style;
    }
    if (mWeight != CURRENT_CUSTOM_SKATER.Weight)
    {
        mpCustomSkater->update_model();
        mWeight = CURRENT_CUSTOM_SKATER.Weight;
    }
    if (mpCustomSkater->mChanged) mpCustomSkater->Fatten(mpSkater);
    ScreenElementList::update();
    mpCustomSkater->PatchAnimationOrder(mpSkater);
}

/** Draw the skater, the elements of the screen and the background. */
void CharacterEditor::draw(Sint32 x, Sint32 y)
{
    SCamera *pCamera = &MikeCamera[0];
    SViewport *pView = &mViewport;

    mpSkater->mPos.vx = 0;
    mpSkater->mPos.vy = 0;
    mpSkater->mPos.vz = 0;
    mpAppearanceWindow->SetCamera(pCamera, pView);
    M3dMaths_SetIdentityRotation(&pCamera->Transform);
    M3dMaths_RotMatrixYXZ(&pCamera->Angles, &pCamera->Transform);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3d_RenderSetup(pCamera, pView, pDoubleBuffer->OrderingTable);
    M3d_BuildTransform(mpSkater);
    M3d_Render(mpSkater);
    M3d_RenderCleanup();
    ScreenElementList::draw(mScreenX + x, mScreenY + y);
    if (mpBackground != 0) mpBackground->draw(0, 0, 1);
}

/**
 * Let the present window handle the pad and go to the window before or after
 * it. The editor ends past the last window and before the first, and with any
 * window when the skater existed already.
 *
 * @return WINDOW_OPEN, or how the editor was left.
 */
Sint32 CharacterEditor::handlePress()
{
    Sint32 result = WINDOW_OPEN;
    Sint32 previous = mWindow;
    Sint32 next = mWindow;

    switch (mWindow)
    {
    case CREATE_EDITPERSONALINFO:
        result = mpBioWindow->handlePress();
        next = CREATE_EDITAPPEARANCE;
        break;
    case CREATE_EDITAPPEARANCE:
        result = mpAppearanceWindow->handlePress();
        previous = CREATE_EDITPERSONALINFO;
        next = CREATE_EDITSTATS;
        break;
    case CREATE_EDITSTATS:
        result = mpStatsWindow->handlePress();
        previous = CREATE_EDITAPPEARANCE;
        next = CREATE_EDITTRICKS;
        break;
    case CREATE_EDITTRICKS:
        result = mpTrickWindow->handlePress();
        previous = CREATE_EDITSTATS;
        break;
    }
    mpAppearanceWindow->StoreColors();

    if (mExisting) return result;

    if (result == WINDOW_ACCEPTED)
    {
        if (next == mWindow) return WINDOW_ACCEPTED;
        SetWindow(next);
    }
    if (result == WINDOW_CLOSED)
    {
        if (previous == mWindow) return WINDOW_CLOSED;
        SetWindow(previous);
    }
    return WINDOW_OPEN;
}

/** Show or hide the prompts for the buttons. */
void CharacterEditor::show_prompts(bool show)
{
    for (Sint32 i = 0; i < PromptCount; i++)
        mpPrompt[i]->mHide = !show;
}

/**
 * Show the screen, on a black background, until the player leaves it or the game
 * starts over.
 *
 * @param window    The first window.
 * @param existing  Whether only that window is shown, for a skater the player has already chosen.
 * @return MENU_BACK when the player went back, otherwise 0.
 */
Sint32 CharacterEditor_Main(Sint32 window, Sint32 existing)
{
    Set_Selected_Skater(GetCustomSkaterIndex(FrontEnd2_SkaterManager.GetCustomSkaterID()), OnlyPlayer);
    GCreateTextureSetDatabase = FrontEnd2_TextureSetDatabase;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2menu1.fnt");
    FontManager::LoadFont("s2skata2.fnt");
    FontManager::LoadFont("s2symbol.fnt");

    CharacterEditor *pEditor = new CharacterEditor(window, existing);
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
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
        if (result == WINDOW_ACCEPTED || result == WINDOW_CLOSED || SoftReboot()) break;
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

    Spooler::SpoolMgr->Reset();
    Create_ResetSpooling();
    delete pEditor;
    Db_SkyColor = oldSkyColor;
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2menu1.fnt");
    FontManager::UnloadFont("s2skata2.fnt");
    FontManager::UnloadFont("s2symbol.fnt");
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    SuperMem_CheckForLeaks();
    GCreateTextureSetDatabase = 0;

    if (result == WINDOW_CLOSED) return MENU_BACK;
    return 0;
}
