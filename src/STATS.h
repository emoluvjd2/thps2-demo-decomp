#ifndef THPS2_PSX_PROTO_STATS_H
#define THPS2_PSX_PROTO_STATS_H

#include "TYPES.h"

/** Table lengths. */
enum {
    HawkBioLineCount = 11,
    MuskaBioLineCount = 17,
    UnavailableBioLineCount = 5,
    SkaterStatsCount = 14,
    SkaterBoardCount = 8,
    SkaterAbilityCount = 12,
    SkaterStyleSlot = 10,  // The skater's style of skating.
    SkaterStanceSlot = 11, // Zero in this Ability slot starts the skater mirrored.
    LevelStatsCount = 10
};

/** Abilities before the style, each with a meter. */
enum { NUMSTATS = SkaterStyleSlot };

/** What the slot for the style holds. The skater selection has icons for these two. */
enum { STYLE_VERT = 0, STYLE_STREET = 1 };

/** What the slot for the stance holds. A regular skater starts mirrored. */
enum { StanceRegular = 0, StanceGoofy = 1 };

/** One board of a skater, and the points it adds to the skills. */
struct SBoard
{
    char *BoardTexture;
    char *BoardName;
    /** Tapes the skater needs before the board is used. */
    char TapesToUnlock;
    Sint32 ollie;
    Sint32 speed;
    Sint32 air;
    Sint32 balance;
    /** Nothing uses this. */
    Sint32 turning;
};

/** The skaters with these numbers have a woman's voice. */
enum {
    COMBO_STEAMER = 0xA000,
    COMBO_SKATER = 0xC000  // No skater has this number.
};

/** Identity, boards and abilities of one skater. */
struct SStats
{
    char *PSXName;
    char *PSXName2;
    char *FrontName;
    Sint32 ComboID;
    /** Numbers of these parts in the skater's model. */
    Uint8 Board;
    Uint8 Wheel1;
    Uint8 Wheel2;
    Uint8 Head;
    /** How far the head is moved up when a cheat makes it big. */
    Sint8 Neck;
    /** The skills that count while skating. Toughness is for the ollie; nothing uses Street. */
    Sint32 Toughness;
    Sint32 Speed;
    Sint32 Air;
    Sint32 Balance;
    Sint32 Street;
    char *Name;
    /** Nothing uses these three. */
    Uint32 BoardChecksum;
    Uint32 WheelChecksum;
    Uint32 TruckChecksum;
    SBoard Boards[SkaterBoardCount];
    /** The skills that the skater selection shows, then the style and the stance. */
    Uint8 Ability[SkaterAbilityCount];
    char *PortraitName;
    char **BioText;
    Sint32 Available;
    Sint32 FrontEndOrientation;
};

/** The movies in SLevel::STR: the one of the level that the demo has, and the one for all others. */
enum {
    MarseillePreview = -27,
    StaticPreview = -28,
};

/** Presentation, goals and rewards of one level. */
struct SLevel
{
    char *pLevelName;
    char *pCityName;
    char *pVab;
    bool isCompetition;
    /** Nothing uses this. */
    bool isLocked;
    char *pTRGName;
    Uint32 GoldScore;
    Uint32 SilverScore;
    Uint32 BronzeScore;
    char *pImageName;
    /** The level's movie, a negative number that counts down from -1, or 0 for none. */
    Sint8 STR;
    Sint32 map_loc[2];
    char *pGoalsImage;
    Sint32 TapesToUnlock;
    Sint32 MedalsToUnlock;
    Sint32 HiScore;
    Sint32 ProScore;
    Sint32 Crowd;
    Sint32 ExtraPolyBuffer[2];
    Sint32 TrickTipMask[2];
    /** Not 0 when a screen in the level shows the movie. */
    Sint32 FMV;
    Sint32 IntroStartPosX;
    Sint32 IntroStartPosY;
    Sint32 IntroStartPosZ;
    Sint16 IntroStartAngX;
    Sint16 IntroStartAngY;
    Sint16 IntroStartAngZ;
};

#include "STATSTABLE.h"

/** Per-level settings defined in STATS.cpp. */
extern SLevel Levels[LevelStatsCount];

#endif // THPS2_PSX_PROTO_STATS_H
