#ifndef DEBUG_INC_H
#define DEBUG_INC_H

#include "TYPES.h"

/**
 * Take a debug message. The game does nothing with it.
 *
 * @param p Debug message text.
 * @param line Source line that produced the message.
 * @param file Source file that produced the message.
 */
void Debug_String(char *p, Sint32 line, char *file);

/** Print the kind of an exception and every register. */
void Debug_PrintException(const Uint32 *pRegisters);

/** Write the kind of an exception on the screen. */
void Debug_ShowException(const Uint32 *pRegisters);

#endif // DEBUG_INC_H
