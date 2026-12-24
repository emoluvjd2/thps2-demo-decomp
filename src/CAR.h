// Declarations for CAR.cpp.
#ifndef CAR_INC_H
#define CAR_INC_H

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>

struct CBody;
struct CBruce;
struct CCar;
struct SVideoInfo;

#include "BIT.h"
#include "VIDEOINFO.h"
#include "SOUNDLEVELS.h"

/** Traffic-car engine volume, as a percentage of SFXLEVEL. */
extern Sint32 CarVol;

#endif // CAR_INC_H
