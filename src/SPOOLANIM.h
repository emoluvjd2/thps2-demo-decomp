#ifndef SPOOLANIM_INC_H
#define SPOOLANIM_INC_H

#include "TYPES.h"
#include "SANIMFRAME.h"

/** The name and frame count immediately precede an animation's frames. */
struct SpriteAnimationHeader {
    enum { NameSize = 8 };
    char Name[NameSize];
    Uint32 NumFrames;
};

/** Recover the packet header from the first frame returned by Spool_FindAnim. */
static inline const SpriteAnimationHeader &Spool_AnimHeader(const SAnimFrame *frames)
{
    return ((const SpriteAnimationHeader *)frames)[-1];
}

#endif // SPOOLANIM_INC_H
