// Pickup identifiers shared by the world, tape and medal constructors.
#ifndef PICKUPS_INC_H
#define PICKUPS_INC_H

#include "TYPES.h"

/** Item type encoded in CItem::mType. */
const u16 PowerUpLetterK = 4;
const u16 PowerUpLetterS = 5;
const u16 PowerUpLetterA = 6;
const u16 PowerUpLetterE = 10;
const u16 PowerUpSpecial14 = 14;
const u16 PowerUpLetterT = 15;
const u16 PowerUpSecretTape = 16;
const u16 PowerUpSpecial18 = 18;
const u16 PowerUpTypeBonus100 = 21;
const u16 PowerUpTypeBonus200 = 22;
const u16 PowerUpTypeBonus500 = 23;
const u16 PowerUpTypeBonus20Spot = 24;
const u16 PowerUpTypeBonusFifty = 25;
const u16 PowerUpTypeBonusRich = 26;
const u16 PowerUpTypeBonusRollAgain = 27;
const u16 PowerUpTypeBonusHead = 28;
const u16 PowerUpTypeBonusShoes = 29;
const u16 PowerUpTypeBonusFly = 30;
const u16 PowerUpTypeBonusPants = 31;
const u16 PowerUpTypeBonusBoard = 32;
const u16 PowerUpMedalGold = 1636;
const u16 PowerUpMedalSilver = 1637;
const u16 PowerUpMedalBronze = 1638;

/** Lifetime sentinel for pickups that never expire. */
const u16 PowerUpInfiniteLifetime = 0xFFFF;

/** Angular speed for hovering tape and medal pickups. */
const u16 PickupWobbleSpeed = 80;

/** Model checksums in the skmedals region for each award. */
const u32 GoldMedalModelChecksum = 0x54636518;
const u32 SilverMedalModelChecksum = 0xBA6D0434;
const u32 BronzeMedalModelChecksum = 0x2364558E;

#endif // PICKUPS_INC_H
