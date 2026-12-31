// Kinds of pickup.
#ifndef PICKUPS_INC_H
#define PICKUPS_INC_H

#include "TYPES.h"

/**
 * Kinds of pickup, as CItem::mType holds them. The game never makes a
 * SMALLHEALTH, which would be taken like a letter without giving one, or a
 * GOTATAPETAPE, which looks like the tape.
 */
const Uint16 KPICKUP = 4;
const Uint16 SPICKUP = 5;
const Uint16 APICKUP = 6;
const Uint16 EPICKUP = 10;
const Uint16 SMALLHEALTH = 14;
const Uint16 TPICKUP = 15;
const Uint16 TAPEPICKUP = 16;
const Uint16 GOTATAPETAPE = 18;

const Uint16 BONUSPICKUP100 = 21;

const Uint16 BONUSPICKUP200 = 22;

const Uint16 BONUSPICKUP500 = 23;

const Uint16 MONEYPICKUP20 = 24;
const Uint16 MONEYPICKUP250 = 24;
const Uint16 MONEYPICKUP50 = 25;
const Uint16 MONEYPICKUP100 = 26;

const Uint16 WHEELSPICKUP = 27;

const Uint16 HEADPICKUP = 28;

const Uint16 SHOESPICKUP = 29;

const Uint16 TORSOPICKUP = 30;

const Uint16 PANTSPICKUP = 31;

const Uint16 BOARDPICKUP = 32;
const Uint16 LEVELPICKUP = 33;
const Uint16 GOLDMEDALPICKUP = 1636;
const Uint16 SILVERMEDALPICKUP = 1637;
const Uint16 BRONZEMEDALPICKUP = 1638;

/** Lifetime of a pickup that stays until it is taken. */
const Uint16 PowerUpInfiniteLifetime = 0xFFFF;

/** How fast a medal bobs that is shown right in front of the camera. */
const Uint16 PickupWobbleSpeed = 80;

/** How fast other pickups bob: the least, and the range that chance adds from. */
const Uint16 PickupLeastWobbleSpeed = 90;
const Uint16 PickupWobbleSpeedRange = 20;

/** Friction of a pickup on every axis, and how near the skater has to come to take it. */
const Uint16 PickupFriction = 5;
const Uint16 PickupRadius = 300;

/** Turning speeds of the letters and of the tapes. */
const Uint16 DEFAULT_ROTSPEED = 100;
const Uint16 TapeSpinSpeed = 150;

/** How far a pickup bobs up and down. */
const Uint16 PickupWobbleAmplitude = 50;

/** Checksums of the models of the letters, the tape and the bonuses in the items region. */
const Uint32 SCHECKSUM = 0x311D55D4;
const Uint32 KCHECKSUM = 0x2328A71C;
const Uint32 ACHECKSUM = 0x2EBF22CA;
const Uint32 TCHECKSUM = 0x34524351;
const Uint32 ECHECKSUM = 0x29B68A16;
const Uint32 TAPECHECKSUM = 0x7C1B2C4A;

const Uint32 BONUS0CHECKSUM = 0x6F0F6B9F;

const Uint32 BONUS1CHECKSUM = 0xF6063A25;

const Uint32 BONUS2CHECKSUM = 0x81010AB3;

const Uint32 MONEY20CHECKSUM = 0x694ED947;
const Uint32 MONEY250CHECKSUM = 0x694ED947;
const Uint32 MONEY50CHECKSUM = 0x260F4F80;
const Uint32 MONEY100CHECKSUM = 0xCC4E141F;

const Uint32 WHEELSCHECKSUM = 0x483701E6;

const Uint32 HEADCHECKSUM = 0x608E06C7;

const Uint32 SHOESCHECKSUM = 0x10122D2A;

const Uint32 TORSOCHECKSUM = 0xC12ED64B;

const Uint32 PANTSCHECKSUM = 0x22908B06;

const Uint32 BOARDCHECKSUM = 0x56891A69;

/** Model checksums in the skmedals region for each award. */
const Uint32 GOLDMEDALCHECKSUM = 0x54636518;
const Uint32 SILVERMEDALCHECKSUM = 0xBA6D0434;
const Uint32 BRONZEMEDALCHECKSUM = 0x2364558E;

#endif // PICKUPS_INC_H
