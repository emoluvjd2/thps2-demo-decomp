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
    s32 ollie;
    s32 speed;
    s32 air;
    s32 balance;
    s32 turning;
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
    s32 ComboID;
    u8 Board;
    u8 Wheel1;
    u8 Wheel2;
    u8 Head;
    s8 Neck;
    s32 Toughness;
    s32 Speed;
    s32 Air;
    s32 Balance;
    s32 Street;
    char *Name;
    u32 BoardChecksum;
    u32 WheelChecksum;
    u32 TruckChecksum;
    SBoard Boards[SkaterBoardCount];
    u8 Ability[SkaterAbilityCount];
    char *PortraitName;
    char **BioText;
    s32 Available;
    s32 FrontEndOrientation;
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
    u32 GoldScore;
    u32 SilverScore;
    u32 BronzeScore;
    char *pImageName;
    s8 STR;
    s32 map_loc[2];
    char *pGoalsImage;
    s32 TapesToUnlock;
    s32 MedalsToUnlock;
    s32 HiScore;
    s32 ProScore;
    s32 Crowd;
    s32 ExtraPolyBuffer[2];
    s32 TrickTipMask[2];
    s32 FMV;
    s32 IntroStartPosX;
    s32 IntroStartPosY;
    s32 IntroStartPosZ;
    s16 IntroStartAngX;
    s16 IntroStartAngY;
    s16 IntroStartAngZ;
};

#include "STATSTABLE.h"

/** Per-level settings defined in STATS.cpp. */
extern SLevel Levels[LevelStatsCount];

#endif // THPS2_PSX_PROTO_STATS_H
