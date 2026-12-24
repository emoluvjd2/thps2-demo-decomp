#ifndef THPS2_ANIMFILE_H
#define THPS2_ANIMFILE_H

#include "TYPES.h"
#include "PSXFILE.h"
#include "SCENE.h"

/** The second word stores a count and, for uncompressed clips, a gap. */
static inline u32 AnimFile_Timing(const u32 *file, s32 anim)
{
    return file[anim * AnimEntry_Words + AnimFile_HeaderWords + AnimEntry_FrameInfo];
}

/** Playback stores only the low byte of the clip frame count. */
static inline u8 AnimFile_PlaybackFrames(const u32 *file, s32 anim)
{
    return AnimFile_Timing(file, anim);
}

/** The low half of the uncompressed frame word includes intermediate frames. */
static inline u16 AnimFile_FrameCount(const u32 *file, s32 anim)
{
    return AnimFile_Timing(file, anim);
}

/** The high half counts the intermediate frames between consecutive keys. */
static inline u16 AnimFile_KeyGap(const u32 *file, s32 anim)
{
    return AnimFile_Timing(file, anim) >> 16;
}

/** The directory stores a byte offset from the start of the animation file. */
static inline SMatrix *AnimFile_Matrices(u32 *file, s32 anim)
{
    const u32 offset =
        file[anim * AnimEntry_Words + AnimFile_HeaderWords + AnimEntry_DataOffset];
    return (SMatrix *)((u8 *)file + offset);
}

#endif // THPS2_ANIMFILE_H
