#ifndef THPS2_PSX_PROTO_STATS_H
#define THPS2_PSX_PROTO_STATS_H

#include "TYPES.h"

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
    Sint32 ollie;
    Sint32 speed;
    Sint32 air;
    Sint32 balance;
    Sint32 turning;
};

/** SFX_Grunt selects a fixed voice sample for these ComboID values. */
enum {
    SteamerComboID = 0xA000,
    UnassignedComboID = 0xC000  // No skater in the demo table uses this value.
};

/** Front-end identity, base abilities, and available decks for one skater. */
struct SStats
{
    char *PSXName;
    char *PSXName2;
    char *FrontName;
    Sint32 ComboID;
    Uint8 Board;
    Uint8 Wheel1;
    Uint8 Wheel2;
    Uint8 Head;
    Sint8 Neck;
    Sint32 Toughness;
    Sint32 Speed;
    Sint32 Air;
    Sint32 Balance;
    Sint32 Street;
    char *Name;
    Uint32 BoardChecksum;
    Uint32 WheelChecksum;
    Uint32 TruckChecksum;
    SBoard Boards[SkaterBoardCount];
    Uint8 Ability[SkaterAbilityCount];
    char *PortraitName;
    char **BioText;
    Sint32 Available;
    Sint32 FrontEndOrientation;
};

/** STR stores the complement of the movie index. Zero disables the preview. */
enum {
    MarseillePreview = -27,
    StaticPreview = -28,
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
    Uint32 GoldScore;
    Uint32 SilverScore;
    Uint32 BronzeScore;
    char *pImageName;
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
