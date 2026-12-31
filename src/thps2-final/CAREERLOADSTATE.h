#ifndef CAREERLOADSTATE_INC_H
#define CAREERLOADSTATE_INC_H

#include "TYPES.h"

/* Career-load flags, defined by RFRONT.cpp. */

/** Whether a career has been loaded. A new career clears it; nothing sets or reads it. */
extern Sint32 GHasCareerLoaded;

/** Whether the loaded career has already been saved. Nothing uses it. */
extern Sint32 GLoadedCareerIsSaved;

#endif // CAREERLOADSTATE_INC_H
