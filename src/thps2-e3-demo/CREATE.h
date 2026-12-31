// Building and changing the skaters made by the player.
#ifndef CREATE_INC_H
#define CREATE_INC_H

#include "TYPES.h"
#include "SCUSTOMSKATER.h"

struct CSuper;
class CustomSkater;
class CreateTextureSetDatabase;
struct SSwatchColor;

/** The texture sets in use while a skater is built or changed. */
extern CreateTextureSetDatabase *GCreateTextureSetDatabase;

/** The colors that clothes can have. */
static const Sint32 NUM_SWATCHES = 36;
extern SSwatchColor Swatches[NUM_SWATCHES];

/** Number of the player's skaters whose looks are kept. */
enum { CustomLookCount = 1 };
extern SCustomLook CustomSkaterLook[CustomLookCount];

/** Built skaters of the two players in the game, or null. */
extern CustomSkater *GCustomSkater[2];

/** Count the textures in use. */
Sint32 Create_CountTextures(void);

/** Build one of the player's skaters for the game, with the animations of a region. */
CustomSkater *Create_InitCustomSkater(Sint32 animRegion, Sint32 slot);

/** Build the player's skaters for the skater selection; their textures are loaded later. */
void Create_InitCustomSkaters(Sint32 animRegion, Sint32 numSkaters, CustomSkater **ppSkaters);

/** Load the textures the skaters are waiting for; return whether all are loaded. */
bool Create_UpdateCustomSkaters(Sint32 numSkaters, CustomSkater **ppSkaters);

/** Give a body the model, animation order and weight of one of the player's skaters. */
void Create_BuildCustomSkater(CustomSkater *pCustomSkater, CSuper *pBuildSkater);

/** Delete one of the player's skaters. */
void Create_FreeCustomSkater(CustomSkater *pCustomSkater);

/** Test whether a skater of the game is the one built by the player. */
Sint32 Create_UseSkater(Sint32 selectedSkater);

/** Give each of the player's skaters a name and an ordinary look. */
void Create_InitSystem(void);

/** Give each of the player's skaters a random look, style and stance. */
void Create_RandomizeSkater(void);

#endif // CREATE_INC_H
