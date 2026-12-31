// STATSEDITOR.cpp -- The screen where skill points are bought for a skater.

#include "TYPES.h"
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "STATSEDITOR.h"
#include "CREATE.h"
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
#include "PAD.h"
#include "PDOUBLEBUFFER.h"
#include "PLAYERS.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCAMERA.h"
#include "SPOOL.h"
#include "STATS.h"
#include "STATSWINDOW.h"
#include "UTILS.h"
#include <STRINGS.H>
#include "FRONTTOOLS.h"

/** How far the skater turns in a frame while a button is held. */
static const Sint32 TurnSpeed = 60;

/** Build the screen: the skater, the window of skills, the title and the prompts. */
StatsEditor::StatsEditor() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mViewport.xR = SCREENWIDTH;
    mViewport.yB = SCREENHEIGHT;
    mViewport.xL = 0;
    mViewport.yT = 0;
    mViewport.Hither = DefaultHither;
    mViewport.Yon = DefaultYon;
    mViewport.TanHalf = ModelViewTanHalf;
    FrontEnd2_SetSkaterLight(&mLight);
    set_up_3d();
    set_up_fonts();

    mpWindow = new StatsWindow(0, 0);
    addItem(mpWindow);

    char name[40];
    FrontEnd2_SkaterManager.GetSkaterName(GActivePlayer, name);
    mTitleFont.getTruncatedString(name, 256);
    addItem(new TextScreenElement(name, &mTitleFont, 170, 35, StartAtHome, StartAtHome));
    addItem(new SpriteScreenElement("s2crskw1.bmp", 32, 42, -256, StartAtHome, JUST_LEFT, JUST_TOP));
    addItem(new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mPromptFont, 63, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptChange, &mPromptFont, 158, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mPromptFont, 276, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mPromptFont, 382, PromptY, StartAtHome, HiddenPromptY));

    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();
}

/** Delete the skater, its regions and the background. */
StatsEditor::~StatsEditor()
{
    ClearRegion(mAnimRegion, 1, 0);
    delete mpBuildSkater;
    delete mpBackground;
    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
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

/** Copy the fonts of the title and the prompts. */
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

    mPromptFont = *FontManager::GetFont("s2font2.fnt");
    mPromptFont.JustX = JUST_LEFT;
    mPromptFont.JustY = JUST_BASELINE;
    mPromptFont.setRGB(128, 128, 128);
    mPromptFont.Shadow = false;
    mPromptFont.SpaceX = 0;
}

/**
 * Place the camera and load the current player's skater: one built by the
 * player from its parts, any other in the chosen costume with the chosen
 * board. The skater shows its first animation.
 */
void StatsEditor::set_up_3d()
{
    mAnimRegion = Spool_GetReducedAnim("anims_fe", 0);
    TimeScale = NormalTimeScale;

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = -65;
    MikeCamera[0].Position.vz = -288;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mpBuildSkater = new CSuper;
    mpBuildSkater->mpLight = &mLight;
    mpBuildSkater->mPos.vx = 0;
    mpBuildSkater->mPos.vy = 0;
    mpBuildSkater->mPos.vz = 0;

    Uint32 boardChecksum;
    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
    {
        Sint32 slot = GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID());
        CustomSkaterManager *pManager = new CustomSkaterManager;
        pManager->LoadForEditor(FrontEnd2_SkaterManager.GetCustomSkaterID(), 0, slot);
        delete pManager;
        GCustomSkater[0] = Create_InitCustomSkater(GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID()), slot, 1, 0, FrontEnd2_TextureSetDatabase, 0);
        mModelRegion = GCustomSkater[0]->GetRegion();
        Create_BuildCustomSkater(GCustomSkater[0], mpBuildSkater);
        Front_PatchAnimRegion(mModelRegion, mAnimRegion, 1);
        boardChecksum = GCustomSkater[0]->mBoardChecksum;
    }
    else
    {
        Sint32 skater = FrontEnd2_SkaterManager.GetSkaterID();
        char *pName = GetPSXName(skater, FrontEnd2_SkaterManager.GetCostumeID());
        mModelRegion = Spool_GetReducedSkater(pName, GActivePlayer);

        char name[32];
        strcpy(name, pName);
        name[0] = '0' + GActivePlayer;
        mpBuildSkater->InitItem(name);

        char *animParts[MaxPartNames];
        char *skaterParts[MaxPartNames];
        Sint32 numAnimParts = 0;
        Sint32 numSkaterParts = 0;
        char *pAnimFile = Spool_LoadPSH("sk2anim", animParts, 0, &numAnimParts, MaxPartNames);
        char *pSkaterFile = Spool_LoadPSH(pName, skaterParts, 0, &numSkaterParts, MaxPartNames);
        mpBuildSkater->CalculateAnimOrder(animParts, numAnimParts, skaterParts, numSkaterParts);
        Mem_Delete(pAnimFile);
        Mem_Delete(pSkaterFile);
        Front_PatchAnimRegion(mModelRegion, mAnimRegion, 0);

        boardChecksum = Spool_GetBoardTextureChecksum(FrontEnd2_SkaterManager.GetSkaterID(), mpBuildSkater);
    }
    if (boardChecksum != 0) Spool_ApplyBoardTextures(boardChecksum, FrontEnd2_SkaterManager.GetSkaterID(), GActivePlayer);

    mpBuildSkater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    mpBuildSkater->CycleAnim(0, 1);

    if (!(Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM) && Stats[FrontEnd2_SkaterManager.GetSkaterID()].Ability[SkaterStanceSlot] == StanceRegular)
        mpBuildSkater->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
    else
        mpBuildSkater->mExtraFlags &= ~CSuper::EXTRAFLAGS_FLIPANIM;
}

/** Draw the skater, the elements of the screen and the background. */
void StatsEditor::draw(Sint32 x, Sint32 y)
{
    // The skater stands in the right half of the screen.
    Sint32 left = SCREENWIDTH / 2;
    Sint32 top = 0;
    Sint32 right = SCREENWIDTH;
    Sint32 bottom = SCREENHEIGHT;

    SViewport *pView = &mViewport;
    pView->xL = left;
    pView->yT = top;
    pView->xR = right;
    pView->yB = bottom;
    pView->TanHalf = ModelViewTanHalf;
    M3d_RenderSetup(MikeCamera, pView, pDoubleBuffer->OrderingTable);
    M3d_BuildTransform(mpBuildSkater);
    M3d_Render(mpBuildSkater);
    M3d_RenderCleanup();
    ScreenElementList::draw(mScreenX + x, mScreenY + y);
    if (mpBackground != 0) mpBackground->draw(0, 0, 1);
}

/** Turn the skater with Square and Circle, and load the textures of a built one. */
void StatsEditor::update()
{
    mpBuildSkater->InterleaveAI();
    if (Pad[0].Square.Pressed) mpBuildSkater->mAngles.vy += TurnSpeed;
    if (Pad[0].Circle.Pressed) mpBuildSkater->mAngles.vy -= TurnSpeed;
    if (GCustomSkater[0] != 0) Create_UpdateCustomSkaters(1, GCustomSkater);
    ScreenElementList::update();
}

/** Let the window of skills handle the pad. */
Sint32 StatsEditor::handlePress()
{
    return mpWindow->handlePress();
}

/**
 * Show the screen for the player whose turn it is, on a black background,
 * until the player leaves it or the game starts over.
 *
 * @return MENU_BACK when the player went back, otherwise 0.
 */
Sint32 StatsEditor_Main(void)
{
    Create_ResetSpooling();
    FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font3.fnt");
    FontManager::LoadFont("s2menu1.fnt");
    FontManager::LoadFont("s2skata2.fnt");

    StatsEditor *pEditor = new StatsEditor;
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    Utils_StopFade();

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

    Db_SkyColor = oldSkyColor;
    delete pEditor;
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2font3.fnt");
    FontManager::UnloadFont("s2menu1.fnt");
    FontManager::UnloadFont("s2skata2.fnt");
    SuperMem_CheckForLeaks();
    Create_ResetSpooling();

    if (result == WINDOW_CLOSED) return MENU_BACK;
    return 0;
}
