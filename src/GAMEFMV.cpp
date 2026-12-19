// GAMEFMV.cpp -- Movie playback: the movie table, full-screen movies and
// streamed in-game FMV decoded through the MDEC.
// Object: GAMEFMV.CPP, text 0x8007EDD0-0x8007FC6C

#include "GAMEFMV.h"
#include "SOUNDLEVELS.h"
#include "MUSICSTOPPED.h"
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

struct SDoubleBuffer;

/** Geometry, buffer sizing, and playback options for one disc movie. */
struct SMovieDetails {
    char *name;
    unsigned short width;
    unsigned short height;
    unsigned short endframe;
    unsigned int vlcbuffersize;
    unsigned int ringbuffersectors;
    bool is24bit;
    int startsector;
    int musicScale;
};

/** True for full-screen movie playback, false for asynchronous in-game FMV. */
bool GameFMV_IsMovie = false;

/** Set to restart the stream: ends a full-screen movie, re-seeks in-game FMV. */
int GameFMV_RewindSwitch = 0;

/** Whether asynchronous movie playback currently owns the decoder. */
int GameFMV_Active = 0;

/** Frame-buffer copy flag; GameFMV_StopFMV clears it. */
int GameFMV_FrameBufferCopyActive = 0;

/**
 * File-local decoder state: the active decode-slice and VLC buffer indices and
 * whether a decoded VLC buffer is waiting to be sent to the MDEC.
 */
static int currentDecodeBuffer = 0;
static int currentVlcBuffer = 0;
static int sendVLC = 0;

/** Eight positional movie-audio sources. */
CVector GameFMV_SoundSource[8];

#define GAMEFMV_MOVIE(name_, width_, height_, end_, vlc_, ring_, rgb_, music_) \
    {name_, width_, height_, end_, vlc_, ring_, rgb_, 1, music_}

/**
 * Movie geometry, decoder sizing, and source-disc filenames in track order.
 */
static SMovieDetails movieDetails[30] = {
    GAMEFMV_MOVIE("\\ATVILOGO.STR;1", 320, 240, 208, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\LOGO.STR;1", 320, 144, 237, 0x16800, 48, 1, 128),
    GAMEFMV_MOVIE("\\ANTHRAX.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\MCSERCH.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\NAUGHTY.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\NWA.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\SOCIALD.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\SURFERS.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\PENNY.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\PISTOLS.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\BAILS.STR;1", 320, 240, 790, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\HAWK.STR;1", 320, 240, 464, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\BURNQUIS.STR;1", 320, 240, 466, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\ROWLEY.STR;1", 320, 240, 454, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\LASEK.STR;1", 320, 240, 488, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\MUSKA.STR;1", 320, 240, 452, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\CAMPBELL.STR;1", 320, 240, 495, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\REYNOLDS.STR;1", 320, 240, 462, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\GLIFBERG.STR;1", 320, 240, 477, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\THOMAS.STR;1", 320, 240, 477, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\STEAMER.STR;1", 320, 240, 437, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\AARON.STR;1", 320, 240, 619, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\SABBATH.STR;1", 96, 64, 3746, 0x4000, 16, 0, 128),
    GAMEFMV_MOVIE("\\ZEBRA.STR;1", 96, 64, 3746, 0x4000, 16, 0, 102),
    GAMEFMV_MOVIE("\\INTRO.STR;1", 320, 240, 991, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\411.STR;1", 320, 240, 451, 0x25800, 48, 1, 128),
    GAMEFMV_MOVIE("\\MAR.STR;1", 176, 48, 449, 0x8400, 48, 0, 128),
    GAMEFMV_MOVIE("\\STATIC.STR;1", 176, 48, 103, 0x8400, 48, 0, 128),
    {},
    {},
};

#undef GAMEFMV_MOVIE

/** Next movieDetails entry GameFMV_SetStartTrack takes from the cycle list. */
int CycleTracks = 2;

/** Identity mapping from track number to movieDetails entry, used by GameFMV_Init. */
static char indices[30] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
};

/** Decoder output slices allocated for the active movie. */
unsigned short *decodeSliceBuffer[11] = {};

/** Whether the current pause has already stopped the CD stream. */
static int alreadyHandledPause = 0;

/** The stream ring buffer. */
static unsigned long *pRingBuffer;

/** Active movie state, set up by GameFMV_SetStartTrack and the players. */
int GameFMV_CurrentFrame;
Sint16 GameFMV_StartX;
int GameFMV_StartSector;
int GameFMV_EndFrame;
unsigned int GameFMV_VLCBufferSize;
unsigned int GameFMV_RingBufferSectors;
Uint8 GameFMV_SliceBuffers;
Sint16 GameFMV_StartY;
Uint16 GameFMV_EndX;
Uint16 GameFMV_Width;
Uint16 GameFMV_Height;
int GameFMV_NumSoundSources;
Uint8 GameFMV_Is24Bit;
Uint8 GameFMV_CurrentTrack;
int GameFMV_MusicScale;
RECT decodeSlice;
unsigned int *vlcBuffer[2];

// Stream helper and MDEC callback declarations
static void handleLidOpen(void);
static void strInit(void);
static void strCallback(void);
static unsigned long *strNext(void);
static int strNextVlc(int DecodeData);
static void strKickCD(void);

// Functions

/**
 * Resolves every configured movie filename to its starting disc sector.
 *
 * Address: 0x8007EDD0
 */
void GameFMV_Init(void) {
    int i = 0;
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
    } while (i < 30);
}

/**
 * Selects and plays one full-screen movie, then releases its decoder buffers.
 *
 * Address: 0x8007EEA0
 *
 * @param track Encoded movie request; negative values select `~track`, while
 *              nonnegative values advance the cycling movie list.
 */
void GameFMV_PlayMovie(int track) {
    DISPENV disp;
    short old_screen_w;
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
        int i = 0;
        unsigned int **vlc_buffer = vlcBuffer;
        do {
            *vlc_buffer = (unsigned int *)Mem_New(GameFMV_VLCBufferSize, 1, 0);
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
        int i = 0;
        unsigned short **slice_buffer = decodeSliceBuffer;
        do {
            unsigned int buffer_size = GameFMV_Height;
            if (GameFMV_Is24Bit) {
                buffer_size = (buffer_size * 3) << 4;
            } else {
                buffer_size <<= 5;
            }
            *slice_buffer = (unsigned short *)Mem_New(buffer_size, 1, 0);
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
        int fmv_level;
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
        unsigned char result[8];
        int count;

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
                disp.disp.w = (short)((disp.disp.w * 2) / 3);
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
        int i = 0;
        unsigned int **vlc_buffer = vlcBuffer;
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
        int i = 0;
        unsigned int count = GameFMV_SliceBuffers;
        if (count) {
            unsigned short **slice_buffer = decodeSliceBuffer;
            do {
                if (*slice_buffer) {
                    Mem_Delete(*slice_buffer);
                    count = GameFMV_SliceBuffers;
                    *slice_buffer = 0;
                }
                i++;
                slice_buffer++;
            } while (i < (int)count);
        }
    }
}

/**
 * Selects a movie and copies its geometry and decoder metadata into active
 * state.  Does nothing while a movie is playing.
 *
 * Address: 0x8007F3EC
 *
 * @param track Negative values select movie `~track`; any other value takes
 *              the next movie in the cycle list (the 96-pixel-wide entries,
 *              wrapping back to entry 2) and advances it.
 */
void GameFMV_SetStartTrack(int track) {
    if (GameFMV_Active != 0) {
        return;
    }

    if (track < 0) {
        track = ~track;
    } else {
        track = CycleTracks;
        CycleTracks++;
        while (CycleTracks < 30) {
            if (movieDetails[CycleTracks].width == 96) {
                break;
            }
            CycleTracks++;
        }
        if (CycleTracks == 30) {
            CycleTracks = 2;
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
 * Address: 0x8007F4E4
 *
 * @param Decoding Nonzero to allocate VLC/slice buffers and decode stream data.
 */
void GameFMV_StartFMV(int Decoding) {
    if (GameFMV_Active) goto done;

    if (movieDetails[GameFMV_CurrentTrack].startsector == 0) goto done;

    decodeSlice.x = GameFMV_StartX;
    decodeSlice.y = GameFMV_StartY;
    {
        int w = 16;
        if (GameFMV_Is24Bit) {
            w = 24;
        }
        decodeSlice.w = w;
    }
    alreadyHandledPause = 0;
    GameFMV_IsMovie = 0;
    currentDecodeBuffer = 0;
    currentVlcBuffer = 0;
    sendVLC = 0;
    decodeSlice.h = GameFMV_Height;

    if (Decoding) {
        int i = 0;
        unsigned int **vlc_buffer = vlcBuffer;
        do {
            *vlc_buffer = (unsigned int *)Mem_New(GameFMV_VLCBufferSize, 1, 1);
            i++;
            vlc_buffer++;
        } while (i < 2);
    }

    pRingBuffer = (unsigned long *)Mem_New(GameFMV_RingBufferSectors << 11, 1, 1);
    {
        unsigned int slice_count = GameFMV_Width;
        slice_count = slice_count >> 4;
        GameFMV_SliceBuffers = slice_count;

        if (Decoding) {
            int slice_mask = slice_count & 0xff;
            if (slice_mask) {
                int i = 0;
                unsigned short **slice_buffer = decodeSliceBuffer;
                do {
                    *slice_buffer = (unsigned short *)Mem_New(GameFMV_Height << 5, 1, 1);
                    i++;
                    slice_buffer++;
                } while (i < GameFMV_SliceBuffers);
            }
            DecDCTvlcBuild3();
        }
    }

    GameFMV_Active = 1;
    GameFMV_RewindSwitch = 0;
    strInit();
    strNextVlc(1);

done:
    ;
}

/**
 * Stops asynchronous playback and releases all decoder-owned memory.
 *
 * Address: 0x8007F644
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
    CdControl(22, (u_char *)&pos, 0);

    if (pRingBuffer) {
        Mem_Delete(pRingBuffer);
        pRingBuffer = 0;
    }

    {
        int i = 0;
        int slice_count = GameFMV_SliceBuffers;
        if (slice_count) {
            unsigned short **slice_buffer = decodeSliceBuffer;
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
        int i = 0;
        unsigned int **vlc_buffer = vlcBuffer;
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
 * Address: 0x8007F79C
 *
 * @param DecodeData Nonzero to VLC-decode the next available stream sector.
 */
void GameFMV_SyncFMV(int DecodeData) {
    static int recalculate_attenuation_timer = 4;

    if (GameFMV_Active) {

    DecDCTvlcBuild3();

    int paused = alreadyHandledPause;
    if (paused) goto pause_check;

    if (GameFMV_RewindSwitch) {
        GameFMV_RewindSwitch = 0;
        strKickCD();
    }

    if (sendVLC) {
        DecDCTin((unsigned long *)vlcBuffer[currentVlcBuffer], 2);

        int slice_width = decodeSlice.w;
        int slice_height = decodeSlice.h;

        unsigned short **slice_buffers = decodeSliceBuffer;
        int decode_index = currentDecodeBuffer;
        currentVlcBuffer = 1 - currentVlcBuffer;
        unsigned long *output_buffer = (unsigned long *)slice_buffers[decode_index];

        DecDCTout(output_buffer, (slice_width * slice_height) / 2);
    }

    sendVLC = strNextVlc(DecodeData);
    paused = alreadyHandledPause;

pause_check:
    if (GamePaused || GameFrozen || MusicStopped) {
        if (paused) goto end;
        alreadyHandledPause = 1;
        StSetMask(1, 0, -1);
        CdControlB(9, 0, 0);
    } else {
        if (!paused) goto end;
        alreadyHandledPause = 0;
        StSetMask(0, 0, -1);
        CdRead2(480);
    }

    } // end if (GameFMV_Active)
end:
    ;
}

/**
 * Waits for the CD lid to close and for the drive to report a ready state.
 *
 * Address: 0x8007F910
 */
static void handleLidOpen(void) {
    unsigned char result[8];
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
 *
 * Address: 0x8007F980
 */
static void strInit(void) {
    DecDCTReset(0);
    DecDCToutCallback(strCallback);
    StSetRing(pRingBuffer, GameFMV_RingBufferSectors);
    StSetStream(GameFMV_Is24Bit, 0, -1, 0, 0);
    Redbook_XACheckSectorOnVSync = 0;
    Redbook_XAModeSet = 0;

    strKickCD();
    CdControlF(12, 0);
}

/**
 * Uploads one completed decode slice and schedules the next MDEC output slice.
 *
 * Address: 0x8007F9F8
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
        int decode_index = currentDecodeBuffer;
        int slice_count = GameFMV_SliceBuffers;
        unsigned short **slice_buffers = decodeSliceBuffer;
        old_slice = decodeSlice;
        int next_decode_index = decode_index + 1;
        unsigned short **old_buffer_entry = slice_buffers + decode_index;
        currentDecodeBuffer = next_decode_index;
        p_old_buffer = (unsigned long *)*old_buffer_entry;
        if (next_decode_index >= slice_count) {
            currentDecodeBuffer = 0;
        }
    }

    {
        Uint16 slice_x = decodeSlice.x;
        Uint16 word_width = decodeSlice.w;
        int next_x = slice_x + word_width;
        decodeSlice.x = next_x;
        if ((Sint16)next_x < GameFMV_EndX) {
            int slice_width = (Sint16)word_width;
            int slice_height = decodeSlice.h;
            unsigned long *output_buffer =
                (unsigned long *)decodeSliceBuffer[currentDecodeBuffer];
            DecDCTout(output_buffer, (slice_width * slice_height) / 2);
        } else {
            decodeSlice.x = GameFMV_StartX;
            if (GameFMV_IsMovie) {
                Sint16 signed_y = decodeSlice.y;
                Uint16 unsigned_y = decodeSlice.y;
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
 * Address: 0x8007FB44
 *
 * @return Ring-buffer address for the sector, or null while no sector is ready.
 */
static unsigned long *strNext(void) {
    unsigned long *addr;
    StHEADER *sector;
    int err = StGetNext(&addr, (u_long **)&sector);
    if (err != 0) return 0;
    int end_frame = GameFMV_EndFrame;
    int frame = sector->frameCount;
    GameFMV_CurrentFrame = frame;
    if (frame >= end_frame) {
        GameFMV_RewindSwitch = 1;
    }
    return addr;
}

/**
 * Consumes the next stream sector and optionally expands its VLC payload.
 *
 * Address: 0x8007FB98
 *
 * @param DecodeData Nonzero to decode into the active VLC buffer.
 * @return `DecodeData` when a sector was consumed, otherwise zero.
 */
static int strNextVlc(int DecodeData) {
    unsigned long *next = strNext();
    if (next == 0) return 0;
    if (DecodeData) {
        DecDCTvlc3(
            (const unsigned int *)next,
            vlcBuffer[currentVlcBuffer]
        );
    }
    StFreeRing(next);
    return DecodeData;
}

/**
 * Seeks to the selected movie and starts double-speed streaming reads.
 *
 * Address: 0x8007FC00
 */
static void strKickCD(void) {
    CdlLOC loc;
    unsigned char param = 128;
    CdIntToPos(GameFMV_StartSector, &loc);
    do {
        do {} while (CdControl(2, (u_char *)&loc, 0) == 0);
        do {} while (CdControl(14, &param, 0) == 0);
    } while (CdRead2(480) == 0);
}
