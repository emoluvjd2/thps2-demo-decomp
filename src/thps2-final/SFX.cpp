// SFX.cpp -- Sound effects: VAB loading into SPU sound RAM, alias tables,
// voice allocation, positional volume, pause and reverb control.

#include "SFX.h"

#include "TYPES.h"

#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "CFRICTION.h"

// VabHdr, ProgAtr and VagAtr come from the sound library.
#include <LIBSND.H>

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
#include "MAIN.h"
#include "MECH.h"
#include "STATS.h"
#include "CBRUCE.h"

/** Records of the sound RAM blocks. The last one only takes what a split leaves over. */
static const Sint32 SFX_RAM_SLOTS = 4;
/** Bytes of sound RAM, and the first one behind the area the SPU keeps for itself. */
static const Sint32 SFX_RAM_SIZE = 512 * 1024;
static const Sint32 SFX_RAM_FIRST_ADDRESS = 0x1010;

enum {
    SFX_VOICE_COUNT = 24,
    SFX_INITIAL_CD_VOLUME = 0x7F00,
    SFX_TRANSFER_ALIGNMENT = 64,
    SFX_SOUND_INDEX_MASK = 0x3FFF,
    SFX_NO_REVERB = 0x4000,
    /** The two bits above the number of a sound. The upper one has no use. */
    SFX_SOUND_FLAGS = 0xC000,
    SFX_ALIAS_COUNT = 72,
    SFX_WORDS_PER_SOUND = 3,
    SFX_FILE_BUFFER_SIZE = 2048,
    SFX_LOOP_MARKER = 254,
    SFX_ALIAS_END = 0xFFFF,
    SFX_VAB_PROGRAM_COUNT = 128,
    SFX_VAB_TONES_PER_PROGRAM = 16,
    SFX_VAB_OFFSET_COUNT = 256,
    SFX_VAB_ADDRESS_UNIT = 8, // bytes per SPU address in the offset table
    /** Id of a sound bank while none is loaded, and a voice while none is free. */
    SFX_NO_BANK = -1,
    SFX_NO_VOICE = -1,
    /** Pitch that every voice is said to have while the sounds are paused. */
    SFX_PAUSED_PITCH = 1000,
    /** One of the two volumes that Utils_CalculateSpatialAttenuation packs into a word. */
    SFX_SPATIAL_VOLUME_MASK = 0xFFF
};

/** Flags in the packed playback word, shared by the file loader and playSFX. */
static const Uint32 SFX_LEVEL_SPECIFIC = 1 << 30;
static const Uint32 LOOPING = 1 << 31;

/** The spatial volume word can reverse the phase of the left channel. */
static const Uint32 SFX_REVERSE_PHASE = 1 << 31;

/** End markers for the packed file and the unsigned sound lookup result. */
static const Uint32 SFX_FILE_END = 0xFFFFFFFF;
static const Uint32 SFX_INVALID_SOUND = ~0;

/**
 * Start of a VAB file. It has tones for Header.ps programs. The table of
 * waveform sizes follows them, and the waveforms follow that table.
 */
struct SVabFile
{
    VabHdr Header;
    ProgAtr Programs[SFX_VAB_PROGRAM_COUNT];
    VagAtr Tones[0][SFX_VAB_TONES_PER_PROGRAM];
};

/** Find the size table of a VAB file. Once the file is open it holds addresses. */
static inline Uint16 *WaveformTable(SVabFile *p_vab)
{
    return (Uint16 *)p_vab->Tones[p_vab->Header.ps];
}

/** A contiguous range of SPU sound RAM, measured in bytes. */
struct soundRAMentry
{
    Uint32 start;
    Uint32 size;
    bool occupied;
};

/** Sounds of the whole game and of the level, and their numbers, read from the .SFX files. */
Uint32 SFXArray[SFX_ALIAS_COUNT * SFX_WORDS_PER_SOUND];
Uint16 SFXAliasArray[SFX_ALIAS_COUNT];
Uint32 SFXLevelSpecificArray[SFX_ALIAS_COUNT * SFX_WORDS_PER_SOUND];
Uint16 SFXLevelSpecificAliasArray[SFX_ALIAS_COUNT];

/** Per-voice spatial falloff (low 16 bits) and volume modifier (high 16 bits). */
Uint32 SFXFalloffArray[SFX_VOICE_COUNT];

/** Table for the sound library's own allocator, which the game does not use. It has room for 16 blocks. */
char SoundRamMemoryManagementTable[SPU_MALLOC_RECSIZ * (16 + 1)];

/** Sound RAM each SPU reverb mode takes, from off through pipe. Nothing reads this table. */
static Uint32 reverbWorkspace[SPU_REV_MODE_MAX] = {128, 9920, 8000, 18496, 28640, 44512, 63168, 98368, 98368, 15360};

/**
 * Bytes of the VAB headers, which stay in main memory after the waveforms
 * have gone to the SPU. Init_ResetMemory clears it.
 */
Sint32 TotalVabUsage = 0;

/** Headers and ids of the global sound bank and the level's; the id is SFX_NO_BANK while none is loaded. */
void *pSFXVABHeader = 0;
void *pLevelSpecificSFXVABHeader = 0;
static Sint32 SFXVABId = SFX_NO_BANK;
static Sint32 LevelSpecificSFXVABId = SFX_NO_BANK;

/** Whether the sounds are paused. */
bool SFXPaused = false;

/** Nothing uses this. */
static Uint32 soundRAMOccupied = 0;

/** Voices started since the last vertical blank, which may still be silent. */
long nko_flag = 0;

/** Voices to start at the next vertical blank. */
long keyon_queue = 0;

/** Voices that have reverb. */
unsigned long reverb_queue = SPU_ALLCH;

/** Voices to stop at the next vertical blank. */
long keyoff_queue = 0;

/** Voices that play. */
long voiceon_flag = 0;

/** Voices that were found silent once. Nothing ever takes one out again. */
long exp_flag = 0;

/** Voices with a sound that loops. */
long loop_flag = 0;

/** Voices that a new sound can take. */
long voicefree_flag = SPU_ALLCH;

/** Whether the voices with reverb have changed since the last vertical blank. */
char reverb_changed = 0;

/** Vertical blanks until the reverb gets SFX_REVERB_DELAYED_DEPTH; Utils_VblankProcessing counts it down. */
Uint32 SFX_ReverbDepthSetTimer;

/** Volume that the sound started last has in its table, as a percentage of the loudest. */
Sint32 SFX_v;

/** Nothing uses this. */
Sint32 SFX_Unused;

/** Pitch each voice was started with, and the volume of its sound in the table. */
static Uint16 voicePitch[SFX_VOICE_COUNT];
static Uint16 voiceVolume[SFX_VOICE_COUNT];

/** The blocks of sound RAM. */
static soundRAMentry soundRAMSlots[SFX_RAM_SLOTS];

/** Pitch of each voice when the sounds were paused. */
static Uint16 pitchPriorToPause[SFX_VOICE_COUNT];

/** How much farther a sound must move for SFX_ModifyPos to bring its pitch down to zero. */
enum { PitchDropDistance = 8192 };

static Uint32 playSFX(Uint32 sfx, Uint8 pitch, Sint16 vl, Sint16 vr, Sint32 pitch_offset, Uint16 volMod);
static Sint32 allocateVoice(void);
static Uint32 translateLevelSpecificAliasToIndex(Uint16 alias);
static Uint32 translateGlobalAliasToIndex(Uint16 alias);
static Uint32 sfxMalloc(Uint32 size);
static void sfxFree(Uint32 start);
static void sfxMergeFreeSlots(void);
void SFX_CloseVABFile(Sint32 vab_id, void *p_soundbuffer);
Sint32 SFX_OpenVABFile(char *filename, void **p_soundbuffer);
void SFX_ParseSFXFile(char *p_name, Uint32 *array, Uint16 *aliasArray, Sint32 maxEntries, Sint32 mask);

/**
 * Starts up the sound system: initializes the SPU library, sets up the sound
 * RAM allocator with one free block above the reserved SPU area,
 * and sets the master and CD audio volumes with CD reverb and mixing enabled.
 */
void SFX_InitAtStart(void)
{
    SpuCommonAttr attr;

    SpuInit();

    soundRAMSlots[0].start = SFX_RAM_FIRST_ADDRESS;
    soundRAMSlots[0].size = SFX_RAM_SIZE - SFX_RAM_FIRST_ADDRESS;
    soundRAMSlots[0].occupied = false;

    for (Sint32 i = 1; i < SFX_RAM_SLOTS; ++i)
    {
        soundRAMSlots[i].size = 0;
        soundRAMSlots[i].start = 0;
        soundRAMSlots[i].occupied = false;
    }

    attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR | SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDREV | SPU_COMMON_CDMIX;
    attr.mvol.left = MaxSoundVolume;
    attr.mvol.right = MaxSoundVolume;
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
void SFX_Init(char *filename)
{
    SFX_SetReverbType(SPU_REV_MODE_OFF);
    SFXVABId = SFX_OpenVABFile(filename, &pSFXVABHeader);
    SFX_ParseSFXFile(filename, SFXArray, SFXAliasArray, SFX_ALIAS_COUNT, 0);

    // Goes through the aliases without doing anything with them: a best guess at what
    // is left of a loop over the sounds.
    for (Sint32 i = 0; i < SFX_ALIAS_COUNT; ++i)
    {
    }
}

/**
 * Copies the level name and appends the VAB filename extension before loading
 * the level-specific sound bank and its alias table.
 *
 * @param p_name Level name without an extension.
 */
void SFX_SpoolInLevelSFX(const char *p_name)
{
    char filename[20];

    for (Sint32 i = 0;; i++)
    {
        if (*p_name)
        {
            filename[i] = *p_name++;
        }
        else
        {
            filename[i++] = '.';
            filename[i++] = 'V';
            filename[i++] = 'A';
            filename[i++] = 'B';
            filename[i] = '\0';
            break;
        }
    }

    LevelSpecificSFXVABId = SFX_OpenVABFile(filename, &pLevelSpecificSFXVABHeader);
    SFX_ParseSFXFile(filename, SFXLevelSpecificArray, SFXLevelSpecificAliasArray, SFX_ALIAS_COUNT, SFX_LEVEL_SPECIFIC);
}

/**
 * Release the sound bank of the level, if one is loaded. Init_Cleanup calls
 * this when a level ends.
 */
void SFX_SpoolOutLevelSFX(void)
{
    if (LevelSpecificSFXVABId >= 0)
    {
        SFX_CloseVABFile(LevelSpecificSFXVABId, pLevelSpecificSFXVABHeader);
        LevelSpecificSFXVABId = SFX_NO_BANK;
        pLevelSpecificSFXVABHeader = 0;
    }
}

/**
 * Hook for spooling in a MIDI sequence; the body is empty.
 *
 * @param p_name  MIDI asset name; unused.
 */
void SFX_SpoolInMIDI(const char *p_name)
{
}

/**
 * Hook for releasing the spooled MIDI sequence; the body is empty.
 */
void SFX_SpoolOutMIDI(void)
{
}

/**
 * Free the sound RAM of a sound bank and its header in main memory.
 *
 * @param vab_id         Id returned by SFX_OpenVABFile; unused.
 * @param p_soundbuffer  VAB header kept in main memory.
 */
void SFX_CloseVABFile(Sint32 vab_id, void *p_soundbuffer)
{
    if (p_soundbuffer)
    {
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
Sint32 SFX_OpenVABFile(char *filename, void **p_soundbuffer)
{
    Sint32 vab_size = FileIO_Open(filename);
    SVabFile *p_buffer = (SVabFile *)Mem_New(vab_size + SFX_TRANSFER_ALIGNMENT, BIGHEAP, 1);
    FileIO_Load(p_buffer);
    FileIO_Sync();

    vab_size = p_buffer->Header.fsize;
    Sint32 headsize = p_buffer->Header.ps * sizeof(p_buffer->Tones[0]) + sizeof(SVabFile) + SFX_VAB_OFFSET_COUNT * sizeof(Uint16);
    Uint32 waveform_data_size = vab_size - headsize;
    waveform_data_size += SFX_TRANSFER_ALIGNMENT - 1;
    waveform_data_size &= ~(SFX_TRANSFER_ALIGNMENT - 1);

    Sint32 transfer_address = sfxMalloc(waveform_data_size);

    SpuSetTransferStartAddr(transfer_address);
    SpuWrite((Uint8 *)p_buffer + headsize, waveform_data_size);
    SpuIsTransferCompleted(SPU_TRANSFER_WAIT);

    Uint16 *p_offset = WaveformTable(p_buffer);
    Uint32 address = transfer_address;
    for (Sint32 w = 0; w < SFX_VAB_OFFSET_COUNT; ++w)
    {
        Sint32 size = *p_offset;
        *p_offset++ = address / SFX_VAB_ADDRESS_UNIT;
        address += size * SFX_VAB_ADDRESS_UNIT;
    }

    p_buffer->Header.fsize = transfer_address;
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
 * @param vol  Volume for both sides, SfxUnityGain being the sound's own.
 * @param pitch_offset  Semitones added to the sound's own pitch.
 * @return Bit field of allocated SPU voices, or 0 when playback fails.
 */
Uint32 SFX_PlayX(Uint32 sound, Sint16 vol, Sint32 pitch_offset)
{
    bool no_reverb;
    Uint16 soundIdx;
    bool level_specific;
    Uint32 *p_array;
    Uint32 vol_mod;
    Uint32 pitch;

    // In a two-player game a woman skater has voice sounds of her own.
    if (GNumberOfPlayers == 2 && pVoiceSkater != 0 && (Stats[pVoiceSkater->mSkaterType].Flags & SKATER_WOMAN))
    {
        if (sound == SND_GRUNT3 || sound == SND_GRUNT4) return 0;
        if (sound == SND_GRUNT2) sound = SND_WOMAN_GRUNT;
        if (sound >= SND_MIMPACT1 && sound <= SND_MIMPACT4) sound = SND_WOMAN_VOICE;
        if (sound >= SND_MNUTTER1 && sound <= SND_MNUTTER3) sound = SND_WOMAN_LEFT_PARK_VOICE;
        if (sound == SND_OTHER_VOICE) sound = SND_WOMAN_OTHER_VOICE;
    }

    Uint32 alias = sound;
    if (alias == SFX_INVALID_SOUND)
    {
        return 0;
    }

    no_reverb = (alias & SFX_NO_REVERB) != 0;
    alias &= ~SFX_SOUND_FLAGS;
    soundIdx = alias;
    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    if (sound == SFX_INVALID_SOUND)
    {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == SFX_INVALID_SOUND)
        {
            return 0;
        }
    }

    sound *= SFX_WORDS_PER_SOUND;
    if (level_specific)
    {
        p_array = &SFXLevelSpecificArray[sound];
    }
    else
    {
        p_array = &SFXArray[sound];
    }

    if ((p_array[0] & LOOPING) == 0)
    {
        Video_SFXPlay(alias, vol, pitch_offset);
    }
    vol_mod = p_array[1] >> 16;
    SFX_v = vol_mod * 25 >> 10;
    vol = (vol * vol_mod) >> FRACBITS;
    vol = (vol * SFXLEVEL) >> SfxGainBits;
    pitch = p_array[1] & 0xFFFF;
    return playSFX(no_reverb ? p_array[0] | SFX_NO_REVERB : p_array[0], pitch, vol, vol, pitch_offset, vol_mod);
}

/**
 * Resolve an alias sound, scale stereo volumes, and dispatch to playSFX.
 *
 * @param sound  Global or level-specific sound alias, including option flags.
 * @param vl  Volume for the left side, SfxUnityGain being the sound's own.
 * @param vr  Volume for the right side.
 * @param pitch_offset  Semitones added to the sound's own pitch.
 * @return Bit field of allocated SPU voices, or 0 when playback fails.
 */
Uint32 SFX_PlayLR(Uint32 sound, Sint16 vl, Sint16 vr, Sint32 pitch_offset)
{
    bool no_reverb;
    Uint16 soundIdx;
    bool level_specific;
    Uint32 *p_array;
    Uint32 vol_mod;
    Uint32 pitch;

    if (sound == SFX_INVALID_SOUND)
    {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    if (sound == SFX_INVALID_SOUND)
    {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == SFX_INVALID_SOUND)
        {
            return 0;
        }
    }

    sound *= SFX_WORDS_PER_SOUND;
    if (level_specific)
    {
        p_array = &SFXLevelSpecificArray[sound];
    }
    else
    {
        p_array = &SFXArray[sound];
    }

    pitch = p_array[1] & 0xFFFF;
    vol_mod = p_array[1] >> 16;
    SFX_v = vol_mod * 25 >> 10;
    vl = (vl * vol_mod) >> FRACBITS;
    vl = (vl * SFXLEVEL) >> SfxGainBits;
    vr = (vr * vol_mod) >> FRACBITS;
    vr = (vr * SFXLEVEL) >> SfxGainBits;

    return playSFX(no_reverb ? p_array[0] | SFX_NO_REVERB : p_array[0], pitch, vl, vr, pitch_offset, vol_mod);
}

/**
 * Resolve an alias sound from position, apply spatial falloff, and dispatch to playSFX.
 *
 * @param sound  Global or level-specific sound alias, including option flags.
 * @param pos  World position of the sound source.
 * @param pitch_offset  Semitones added to the sound's own pitch.
 * @return Bit field of allocated SPU voices, or 0 when playback fails.
 */
Uint32 SFX_PlayPos(Uint32 sound, const CVector &pos, Sint32 pitch_offset)
{
    bool no_reverb;
    Uint16 soundIdx;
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

    if (sound == SFX_INVALID_SOUND)
    {
        return 0;
    }

    no_reverb = (sound & SFX_NO_REVERB) != 0;
    soundIdx = sound & SFX_SOUND_INDEX_MASK;

    sound = translateGlobalAliasToIndex(soundIdx);
    level_specific = false;
    if (sound == SFX_INVALID_SOUND)
    {
        level_specific = true;
        sound = translateLevelSpecificAliasToIndex(soundIdx);
        if (sound == SFX_INVALID_SOUND)
        {
            return 0;
        }
    }
    sound *= SFX_WORDS_PER_SOUND;
    if (level_specific)
    {
        p_array = &SFXLevelSpecificArray[sound];
    }
    else
    {
        p_array = &SFXArray[sound];
    }

    falloff = p_array[2];
    vol = Utils_CalculateSpatialAttenuation(pos, falloff >> 3, falloff);
    vol_mod = p_array[1] >> 16;
    // The left volume is in the low half of the word, the right one in the high half.
    vl_normalised = (vol & SFX_SPATIAL_VOLUME_MASK) << 2;
    vl_normalised = (vl_normalised * vol_mod) >> FRACBITS;
    vr_normalised = ((vol >> 16) & SFX_SPATIAL_VOLUME_MASK) << 2;
    vr_normalised = (vr_normalised * vol_mod) >> FRACBITS;
    vl = (vl_normalised * SFXLEVEL) >> SfxGainBits;
    vr = (vr_normalised * SFXLEVEL) >> SfxGainBits;
    if (vol & SFX_REVERSE_PHASE)
    {
        vl = -vl;
    }

    SFX_v = vol_mod * 25 >> 10;
    pitch = p_array[1] & 0xFFFF;
    rv = playSFX(no_reverb ? p_array[0] | SFX_NO_REVERB : p_array[0], pitch, vl, vr, pitch_offset, vol_mod);

    // SFX_ModifyPos needs the falloff and the volume of the voice again.
    for (Sint32 i = 0; i < SFX_VOICE_COUNT; i++)
    {
        if (rv & SPU_VOICECH(i))
        {
            SFXFalloffArray[i] = falloff | (vol_mod << 16);
            break;
        }
    }

    return rv;
}

/**
 * Reads the current SPU pitch of the voice selected by a voice bit field.
 *
 * @param voice_bf  Bit field selecting the voice whose attributes are queried.
 * @return Current SPU pitch, or SFX_PAUSED_PITCH while sound effects are paused. Without a
 *         voice nothing is returned.
 */
Uint16 SFX_GetVoicePitch(Uint32 voice_bf)
{
    if (SFXPaused) return SFX_PAUSED_PITCH;
    if (voice_bf)
    {
        SpuVoiceAttr attr;
        attr.voice = voice_bf;
        SpuGetVoiceAttr(&attr);
        return attr.pitch;
    }
}

/**
 * Writes a new SPU pitch to every voice selected in the bit field.  Does
 * nothing while sound effects are paused or when no voice is selected.
 *
 * @param voice_bf Bit field selecting the voices to update.
 * @param pitch New SPU pitch value for every selected voice.
 */
void SFX_SetVoicePitch(Uint32 voice_bf, Uint16 pitch)
{
    if (SFXPaused) return;
    if (voice_bf)
    {
        for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v)
        {
            if (voice_bf & SPU_VOICECH(v))
            {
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
 * for the listener's change in distance. The same place gives a quarter of the
 * volume that SFX_PlayPos starts with.
 *
 * @param voice_id Bit field selecting the voices to update.
 * @param pos World-space sound position.
 * @param delta_dist Change in listener distance; PitchDropDistance farther
 *                   makes the pitch zero. Every caller gives 0.
 */
void SFX_ModifyPos(Uint32 voice_id, const CVector &pos, Sint32 delta_dist)
{
    if (voice_id == 0) return;

    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v)
    {
        if (voice_id & SPU_VOICECH(v))
        {
            SpuVoiceAttr attr;
            Uint16 falloff = SFXFalloffArray[v];
            Uint32 vol = Utils_CalculateSpatialAttenuation(pos, falloff >> 3, falloff);

            Uint32 vol_mod = SFXFalloffArray[v] >> 16;
            Sint32 vl_normalised = vol & SFX_SPATIAL_VOLUME_MASK;
            vol_mod &= MaxSoundVolume;
            vl_normalised = (vl_normalised * vol_mod) >> FRACBITS;
            if (vl_normalised < -MaxSoundVolume) vl_normalised = -MaxSoundVolume;
            if (vl_normalised > MaxSoundVolume) vl_normalised = MaxSoundVolume;

            Sint32 vr_normalised = (vol >> 16) & SFX_SPATIAL_VOLUME_MASK;
            vr_normalised = (vr_normalised * vol_mod) >> FRACBITS;

            attr.volume.left = (vl_normalised * SFXLEVEL) >> SfxGainBits;
            if (vr_normalised < -MaxSoundVolume) vr_normalised = -MaxSoundVolume;
            if (vr_normalised > MaxSoundVolume) vr_normalised = MaxSoundVolume;

            attr.volume.right = (vr_normalised * SFXLEVEL) >> SfxGainBits;
            if (vol & SFX_REVERSE_PHASE)
            {
                attr.volume.left = -attr.volume.left;
            }

            attr.voice = v;
            attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;

            if (delta_dist != 0)
            {
                attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH;
                Sint32 new_pitch = voicePitch[v] - voicePitch[v] * delta_dist / PitchDropDistance;
                // The pitch is meant to rise by a half at most, but a mistake of the original
                // tests for a rise of more than one and a half times the pitch.
                if (voicePitch[v] < new_pitch && new_pitch - voicePitch[v] > voicePitch[v] + (voicePitch[v] >> 1))
                {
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
 * to the running values, a mistake of the original: each later voice in the
 * mask also carries the modifiers of the voices before it.
 *
 * @param voice_id  Bit field selecting the voices to update.
 * @param vl  Requested left-channel volume.
 * @param vr  Requested right-channel volume.
 */
void SFX_ModifyVol(Uint32 voice_id, Sint32 vl, Sint32 vr)
{
    if (voice_id == 0) return;

    if (vl > MaxSoundVolume) vl = MaxSoundVolume;
    if (vr > MaxSoundVolume) vr = MaxSoundVolume;

    vl = (vl * SFXLEVEL) >> SfxGainBits;
    vr = (vr * SFXLEVEL) >> SfxGainBits;

    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v)
    {
        if (voice_id & SPU_VOICECH(v))
        {
            SpuVoiceAttr attr;
            vl = (vl * voiceVolume[v]) >> FRACBITS;
            vr = (vr * voiceVolume[v]) >> FRACBITS;
            attr.voice = v;
            attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            if (vl < -MaxSoundVolume) vl = -MaxSoundVolume;
            if (vl > MaxSoundVolume) vl = MaxSoundVolume;
            if (vr < -MaxSoundVolume) vr = -MaxSoundVolume;
            if (vr > MaxSoundVolume) vr = MaxSoundVolume;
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
void SFX_ResetMIDIPausedPriorToPause(void)
{
}

/**
 * Clears the sound-effect pause flag.
 */
void SFX_LevelStart(void)
{
    SFXPaused = false;
}

/**
 * Pause the sounds by saving the pitch of every voice and setting it to zero,
 * and pause the XA stream.
 */
void SFX_Pause(void)
{
    SpuVoiceAttr attr;

    if (SFXPaused) return;

    SFXPaused = true;
    attr.mask = SPU_VOICE_PITCH;
    attr.pitch = 0;

    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v)
    {
        SpuGetVoicePitch(v, &pitchPriorToPause[v]);
        SpuNSetVoiceAttr(v, &attr);
    }

    Redbook_XAPause(1);
}

/**
 * Restore saved voice pitches and resume XA after an SFX pause.
 */
void SFX_Unpause(void)
{
    SpuVoiceAttr attr;

    if (!SFXPaused) return;

    SFXPaused = false;
    attr.mask = SPU_VOICE_PITCH;

    for (Sint32 v = 0; v < SFX_VOICE_COUNT; ++v)
    {
        attr.pitch = pitchPriorToPause[v];
        SpuNSetVoiceAttr(v, &attr);
    }

    Redbook_XAPause(0);
}

/**
 * Stops every voice in turn.
 */
void SFX_StopAll(void)
{
    for (Sint32 i = 0; i < SFX_VOICE_COUNT; ++i)
    {
        SFX_Stop(SPU_VOICECH(i));
    }
}

/**
 * Removes the voices from the no-key-off, loop, voice-on and key-on masks and
 * queues them for key-off.
 *
 * @param voice_id  Bit field selecting the voices to stop.
 */
void SFX_Stop(Uint32 voice_id)
{
    nko_flag &= ~voice_id;
    loop_flag &= ~voice_id;
    voiceon_flag &= ~voice_id;
    keyon_queue &= ~voice_id;
    keyoff_queue |= voice_id;
}

/**
 * Silence every voice, release the global sound bank and close the SPU
 * library. Init_Cleanup calls this when a level ends.
 */
void SFX_ShutDown(void)
{
    SpuSetKey(SPU_OFF, AllVoices);
    if (pSFXVABHeader)
    {
        SFX_CloseVABFile(SFXVABId, pSFXVABHeader);
        pSFXVABHeader = 0;
    }
    SpuQuit();
}

/**
 * Selects an SPU reverb mode.  Mode 0 switches reverb off for every voice and
 * cancels any pending depth change.  Any other mode turns SPU reverb on and, if
 * that succeeds, enables it for every voice and has its depth set after
 * SFX_REVERB_DELAY_TICKS vertical blanks. If enabling reverb fails, reverb is
 * disabled on all voices and the timer keeps its previous value. Nothing changes
 * if the SPU rejects the mode.
 *
 * @param reverb_type  SPU reverb mode index; 0 turns reverb off.
 */
void SFX_SetReverbType(Uint8 reverb_type)
{
    SpuReverbAttr attr;
    attr.mask = SPU_REV_MODE;
    attr.mode = reverb_type;
    if (SpuSetReverbModeParam(&attr) == SPU_ERROR) return;

    if (reverb_type == SPU_REV_MODE_OFF)
    {
        SFX_ReverbDepthSetTimer = 0;
        SpuSetReverbVoice(SPU_OFF, SPU_ALLCH);
    }
    else
    {
        if (SpuSetReverb(SPU_ON))
        {
            SFX_ReverbDepthSetTimer = SFX_REVERB_DELAY_TICKS;
            SpuSetReverbVoice(SPU_ON, SPU_ALLCH);
        }
        else
        {
            SpuSetReverbVoice(SPU_OFF, SPU_ALLCH);
        }
    }
}

/** Turns the reverb off by choosing reverb type zero. */
void SFX_ReverbOff(void)
{
    SFX_SetReverbType(SPU_REV_MODE_OFF);
}

/**
 * Sets the left and right reverb depths, each scaled by 256.
 *
 * @param ld  Left-channel reverb depth.
 * @param rd  Right-channel reverb depth.
 */
void SFX_SetReverbDepth(Uint8 ld, Uint8 rd)
{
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
void SFX_MIDIFadeOut(Sint32 ticks)
{
}

/**
 * Hook for stopping the MIDI music; the body is empty.
 */
void SFX_MIDIStop(void)
{
}

/**
 * Hook for fading in the MIDI music; the body is empty.
 *
 * @param ticks  Requested fade duration in ticks.
 */
void SFX_MIDIFadeIn(Sint32 ticks)
{
}

/**
 * Hook for muting MIDI channels; the body is empty.
 *
 * @param mute  Channel-mute mask; unused.
 */
void SFX_MIDIChannelMute(Uint16 mute)
{
}

/**
 * Allocates SPU voices for the selected VAB tones and queues them to start.
 * Every sound of the game has one tone. One of several would get a single
 * voice, because allocateVoice does not take the voice it finds.
 *
 * @param sfx  Packed VAB/program/tone selection and playback flags.
 * @param pitch  Pitch as a MIDI note.
 * @param vl  Left-channel volume.
 * @param vr  Right-channel volume.
 * @param pitch_offset  Semitones added to the pitch.
 * @param volMod  Per-sound volume modifier.
 * @return Bit field of the voices used, or 0 when no voice was free.
 */
static Uint32 playSFX(Uint32 sfx, Uint8 pitch, Sint16 vl, Sint16 vr, Sint32 pitch_offset, Uint16 volMod)
{
    bool looping;
    Uint16 prog;
    Uint16 tones;
    Uint16 voices;
    Sint32 voice_bf;

    looping = (sfx & LOOPING) != 0;
    prog = (sfx >> 16) & (SFX_VAB_PROGRAM_COUNT - 1);
    tones = sfx;

    if (pitch_offset)
    {
        pitch += pitch_offset;
    }

    if (tones < 2)
    {
        voices = 1;
    }
    else
    {
        voices = 0;
        for (Sint32 t = 0; t < SFX_VAB_TONES_PER_PROGRAM; t++)
        {
            if ((tones >> t) & 1)
            {
                voices++;
            }
        }
    }

    voice_bf = 0;
    for (Sint32 i = 0; i < voices; i++)
    {
        Sint32 free = allocateVoice();
        if (free == SFX_NO_VOICE)
        {
            voice_bf = 0;
            break;
        }
        voice_bf |= SPU_VOICECH(free);
    }

    if (voice_bf > 0)
    {
        Uint32 lzc;
        SVabFile *p_vab_hdr;
        Sint32 tone_start;
        SpuVoiceAttr attr;

        gte_ldlzc(voice_bf);
        p_vab_hdr = (SVabFile *)(sfx & SFX_LEVEL_SPECIFIC ? pLevelSpecificSFXVABHeader : pSFXVABHeader);
        gte_stlzc(&lzc);

        // The number of the highest voice, plus one.
        lzc = 32 - lzc;
        tone_start = 0;
        attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;

        for (Sint32 v = 0; v < lzc && tones; v++)
        {
            // Always false: SFX_NO_REVERB in sfx has no effect on the voice.
            bool no_reverb = false;
            if (((voice_bf >> v) & 1) == 0)
            {
                continue;
            }
            for (Sint32 t = tone_start; t < SFX_VAB_TONES_PER_PROGRAM; t++)
            {
                if (((tones >> t) & 1) == 0)
                {
                    continue;
                }
                VagAtr *p_vagatr = &p_vab_hdr->Tones[prog][t];
                tone_start = t + 1;

                if (vl < -MaxSoundVolume) vl = -MaxSoundVolume;
                if (vl > MaxSoundVolume) vl = MaxSoundVolume;
                if (vr < -MaxSoundVolume) vr = -MaxSoundVolume;
                if (vr > MaxSoundVolume) vr = MaxSoundVolume;

                voiceVolume[v] = volMod;
                attr.voice = SPU_VOICECH(v);
                attr.volume.left = vl;
                attr.volume.right = vr;

                attr.pitch = SsPitchFromNote(pitch, 0, p_vagatr->center, p_vagatr->shift);
                voicePitch[v] = attr.pitch;

                Uint16 *p_offset = WaveformTable(p_vab_hdr);
                attr.addr = p_offset[p_vagatr->vag] * SFX_VAB_ADDRESS_UNIT;
                attr.adsr1 = p_vagatr->adsr1;
                attr.adsr2 = p_vagatr->adsr2;

                SpuNSetVoiceAttr(v, &attr);

                if (no_reverb)
                {
                    if (reverb_queue & SPU_VOICECH(v))
                    {
                        reverb_changed = 1;
                        reverb_queue &= ~SPU_VOICECH(v);
                    }
                }
                else
                {
                    if ((reverb_queue & SPU_VOICECH(v)) == 0)
                    {
                        reverb_changed = 1;
                        reverb_queue |= SPU_VOICECH(v);
                    }
                }
                if (looping)
                {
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
 * @return Index of a free voice, or SFX_NO_VOICE when every voice is occupied.
 */
static Sint32 allocateVoice(void)
{
    for (Sint32 i = 0; i < SFX_VOICE_COUNT; ++i)
    {
        if (voicefree_flag & (1 << i))
        {
            return i;
        }
    }

    return SFX_NO_VOICE;
}

/**
 * Apply queued key and reverb changes and update the free voice mask.
 * Skip looping voices and those started since the previous vertical blank.
 * A silent active voice sets its exp_flag bit on one scan and loses its
 * voiceon_flag bit on the next. A later scan can then free it. As exp_flag is
 * never cleared, a voice that is used again skips the first step.
 */
void SFX_ProcessingPerFrame(void)
{
    voicefree_flag = 0;

    // Process keyon_queue
    if (keyon_queue)
    {
        SpuSetKey(SPU_ON, keyon_queue);
        keyon_queue = 0;
    }

    // Process keyoff_queue
    if (keyoff_queue)
    {
        SpuSetKey(SPU_OFF, keyoff_queue);
        keyoff_queue = 0;
    }

    // Process reverb_changed
    if (reverb_changed)
    {
        SpuSetReverbVoice(SPU_BIT, reverb_queue);
        reverb_changed = 0;
    }

    for (Sint32 i = 0; i < SFX_VOICE_COUNT; i++)
    {
        Sint16 env;
        if ((nko_flag & (1 << i)) || (loop_flag & (1 << i))) continue;

        SpuGetVoiceEnvelope(i, &env);
        if (voiceon_flag & (1 << i))
        {
            if (env != 0) continue;

            if (exp_flag & (1 << i))
                voiceon_flag &= ~(1 << i);
            else
                exp_flag |= (1 << i);
        }
        else if (env == 0)
        {
            voicefree_flag |= (1 << i);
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
void SFX_ParseSFXFile(char *p_name, Uint32 *array, Uint16 *aliasArray, Sint32 maxEntries, Sint32 mask)
{
    char filename[20];
    for (Sint32 i = 0;; i++)
    {
        if (*p_name)
        {
            filename[i] = *p_name++;
        }
        else
        {
            i -= 3;
            filename[i++] = 'S';
            filename[i++] = 'F';
            filename[i++] = 'X';
            filename[i] = '\0';
            break;
        }
    }

    // Load the .SFX table into a temporary 2 KB block.
    Uint8 *p_block = (Uint8 *)Mem_New(SFX_FILE_BUFFER_SIZE, SMALLHEAP, 1);
    FileIO_Open(filename);
    FileIO_Load(p_block);
    FileIO_Sync();

    Sint32 alias_index = 0;
    Sint32 i = 0;
    for (Uint32 *p_parse = (Uint32 *)p_block;;)
    {
        Uint32 val = *p_parse++;
        if (val == SFX_FILE_END) break;

        // The low byte tells whether the sound loops, the next is its program in the VAB.
        if ((val & 0xFF) == SFX_LOOP_MARKER)
        {
            array[i] = mask | LOOPING;
        }
        else
        {
            array[i] = mask;
        }
        array[i] |= ((val >> 8) & 0xFF) << 16;
        // Then come the tone in the program, from 0 to 15, and the pitch.
        Uint32 tone = 1 << ((val >> 16) & 0xFF);
        array[i] |= tone;
        i++;
        array[i] = val >> 24;

        // The volume goes above the pitch, and the falloff is the third word.
        Uint32 vol_and_falloff = *p_parse++;
        array[i] |= vol_and_falloff & 0xFFFF0000;
        i++;
        array[i] = vol_and_falloff & 0xFFFF;
        i++;

        // The number of the sound comes last, before a word without a use.
        aliasArray[alias_index] = *p_parse;
        alias_index++;
        p_parse += 2;
    }

    if (alias_index < maxEntries)
    {
        aliasArray[alias_index] = SFX_ALIAS_END;
    }
    Mem_Delete(p_block);
}

/**
 * Look up a sound of the level's own in SFXLevelSpecificAliasArray, up to the
 * end marker.
 *
 * @param alias  Number the game uses for the sound.
 * @return Matching table index, or SFX_INVALID_SOUND when not found.
 */
static Uint32 translateLevelSpecificAliasToIndex(Uint16 alias)
{
    for (Sint32 i = 0; i < SFX_ALIAS_COUNT; ++i)
    {
        Uint16 e = SFXLevelSpecificAliasArray[i];
        if (e == SFX_ALIAS_END) return SFX_INVALID_SOUND;
        if (alias == e) return i;
    }
    return SFX_INVALID_SOUND;
}

/**
 * Look up a sound of the global bank in SFXAliasArray, up to the end marker.
 *
 * @param alias  Number the game uses for the sound.
 * @return Matching table index, or SFX_INVALID_SOUND when not found.
 */
static Uint32 translateGlobalAliasToIndex(Uint16 alias)
{
    for (Sint32 i = 0; i < SFX_ALIAS_COUNT; ++i)
    {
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
static Uint32 sfxMalloc(Uint32 size)
{
    for (Sint32 i = 0; i < SFX_RAM_SLOTS - 1; ++i)
    {
        if (soundRAMSlots[i].occupied || !soundRAMSlots[i].start || soundRAMSlots[i].size < size)
        {
            continue;
        }
        soundRAMSlots[i].occupied = true;
        if (size < soundRAMSlots[i].size)
        {
            soundRAMSlots[i + 1].start = soundRAMSlots[i].start + size;
            soundRAMSlots[i + 1].size = soundRAMSlots[i].size - size;
            soundRAMSlots[i].size = size;
        }
        return soundRAMSlots[i].start;
    }
    return 0;
}

/**
 * Mark an allocated block of sound RAM as free and tidy the table.
 *
 * @param start  Address returned by sfxMalloc.
 */
static void sfxFree(Uint32 start)
{
    for (Sint32 i = 0; i < SFX_RAM_SLOTS; ++i)
    {
        if (soundRAMSlots[i].start == start)
        {
            soundRAMSlots[i].occupied = false;
            sfxMergeFreeSlots();
            break;
        }
    }
}

/**
 * Move the records of occupied sound RAM to the front of the table, then join
 * free blocks that touch.
 */
static void sfxMergeFreeSlots(void)
{
    for (Sint32 i = 0; i < SFX_RAM_SLOTS - 1; ++i)
    {
        if (!soundRAMSlots[i].occupied)
        {
            for (Sint32 j = i + 1; j < SFX_RAM_SLOTS; ++j)
            {
                if (soundRAMSlots[j].occupied == true)
                {
                    soundRAMentry swap = soundRAMSlots[i];
                    soundRAMSlots[i] = soundRAMSlots[j];
                    soundRAMSlots[j] = swap;
                    break;
                }
            }
        }
    }
    for (Sint32 i = 0; i < SFX_RAM_SLOTS - 1; ++i)
    {
        if (!soundRAMSlots[i].occupied && soundRAMSlots[i].size)
        {
            for (Sint32 j = i; j < SFX_RAM_SLOTS - 1; ++j)
            {
                for (Sint32 k = j + 1; k < SFX_RAM_SLOTS; ++k)
                {
                    if (soundRAMSlots[k].start &&
                        (soundRAMSlots[j].start + soundRAMSlots[j].size == soundRAMSlots[k].start || soundRAMSlots[k].start + soundRAMSlots[k].size == soundRAMSlots[j].start))
                    {
                        // The start of a block in front is not taken over, a mistake of the original.
                        soundRAMSlots[j].size += soundRAMSlots[k].size;
                        soundRAMSlots[k].size = 0;
                        soundRAMSlots[k].start = 0;
                    }
                }
            }
        }
    }
}
