// The demo has no credits, so nothing calls the video and skater callbacks and
// the linker removed them. Their static storage and data remain. Their names,
// signatures and statements are inferred from the first game and the demo's
// symbol layout. The projection initializer is the only code left.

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
 * Movie requests in credits order. GameFMV_SetStartTrack decodes a negative
 * request by complementing it. The name is inferred from the THPS1 credits
 * loop, which reads this same sequence. Only the data survives in the demo.
 */
static Sint32 CreditsMovieOrder[] = {
    -MovieNWA, -MovieZebra, -MovieSabbath, -MovieMCSerch, -MovieSocialD,
    -MovieNaughty, -MoviePistols, -MovieAnthrax, -MovieSurfers, -MoviePenny
};

/** Stages passed to each callback by the first game's screen dispatcher. */
enum { CreditsSetup, CreditsUpdate, CreditsTeardown };

/** Allocate, update or release the movie inset used on the music screen. */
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

    switch (stage) {
    case CreditsSetup:
        VideoState = FadeIn;
        VideoCount = 0;
        WhichVideo = 0;
        apoly = (POLY_FT4 *)Mem_New(sizeof(POLY_FT4), BigHeap, 1);
        setPolyFT4(apoly);
        setRGB0(apoly, fullBrightness, fullBrightness, fullBrightness);
        setUVWH(apoly, 0, 0, width, height);
        setSemiTrans(apoly, 0);
        setShadeTex(apoly, 0);
        setTPage(apoly, directColor16, 0, pageX, 0);
        break;

    case CreditsUpdate:
        if (VideoState == FadeIn) {
            if (!VideoCount) {
                GameFMV_SetStartTrack(CreditsMovieOrder[WhichVideo]);
                GameFMV_StartX = pageX;
                GameFMV_EndX = pageX + width;
                GameFMV_StartY = 0;
                GameFMV_StartFMV(1);
                VideoX = (VSync(1) + VSync(-1)) % (DbScreenWidth - width * 2);
                VideoY = (VSync(1) + VSync(-1)) % (DbScreenHeight - height * 2);
            }
            setRGB0(apoly, VideoCount, VideoCount, VideoCount);
            VideoCount += 2;
            if (VideoCount >= fullBrightness) {
                VideoState = Playing;
                VideoCount = holdFrames;
            }
        } else if (VideoState == Playing) {
            if (--VideoCount == 0) {
                VideoState = FadeOut;
                VideoCount = fullBrightness;
            }
        } else if (VideoState == FadeOut) {
            setRGB0(apoly, VideoCount, VideoCount, VideoCount);
            VideoCount -= 2;
            if (VideoCount <= 0) {
                VideoState = FadeIn;
                VideoCount = 0;
                if (++WhichVideo >= movieCount)
                    WhichVideo = 0;
                GameFMV_StopFMV();
            }
        }

        GameFMV_SyncFMV(1);
        if (GameFMV_RewindSwitch) {
            VideoState = FadeIn;
            VideoCount = 0;
        }
        setXYWH(apoly, VideoX, VideoY, width * 2, height * 2);
        addPrim(&pDoubleBuffer->OrderingTable[OT_entry], apoly);
        break;

    case CreditsTeardown:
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
 * Prepare the next credits skater. The first game's regular stance became
 * zero in the stance slot in March. The preview is 48 world units deep.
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
    if (!Stats[index].Ability[SkaterStanceSlot])
        skater->mExtraFlags |= CSuper::Mirrored;
    skater->mpLight = &Skater_CreditLight;
    return skater;
}

/** Undo the active skater's model fixups before releasing its region. */
static void ReleaseCreditsSkater(CBruce *skater, Sint32 index, Sint32 region)
{
    delete skater;
    ClearRegion(region, 1, 1);
    Spool_RestorePreview(region);
    ProcessNewPSX(region);
    Spool_ClearPSX(Stats[index].FrontName);
}

/**
 * Rotate one skater while loading the next. The first game cycles through
 * ten skaters. March retains space for its roster, but no loop bound.
 * The first load is synchronous so the first update can create the actor.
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

    switch (stage) {
    case CreditsSetup:
        Skater = -1;
        NextSkater = 0;
        SkaterCount = displayFrames;
        Skater_region[0] = Spool_PSX(Stats[0].FrontName, LoadRawRegion, 1, BigHeap);
        Spool_Sync();
        RotAngle.vx = RotAngle.vy = RotAngle.vz = 0;
        pViewport = HiRes_SetupPreview();
        pViewport->xR = DbScreenWidth;
        pViewport->yB = DbScreenHeight;
        pBruce = 0;
        break;

    case CreditsUpdate:
        FileIO_Continue();
        Spool_Continue();
        if (SkaterCount == displayFrames && !Spool_Busy()) {
            if (Skater >= 0)
                ReleaseCreditsSkater(pBruce, Skater, Skater_region[Skater]);
            Spool_SavePreview(Skater_region[NextSkater]);
            ProcessNewPSX(Skater_region[NextSkater]);
            pBruce = CreateCreditsSkater(NextSkater);
            GHeadPart = NoSkaterPart;
            Skater = NextSkater;
            pBruce->mPos.vx = SKATER_MID_POS;
            if (++NextSkater >= SkaterStatsCount)
                NextSkater = 0;
            Skater_region[NextSkater] = Spool_PSX(
                Stats[NextSkater].FrontName, LoadRawRegion, 1, BigHeap);
        }
        if (--SkaterCount <= 0)
            SkaterCount = displayFrames;

        // M3d_BuildTransform reverses the second column for skater models.
        RotMatrixYXZ(&RotAngle, &pBruce->mRotationMatrix);
        for (Sint32 row = 0; row < 3; ++row)
            pBruce->mRotationMatrix.m[row][1] = -pBruce->mRotationMatrix.m[row][1];
        M3d_BuildTransform(pBruce);
        pBruce->UpdateFrame();
        if (highResolution)
            pBruce->UpdateFrame();
        M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
        M3d_Render(MechList);
        M3d_RenderCleanup();
        RotAngle.vy += 10;
        break;

    case CreditsTeardown:
        ReleaseCreditsSkater(pBruce, Skater, Skater_region[Skater]);
        Spool_Sync();
        ProcessNewPSX(Skater_region[NextSkater]);
        Spool_ClearPSX(Stats[NextSkater].FrontName);
        break;
    }
}
