#ifndef GAMEPREFERENCES_INC_H
#define GAMEPREFERENCES_INC_H

#include "SOPTIONS.h"

/** Settings in use, copied to and from the career save. */
struct GamePreferences {
    SOptions Options;
};

/** Settings in use, defined by CAREER.cpp. */
extern GamePreferences GPreferences;

#endif // GAMEPREFERENCES_INC_H
