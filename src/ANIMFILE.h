#ifndef THPS2_ANIMFILE_H
#define THPS2_ANIMFILE_H

#include "TYPES.h"
#include "PSXFILE.h"
#include "SCENE.h"

/** Return the word of a clip that holds its number of frames and the gap between keys. */
#define AnimFile_Timing(file, anim) \
    ((file)[(anim) * AnimEntry_Words + AnimFile_HeaderWords + AnimEntry_FrameInfo])

/** Return the number of frames of a clip as playback stores it, in one byte. */
#define AnimFile_PlaybackFrames(file, anim) ((Uint8)AnimFile_Timing(file, anim))

/** Return the number of frames of an uncompressed clip, with those between keys. */
#define AnimFile_FrameCount(file, anim) ((Uint16)AnimFile_Timing(file, anim))

/** Return the number of frames between two keys of a clip. */
#define AnimFile_KeyGap(file, anim) ((Uint16)(AnimFile_Timing(file, anim) >> 16))

/** Return the matrices of an uncompressed clip. */
#define AnimFile_Matrices(file, anim) \
    ((SMatrix *)((Uint8 *)(file) + \
        (file)[(anim) * AnimEntry_Words + AnimFile_HeaderWords + AnimEntry_DataOffset]))

#endif // THPS2_ANIMFILE_H
