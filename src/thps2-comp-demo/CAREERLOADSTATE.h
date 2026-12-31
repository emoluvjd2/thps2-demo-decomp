#ifndef CAREERLOADSTATE_INC_H
#define CAREERLOADSTATE_INC_H

#include "TYPES.h"

/* Career-load flags, defined by RFRONT.cpp. */

/** Whether the career has been loaded or saved, so that StoredCareerName is its name. */
extern Sint32 GHasCareerLoaded;

/** Whether the career has been saved, and not only loaded. */
extern Sint32 GLoadedCareerIsSaved;

#endif // CAREERLOADSTATE_INC_H
