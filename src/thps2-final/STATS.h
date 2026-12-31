// STATS.H -- The skaters with their boards and abilities, and the levels with their goals.
#ifndef STATS_INC_H
#define STATS_INC_H

#include "TYPES.h"

/** Table lengths. */
enum {
    SkaterStatsCount = 20,
    SkaterBoardCount = 8,
    CustomBoardCount = 12,
    SkaterCostumeCount = 4,
    SkaterAbilityCount = 12,
    SkaterStyleSlot = 10,  // The skater's style of skating.
    SkaterStanceSlot = 11, // The skater's stance. A regular one starts mirrored.
    LevelStatsCount = 12,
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

/** Most points a skill can have. */
enum { MaxSkillPoints = 10 };

/** Points that a newly built skater has to spend. */
enum { FreeSkillPoints = 5 };

/** One selectable board and its ratings, 1 to 5. */
struct SBoard
{
    char *BoardTexture;
    char *BoardName;
    /** Always 0; the shop has prices of its own. */
    Sint32 Cost;
    Sint32 ollie;
    Sint32 speed;
    Sint32 balance;
    /** Nothing uses these. */
    Sint32 unused[2];
};

/** Return a board from the set of a skater; that of a built skater goes on with the extra boards. */
SBoard *GetBoardInfoPointer(Sint32 set, Sint32 deck);

/** The model of one costume, and its smaller form for two players. */
struct SCostume
{
    char *PSXName;
    char *PSXName2;
};

/** Bits of SStats::Flags. */
enum {
    SKATER_WOMAN = 1,              // Has a woman's voice.
    SKATER_CUSTOM = 2,             // Built by the player, with boards of its own.
    SKATER_COSTUME3_LOCKED = 8,    // The third costume cannot be chosen yet.
    SKATER_COSTUME4_LOCKED = 0x10, // Nor can the fourth. No skater has this.
    SKATER_SECRET = 0x20,          // Never shown in the first high scores.
    SKATER_OFFICER_DICK = 0x40,    // Added by a cheat.
    SKATER_PRIVATE_CARRERA = 0x80, // Added by finding every gap.
    SKATER_BLOODLESS = 0x100,      // Spider-Man: added by a cheat; never bleeds.
    SKATER_MCSQUEEB = 0x200        // Has the McSqueeb costume, added by a cheat.
};

/** Identity, boards and abilities of one skater. */
struct SStats
{
    SCostume Costumes[SkaterCostumeCount];
    char *Name;
    char *ShortName;
    SBoard Boards[SkaterBoardCount];
    Uint8 Ability[SkaterAbilityCount];
    char *PortraitName;
    char **BioText;
    Sint32 Available;
    Uint32 Flags;
    Sint32 FrontEndOrientation;
    /** Animation of the skater on the skater selection. */
    Sint32 FrontEndAnim;
    /** The skater's movie, a negative number that counts down from -1. */
    Sint32 STR;
    char **LogoList;
};

/** Points that each style of skating adds to or takes from the skills. */
extern Uint8 *StatModifiers[NUM_STYLES];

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
    Sint32 GoldMoney;
    Sint32 SilverMoney;
    Sint32 BronzeMoney;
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
    /** Lines said when the skater leaves the level. */
    char **OutOfBoundsText;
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

/** How far each of the three lights and the ambient light of a level follow the floor's brightness, in percent. */
extern Sint32 DynamicLightEffect[10][4];

#endif // STATS_INC_H
