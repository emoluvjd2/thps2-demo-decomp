// GAMEFMV.cpp -- Movie playback: the movie table, full-screen movies and
// streamed in-game FMV decoded through the MDEC.

#include "TYPES.h"
#include "GAMEFMV.h"
#include "MOVIETRACKS.h"
#include "SOUNDLEVELS.h"
#include "REDBOOKSTATE.h"
#include "MAIN.h"
#include <LIBPRESS.H>
#include "STCDINTRFLAG.h"
#include "FRONT.h"
#include "MEM.h"
#include "DB.h"
#include "DOUBLEBUFFER.h"
#include "PAD.h"
#include "VLC_BIT.h"
#include "globals.h"
#include "FILEIO.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBETC.H>
#include <LIBGPU.H>

/** The disc table has 28 configured movies and two unused slots. */
static const Sint32 MovieCount = 30;

/** Entry of the movie table with which the cycle of movies starts again. */
static const Sint32 FirstCycleMovieIndex = MOVIE_ANTHRAX - 1;

/** Movies of this width belong to the cycle. */
static const Sint32 MusicVideoWidth = 96;

/** Size of the PAL screen that a movie is centered on. In 24 bits a pixel takes half as much room again. */
static const Sint32 MovieScreenWidth = 320;
static const Sint32 MovieScreenHeight = SCREENHEIGHT;

/** Width of the strips the MDEC decodes, in pixels, and in words of 24-bit color. */
static const Sint32 SliceWidth = 16;
static const Sint32 SliceWidth24Bit = SliceWidth * 3 / 2;

/** What DecDCTin is told: 16-bit color with the top bit set, or 24-bit color. */
static const Sint32 Decode16Bit = 2;
static const Sint32 Decode24Bit = 3;

/** Width of the movies on the video walls of the levels, the widest of those that StartFMV plays. */
static const Sint32 LevelMovieWidth = 176;

/** How often the disc or the decoder is asked before a movie is given up. */
static const Sint32 MovieTimeout = 0x800000;

/** GameFMV_StartX of a movie that is not put on the screen. */
static const Sint32 NotOnScreen = -1;

/** The sectors of a movie are read at double speed, with their subheaders. */
static const Sint32 StreamReadMode = CdlModeStream2 | CdlModeSpeed | CdlModeRT;

/** The stream stays open through the last representable frame. */
static const unsigned long StreamEndFrame = ~0UL;

/** Geometry, buffer sizing, and playback options for one disc movie. */
struct SMovieDetails
{
    char *name;
    Uint16 width;
    Uint16 height;
    Uint16 endframe;
    Uint32 vlcbuffersize;
    Uint32 ringbuffersectors;
    bool is24bit;
    Sint32 startsector;
    Sint32 musicScale;
};

/** True for full-screen movie playback, false for asynchronous in-game FMV. */
bool GameFMV_IsMovie = false;

/** Set to restart the stream: ends a full-screen movie, re-seeks in-game FMV. */
Sint32 GameFMV_RewindSwitch = 0;

/** Whether asynchronous movie playback currently owns the decoder. */
Sint32 GameFMV_Active = 0;

/** GameFMV_StopFMV clears this flag. Nothing sets or reads it. */
Sint32 GameFMV_FrameBufferCopyActive = 0;

/**
 * File-local decoder state: the active decode-slice and VLC buffer indices and
 * whether a decoded VLC buffer is waiting to be sent to the MDEC.
 */
static Sint32 currentDecodeBuffer = 0;
static Sint32 currentVlcBuffer = 0;
static Sint32 sendVLC = 0;

/**
 * Volume of a movie: at half of the setting it is at this volume already, and the other half
 * of the setting brings it from there to the loudest.
 */
static const Sint32 HalfMidiLevel = 64;
static const Sint32 HalfLevelVolume = 192;
static const Sint32 LoudestVolume = 255;

/** By their name, places in the level that the sound of a movie comes from. Nothing uses them. */
CVector GameFMV_SoundSource[8];

/**
 * Movie geometry, decoder sizing, and source-disc filenames in track order.
 * GameFMV_Init looks up every nonzero start sector. It skips the two
 * unused slots at the end of the table. Columns: file, width, height, last
 * frame, bytes of the buffer for compressed frames, sectors of the ring buffer,
 * whether the colors have 24 bits, start sector (1 until it is looked up), scale
 * of the music.
 */
static SMovieDetails movieDetails[MovieCount] = {
    {"\\ATVILOGO.STR;1", 320, 240, 208, 150 * 1024, 48, true, 1, 128},
    {"\\LOGO.STR;1", 320, 144, 237, 90 * 1024, 48, true, 1, 128},
    {"\\ANTHRAX.STR;1", MusicVideoWidth, 64, 3667, 16 * 1024, 16, false, 1, 102},
    {"\\MCSERCH.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\NAUGHTY.STR;1", MusicVideoWidth, 64, 3755, 16 * 1024, 16, false, 1, 102},
    {"\\NWA.STR;1", MusicVideoWidth, 64, 3751, 16 * 1024, 16, false, 1, 102},
    {"\\PAIN.STR;1", MusicVideoWidth, 64, 3755, 16 * 1024, 16, false, 1, 204},
    {"\\PENNY.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\AIM.STR;1", MusicVideoWidth, 64, 3761, 16 * 1024, 16, false, 1, 102},
    {"\\ST.STR;1", MusicVideoWidth, 64, 3749, 16 * 1024, 16, false, 1, 102},
    {"\\BAILS.STR;1", 320, 240, 790, 150 * 1024, 48, true, 1, 128},
    {"\\HAWK.STR;1", 320, 240, 464, 150 * 1024, 48, true, 1, 128},
    {"\\BURNQUIS.STR;1", 320, 240, 466, 150 * 1024, 48, true, 1, 128},
    {"\\ROWLEY.STR;1", 320, 240, 454, 150 * 1024, 48, true, 1, 128},
    {"\\LASEK.STR;1", 320, 240, 488, 150 * 1024, 48, true, 1, 128},
    {"\\MUSKA.STR;1", 320, 240, 452, 150 * 1024, 48, true, 1, 128},
    {"\\CAMPBELL.STR;1", 320, 240, 495, 150 * 1024, 48, true, 1, 128},
    {"\\REYNOLDS.STR;1", 320, 240, 462, 150 * 1024, 48, true, 1, 128},
    {"\\GLIFBERG.STR;1", 320, 240, 477, 150 * 1024, 48, true, 1, 128},
    {"\\THOMAS.STR;1", 320, 240, 477, 150 * 1024, 48, true, 1, 128},
    {"\\STEAMER.STR;1", 320, 240, 437, 150 * 1024, 48, true, 1, 128},
    {"\\AARON.STR;1", 320, 240, 619, 150 * 1024, 48, true, 1, 128},
    {"\\AQUASKY.STR;1", MusicVideoWidth, 64, 3762, 16 * 1024, 16, false, 1, 102},
    {"\\ERNIES.STR;1", MusicVideoWidth, 64, 3750, 16 * 1024, 16, false, 1, 102},
    {"\\INTROPAL.STR;1", 320, 240, 991, 150 * 1024, 48, true, 1, 128},
    {"\\411.STR;1", 320, 240, 451, 150 * 1024, 48, true, 1, 128},
    {"\\MAR.STR;1", 176, 48, 446, 33 * 1024, 48, false, 1, 128},
    {"\\STATIC.STR;1", 176, 48, 103, 33 * 1024, 48, false, 1, 128},
    {}, // Unused tracks 29 and 30.
    {},
};

/** Next movieDetails entry GameFMV_SetStartTrack takes from the cycle list. */
Sint32 CycleTracks = FirstCycleMovieIndex;

// clang-format off
/** Lookup order for GameFMV_Init, expressed as zero-based table indices. */
static char indices[MovieCount] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
};
// clang-format on

/** Decoder output slices allocated for the active movie. */
Uint16 *decodeSliceBuffer[LevelMovieWidth / SliceWidth] = {};

/** Whether the current pause has already stopped the CD stream. */
static Sint32 alreadyHandledPause = 0;

/** The stream ring buffer. */
static unsigned long *pRingBuffer;

/** The movie being played: its place on the disc and the screen, and its buffers. */
Sint32 GameFMV_CurrentFrame;
Sint16 GameFMV_StartX;
Sint32 GameFMV_StartSector;
Sint32 GameFMV_EndFrame;
Uint32 GameFMV_VLCBufferSize;
Uint32 GameFMV_RingBufferSectors;
Uint8 GameFMV_SliceBuffers;
Sint16 GameFMV_StartY;
Uint16 GameFMV_EndX;
Uint16 GameFMV_Width;
Uint16 GameFMV_Height;
/** Cleared with the movie and never read. */
Sint32 GameFMV_NumSoundSources;
Uint8 GameFMV_Is24Bit;
Uint8 GameFMV_CurrentTrack;
/** Taken from the table and never read. */
Sint32 GameFMV_MusicScale;
/** Where on the screen the next decoded slice goes. */
RECT decodeSlice;
/** Compressed frames, one being read while the other is decoded. */
static const Sint32 VlcBufferCount = 2;
Uint32 *vlcBuffer[VlcBufferCount];

// Stream helper and MDEC callback declarations
static void handleLidOpen(void);
static void strInit(void);
static void strCallback(void);
static unsigned long *strNext(void);
static Sint32 strNextVlc(Sint32 DecodeData);
static void strKickCD(void);

// Functions

/**
 * Resolves every configured movie filename to its starting disc sector.
 */
void GameFMV_Init(void)
{
    for (Sint32 i = 0; i < MovieCount; i++)
    {
        if (movieDetails[indices[i]].startsector)
        {
            CdlFILE fmv_file;
            if (CdSearchFile(&fmv_file, movieDetails[indices[i]].name))
            {
                movieDetails[indices[i]].startsector = CdPosToInt(&fmv_file.pos);
            }
            else
            {
                movieDetails[indices[i]].startsector = 0;
            }
        }
    }
}

/**
 * Selects and plays one full-screen movie, then releases its decoder buffers.
 *
 * @param track Encoded movie request; negative values select `~track`, while
 *              nonnegative values advance the cycling movie list.
 */
void GameFMV_PlayMovie(Sint32 track)
{
    DISPENV disp;
    Sint16 old_screen_w;
    CdlATV atv;

    if (GameFMV_Active)
    {
        return;
    }

    GameFMV_IsMovie = true;
    GameFMV_SetStartTrack(track);

    GameFMV_StartX = (MovieScreenWidth - GameFMV_Width) / 2;
    GameFMV_EndX = GameFMV_StartX + (GameFMV_Is24Bit ? GameFMV_Width * 3 / 2 : GameFMV_Width);
    GameFMV_StartY = (MovieScreenHeight - GameFMV_Height) / 2;
    GameFMV_RewindSwitch = 0;

    if (movieDetails[GameFMV_CurrentTrack].startsector == 0)
    {
        return;
    }

    decodeSlice.x = GameFMV_StartX;
    decodeSlice.y = GameFMV_StartY;
    decodeSlice.h = GameFMV_Height;
    decodeSlice.w = GameFMV_Is24Bit ? SliceWidth24Bit : SliceWidth;

    currentDecodeBuffer = 0;
    currentVlcBuffer = 0;
    sendVLC = 0;
    old_screen_w = DoubleBuffer[0].Disp.screen.w;

    for (Sint32 i = 0; i < VlcBufferCount; i++)
    {
        vlcBuffer[i] = (Uint32 *)Mem_New(GameFMV_VLCBufferSize, BIGHEAP, 0);
        if (vlcBuffer[i] == 0)
        {
            goto InsufficientMemory;
        }
    }

    pRingBuffer = (unsigned long *)Mem_New(GameFMV_RingBufferSectors * SECTORSIZE, BIGHEAP, 0);
    if (pRingBuffer == 0)
    {
        goto InsufficientMemory;
    }

    GameFMV_SliceBuffers = 2;
    for (Sint32 i = 0; i < GameFMV_SliceBuffers; i++)
    {
        decodeSliceBuffer[i] = (Uint16 *)Mem_New(GameFMV_Height * (GameFMV_Is24Bit ? SliceWidth * 3 : SliceWidth * 2), BIGHEAP, 0);
        if (decodeSliceBuffer[i] == 0)
        {
            goto InsufficientMemory;
        }
    }

    DecDCTvlcBuild3();
    GameFMV_Active = 1;
    Front_ClearScreen();

    SetDefDispEnv(&disp, 0, DbFrameBufferHeight, MovieScreenWidth, MovieScreenHeight);
    VSync(0);
    PutDispEnv(&disp);

    atv.val2 = 0;
    atv.val3 = 0;
    // The numbers of movies are negative, so that this one is never asked for.
    if (track == 3)
    {
        atv.val0 = HalfLevelVolume;
        atv.val1 = atv.val0;
    }
    else
    {
        Sint32 fmv_level;
        if (MIDILEVEL < HalfMidiLevel)
        {
            fmv_level = MIDILEVEL * (HalfLevelVolume / HalfMidiLevel);
        }
        else
        {
            fmv_level = (MIDILEVEL - HalfMidiLevel) * (LoudestVolume - HalfLevelVolume) / HalfMidiLevel + HalfLevelVolume;
        }
        atv.val0 = fmv_level;
        atv.val1 = atv.val0;
    }
    CdMix(&atv);

    strInit();
    Pad_Update();
    Pad[0].Start.Triggered = 0;
    Pad[0].X.Triggered = 0;

    while (strNextVlc(1) == 0)
    {
    }

    for (;;)
    {
        Uint8 result[8];

        DecDCTin((unsigned long *)vlcBuffer[currentVlcBuffer], GameFMV_Is24Bit ? Decode24Bit : Decode16Bit);
        DecDCTout((unsigned long *)decodeSliceBuffer[currentDecodeBuffer], (decodeSlice.w * decodeSlice.h) / 2);

        CdControl(CdlNop, 0, result);
        if (result[0] & CdlStatShellOpen)
        {
            handleLidOpen();
            break;
        }

        Sint32 count = MovieTimeout;
        while (strNextVlc(1) == 0 && count != 0)
        {
            count--;
        }
        if (count == 0)
        {
            break;
        }

        count = MovieTimeout;
        while (decodeSlice.x != GameFMV_StartX && count != 0)
        {
            count--;
        }
        if (count == 0)
        {
            break;
        }

        SetDefDispEnv(&disp, 0, decodeSlice.y < DbFrameBufferHeight ? DbFrameBufferHeight : 0, GameFMV_Is24Bit ? MovieScreenWidth * 3 / 2 : MovieScreenWidth, MovieScreenHeight);
        // Center the picture on a PAL set, as Db_Init does, but show one line less. Why it is one less is not known.
        disp.screen.y = PALSCREENTOP;
        disp.screen.w = MovieScreenWidth;
        disp.screen.h = MovieScreenHeight - 1;
        if (GameFMV_Is24Bit)
        {
            disp.isrgb24 = 1;
            disp.disp.w = disp.disp.w * 2 / 3;
        }
        VSync(0);
        PutDispEnv(&disp);

        if (GameFMV_RewindSwitch)
        {
            break;
        }
        Pad_Update();
        if (Pad[0].Start.Triggered || Pad[0].X.Triggered)
        {
            break;
        }
    }

    Pad_ClearTriggers(&Pad[0]);
    GameFMV_Active = 0;
    Front_ClearScreen();

    disp.isrgb24 = 0;
    disp.disp.w = SCREENWIDTH;
    disp.screen.w = old_screen_w;
    VSync(0);
    PutDispEnv(&disp);

    atv.val0 = 0;
    atv.val1 = 0;
    atv.val2 = 0;
    atv.val3 = 0;
    CdMix(&atv);
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(CdlPause, 0, 0);

    // Without memory for the buffers the movie is skipped.
InsufficientMemory:
    if (pRingBuffer)
    {
        Mem_Delete(pRingBuffer);
        pRingBuffer = 0;
    }

    for (Sint32 i = 0; i < VlcBufferCount; i++)
    {
        if (vlcBuffer[i])
        {
            Mem_Delete(vlcBuffer[i]);
            vlcBuffer[i] = 0;
        }
    }

    for (Sint32 i = 0; i < GameFMV_SliceBuffers; i++)
    {
        if (decodeSliceBuffer[i])
        {
            Mem_Delete(decodeSliceBuffer[i]);
            decodeSliceBuffer[i] = 0;
        }
    }
}

/**
 * Selects a movie and copies its geometry and decoder metadata into active
 * state.  Does nothing while a movie is playing.
 *
 * @param track Negative values select movie `~track`; any other value takes
 *              the next movie in the cycle list (the entries as wide as
 *              MusicVideoWidth, wrapping back to FirstCycleMovieIndex) and advances it.
 */
void GameFMV_SetStartTrack(Sint32 track)
{
    if (GameFMV_Active != 0)
    {
        return;
    }

    if (track < 0)
    {
        track = ~track;
    }
    else
    {
        track = CycleTracks;
        for (CycleTracks++; CycleTracks < MovieCount; CycleTracks++)
        {
            if (movieDetails[CycleTracks].width == MusicVideoWidth)
            {
                break;
            }
        }
        if (CycleTracks == MovieCount)
        {
            CycleTracks = FirstCycleMovieIndex;
        }
    }

    GameFMV_Width = movieDetails[track].width;
    GameFMV_Height = movieDetails[track].height;
    GameFMV_EndFrame = movieDetails[track].endframe;
    GameFMV_VLCBufferSize = movieDetails[track].vlcbuffersize;
    GameFMV_RingBufferSectors = movieDetails[track].ringbuffersectors;
    GameFMV_Is24Bit = movieDetails[track].is24bit;
    GameFMV_MusicScale = movieDetails[track].musicScale;
    GameFMV_StartSector = movieDetails[track].startsector;
    GameFMV_CurrentTrack = track;
}

/**
 * Starts asynchronous playback for the selected movie.
 *
 * @param Decoding Nonzero to get memory for the decoder. The movie needs it, and every
 *                 caller passes 1.
 */
void GameFMV_StartFMV(Sint32 Decoding)
{
    if (GameFMV_Active) return;

    if (movieDetails[GameFMV_CurrentTrack].startsector == 0) return;

    decodeSlice.x = GameFMV_StartX;
    decodeSlice.y = GameFMV_StartY;
    decodeSlice.w = GameFMV_Is24Bit ? SliceWidth24Bit : SliceWidth;
    alreadyHandledPause = 0;
    GameFMV_IsMovie = false;
    currentDecodeBuffer = 0;
    currentVlcBuffer = 0;
    sendVLC = 0;
    decodeSlice.h = GameFMV_Height;

    if (Decoding)
    {
        for (Sint32 i = 0; i < VlcBufferCount; i++)
        {
            vlcBuffer[i] = (Uint32 *)Mem_New(GameFMV_VLCBufferSize, BIGHEAP, 1);
        }
    }

    pRingBuffer = (unsigned long *)Mem_New(GameFMV_RingBufferSectors * SECTORSIZE, BIGHEAP, 1);
    GameFMV_SliceBuffers = GameFMV_Width / SliceWidth;

    if (Decoding)
    {
        for (Sint32 i = 0; i < GameFMV_SliceBuffers; i++)
        {
            decodeSliceBuffer[i] = (Uint16 *)Mem_New(GameFMV_Height * SliceWidth * 2, BIGHEAP, 1);
        }
        DecDCTvlcBuild3();
    }

    GameFMV_Active = 1;
    GameFMV_RewindSwitch = 0;
    strInit();
    strNextVlc(1);
}

/**
 * Stops asynchronous playback and releases all decoder-owned memory.
 */
void GameFMV_StopFMV(void)
{
    CdlATV atv;
    CdlLOC pos;

    GameFMV_NumSoundSources = 0;
    GameFMV_FrameBufferCopyActive = 0;

    if (!GameFMV_Active)
    {
        return;
    }

    atv.val0 = 0;
    atv.val1 = 0;
    atv.val2 = 0;
    atv.val3 = 0;
    CdMix(&atv);

    GameFMV_Active = 0;
    DecDCToutCallback(0);
    StUnSetRing();

    CdIntToPos(GameFMV_StartSector, &pos);
    CdControl(CdlSeekP, (Uint8 *)&pos, 0);

    if (pRingBuffer)
    {
        Mem_Delete(pRingBuffer);
        pRingBuffer = 0;
    }

    for (Sint32 i = 0; i < GameFMV_SliceBuffers; i++)
    {
        if (decodeSliceBuffer[i])
        {
            Mem_Delete(decodeSliceBuffer[i]);
            decodeSliceBuffer[i] = 0;
        }
    }

    for (Sint32 i = 0; i < VlcBufferCount; i++)
    {
        if (vlcBuffer[i])
        {
            Mem_Delete(vlcBuffer[i]);
            vlcBuffer[i] = 0;
        }
    }

    if (GameFMV_StartX != NotOnScreen)
    {
        RECT r;
        r.x = GameFMV_StartX;
        r.y = GameFMV_StartY;
        r.w = GameFMV_Width;
        r.h = GameFMV_Height;
        ClearImage(&r, 1, 1, 1);
    }
}

/**
 * Advances asynchronous decoding and synchronizes the CD mask with pause state.
 *
 * @param DecodeData Nonzero to VLC-decode the next frame.
 */
void GameFMV_SyncFMV(Sint32 DecodeData)
{
    if (GameFMV_Active)
    {
        // Nothing uses this.
        static Sint32 recalculate_attenuation_timer = 4;

        DecDCTvlcBuild3();

        if (!alreadyHandledPause)
        {
            if (GameFMV_RewindSwitch)
            {
                GameFMV_RewindSwitch = 0;
                strKickCD();
            }

            if (sendVLC)
            {
                DecDCTin((unsigned long *)vlcBuffer[currentVlcBuffer], Decode16Bit);
                currentVlcBuffer = 1 - currentVlcBuffer;
                DecDCTout((unsigned long *)decodeSliceBuffer[currentDecodeBuffer], (decodeSlice.w * decodeSlice.h) / 2);
            }

            sendVLC = strNextVlc(DecodeData);
        }

        if (GamePaused || GameFrozen || MusicStopped)
        {
            if (!alreadyHandledPause)
            {
                alreadyHandledPause = 1;
                StSetMask(1, 0, StreamEndFrame);
                CdControlB(CdlPause, 0, 0);
            }
        }
        else if (alreadyHandledPause)
        {
            alreadyHandledPause = 0;
            StSetMask(0, 0, StreamEndFrame);
            CdRead2(StreamReadMode);
        }
    }
}

/**
 * Waits for the CD lid to close and for the drive to report a ready state.
 */
static void handleLidOpen(void)
{
    Uint8 result[8];
    do
    {
        CdControlB(CdlNop, 0, result);
    } while (result[0] & CdlStatShellOpen);

    CdControlB(CdlGetTN, 0, 0);
    while (!(result[0] & CdlStatStandby))
    {
        CdControlB(CdlNop, 0, result);
    }
}

/**
 * Initializes the MDEC stream ring and starts reading the selected track.
 */
static void strInit(void)
{
    DecDCTReset(0);
    DecDCToutCallback(strCallback);
    StSetRing(pRingBuffer, GameFMV_RingBufferSectors);
    StSetStream(GameFMV_Is24Bit, 0, StreamEndFrame, 0, 0);
    Redbook_XACheckSectorOnVSync = 0;
    Redbook_XAModeSet = 0;

    strKickCD();
    CdControlF(CdlDemute, 0);
}

/**
 * Uploads one completed decode slice and schedules the next MDEC output slice.
 */
static void strCallback(void)
{
    RECT old_slice;
    unsigned long *p_old_buffer;

    if (GameFMV_Is24Bit)
    {
        if (StCdIntrFlag)
        {
            StCdInterrupt();
            StCdIntrFlag = 0;
        }
    }

    old_slice = decodeSlice;
    p_old_buffer = (unsigned long *)decodeSliceBuffer[currentDecodeBuffer];
    currentDecodeBuffer++;
    if (currentDecodeBuffer >= GameFMV_SliceBuffers)
    {
        currentDecodeBuffer = 0;
    }

    decodeSlice.x += decodeSlice.w;
    if (decodeSlice.x < GameFMV_EndX)
    {
        DecDCTout((unsigned long *)decodeSliceBuffer[currentDecodeBuffer], (decodeSlice.w * decodeSlice.h) / 2);
    }
    else
    {
        decodeSlice.x = GameFMV_StartX;
        if (GameFMV_IsMovie)
        {
            if (decodeSlice.y < DbFrameBufferHeight)
            {
                decodeSlice.y += DbFrameBufferHeight;
            }
            else
            {
                decodeSlice.y -= DbFrameBufferHeight;
            }
        }
    }

    if (GameFMV_StartX != NotOnScreen)
    {
        LoadImage(&old_slice, p_old_buffer);
    }
}

/**
 * Takes the next frame from the ring buffer and notes its number. The last frame
 * of the movie asks for the stream to be restarted.
 *
 * @return Address of the frame's data, or null while no frame is complete.
 */
static unsigned long *strNext(void)
{
    unsigned long *addr;
    StHEADER *sector;
    if (StGetNext(&addr, (unsigned long **)&sector) != 0) return 0;
    GameFMV_CurrentFrame = sector->frameCount;
    if (GameFMV_CurrentFrame >= GameFMV_EndFrame)
    {
        GameFMV_RewindSwitch = 1;
    }
    return addr;
}

/**
 * Takes the next frame and optionally expands its VLC payload.
 *
 * @param DecodeData Nonzero to decode into the active VLC buffer.
 * @return `DecodeData` when there was a frame, otherwise zero.
 */
static Sint32 strNextVlc(Sint32 DecodeData)
{
    unsigned long *next = strNext();
    if (next == 0) return 0;
    if (DecodeData)
    {
        DecDCTvlc3(next, vlcBuffer[currentVlcBuffer]);
    }
    StFreeRing(next);
    return DecodeData;
}

/**
 * Seeks to the selected movie and starts double-speed streaming reads.
 */
static void strKickCD(void)
{
    Uint8 param = CdlModeSpeed;
    CdlLOC loc;
    CdIntToPos(GameFMV_StartSector, &loc);
    do
    {
        while (CdControl(CdlSetloc, (Uint8 *)&loc, 0) == 0)
        {
        }
        while (CdControl(CdlSetmode, &param, 0) == 0)
        {
        }
    } while (CdRead2(StreamReadMode) == 0);
}
