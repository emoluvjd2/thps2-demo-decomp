// CREDITS.cpp -- Screens of the credits, which the demo never shows. The functions
// are a best guess: only the variables of these screens are left.

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "STATS.h"
#include "MOVIETRACKS.h"

#include "GAMEFMV.h"
#include "MEM.h"
#include "DB.h"
#include "PDOUBLEBUFFER.h"
#include "OTENTRY.h"
#include <LIBETC.H>
#include "CBRUCE.h"
#include "HIRES.h"
#include "SPOOL.h"
#include "FILEIO.h"
#include "M3D.h"
#include "M3DMATHS.h"
#include "M3DINIT.h"
#include "MECHLIST.h"
#include "SCAMERA.h"

/** Credits scroll counters, both starting at 1. */
Sint32 SCROLL_COUNT[2] = {1, 1};

/** Filename of the credits music stream. */
static char CreditsMusicFilename[] = "music.txt";

/** Filename of the credits text stream. */
static char CreditsTextFilename[] = "credits.txt";

/** Filename of the credits font. */
static char CreditsFontFilename[] = "credits.fnt";

/**
 * Movies in the order of the credits, as the negative numbers by which
 * GameFMV_SetStartTrack finds the movies of the bands. The numbers are those of
 * the US version, but six of them stand for other movies on this disc.
 */
static Sint32 CreditsMovieOrder[] = {-MOVIE_NWA, -MOVIE_ERNIES, -MOVIE_AQUASKY, -MOVIE_MCSERCH, -MOVIE_PAIN, -MOVIE_NAUGHTY, -MOVIE_ST, -MOVIE_ANTHRAX, -MOVIE_PENNY, -MOVIE_AIM};

/** What a screen of the credits is told to do. A best guess. */
enum { STATE_START, STATE_PLAY, STATE_STOP };

/**
 * Start, update or end the small movie of the music screen: it fades in at a
 * random place, plays for a while, fades out, and the next one follows. A best guess.
 */
void CreditsVideo(Sint32 stage)
{
    static Sint32 VideoX;
    static Sint32 VideoY;
    static Sint32 VideoState;
    static Sint32 VideoCount;
    static Sint32 WhichVideo;
    static POLY_FT4 *apoly;

    enum { FadeIn, Playing, FadeOut };
    const Sint32 movieCount = sizeof(CreditsMovieOrder) / sizeof(CreditsMovieOrder[0]);
    const Sint32 width = 96;
    const Sint32 height = 64;
    const Sint32 pageX = 512;
    const Sint32 directColor16 = 2;
    const Sint32 fullBrightness = 128;
    const Sint32 holdFrames = 500;
    const Sint32 fadeStep = 2;

    switch (stage)
    {
    case STATE_START:
        VideoState = FadeIn;
        VideoCount = 0;
        WhichVideo = 0;
        apoly = (POLY_FT4 *)Mem_New(sizeof(POLY_FT4), BIGHEAP, 1);
        setPolyFT4(apoly);
        setRGB0(apoly, fullBrightness, fullBrightness, fullBrightness);
        setUVWH(apoly, 0, 0, width, height);
        setSemiTrans(apoly, 0);
        setShadeTex(apoly, 0);
        setTPage(apoly, directColor16, 0, pageX, 0);
        break;

    case STATE_PLAY:
        if (VideoState == FadeIn)
        {
            if (!VideoCount)
            {
                GameFMV_SetStartTrack(CreditsMovieOrder[WhichVideo]);
                GameFMV_StartX = pageX;
                GameFMV_EndX = pageX + width;
                GameFMV_StartY = 0;
                GameFMV_StartFMV(1);
                VideoX = (VSync(1) + VSync(-1)) % (SCREENWIDTH - width * 2);
                VideoY = (VSync(1) + VSync(-1)) % (SCREENHEIGHT - height * 2);
            }
            setRGB0(apoly, VideoCount, VideoCount, VideoCount);
            VideoCount += fadeStep;
            if (VideoCount >= fullBrightness)
            {
                VideoState = Playing;
                VideoCount = holdFrames;
            }
        }
        else if (VideoState == Playing)
        {
            if (--VideoCount == 0)
            {
                VideoState = FadeOut;
                VideoCount = fullBrightness;
            }
        }
        else if (VideoState == FadeOut)
        {
            setRGB0(apoly, VideoCount, VideoCount, VideoCount);
            VideoCount -= fadeStep;
            if (VideoCount <= 0)
            {
                VideoState = FadeIn;
                VideoCount = 0;
                if (++WhichVideo >= movieCount) WhichVideo = 0;
                GameFMV_StopFMV();
            }
        }

        GameFMV_SyncFMV(1);
        if (GameFMV_RewindSwitch)
        {
            VideoState = FadeIn;
            VideoCount = 0;
        }
        setXYWH(apoly, VideoX, VideoY, width * 2, height * 2);
        addPrim(&pDoubleBuffer->OrderingTable[OT_entry], apoly);
        break;

    case STATE_STOP:
        GameFMV_StopFMV();
        Mem_Delete(apoly);
        break;
    }
}

/** Lighting for the skater shown during the credits. */
SLight Skater_CreditLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {ONE, 0, 0},
    },
    0,
    {
        {1020, 704, 3520},
        {644, 704, 3520},
        {416, 704, 3520},
    },
    0,
    {1024, 1024, 1024},
};

/** Projection factor for the credits skater. */
static Sint32 Z_OVER_S = 945;

/** Vertical projection factor for the credits skater. */
static Sint32 Z_OVER_SY = 945;

/** Horizontal center of the projected credit skater. */
static Sint32 SKATER_MID_POS = 0;

/** Vertical position of the credits skater, computed at startup from Z_OVER_SY. */
static Sint32 SKATER_Y_POS = Z_OVER_SY * 330;

/**
 * Create a skater for the credits, 48 units in front of the camera. A skater
 * whose stance statistic is zero is mirrored. A best guess.
 */
static CBruce *CreateCreditsSkater(Sint32 index)
{
    CBruce *skater = new CBruce;
    skater->mSkaterType = index;
    skater->InitItem(Stats[index].FrontName);
    skater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    skater->CycleAnim(0, 1);
    skater->mRGB = DefaultSkaterRGB;
    skater->mPos.Set(SKATER_MID_POS, SKATER_Y_POS, 48 * ONE);
    M3dMaths_SetIdentityRotation(&skater->mRotationMatrix);
    if (Stats[index].Ability[SkaterStanceSlot] == StanceRegular) skater->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
    skater->mpLight = &Skater_CreditLight;
    return skater;
}

/** Delete a skater and give the memory of his model back. A best guess. */
static void ReleaseCreditsSkater(CBruce *skater, Sint32 index, Sint32 region)
{
    delete skater;
    ClearRegion(region, 1, 1);
    Spool_RestorePreview(region);
    ProcessNewPSX(region);
    Spool_ClearPSX(Stats[index].FrontName);
}

/**
 * Show the skaters one after the other, each turning while the next one loads.
 * The first one is loaded at once, so that he is there for the first frame. A best
 * guess, also that all skaters take part.
 */
void CreditsSkater(Sint32 stage, bool highResolution)
{
    static Sint32 Skater_region[SkaterStatsCount];
    static Sint32 Skater;
    static Sint32 NextSkater;
    static Sint32 SkaterCount;
    static SVECTOR RotAngle;
    static CBruce *pBruce;
    static SViewport *pViewport;
    const Sint32 displayFrames = 500;

    switch (stage)
    {
    case STATE_START:
        Skater = -1;
        NextSkater = 0;
        SkaterCount = displayFrames;
        Skater_region[0] = Spool_PSX(Stats[0].FrontName, FILE_PSX_NOPROCESS, 1, BIGHEAP);
        Spool_Sync();
        RotAngle.vx = RotAngle.vy = RotAngle.vz = 0;
        pViewport = HiRes_SetupPreview();
        pViewport->xR = SCREENWIDTH;
        pViewport->yB = SCREENHEIGHT;
        pBruce = 0;
        break;

    case STATE_PLAY:
        FileIO_Continue();
        Spool_Continue();
        if (SkaterCount == displayFrames && !Spool_Busy())
        {
            if (Skater >= 0) ReleaseCreditsSkater(pBruce, Skater, Skater_region[Skater]);
            Spool_SavePreview(Skater_region[NextSkater]);
            ProcessNewPSX(Skater_region[NextSkater]);
            pBruce = CreateCreditsSkater(NextSkater);
            GHeadPart = NoSkaterPart;
            Skater = NextSkater;
            pBruce->mPos.vx = SKATER_MID_POS;
            if (++NextSkater >= SkaterStatsCount) NextSkater = 0;
            Skater_region[NextSkater] = Spool_PSX(Stats[NextSkater].FrontName, FILE_PSX_NOPROCESS, 1, BIGHEAP);
        }
        if (--SkaterCount <= 0) SkaterCount = displayFrames;

        // M3d_BuildTransform reverses the second column for skater models.
        RotMatrixYXZ(&RotAngle, &pBruce->mRotationMatrix);
        for (Sint32 row = 0; row < 3; ++row)
            pBruce->mRotationMatrix.m[row][1] = -pBruce->mRotationMatrix.m[row][1];
        M3d_BuildTransform(pBruce);
        pBruce->UpdateFrame();
        if (highResolution) pBruce->UpdateFrame();
        M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
        M3d_Render(MechList);
        M3d_RenderCleanup();
        RotAngle.vy += 10;
        break;

    case STATE_STOP:
        ReleaseCreditsSkater(pBruce, Skater, Skater_region[Skater]);
        Spool_Sync();
        ProcessNewPSX(Skater_region[NextSkater]);
        Spool_ClearPSX(Stats[NextSkater].FrontName);
        break;
    }
}
