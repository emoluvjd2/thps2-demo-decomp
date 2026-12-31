#ifndef CROWD_INC_H
#define CROWD_INC_H

#include "TYPES.h"

/**
 * Boredom of the crowd in career mode. While it is not zero the crowd boos now and
 * then, which lowers it by one. Bails and tricks worth less than 100 points change
 * it; a better trick clears it.
 */
extern Sint32 Crowd_Bored;

/** Would set up the crowd when a level starts; it is empty. */
void Crowd_Init(void);

/** Start the crowd's murmur in career mode if the level has a crowd. */
void Crowd_Start(void);

/** Stop the crowd's murmur. */
void Crowd_Stop(void);

/** Update the crowd's murmur and its boos. */
void Crowd_Update(void);

/** Cheer a trick with this score. */
void Crowd_Cheer(Sint32 Score);

/** Groan at a bail with this speed and no score. */
void Crowd_Oww(Sint32 Speed);

/** Gasp at a trick that ends in a bail and loses this score. */
void Crowd_Ahh(Sint32 Score);

/** Boo at about this volume. */
void Crowd_Boo(Sint32 Volume);

#endif // CROWD_INC_H
