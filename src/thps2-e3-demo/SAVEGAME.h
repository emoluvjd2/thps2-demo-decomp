// Shared persisted game-state and preference records.
#ifndef SAVEGAME_INC_H
#define SAVEGAME_INC_H

#include "TYPES.h"

/**
 * State of a game in progress. Starting a level uses the two names. The health is
 * recorded and WeaponsGot cleared, but nothing reads them; the rest is never used.
 */
struct SGameState
{
    char TrigFileName[9];
    char RestartName[50];
    Uint8 pad1;
    Uint8 pad2;
    Uint8 pad3;
    Uint8 WeaponsGot;
    Uint8 CurrentWeapon;
    Sint32 Ammo[8];
    Sint32 Health;
    Sint32 SmartBombs;
    Sint32 Lives;
};

/** Front-end preferences persisted with the gameplay state. */
struct SPreferences
{
    Sint32 Difficulty;
    Sint32 SFXLevel;
    Sint32 MidiLevel;
    Sint32 XALevel;
    Uint8 DigitalSelectWeapon;
    Uint8 DigitalCrouch;
    Uint8 DigitalJump;
    Uint8 DigitalSmartBomb;
    Uint8 AnalogueSelectWeapon;
    Uint8 AnalogueCrouch;
    Uint8 AnalogueJump;
    Uint8 AnalogueSmartBomb;
};

/** Complete save-game record passed between the front end and gameplay. */
struct SSaveGame
{
    Uint32 Checksum;
    SGameState State;
    SPreferences Preferences;
};

#endif // SAVEGAME_INC_H
