// TRICKEDITOR.cpp -- The trick screen, where a player buys tricks for a skater
// and puts them on button combinations. It is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <STRINGS.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "TRICKEDITOR.h"
#include "CREATE.h"
#include "CSUPER.h"
#include "CUSTOMSKATER.h"
#include "DBAPI.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "IMAGE.h"
#include "M3D.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MEM.h"
#include "PAD.h"
#include "DB.h"
#include "PDOUBLEBUFFER.h"
#include "PLAYERS.h"
#include "PRE.h"
#include "PREMGR.h"
#include "RELOC.h"
#include "SCAMERA.h"
#include "SCREENTOOLS.h"
#include "SLIGHT.h"
#include "SPOOL.h"
#include "STATS.h"
#include "SVIEWPORT.h"
#include "UTILS.h"
#include "SCREENELEMENTS.h"
#include "MENU.h"
#include "COLORMENUITEM.h"
#include "TRICKWINDOW.h"

/** The trick screen: the trick window beside the skater. */
struct TrickEditor : ScreenElementList
{
    /** Build the screen for the skater of the player whose turn it is. */
    TrickEditor();
    /** Throw away the skater, its model and animations, and the background. */
    ~TrickEditor();
    /** Draw the skater, the elements of the screen and the background. */
    void draw(Sint32 x, Sint32 y);
    /** Animate the skater and the elements of the screen. */
    void update();
    /** Handle the pad; returns a result of the trick window. */
    Sint32 handlePress();

    Sprite2 *mpBackground;
    Font mFont;
    ScreenElement *mpPicture;
    TrickWindow *mpTrickWindow;
    Sint32 mAnimRegion;
    Sint32 mModelRegion;
    CSuper *mpBuildSkater;
    SViewport mViewport;
    SLight mLight;

private:
    /** Set up the font of the skater's name. */
    void set_up_fonts();
    /** Set up the camera and load the skater. */
    void set_up_3d();
};

static void TrickEditor_CleanUp(void);

/** Tell the main program what this code module offers. */
void TrickEditor_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = TrickEditor_CleanUp;
    pModule->user_functions[0] = TrickEditor_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void TrickEditor_CleanUp(void)
{
}

/** Run the trick screen for the main program, which gets its result. */
void TrickEditor_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = TrickEditor_Main();
}

/** Build the trick screen for the skater of the player whose turn it is. */
TrickEditor::TrickEditor() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    PREMgr->loadPRE("tricksel.pre");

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
    set_up_3d();
    set_up_fonts();

    char name[40];
    FrontEnd2_SkaterManager.GetSkaterName(GActivePlayer, name);

    mpTrickWindow = new TrickWindow(0, 0);
    addItem(mpTrickWindow);
    ScreenElement *pElement = new TextScreenElement(name, &mFont, 170, 35, StartAtHome, StartAtHome);
    addItem(pElement);
    pElement = new SpriteScreenElement("s2crskw1.bmp", 32, 42, -256, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(pElement);
    mpPicture = pElement;
    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();

    PREMgr->unloadPRE("tricksel.pre");
}

/** Free the skater, its model and animations, and the background. */
TrickEditor::~TrickEditor()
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
        // This one is clear already.
        ClearRegion(mAnimRegion, 1, 0);
    }
}

/** Set up the font of the skater's name. */
void TrickEditor::set_up_fonts()
{
    mFont = *FontManager::GetFont("s2font1.fnt");
    mFont.JustX = JUST_CENTER;
    mFont.JustY = JUST_BASELINE;
    mFont.setRGB(128, 128, 128);
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;
}

/**
 * Set up the camera and load the skater in front of it: a built skater from
 * its parts, any other from the file of the costume.
 */
void TrickEditor::set_up_3d()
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

    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
    {
        CustomSkaterManager *pManager = new CustomSkaterManager;
        pManager->LoadForEditor(FrontEnd2_SkaterManager.GetCustomSkaterID());
        delete pManager;

        GCustomSkater[0] = Create_InitCustomSkater(GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID()), 0, 0, 0);
        mModelRegion = GCustomSkater[0]->GetRegion();
        Create_BuildCustomSkater(GCustomSkater[0], mpBuildSkater);
        Front_PatchAnimRegion(mModelRegion, mAnimRegion, 1);
    }
    else
    {
        char *animPart[MaxPartNames];
        char *skaterPart[MaxPartNames];

        char *pName = GetPSXName(FrontEnd2_SkaterManager.GetSkaterID(), FrontEnd2_SkaterManager.GetCostumeID());
        mModelRegion = Spool_GetReducedSkater(pName);
        mpBuildSkater->InitItem(pName);

        Sint32 animPartCount = 0;
        Sint32 skaterPartCount = 0;
        char *pAnimParts = Spool_LoadPSH("sk2anim", animPart, 0, &animPartCount, MaxPartNames);
        char *pSkaterParts = Spool_LoadPSH(pName, skaterPart, 0, &skaterPartCount, MaxPartNames);
        mpBuildSkater->CalculateAnimOrder(animPart, animPartCount, skaterPart, skaterPartCount);
        Mem_Delete(pAnimParts);
        Mem_Delete(pSkaterParts);
        Front_PatchAnimRegion(mModelRegion, mAnimRegion, 0);
    }
    mpBuildSkater->mAnimSpeed = CSuper::AnimationFrameUnit;
    mpBuildSkater->CycleAnim(0, 1);
}

/** Draw the skater, the elements of the screen and the background. */
void TrickEditor::draw(Sint32 x, Sint32 y)
{
    // The skater stands in the right half of the screen.
    Sint32 left = SCREENWIDTH / 2;
    Sint32 top = 0;
    Sint32 right = SCREENWIDTH;
    Sint32 bottom = SCREENHEIGHT;

    SViewport *pViewport = &mViewport;
    pViewport->xL = left;
    pViewport->yT = top;
    pViewport->xR = right;
    pViewport->yB = bottom;
    pViewport->TanHalf = ModelViewTanHalf;
    M3d_RenderSetup(&MikeCamera[0], pViewport, pDoubleBuffer->OrderingTable);
    M3d_BuildTransform(mpBuildSkater);
    M3d_Render(mpBuildSkater);
    M3d_RenderCleanup();

    ScreenElementList::draw(mScreenX + x, mScreenY + y);
    if (mpBackground) mpBackground->draw(0, 0, 1);
}

/** Animate the skater and the elements of the screen. */
void TrickEditor::update()
{
    mpBuildSkater->InterleaveAI();
    ScreenElementList::update();
}

/** Pass the pad to the trick window. */
Sint32 TrickEditor::handlePress()
{
    return mpTrickWindow->handlePress();
}

/**
 * Show the trick screen until the player is done or goes back, or the game is
 * started over. Returns MENU_BACK when the player went back, otherwise 0.
 */
Sint32 TrickEditor_Main(void)
{
    FrontEnd2_SkaterManager.EditThisSkater(GActivePlayer);

    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2menu1.fnt");
    FontManager::LoadFont("s2symbol.fnt");
    FontManager::LoadFont("s2skata2.fnt");
    TrickEditor *pEditor = new TrickEditor;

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
        if (result == TrickWindow::RESULT_DONE || result == TrickWindow::RESULT_BACK || SoftReboot()) break;

        pEditor->update();
        pEditor->draw(0, 0);
        DrawSync(0);
        Pause(1);

        // Show each picture for at least two vertical blanks.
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
    FontManager::UnloadFont("s2symbol.fnt");
    FontManager::UnloadFont("s2skata2.fnt");
    SuperMem_CheckForLeaks();

    if (result == TrickWindow::RESULT_BACK) return MENU_BACK;
    return 0;
}

// The rest of the module.
#include "TRICKWINDOW.cpp"
