// FRONTTOOLS.h -- Helpers that every module of the front end carries its own copy of.
#ifndef FRONTTOOLS_INC_H
#define FRONTTOOLS_INC_H

#include "TYPES.h"

struct CSuper;
struct SLight;

/** Move the shell music's volume a step toward the volume wanted. */
void FrontEnd2_UpdateMusicLoop(void);

/** Set up the light that skaters are shown in. */
void FrontEnd2_SetSkaterLight(SLight *pLight);

/** Find the color table in the chunks of a model file, or return 0. */
Uint32 *Spool_FindColorTable(Uint32 *pPacket);

/** Return the checksum of the board texture of a skater's model, or 0. */
Uint32 Spool_GetBoardTextureChecksum(Sint32 skater, CSuper *pSuper);

/** Put the picture of the board that a skater uses on the skater's model. */
void Spool_ApplyBoardTextures(Uint32 checksum, Sint32 skater, Sint32 player);

#endif // FRONTTOOLS_INC_H
