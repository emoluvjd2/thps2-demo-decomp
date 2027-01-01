// Sound effects: the sound banks, the voices that play them, and the reverb.
#ifndef SFX_INC_H
#define SFX_INC_H

#include "TYPES.h"
#include "SOUNDLEVELS.h"

/** The bits of all voices of the sound chip. */
enum { AllVoices = -1 };

struct CVector;

/**
 * Numbers of the sound effects that the code plays by itself. Those of the cars
 * are in CAR.cpp, and trick scripts and trigger files hold more.
 */
enum ESound {
    // No sound.
    SFX_UNKNOWN = -1,

    // The skater. The menus of a paused game use sounds of the board.
    SND_FOOTSLIDE = 2,
    SND_LAND = 5,
    SND_OLLIE = 6,
    SND_WHEELSPIN = 7,
    SND_WIPEOUT1 = 8,
    SND_WIPEOUT2 = 9,
    SND_WIPEOUT3 = 10,
    SND_WALLRIDE2 = 15,
    SND_GRUNT2 = 28,
    SND_WOMAN_GRUNT = 31,
    SND_FOOT1 = 34,
    SND_LANDWOOD2 = 38,
    SND_GAP = 161,
    SND_180A = 174,
    SND_180B = 175,
    SND_BRAKEA = 176,
    SND_BRAKEB = 177,
    SND_WALLIN = 179,
    SND_BONELESS = 180,
    SND_PERFECT = 188,
    SND_SLOPPY = 189,
    SND_BODYSMACK = 231,
    SND_TRUCKSQUEAK = 232,
    SFX_GOBACK = SND_FOOTSLIDE,
    SFX_SELECT = SND_LAND,
    SFX_MENUCHANGEFOCUS = SND_OLLIE,

    // Rolling on each of the terrain types.
    SND_CONCRETE = 0,                 // ConcreteTerrain, type 11 and those without a sound of their own.
    SND_TILEROLL1 = 73,               // TileTerrain.
    SND_ROLL_TERRAIN1_ROSWELL = 171,  // TileTerrain in Roswell.
    SND_WOOD = 1,                     // WoodTerrain.
    SND_DIRT = 33,                    // DirtTerrain.
    SND_ROLLROUGH1 = 56,              // RoughTerrain, and AsphaltTerrain in most levels.
    SND_ASPHALT = 169,                // AsphaltTerrain in San Francisco.
    SND_ROLLGRASS = 61,               // GrassTerrain.
    SND_WATERROLL2 = 72,              // WaterTerrain.
    SND_BRICKROLL1 = 57,              // BrickTerrain.
    SND_ROLL_TERRAIN10 = 71,          // Type 10, which has no name.
    SND_ROLLMETAL2 = 55,              // MetalTerrain.
    SND_ROLL_TERRAIN12_ROSWELL = 143, // MetalTerrain in Roswell.
    SND_GRAVEL2 = 105,                // GravelTerrain.
    SND_ROLLSIDEWALK = 119,           // SidewalkTerrain.

    // Landing on some of the terrain types, and an ollie from one of them.
    SND_LANDWOOD = 200,   // WoodTerrain.
    SND_LANDDIRT = 202,   // DirtTerrain and GrassTerrain.
    SND_LANDMETAL = 203,  // MetalTerrain and type 10.
    SND_OLLIEMETAL = 199, // MetalTerrain.

    // Riding into a wall of one of the terrain types.
    SND_FENCEHIT2 = 53,              // FenceTerrain.
    SND_SMACKMETAL = 40,             // SmackMetalTerrain.
    SND_BUMP_TERRAIN9_ROSWELL = 137, // SmackMetalTerrain in Roswell.

    // Getting on a rail, grinding or sliding, and getting off, by what the rail is made of.
    // One of concrete starts with SND_LAND and ends with SND_OLLIE.
    SND_SLIDEON_METAL = 214,
    SND_GRINDON_METAL = 213,
    SND_GRINDON_WOOD = SND_LANDWOOD,
    SND_SLIDEON_COPING = SND_SLIDEON_METAL,
    SND_GRINDON_COPING = 215,
    SND_SLIDING_CONCRETE = 11,
    SND_GRINDING_CONCRETE = 206,
    SND_SLIDING_METAL = 209,
    SND_GRINDING_METAL = 12,
    SND_SLIDING_WOOD = 211,
    SND_GRINDING_WOOD = 207,
    SND_SLIDING_COPING = 212,
    SND_GRINDING_COPING = 208,
    SND_GRINDOFF_METAL = 16,
    SND_GRINDOFF_WOOD = 198,
    SND_GRINDOFF_COPING = SND_GRINDOFF_METAL,

    // Things in the level, and the goals.
    SND_COLLECT56 = 18,
    SND_COLLECT70 = 19,
    SND_COLLECT79 = 20,
    SND_TIMEOUT = 22,
    SND_GLASS1 = 42,
    SND_SPLASH1 = 43,
    SND_GLASS2 = 58,
    SND_SECRETTAPE = 159,

    // The crowd.
    SND_CROWDAMBIENCE = 44,
    SND_CROWDAPPLAUSE = 46,
    SND_CROWDOW = 47,
    SND_CROWDCHEER = 48,
    SND_CROWDAMAZED = 49,
    SND_CROWDBOO = 50,
    SND_LEVELCHEER = 222,
    SND_LEVELSUCK = 223,

    // Competitions.
    SND_SCREAM3 = 45,
    SND_SCORE4 = 51,
    SND_LEADER5 = 52,
    SND_BUZZER = 160,

    // The menus of the shell.
    SND_MENUCHANGE2 = 144,
    SND_SELECT1 = 145,
    SND_NOSELECT1 = 146,
    SND_GOBACK2 = 147,
    SND_MUSICLOOP1 = 157,
    SND_WHEEL2 = 233,
    SND_MENUCHANGE3 = 234,

    // A letter of a name or of the initials changes.
    SND_COUNTDING = 17,

    // Things that a skater can knock over: when they are hit, and when they come down.
    SND_WOODHORSE3 = 104,
    SND_WOODFALL1 = 102,
    SND_WOODFALL2 = 103,
    SND_CONEBOUNCE1 = 106,
    SND_CONEBOUNCE2 = 107,
    SND_TRASHHIT1 = 60,
    SND_TRASHBOUNC1 = 69,
    SND_CHAIRHIT1 = 82,
    SND_CHAIRBOUNCE1 = 80,
    SND_CHAIRBOUNCE2 = 81,
    /** The first of two. In the first level the cones make them as well. */
    SND_BOXHIT1 = 83
};

/** Vertical blanks after reverb is turned on until its depth is set, and the depth. */
static const Sint32 SFX_REVERB_DELAY_TICKS = 240;
static const Sint32 SFX_REVERB_DELAYED_DEPTH = 32;

/** Vertical blanks left until the depth of the reverb is set. */
extern Uint32 SFX_ReverbDepthSetTimer;

/** Volume that a looping sound of a script baddy starts with. Nothing sets it. */
extern Sint32 SFX_v;

/** Retained VAB header bytes in main memory, excluding SPU waveform data. */
extern Sint32 TotalVabUsage;

/** Initialize the SPU and the sound-RAM allocator. */
void SFX_InitAtStart(void);
/** Load the global VAB and its SFX metadata. */
void SFX_Init(char *filename);
/** Load the sound bank of a level. */
void SFX_SpoolInLevelSFX(const char *p_name);
/** Release the sound bank of the level. */
void SFX_SpoolOutLevelSFX(void);
/** Load a MIDI sequence. The game has none, and this does nothing. */
void SFX_SpoolInMIDI(const char *p_name);
/** Release a MIDI sequence. This does nothing. */
void SFX_SpoolOutMIDI(void);
/** Play a sound effect at equal left/right volume. */
Uint32 SFX_PlayX(Uint32 sound, Sint16 vol, Sint32 pitch_offset);
/** Play a sound effect with a volume for each side. */
Uint32 SFX_PlayLR(Uint32 sound, Sint16 vl, Sint16 vr, Sint32 pitch_offset);
/** Play a sound effect at a place in the world. */
Uint32 SFX_PlayPos(Uint32 sound, const CVector &pos, Sint32 pitch_offset);
/** Return the pitch of a voice. */
Uint16 SFX_GetVoicePitch(Uint32 voice_bf);
/** Set the pitch of voices. */
void SFX_SetVoicePitch(Uint32 voice_bf, Uint16 pitch);
/** Move voices to a place in the world, with a shift of pitch for the change in distance. */
void SFX_ModifyPos(Uint32 voice_id, const CVector &pos, Sint32 delta_dist);
/** Set the volume of voices on each side. */
void SFX_ModifyVol(Uint32 voice_id, Sint32 vl, Sint32 vr);
/** Forget whether the MIDI music was paused before the game was. This does nothing. */
void SFX_ResetMIDIPausedPriorToPause(void);
/** Let sounds play again when a level starts. */
void SFX_LevelStart(void);
/** Hold all sounds and the music while the game is paused. */
void SFX_Pause(void);
/** Let the sounds and the music go on. */
void SFX_Unpause(void);
/** Stop every voice. */
void SFX_StopAll(void);
/** Stop the given voices. */
void SFX_Stop(Uint32 voice_id);
/** Close the sound system. */
void SFX_ShutDown(void);
/** Select a kind of reverb, or 0 for none. */
void SFX_SetReverbType(Uint8 reverb_type);
/** Turn the reverb off. */
void SFX_ReverbOff(void);
/** Set the depth of the reverb on each side. */
void SFX_SetReverbDepth(Uint8 ld, Uint8 rd);
/** Fade the MIDI music out. This does nothing. */
void SFX_MIDIFadeOut(Sint32 ticks);
/** Stop the MIDI music. This does nothing. */
void SFX_MIDIStop(void);
/** Fade the MIDI music in. This does nothing. */
void SFX_MIDIFadeIn(Sint32 ticks);
/** Mute channels of the MIDI music. This does nothing. */
void SFX_MIDIChannelMute(Uint16 mute);
/** Start and stop the voices that were asked for, and find those that have ended. */
void SFX_ProcessingPerFrame(void);

#endif // SFX_INC_H
