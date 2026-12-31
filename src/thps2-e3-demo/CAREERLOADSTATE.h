#ifndef CAREERLOADSTATE_INC_H
#define CAREERLOADSTATE_INC_H

#include "TYPES.h"

/* Career-load flags, defined by RFRONT.cpp. */

/** Whether a career has been loaded. A new career clears it; nothing sets or reads it. */
extern Sint32 GHasCareerLoaded;

/** Whether the career has been saved, so that leaving a level does not ask about it. A new career clears it; nothing sets it. */
extern Sint32 GLoadedCareerIsSaved;

#endif // CAREERLOADSTATE_INC_H
