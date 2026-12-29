#ifndef CARDSTATUS_INC_H
#define CARDSTATUS_INC_H

#include "TYPES.h"

/**
 * Results of Card_CheckStatus. The first step of a check finds a card that was put in
 * since the last one, CARDSTS_NEW; the same answer of the card in the second step means
 * that it is not formatted.
 */
enum ECardStatusResult
{
    CARDSTS_ERR = -3,
    CARDSTS_UNFMT = -2,
    CARDSTS_NONE = -1,
    CARDSTS_BUSY = 0,
    CARDSTS_OK = 1,
    CARDSTS_NEW = 2,
};

/** Result of the last check of the memory card, or CARDSTS_BUSY while one runs. */
extern Sint32 CardStatus;

#endif // CARDSTATUS_INC_H
