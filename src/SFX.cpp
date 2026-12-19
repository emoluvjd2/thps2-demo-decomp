// SFX.cpp -- Sound effects: VAB loading into SPU sound RAM, alias tables,
// voice allocation, positional volume, pause and reverb control.
// Object: SFX.CPP, text 0x8004BF64-0x8004D4B0

#include "SFX.h"

#include "TYPES.h"

#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "CFRICTION.h"

/* VabHdr, ProgAtr and VagAtr come from the Psy-Q sound library. */
#include <LIBSND.H>

// Psy-Q SPU types and API declarations.
#include <LIBSPU.H>
#include "SFXREVERBTIMER.h"
#include "TOTALVABUSAGE.h"
#include "SOUNDLEVELS.h"
#include "MEM.h"
#include "REDBOOK.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "VIDEO.h"
#include "FILEIO.h"
#include "SFXV.h"

enum {
    SFX_VOICE_COUNT = 24,
    SFX_SOUND_INDEX_MASK = 0x3FFF,
    SFX_NO_REVERB = 0x4000,
    SFX_ALIAS_COUNT = 64,
    SFX_WORDS_PER_SOUND = 3,
    SFX_FILE_BUFFER_SIZE = 2048,
    SFX_ALIAS_END = 0xFFFF,
    SFX_VAB_PROGRAM_COUNT = 128,
    SFX_VAB_TONES_PER_PROGRAM = 16,
    SFX_VAB_OFFSET_COUNT = 256,
    SFX_VAB_TONE_TABLE_OFFSET = sizeof(VabHdr) +
                                sizeof(ProgAtr) * SFX_VAB_PROGRAM_COUNT,
    SFX_VAB_OFFSET_TABLE_SIZE = sizeof(unsigned short) *
                                SFX_VAB_OFFSET_COUNT
};

/** Flags in the packed playback word, shared by the file loader and playSFX. */
static const unsigned int SFX_LEVEL_SPECIFIC = 1u << 30;
static const unsigned int SFX_LOOPING = 1u << 31;

/** End markers for the packed file and the unsigned sound lookup result. */
static const unsigned int SFX_FILE_END = 0xFFFFFFFFu;
static const unsigned int SFX_INVALID_SOUND = ~0u;

struct soundRAMentry {
    unsigned int start;
    unsigned int size;
    bool occupied;
};

// Globals

// Externals

/**
 * Sound RAM used by each SPU reverb mode, from off through pipe.
 * The demo retains this table even though its reverb setup never reads it.
 */
static unsigned int reverbWorkspace[SPU_REV_MODE_MAX] = {
    128, 9920, 8000, 18496, 28640, 44512, 63168, 98368, 98368, 15360
};

/** Global and level-local sound definitions populated from VAB files. */
Uint32 SFXArray[SFX_ALIAS_COUNT * SFX_WORDS_PER_SOUND] = {0};
Uint16 SFXAliasArray[SFX_ALIAS_COUNT] = {0};
Uint32 SFXLevelSpecificArray[SFX_ALIAS_COUNT * SFX_WORDS_PER_SOUND] = {0};
Uint16 SFXLevelSpecificAliasArray[SFX_ALIAS_COUNT] = {0};
/** Per-voice spatial falloff (low 16 bits) and volume modifier (high 16 bits). */
unsigned int SFXFalloffArray[SFX_VOICE_COUNT] = {0};

/**
 * Sound-RAM management workspace; all 136 bytes start as zero.
 */
char SoundRamMemoryManagementTable[136] = {0};

/**
 * SFX state.  The two VAB identifiers and the sound-RAM usage counter are used
 * only within this file; the rest is shared.
 */
int TotalVabUsage = 0;
void *pSFXVABHeader = 0;
void *pLevelSpecificSFXVABHeader = 0;
static int SFXVABId = -1;
static int LevelSpecificSFXVABId = -1;
bool SFXPaused = false;
static unsigned int soundRAMOccupied = 0;
long nko_flag = 0;
long keyon_queue = 0;
unsigned long reverb_queue = SPU_ALLCH;
long keyoff_queue = 0;
long voiceon_flag = 0;
long exp_flag = 0;
long loop_flag = 0;
long voicefree_flag = SPU_ALLCH;
char reverb_changed = 0;
unsigned int SFX_ReverbDepthSetTimer = 0;

/** Scratch volume used by baddy sound playback. */
int SFX_v = 0;

/**
 * Per-voice state and sound-RAM allocation records, zero-initialized.
 */
static Uint16 voicePitch[SFX_VOICE_COUNT];
static Uint16 voiceVolume[SFX_VOICE_COUNT];
static soundRAMentry soundRAMSlots[4];
static Uint16 pitchPriorToPause[SFX_VOICE_COUNT];

// Prototypes
static unsigned int playSFX(unsigned int sfx, unsigned char pitch, short vl, short vr, int pitch_offset, unsigned short volMod);
static int allocateVoice(void);
static unsigned int translateLevelSpecificAliasToIndex(unsigned short alias);
static unsigned int translateGlobalAliasToIndex(unsigned short alias);
static unsigned int sfxMalloc(unsigned int size);
int SFX_OpenVABFile(char *filename, void **soundBuffer);
void SFX_ParseSFXFile(char *name, unsigned int *entries,
                      unsigned short *aliases, int maxEntries, int mask);

// Functions

/**
 * Starts up the sound system: initializes the SPU library, sets up the sound
 * RAM allocator with a single free 0x7EFF0-byte block at SPU address 0x1010,
 * and sets the master and CD audio volumes with CD reverb and mixing enabled.
 *
 * Address:   0x8004BF64
 * SFX_InitAtStart(void)
 */
void SFX_InitAtStart(void) {
    SpuCommonAttr attr;

    SpuInit();

    int maxSize = 0x0007EFF0;
    int i = 1;

    soundRAMSlots[0].start = 4112;
    soundRAMSlots[0].size = maxSize;
    soundRAMSlots[0].occupied = false;

    do {
        soundRAMSlots[i].size = 0;
        soundRAMSlots[i].start = 0;
        soundRAMSlots[i].occupied = false;
        i++;
    } while (i < 4);

    attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR |
                SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR |
                SPU_COMMON_CDREV | SPU_COMMON_CDMIX;
    attr.mvol.left = 0x3FFF;
    attr.mvol.right = 0x3FFF;
    attr.cd.volume.left = 0x7F00;
    attr.cd.volume.right = 0x7F00;
    attr.cd.reverb = 1;
    attr.cd.mix = 1;
    SpuSetCommonAttr(&attr);
}

/**
 * Loads the global sound bank.  Turns reverb off, transfers the named VAB
 * file into sound RAM, and reads the matching .SFX table into SFXArray and
 * SFXAliasArray.
 *
 * Address:   0x8004C00C
 * SFX_Init(char *)
 *
 * @param filename  VAB filename, such as "shell.vab"; its three-letter
 *                  extension is replaced with SFX to find the sound table.
 */
void SFX_Init(char * filename) {
    SFX_SetReverbType(0);
    SFXVABId = SFX_OpenVABFile(filename, &pSFXVABHeader);
    SFX_ParseSFXFile(filename, SFXArray, SFXAliasArray, SFX_ALIAS_COUNT, 0);
    int i = 0;
    do {
        i++;
    } while (i < 64);
    i--;
}

/**
 * Copies the level name and appends the VAB filename extension before loading
 * the level-specific sound bank and its alias table.
 *
 * Address:   0x8004C07C
 * SFX_SpoolInLevelSFX(const char *)
 *
 * @param p_name Level name without an extension.
 */
void SFX_SpoolInLevelSFX(const char * p_name) {
    char filename[20];

    for (int i = 0; ; i++) {
        if (*p_name) {
            filename[i] = *p_name++;
        } else {
            filename[i++] = '.';
            filename[i++] = 'V';
            filename[i++] = 'A';
            filename[i++] = 'B';
            filename[i] = '\0';
            break;
        }
    }

    LevelSpecificSFXVABId = SFX_OpenVABFile(filename,
                                            &pLevelSpecificSFXVABHeader);
    SFX_ParseSFXFile(filename, SFXLevelSpecificArray,
                     SFXLevelSpecificAliasArray, SFX_ALIAS_COUNT,
                     SFX_LEVEL_SPECIFIC);
}

/**
 * Hook for spooling in a MIDI sequence; the body is empty.
 *
 * Address:   0x8004C138
 * SFX_SpoolInMIDI(const char *)
 *
 * @param p_name  MIDI asset name; unused.
 */
void SFX_SpoolInMIDI(const char * p_name) {
}

/**
 * Hook for releasing the spooled MIDI sequence; the body is empty.
 *
 * Address:   0x8004C140
 * SFX_SpoolOutMIDI(void)
 */
void SFX_SpoolOutMIDI(void) {
}

/**
 * Loads a VAB sound bank and copies its waveform data into a block of SPU
 * sound RAM.  Each entry of the header's waveform size table is rewritten to
 * hold that waveform's SPU start address divided by 8, fsize is replaced with
 * the block's start address, and the memory copy is shrunk to the header.
 *
 * Address:   0x8004C148
 * SFX_OpenVABFile(char *, void **)
 *
 * @param filename  Name of the VAB file to load.
 * @param p_soundbuffer  Receives the retained VAB header and tone table.
 * @return 1 after the VAB image has been loaded and transferred.
 */
int SFX_OpenVABFile(char * filename, void ** p_soundbuffer) {
    int vab_size = FileIO_Open(filename);
    unsigned char *p_buffer =
        (unsigned char *)Mem_New(vab_size + 64, 1, 1);
    FileIO_Load(p_buffer);
    FileIO_Sync();

    VabHdr *header = (VabHdr *)p_buffer;
    unsigned int waveform_data_size = header->fsize;
    int headsize = header->ps * SFX_VAB_TONES_PER_PROGRAM * sizeof(VagAtr) +
                   SFX_VAB_TONE_TABLE_OFFSET + SFX_VAB_OFFSET_TABLE_SIZE;
    waveform_data_size -= headsize;
    waveform_data_size += 63;
    waveform_data_size &= ~0x3F;

    int transfer_address = sfxMalloc(waveform_data_size);

    SpuSetTransferStartAddr(transfer_address);
    SpuWrite(p_buffer + headsize, waveform_data_size);
    SpuIsTransferCompleted(SPU_TRANSFER_WAIT);

    unsigned short *p_offset =
        (unsigned short *)(p_buffer + SFX_VAB_TONE_TABLE_OFFSET +
                           header->ps * SFX_VAB_TONES_PER_PROGRAM *
                           sizeof(VagAtr));
    unsigned int address = transfer_address;
    int w = 0;
    do {
        int size = *p_offset;
        *p_offset = (unsigned short)(address >> 3);
        p_offset++;
        w++;
        address += size << 3;
    } while (w < SFX_VAB_OFFSET_COUNT);

    header->fsize = transfer_address;
    Mem_Shrink(p_buffer, headsize);

    TotalVabUsage += headsize;
    *p_soundbuffer = p_buffer;

    return 1;
}

/**
 * Resolve an SFX alias and play it equally on left/right channels.  A
 * non-looping sound is also queued for the replay recorder through
 * Video_SFXPlay.
 *
 * Address:   0x8004C258
 * SFX_PlayX(unsigned int, short, int)
 *
 * @param sound  Global or level-specific sound alias, including option flags.
 * @param vol  Base volume applied to both stereo channels.
 * @param pitch_offset  Signed pitch adjustment added to the table pitch.
 * @return Bit field of allocated SPU voices, or 0 when playback fails.
 */
unsigned int SFX_PlayX(unsigned int sound, short vol, int pitch_offset) {
    bool no_reverb;
    unsigned short soundIdx;
    unsigned int global_index;
    bool level_specific;
    unsigned int *p_array;
    unsigned int vol_mod;
    unsigned int pitch;
    unsigned int sfx;
    unsigned int packed;

    if (sound == SFX_INVALID_SOUND) {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    global_index = sound;
    if (sound == SFX_INVALID_SOUND) {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == global_index) {
            return 0;
        }
    }

    sound *= SFX_WORDS_PER_SOUND;
    if (level_specific) {
        p_array = &SFXLevelSpecificArray[sound];
    } else {
        p_array = &SFXArray[sound];
    }

    if ((p_array[0] & SFX_LOOPING) == 0) {
        Video_SFXPlay(sound, vol, pitch_offset);
    }
    sfx = p_array[0];
    packed = p_array[1];
    vol_mod = packed >> 16;
    vol = (short)((vol * vol_mod * 16) >> 16);
    vol = (short)((vol * SFXLEVEL * 4) >> 16);
    pitch = (unsigned short)packed;
    if (no_reverb) {
        sfx |= SFX_NO_REVERB;
    }
    return playSFX(sfx, pitch, vol, vol, pitch_offset,
                   vol_mod);
}

/**
 * Resolve an alias sound, scale stereo volumes, and dispatch to playSFX.
 *
 * Address:   0x8004C3A8
 * SFX_PlayLR(unsigned int, short, short, int)
 *
 * @param sound  Global or level-specific sound alias, including option flags.
 * @param vl  Base left-channel volume.
 * @param vr  Base right-channel volume.
 * @param pitch_offset  Signed pitch adjustment added to the table pitch.
 * @return Bit field of allocated SPU voices, or 0 when playback fails.
 */
unsigned int SFX_PlayLR(unsigned int sound, short vl, short vr, int pitch_offset) {
    bool no_reverb;
    unsigned short soundIdx;
    unsigned int global_index;
    bool level_specific;
    unsigned int *p_array;
    unsigned int vol_mod;
    unsigned int pitch;
    unsigned int sfx;
    unsigned int packed;

    if (sound == SFX_INVALID_SOUND) {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    global_index = sound;
    if (sound == SFX_INVALID_SOUND) {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == global_index) {
            return 0;
        }
    }

    sound *= SFX_WORDS_PER_SOUND;
    if (level_specific) {
        p_array = &SFXLevelSpecificArray[sound];
    } else {
        p_array = &SFXArray[sound];
    }

    packed = p_array[1];
    pitch = (unsigned short)packed;
    vol_mod = packed >> 16;
    vl = (short)((vl * vol_mod * 16) >> 16);
    vl = (short)((vl * SFXLEVEL * 4) >> 16);
    vr = (short)((vr * vol_mod * 16) >> 16);
    vr = (short)((vr * SFXLEVEL * 4) >> 16);

    sfx = p_array[0];
    if (no_reverb) {
        sfx |= SFX_NO_REVERB;
    }

    return playSFX(sfx, pitch, vl, vr, pitch_offset,
                   vol_mod);
}

/**
 * Resolve an alias sound from position, apply spatial falloff, and dispatch to playSFX.
 *
 * Address:   0x8004C50C
 * SFX_PlayPos(unsigned int, const CVector &, int)
 *
 * @param sound  SFX alias; bit 14 requests playback without reverb.
 * @param pos  World position of the sound source.
 * @param pitch_offset  Pitch adjustment passed to the voice allocator.
 * @return Voice bitfield, or zero when the alias cannot be resolved.
 */
unsigned int SFX_PlayPos(unsigned int sound, const CVector & pos, int pitch_offset) {
    bool no_reverb;
    unsigned int soundIdx;
    unsigned int global_index;
    bool level_specific;
    unsigned int *p_array;
    unsigned int falloff;
    unsigned int vol;
    unsigned int vol_mod;
    int vl_normalised;
    int vl;
    int vr_normalised;
    int vr;
    unsigned int pitch;
    unsigned int rv;
    unsigned int sfx;
    unsigned int packed;

    if (sound == SFX_INVALID_SOUND) {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    global_index = sound;
    if (sound == SFX_INVALID_SOUND) {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == global_index) {
            return 0;
        }
    }
    sound *= SFX_WORDS_PER_SOUND;
    if (level_specific) {
        p_array = &SFXLevelSpecificArray[sound];
    } else {
        p_array = &SFXArray[sound];
    }

    falloff = p_array[2];
    vol = Utils_CalculateSpatialAttenuation(pos, falloff >> 3, falloff);
    packed = p_array[1];
    vol_mod = packed >> 16;
    vl_normalised = (vol & 0xFFF) << 2;
    vl_normalised = (vl_normalised * vol_mod) >> 12;
    vr_normalised = (vol >> 14) & 0x3FFC;
    vr_normalised = (vr_normalised * vol_mod) >> 12;
    vl = (vl_normalised * SFXLEVEL) >> 14;
    vr = (vr_normalised * SFXLEVEL) >> 14;
    if ((int)vol < 0) {
        vl = -vl;
    }

    pitch = (unsigned short)packed;
    sfx = p_array[0];
    if (no_reverb) {
        sfx |= SFX_NO_REVERB;
    }

    rv = playSFX(sfx, pitch, vl, vr,
                 pitch_offset, vol_mod);

    {
        int i;
        for (i = 0; i < SFX_VOICE_COUNT; i++) {
            if (rv & (1 << i)) {
                SFXFalloffArray[i] = falloff | (vol_mod << 16);
                return rv;
            }
        }
    }

    return rv;
}

/**
 * Reads the current SPU pitch of the voice selected by a voice bit field.
 *
 * Address:   0x8004C6C4
 * SFX_GetVoicePitch(unsigned int)
 *
 * @param voice_bf  Bit field selecting the voice whose attributes are queried.
 * @return Current SPU pitch, or 1000 while sound effects are paused.
 */
unsigned short SFX_GetVoicePitch(unsigned int voice_bf) {
    SpuVoiceAttr attr;

    if (SFXPaused) {
        return 1000;
    }
    if (voice_bf == 0) {
        // No voice selected; the return value is unspecified.
    } else {
        attr.voice = voice_bf;
        SpuGetVoiceAttr(&attr);
        return attr.pitch;
    }
}

/**
 * Writes a new SPU pitch to every voice selected in the bit field.  Does
 * nothing while sound effects are paused or when no voice is selected.
 *
 * Address:   0x8004C704
 * SFX_SetVoicePitch(unsigned int, unsigned short)
 *
 * @param voice_bf Bit field selecting the voices to update.
 * @param pitch New SPU pitch value for every selected voice.
 */
void SFX_SetVoicePitch(unsigned int voice_bf, unsigned short pitch) {
    struct SpuVoiceAttr attr;

    if (SFXPaused) return;
    if (voice_bf == 0) return;

    int v;
    for (v = 0; v < SFX_VOICE_COUNT; v++) {
        if (voice_bf & (1 << v)) {
            attr.mask = SPU_VOICE_PITCH;
            attr.pitch = pitch;
            SpuNSetVoiceAttr(v, &attr);
        }
    }
}

/**
 * Recomputes the selected voices' stereo volume and optionally adjusts pitch
 * for the listener's change in distance.
 *
 * Address:   0x8004C790
 * SFX_ModifyPos(unsigned int, const CVector &, int)
 *
 * @param voice_id Bit field selecting the voices to update.
 * @param pos World-space sound position.
 * @param delta_dist Change in listener distance used for the pitch adjustment.
 */
void SFX_ModifyPos(unsigned int voice_id, const CVector & pos, int delta_dist) {
    struct SpuVoiceAttr attr;

    if (voice_id == 0) return;

    int v = 0;
    do {
        if (voice_id & (1 << v)) {
            Uint16 rawSpatial = SFXFalloffArray[v];
            unsigned int vol = Utils_CalculateSpatialAttenuation(pos, rawSpatial >> 3, rawSpatial);

            unsigned int vol_mod = SFXFalloffArray[v] >> 16;
            int vl_normalised = vol & 0xFFF;
            vol_mod &= 0x3FFF;
            vl_normalised = (int)((unsigned int)(vl_normalised * vol_mod) >> 12);
            if (vl_normalised < -0x3FFF) vl_normalised = -0x3FFF;
            if (vl_normalised >= 0x4000) vl_normalised = 0x3FFF;

            int vr_normalised = (vol >> 16) & 0xFFF;
            vr_normalised = (int)((unsigned int)(vr_normalised * vol_mod) >> 12);

            int scaledLeft = (vl_normalised * SFXLEVEL) >> 14;
            attr.volume.left = scaledLeft;
            if (vr_normalised < -0x3FFF) vr_normalised = -0x3FFF;
            if (vr_normalised >= 0x4000) vr_normalised = 0x3FFF;

            attr.volume.right =
                (short)((vr_normalised * SFXLEVEL) >> 14);
            if ((int)vol < 0) {
                attr.volume.left = -scaledLeft;
            }

            attr.voice = v;
            attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;

            if (delta_dist != 0) {
                Uint16 pitchData = voicePitch[v];
                int adjusted = pitchData * delta_dist;
                attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR |
                            SPU_VOICE_PITCH;
                if (adjusted < 0) adjusted += 0x1FFF;
                int pitchAdjustment = adjusted >> 13;
                int new_pitch = pitchData - pitchAdjustment;
                if (pitchData < new_pitch) {
                    int delta2 = new_pitch - pitchData;
                    int limit = pitchData + (pitchData >> 1);
                    if (limit < delta2) {
                        new_pitch = limit;
                    }
                }
                attr.pitch = new_pitch;
            }

            SpuNSetVoiceAttr(v, &attr);
        }
        v++;
    } while (v < SFX_VOICE_COUNT);
}

/**
 * Sets the stereo volume of the selected voices.  The requested levels are
 * capped, scaled by SFXLEVEL, then scaled by each selected voice's volume
 * modifier and clamped before being written.  The per-voice scaling is applied
 * to the running values, so each later voice in the mask also carries the
 * modifiers of the voices before it.
 *
 * Address:   0x8004C938
 * SFX_ModifyVol(unsigned int, int, int)
 *
 * @param voice_id  Bit field selecting the voices to update.
 * @param vl  Requested left-channel volume.
 * @param vr  Requested right-channel volume.
 */
void SFX_ModifyVol(unsigned int voice_id, int vl, int vr) {
    SpuVoiceAttr attr;

    if (voice_id == 0) return;

    if (vl >= 0x4000) vl = 0x3FFF;
    if (vr >= 0x4000) vr = 0x3FFF;

    vl = (vl * SFXLEVEL) >> 14;
    vr = (vr * SFXLEVEL) >> 14;

    int v = 0;

    do {
        if (voice_id & (1 << v)) {
            vl = (vl * voiceVolume[v]) >> 12;
            vr = (vr * voiceVolume[v]) >> 12;
            attr.voice = v;
            attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            if (vl < -0x3FFF) vl = -0x3FFF;
            if (vl >= 0x4000) vl = 0x3FFF;
            if (vr < -0x3FFF) vr = -0x3FFF;
            if (vr >= 0x4000) vr = 0x3FFF;
            attr.volume.left = vl;
            attr.volume.right = vr;
            SpuNSetVoiceAttr(v, &attr);
        }
        v++;
    } while (v < SFX_VOICE_COUNT);
}

/**
 * Hook for resetting the MIDI pause state saved before a pause; the body is
 * empty.
 *
 * Address:   0x8004CA74
 * SFX_ResetMIDIPausedPriorToPause(void)
 */
void SFX_ResetMIDIPausedPriorToPause(void) {
}

/**
 * Clears the sound-effect pause flag.
 *
 * Address:   0x8004CA7C
 * SFX_LevelStart(void)
 */
void SFX_LevelStart(void) {
    SFXPaused = false;
}

/**
 * Pause active SFX voices by saving their pitch and forcing pitch to zero.
 *
 * Address:   0x8004CA88
 * SFX_Pause(void)
 */
void SFX_Pause(void) {
    SpuVoiceAttr attr;

    if (SFXPaused) return;

    int v = 0;

    SFXPaused = true;
    attr.mask = SPU_VOICE_PITCH;
    attr.pitch = 0;

    do {
        SpuGetVoicePitch(v, &pitchPriorToPause[v]);
        SpuNSetVoiceAttr(v, &attr);
        v++;
    } while (v < SFX_VOICE_COUNT);

    Redbook_XAPause(1);
}

/**
 * Restore saved voice pitches and resume XA after an SFX pause.
 *
 * Address:   0x8004CB04
 * SFX_Unpause(void)
 */
void SFX_Unpause(void) {
    SpuVoiceAttr attr;

    if (!SFXPaused) return;

    int v = 0;

    SFXPaused = false;
    attr.mask = SPU_VOICE_PITCH;

    do {
        attr.pitch = pitchPriorToPause[v];
        SpuNSetVoiceAttr(v, &attr);
        v++;
    } while (v < SFX_VOICE_COUNT);

    Redbook_XAPause(0);
}

/**
 * Stops every voice in turn.
 *
 * Address:   0x8004CB78
 * SFX_StopAll(void)
 */
void SFX_StopAll(void) {
    int i;
    for (i = 0; i < SFX_VOICE_COUNT; i++) {
        SFX_Stop(1 << i);
    }
}

/**
 * Removes the voices from the no-key-off, loop, voice-on and key-on masks and
 * queues them for key-off.
 *
 * Address:   0x8004CBBC
 * SFX_Stop(unsigned int)
 *
 * @param voice_id  Bit field selecting the voices to stop.
 */
void SFX_Stop(unsigned int voice_id) {
    nko_flag &= ~voice_id;
    loop_flag &= ~voice_id;
    voiceon_flag &= ~voice_id;
    keyon_queue &= ~voice_id;
    keyoff_queue |= voice_id;
}

/**
 * Selects an SPU reverb mode.  Mode 0 switches reverb off for every voice and
 * cancels any pending depth change.  Any other mode turns SPU reverb on and, if
 * that succeeds, enables it for every voice and starts SFX_ReverbDepthSetTimer
 * for 240 enabled vertical blank updates, including those during pauses.
 * If enabling reverb fails, reverb is disabled on all voices and the timer
 * keeps its previous value. Nothing changes if the SPU rejects the mode.
 *
 * Address:   0x8004CC04
 * SFX_SetReverbType(unsigned char)
 *
 * @param reverb_type  SPU reverb mode index; 0 turns reverb off.
 */
void SFX_SetReverbType(unsigned char reverb_type) {
    SpuReverbAttr attr;
    attr.mask = SPU_REV_MODE;
    attr.mode = reverb_type;
    int ret = SpuSetReverbModeParam(&attr);
    if (ret == -1) return;

    if (reverb_type == 0) {
        SFX_ReverbDepthSetTimer = 0;
        SpuSetReverbVoice(SPU_OFF, SPU_ALLCH);
    } else {
        if (SpuSetReverb(SPU_ON)) {
            SFX_ReverbDepthSetTimer = SFX_REVERB_DELAY_TICKS;
            SpuSetReverbVoice(SPU_ON, SPU_ALLCH);
        } else {
            SpuSetReverbVoice(SPU_OFF, SPU_ALLCH);
        }
    }
}

/**
 * Selects reverb type zero.
 *
 * Address:   0x8004CC84
 * SFX_ReverbOff(void)
 */
void SFX_ReverbOff(void) {
    SFX_SetReverbType(0);
}

/**
 * Sets the left and right reverb depths, each scaled by 256.
 *
 * Address:   0x8004CCA4
 * SFX_SetReverbDepth(unsigned char, unsigned char)
 *
 * @param ld  Left-channel reverb depth.
 * @param rd  Right-channel reverb depth.
 */
void SFX_SetReverbDepth(unsigned char ld, unsigned char rd) {
    SpuReverbAttr attr;
    attr.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    attr.depth.left = ld << 8;
    attr.depth.right = rd << 8;
    SpuSetReverbModeParam(&attr);
}

/**
 * Hook for fading out the MIDI music; the body is empty.
 *
 * Address:   0x8004CCDC
 * SFX_MIDIFadeOut(int)
 *
 * @param ticks  Requested fade duration in ticks.
 */
void SFX_MIDIFadeOut(int ticks) {
}

/**
 * Hook for stopping the MIDI music; the body is empty.
 *
 * Address:   0x8004CCE4
 * SFX_MIDIStop(void)
 */
void SFX_MIDIStop(void) {
}

/**
 * Hook for fading in the MIDI music; the body is empty.
 *
 * Address:   0x8004CCEC
 * SFX_MIDIFadeIn(int)
 *
 * @param ticks  Requested fade duration in ticks.
 */
void SFX_MIDIFadeIn(int ticks) {
}

/**
 * Hook for muting MIDI channels; the body is empty.
 *
 * Address:   0x8004CCF4
 * SFX_MIDIChannelMute(unsigned short)
 *
 * @param mute  Channel-mute mask; unused.
 */
void SFX_MIDIChannelMute(unsigned short mute) {
}

/**
 * Allocates SPU voices for the selected VAB tones and queues them to start.
 *
 * Address:   0x8004CCFC
 * playSFX(unsigned int, unsigned char, short, short, int, unsigned short)
 *
 * @param sfx  Packed VAB/program/tone selection and playback flags.
 * @param pitch  Base MIDI-style pitch value.
 * @param vl  Left-channel volume.
 * @param vr  Right-channel volume.
 * @param pitch_offset  Signed adjustment applied to the base pitch.
 * @param volMod  Per-sound volume modifier.
 * @return Bit field of the voices used, or 0 when not enough voices were free.
 */
static unsigned int playSFX(unsigned int sfx, unsigned char pitch, short vl, short vr, int pitch_offset, unsigned short volMod) {
    bool looping;
    unsigned short prog;
    unsigned short tones;
    unsigned short voices;
    int voice_bf;

    looping = (sfx & SFX_LOOPING) != 0;
    prog = (sfx >> 16) & 0x7f;
    tones = sfx;

    if (pitch_offset) {
        pitch = (pitch + pitch_offset) & 0xff;
    }

    if (tones < 2) {
        voices = 1;
    } else {
        voices = 0;
        for (int t = 0; t < SFX_VAB_TONES_PER_PROGRAM; t++) {
            if ((tones >> t) & 1) {
                voices++;
            }
        }
    }

    voice_bf = 0;
    for (int i = 0; i < voices; i++) {
        int free = allocateVoice();
        if (free == -1) {
            voice_bf = 0;
            break;
        }
        voice_bf |= 1 << free;
    }

    if (voice_bf > 0) {
        unsigned int lzc;
        char *p_vab_hdr;
        int tone_start;
        SpuVoiceAttr attr;

        gte_ldlzc(voice_bf);
        if ((sfx & SFX_LEVEL_SPECIFIC) == 0) {
            p_vab_hdr = (char *)pSFXVABHeader;
        } else {
            p_vab_hdr = (char *)pLevelSpecificSFXVABHeader;
        }
        gte_stlzc(&lzc);

        lzc = 32 - lzc;
        tone_start = 0;
        attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH |
                    SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 |
                    SPU_VOICE_ADSR_ADSR2;

        for (int v = 0; v < lzc && tones; v++) {
            // This build enables reverb on every active voice.
            bool no_reverb = false;
            if (((voice_bf >> v) & 1) == 0) {
                continue;
            }
            for (int t = tone_start; t < SFX_VAB_TONES_PER_PROGRAM; t++) {
                if (((tones >> t) & 1) == 0) {
                    continue;
                }
                VagAtr *p_vagatr =
                    (VagAtr *)(p_vab_hdr + SFX_VAB_TONE_TABLE_OFFSET +
                               prog * SFX_VAB_TONES_PER_PROGRAM *
                               sizeof(VagAtr)) + t;
                tone_start = t + 1;

                if (vl < -0x3fff) vl = -0x3fff;
                if (vl > 0x3fff) vl = 0x3fff;
                if (vr < -0x3fff) vr = -0x3fff;
                if (vr > 0x3fff) vr = 0x3fff;

                int reverb_voice = 1 << v;
                voiceVolume[v] = volMod;
                attr.voice = reverb_voice;
                attr.volume.left = vl;
                attr.volume.right = vr;

                attr.pitch = SsPitchFromNote(
                    pitch, 0, p_vagatr->center,
                    p_vagatr->shift);
                voicePitch[v] = attr.pitch;

                unsigned short *p_offset =
                    (unsigned short *)(p_vab_hdr +
                        SFX_VAB_TONE_TABLE_OFFSET +
                        ((VabHdr *)p_vab_hdr)->ps *
                        SFX_VAB_TONES_PER_PROGRAM *
                        sizeof(VagAtr));
                attr.addr = p_offset[p_vagatr->vag] << 3;
                attr.adsr1 = p_vagatr->adsr1;
                attr.adsr2 = p_vagatr->adsr2;

                SpuNSetVoiceAttr(v, &attr);

                if (no_reverb) {
                    if (reverb_queue & reverb_voice) {
                        reverb_changed = 1;
                        reverb_queue &= ~reverb_voice;
                    }
                } else {
                    if ((reverb_queue & reverb_voice) == 0) {
                        reverb_changed = 1;
                        reverb_queue |= reverb_voice;
                    }
                }
                if (looping) {
                    loop_flag |= (1 << v);
                }

                voicefree_flag &= ~(1 << v);
                nko_flag |= (1 << v);
                voiceon_flag |= (1 << v);
                keyon_queue |= (1 << v);
                keyoff_queue &= ~(1 << v);
                tones &= ~(1 << t);
                break;
            }
        }
    }

    return voice_bf;
}

/**
 * Finds the lowest-numbered voice flagged in voicefree_flag.  The voice is not
 * claimed; its free bit stays set until the caller starts a tone on it.
 *
 * Address:   0x8004D0CC
 * allocateVoice(void)
 *
 * @return Index of a free voice, or -1 when every voice is occupied.
 */
static int allocateVoice(void) {
    int i;

    for (i = 0; i < SFX_VOICE_COUNT; i++) {
        if (voicefree_flag & (1 << i)) {
            return i;
        }
    }

    return -1;
}

/**
 * Apply queued key and reverb changes and update the free voice mask.
 * Skip looping voices and those started since the previous vertical blank.
 * A silent active voice sets its exp_flag bit on one scan and loses its
 * voiceon_flag bit on the next. A later scan can then free it. A reused
 * voice with exp_flag already set skips the first step.
 *
 * Address:   0x8004D108
 * SFX_ProcessingPerFrame(void)
 */
void SFX_ProcessingPerFrame(void) {
    voicefree_flag = 0;

    // Process keyon_queue
    if (keyon_queue) {
        SpuSetKey(SPU_ON, keyon_queue);
        keyon_queue = 0;
    }

    // Process keyoff_queue
    if (keyoff_queue) {
        SpuSetKey(SPU_OFF, keyoff_queue);
        keyoff_queue = 0;
    }

    // Process reverb_changed
    if (reverb_changed) {
        SpuSetReverbVoice(SPU_BIT, reverb_queue);
        reverb_changed = 0;
    }

    for (int i = 0; i < SFX_VOICE_COUNT; i++) {
        short env;
        const long mask = SPU_VOICECH(i);

        if ((nko_flag & mask) || (loop_flag & mask))
            continue;

        SpuGetVoiceEnvelope(i, &env);
        if (voiceon_flag & mask) {
            if (env != 0)
                continue;

            if (exp_flag & mask)
                voiceon_flag &= ~mask;
            else
                exp_flag |= mask;
        } else if (env == 0) {
            voicefree_flag |= mask;
        }
    }

    nko_flag = 0;
}

/**
 * Build the matching .SFX filename, load its compact table, and unpack aliases.
 *
 * Address:   0x8004D248
 * SFX_ParseSFXFile(char *, unsigned int *, unsigned short *, int, int)
 *
 * @param p_name  Source asset name whose extension is replaced with `.SFX`.
 * @param array  Receives unpacked three-word sound records.
 * @param aliasArray  Receives the alias associated with each sound record.
 * @param maxEntries  Capacity of the alias table.
 * @param mask  Flag bits ORed into every unpacked sound record.
 */
void SFX_ParseSFXFile(char * p_name, unsigned int * array, unsigned short * aliasArray, int maxEntries, int mask) {
    char filename[20];
    unsigned char *p_block;
    int alias_index;

    for (int i = 0; ; i++) {
        if (*p_name) {
            filename[i] = *p_name++;
        } else {
            i -= 3;
            filename[i++] = 'S';
            filename[i++] = 'F';
            filename[i++] = 'X';
            filename[i] = '\0';
            break;
        }
    }

    // Load the .SFX table into a temporary 2 KB block.
    p_block = static_cast<unsigned char *>(Mem_New(SFX_FILE_BUFFER_SIZE, 0, 1));
    FileIO_Open(filename);
    FileIO_Load(p_block);
    FileIO_Sync();

    alias_index = 0;
    unsigned int *p_array;
    unsigned int *p_parse = (unsigned int *)p_block;
    unsigned int val = *p_parse;
    p_parse++;
    if (val != SFX_FILE_END) {
        unsigned int loopMarker = 254;
        unsigned int loopMask = mask | SFX_LOOPING;
        unsigned short *p_alias = aliasArray;
        p_array = array;

        do {
            if ((val & 0xFF) == loopMarker) {
                p_array[0] = loopMask;
            } else {
                p_array[0] = mask;
            }

            alias_index++;
            unsigned int tone;
            p_array[0] |= ((val >> 8) & 0xFF) << 16;
            tone = 1 << (val >> 16);
            p_array[0] |= tone;
            p_array++;

            unsigned int vol_and_falloff;
            p_array[0] = val >> 24;
            vol_and_falloff = *p_parse++;
            p_array[0] |= vol_and_falloff & 0xFFFF0000;
            p_array++;
            p_array[0] = vol_and_falloff & 0xFFFF;
            p_array++;

            *p_alias++ = *p_parse;
            p_parse += 2;
            val = *p_parse++;
        } while (val != SFX_FILE_END);
    }

    if (alias_index < maxEntries) {
        aliasArray[alias_index] = SFX_ALIAS_END;
    }
    Mem_Delete(p_block);
}

/**
 * Looks up a sound alias in SFXLevelSpecificAliasArray, stopping at the first
 * 0xFFFF terminator.
 *
 * Address: 0x8004D408
 *
 * @param alias  Level-specific alias to resolve.
 * @return Matching table index, or `UINT_MAX` when not found.
 */
static unsigned int translateLevelSpecificAliasToIndex(unsigned short alias) {
    int i = 0;
    unsigned short e;
    for (; i < SFX_ALIAS_COUNT; i++) {
        e = SFXLevelSpecificAliasArray[i];
        if (e == SFX_ALIAS_END) return SFX_INVALID_SOUND;
        if (alias == e) return i;
    }
    return SFX_INVALID_SOUND;
}

/**
 * Looks up a sound alias in SFXAliasArray, stopping at the first 0xFFFF
 * terminator.
 *
 * Address: 0x8004D45C
 *
 * @param alias  Global alias to resolve.
 * @return Matching table index, or `UINT_MAX` when not found.
 */
static unsigned int translateGlobalAliasToIndex(unsigned short alias) {
    int i = 0;
    unsigned short e;
    for (; i < SFX_ALIAS_COUNT; i++) {
        e = SFXAliasArray[i];
        if (e == SFX_ALIAS_END) return SFX_INVALID_SOUND;
        if (alias == e) return i;
    }
    return SFX_INVALID_SOUND;
}

/**
 * Allocate a block from the three-entry SPU sound RAM slot table, splitting free space.
 *
 * Address:   0x8004D4B0
 * sfxMalloc(unsigned int)
 *
 * @param size  Buffer size in bytes.
 * @return Start address of the allocated SPU RAM block, or zero when full.
 */
static unsigned int sfxMalloc(unsigned int size) {
    int i = 0;
    do {
        if (!soundRAMSlots[i].occupied) {
            if (soundRAMSlots[i].start != 0) {
                if (soundRAMSlots[i].size >= size) {
                    soundRAMSlots[i].occupied = true;
                    if (size < soundRAMSlots[i].size) {
                        soundRAMSlots[i + 1].start = soundRAMSlots[i].start + size;
                        soundRAMSlots[i + 1].size = soundRAMSlots[i].size - size;
                        soundRAMSlots[i].size = size;
                    }
                    return soundRAMSlots[i].start;
                }
            }
        }
        i++;
    } while (i < 3);
    return 0;
}
