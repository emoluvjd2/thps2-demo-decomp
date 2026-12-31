#ifndef RFRONT_INC_H
#define RFRONT_INC_H

#include "TYPES.h"
#include "FRONT.h"
#include "VIDEO.h"
#include "CAREERLOADSTATE.h"

/** Header of the replay to restart with. */
extern SVideoHead GVideoRestart;

/** How much larger the letter just entered is still drawn, and what it starts from. */
extern Sint32 SizeUp;
enum { SIZEUPTIME = 16 };

/** Read both pads with auto-repeat: -1 for up, 1 for down, 0 when no step is due. */
Sint32 GetUpDown(void);

#endif // RFRONT_INC_H
