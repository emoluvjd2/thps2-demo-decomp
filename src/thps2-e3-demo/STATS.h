// STATS.H -- The skaters with their boards and abilities, and the levels with their goals.
#ifndef STATS_INC_H
#define STATS_INC_H

#include "TYPES.h"

/** Table lengths. */
enum {
    SkaterStatsCount = 14,
    SkaterBoardCount = 8,
    CustomBoardCount = 12,
    SkaterCostumeCount = 2,
    SkaterAbilityCount = 12,
    SkaterStyleSlot = 10,  // The skater's style of skating.
    SkaterStanceSlot = 11, // The skater's stance. A regular one starts mirrored.
    LevelStatsCount = 10,
    NUMLEVELGOALS = 10,
    NUMSTATS = 10 // Abilities before the style, which the player can raise.
};

/** A skater's abilities, in the order of SStats::Ability. */
enum EStat { STATS_AIR, STATS_HANGTIME, STATS_OLLIE, STATS_SPEED, STATS_SPIN, STATS_LANDING, STATS_SWITCH, STATS_RAILBALANCE, STATS_LIPBALANCE, STATS_MANUALS };

/** Pounds of an ordinary skater of 100 percent. The weight grows with the square of the percent. */
enum { NormalPounds = 180, FullBuildSquared = 100 * 100 };

/** Styles of skating, for SkaterStyleSlot and for the skaters made by the player. */
enum ESkatingStyle { STYLE_VERT = 0, STYLE_STREET = 1, STYLE_ALLAROUND = 2, NUM_STYLES };

/** Stances, for SkaterStanceSlot and for the skaters made by the player. */
enum { StanceRegular = 0, StanceGoofy = 1 };

/** The skater built by a player, after the thirteen others. */
enum { SKATER_CUSTOM = 13 };

/** Most points a skill can have. */
enum { MaxSkillPoints = 10 };

/** One board of a skater, and the points it adds to the skills. */
struct SBoard
{
    char *BoardTexture;
    char *BoardName;
    /** Best guess: tapes once needed for the board. Nothing reads this; the shop has prices of its own. */
    char TapesToUnlock;
    Sint32 ollie;
    Sint32 speed;
    Sint32 air;
    /** Nothing uses this: no row of the equipment screen shows it. */
    Sint32 balance;
    /** Never shown: the row for turning on the equipment screen shows the setting of the trucks. */
    Sint32 turning;
};

/** Return a board from the set of a skater; that of a built skater goes on with the extra boards. */
SBoard *GetBoardInfoPointer(Sint32 set, Sint32 deck);

/** The model of one costume, and its smaller form for two players. */
struct SCostume
{
    char *PSXName;
    char *PSXName2;
};

/** The skaters with these numbers have a woman's voice. */
enum {
    COMBO_STEAMER = 0xA000,
    COMBO_SKATER = 0xC000 // No skater has this number.
};

/** Identity, boards and abilities of one skater. */
struct SStats
{
    SCostume Costumes[SkaterCostumeCount];
    Sint32 ComboID;
    /** Numbers of these parts in the skater's model. */
    Uint8 Board;
    Uint8 Wheel1;
    Uint8 Wheel2;
    Uint8 Head;
    /** How far the head is moved up when a cheat makes it big. */
    Sint8 Neck;
    /** Nothing uses this. */
    Sint32 Street;
    char *Name;
    /** Nothing uses these three. */
    Uint32 BoardChecksum;
    Uint32 WheelChecksum;
    Uint32 TruckChecksum;
    SBoard Boards[SkaterBoardCount];
    /** The skills that the player can raise, then the style and the stance. */
    Uint8 Ability[SkaterAbilityCount];
    char *PortraitName;
    char **BioText;
    Sint32 Available;
    Sint32 FrontEndOrientation;
    /** Animation of the skater on the skater selection. */
    Sint32 FrontEndAnim;
    /** The skater's movie, a negative number that counts down from -1. */
    Sint32 STR;
};

/** Points that each style of skating adds to or takes from the skills. */
extern Sint8 *StatModifiers[NUM_STYLES];

/** One goal of a level. */
struct SGoal
{
    Sint32 Type;
    Sint32 Number;
    char *pString;
    Sint32 Value;
    char *pLongDescription;
    /** Shorter text for the checklist, or null. */
    char *pShortDescription;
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
    Sint32 GoldScore;
    Sint32 SilverScore;
    Sint32 BronzeScore;
    char *pImageName;
    /** The level's movie, a negative number that counts down from -1, or 0 for none. */
    Sint8 STR;
    Sint32 map_loc[2];
    char *pGoalsImage;
    Sint32 MoneyToUnlock;
    Sint32 MedalsToUnlock;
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
    /** Numbers of the level's gaps in the gap checklist. */
    Sint32 GapTypeStart;
    Sint32 GapTypeEnd;
    SGoal Goal[NUMLEVELGOALS];
};

/** Boards only created skaters can ride, defined by STATS.cpp. */
extern SBoard ExtraDecks[CustomBoardCount];

#include "STATSTABLE.h"

/** Per-level settings defined in STATS.cpp. */
extern SLevel Levels[LevelStatsCount];

struct SLight;

/** Skater light of the parks built by the player, of a level on Mars that was left out, and of each level. */
extern SLight Skater_DefaultLight;
extern SLight Skater_MarsLight;
extern SLight Skater_LevelLight[10];

#endif // STATS_INC_H
