#ifndef CARDSTATUS_INC_H
#define CARDSTATUS_INC_H

#include "TYPES.h"

/** Results returned by Card_CheckStatus and observed by the save and load menus.
 * A newly inserted card reports CARD_STATUS_NEW during the initial check.
 * The same event during the load step indicates an unformatted card.
 */
enum ECardStatusResult
{
    CARD_STATUS_ERROR = -3,
    CARD_STATUS_UNFORMATTED = -2,
    CARD_STATUS_NO_CARD = -1,
    CARD_STATUS_PENDING = 0,
    CARD_STATUS_READY = 1,
    CARD_STATUS_NEW = 2,
};

/** Current memory-card operation and error status. */
extern Sint32 CardStatus;

#endif // CARDSTATUS_INC_H
