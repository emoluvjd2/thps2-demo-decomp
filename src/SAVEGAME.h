// Shared persisted game-state and preference records.
#ifndef SAVEGAME_INC_H
#define SAVEGAME_INC_H

/** Mutable gameplay state embedded in a save-game record. */
struct SGameState
{
    char TrigFileName[9];
    char RestartName[50];
    unsigned char pad1;
    unsigned char pad2;
    unsigned char pad3;
    unsigned char WeaponsGot;
    unsigned char CurrentWeapon;
    int Ammo[8];
    int Health;
    int SmartBombs;
    int Lives;
};

/** Front-end preferences persisted with the gameplay state. */
struct SPreferences
{
    int Difficulty;
    int SFXLevel;
    int MidiLevel;
    int XALevel;
    unsigned char DigitalSelectWeapon;
    unsigned char DigitalCrouch;
    unsigned char DigitalJump;
    unsigned char DigitalSmartBomb;
    unsigned char AnalogueSelectWeapon;
    unsigned char AnalogueCrouch;
    unsigned char AnalogueJump;
    unsigned char AnalogueSmartBomb;
};

/** Complete save-game record passed between the front end and gameplay. */
struct SSaveGame
{
    unsigned int Checksum;
    SGameState State;
    SPreferences Preferences;
};

#endif // SAVEGAME_INC_H
