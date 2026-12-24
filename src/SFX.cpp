// SFX.cpp -- Sound effects: VAB loading into SPU sound RAM, alias tables,
// voice allocation, positional volume, pause and reverb control.

#include "SFX.h"

#include "TYPES.h"

#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "CFRICTION.h"

/* VabHdr, ProgAtr and VagAtr come from the Psy-Q sound library. */
#include <LIBSND.H>

// Psy-Q SPU types and API declarations.
#include <LIBSPU.H>
#include "SOUNDLEVELS.h"
#include "MEM.h"
#include "REDBOOK.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "VIDEO.h"
#include "FILEIO.h"

/** SPU sound RAM is byte-addressed. The last slot is reserved for split remainders. */
static const Sint32 SFX_RAM_SLOT_COUNT = 4;
static const Sint32 SFX_RAM_SIZE = 512 * 1024;
static const Sint32 SFX_RAM_FIRST_ADDRESS = 0x1010;

enum {
    SFX_VOICE_COUNT = 24,
    SFX_MAX_VOLUME = SfxUnityGain - 1,
    SFX_INITIAL_CD_VOLUME = 0x7F00,
    SFX_TRANSFER_ALIGNMENT = 64,
    SFX_SOUND_INDEX_MASK = 0x3FFF,
    SFX_NO_REVERB = 0x4000,
    SFX_ALIAS_COUNT = 64,
    SFX_WORDS_PER_SOUND = 3,
    SFX_FILE_BUFFER_SIZE = 2048,
    SFX_LOOP_MARKER = 254,
    SFX_ALIAS_END = 0xFFFF,
    SFX_VAB_PROGRAM_COUNT = 128,
    SFX_VAB_TONES_PER_PROGRAM = 16,
    SFX_VAB_OFFSET_COUNT = 256,
    SFX_VAB_ADDRESS_UNIT = 8,  // bytes per SPU address in the offset table
    SFX_VAB_TONE_BYTES_PER_PROGRAM = SFX_VAB_TONES_PER_PROGRAM * sizeof(VagAtr),
    SFX_VAB_TONE_TABLE_OFFSET = sizeof(VabHdr) +
                                sizeof(ProgAtr) * SFX_VAB_PROGRAM_COUNT,
    SFX_VAB_OFFSET_TABLE_SIZE = sizeof(Uint16) *
                                SFX_VAB_OFFSET_COUNT
};

/** Flags in the packed playback word, shared by the file loader and playSFX. */
static const Uint32 SFX_LEVEL_SPECIFIC = 1 << 30;
static const Uint32 SFX_LOOPING = 1 << 31;

/** The spatial volume word can reverse the phase of the left channel. */
static const Uint32 SFX_REVERSE_PHASE = 1 << 31;

/** End markers for the packed file and the unsigned sound lookup result. */
static const Uint32 SFX_FILE_END = 0xFFFFFFFF;
static const Uint32 SFX_INVALID_SOUND = ~0;

/** A contiguous range of SPU sound RAM, measured in bytes. */
struct soundRAMentry {
    Uint32 start;
    Uint32 size;
    bool occupied;
};

/** Global and level-local sound definitions populated from VAB files. */
Uint32 SFXArray[SFX_ALIAS_COUNT * SFX_WORDS_PER_SOUND];
Uint16 SFXAliasArray[SFX_ALIAS_COUNT];
Uint32 SFXLevelSpecificArray[SFX_ALIAS_COUNT * SFX_WORDS_PER_SOUND];
Uint16 SFXLevelSpecificAliasArray[SFX_ALIAS_COUNT];

/** Per-voice spatial falloff (low 16 bits) and volume modifier (high 16 bits). */
Uint32 SFXFalloffArray[SFX_VOICE_COUNT];

/**
 * The SPU allocator starts with an empty 136-byte workspace.
 */
char SoundRamMemoryManagementTable[136];

/**
 * Sound RAM used by each SPU reverb mode, from off through pipe.
 * The demo retains this table even though its reverb setup never reads it.
 */
static Uint32 reverbWorkspace[SPU_REV_MODE_MAX] = {
    128, 9920, 8000, 18496, 28640, 44512, 63168, 98368, 98368, 15360
};

/**
 * VAB headers stay in main memory after waveform transfer to the SPU.
 * Init_ResetMemory clears their accumulated size.
 */
Sint32 TotalVabUsage = 0;
void *pSFXVABHeader = 0;
void *pLevelSpecificSFXVABHeader = 0;
static Sint32 SFXVABId = -1;
static Sint32 LevelSpecificSFXVABId = -1;
bool SFXPaused = false;
static Uint32 soundRAMOccupied = 0;
long nko_flag = 0;
long keyon_queue = 0;
unsigned long reverb_queue = SPU_ALLCH;
long keyoff_queue = 0;
long voiceon_flag = 0;
long exp_flag = 0;
long loop_flag = 0;
long voicefree_flag = SPU_ALLCH;
char reverb_changed = 0;

/** Countdown advanced by Utils_VblankProcessing. */
Uint32 SFX_ReverbDepthSetTimer;

/** The demo reads this volume after playback starts but never sets it directly. */
Sint32 SFX_v;

/**
 * Per-voice state and sound-RAM allocation records, zero-initialized.
 */
static Uint16 voicePitch[SFX_VOICE_COUNT];
static Uint16 voiceVolume[SFX_VOICE_COUNT];
static soundRAMentry soundRAMSlots[SFX_RAM_SLOT_COUNT];
static Uint16 pitchPriorToPause[SFX_VOICE_COUNT];

static Uint32 playSFX(Uint32 sfx, Uint8 pitch, Sint16 vl, Sint16 vr, Sint32 pitch_offset, Uint16 volMod);
static Sint32 allocateVoice(void);
static Uint32 translateLevelSpecificAliasToIndex(Uint16 alias);
static Uint32 translateGlobalAliasToIndex(Uint16 alias);
static Uint32 sfxMalloc(Uint32 size);
static void sfxFree(Uint32 start);
static void sfxMergeFreeSlots(void);
void SFX_CloseVABFile(Sint32 vabId, void *p_soundbuffer);
Sint32 SFX_OpenVABFile(char *filename, void **soundBuffer);
void SFX_ParseSFXFile(char *name, Uint32 *entries,
                      Uint16 *aliases, Sint32 maxEntries, Sint32 mask);

/**
 * Starts up the sound system: initializes the SPU library, sets up the sound
 * RAM allocator with one free block above the reserved SPU area,
 * and sets the master and CD audio volumes with CD reverb and mixing enabled.
 */
void SFX_InitAtStart(void) {
    SpuCommonAttr attr;

    SpuInit();

    soundRAMSlots[0].start = SFX_RAM_FIRST_ADDRESS;
    soundRAMSlots[0].size = SFX_RAM_SIZE - SFX_RAM_FIRST_ADDRESS;
    soundRAMSlots[0].occupied = false;

    for (Sint32 i = 1; i < SFX_RAM_SLOT_COUNT; ++i) {
        soundRAMSlots[i].size = 0;
        soundRAMSlots[i].start = 0;
        soundRAMSlots[i].occupied = false;
    }

    attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR |
                SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR |
                SPU_COMMON_CDREV | SPU_COMMON_CDMIX;
    attr.mvol.left = SFX_MAX_VOLUME;
    attr.mvol.right = SFX_MAX_VOLUME;
    attr.cd.volume.left = SFX_INITIAL_CD_VOLUME;
    attr.cd.volume.right = SFX_INITIAL_CD_VOLUME;
    attr.cd.reverb = SPU_ON;
    attr.cd.mix = SPU_ON;
    SpuSetCommonAttr(&attr);
}

/**
 * Loads the global sound bank.  Turns reverb off, transfers the named VAB
 * file into sound RAM, and reads the matching .SFX table into SFXArray and
 * SFXAliasArray.
 *
 * @param filename  VAB filename, such as "shell.vab"; its three-letter
 *                  extension is replaced with SFX to find the sound table.
 */
void SFX_Init(char * filename) {
    SFX_SetReverbType(0);
    SFXVABId = SFX_OpenVABFile(filename, &pSFXVABHeader);
    SFX_ParseSFXFile(filename, SFXArray, SFXAliasArray, SFX_ALIAS_COUNT, 0);

    // The demo still iterates over the global aliases after loading the table.
    for (Sint32 i = 0; i < SFX_ALIAS_COUNT; ++i) {
    }
}

/**
 * Copies the level name and appends the VAB filename extension before loading
 * the level-specific sound bank and its alias table.
 *
 * @param p_name Level name without an extension.
 */
void SFX_SpoolInLevelSFX(const char * p_name) {
    char filename[20];

    for (Sint32 i = 0; ; i++) {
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
 * Release the level's VAB. Nothing in the March demo calls this, so its link
 * removed it. The May demo calls it when a level ends. The name is inferred.
 */
void SFX_SpoolOutLevelSFX(void) {
    if (LevelSpecificSFXVABId >= 0) {
        SFX_CloseVABFile(LevelSpecificSFXVABId, pLevelSpecificSFXVABHeader);
        LevelSpecificSFXVABId = -1;
        pLevelSpecificSFXVABHeader = 0;
    }
}

/**
 * Hook for spooling in a MIDI sequence; the body is empty.
 *
 * @param p_name  MIDI asset name; unused.
 */
void SFX_SpoolInMIDI(const char * p_name) {
}

/**
 * Hook for releasing the spooled MIDI sequence; the body is empty.
 */
void SFX_SpoolOutMIDI(void) {
}

/**
 * Free a VAB's sound RAM and its header. Only the two removed release
 * functions call this. Recovered from the May demo. The name is inferred.
 *
 * @param vabId  Unused id returned by SFX_OpenVABFile.
 * @param p_soundbuffer  VAB header kept in main memory.
 */
void SFX_CloseVABFile(Sint32 vabId, void *p_soundbuffer) {
    if (p_soundbuffer) {
        sfxFree(((VabHdr *)p_soundbuffer)->fsize);
        TotalVabUsage -= Mem_GetBlockSize(p_soundbuffer);
        Mem_Delete(p_soundbuffer);
    }
}

/**
 * Loads a VAB sound bank and copies its waveform data into a block of SPU
 * sound RAM.  Each entry of the header's waveform size table is rewritten to
 * hold that waveform's SPU start address divided by 8, fsize is replaced with
 * the block's start address, and the memory copy is shrunk to the header.
 *
 * @param filename  Name of the VAB file to load.
 * @param p_soundbuffer  Receives the retained VAB header and tone table.
 * @return 1 after the VAB image has been loaded and transferred.
 */
Sint32 SFX_OpenVABFile(char * filename, void ** p_soundbuffer) {
    Sint32 vab_size = FileIO_Open(filename);
    Uint8 *p_buffer = (Uint8 *)Mem_New(vab_size + SFX_TRANSFER_ALIGNMENT, 1, 1);
    FileIO_Load(p_buffer);
    FileIO_Sync();

    VabHdr *header = (VabHdr *)p_buffer;
    vab_size = header->fsize;
    Sint32 headsize = header->ps * SFX_VAB_TONE_BYTES_PER_PROGRAM +
                   SFX_VAB_TONE_TABLE_OFFSET + SFX_VAB_OFFSET_TABLE_SIZE;
    Uint32 waveform_data_size = vab_size - headsize;
    waveform_data_size += SFX_TRANSFER_ALIGNMENT - 1;
    waveform_data_size &= ~(SFX_TRANSFER_ALIGNMENT - 1);

    Sint32 transfer_address = sfxMalloc(waveform_data_size);

    SpuSetTransferStartAddr(transfer_address);
    SpuWrite(p_buffer + headsize, waveform_data_size);
    SpuIsTransferCompleted(SPU_TRANSFER_WAIT);

    Uint16 *p_offset = (Uint16 *)(p_buffer + SFX_VAB_TONE_TABLE_OFFSET +
        header->ps * SFX_VAB_TONE_BYTES_PER_PROGRAM);
    Uint32 address = transfer_address;
    for (Sint32 w = 0; w < SFX_VAB_OFFSET_COUNT; ++w) {
        Sint32 size = *p_offset;
        *p_offset++ = address / SFX_VAB_ADDRESS_UNIT;
        address += size * SFX_VAB_ADDRESS_UNIT;
    }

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
 * @param sound  Global or level-specific sound alias, including option flags.
 * @param vol  Base volume applied to both stereo channels.
 * @param pitch_offset  Signed pitch adjustment added to the table pitch.
 * @return Bit field of allocated SPU voices, or 0 when playback fails.
 */
Uint32 SFX_PlayX(Uint32 sound, Sint16 vol, Sint32 pitch_offset) {
    bool no_reverb;
    Uint16 soundIdx;
    bool level_specific;
    Uint32 *p_array;
    Uint32 vol_mod;
    Uint32 pitch;

    if (sound == SFX_INVALID_SOUND) {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    if (sound == SFX_INVALID_SOUND) {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == SFX_INVALID_SOUND) {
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
    vol_mod = p_array[1] >> 16;
    vol = (vol * vol_mod) >> 12;
    vol = (vol * SFXLEVEL) >> 14;
    pitch = p_array[1] & 0xFFFF;
    return playSFX(no_reverb ? p_array[0] | SFX_NO_REVERB : p_array[0],
                   pitch, vol, vol, pitch_offset, vol_mod);
}

/**
 * Resolve an alias sound, scale stereo volumes, and dispatch to playSFX.
 *
 * @param sound  Global or level-specific sound alias, including option flags.
 * @param vl  Base left-channel volume.
 * @param vr  Base right-channel volume.
 * @param pitch_offset  Signed pitch adjustment added to the table pitch.
 * @return Bit field of allocated SPU voices, or 0 when playback fails.
 */
Uint32 SFX_PlayLR(Uint32 sound, Sint16 vl, Sint16 vr, Sint32 pitch_offset) {
    bool no_reverb;
    Uint16 soundIdx;
    bool level_specific;
    Uint32 *p_array;
    Uint32 vol_mod;
    Uint32 pitch;

    if (sound == SFX_INVALID_SOUND) {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    if (sound == SFX_INVALID_SOUND) {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == SFX_INVALID_SOUND) {
            return 0;
        }
    }

    sound *= SFX_WORDS_PER_SOUND;
    if (level_specific) {
        p_array = &SFXLevelSpecificArray[sound];
    } else {
        p_array = &SFXArray[sound];
    }

    pitch = p_array[1] & 0xFFFF;
    vol_mod = p_array[1] >> 16;
    vl = (vl * vol_mod) >> 12;
    vl = (vl * SFXLEVEL) >> 14;
    vr = (vr * vol_mod) >> 12;
    vr = (vr * SFXLEVEL) >> 14;

    sound = p_array[0];
    if (no_reverb) {
        sound |= SFX_NO_REVERB;
    }

    return playSFX(sound, pitch, vl, vr, pitch_offset,
                   vol_mod);
}

/**
 * Resolve an alias sound from position, apply spatial falloff, and dispatch to playSFX.
 *
 * @param sound  SFX alias; bit 14 requests playback without reverb.
 * @param pos  World position of the sound source.
 * @param pitch_offset  Pitch adjustment passed to the voice allocator.
 * @return Voice bitfield, or zero when the alias cannot be resolved.
 */
Uint32 SFX_PlayPos(Uint32 sound, const CVector & pos, Sint32 pitch_offset) {
    bool no_reverb;
    Uint32 soundIdx;
    bool level_specific;
    Uint32 *p_array;
    Uint32 falloff;
    Uint32 vol;
    Uint32 vol_mod;
    Sint32 vl_normalised;
    Sint32 vl;
    Sint32 vr_normalised;
    Sint32 vr;
    Uint32 pitch;
    Uint32 rv;

    if (sound == SFX_INVALID_SOUND) {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    if (sound == SFX_INVALID_SOUND) {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == SFX_INVALID_SOUND) {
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
    vol_mod = p_array[1] >> 16;
    vl_normalised = (vol & 0xFFF) << 2;
    vl_normalised = (vl_normalised * vol_mod) >> 12;
    vr_normalised = (vol >> 14) & 0x3FFC;
    vr_normalised = (vr_normalised * vol_mod) >> 12;
    vl = (vl_normalised * SFXLEVEL) >> 14;
    vr = (vr_normalised * SFXLEVEL) >> 14;
    if (vol & SFX_REVERSE_PHASE) {
        vl = -vl;
    }

    pitch = p_array[1] & 0xFFFF;
    sound = p_array[0];
    if (no_reverb) {
        sound |= SFX_NO_REVERB;
    }

    rv = playSFX(sound, pitch, vl, vr,
                 pitch_offset, vol_mod);

    {
        Sint32 i;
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
 * @param voice_bf  Bit field selecting the voice whose attributes are queried.
 * @return Current SPU pitch, or 1000 while sound effects are paused.
 */
Uint16 SFX_GetVoicePitch(Uint32 voice_bf) {
    if (SFXPaused) return 1000;
    if (voice_bf) {
        SpuVoiceAttr attr;
        attr.voice = voice_bf;
        SpuGetVoiceAttr(&attr);
        return attr.pitch;
    }
    // No return statement covers a zero mask.
}

/**
 * Writes a new SPU pitch to every voice selected in the bit field.  Does
 * nothing while sound effects are paused or when no voice is selected.
 *
 * @param voice_bf Bit field selecting the voices to update.
 * @param pitch New SPU pitch value for every selected voice.
 */
void SFX_SetVoicePitch(Uint32 voice_bf, Uint16 pitch) {
    if (SFXPaused) return;
    if (voice_bf) {
        for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v) {
            if (voice_bf & SPU_VOICECH(v)) {
                SpuVoiceAttr attr;
                attr.mask = SPU_VOICE_PITCH;
                attr.pitch = pitch;
                SpuNSetVoiceAttr(v, &attr);
            }
        }
    }
}

/**
 * Recomputes the selected voices' stereo volume and optionally adjusts pitch
 * for the listener's change in distance.
 *
 * @param voice_id Bit field selecting the voices to update.
 * @param pos World-space sound position.
 * @param delta_dist Change in listener distance used for the pitch adjustment.
 */
void SFX_ModifyPos(Uint32 voice_id, const CVector & pos, Sint32 delta_dist) {
    if (voice_id == 0) return;

    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v) {
        if (voice_id & SPU_VOICECH(v)) {
            SpuVoiceAttr attr;
            Uint16 rawSpatial = SFXFalloffArray[v];
            Uint32 vol = Utils_CalculateSpatialAttenuation(
                pos, rawSpatial >> 3, rawSpatial);

            Uint32 vol_mod = SFXFalloffArray[v] >> 16;
            Sint32 vl_normalised = vol & 0xFFF;
            vol_mod &= 0x3FFF;
            vl_normalised = (vl_normalised * vol_mod) >> 12;
            if (vl_normalised < -SFX_MAX_VOLUME) vl_normalised = -SFX_MAX_VOLUME;
            if (vl_normalised > SFX_MAX_VOLUME) vl_normalised = SFX_MAX_VOLUME;

            Sint32 vr_normalised = (vol >> 16) & 0xFFF;
            vr_normalised = (vr_normalised * vol_mod) >> 12;

            attr.volume.left = (vl_normalised * SFXLEVEL) >> 14;
            if (vr_normalised < -SFX_MAX_VOLUME) vr_normalised = -SFX_MAX_VOLUME;
            if (vr_normalised > SFX_MAX_VOLUME) vr_normalised = SFX_MAX_VOLUME;

            attr.volume.right = (vr_normalised * SFXLEVEL) >> 14;
            if (vol & SFX_REVERSE_PHASE) {
                attr.volume.left = -attr.volume.left;
            }

            attr.voice = v;
            attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;

            if (delta_dist != 0) {
                attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR |
                            SPU_VOICE_PITCH;
                Sint32 new_pitch = voicePitch[v] - voicePitch[v] * delta_dist / 8192;
                if (voicePitch[v] < new_pitch &&
                    new_pitch - voicePitch[v] > voicePitch[v] + (voicePitch[v] >> 1)) {
                    new_pitch = voicePitch[v] + (voicePitch[v] >> 1);
                }
                attr.pitch = new_pitch;
            }

            SpuNSetVoiceAttr(v, &attr);
        }
    }
}

/**
 * Sets the stereo volume of the selected voices.  The requested levels are
 * capped, scaled by SFXLEVEL, then scaled by each selected voice's volume
 * modifier and clamped before being written.  The per-voice scaling is applied
 * to the running values, so each later voice in the mask also carries the
 * modifiers of the voices before it.
 *
 * @param voice_id  Bit field selecting the voices to update.
 * @param vl  Requested left-channel volume.
 * @param vr  Requested right-channel volume.
 */
void SFX_ModifyVol(Uint32 voice_id, Sint32 vl, Sint32 vr) {
    if (voice_id == 0) return;

    if (vl > SFX_MAX_VOLUME) vl = SFX_MAX_VOLUME;
    if (vr > SFX_MAX_VOLUME) vr = SFX_MAX_VOLUME;

    vl = (vl * SFXLEVEL) >> 14;
    vr = (vr * SFXLEVEL) >> 14;


    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v) {
        if (voice_id & SPU_VOICECH(v)) {
            SpuVoiceAttr attr;
            vl = (vl * voiceVolume[v]) >> 12;
            vr = (vr * voiceVolume[v]) >> 12;
            attr.voice = v;
            attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            if (vl < -SFX_MAX_VOLUME) vl = -SFX_MAX_VOLUME;
            if (vl > SFX_MAX_VOLUME) vl = SFX_MAX_VOLUME;
            if (vr < -SFX_MAX_VOLUME) vr = -SFX_MAX_VOLUME;
            if (vr > SFX_MAX_VOLUME) vr = SFX_MAX_VOLUME;
            attr.volume.left = vl;
            attr.volume.right = vr;
            SpuNSetVoiceAttr(v, &attr);
        }
    }
}

/**
 * Hook for resetting the MIDI pause state saved before a pause; the body is
 * empty.
 */
void SFX_ResetMIDIPausedPriorToPause(void) {
}

/**
 * Clears the sound-effect pause flag.
 */
void SFX_LevelStart(void) {
    SFXPaused = false;
}

/**
 * Pause active SFX voices by saving their pitch and forcing pitch to zero.
 */
void SFX_Pause(void) {
    SpuVoiceAttr attr;

    if (SFXPaused) return;


    SFXPaused = true;
    attr.mask = SPU_VOICE_PITCH;
    attr.pitch = 0;

    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v) {
        SpuGetVoicePitch(v, &pitchPriorToPause[v]);
        SpuNSetVoiceAttr(v, &attr);
    }

    Redbook_XAPause(1);
}

/**
 * Restore saved voice pitches and resume XA after an SFX pause.
 */
void SFX_Unpause(void) {
    SpuVoiceAttr attr;

    if (!SFXPaused) return;


    SFXPaused = false;
    attr.mask = SPU_VOICE_PITCH;

    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v) {
        attr.pitch = pitchPriorToPause[v];
        SpuNSetVoiceAttr(v, &attr);
    }

    Redbook_XAPause(0);
}

/**
 * Stops every voice in turn.
 */
void SFX_StopAll(void) {
    for (Sint32 i = 0; i < SFX_VOICE_COUNT; ++i) {
        SFX_Stop(SPU_VOICECH(i));
    }
}

/**
 * Removes the voices from the no-key-off, loop, voice-on and key-on masks and
 * queues them for key-off.
 *
 * @param voice_id  Bit field selecting the voices to stop.
 */
void SFX_Stop(Uint32 voice_id) {
    nko_flag &= ~voice_id;
    loop_flag &= ~voice_id;
    voiceon_flag &= ~voice_id;
    keyon_queue &= ~voice_id;
    keyoff_queue |= voice_id;
}

/**
 * Silence every voice, release the global VAB and close the SPU library.
 * Nothing in the March demo calls this, so its link removed it, but its use
 * of SpuQuit still sets the order of the SPU library in the executable.
 * Recovered from the May demo, which calls it. The name is inferred.
 */
void SFX_ShutDown(void) {
    SpuSetKey(SPU_OFF, -1);
    if (pSFXVABHeader) {
        SFX_CloseVABFile(SFXVABId, pSFXVABHeader);
        pSFXVABHeader = 0;
    }
    SpuQuit();
}

/**
 * Selects an SPU reverb mode.  Mode 0 switches reverb off for every voice and
 * cancels any pending depth change.  Any other mode turns SPU reverb on and, if
 * that succeeds, enables it for every voice and starts SFX_ReverbDepthSetTimer
 * for 240 enabled vertical blank updates, including those during pauses.
 * If enabling reverb fails, reverb is disabled on all voices and the timer
 * keeps its previous value. Nothing changes if the SPU rejects the mode.
 *
 * @param reverb_type  SPU reverb mode index; 0 turns reverb off.
 */
void SFX_SetReverbType(Uint8 reverb_type) {
    SpuReverbAttr attr;
    attr.mask = SPU_REV_MODE;
    attr.mode = reverb_type;
    Sint32 ret = SpuSetReverbModeParam(&attr);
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
 */
void SFX_ReverbOff(void) {
    SFX_SetReverbType(0);
}

/**
 * Sets the left and right reverb depths, each scaled by 256.
 *
 * @param ld  Left-channel reverb depth.
 * @param rd  Right-channel reverb depth.
 */
void SFX_SetReverbDepth(Uint8 ld, Uint8 rd) {
    SpuReverbAttr attr;
    attr.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    attr.depth.left = ld << 8;
    attr.depth.right = rd << 8;
    SpuSetReverbModeParam(&attr);
}

/**
 * Hook for fading out the MIDI music; the body is empty.
 *
 * @param ticks  Requested fade duration in ticks.
 */
void SFX_MIDIFadeOut(Sint32 ticks) {
}

/**
 * Hook for stopping the MIDI music; the body is empty.
 */
void SFX_MIDIStop(void) {
}

/**
 * Hook for fading in the MIDI music; the body is empty.
 *
 * @param ticks  Requested fade duration in ticks.
 */
void SFX_MIDIFadeIn(Sint32 ticks) {
}

/**
 * Hook for muting MIDI channels; the body is empty.
 *
 * @param mute  Channel-mute mask; unused.
 */
void SFX_MIDIChannelMute(Uint16 mute) {
}

/**
 * Allocates SPU voices for the selected VAB tones and queues them to start.
 *
 * @param sfx  Packed VAB/program/tone selection and playback flags.
 * @param pitch  Base MIDI-style pitch value.
 * @param vl  Left-channel volume.
 * @param vr  Right-channel volume.
 * @param pitch_offset  Signed adjustment applied to the base pitch.
 * @param volMod  Per-sound volume modifier.
 * @return Bit field of the voices used, or 0 when not enough voices were free.
 */
static Uint32 playSFX(Uint32 sfx, Uint8 pitch, Sint16 vl, Sint16 vr, Sint32 pitch_offset, Uint16 volMod) {
    bool looping;
    Uint16 prog;
    Uint16 tones;
    Uint16 voices;
    Sint32 voice_bf;

    looping = (sfx & SFX_LOOPING) != 0;
    prog = (sfx >> 16) & (SFX_VAB_PROGRAM_COUNT - 1);
    tones = sfx;

    if (pitch_offset) {
        pitch += pitch_offset;
    }

    if (tones < 2) {
        voices = 1;
    } else {
        voices = 0;
        for (Sint32 t = 0; t < SFX_VAB_TONES_PER_PROGRAM; t++) {
            if ((tones >> t) & 1) {
                voices++;
            }
        }
    }

    voice_bf = 0;
    for (Sint32 i = 0; i < voices; i++) {
        Sint32 free = allocateVoice();
        if (free == -1) {
            voice_bf = 0;
            break;
        }
        voice_bf |= SPU_VOICECH(free);
    }

    if (voice_bf > 0) {
        Uint32 lzc;
        const char *p_vab_hdr;
        Sint32 tone_start;
        SpuVoiceAttr attr;

        gte_ldlzc(voice_bf);
        p_vab_hdr = (char *)((sfx & SFX_LEVEL_SPECIFIC)
            ? pLevelSpecificSFXVABHeader : pSFXVABHeader);
        gte_stlzc(&lzc);

        lzc = 32 - lzc;
        tone_start = 0;
        attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH |
                    SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 |
                    SPU_VOICE_ADSR_ADSR2;

        for (Sint32 v = 0; v < lzc && tones; v++) {
            // Even if the caller sets SFX_NO_REVERB, the demo queues reverb
            // for this voice. Global reverb settings still apply.
            bool no_reverb = false;
            if (((voice_bf >> v) & 1) == 0) {
                continue;
            }
            for (Sint32 t = tone_start; t < SFX_VAB_TONES_PER_PROGRAM; t++) {
                if (((tones >> t) & 1) == 0) {
                    continue;
                }
                const VagAtr *p_vagatr = (const VagAtr *)(p_vab_hdr + SFX_VAB_TONE_TABLE_OFFSET) +
                    prog * SFX_VAB_TONES_PER_PROGRAM + t;
                tone_start = t + 1;

                if (vl < -SFX_MAX_VOLUME) vl = -SFX_MAX_VOLUME;
                if (vl > SFX_MAX_VOLUME) vl = SFX_MAX_VOLUME;
                if (vr < -SFX_MAX_VOLUME) vr = -SFX_MAX_VOLUME;
                if (vr > SFX_MAX_VOLUME) vr = SFX_MAX_VOLUME;

                voiceVolume[v] = volMod;
                attr.voice = SPU_VOICECH(v);
                attr.volume.left = vl;
                attr.volume.right = vr;

                attr.pitch = SsPitchFromNote(
                    pitch, 0, p_vagatr->center,
                    p_vagatr->shift);
                voicePitch[v] = attr.pitch;

                const Uint16 *p_offset =
                    (const Uint16 *)(p_vab_hdr + SFX_VAB_TONE_TABLE_OFFSET +
                        ((const VabHdr *)p_vab_hdr)->ps *
                            SFX_VAB_TONE_BYTES_PER_PROGRAM);
                attr.addr = p_offset[p_vagatr->vag] * SFX_VAB_ADDRESS_UNIT;
                attr.adsr1 = p_vagatr->adsr1;
                attr.adsr2 = p_vagatr->adsr2;

                SpuNSetVoiceAttr(v, &attr);

                if (no_reverb) {
                    if (reverb_queue & SPU_VOICECH(v)) {
                        reverb_changed = 1;
                        reverb_queue &= ~SPU_VOICECH(v);
                    }
                } else {
                    if ((reverb_queue & SPU_VOICECH(v)) == 0) {
                        reverb_changed = 1;
                        reverb_queue |= SPU_VOICECH(v);
                    }
                }
                if (looping) {
                    loop_flag |= SPU_VOICECH(v);
                }

                voicefree_flag &= ~SPU_VOICECH(v);
                nko_flag |= SPU_VOICECH(v);
                voiceon_flag |= SPU_VOICECH(v);
                keyon_queue |= SPU_VOICECH(v);
                keyoff_queue &= ~SPU_VOICECH(v);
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
 * @return Index of a free voice, or -1 when every voice is occupied.
 */
static Sint32 allocateVoice(void) {
    for (Sint32 i = 0; i < SFX_VOICE_COUNT; ++i) {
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

    for (Sint32 i = 0; i < SFX_VOICE_COUNT; i++) {
        Sint16 env;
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
 * @param p_name  Source asset name whose extension is replaced with `.SFX`.
 * @param array  Receives unpacked three-word sound records.
 * @param aliasArray  Receives the alias associated with each sound record.
 * @param maxEntries  Capacity of the alias table.
 * @param mask  Flag bits ORed into every unpacked sound record.
 */
void SFX_ParseSFXFile(char * p_name, Uint32 * array, Uint16 * aliasArray, Sint32 maxEntries, Sint32 mask) {
    char filename[20];
    Uint8 *p_block;
    Sint32 alias_index;

    for (Sint32 i = 0; ; i++) {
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
    p_block = (Uint8 *)Mem_New(SFX_FILE_BUFFER_SIZE, 0, 1);
    FileIO_Open(filename);
    FileIO_Load(p_block);
    FileIO_Sync();

    alias_index = 0;
    const Uint32 *p_parse = (const Uint32 *)p_block;
    Sint32 i = 0;
    for (;;) {
        Uint32 val = *p_parse++;
        if (val == SFX_FILE_END) break;
        if ((val & 0xFF) == SFX_LOOP_MARKER) {
            array[i] = mask | SFX_LOOPING;
        } else {
            array[i] = mask;
        }
        array[i] |= ((val >> 8) & 0xFF) << 16;
        // Byte two selects a tone (0-15) in the VAB program. Byte three holds pitch.
        Uint32 tone = 1 << ((val >> 16) & 0xFF);
        array[i++] |= tone;
        array[i] = val >> 24;
        Uint32 vol_and_falloff = *p_parse++;
        array[i++] |= vol_and_falloff & 0xFFFF0000;
        array[i++] = vol_and_falloff & 0xFFFF;
        aliasArray[alias_index++] = *p_parse;
        p_parse += 2;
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
 * @param alias  Level-specific alias to resolve.
 * @return Matching table index, or `UINT_MAX` when not found.
 */
static Uint32 translateLevelSpecificAliasToIndex(Uint16 alias) {
    for (Sint32 i = 0; i < SFX_ALIAS_COUNT; ++i) {
        Uint16 e = SFXLevelSpecificAliasArray[i];
        if (e == SFX_ALIAS_END) return SFX_INVALID_SOUND;
        if (alias == e) return i;
    }
    return SFX_INVALID_SOUND;
}

/**
 * Looks up a sound alias in SFXAliasArray, stopping at the first 0xFFFF
 * terminator.
 *
 * @param alias  Global alias to resolve.
 * @return Matching table index, or `UINT_MAX` when not found.
 */
static Uint32 translateGlobalAliasToIndex(Uint16 alias) {
    for (Sint32 i = 0; i < SFX_ALIAS_COUNT; ++i) {
        Uint16 e = SFXAliasArray[i];
        if (e == SFX_ALIAS_END) return SFX_INVALID_SOUND;
        if (alias == e) return i;
    }
    return SFX_INVALID_SOUND;
}

/**
 * Allocate from the first three sound RAM slots. Splitting a free block
 * leaves the unused space in the next slot, which can be the fourth.
 *
 * @param size  Buffer size in bytes.
 * @return Start address of the allocated SPU RAM block, or zero when full.
 */
static Uint32 sfxMalloc(Uint32 size) {
    for (Sint32 i = 0; i < SFX_RAM_SLOT_COUNT - 1; ++i) {
        if (soundRAMSlots[i].occupied || !soundRAMSlots[i].start ||
            soundRAMSlots[i].size < size) {
            continue;
        }
        soundRAMSlots[i].occupied = true;
        if (size < soundRAMSlots[i].size) {
            soundRAMSlots[i + 1].start = soundRAMSlots[i].start + size;
            soundRAMSlots[i + 1].size = soundRAMSlots[i].size - size;
            soundRAMSlots[i].size = size;
        }
        return soundRAMSlots[i].start;
    }
    return 0;
}

/**
 * Mark an allocated range of sound RAM as free and tidy the table.
 * Only SFX_CloseVABFile calls this. Recovered from the May demo.
 *
 * @param start  Address returned by sfxMalloc.
 */
static void sfxFree(Uint32 start) {
    for (Sint32 i = 0; i < SFX_RAM_SLOT_COUNT; ++i) {
        if (soundRAMSlots[i].start == start) {
            soundRAMSlots[i].occupied = false;
            sfxMergeFreeSlots();
            break;
        }
    }
}

/**
 * Move occupied sound RAM records to the front of the table, then join free
 * ranges that touch. Recovered from the May demo. The name is inferred.
 */
static void sfxMergeFreeSlots(void) {
    for (Sint32 i = 0; i < SFX_RAM_SLOT_COUNT - 1; ++i) {
        if (!soundRAMSlots[i].occupied) {
            for (Sint32 j = i + 1; j < SFX_RAM_SLOT_COUNT; ++j) {
                if (soundRAMSlots[j].occupied == true) {
                    soundRAMentry swap = soundRAMSlots[i];
                    soundRAMSlots[i] = soundRAMSlots[j];
                    soundRAMSlots[j] = swap;
                    break;
                }
            }
        }
    }
    for (Sint32 i = 0; i < SFX_RAM_SLOT_COUNT - 1; ++i) {
        if (!soundRAMSlots[i].occupied && soundRAMSlots[i].size) {
            for (Sint32 j = i; j < SFX_RAM_SLOT_COUNT - 1; ++j) {
                for (Sint32 k = j + 1; k < SFX_RAM_SLOT_COUNT; ++k) {
                    if (soundRAMSlots[k].start &&
                        (soundRAMSlots[j].start + soundRAMSlots[j].size ==
                             soundRAMSlots[k].start ||
                         soundRAMSlots[k].start + soundRAMSlots[k].size ==
                             soundRAMSlots[j].start)) {
                        soundRAMSlots[j].size += soundRAMSlots[k].size;
                        soundRAMSlots[k].size = 0;
                        soundRAMSlots[k].start = 0;
                    }
                }
            }
        }
    }
}
