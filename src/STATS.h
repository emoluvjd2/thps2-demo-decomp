#ifndef THPS2_PSX_PROTO_STATS_H
#define THPS2_PSX_PROTO_STATS_H

/** Fixed table and embedded-array lengths. */
enum {
    HawkBioLineCount = 11,
    MuskaBioLineCount = 17,
    UnavailableBioLineCount = 5,
    SkaterStatsCount = 14,
    SkaterBoardCount = 8,
    SkaterAbilityCount = 12,
    SkaterStanceSlot = 11, // Zero in this Ability slot starts the skater mirrored.
    LevelStatsCount = 10,
};

/** One selectable deck and its gameplay-stat bonuses. */
struct SBoard
{
    char *BoardTexture;
    char *BoardName;
    char TapesToUnlock;
    int ollie;
    int speed;
    int air;
    int balance;
    int turning;
};

/** Front-end identity, base abilities, and available decks for one skater. */
struct SStats
{
    char *PSXName;
    char *PSXName2;
    char *FrontName;
    int ComboID;
    unsigned char Board;
    unsigned char Wheel1;
    unsigned char Wheel2;
    unsigned char Head;
    signed char Neck;
    int Toughness;
    int Speed;
    int Air;
    int Balance;
    int Street;
    char *Name;
    unsigned int BoardChecksum;
    unsigned int WheelChecksum;
    unsigned int TruckChecksum;
    SBoard Boards[SkaterBoardCount];
    unsigned char Ability[SkaterAbilityCount];
    char *PortraitName;
    char **BioText;
    int Available;
    int FrontEndOrientation;
};

/** Static presentation and gameplay settings for one level. */
struct SLevel
{
    char *pLevelName;
    char *pCityName;
    char *pVab;
    bool isCompetition;
    bool isLocked;
    char *pTRGName;
    unsigned int GoldScore;
    unsigned int SilverScore;
    unsigned int BronzeScore;
    char *pImageName;
    char STR;
    int map_loc[2];
    char *pGoalsImage;
    int TapesToUnlock;
    int MedalsToUnlock;
    int HiScore;
    int ProScore;
    int Crowd;
    int ExtraPolyBuffer[2];
    int TrickTipMask[2];
    int FMV;
    int IntroStartPosX;
    int IntroStartPosY;
    int IntroStartPosZ;
    short IntroStartAngX;
    short IntroStartAngY;
    short IntroStartAngZ;
};

#include "STATSTABLE.h"
/**
 * Per-level settings, defined by STATS.cpp.  HIRES.cpp defines
 * STATS_LEVELS_READ_ONLY to read the table as const.
 */
#ifdef STATS_LEVELS_READ_ONLY
extern const SLevel Levels[LevelStatsCount];
#else
extern SLevel Levels[LevelStatsCount];
#endif

#endif // THPS2_PSX_PROTO_STATS_H
