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
    SFX_UNKNOWN = -1,

    // The skater. The menus of a paused game use sounds of the board.
    SND_FOOTSLIDE = 2,
    SND_LAND = 5,
    SND_OLLIE = 6,
    SND_WHEELSPIN = 7,
    SND_WIPEOUT2 = 9,
    SND_WIPEOUT3 = 10,
    SND_WALLRIDE2 = 15,
    SND_GRUNT2 = 28,
    SND_GRUNT3 = 29,
    SND_GRUNT4 = 30,
    SND_FOOT1 = 34,
    SND_GAP = 161,
    SND_180A = 174,
    SND_180B = 175,
    SND_BRAKEA = 176,
    SND_BRAKEB = 177,
    SND_WALLIN = 179,
    SND_BONELESS = 180,
    SND_PERFECT = 188,
    SND_SLOPPY = 189,
    SND_TRUCKSQUEAK = 232,

    // Riding on each kind of ground, see M3DFACE.h. SND_CONCRETE is for
    // those that have none of their own.
    SND_CONCRETE = 0,
    SND_TILEROLL1 = 73,
    SND_WOOD = 1,
    SND_DIRT = 33,
    SND_ASPHALT = 169,
    SND_ROLLGRASS = 61,
    SND_WATERROLL2 = 72,
    SND_BRICKROLL1 = 57,
    SND_ROLLMETAL2 = 55,
    SND_ROLLROUGH1 = 56,
    SND_GRAVEL2 = 105,
    SND_ROLLSIDEWALK = 119,

    // Jumping off a terrain, landing on it, and bumping into it.
    SND_OLLIEMETAL = 199,
    SND_LANDWOOD = 200,
    SND_LANDDIRT = 202, // Also for GrassTerrain, TileTerrain and BrickTerrain.
    SND_LANDMETAL = 203,
    SND_FENCEHIT2 = 53,
    SND_SMACKMETAL = 40,
    SND_BUMP_TERRAIN10 = 342,
    SND_BUMP_TERRAIN11 = 343,

    // Getting onto a rail, grinding it and leaving it, by the type of the rail. A trick that makes
    // sparks has sounds of its own.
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

    SFX_GOBACK = SND_FOOTSLIDE,
    SFX_SELECT = SND_LAND,
    SFX_MENUCHANGEFOCUS = SND_OLLIE,

    // Things in the level. The letters of SKATE and the objects of a goal share one.
    SND_COLLECT56 = 18,
    SND_COLLECT79 = 20,
    SND_TIMEOUT = 22,
    SND_MARKUP2 = 24,
    SND_GLASS1 = 42,
    SND_SPLASH1 = 43,
    SND_LEVELPICKUP = 316,
    SND_LEFT_PARK = 379,
    SND_MNUTTER1 = 185,
    SND_MNUTTER2 = 186,
    SND_MNUTTER3 = 187,
    SND_STEAL = 382,

    // Voices that no code plays by number. Only a woman skater's replacements below know them.
    SND_MIMPACT1 = 181,
    SND_MIMPACT4 = 184,
    SND_OTHER_VOICE = 384,

    // What a woman skater says in place of the grunts, of the voices after leaving the park, and of
    // those just above.
    SND_WOMAN_GRUNT = 393,
    SND_WOMAN_VOICE = 394,
    SND_WOMAN_LEFT_PARK_VOICE = 395,
    SND_WOMAN_OTHER_VOICE = 385,

    // The crowd. The second gasp is also the boo.
    SND_CROWDAMBIENCE = 44,
    SND_CROWDAPPLAUSE = 46,
    SND_CROWDOW = 47,
    SND_CROWDCHEER = 48,
    SND_CROWDAMAZED = 49,
    SND_CROWDBOO = 50,
    SND_CROWD_GASP2 = SND_CROWDBOO,
    SND_LEVELCHEER = 222,
    SND_LEVELSUCK = 223,
    SND_CROWDCHEER2 = 285,

    // Competitions, and the rewards at the end of a run.
    SND_SCORE4 = 51,
    SND_LEADER5 = 52,
    SND_BUZZER = 160,
    SND_COMPETITION_INTRO = 344,
    SND_UNLOCKED = 380,
    SND_COUNTING_CASH = 383,
    SND_HORSE_LETTER = SND_SLOPPY,
    SND_HORSE_LOST = 386,
    SND_GOAL_REACHED = SND_PERFECT,

    // The menus of the shell.
    SND_MENUCHANGE2 = 144,
    SND_SELECT1 = 145,
    SND_NOSELECT1 = 146,
    SND_GOBACK2 = 147,
    SND_CHANGELETTER = 287,
    SND_SELECTWHEEL = 151,
    SND_MUSICLOOP1 = 157,
    SND_WHEEL2 = 233,
    SND_MENUCHANGE3 = 234,
    SND_REMOVE = 396,

    // Message boxes, the memory card screens and the on-screen keyboard.
    SND_BOX_BACK = SND_BRAKEA,
    SND_BOX_ACCEPT = SND_BONELESS,
    SND_BOX_REFUSE = SND_SLOPPY,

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
    SND_BOXHIT1 = 83
};

/** Vertical blanks after reverb is turned on until its depth is set, and the depth. */
static const Sint32 SFX_REVERB_DELAY_TICKS = 240;
static const Sint32 SFX_REVERB_DELAYED_DEPTH = 32;

/** Vertical blanks left until the depth of the reverb is set. */
extern Uint32 SFX_ReverbDepthSetTimer;

/** Volume that the sound started last has in its table, in percent. Script baddies keep it for a looping sound. */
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
