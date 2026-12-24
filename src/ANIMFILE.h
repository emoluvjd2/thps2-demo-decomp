#ifndef THPS2_ANIMFILE_H
#define THPS2_ANIMFILE_H

#include "TYPES.h"
#include "PSXFILE.h"
#include "SCENE.h"

/** The second word stores a count and, for uncompressed clips, a gap. */
static inline Uint32 AnimFile_Timing(const Uint32 *file, Sint32 anim)
{
    return file[anim * AnimEntry_Words + AnimFile_HeaderWords + AnimEntry_FrameInfo];
}

/** Playback stores only the low byte of the clip frame count. */
static inline Uint8 AnimFile_PlaybackFrames(const Uint32 *file, Sint32 anim)
{
    return AnimFile_Timing(file, anim);
}

/** The low half of the uncompressed frame word includes intermediate frames. */
static inline Uint16 AnimFile_FrameCount(const Uint32 *file, Sint32 anim)
{
    return AnimFile_Timing(file, anim);
}

/** The high half counts the intermediate frames between consecutive keys. */
static inline Uint16 AnimFile_KeyGap(const Uint32 *file, Sint32 anim)
{
    return AnimFile_Timing(file, anim) >> 16;
}

/** The directory stores a byte offset from the start of the animation file. */
static inline SMatrix *AnimFile_Matrices(Uint32 *file, Sint32 anim)
{
    const Uint32 offset =
        file[anim * AnimEntry_Words + AnimFile_HeaderWords + AnimEntry_DataOffset];
    return (SMatrix *)((Uint8 *)file + offset);
}

#endif // THPS2_ANIMFILE_H
