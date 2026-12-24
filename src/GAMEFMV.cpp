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
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBETC.H>
#include <LIBGPU.H>

/** The disc table has 28 configured movies and two unused slots. */
static const s32 MovieCount = 30;
static const s32 FirstMusicVideoIndex = MovieAnthrax - 1;
static const s32 MusicVideoWidth = 96;

/** The stream stays open through the last representable frame. */
static const unsigned long StreamEndFrame = ~0UL;

/** Geometry, buffer sizing, and playback options for one disc movie. */
struct SMovieDetails {
    char *name;
    u16 width;
    u16 height;
    u16 endframe;
    u32 vlcbuffersize;
    u32 ringbuffersectors;
    bool is24bit;
    s32 startsector;
    s32 musicScale;
};

/** True for full-screen movie playback, false for asynchronous in-game FMV. */
bool GameFMV_IsMovie = false;

/** Set to restart the stream: ends a full-screen movie, re-seeks in-game FMV. */
s32 GameFMV_RewindSwitch = 0;

/** Whether asynchronous movie playback currently owns the decoder. */
s32 GameFMV_Active = 0;

/** Frame-buffer copy flag; GameFMV_StopFMV clears it. */
s32 GameFMV_FrameBufferCopyActive = 0;

/**
 * File-local decoder state: the active decode-slice and VLC buffer indices and
 * whether a decoded VLC buffer is waiting to be sent to the MDEC.
 */
static s32 currentDecodeBuffer = 0;
static s32 currentVlcBuffer = 0;
static s32 sendVLC = 0;

/** Eight positional movie-audio sources. */
CVector GameFMV_SoundSource[8];

/**
 * Movie geometry, decoder sizing, and source-disc filenames in track order.
 * GameFMV_Init looks up every nonzero start sector. It skips the two
 * unused slots at the end of the table.
 */
static SMovieDetails movieDetails[MovieCount] = {
    {"\\ATVILOGO.STR;1", 320, 240, 208, 150 * 1024, 48, true, 1, 128},
    {"\\LOGO.STR;1", 320, 144, 237, 90 * 1024, 48, true, 1, 128},
    {"\\ANTHRAX.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\MCSERCH.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\NAUGHTY.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\NWA.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\SOCIALD.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\SURFERS.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\PENNY.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\PISTOLS.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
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
    {"\\SABBATH.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 128},
    {"\\ZEBRA.STR;1", MusicVideoWidth, 64, 3746, 16 * 1024, 16, false, 1, 102},
    {"\\INTRO.STR;1", 320, 240, 991, 150 * 1024, 48, true, 1, 128},
    {"\\411.STR;1", 320, 240, 451, 150 * 1024, 48, true, 1, 128},
    {"\\MAR.STR;1", 176, 48, 449, 33 * 1024, 48, false, 1, 128},
    {"\\STATIC.STR;1", 176, 48, 103, 33 * 1024, 48, false, 1, 128},
    {},  // Unused tracks 29 and 30.
    {},
};

/** Next movieDetails entry GameFMV_SetStartTrack takes from the cycle list. */
s32 CycleTracks = FirstMusicVideoIndex;

/** Lookup order for GameFMV_Init, expressed as zero-based table indices. */
static char indices[MovieCount] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
};

/** Decoder output slices allocated for the active movie. */
u16 *decodeSliceBuffer[11] = {};

/** Whether the current pause has already stopped the CD stream. */
static s32 alreadyHandledPause = 0;

/** The stream ring buffer. */
static unsigned long *pRingBuffer;

/** Active movie state, set up by GameFMV_SetStartTrack and the players. */
s32 GameFMV_CurrentFrame;
s16 GameFMV_StartX;
s32 GameFMV_StartSector;
s32 GameFMV_EndFrame;
u32 GameFMV_VLCBufferSize;
u32 GameFMV_RingBufferSectors;
u8 GameFMV_SliceBuffers;
s16 GameFMV_StartY;
u16 GameFMV_EndX;
u16 GameFMV_Width;
u16 GameFMV_Height;
s32 GameFMV_NumSoundSources;
u8 GameFMV_Is24Bit;
u8 GameFMV_CurrentTrack;
s32 GameFMV_MusicScale;
RECT decodeSlice;
u32 *vlcBuffer[2];

// Stream helper and MDEC callback declarations
static void handleLidOpen(void);
static void strInit(void);
static void strCallback(void);
static unsigned long *strNext(void);
static s32 strNextVlc(s32 DecodeData);
static void strKickCD(void);

// Functions

/**
 * Resolves every configured movie filename to its starting disc sector.
 */
void GameFMV_Init(void) {
    s32 i = 0;
    CdlFILE fmv_file;

    do {
        if (movieDetails[indices[i]].startsector) {
            if (CdSearchFile(&fmv_file, movieDetails[indices[i]].name)) {
                movieDetails[indices[i]].startsector = CdPosToInt(&fmv_file.pos);
            } else {
                movieDetails[indices[i]].startsector = 0;
            }
        }
        i++;
    } while (i < MovieCount);
}

/**
 * Selects and plays one full-screen movie, then releases its decoder buffers.
 *
 * @param track Encoded movie request; negative values select `~track`, while
 *              nonnegative values advance the cycling movie list.
 */
void GameFMV_PlayMovie(s32 track) {
    DISPENV disp;
    s16 old_screen_w;
    CdlATV atv;

    if (GameFMV_Active) {
        return;
    }

    GameFMV_IsMovie = 1;
    GameFMV_SetStartTrack(track);

    GameFMV_StartX = (320 - GameFMV_Width) / 2;
    GameFMV_EndX = GameFMV_StartX
        + (GameFMV_Is24Bit ? (GameFMV_Width * 3) / 2 : GameFMV_Width);
    GameFMV_StartY = (240 - GameFMV_Height) / 2;
    GameFMV_RewindSwitch = 0;

    if (movieDetails[GameFMV_CurrentTrack].startsector == 0) {
        return;
    }

    decodeSlice.x = GameFMV_StartX;
    decodeSlice.y = GameFMV_StartY;
    decodeSlice.h = GameFMV_Height;
    decodeSlice.w = GameFMV_Is24Bit ? 0x18 : 0x10;

    {
        currentDecodeBuffer = 0;
        currentVlcBuffer = 0;
        sendVLC = 0;
        old_screen_w = DoubleBuffer[0].Disp.screen.w;
        s32 i = 0;
        u32 **vlc_buffer = vlcBuffer;
        do {
            *vlc_buffer = (u32 *)Mem_New(GameFMV_VLCBufferSize, 1, 0);
            if (*vlc_buffer == 0) {
                goto InsufficientMemory;
            }
            i++;
            vlc_buffer++;
        } while (i < 2);
    }

    pRingBuffer = (unsigned long *)Mem_New(GameFMV_RingBufferSectors << 11, 1, 0);
    if (pRingBuffer == 0) {
        goto FreeVlcBuffers;
    }

    {
        GameFMV_SliceBuffers = 2;
        s32 i = 0;
        u16 **slice_buffer = decodeSliceBuffer;
        do {
            u32 buffer_size = GameFMV_Height;
            if (GameFMV_Is24Bit) {
                buffer_size = (buffer_size * 3) << 4;
            } else {
                buffer_size <<= 5;
            }
            *slice_buffer = (u16 *)Mem_New(buffer_size, 1, 0);
            if (*slice_buffer == 0) {
                goto InsufficientMemory;
            }
            slice_buffer++;
        } while (GameFMV_SliceBuffers > ++i);
    }

    DecDCTvlcBuild3();
    GameFMV_Active = 1;
    Front_ClearScreen();

    SetDefDispEnv(&disp, 0, 256, 320, 240);
    VSync(0);
    PutDispEnv(&disp);

    atv.val2 = 0;
    atv.val3 = 0;
    if (track == 3) {
        atv.val0 = 192;
        atv.val1 = atv.val0;
    } else {
        s32 fmv_level;
        if (MIDILEVEL < 64) {
            fmv_level = MIDILEVEL * 3;
        } else {
            fmv_level = ((MIDILEVEL - 0x40) * 0x3f) / 0x40 + 0xc0;
        }
        atv.val0 = fmv_level;
        atv.val1 = atv.val0;
    }
    CdMix(&atv);

    strInit();
    Pad_Update();
    Pad[0].Start.Triggered = 0;
    Pad[0].X.Triggered = 0;

    while (strNextVlc(1) == 0) {
    }

    {
        u8 result[8];
        s32 count;

        for (;;) {
            DecDCTin(
                (unsigned long *)vlcBuffer[currentVlcBuffer],
                GameFMV_Is24Bit ? 3 : 2);
            DecDCTout(
                (unsigned long *)decodeSliceBuffer[currentDecodeBuffer],
                (decodeSlice.w * decodeSlice.h) / 2);

            CdControl(1, 0, result);
            if (result[0] & 0x10) {
                handleLidOpen();
                break;
            }

            count = 0x800000;
            while (strNextVlc(1) == 0) {
                if (count == 0) {
                    goto StopMovie;
                }
                count--;
            }
            if (count == 0) {
                goto StopMovie;
            }

            count = 0x800000;
            while (decodeSlice.x != GameFMV_StartX) {
                if (count == 0) {
                    goto StopMovie;
                }
                count--;
            }
            if (count == 0) {
                goto StopMovie;
            }

            SetDefDispEnv(
                &disp,
                0,
                decodeSlice.y < 256 ? 256 : 0,
                GameFMV_Is24Bit ? 0x1e0 : 0x140,
                240);
            if (GameFMV_Is24Bit) {
                disp.isrgb24 = 1;
                disp.disp.w = (s16)((disp.disp.w * 2) / 3);
            }
            VSync(0);
            PutDispEnv(&disp);

            if (GameFMV_RewindSwitch) {
                break;
            }
            Pad_Update();
            if (Pad[0].Start.Triggered || Pad[0].X.Triggered) {
                break;
            }
        }
    }

StopMovie:
    Pad_ClearTriggers(&Pad[0]);
    GameFMV_Active = 0;
    Front_ClearScreen();

    disp.isrgb24 = 0;
    disp.disp.w = 512;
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
    CdControlB(9, 0, 0);

InsufficientMemory:
    if (pRingBuffer) {
        Mem_Delete(pRingBuffer);
        pRingBuffer = 0;
    }

FreeVlcBuffers:
    {
        s32 i = 0;
        u32 **vlc_buffer = vlcBuffer;
        do {
            if (*vlc_buffer) {
                Mem_Delete(*vlc_buffer);
                *vlc_buffer = 0;
            }
            i++;
            vlc_buffer++;
        } while (i < 2);
    }

    {
        s32 i = 0;
        u32 count = GameFMV_SliceBuffers;
        if (count) {
            u16 **slice_buffer = decodeSliceBuffer;
            do {
                if (*slice_buffer) {
                    Mem_Delete(*slice_buffer);
                    count = GameFMV_SliceBuffers;
                    *slice_buffer = 0;
                }
                i++;
                slice_buffer++;
            } while (i < (s32)count);
        }
    }
}

/**
 * Selects a movie and copies its geometry and decoder metadata into active
 * state.  Does nothing while a movie is playing.
 *
 * @param track Negative values select movie `~track`; any other value takes
 *              the next movie in the cycle list (the 96-pixel-wide entries,
 *              wrapping back to entry 2) and advances it.
 */
void GameFMV_SetStartTrack(s32 track) {
    if (GameFMV_Active != 0) {
        return;
    }

    if (track < 0) {
        track = ~track;
    } else {
        track = CycleTracks;
        CycleTracks++;
        while (CycleTracks < MovieCount) {
            if (movieDetails[CycleTracks].width == MusicVideoWidth) {
                break;
            }
            CycleTracks++;
        }
        if (CycleTracks == MovieCount) {
            CycleTracks = FirstMusicVideoIndex;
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
 * @param Decoding Nonzero to allocate VLC/slice buffers and decode stream data.
 */
void GameFMV_StartFMV(s32 Decoding) {
    if (GameFMV_Active) return;

    if (movieDetails[GameFMV_CurrentTrack].startsector == 0) return;

    decodeSlice.x = GameFMV_StartX;
    decodeSlice.y = GameFMV_StartY;
    decodeSlice.w = GameFMV_Is24Bit ? 24 : 16;
    alreadyHandledPause = 0;
    GameFMV_IsMovie = 0;
    currentDecodeBuffer = 0;
    currentVlcBuffer = 0;
    sendVLC = 0;
    decodeSlice.h = GameFMV_Height;

    if (Decoding) {
        for (s32 i = 0; i < 2; i++) {
            vlcBuffer[i] = (u32 *)Mem_New(GameFMV_VLCBufferSize, 1, 1);
        }
    }

    pRingBuffer = (unsigned long *)Mem_New(GameFMV_RingBufferSectors << 11, 1, 1);
    GameFMV_SliceBuffers = GameFMV_Width >> 4;

    if (Decoding) {
        for (s32 i = 0; i < GameFMV_SliceBuffers; i++) {
            decodeSliceBuffer[i] = (u16 *)Mem_New(GameFMV_Height << 5, 1, 1);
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
void GameFMV_StopFMV(void) {
    CdlATV atv;
    CdlLOC pos;
    RECT r;

    GameFMV_NumSoundSources = 0;
    GameFMV_FrameBufferCopyActive = 0;

    if (GameFMV_Active) {

    atv.val0 = 0;
    atv.val1 = 0;
    atv.val2 = 0;
    atv.val3 = 0;
    CdMix(&atv);

    GameFMV_Active = 0;
    DecDCToutCallback(0);
    StUnSetRing();

    CdIntToPos(GameFMV_StartSector, &pos);
    CdControl(22, (u8 *)&pos, 0);

    if (pRingBuffer) {
        Mem_Delete(pRingBuffer);
        pRingBuffer = 0;
    }

    {
        s32 i = 0;
        s32 slice_count = GameFMV_SliceBuffers;
        if (slice_count) {
            u16 **slice_buffer = decodeSliceBuffer;
            do {
                if (*slice_buffer) {
                    Mem_Delete(*slice_buffer);
                    slice_count = GameFMV_SliceBuffers;
                    *slice_buffer = 0;
                }
                i++;
                slice_buffer++;
            } while (i < slice_count);
        }
    }

    {
        s32 i = 0;
        u32 **vlc_buffer = vlcBuffer;
        do {
            if (*vlc_buffer) {
                Mem_Delete(*vlc_buffer);
                *vlc_buffer = 0;
            }
            i++;
            vlc_buffer++;
        } while (i < 2);
    }

    if (GameFMV_StartX != -1) {
        r.x = GameFMV_StartX;
        r.y = GameFMV_StartY;
        r.w = GameFMV_Width;
        r.h = GameFMV_Height;
        ClearImage(&r, 1, 1, 1);
    }

    } // end if (GameFMV_Active)
}

/**
 * Advances asynchronous decoding and synchronizes the CD mask with pause state.
 *
 * @param DecodeData Nonzero to VLC-decode the next available stream sector.
 */
void GameFMV_SyncFMV(s32 DecodeData) {
    static s32 recalculate_attenuation_timer = 4;

    if (!GameFMV_Active) {
        return;
    }

    DecDCTvlcBuild3();

    if (!alreadyHandledPause) {
        if (GameFMV_RewindSwitch) {
            GameFMV_RewindSwitch = 0;
            strKickCD();
        }

        if (sendVLC) {
            DecDCTin((unsigned long *)vlcBuffer[currentVlcBuffer], 2);
            currentVlcBuffer = 1 - currentVlcBuffer;
            DecDCTout((unsigned long *)decodeSliceBuffer[currentDecodeBuffer],
                      (decodeSlice.w * decodeSlice.h) / 2);
        }

        sendVLC = strNextVlc(DecodeData);
    }

    if (GamePaused || GameFrozen || MusicStopped) {
        if (!alreadyHandledPause) {
            alreadyHandledPause = 1;
            StSetMask(1, 0, StreamEndFrame);
            CdControlB(9, 0, 0);
        }
    } else if (alreadyHandledPause) {
        alreadyHandledPause = 0;
        StSetMask(0, 0, StreamEndFrame);
        CdRead2(480);
    }
}

/**
 * Waits for the CD lid to close and for the drive to report a ready state.
 */
static void handleLidOpen(void) {
    u8 result[8];
    do {
        CdControlB(1, 0, result);
    } while (result[0] & 0x10);

    CdControlB(19, 0, 0);
    while (!(result[0] & 2)) {
        CdControlB(1, 0, result);
    }
}

/**
 * Initializes the MDEC stream ring and starts reading the selected track.
 */
static void strInit(void) {
    DecDCTReset(0);
    DecDCToutCallback(strCallback);
    StSetRing(pRingBuffer, GameFMV_RingBufferSectors);
    StSetStream(GameFMV_Is24Bit, 0, StreamEndFrame, 0, 0);
    Redbook_XACheckSectorOnVSync = 0;
    Redbook_XAModeSet = 0;

    strKickCD();
    CdControlF(12, 0);
}

/**
 * Uploads one completed decode slice and schedules the next MDEC output slice.
 */
static void strCallback(void) {
    RECT old_slice;
    unsigned long *p_old_buffer;

    if (GameFMV_Is24Bit) {
        if (StCdIntrFlag) {
            StCdInterrupt();
            StCdIntrFlag = 0;
        }
    }

    {
        s32 decode_index = currentDecodeBuffer;
        s32 slice_count = GameFMV_SliceBuffers;
        u16 **slice_buffers = decodeSliceBuffer;
        old_slice = decodeSlice;
        s32 next_decode_index = decode_index + 1;
        u16 **old_buffer_entry = slice_buffers + decode_index;
        currentDecodeBuffer = next_decode_index;
        p_old_buffer = (unsigned long *)*old_buffer_entry;
        if (next_decode_index >= slice_count) {
            currentDecodeBuffer = 0;
        }
    }

    {
        u16 slice_x = decodeSlice.x;
        u16 word_width = decodeSlice.w;
        s32 next_x = slice_x + word_width;
        decodeSlice.x = next_x;
        if ((s16)next_x < GameFMV_EndX) {
            s32 slice_width = (s16)word_width;
            s32 slice_height = decodeSlice.h;
            unsigned long *output_buffer =
                (unsigned long *)decodeSliceBuffer[currentDecodeBuffer];
            DecDCTout(output_buffer, (slice_width * slice_height) / 2);
        } else {
            decodeSlice.x = GameFMV_StartX;
            if (GameFMV_IsMovie) {
                s16 signed_y = decodeSlice.y;
                u16 unsigned_y = decodeSlice.y;
                if (signed_y < 256) {
                    decodeSlice.y = unsigned_y + 256;
                } else {
                    decodeSlice.y = unsigned_y - 256;
                }
            }
        }
    }

    if (GameFMV_StartX != -1) {
        LoadImage(&old_slice, p_old_buffer);
    }
}

/**
 * Acquires the next stream sector and updates movie frame/rewind state.
 *
 * @return Ring-buffer address for the sector, or null while no sector is ready.
 */
static unsigned long *strNext(void) {
    unsigned long *addr;
    StHEADER *sector;
    s32 err = StGetNext(&addr, (u_long **)&sector);
    if (err != 0) return 0;
    s32 end_frame = GameFMV_EndFrame;
    s32 frame = sector->frameCount;
    GameFMV_CurrentFrame = frame;
    if (frame >= end_frame) {
        GameFMV_RewindSwitch = 1;
    }
    return addr;
}

/**
 * Consumes the next stream sector and optionally expands its VLC payload.
 *
 * @param DecodeData Nonzero to decode into the active VLC buffer.
 * @return `DecodeData` when a sector was consumed, otherwise zero.
 */
static s32 strNextVlc(s32 DecodeData) {
    unsigned long *next = strNext();
    if (next == 0) return 0;
    if (DecodeData) {
        DecDCTvlc3(
            (const u32 *)next,
            vlcBuffer[currentVlcBuffer]
        );
    }
    StFreeRing(next);
    return DecodeData;
}

/**
 * Seeks to the selected movie and starts double-speed streaming reads.
 */
static void strKickCD(void) {
    CdlLOC loc;
    u8 param = 128;
    CdIntToPos(GameFMV_StartSector, &loc);
    do {
        do {} while (CdControl(2, (u8 *)&loc, 0) == 0);
        do {} while (CdControl(14, &param, 0) == 0);
    } while (CdRead2(480) == 0);
}
