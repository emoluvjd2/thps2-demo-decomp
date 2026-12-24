// VIDEO.cpp -- Replay recording and playback: the compressed per-frame skater
// stream, sound and event queues, highlights and paused-replay stepping.

#include "TYPES.h"
#include "VIDEO.h"
#include "MAIN.h"
#include "BADDY.h"
#include "MECH.h"
#include "UTILS.h"

// Replay stream and sound-command types.
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "globals.h"
#include "EPHYSICSSTATE.h"
#include "SVIDEOINFO.h"

// Globals defined elsewhere that recording and playback read or write.
#include "BIT.h"
#include "DEMOTIMER.h"
#include "BODYLISTS.h"
#include "GLEVEL.h"
#include "MECHLIST.h"
#include "FRONTSTATUS.h"
#include "TRICKPLAYER.h"
#include "MIPS.h"
#include "M3D.h"
#include "CBIT.h"
#include "CGRINDSPARK.h"
#include "SPOOL.h"
#include "MEM.h"
#include <LIBETC.H>
#include "M3DCOLIJ.h"
#include "CSUPER.h"
#include "TRICKOB.h"
#include "CBRUCE.h"
#include "SKATERHOOKS.h"
#include "OB.h"
#include "CAMPT.h"
#include "FRONT.h"
#include "TRIG.h"

#include "POWERUP.h"

// Head of the trick-object list.
#include "TRICKOBLIST.h"

// Fixed-point vector operators provided by VECTOR.cpp.
#include "CVECTOROPS.h"
#include "SFX.h"
#include "M3DZONE.h"
#include "PAD.h"
#include "PLATFORM.h"
#include "VIDEOINFO.h"
#include "REPLAYSOUNDLOCKOUT.h"

struct CBody;

enum ESoundCmdType {
    SFX_EMPTY = 0,
    SFX_PLAY = 1,
    SFX_STOP = 2,
};

struct SSoundCmd {
    ESoundCmdType SoundCmdType;
    Sint32 SoundNum;
};

struct SControl;
struct SGapTrick;
struct CSuper;

/** Retire the power-up body the replay's line probe collected. */
static inline void Video_CollectBody(CBody *pBody) {
    if (pBody == 0)
        return;
    pBody->Die();
}

/** Return the absolute value of an integer. */
static inline Sint32 Video_Abs(Sint32 value) {
    return (value ^ (value >> 31)) - (value >> 31);
}

/** Return the skater at the head of a body list. */
static inline CBruce *Video_GetBruce(CBody *pBody) {
    return (CBruce *)pBody;
}

/** Follow the CItem list link to the next skater body. */
static inline CBruce *Video_GetNextBruce(CBody *pBody) {
    return (CBruce *)pBody->mNextItem;
}

enum {
    VideoWordBits = 32,
    VideoHighlightCount = 5,
    VideoSoundQueueCapacity = 30,
    VideoMaxHighlightFrame = 3599,
    CircleRepeatDelay = 6,
    TriangleRepeatDelay = 1,
    VideoAngleMask = 0xfff,
    VideoHalfTurn = 0x800,
    VideoFullTurn = 0x1000,
    VideoAngleWrapBias = 0x4000,
};

Sint32 ReplaySoundLockout = 0;

/** Replay stream state for the first skater. */
SVideoInfo GVInfo1;

/** Replay stream state for the second skater in a two-player game. */
SVideoInfo GVInfo2;

/** Position-delta widths selected by the replay prefix code. */
static Sint32 PosBits[7] = {3, 4, 5, 7, 8, 16, 20};

/** Euler-angle widths selected by the replay prefix code. */
static Sint32 EulerBits[7] = {2, 4, 5, 6, 7, 9, 12};

/** Board-flip widths selected by the replay prefix code. */
static Sint32 FlipAngleBits[7] = {0, 6, 7, 8, 12, -1, -1};

/** Variable-length prefix values used by replay compression. */
static Sint32 PrefixCode[7] = {0, 1, 3, 7, 15, 31, 63};

/** Bit lengths for each replay prefix value. */
static Sint32 PrefixBits[7] = {1, 2, 3, 4, 5, 6, 6};

/** Ring buffer of sound commands embedded in a replay stream. */
SSoundCmd SoundCmd[VideoSoundQueueCapacity] = {};

/** Replay and highlight bookkeeping. */
Sint32 GVideoReplay = 0;
Sint32 HLStartCalled = 0;
Sint32 FirstEntry;
Sint32 LastEntry;
/** Width of a recorded skater hook index. */
static const Sint32 ReplaySplatHookBits = 2;
Sint32 Splat1;
Sint32 Splat2;
Sint32 TrickOb1;
Sint32 TrickOb2;
Sint32 HighlightStartFrame;
Sint32 HighlightEndFrame;
Sint32 HighlightStartY;
Sint32 HighlightEndY;

// Prototypes
static long BitsRequired(long n);
static void PutNBits(SVideoInfo *VInfo, long v, Sint32 n);
static void FlushBits(SVideoInfo *VInfo);
static long GetNBitsUnsigned(SVideoInfo *VInfo, Sint32 n);
static long GetNBitsSigned(SVideoInfo *VInfo, Sint32 n);
static long GetBit(SVideoInfo *VInfo);
void InitSoundCmdQueue(void);
void QueueSoundCmd(ESoundCmdType SoundCmdType, Sint32 SoundNum);
Sint32 HasSoundCmd(void);
void DequeueSoundCmd(ESoundCmdType &SoundCmdType, Sint32 &SoundNum);
void InitBloodSplat(void);
void InitTrickObs(void);
void Matrix2Euler(MATRIX *m, SVECTOR *a);
static void PutDataChunk(CBruce *pSkater);
static void GetDataChunk(CBruce *pSkater, Sint32 NChunks);

// Functions

/**
 * Returns the number of bits needed to store a value as a signed
 * two's-complement field, never fewer than two.
 *
 * @param n  Value to be stored.
 * @return Signed field width in bits.
 */
static long BitsRequired(long n) {
    long Bits = 2;
    if (n < 0) {
        long Limit = -2;
        while (n < Limit) {
            Limit <<= 1;
            Bits++;
        }
    } else {
        long Limit = 2;
        while (n >= Limit) {
            Limit <<= 1;
            Bits++;
        }
    }
    return Bits;
}

/**
 * Append bits to the replay bitstream, flushing full words as needed.
 *
 * @param VInfo  Replay stream to write to.
 * @param v  Value whose low `n` bits are appended to the stream.
 * @param n  Number of bits to append.
 */
static void PutNBits(SVideoInfo *VInfo, long v, Sint32 n) {
    if (n == 0) {
        return;
    }

    Sint32 bitsLeft = VInfo->BitsLeft;
    if (bitsLeft < n) {
        Sint32 WordBits = VideoWordBits;
        n -= bitsLeft;
        Sint32 shift = WordBits - bitsLeft;
        u_long shifted = v << shift;
        v >>= bitsLeft;
        Sint32 bits = VInfo->Bits;
        u_long *pWord = VInfo->pStream;
        bits &= (1 << shift) - 1;
        bits |= shifted;
        VInfo->Bits = bits;
        *pWord = bits;
        pWord++;
        VInfo->pStream = pWord;
        VInfo->Bits = 0;
        VInfo->BitsLeft = WordBits;
        bitsLeft = WordBits;
    }

    Sint32 shift2 = VideoWordBits - bitsLeft;
    VInfo->Bits &= (1 << shift2) - 1;
    VInfo->Bits |= v << shift2;
    VInfo->BitsLeft = bitsLeft - n;
    if (VInfo->BitsLeft == 0) {
        u_long *pWord = VInfo->pStream;
        *pWord = VInfo->Bits;
        pWord++;
        VInfo->pStream = pWord;
        VInfo->Bits = 0;
        VInfo->BitsLeft = VideoWordBits;
    }
}

/**
 * Writes a partly filled accumulator word out to the replay stream and
 * resets the accumulator, so a finished recording ends on a word boundary.
 * Does nothing when the accumulator holds no bits.
 *
 * @param VInfo  Replay stream to flush.
 */
static void FlushBits(SVideoInfo *VInfo) {
    if (VInfo->BitsLeft != VideoWordBits) {
        u_long *pWord = VInfo->pStream;
        *pWord = VInfo->Bits;
        VInfo->pStream = pWord + 1;
        VInfo->Bits = 0;
        VInfo->BitsLeft = VideoWordBits;
    }
}

/**
 * Reads the next `n` bits from the replay stream, least significant bit
 * first, loading the following stream word whenever the current one runs
 * out.
 *
 * @param VInfo  Replay stream to read from.
 * @param n  Number of bits to read.
 * @return The bits read, zero-extended.
 */
static long GetNBitsUnsigned(SVideoInfo *VInfo, Sint32 n) {
    unsigned long res;
    if (VInfo->BitsLeft == 0) {
        VInfo->Bits = *VInfo->pStream++;
        VInfo->BitsLeft = VideoWordBits;
    }
    Sint32 bitsLeft = VInfo->BitsLeft;
    if (bitsLeft >= n) {
        VInfo->BitsLeft = bitsLeft - n;
        res = VInfo->Bits & ((1 << n) - 1);
        VInfo->Bits >>= n;
    } else {
        n -= bitsLeft;
        res = VInfo->Bits & ((1 << bitsLeft) - 1);
        VInfo->Bits = *VInfo->pStream++;
        VInfo->BitsLeft = VideoWordBits - n;
        res |= (VInfo->Bits & ((1 << n) - 1)) << bitsLeft;
        VInfo->Bits >>= n;
    }
    return res;
}

/**
 * Reads an `n`-bit field from the replay stream and sign-extends it.
 *
 * @param VInfo  Replay stream to read from.
 * @param n  Width of the field in bits.
 * @return The field as a signed value.
 */
static long GetNBitsSigned(SVideoInfo *VInfo, Sint32 n) {
    long res = GetNBitsUnsigned(VInfo, n);
    if (res & (1 << (n - 1))) {
        res |= -(1 << n);
    }
    return res;
}

/**
 * Reads a single bit from the replay stream, loading the next stream word
 * when the current one is used up.
 *
 * @param VInfo  Replay stream to read from.
 * @return The bit read, 0 or 1.
 */
static long GetBit(SVideoInfo *VInfo) {
    Sint32 bitsLeft = VInfo->BitsLeft;
    if (bitsLeft == 0) {
        u_long *pWord = VInfo->pStream;
        Sint32 word = *pWord;
        VInfo->pStream = pWord + 1;
        VInfo->BitsLeft = VideoWordBits;
        VInfo->Bits = word;
        bitsLeft = VideoWordBits;
    }
    Sint32 word = VInfo->Bits;
    VInfo->BitsLeft = bitsLeft - 1;
    VInfo->Bits = (Uint32)word >> 1;
    return word & 1;
}

/**
 * Empties the queue of sound commands waiting to be written into the
 * replay stream.
 */
void InitSoundCmdQueue(void) {
    FirstEntry = 0;
    LastEntry = 0;
}

/**
 * Appends a sound command to the ring buffer that PutDataChunk drains into
 * the replay stream, one command per recorded frame.  The buffer holds 30
 * entries and a full buffer is not detected.
 *
 * @param SoundCmdType  Replay sound operation to queue.
 * @param SoundNum  Sound identifier consumed by the queued operation.
 */
void QueueSoundCmd(ESoundCmdType SoundCmdType, Sint32 SoundNum) {
    SoundCmd[LastEntry].SoundCmdType = SoundCmdType;
    SoundCmd[LastEntry].SoundNum = SoundNum;
    LastEntry = (LastEntry + 1) % VideoSoundQueueCapacity;
}

/**
 * Reports whether any sound commands are waiting in the replay sound queue.
 *
 * @return Nonzero when the queue is not empty.
 */
Sint32 HasSoundCmd(void) {
    return FirstEntry != LastEntry;
}

/**
 * Removes the oldest command from the replay sound queue.  The queue must
 * not be empty; check HasSoundCmd first.
 *
 * @param SoundCmdType  Receives the oldest queued operation.
 * @param SoundNum  Receives the oldest queued sound identifier.
 */
void DequeueSoundCmd(ESoundCmdType &SoundCmdType, Sint32 &SoundNum) {
    SoundCmdType = SoundCmd[FirstEntry].SoundCmdType;
    SoundNum = SoundCmd[FirstEntry].SoundNum;
    FirstEntry = (FirstEntry + 1) % VideoSoundQueueCapacity;
}

/**
 * Called by SFX_PlayX for non-looping sound-table entries.  While a replay
 * is being recorded and the game is not paused, queues a play command
 * carrying the value SFX_PlayX passes (three times the table index), which
 * the next recorded frame stores in eight bits; playback hands that value
 * back to SFX_PlayX at volume 0x2000.
 *
 * @param Sound  Offset of the sound's entry in the SFX table: three times its
 *               table index.
 * @param Vol  Volume passed to SFX_PlayX; not recorded.
 * @param PitchOffset  Pitch offset passed to SFX_PlayX; not recorded.
 */
void Video_SFXPlay(Sint32 Sound, Sint16 Vol, Sint32 PitchOffset) {
    if (GVInfo1.VideoMode == VIDEO_RECORD) {
        if (GamePaused == 0) {
            QueueSoundCmd(SFX_PLAY, Sound);
        }
    }
}

/**
 * Clears the pending blood-splat events for both players, so the next
 * recorded frame carries none.
 */
void InitBloodSplat(void) {
    Splat2 = -1;
    Splat1 = -1;
}

/**
 * Record which player's body part should emit a blood splat during video capture.
 *
 * @param pSkater  Skater that was hit; the first skater's splat is kept in
 *                 Splat1 and any other skater's in Splat2.
 * @param BodyPart Body-part index to record for the active player.
 * @param MaxBloodBits Particle count requested by the splat; not recorded.
 */
void Video_BloodSplat(CBruce *pSkater, Sint32 BodyPart, Sint32 MaxBloodBits) {
    if (GVInfo1.VideoMode == VIDEO_RECORD) {
        if (pSkater == MechList) {
            Splat1 = BodyPart;
            return;
        }
        Splat2 = BodyPart;
    }
}

/**
 * Clears the pending trick-object events for both players, so the next
 * recorded frame carries none.
 */
void InitTrickObs(void) {
    TrickOb2 = -1;
    TrickOb1 = -1;
}

/**
 * Opens a highlight window when the skater takes off, remembering the
 * skater's recorded frame count and height.  Does nothing while a window is
 * already open.
 *
 * @param pSkater  Skater whose replay stream supplies the frame count.
 */
void Video_HighlightStart(CBruce *pSkater) {
    SVideoInfo *VInfo;
    if (pSkater == MechList) {
        VInfo = &GVInfo1;
    } else {
        VInfo = &GVInfo2;
    }
    if (HLStartCalled == 0) {
        HLStartCalled = 1;
        HighlightStartFrame = VInfo->NumFrames;
        HighlightStartY = pSkater->mPos.vy;
    }
}

/**
 * Closes the open highlight window when the skater lands or bails, and
 * inserts it into the skater's five best highlights if its score beats one
 * of them, pushing the lowest entry out.  A zero score is replaced by one
 * based on the height change over the window, and any other score gets a
 * height bonus.  An inserted window starts 15 frames early and runs 8 frames
 * past the landing, or 30 past a bail, capped at frame 3599.
 *
 * @param pSkater  Skater whose highlight table is updated.
 * @param Score  Trick score for the window; negative when the skater bailed.
 */
void Video_HighlightEnd(CBruce *pSkater, Sint32 Score) {
    SVideoInfo *VInfo;
    Sint32 WasABail;
    Sint32 i;
    Sint32 j;

    if (pSkater == MechList) {
        VInfo = &GVInfo1;
    } else {
        VInfo = &GVInfo2;
    }

    HLStartCalled = 0;
    HighlightEndFrame = VInfo->NumFrames;
    HighlightEndY = pSkater->mPos.vy;

    WasABail = (Uint32)Score >> 31;
    if (Score < 0) {
        Score = -Score;
    }

    if (Score == 0) {
        Score = (Video_Abs(HighlightEndY - HighlightStartY) << 1) >> 12;
    } else {
        Score += Video_Abs(HighlightEndY - HighlightStartY) >> 13;
    }

    for (i = 0; i < VideoHighlightCount; i++) {
        if (VInfo->Highlights[i].Score < Score) {
            for (j = VideoHighlightCount - 1; i < j; j--) {
                VInfo->Highlights[j] = VInfo->Highlights[j - 1];
            }

            HighlightStartFrame -= 15;
            if (HighlightStartFrame < 0) {
                HighlightStartFrame = 0;
            }

            if (WasABail != 0) {
                HighlightEndFrame += 30;
            } else {
                HighlightEndFrame += 8;
            }
            if (HighlightEndFrame > VideoMaxHighlightFrame) {
                HighlightEndFrame = VideoMaxHighlightFrame;
            }

            VInfo->Highlights[i].FromFrame = HighlightStartFrame;
            VInfo->Highlights[i].ToFrame = HighlightEndFrame;
            VInfo->Highlights[i].Score = Score;
            return;
        }
    }

}

/**
 * Sort recorded highlights by start frame, merge overlapping
 * ranges, and compact the surviving entries back into GVInfo1.
 */
void Video_SortAndMerge(void) {
    SHighlight TempHL[VideoHighlightCount];
    SHighlight NullHL;

    NullHL.Score = 0;
    NullHL.ToFrame = 0;
    NullHL.FromFrame = 0;

    // Phase 1: Extract entries ordered by earliest start frame
    {
        Sint32 i;
        for (i = 0; i < VideoHighlightCount; i++) {
            Sint32 BestFrom;
            Sint32 BestIndex;
            Sint32 j;

            TempHL[i] = NullHL;
            BestFrom = VideoNoEndFrame;
            BestIndex = -1;
            for (j = 0; j < VideoHighlightCount; j++) {
                if (GVInfo1.Highlights[j].ToFrame >=
                    GVInfo1.NumFrames) {
                    GVInfo1.Highlights[j].ToFrame =
                        GVInfo1.NumFrames - 1;
                }
                if (GVInfo1.Highlights[j].Score != 0 &&
                    GVInfo1.Highlights[j].FromFrame < BestFrom) {
                    BestFrom = GVInfo1.Highlights[j].FromFrame;
                    BestIndex = j;
                }
            }

            if (BestIndex != -1) {
                TempHL[i] = GVInfo1.Highlights[BestIndex];
                GVInfo1.Highlights[BestIndex].Score = 0;
            }
        }
    }

    // Phase 2: Merge overlapping/adjacent entries (backward)
    {
        Sint32 i;
        for (i = VideoHighlightCount - 1; i > 0; i--) {
            if (TempHL[i].FromFrame <=
                    TempHL[i - 1].ToFrame + 15 &&
                TempHL[i].FromFrame >
                    TempHL[i - 1].FromFrame) {
                if (TempHL[i - 1].ToFrame <
                    TempHL[i].ToFrame) {
                    TempHL[i - 1].ToFrame = TempHL[i].ToFrame;
                }
                TempHL[i - 1].Score += TempHL[i].Score;
                TempHL[i] = NullHL;
            }
        }
    }

    // Phase 3: Write back compacted entries
    {
        Sint32 i = 0;
        SHighlight *Highlights = GVInfo1.Highlights;
        // Clear every entry of the table while copying the entries that have
        // a score to its front.
        SHighlight *pSource = TempHL;
        Sint32 *pScore = &TempHL[0].Score;
        SHighlight *pClear = Highlights;
        SHighlight *pCompact = Highlights;

        do {
            *pClear = NullHL;
            if (*pScore != 0) {
                *pCompact = *pSource;
                pCompact++;
            }
            pSource++;
            pScore += 2;
            i++;
            pClear++;
        } while (i < VideoHighlightCount);
    }
}

/**
 * Copy replay metadata and the selected skater identities into a video header.
 *
 * Game_Init stores VideoFlags in the first stream when recording starts.
 * This routine leaves that byte and the seven padding bytes untouched.
 * The card and disk writers replace the zero checksum after this call.
 *
 * @param Head  Header to populate.
 * @param SkaterNum  Primary skater index for the recording.
 */
void Video_SetHeader(SVideoHead *Head, Sint32 SkaterNum) {
    SVideoInfo VInfo = SkaterNum != 0 ? GVInfo2 : GVInfo1;

    Sint32 i = 0;
    Head->NumFrames = VInfo.NumFrames;

    do {
        Head->Highlights[i] = VInfo.Highlights[i];
        i++;
    } while (i < VideoHighlightCount);

    Uint16 numPlayers = GNumberOfPlayers;
    CBruce *pSkater = Video_GetBruce(MechList);
    Head->NumSkaters = numPlayers;
    CBruce *pSkater2 = Video_GetNextBruce(MechList);

    switch (SkaterNum) {
    case 0:
        Head->Skater = pSkater->mSkaterType;
        if (pSkater2 != 0) {
            Head->Skater2 = pSkater2->mSkaterType;
        }
        break;
    case 1:
        Head->Skater = pSkater2->mSkaterType;
        if (pSkater2 != 0) {
            Head->Skater2 = pSkater->mSkaterType;
        }
        break;
    }

    Uint16 level = GLevel;
    Uint16 game = GGame;
    Head->Checksum = 0;
    Head->Level = level;
    Head->GGame = game;
}

/**
 * Allocate replay buffers for active video slots.
 */
void Video_InitOnce(void) {
    GVInfo1.pBlockStart = GVInfo1.pStreamStart =
        (u_long *)Mem_New(VideoStreamWords * sizeof(u_long), 1, 1);
    if (GNumberOfPlayers == 2) {
        GVInfo2.pBlockStart = GVInfo2.pStreamStart =
            (u_long *)Mem_New(VideoStreamWords * sizeof(u_long), 1, 1);
    } else {
        GVInfo2.pStreamStart = 0;
        GVInfo2.pBlockStart = 0;
    }
}

/**
 * Level-start hook for the replay system; the body is empty, and the stream
 * buffers are set up by Video_InitOnce.
 */
void Video_Init(void) {
}

/**
 * Fast-forwards playback by decoding `NumFrames` recorded frames for each
 * skater without showing them, running the baddy and environmental-object
 * AI after every frame so the world keeps step with the skaters.  Replay
 * sounds are suppressed while it runs.
 *
 * @param NumFrames  Number of recorded frames to simulate without replay audio.
 */
void Video_SyncObs(Sint32 NumFrames) {
    CBruce *pSkater = Video_GetBruce(MechList);
    ReplaySoundLockout = 1;
    CBruce *pSkater2 = Video_GetNextBruce(MechList);
    Sint32 i;
    for (i = 0; i < NumFrames; i++) {
        Ob_ClearInputFlags(BaddyList);
        Ob_ClearInputFlags(EnvironmentalObjectList);
        GetDataChunk(pSkater, -1);
        if (pSkater2 != 0) {
            GetDataChunk(pSkater2, -1);
        }
        Ob_QuickAI(&EnvironmentalObjectList);
        Ob_AI(&BaddyList);
    }
    ReplaySoundLockout = 0;
}

/**
 * Before highlight number GVideoReplay plays, fast-forwards past the
 * recorded frames leading up to it: from the start of the recording for the
 * first highlight, or from the end of the previous highlight otherwise.
 */
void Video_SyncObsIfNeeded(void) {
    if (GVideoReplay == 1) {
        if (GVInfo1.Highlights[0].FromFrame != 1) {
            Video_SyncObs(GVInfo1.Highlights[0].FromFrame - 1);
        }
    } else {
        Sint32 t1 = GVInfo1.Highlights[GVideoReplay - 1].FromFrame;
        Sint32 t2 = GVInfo1.Highlights[GVideoReplay - 2].ToFrame;
        Video_SyncObs(t1 - t2 - 2);
    }
}

/**
 * Switches both replay streams off.  The stream buffers stay allocated.
 */
void Video_Cleanup(void) {
    GVInfo1.VideoMode = VIDEO_OFF;
    GVInfo2.VideoMode = VIDEO_OFF;
}

/**
 * Initialize the selected skater's replay stream for recording or playback.
 *
 * @param pSkater  Skater whose replay stream is started.
 * @param VMode  Replay mode to enter.
 * @param StartFrame  First playback frame.
 * @param EndFrame  Last playback frame, or VideoNoEndFrame for the stored frame count.
 */
void Video_Start(CBruce *pSkater, EVideoMode VMode, Sint32 StartFrame, Sint32 EndFrame) {
    SVideoInfo *VInfo;
    if (pSkater == MechList) {
        VInfo = &GVInfo1;
    } else {
        VInfo = &GVInfo2;
    }

    HLStartCalled = 0;
    InitSoundCmdQueue();
    InitBloodSplat();
    InitTrickObs();

    VInfo->VideoMode = VMode;

    if (VMode == VIDEO_RECORD) {
        // Recording mode: init bit writer
        {
            Sint32 i = 0;
            Sint32 *pScore = &VInfo->Highlights[0].Score;
            VInfo->NumFrames = 0;
            VInfo->BitsLeft = 32;
            do {
                *pScore = 0;
                i++;
                pScore += 2;
            } while (i < VideoHighlightCount);
        }

        // Clear write buffer
        {
            u_long *pWord = VInfo->pBlockStart;
            VInfo->ReplayHighlight = 0;
            for (Sint32 i = 0; i < VideoStreamWords; i++, pWord++) {
                *pWord = 0;
            }
        }
    } else {
        VInfo->BitsLeft = 0;
    }

    VInfo->Bits = 0;
    VInfo->CurCameraIndex = -1;
    VInfo->OldCameraIndex = -2;
    VInfo->CamXblanks = 0;
    VInfo->NoLOS = 0;
    VInfo->TabuCam = -1;
    VInfo->pStream = VInfo->pStreamStart;
    VInfo->FramesLeft = VInfo->NumFrames;

    if (EndFrame != VideoNoEndFrame) {
        VInfo->FramesLeft = EndFrame - StartFrame + 1;
    }

    Sint32 xblanks = Xblanks;
    VInfo->OldPos.vz = 0;
    VInfo->OldPos.vy = 0;
    VInfo->OldPos.vx = 0;
    VInfo->OldPos2.vz = 0;
    VInfo->OldPos2.vy = 0;
    VInfo->OldPos2.vx = 0;
    VInfo->Euler.vz = 0;
    VInfo->Euler.vy = 0;
    VInfo->Euler.vx = 0;
    VInfo->OldEuler.vz = 0;
    VInfo->OldEuler.vy = 0;
    VInfo->OldEuler.vx = 0;
    VInfo->OldPhysicsState = PHYSICS_ON_GROUND;
    VInfo->OldAnim = 0;
    VInfo->OldFrame = 0;
    VInfo->OldFlipAngle = 0;
    VInfo->PlaybackFrozen = 0;
    VInfo->OldXblanks = xblanks;
    VInfo->Yblanks = xblanks;
    pSkater->mAnim = 0;
    pSkater->mFrame = 0;
    pSkater->mFlipAngle = 0;
    pSkater->BoardOn();
}

/**
 * Ends recording or playback on the skater's replay stream, writing out any
 * partly filled word of a recording, and clears the highlight-replay
 * selection in GVideoReplay.
 *
 * @param pSkater  Skater whose replay stream is stopped.
 */
void Video_Stop(CBruce *pSkater) {
    SVideoInfo *VInfo;
    if (pSkater == MechList) {
        VInfo = &GVInfo1;
    } else {
        VInfo = &GVInfo2;
    }
    if (VInfo->VideoMode == VIDEO_RECORD) {
        FlushBits(VInfo);
    }
    VInfo->VideoMode = VIDEO_OFF;
    GVideoReplay = 0;
}

/**
 * Breaks a skater's rotation matrix down into the X, Y and Z angles stored
 * in the replay stream, each masked to 0-4095 (4096 per full turn).  The
 * matrix's middle column is negated first, the counterpart of the negation
 * GetDataChunk applies after rebuilding the matrix from these angles.
 *
 * @param m  Rotation matrix to convert.
 * @param a  Receives the fixed-point Euler angles.
 */
void Matrix2Euler(MATRIX *m, SVECTOR *a) {
    MATRIX mm = *m;

    // Negate middle column: m[0][1], m[1][1], m[2][1]
    mm.m[0][1] = -mm.m[0][1];
    mm.m[1][1] = -mm.m[1][1];
    mm.m[2][1] = -mm.m[2][1];

    // ratan2(m[0][2], m[2][2]) for Y angle
    Sint32 y = ratan2(mm.m[0][2], mm.m[2][2]) & VideoAngleMask;
    RotMatrixY(-y, &mm);

    // ratan2(-m[1][2], m[2][2]) for X angle
    Sint32 x = ratan2(-mm.m[1][2], mm.m[2][2]) & VideoAngleMask;
    RotMatrixY(-x, &mm);

    // ratan2(m[1][0], m[1][1]) for Z angle
    Sint32 z = ratan2(mm.m[1][0], mm.m[1][1]);

    a->vy = y;
    z &= VideoAngleMask;
    a->vx = x;
    a->vz = z;
}

/**
 * Encodes one frame of the skater into its replay stream: the position as a
 * correction to a straight-line prediction from the two previous positions,
 * the rotation as changes in Euler angle, then the physics state, animation
 * and frame, mirror flag, flip angle, the vertical blanks elapsed since the
 * last frame, and any queued sound, blood-splat or trick-object event.
 * Position, angle and flip changes are written only as wide as they need,
 * behind a prefix code giving the width, and recording stops once the
 * stream buffer is nearly full.
 *
 * @param pSkater  Skater to record.
 */
static void PutDataChunk(CBruce *pSkater) {
    Sint32 i;
    Sint32 bx;
    Sint32 by;
    Sint32 bz;
    Sint32 PredX;
    Sint32 PredY;
    Sint32 PredZ;
    Sint32 DeltaX;
    Sint32 DeltaY;
    Sint32 DeltaZ;
    // Unused vector forms of the prediction and delta.
    CVector PredPos;
    CVector DeltaPos;
    SVideoInfo *VInfo;

    if (pSkater == MechList)
        VInfo = &GVInfo1;
    else
        VInfo = &GVInfo2;

    if (VInfo->pStream + 6 >= VInfo->pStreamStart + VideoStreamWords) {
        Video_Stop(pSkater);
        return;
    }

    VInfo->NumFrames++;

    PredX = (VInfo->OldPos.vx << 1) - VInfo->OldPos2.vx;
    PredY = (VInfo->OldPos.vy << 1) - VInfo->OldPos2.vy;
    PredZ = (VInfo->OldPos.vz << 1) - VInfo->OldPos2.vz;

    DeltaX = (pSkater->mPos.vx >> 12) - PredX;
    DeltaY = (pSkater->mPos.vy >> 12) - PredY;
    DeltaZ = (pSkater->mPos.vz >> 12) - PredZ;

    VInfo->OldPos2 = VInfo->OldPos;
    VInfo->OldPos = pSkater->mPos >> 12;

    bx = BitsRequired(DeltaX);
    by = BitsRequired(DeltaY);
    bz = BitsRequired(DeltaZ);
    if (bx < by)
        bx = by;
    if (bx < bz)
        bx = bz;

    for (i = 0; i < 6 && PosBits[i] < bx; i++) {
    }

    PutNBits(VInfo, PrefixCode[i], PrefixBits[i]);
    PutNBits(VInfo, DeltaX, PosBits[i]);
    PutNBits(VInfo, DeltaY, PosBits[i]);
    PutNBits(VInfo, DeltaZ, PosBits[i]);

    Matrix2Euler(&pSkater->mRotationMatrix, &VInfo->Euler);

    VInfo->Euler.vx &= VideoAngleMask;
    DeltaX = (VInfo->Euler.vx - VInfo->OldEuler.vx + VideoAngleWrapBias) &
        VideoAngleMask;
    VInfo->Euler.vy &= VideoAngleMask;
    DeltaY = (VInfo->Euler.vy - VInfo->OldEuler.vy + VideoAngleWrapBias) &
        VideoAngleMask;
    VInfo->Euler.vz &= VideoAngleMask;
    DeltaZ = (VInfo->Euler.vz - VInfo->OldEuler.vz + VideoAngleWrapBias) &
        VideoAngleMask;

    if (DeltaX >= VideoHalfTurn)
        DeltaX -= VideoFullTurn;
    if (DeltaY >= VideoHalfTurn)
        DeltaY -= VideoFullTurn;
    if (DeltaZ >= VideoHalfTurn)
        DeltaZ -= VideoFullTurn;

    VInfo->OldEuler = VInfo->Euler;

    bx = BitsRequired(DeltaX);
    by = BitsRequired(DeltaY);
    bz = BitsRequired(DeltaZ);
    if (bx < by)
        bx = by;
    if (bx < bz)
        bx = bz;

    for (i = 0; i < 6 && EulerBits[i] < bx; i++) {
    }

    PutNBits(VInfo, PrefixCode[i], PrefixBits[i]);
    PutNBits(VInfo, DeltaX, EulerBits[i]);
    PutNBits(VInfo, DeltaY, EulerBits[i]);
    PutNBits(VInfo, DeltaZ, EulerBits[i]);

    if (pSkater->mPhysicsState == VInfo->OldPhysicsState)
        PutNBits(VInfo, 0, 1);
    else
        PutNBits(VInfo, (pSkater->mPhysicsState << 1) | 1, 5);
    VInfo->OldPhysicsState = pSkater->mPhysicsState;

    if (pSkater->mAnim == VInfo->OldAnim)
        PutNBits(VInfo, 0, 1);
    else
        PutNBits(VInfo, (pSkater->mAnim << 1) | 1, 9);
    VInfo->OldAnim = pSkater->mAnim;

    DeltaX = pSkater->mFrame - VInfo->OldFrame;
    if ((Uint32)DeltaX < 4)
        PutNBits(VInfo, DeltaX << 1, 3);
    else
        PutNBits(VInfo, (pSkater->mFrame << 1) | 1, 9);
    VInfo->OldFrame = pSkater->mFrame;

    PutNBits(VInfo, (pSkater->mExtraFlags & CSuper::Mirrored) != 0, 1);

    if (pSkater->mFlipNum == 0) {
        PutNBits(VInfo, 0, 1);
        VInfo->OldFlipAngle = 0;
        VInfo->FlipAngleDelta = 0;
    } else {
        PutNBits(VInfo, 1, 1);
        Sint32 Delta = pSkater->mFlipAngle -
                    (VInfo->OldFlipAngle + VInfo->FlipAngleDelta);
        Sint32 Bits = 0;
        if (Delta != 0)
            Bits = BitsRequired(Delta);

        for (i = 0; i < 6 && FlipAngleBits[i] < Bits; i++) {
        }

        PutNBits(VInfo, PrefixCode[i], PrefixBits[i]);
        PutNBits(VInfo, Delta, FlipAngleBits[i]);
        VInfo->OldFlipAngle = pSkater->mFlipAngle;
        VInfo->FlipAngleDelta = Delta;
    }

    DeltaX = Xblanks - VInfo->OldXblanks;
    if (DeltaX >= 6) {
        VInfo->OldXblanks = Xblanks + 5;
        VInfo->OldXblanks -= DeltaX;
        DeltaX = 5;
    } else {
        VInfo->OldXblanks = Xblanks;
    }
    PutNBits(VInfo, DeltaX - 2, 2);

    // Sound command encoding
    if (HasSoundCmd()) {
        PutNBits(VInfo, 1, 1);
        ESoundCmdType SoundCmdType;
        Sint32 SoundNum;
        DequeueSoundCmd(SoundCmdType, SoundNum);
        if (SoundCmdType == SFX_PLAY) {
            PutNBits(VInfo, 1, 1);
            PutNBits(VInfo, SoundNum, 8);
        } else if (SoundCmdType == SFX_STOP) {
            PutNBits(VInfo, 0, 1);
            PutNBits(VInfo, SoundNum, 8);
        }
    } else {
        PutNBits(VInfo, 0, 1);
    }

    if (Splat1 != -1 || Splat2 != -1 ||
        TrickOb1 != -1 || TrickOb2 != -1) {
        PutNBits(VInfo, 1, 1);

        if (pSkater == MechList) {
            if (Splat1 != -1) {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, Splat1, ReplaySplatHookBits);
                Splat1 = -1;
            } else {
                PutNBits(VInfo, 0, 1);
            }
        } else {
            if (Splat2 != -1) {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, Splat2, ReplaySplatHookBits);
                Splat2 = -1;
            } else {
                PutNBits(VInfo, 0, 1);
            }
        }

        if (pSkater == MechList) {
            if (TrickOb1 != -1) {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, TrickOb1, 8);
                TrickOb1 = -1;
            } else {
                PutNBits(VInfo, 0, 1);
            }
        } else {
            if (TrickOb2 != -1) {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, TrickOb2, 8);
                TrickOb2 = -1;
            } else {
                PutNBits(VInfo, 0, 1);
            }
        }
    } else {
        PutNBits(VInfo, 0, 1);
    }
}

/**
 * Records the skater's state for this frame into its replay stream, or
 * stops recording once the run has ended (GState is 1).
 *
 * @param pSkater  Skater being recorded.
 */
void Video_Record(CBruce *pSkater) {
    if (GState == 1) {
        Video_Stop(pSkater);
    } else {
        PutDataChunk(pSkater);
    }
}

/**
 * Decodes the skater's next frame from its replay stream and applies it:
 * position and velocity, rotation, physics state, animation and frame,
 * mirror flag, flip angle, sounds, blood splats and trick-object hits.  It
 * also re-runs trigger zones and power-up pickups along the path moved this
 * frame, and shows or hides the board to suit the animation.  A displayed
 * frame also rebuilds the skater's orientation and waits out the recorded
 * vertical blanks; a skipped frame does neither.
 *
 * @param pSkater  Skater to update.
 * @param NChunks  1 for a displayed frame; any other value (-1 while
 *                 fast-forwarding) skips the orientation rebuild and frame
 *                 pacing and resets the frame clock to Xblanks.
 */
static void GetDataChunk(CBruce *pSkater, Sint32 NChunks) {
    Sint32 i;
    Sint32 DeltaX;
    Sint32 DeltaY;
    Sint32 DeltaZ;
    SVideoInfo *VInfo;

    if (pSkater == MechList)
        VInfo = &GVInfo1;
    else
        VInfo = &GVInfo2;

    {
    pSkater->mOldPos = pSkater->mPos;

    for (i = 0; i < 6; i++) {
        if (!GetBit(VInfo))
            break;
    }

    pSkater->mPos.vx =
        (VInfo->OldPos.vx << 1) - VInfo->OldPos2.vx +
        GetNBitsSigned(VInfo, PosBits[i]);
    pSkater->mPos.vy =
        (VInfo->OldPos.vy << 1) - VInfo->OldPos2.vy +
        GetNBitsSigned(VInfo, PosBits[i]);
    pSkater->mPos.vz =
        (VInfo->OldPos.vz << 1) - VInfo->OldPos2.vz +
        GetNBitsSigned(VInfo, PosBits[i]);

    VInfo->OldPos2 = VInfo->OldPos;
    VInfo->OldPos = pSkater->mPos;
    pSkater->mPos <<= 12;
    pSkater->mVel = pSkater->mPos -
                                      pSkater->mOldPos;

    for (i = 0; i < 6; i++) {
        if (!GetBit(VInfo))
            break;
    }

    DeltaX = GetNBitsSigned(VInfo, EulerBits[i]) & VideoAngleMask;
    DeltaY = GetNBitsSigned(VInfo, EulerBits[i]) & VideoAngleMask;
    DeltaZ = GetNBitsSigned(VInfo, EulerBits[i]) & VideoAngleMask;
    VInfo->Euler.vx =
        (VInfo->OldEuler.vx + DeltaX + VideoAngleWrapBias) & VideoAngleMask;
    VInfo->Euler.vy =
        (VInfo->OldEuler.vy + DeltaY + VideoAngleWrapBias) & VideoAngleMask;
    VInfo->Euler.vz =
        (VInfo->OldEuler.vz + DeltaZ + VideoAngleWrapBias) & VideoAngleMask;
    VInfo->OldEuler = VInfo->Euler;

    if (NChunks == 1) {
        RotMatrixYXZ_gte(&VInfo->Euler, &pSkater->mRotationMatrix);
        pSkater->mRotationMatrix.m[0][1] =
            -pSkater->mRotationMatrix.m[0][1];
        pSkater->mRotationMatrix.m[1][1] =
            -pSkater->mRotationMatrix.m[1][1];
        pSkater->mRotationMatrix.m[2][1] =
            -pSkater->mRotationMatrix.m[2][1];
        pSkater->FRUVectorsFromRotMatrix();
        M3d_BuildTransform(pSkater);
    }

    if (GetBit(VInfo) == 1)
        pSkater->mPhysicsState =
            (EPhysicsState)GetNBitsUnsigned(VInfo, 4);

    if (GetBit(VInfo) == 1)
        pSkater->mAnim =
            GetNBitsUnsigned(VInfo, 8);
    VInfo->OldAnim = pSkater->mAnim;

    if (!GetBit(VInfo))
        pSkater->mFrame =
            VInfo->OldFrame +
            GetNBitsUnsigned(VInfo, 2);
    else
        pSkater->mFrame =
            GetNBitsUnsigned(VInfo, 8);
    VInfo->OldFrame = pSkater->mFrame;

    if (GetBit(VInfo))
        pSkater->mExtraFlags |= CSuper::Mirrored;
    else
        pSkater->mExtraFlags &= ~CSuper::Mirrored;

    // Decode the compressed flip state.
    if (!GetBit(VInfo)) {
        VInfo->OldFlipAngle = 0;
        VInfo->FlipAngleDelta = 0;
        pSkater->mFlipAngle = 0;
        pSkater->mFlipNum = 0;
    } else {
        pSkater->mFlipNum = 1000;
        for (i = 0; i < 6; i++) {
            if (!GetBit(VInfo))
                break;
        }

        if (FlipAngleBits[i]) {
            Sint32 Delta = GetNBitsSigned(VInfo, FlipAngleBits[i]);
            pSkater->mFlipAngle =
                VInfo->OldFlipAngle + VInfo->FlipAngleDelta + Delta;
            VInfo->OldFlipAngle = pSkater->mFlipAngle;
            VInfo->FlipAngleDelta = Delta;
        }
    }

    VInfo->Yblanks +=
        2 + GetNBitsUnsigned(VInfo, 2);
    if (NChunks == 1) {
        Sint32 Delta = VInfo->Yblanks - Xblanks;
        for (i = 0; i < Delta; i++)
            VSync(0);
    }

    // Read sound command
    if (GetBit(VInfo)) {
        if (GetBit(VInfo)) {
            Sint32 SoundNum =
                GetNBitsUnsigned(VInfo, 8);
            if (!ReplaySoundLockout)
                SFX_PlayX(SoundNum, 0x2000, 0);
        } else {
            Sint32 SoundNum =
                GetNBitsUnsigned(VInfo, 8);
            if (!ReplaySoundLockout)
                SFX_Stop(SoundNum);
        }
    }

    // Replay blood-splat and trick-object events.
    if (GetBit(VInfo)) {
        // The stream omits the live particle limit, even after a vehicle hit.
        if (GetBit(VInfo))
            pSkater->BloodSplat(
                GetNBitsUnsigned(VInfo, ReplaySplatHookBits),
                DefaultBloodSplatLimit);

        // Read trick-object hit
        if (GetBit(VInfo)) {
            Sint32 TrickObIndex =
                GetNBitsUnsigned(VInfo, 8);
            CTrickOb *pTrickOb = TrickObList;
            for (Sint32 i = 0; i < TrickObIndex; i++)
                pTrickOb = pTrickOb->mpNext;

            pTrickOb->mpItem =
                Spool_FindEnviroItem(pTrickOb->mChecksum);
            pTrickOb->mpItem->Flags |= 0x400;
            pTrickOb->mpItem->RGB = 0x202020;
            pTrickOb->mState = 1;
            if (pSkater == MechList)
                pTrickOb->mPlayer = 1;
            else
                pTrickOb->mPlayer = 2;
            TrickPlayer = pTrickOb->mPlayer;
            Trig_SendPulse(Trig_GetLinksPointer(pTrickOb->mNode));
        }
    }

    // Replay trigger and power-up crossings along a non-zero previous path.
    if (VInfo->OldPos2.vx || VInfo->OldPos2.vy || VInfo->OldPos2.vz) {
        SLineInfo LInfo;
        Sint32 Player;
        CVector nearest;
        CVector Start;
        CVector End;

        LInfo.StartCoords.vx = VInfo->OldPos2.vx << 12;
        LInfo.StartCoords.vy = VInfo->OldPos2.vy << 12;
        LInfo.StartCoords.vz = VInfo->OldPos2.vz << 12;
        LInfo.EndCoords.vx = VInfo->OldPos.vx << 12;
        LInfo.EndCoords.vy = VInfo->OldPos.vy << 12;
        LInfo.EndCoords.vz = VInfo->OldPos.vz << 12;
        M3dColij_InitLineInfo(&LInfo);

        Player = pSkater->mIndex + 1;
        LInfo.RecordTriggerZoneHits = 1;
        Trig_ResetCPCollisionFlags(Player);
        pCurrentPlayer = pSkater;
        M3dZone_LineToItem(&LInfo, 1);
        pCurrentPlayer = 0;
        Trig_ResetCPExecutedFlags(Player);

        Start.vx = VInfo->OldPos2.vx << 12;
        Start.vy = VInfo->OldPos2.vy << 12;
        Start.vz = VInfo->OldPos2.vz << 12;
        End.vx = VInfo->OldPos.vx << 12;
        End.vy = VInfo->OldPos.vy << 12;
        End.vz = VInfo->OldPos.vz << 12;

        Video_CollectBody(
            M3dColij_LineToSphere(
                Start, End, nearest, PowerUpList, 0, 4096));
    }

    switch (pSkater->mAnim) {
    case 0x2c:
    case 0x2e:
    case 0x37:
        pSkater->BoardOff();
        break;
    case 0x36:
        if (pSkater->mFrame < 112)
            pSkater->BoardOff();
        else
            pSkater->BoardOn();
        break;
    default:
        pSkater->BoardOn();
        break;
    }
    }

    if (NChunks != 1)
        VInfo->Yblanks = Xblanks;
}

/**
 * Plays back one frame of the skater's replay: picks the replay camera,
 * applies the next recorded frame, and updates grind sparks, shadow, glow,
 * platform bounce and water.  When the current stretch runs out, a highlight
 * reel moves on to its next highlight; otherwise playback stops and the
 * replay menu opens (not for the second skater of a two-player game).
 * During the end-of-heat screens the whole recording loops instead.
 *
 * @param pSkater  Skater being played back.
 */
void Video_Playback(CBruce *pSkater) {
    SVideoInfo *VInfo;
    Sint32 IsAGrind;
    CSVector Angles;
    CSVector cone;
    CVector SparkPos;

    CamPt_SetClosestCamera(pSkater);

    if (pSkater == MechList) {
        VInfo = &GVInfo1;
    } else {
        VInfo = &GVInfo2;
    }

    if ((Status == STATUS_ENDHEATREPLAY || Status == STATUS_ENDHEATLADDER ||
         Status == STATUS_ENDHEATJUDGES) && VInfo->FramesLeft == 0) {
        RestartCompFrig();
        Video_Start(pSkater, VIDEO_PLAYBACK, 1, VideoNoEndFrame);
    }

    if (VInfo->FramesLeft != 0) {
        GetDataChunk(pSkater, 1);
        VInfo->FramesLeft = VInfo->FramesLeft - 1;

        // Magnitude of the velocity across the skater's facing direction.
        IsAGrind =
            (Mips_DotProd2(-pSkater->mFront.vz,
                 pSkater->mVel.vx, pSkater->mFront.vx,
                 pSkater->mVel.vz) ^
             (Mips_DotProd2(-pSkater->mFront.vz,
                  pSkater->mVel.vx, pSkater->mFront.vx,
                  pSkater->mVel.vz) >> 31)) -
            (Mips_DotProd2(-pSkater->mFront.vz,
                 pSkater->mVel.vx, pSkater->mFront.vx,
                 pSkater->mVel.vz) >> 31) < 40000;

        if (pSkater->mPhysicsState == PHYSICS_ON_RAIL &&
            (IsAGrind || pSkater->mAnim == 58) && BitCount < 200) {
            Sint32 _x = VInfo->Euler.vx;
            Sint32 _y = VInfo->Euler.vy;
            Sint32 _z = VInfo->Euler.vz;
            Angles.vx = _x;
            Angles.vy = _y;
            Angles.vz = _z;
            Bit_SetSparkTrajectory(Angles);
            cone.vx = 450;
            cone.vy = 900;
            cone.vz = 0;
            Bit_SetSparkTrajectoryCone(cone);
            UseCacheForBits = 0;
            SparkPos.vz = 0;
            SparkPos.vx = 0;
            SparkPos.vy = 25 * ONE;


            for (Sint32 i = 0; i < 9; i++) {
                new CGrindSpark(pSkater, SparkPos, -40, ONE, 5);
            }

            UseCacheForBits = 1;
        }

        // The shadow is found again unless the skater is on the ground at
        // about the height of the last search.
        if (pSkater->mPhysicsState != PHYSICS_ON_GROUND ||
            Video_Abs(pSkater->mPos.vy - pSkater->mLastShadowCheckHeight) >= 65) {
            pSkater->mLastShadowCheckHeight = pSkater->mPos.vy;
            pSkater->DoShadowCheck();
        } else {
            pSkater->mShadowPos.vx = pSkater->mPos.vx;
            pSkater->mShadowPos.vz = pSkater->mPos.vz;
        }

        pSkater->GlowUpdate();
        Platform_HandleBounce(pSkater);
        pSkater->HandleWater();
    } else {
        Sint32 ReplayHighlight = VInfo->ReplayHighlight;
        if (ReplayHighlight > 0 && ReplayHighlight < VideoHighlightCount &&
            VInfo->Highlights[ReplayHighlight].Score != 0) {
            Sint32 EndFrame = VInfo->Highlights[ReplayHighlight].ToFrame;
            Sint32 StartFrame = VInfo->Highlights[ReplayHighlight].FromFrame;
            if (EndFrame != VideoNoEndFrame) {
                VInfo->FramesLeft = EndFrame - StartFrame + 1;
            }
            GVideoReplay = GVideoReplay + 1;
            VInfo->ReplayHighlight = ReplayHighlight + 1;
            Video_SyncObsIfNeeded();
        } else {
            Video_Stop(pSkater);
            if (GNumberOfPlayers == 1 || pSkater == MechList) {
                Front_SwitchOnVideoScreen();
            }
        }
    }
}

/**
 * During the automatic demo, treat a button press on either pad as X,
 * except for Start. In replay mode Square pauses the action and music
 * outside the end-of-heat screens. While paused, holding Circle advances
 * one frame every seven updates and Triangle every two. The two buttons
 * share a countdown and Circle takes priority.
 */
void Video_HandleStepping(void) {
    if (GVInfo1.VideoMode != VIDEO_PLAYBACK || DemoTimer == 0) {
        if (DemoTimer != 0)
            return;

        for (Sint32 p = 0; p < 2; p++) {
            if (Pad[p].Triangle.Triggered || Pad[p].Square.Triggered ||
                Pad[p].LeftOne.Triggered || Pad[p].LeftTwo.Triggered ||
                Pad[p].RightOne.Triggered || Pad[p].RightTwo.Triggered ||
                Pad[p].Left.Triggered || Pad[p].Right.Triggered ||
                Pad[p].Up.Triggered || Pad[p].Down.Triggered ||
                Pad[p].Circle.Triggered || Pad[p].Select.Triggered) {
                Pad[p].X.Triggered = 1;
            }
        }
        return;
    }

    if (Status == STATUS_ENDHEATREPLAY || Status == STATUS_ENDHEATLADDER ||
        Status == STATUS_ENDHEATJUDGES)
        return;

    if (Pad[0].Square.Triggered ||
        (GNumberOfPlayers == 2 && Pad[1].Square.Triggered)) {
        Pad[0].Square.Triggered = 0;
        Pad[1].Square.Triggered = 0;
        GVInfo1.PlaybackFrozen ^= 1;
        GameFrozen = GVInfo1.PlaybackFrozen;
        MusicStopped = GVInfo1.PlaybackFrozen;
    }

    if (GVInfo1.PlaybackFrozen) {
        static Sint32 RepeatDelay = 0;
        GameFrozen = 1;

        if (Pad[0].Circle.Pressed ||
            (GNumberOfPlayers == 2 && Pad[1].Circle.Pressed)) {
            if (RepeatDelay != 0) {
                RepeatDelay--;
                return;
            }
            RepeatDelay = CircleRepeatDelay;
            GameFrozen = 0;
        } else if (Pad[0].Triangle.Pressed ||
                   (GNumberOfPlayers == 2 && Pad[1].Triangle.Pressed)) {
            if (RepeatDelay != 0) {
                RepeatDelay--;
                return;
            }
            RepeatDelay = TriangleRepeatDelay;
            GameFrozen = 0;
        } else {
            RepeatDelay = 0;
        }
    }
}

// _GLOBAL_.I.ReplaySoundLockout is the static initializer for ReplaySoundLockout.
