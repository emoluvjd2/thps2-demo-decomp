// Pickup identifiers shared by the world, tape and medal constructors.
#ifndef PICKUPS_INC_H
#define PICKUPS_INC_H

#include "TYPES.h"

/** Item type encoded in CItem::mType. */
const Uint16 PowerUpLetterK = 4;
const Uint16 PowerUpLetterS = 5;
const Uint16 PowerUpLetterA = 6;
const Uint16 PowerUpLetterE = 10;
const Uint16 PowerUpSpecial14 = 14;
const Uint16 PowerUpLetterT = 15;
const Uint16 PowerUpSecretTape = 16;
const Uint16 PowerUpSpecial18 = 18;
const Uint16 PowerUpTypeBonus100 = 21;
const Uint16 PowerUpTypeBonus200 = 22;
const Uint16 PowerUpTypeBonus500 = 23;
const Uint16 PowerUpTypeBonus20Spot = 24;
const Uint16 PowerUpTypeBonusFifty = 25;
const Uint16 PowerUpTypeBonusRich = 26;
const Uint16 PowerUpTypeBonusRollAgain = 27;
const Uint16 PowerUpTypeBonusHead = 28;
const Uint16 PowerUpTypeBonusShoes = 29;
const Uint16 PowerUpTypeBonusFly = 30;
const Uint16 PowerUpTypeBonusPants = 31;
const Uint16 PowerUpTypeBonusBoard = 32;
const Uint16 PowerUpMedalGold = 1636;
const Uint16 PowerUpMedalSilver = 1637;
const Uint16 PowerUpMedalBronze = 1638;

/** Lifetime sentinel for pickups that never expire. */
const Uint16 PowerUpInfiniteLifetime = 0xFFFF;

/** Angular speed for hovering tape and medal pickups. */
const Uint16 PickupWobbleSpeed = 80;

/** Model checksums in the skmedals region for each award. */
const Uint32 GoldMedalModelChecksum = 0x54636518;
const Uint32 SilverMedalModelChecksum = 0xBA6D0434;
const Uint32 BronzeMedalModelChecksum = 0x2364558E;

#endif // PICKUPS_INC_H
