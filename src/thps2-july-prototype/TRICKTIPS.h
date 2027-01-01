// Public interface for the career trick tips.
#ifndef TRICKTIPS_INC_H
#define TRICKTIPS_INC_H

#include "TYPES.h"

/** Occasion on which a tip is shown. */
enum ETipOccurance {
    START_TIP = 0,
    BAIL_TIP = 1,
    ANYTIME_TIP = 2,
};

/** The trick tips, in the order of TRICKTIP. */
enum ETrickTip {
    TIP_XTOGOFASTER,
    TIP_DONTHOLDFORWARD,
    TIP_XTOJUMPHIGHER,
    TIP_BIGAIR,
    TIP_POOLESCAPE,
    TIP_DPADTOBALANCE,
    TIP_ESCAPEGRIND,
    TIP_LAND_BIG_DROPS,
    /** Which button changes the stance. The name is a best guess. */
    TIP_SWITCH_STANCE,
    TIP_GET_UP_FASTER,
    TIP_MANUAL,
    TIP_SPECIAL_BAR,
    TIP_SPECIAL_TRICKS,
    TIP_EARN_MONEY,
    TIP_SPEND_CASH,
    TIP_ROLL_OVER_HUMPS,
    TIP_NOLLIE,
    TIP_BONELESS,
    TIP_SWITCH_TRICKS,
    TIP_WALLRIDE,
    TIP_LIP_TRICKS,
    TIP_SPIN_FASTER,

    NUM_TIPS
};

/** One trick tip: when it may be shown, and its message lines. */
struct CTrickTipText
{
    ETipOccurance mOccurance;
    Uint8 mLineCount;
    char *mLine1;
    char *mLine2;
    char *mLine3;
};

/** Every trick tip, with an empty one at the end. */
extern const CTrickTipText TRICKTIP[NUM_TIPS + 1];

/** Forget what was counted and shown, at the start of a level. */
void TrickTips_Init(void);
/** Watch the skater for one frame and put a tip on screen when one is due. */
void TrickTips_Update(void);
/** Draw the tip that is on screen. */
void TrickTips_Display(void);

#endif // TRICKTIPS_INC_H
