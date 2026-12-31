#ifndef PDOUBLEBUFFER_INC_H
#define PDOUBLEBUFFER_INC_H

struct SDoubleBuffer;

/** Display buffer currently being built, defined in DB.cpp. */
extern SDoubleBuffer *pDoubleBuffer;

/** The display buffer that is on the screen. */
extern SDoubleBuffer *pOtherBuffer;

#endif // PDOUBLEBUFFER_INC_H
