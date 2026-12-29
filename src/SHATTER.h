// Interface for SHATTER.cpp.
#ifndef SHATTER_INC_H
#define SHATTER_INC_H

#include "TYPES.h"

struct Item;

/** What Shatter_Face made of a face: nothing, chunks, or glass. */
enum { FaceNotShattered, FaceShattered, FaceShatteredAsGlass };

/** Break one face of an item into chunks or glass. */
Sint32 Shatter_Face(Item *pItem, Uint32 *pFace, Sint32 NumSplits,
                 Sint32 MakeFlash, Sint32 UseFlags, Sint32 ModifyFlags,
                 Sint32 TryToShatter);
/** Break the faces of an item. */
Sint32 Shatter_Item(Item *pItem, Sint32 UseFlags, Sint32 ModifyFlags);
/** Play the sound of breaking glass if any glass broke since the last call. */
void Shatter_MaybeMakeGlassShatterSound(void);

#endif // SHATTER_INC_H
