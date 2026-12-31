// Building and changing the skaters made by the player.
#ifndef CREATE_INC_H
#define CREATE_INC_H

#include "TYPES.h"

struct CSuper;
class CustomSkater;
class CreateTextureSetDatabase;
class TrickDatabase;
struct SSwatchColor;

/** The texture sets in use while a skater is built or changed. */
extern CreateTextureSetDatabase *GCreateTextureSetDatabase;

/** The colors that clothes can have. */
static const Sint32 NUM_SWATCHES = 36;
extern SSwatchColor Swatches[NUM_SWATCHES];

/** Delete one of the player's skaters. */
void Create_FreeCustomSkater(CustomSkater *pCustomSkater);

/** Fill a slot with a new skater. */
void Create_NewSkater(Sint32 slot, CreateTextureSetDatabase *pTextureSets, TrickDatabase *pTricks);

/** Give the skater in a slot a random look, style and stance. */
void Create_RandomizeSkater(Sint32 slot, CreateTextureSetDatabase *pTextureSets, TrickDatabase *pTricks);

/** Fill every slot with a new skater. */
void Create_InitSystem(void);

/** Build one of the player's skaters and return it. */
CustomSkater *Create_InitCustomSkater(Sint32 slot, Sint32 checksumOffset, Sint32 forEditor, Uint32 *pPalettes, CreateTextureSetDatabase *pTextureSets, Sint32 smallModel);

/** Load the textures the skaters are waiting for; return whether all are loaded. */
bool Create_UpdateCustomSkaters(Sint32 numSkaters, CustomSkater **ppSkaters);

/** Forget the textures the skaters are waiting for. */
void Create_ResetSpooling(void);

/** Give a body the model, animation order and build of one of the player's skaters. */
void Create_BuildCustomSkater(CustomSkater *pCustomSkater, CSuper *pBuildSkater);

#endif // CREATE_INC_H
