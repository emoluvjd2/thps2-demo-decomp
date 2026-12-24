// Shared persisted game-state and preference records.
#ifndef SAVEGAME_INC_H
#define SAVEGAME_INC_H

#include "TYPES.h"

/** Mutable gameplay state embedded in a save-game record. */
struct SGameState
{
    char TrigFileName[9];
    char RestartName[50];
    u8 pad1;
    u8 pad2;
    u8 pad3;
    u8 WeaponsGot;
    u8 CurrentWeapon;
    s32 Ammo[8];
    s32 Health;
    s32 SmartBombs;
    s32 Lives;
};

/** Front-end preferences persisted with the gameplay state. */
struct SPreferences
{
    s32 Difficulty;
    s32 SFXLevel;
    s32 MidiLevel;
    s32 XALevel;
    u8 DigitalSelectWeapon;
    u8 DigitalCrouch;
    u8 DigitalJump;
    u8 DigitalSmartBomb;
    u8 AnalogueSelectWeapon;
    u8 AnalogueCrouch;
    u8 AnalogueJump;
    u8 AnalogueSmartBomb;
};

/** Complete save-game record passed between the front end and gameplay. */
struct SSaveGame
{
    u32 Checksum;
    SGameState State;
    SPreferences Preferences;
};

#endif // SAVEGAME_INC_H
