// VIDEO.cpp -- Replay recording and playback: the compressed per-frame skater
// stream, sound and event queues, highlights and paused-replay stepping.

#include "TYPES.h"
#include "VIDEO.h"
#include "MAIN.h"
#include "BADDY.h"
#include "MECH.h"
#include "UTILS.h"

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>
#include "globals.h"
#include "EPHYSICSSTATE.h"
#include "CARD.h"
#include "SVIDEOINFO.h"

#include "BIT.h"
#include "DEMOTIMER.h"
#include "CAREER.h"
#include "MEMCARD.h"
#include "PLAYERS.h"
#include "RFRONT.h"
#include "SKATERANIMS.h"
#include "STATS.h"
#include "PHYSICS.h"
#include "BODYLISTS.h"
#include "GLEVEL.h"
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

#include "TRICKOBLIST.h"

#include "CVECTOROPS.h"
#include "SFX.h"
#include "M3DZONE.h"
#include "M3DMATHS.h"
#include "PAD.h"
#include "PLATFORM.h"
#include "VIDEOINFO.h"
#include "REPLAYSOUNDLOCKOUT.h"

/** What a sound command of the replay does. */
enum ESoundCmdType {
    SFX_EMPTY = 0,
    SFX_PLAY = 1,
    SFX_STOP = 2,
};

/** One sound to start or stop on a recorded frame. */
struct SSoundCmd
{
    ESoundCmdType SoundCmdType;
    Sint32 SoundNum;
};

/** Sizes and limits of the replay stream. */
enum {
    VideoWordBits = 32,
    /** Words before the stream: the header of a memory card file and the replay header. */
    VideoPrefixWords = 128,
    VideoHeaderWords = sizeof(SVideoHead) / sizeof(u_long),
    VideoMaxHighlightFrame = 3599,
    /** Words that must be left in the stream for one more frame. */
    VideoFrameWords = 6,
    /** Frames that a highlight begins before the jump, and goes on after a landing or a bail. */
    HighlightLeadFrames = 15,
    HighlightLandFrames = 8,
    HighlightBailFrames = 30,
    /** Frames Circle and Triangle wait before they step the paused replay again. */
    CircleRepeatDelay = 6,
    TriangleRepeatDelay = 1,
    /** Four turns, added so that an angle is positive before it is masked. */
    VideoAngleWrapBias = 4 * FullTurn
};

/** Sound commands that can wait to be recorded. */
enum { NUM_SOUND_CMDS = 30 };

/** A highlight that starts at most this many frames after the end of the one before is joined to it. */
enum { MERGE_WINDOW = 15 };

/** Set while a replay is fast-forwarded, so that it makes no sound. */
Sint32 ReplaySoundLockout = 0;

/** Replay stream state for the first skater. */
SVideoInfo GVInfo1;

/** Replay stream state for the second skater in a two-player game. */
SVideoInfo GVInfo2;

/** How many prefix codes there are, and the bits of the longest, which needs no zero at its end. */
enum { HUFF_LEVELS = 7, MAX_HUFF_BITS = HUFF_LEVELS - 1 };

/** Position-delta widths selected by the replay prefix code. */
static Sint32 PosBits[HUFF_LEVELS] = {3, 4, 5, 7, 8, 16, 20};

/** Euler-angle widths selected by the replay prefix code. */
static Sint32 EulerBits[HUFF_LEVELS] = {2, 4, 5, 6, 7, 9, 12};

/** Board-flip widths selected by the replay prefix code. */
static Sint32 FlipAngleBits[HUFF_LEVELS] = {0, 6, 7, 8, 12, -1, -1};

/** Variable-length prefix values used by replay compression. */
static Sint32 PrefixCode[HUFF_LEVELS] = {0, 1, 3, 7, 15, 31, 63};

/** Bit lengths for each replay prefix value. */
static Sint32 PrefixBits[HUFF_LEVELS] = {1, 2, 3, 4, 5, 6, 6};

/** Ring buffer of sound commands embedded in a replay stream. */
SSoundCmd SoundCmd[NUM_SOUND_CMDS] = {};

/** What is played back: 0 for nothing, -1 for the whole replay, or the number of a highlight. */
Sint32 GVideoReplay = 0;

/** Whether a highlight window is open. */
Sint32 HLStartCalled = 0;

/** Oldest sound command in the ring, and the place of the next one. */
Sint32 FirstEntry;
Sint32 LastEntry;

/** Width of a recorded skater hook index. */
static const Sint32 ReplaySplatHookBits = 2;

/** Widths of a recorded physics state, animation and frame, and of a step to one of the next frames. */
static const Sint32 ReplayStateBits = 4;
static const Sint32 ReplayAnimBits = 8;
static const Sint32 ReplayFrameBits = 8;
static const Sint32 ReplayFrameStepBits = 2;

/** Width of the vertical blanks a frame took, and the fewest and most that it can record. */
static const Sint32 ReplayBlankBits = 2;
static const Sint32 ReplayMinBlanks = 2;
static const Sint32 ReplayMaxBlanks = 5;

/** Turns of the board while a replay shows it flipping. Their number is not recorded. */
static const Sint32 ReplayFlipNum = 1000;

/** Values of the splats and trick objects below when there is none. */
enum { NoSplat = -1, NoTrickOb = -1 };

/** How GetDataChunk is called: for a frame that is shown, or one that is only passed. */
enum { ShowFrame = 1, SkipFrame = -1 };

/** Widths of a recorded sound number and trick-object index. */
static const Sint32 NUM_SFX_BITS = 9;
static const Sint32 ReplayTrickObBits = 9;

/** Body parts of the two skaters that bleed on the next recorded frame, or NoSplat. */
Sint32 Splat1;
Sint32 Splat2;

/** Trick objects the two skaters used since the last recorded frame, or NoTrickOb. */
Sint32 TrickOb1;
Sint32 TrickOb2;

/** Frames and heights at which the highlight window opened and closed. */
Sint32 HighlightStartFrame;
Sint32 HighlightEndFrame;
Sint32 HighlightStartY;
Sint32 HighlightEndY;

static void GetDataChunk(CBruce *pSkater, Sint32 NChunks);

/**
 * Returns the number of bits needed to store a value as a signed
 * two's-complement field, never fewer than two.
 *
 * @param n  Value to be stored.
 * @return Signed field width in bits.
 */
static long BitsRequired(long n)
{
    long Limit;
    long Bits = 2;

    if (n < 0)
    {
        Limit = -2;
        while (n < Limit)
        {
            Limit <<= 1;
            Bits++;
        }
    }
    else
    {
        Limit = 2;
        while (n >= Limit)
        {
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
static void PutNBits(SVideoInfo *VInfo, long v, Sint32 n)
{
    if (n == 0)
    {
        return;
    }

    if (VInfo->BitsLeft < n)
    {
        n -= VInfo->BitsLeft;
        VInfo->Bits &= (1 << (VideoWordBits - VInfo->BitsLeft)) - 1;
        VInfo->Bits |= v << (VideoWordBits - VInfo->BitsLeft);
        v >>= VInfo->BitsLeft;
        *VInfo->pStream++ = VInfo->Bits;
        VInfo->Bits = 0;
        VInfo->BitsLeft = VideoWordBits;
    }

    VInfo->Bits &= (1 << (VideoWordBits - VInfo->BitsLeft)) - 1;
    VInfo->Bits |= v << (VideoWordBits - VInfo->BitsLeft);
    VInfo->BitsLeft -= n;
    if (VInfo->BitsLeft == 0)
    {
        *VInfo->pStream++ = VInfo->Bits;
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
static void FlushBits(SVideoInfo *VInfo)
{
    if (VInfo->BitsLeft != VideoWordBits)
    {
        *VInfo->pStream++ = VInfo->Bits;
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
static long GetNBitsUnsigned(SVideoInfo *VInfo, Sint32 n)
{
    unsigned long res;
    if (VInfo->BitsLeft == 0)
    {
        VInfo->Bits = *VInfo->pStream++;
        VInfo->BitsLeft = VideoWordBits;
    }
    Sint32 bitsLeft = VInfo->BitsLeft;
    if (bitsLeft >= n)
    {
        VInfo->BitsLeft = bitsLeft - n;
        res = VInfo->Bits & ((1 << n) - 1);
        VInfo->Bits >>= n;
    }
    else
    {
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
static long GetNBitsSigned(SVideoInfo *VInfo, Sint32 n)
{
    long res = GetNBitsUnsigned(VInfo, n);
    if (res & (1 << (n - 1)))
    {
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
static long GetBit(SVideoInfo *VInfo)
{
    if (VInfo->BitsLeft == 0)
    {
        VInfo->Bits = *VInfo->pStream++;
        VInfo->BitsLeft = VideoWordBits;
    }
    long res = VInfo->Bits & 1;
    VInfo->BitsLeft--;
    VInfo->Bits >>= 1;
    return res;
}

/**
 * Empties the queue of sound commands waiting to be written into the
 * replay stream.
 */
void InitSoundCmdQueue(void)
{
    FirstEntry = 0;
    LastEntry = 0;
}

/**
 * Appends a sound command to the ring buffer that PutDataChunk drains into the
 * replay stream, one command per recorded frame. The buffer holds
 * NUM_SOUND_CMDS entries and a full buffer is not detected.
 *
 * @param SoundCmdType Replay sound operation to queue.
 * @param SoundNum Sound identifier consumed by the queued operation.
 */
void QueueSoundCmd(ESoundCmdType SoundCmdType, Sint32 SoundNum)
{
    SoundCmd[LastEntry].SoundCmdType = SoundCmdType;
    SoundCmd[LastEntry].SoundNum = SoundNum;
    LastEntry = (LastEntry + 1) % NUM_SOUND_CMDS;
}

/**
 * Reports whether any sound commands are waiting in the replay sound queue.
 *
 * @return Nonzero when the queue is not empty.
 */
Sint32 HasSoundCmd(void)
{
    return FirstEntry != LastEntry;
}

/**
 * Removes the oldest command from the replay sound queue.  The queue must
 * not be empty; check HasSoundCmd first.
 *
 * @param SoundCmdType  Receives the oldest queued operation.
 * @param SoundNum  Receives the oldest queued sound identifier.
 */
void DequeueSoundCmd(ESoundCmdType &SoundCmdType, Sint32 &SoundNum)
{
    SoundCmdType = SoundCmd[FirstEntry].SoundCmdType;
    SoundNum = SoundCmd[FirstEntry].SoundNum;
    FirstEntry = (FirstEntry + 1) % NUM_SOUND_CMDS;
}

/**
 * Called by SFX_PlayX for non-looping sound-table entries.  While a replay
 * is being recorded and the game is not paused, queues a play command for the
 * next recorded frame.  Playback plays the sound at half of the full volume.
 *
 * @param Sound  Number of the sound, without its option flags.
 * @param Vol  Volume passed to SFX_PlayX; not recorded.
 * @param PitchOffset  Pitch offset passed to SFX_PlayX; not recorded.
 */
void Video_SFXPlay(Sint32 Sound, Sint16 Vol, Sint32 PitchOffset)
{
    if (GVInfo1.VideoMode == VIDEO_RECORD)
    {
        if (GamePaused == 0)
        {
            QueueSoundCmd(SFX_PLAY, Sound);
        }
    }
}

/**
 * Clears the pending blood-splat events for both players, so the next
 * recorded frame carries none.
 */
void InitBloodSplat(void)
{
    Splat2 = NoSplat;
    Splat1 = NoSplat;
}

/**
 * Record which player's body part should emit a blood splat during video capture.
 *
 * @param pSkater  Skater that was hit; the first skater's splat is kept in
 *                 Splat1 and any other skater's in Splat2.
 * @param BodyPart Body-part index to record for the active player.
 * @param MaxBloodBits Particle count requested by the splat; not recorded.
 */
void Video_BloodSplat(CBruce *pSkater, Sint32 BodyPart, Sint32 MaxBloodBits)
{
    if (GVInfo1.VideoMode == VIDEO_RECORD)
    {
        if (pSkater == GSkater[0])
        {
            Splat1 = BodyPart;
        }
        else
        {
            Splat2 = BodyPart;
        }
    }
}

/**
 * Clears the pending trick-object events for both players, so the next
 * recorded frame carries none.
 */
void InitTrickObs(void)
{
    TrickOb2 = NoTrickOb;
    TrickOb1 = NoTrickOb;
}

/**
 * Records the trick object a player has just tricked on, for the next frame
 * of the replay stream.
 *
 * @param Skater  1 for the first player, 2 for the second.
 * @param TrickObIndex  Position of the trick object in the trick-object list.
 */
void Video_TrickOb(Sint32 Skater, Sint32 TrickObIndex)
{
    if (GVInfo1.VideoMode == VIDEO_RECORD)
    {
        switch (Skater)
        {
        case 1: TrickOb1 = TrickObIndex; break;
        case 2: TrickOb2 = TrickObIndex; break;
        }
    }
}

/**
 * Opens a highlight window when the skater takes off, remembering the
 * skater's recorded frame count and height.  Does nothing while a window is
 * already open.
 *
 * @param pSkater  Skater whose replay stream supplies the frame count.
 */
void Video_HighlightStart(CBruce *pSkater)
{
    SVideoInfo *VInfo;
    if (pSkater == GSkater[0])
    {
        VInfo = &GVInfo1;
    }
    else
    {
        VInfo = &GVInfo2;
    }
    if (HLStartCalled == 0)
    {
        HLStartCalled = 1;
        HighlightStartFrame = VInfo->NumFrames;
        HighlightStartY = pSkater->mPos.vy;
    }
}

/**
 * Closes the open highlight window when the skater lands or bails, and
 * inserts it into the skater's five best highlights if its score beats one
 * of them, pushing the lowest entry out.  A zero score is replaced by twice the
 * height change over the window, and any other score gets half of it as a bonus.
 * An inserted window starts HighlightLeadFrames early and runs
 * HighlightLandFrames past the landing, or HighlightBailFrames past a bail,
 * capped at VideoMaxHighlightFrame.
 *
 * @param pSkater  Skater whose highlight table is updated.
 * @param Score  Trick score for the window; negative when the skater bailed.
 */
void Video_HighlightEnd(CBruce *pSkater, Sint32 Score)
{
    SVideoInfo *VInfo;
    if (pSkater == GSkater[0])
    {
        VInfo = &GVInfo1;
    }
    else
    {
        VInfo = &GVInfo2;
    }

    HLStartCalled = 0;
    HighlightEndFrame = VInfo->NumFrames;
    HighlightEndY = pSkater->mPos.vy;

    Sint32 WasABail = Score < 0;
    if (Score < 0)
    {
        Score = -Score;
    }

    if (Score == 0)
    {
        Score = (Abs(HighlightEndY - HighlightStartY) * 2) >> FRACBITS;
    }
    else
    {
        Score += Abs(HighlightEndY - HighlightStartY) >> (FRACBITS + 1);
    }

    for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
    {
        if (VInfo->Highlights[i].Score < Score)
        {
            for (Sint32 j = MAX_HIGHLIGHTS - 1; i < j; j--)
            {
                VInfo->Highlights[j] = VInfo->Highlights[j - 1];
            }

            HighlightStartFrame -= HighlightLeadFrames;
            if (HighlightStartFrame < 0)
            {
                HighlightStartFrame = 0;
            }

            if (WasABail)
            {
                HighlightEndFrame += HighlightBailFrames;
            }
            else
            {
                HighlightEndFrame += HighlightLandFrames;
            }
            if (HighlightEndFrame > VideoMaxHighlightFrame)
            {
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
 * Cut the first player's highlights off at the end of the recording, sort them by
 * start frame, join those that overlap or nearly do, and put the ones that are left
 * at the front of the table.
 */
void Video_SortAndMerge(void)
{
    SHighlight TempHL[MAX_HIGHLIGHTS];
    SHighlight NullHL;

    NullHL.Score = 0;
    NullHL.ToFrame = 0;
    NullHL.FromFrame = 0;

    // Take the highlights in the order of their start.
    for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
    {
        TempHL[i] = NullHL;
        Sint32 BestFrom = VideoNoEndFrame;
        Sint32 BestIndex = -1;
        for (Sint32 j = 0; j < MAX_HIGHLIGHTS; j++)
        {
            if (GVInfo1.Highlights[j].ToFrame >= GVInfo1.NumFrames)
            {
                GVInfo1.Highlights[j].ToFrame = GVInfo1.NumFrames - 1;
            }
            if (GVInfo1.Highlights[j].Score != 0 && GVInfo1.Highlights[j].FromFrame < BestFrom)
            {
                BestFrom = GVInfo1.Highlights[j].FromFrame;
                BestIndex = j;
            }
        }

        if (BestIndex != -1)
        {
            TempHL[i] = GVInfo1.Highlights[BestIndex];
            GVInfo1.Highlights[BestIndex].Score = 0;
        }
    }

    // Join each one to the one before when it starts soon enough after it.
    for (Sint32 i = MAX_HIGHLIGHTS - 1; i > 0; i--)
    {
        if (TempHL[i].FromFrame <= TempHL[i - 1].ToFrame + MERGE_WINDOW && TempHL[i].FromFrame > TempHL[i - 1].FromFrame)
        {
            if (TempHL[i - 1].ToFrame < TempHL[i].ToFrame)
            {
                TempHL[i - 1].ToFrame = TempHL[i].ToFrame;
            }
            TempHL[i - 1].Score += TempHL[i].Score;
            TempHL[i] = NullHL;
        }
    }

    // Write the entries that are left to the front of the table.
    Sint32 count = 0;
    for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
    {
        GVInfo1.Highlights[i] = NullHL;
        if (TempHL[i].Score != 0)
        {
            GVInfo1.Highlights[count++] = TempHL[i];
        }
    }
}

/**
 * Fill in a replay's header: its length and highlights, the players' skaters
 * with their costumes, the level and game, and the money that was already
 * collected. A skater the player built is stored whole.
 * The card writer replaces the zero checksum after this call.
 *
 * @param Head  Header to populate.
 * @param SkaterNum  Player whose recording it is.
 */
void Video_SetHeader(SVideoHead *Head, Sint32 SkaterNum)
{
    SVideoInfo VInfo;

    VInfo = SkaterNum != 0 ? GVInfo2 : GVInfo1;

    Head->NumFrames = VInfo.NumFrames;
    for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
    {
        Head->Highlights[i] = VInfo.Highlights[i];
    }

    Head->NumSkaters = GNumberOfPlayers;
    switch (SkaterNum)
    {
    case 0:
    case 1:
        for (Sint32 i = 0; i < 2; i++)
        {
            if (GSkater[i])
            {
                Head->Skaters[i] = GSkater[i]->mSkaterType;
                Head->Costumes[i] = FrontEnd2_SkaterManager.GetCostumeID(i);
                if (Stats[GSkater[i]->mSkaterType].Flags & SKATER_CUSTOM)
                {
                    Sint32 slot = GetCustomSkaterSlotIndex(GSkater[i]->mSkaterType);
                    printf("SAVING CUSTOM SKATER INFO to Video Header\n");
                    Mem_Copy(Head->CustomSkater[i], &GCareer.CustomSkaterInfo[slot], sizeof(SCustomInfo));
                }
            }
        }
        break;
    }

    Head->Level = GLevel;
    Head->GGame = GGame;
    Head->Checksum = 0;
    Head->VideoFlags = GVideoFlags;
    Head->VideoFlagMask = GVideoFlagMask;
    Head->VideoMoneyMask = GVideoMoneyMask;
}

/**
 * Allocate the replay blocks of the players in the game. The stream follows
 * the space for the header of a memory card file and the replay header.
 */
void Video_InitOnce(void)
{
    GVInfo1.pBlockStart = GVInfo1.pStreamStart = (u_long *)Mem_New(VideoStreamWords * sizeof(u_long), BIGHEAP, 1);
    GVInfo1.pStreamStart += VideoPrefixWords + VideoHeaderWords;
    GVInfo1.pHeader = (SVideoHead *)(GVInfo1.pBlockStart + VideoPrefixWords);
    if (GNumberOfPlayers == 2)
    {
        GVInfo2.pBlockStart = GVInfo2.pStreamStart = (u_long *)Mem_New(VideoStreamWords * sizeof(u_long), BIGHEAP, 1);
        GVInfo2.pStreamStart += VideoPrefixWords + VideoHeaderWords;
        GVInfo2.pHeader = (SVideoHead *)(GVInfo2.pBlockStart + VideoPrefixWords);
    }
    else
    {
        GVInfo2.pStreamStart = 0;
        GVInfo2.pBlockStart = 0;
        GVInfo2.pHeader = 0;
    }
}

/**
 * Level-start hook for the replay system; the body is empty, and the stream
 * buffers are set up by Video_InitOnce.
 */
void Video_Init(void)
{
}

/**
 * Fast-forwards playback by decoding `NumFrames` recorded frames for each
 * skater without showing them, running the baddy and environmental-object
 * AI after every frame so the world keeps step with the skaters.  Replay
 * sounds are suppressed while it runs.
 *
 * @param NumFrames  Number of recorded frames to simulate without replay audio.
 */
void Video_SyncObs(Sint32 NumFrames)
{
    CBruce *pSkater = GSkater[0];
    CBruce *pSkater2 = GSkater[1];

    ReplaySoundLockout = 1;
    for (Sint32 i = 0; i < NumFrames; i++)
    {
        Ob_ClearInputFlags(BaddyList);
        Ob_ClearInputFlags(EnvironmentalObjectList);
        GetDataChunk(pSkater, SkipFrame);
        if (pSkater2 != 0)
        {
            GetDataChunk(pSkater2, SkipFrame);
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
void Video_SyncObsIfNeeded(void)
{
    if (GVideoReplay == ReplayFirstHighlight)
    {
        if (GVInfo1.Highlights[0].FromFrame != 1)
        {
            Sint32 t1 = GVInfo1.Highlights[0].FromFrame;
            Video_SyncObs(t1 - 1);
        }
    }
    else
    {
        Sint32 t1 = GVInfo1.Highlights[GVideoReplay - 1].FromFrame;
        Sint32 t2 = GVInfo1.Highlights[GVideoReplay - 2].ToFrame;
        Video_SyncObs(t1 - t2 - 2);
    }
}

/**
 * Switches both replay streams off.  The stream buffers stay allocated.
 */
void Video_Cleanup(void)
{
    GVInfo1.VideoMode = VIDEO_OFF;
    GVInfo2.VideoMode = VIDEO_OFF;
}

/**
 * Free the replay blocks.
 */
void Video_Delete(void)
{
    if (GVInfo1.pBlockStart)
    {
        Mem_Delete(GVInfo1.pBlockStart);
    }
    if (GVInfo2.pBlockStart)
    {
        Mem_Delete(GVInfo2.pBlockStart);
    }
    GVInfo1.pBlockStart = 0;
    GVInfo2.pBlockStart = 0;
}

/**
 * Initialize the selected skater's replay stream for recording or playback.
 *
 * @param pSkater  Skater whose replay stream is started.
 * @param VMode  Replay mode to enter.
 * @param StartFrame  First frame to play. It only serves to count the frames: the
 *                    stream is always read from its beginning.
 * @param EndFrame  Last frame to play, or VideoNoEndFrame for the whole recording.
 */
void Video_Start(CBruce *pSkater, EVideoMode VMode, Sint32 StartFrame, Sint32 EndFrame)
{
    SVideoInfo *VInfo;
    if (pSkater == GSkater[0])
    {
        VInfo = &GVInfo1;
    }
    else
    {
        VInfo = &GVInfo2;
    }

    HLStartCalled = 0;
    InitSoundCmdQueue();
    InitBloodSplat();
    InitTrickObs();

    VInfo->VideoMode = VMode;

    if (VMode == VIDEO_RECORD)
    {
        VInfo->NumFrames = 0;
        VInfo->BitsLeft = VideoWordBits;
        for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
        {
            VInfo->Highlights[i].Score = 0;
        }

        VInfo->ReplayHighlight = 0;
        u_long *pBlock = VInfo->pBlockStart;
        for (Sint32 i = 0; i < VideoStreamWords; i++)
        {
            pBlock[i] = 0;
        }
    }
    else
    {
        VInfo->BitsLeft = 0;
    }

    VInfo->Bits = 0;
    VInfo->CurCameraIndex = NoCamPt;
    VInfo->OldCameraIndex = NoOldCamPt;
    VInfo->CamXblanks = 0;
    VInfo->NoLOS = 0;
    VInfo->TabuCam = NoCamPt;
    VInfo->pStream = VInfo->pStreamStart;
    VInfo->FramesLeft = VInfo->NumFrames;

    if (EndFrame != VideoNoEndFrame)
    {
        VInfo->FramesLeft = EndFrame - StartFrame + 1;
    }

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
    VInfo->OldAnim = SKATER_ANIM_IDLE;
    VInfo->OldFrame = 0;
    VInfo->OldFlipAngle = 0;
    VInfo->PlaybackFrozen = 0;
    VInfo->Yblanks = VInfo->OldXblanks = Xblanks;
    pSkater->mAnim = SKATER_ANIM_IDLE;
    pSkater->mFrame = 0;
    pSkater->mFlipAngle = 0;
    pSkater->BoardOn();
}

/**
 * Ends recording or playback on the skater's replay stream, writing out any
 * partly filled word of a recording, and clears the highlight-replay
 * selection in GVideoReplay.
 *
 * @param pSkater  Skater whose replay stream is stopped; may be null.
 */
void Video_Stop(CBruce *pSkater)
{
    SVideoInfo *VInfo;
    if (!pSkater)
    {
        return;
    }
    if (pSkater == GSkater[0])
    {
        VInfo = &GVInfo1;
    }
    else
    {
        VInfo = &GVInfo2;
    }
    if (VInfo->VideoMode == VIDEO_RECORD)
    {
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
void Matrix2Euler(MATRIX *m, SVECTOR *a)
{
    MATRIX mm = *m;
    Sint32 x;
    Sint32 y;
    Sint32 z;

    mm.m[0][1] = -mm.m[0][1];
    mm.m[1][1] = -mm.m[1][1];
    mm.m[2][1] = -mm.m[2][1];

    y = ratan2(mm.m[0][2], mm.m[2][2]) & AngleMask;
    RotMatrixY(-y, &mm);

    x = ratan2(-mm.m[1][2], mm.m[2][2]) & AngleMask;
    // A mistake of the original: this should turn about X. It is harmless, as the row
    // that gives z does not change either way.
    RotMatrixY(-x, &mm);

    z = ratan2(mm.m[1][0], mm.m[1][1]) & AngleMask;

    a->vx = x;
    a->vy = y;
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
static void PutDataChunk(CBruce *pSkater)
{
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
    // Nothing uses these two.
    CVector PredPos;
    CVector DeltaPos;
    SVideoInfo *VInfo;

    if (pSkater == GSkater[0])
        VInfo = &GVInfo1;
    else
        VInfo = &GVInfo2;

    if (VInfo->pStream + VideoFrameWords >= VInfo->pStreamStart + VideoStreamWords - VideoPrefixWords - VideoHeaderWords)
    {
        Video_Stop(pSkater);
        return;
    }

    VInfo->NumFrames++;

    PredX = (VInfo->OldPos.vx << 1) - VInfo->OldPos2.vx;
    PredY = (VInfo->OldPos.vy << 1) - VInfo->OldPos2.vy;
    PredZ = (VInfo->OldPos.vz << 1) - VInfo->OldPos2.vz;

    DeltaX = (pSkater->mPos.vx >> FRACBITS) - PredX;
    DeltaY = (pSkater->mPos.vy >> FRACBITS) - PredY;
    DeltaZ = (pSkater->mPos.vz >> FRACBITS) - PredZ;

    VInfo->OldPos2 = VInfo->OldPos;
    VInfo->OldPos = pSkater->mPos >> FRACBITS;

    bx = BitsRequired(DeltaX);
    by = BitsRequired(DeltaY);
    bz = BitsRequired(DeltaZ);
    if (bx < by) bx = by;
    if (bx < bz) bx = bz;

    for (i = 0; i < MAX_HUFF_BITS && PosBits[i] < bx; i++)
    {
    }

    PutNBits(VInfo, PrefixCode[i], PrefixBits[i]);
    PutNBits(VInfo, DeltaX, PosBits[i]);
    PutNBits(VInfo, DeltaY, PosBits[i]);
    PutNBits(VInfo, DeltaZ, PosBits[i]);

    Matrix2Euler(&pSkater->mRotationMatrix, &VInfo->Euler);

    VInfo->Euler.vx &= AngleMask;
    DeltaX = (VInfo->Euler.vx - VInfo->OldEuler.vx + VideoAngleWrapBias) & AngleMask;
    VInfo->Euler.vy &= AngleMask;
    DeltaY = (VInfo->Euler.vy - VInfo->OldEuler.vy + VideoAngleWrapBias) & AngleMask;
    VInfo->Euler.vz &= AngleMask;
    DeltaZ = (VInfo->Euler.vz - VInfo->OldEuler.vz + VideoAngleWrapBias) & AngleMask;

    if (DeltaX >= HalfTurn) DeltaX -= FullTurn;
    if (DeltaY >= HalfTurn) DeltaY -= FullTurn;
    if (DeltaZ >= HalfTurn) DeltaZ -= FullTurn;

    VInfo->OldEuler = VInfo->Euler;

    bx = BitsRequired(DeltaX);
    by = BitsRequired(DeltaY);
    bz = BitsRequired(DeltaZ);
    if (bx < by) bx = by;
    if (bx < bz) bx = bz;

    for (i = 0; i < MAX_HUFF_BITS && EulerBits[i] < bx; i++)
    {
    }

    PutNBits(VInfo, PrefixCode[i], PrefixBits[i]);
    PutNBits(VInfo, DeltaX, EulerBits[i]);
    PutNBits(VInfo, DeltaY, EulerBits[i]);
    PutNBits(VInfo, DeltaZ, EulerBits[i]);

    if (pSkater->mPhysicsState == VInfo->OldPhysicsState)
        PutNBits(VInfo, 0, 1);
    else
        PutNBits(VInfo, (pSkater->mPhysicsState << 1) | 1, 1 + ReplayStateBits);
    VInfo->OldPhysicsState = pSkater->mPhysicsState;

    if (pSkater->mAnim == VInfo->OldAnim)
        PutNBits(VInfo, 0, 1);
    else
        PutNBits(VInfo, (pSkater->mAnim << 1) | 1, 1 + ReplayAnimBits);
    VInfo->OldAnim = pSkater->mAnim;

    DeltaX = pSkater->mFrame - VInfo->OldFrame;
    if (DeltaX >= 0 && DeltaX < (1 << ReplayFrameStepBits))
        PutNBits(VInfo, DeltaX << 1, 1 + ReplayFrameStepBits);
    else
        PutNBits(VInfo, (pSkater->mFrame << 1) | 1, 1 + ReplayFrameBits);
    VInfo->OldFrame = pSkater->mFrame;

    PutNBits(VInfo, (pSkater->mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0, 1);

    if (pSkater->mFlipNum == 0)
    {
        PutNBits(VInfo, 0, 1);
        VInfo->OldFlipAngle = 0;
        VInfo->FlipAngleDelta = 0;
    }
    else
    {
        PutNBits(VInfo, 1, 1);
        Sint32 Delta = pSkater->mFlipAngle - (VInfo->OldFlipAngle + VInfo->FlipAngleDelta);
        Sint32 Bits = 0;
        if (Delta != 0) Bits = BitsRequired(Delta);

        for (i = 0; i < MAX_HUFF_BITS && FlipAngleBits[i] < Bits; i++)
        {
        }

        PutNBits(VInfo, PrefixCode[i], PrefixBits[i]);
        PutNBits(VInfo, Delta, FlipAngleBits[i]);
        VInfo->OldFlipAngle = pSkater->mFlipAngle;
        VInfo->FlipAngleDelta = Delta;
    }

    DeltaX = Xblanks - VInfo->OldXblanks;
    if (DeltaX > ReplayMaxBlanks)
    {
        VInfo->OldXblanks = Xblanks - (DeltaX - ReplayMaxBlanks);
        DeltaX = ReplayMaxBlanks;
    }
    else
    {
        VInfo->OldXblanks = Xblanks;
    }
    PutNBits(VInfo, DeltaX - ReplayMinBlanks, ReplayBlankBits);

    // Write the oldest sound command that waits.
    if (HasSoundCmd())
    {
        PutNBits(VInfo, 1, 1);
        ESoundCmdType SoundCmdType;
        Sint32 SoundNum;
        DequeueSoundCmd(SoundCmdType, SoundNum);
        if (SoundCmdType == SFX_PLAY)
        {
            PutNBits(VInfo, 1, 1);
            PutNBits(VInfo, SoundNum, NUM_SFX_BITS);
        }
        else if (SoundCmdType == SFX_STOP)
        {
            PutNBits(VInfo, 0, 1);
            PutNBits(VInfo, SoundNum, NUM_SFX_BITS);
        }
    }
    else
    {
        PutNBits(VInfo, 0, 1);
    }

    if (Splat1 != NoSplat || Splat2 != NoSplat || TrickOb1 != NoTrickOb || TrickOb2 != NoTrickOb)
    {
        PutNBits(VInfo, 1, 1);

        if (pSkater == GSkater[0])
        {
            if (Splat1 != NoSplat)
            {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, Splat1, ReplaySplatHookBits);
                Splat1 = NoSplat;
            }
            else
            {
                PutNBits(VInfo, 0, 1);
            }
        }
        else
        {
            if (Splat2 != NoSplat)
            {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, Splat2, ReplaySplatHookBits);
                Splat2 = NoSplat;
            }
            else
            {
                PutNBits(VInfo, 0, 1);
            }
        }

        if (pSkater == GSkater[0])
        {
            if (TrickOb1 != NoTrickOb)
            {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, TrickOb1, ReplayTrickObBits);
                TrickOb1 = NoTrickOb;
            }
            else
            {
                PutNBits(VInfo, 0, 1);
            }
        }
        else
        {
            if (TrickOb2 != NoTrickOb)
            {
                PutNBits(VInfo, 1, 1);
                PutNBits(VInfo, TrickOb2, ReplayTrickObBits);
                TrickOb2 = NoTrickOb;
            }
            else
            {
                PutNBits(VInfo, 0, 1);
            }
        }
    }
    else
    {
        PutNBits(VInfo, 0, 1);
    }
}

/**
 * Records the skater's state for this frame into its replay stream, or
 * stops recording once the run has ended (GState is RUN_ENDING).
 *
 * @param pSkater  Skater being recorded.
 */
void Video_Record(CBruce *pSkater)
{
    if (GState == RUN_ENDING)
    {
        Video_Stop(pSkater);
    }
    else
    {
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
 * @param NChunks  ShowFrame for a displayed frame; SkipFrame while
 *                 fast-forwarding, which skips the orientation rebuild and frame
 *                 pacing and resets the frame clock to Xblanks.
 */
static void GetDataChunk(CBruce *pSkater, Sint32 NChunks)
{
    Sint32 i;
    Sint32 DeltaX;
    Sint32 DeltaY;
    Sint32 DeltaZ;
    SVideoInfo *VInfo;

    if (pSkater == GSkater[0])
        VInfo = &GVInfo1;
    else
        VInfo = &GVInfo2;

    pSkater->mOldPos = pSkater->mPos;

    for (i = 0; i < MAX_HUFF_BITS; i++)
    {
        if (!GetBit(VInfo)) break;
    }

    pSkater->mPos.vx = (VInfo->OldPos.vx << 1) - VInfo->OldPos2.vx + GetNBitsSigned(VInfo, PosBits[i]);
    pSkater->mPos.vy = (VInfo->OldPos.vy << 1) - VInfo->OldPos2.vy + GetNBitsSigned(VInfo, PosBits[i]);
    pSkater->mPos.vz = (VInfo->OldPos.vz << 1) - VInfo->OldPos2.vz + GetNBitsSigned(VInfo, PosBits[i]);

    VInfo->OldPos2 = VInfo->OldPos;
    VInfo->OldPos = pSkater->mPos;
    pSkater->mPos <<= FRACBITS;
    pSkater->mVel = pSkater->mPos - pSkater->mOldPos;

    for (i = 0; i < MAX_HUFF_BITS; i++)
    {
        if (!GetBit(VInfo)) break;
    }

    DeltaX = GetNBitsSigned(VInfo, EulerBits[i]) & AngleMask;
    DeltaY = GetNBitsSigned(VInfo, EulerBits[i]) & AngleMask;
    DeltaZ = GetNBitsSigned(VInfo, EulerBits[i]) & AngleMask;
    VInfo->Euler.vx = (VInfo->OldEuler.vx + DeltaX + VideoAngleWrapBias) & AngleMask;
    VInfo->Euler.vy = (VInfo->OldEuler.vy + DeltaY + VideoAngleWrapBias) & AngleMask;
    VInfo->Euler.vz = (VInfo->OldEuler.vz + DeltaZ + VideoAngleWrapBias) & AngleMask;
    VInfo->OldEuler = VInfo->Euler;

    if (NChunks == ShowFrame)
    {
        RotMatrixYXZ_gte(&VInfo->Euler, &pSkater->mRotationMatrix);
        pSkater->mRotationMatrix.m[0][1] = -pSkater->mRotationMatrix.m[0][1];
        pSkater->mRotationMatrix.m[1][1] = -pSkater->mRotationMatrix.m[1][1];
        pSkater->mRotationMatrix.m[2][1] = -pSkater->mRotationMatrix.m[2][1];
        pSkater->FRUVectorsFromRotMatrix();
        M3d_BuildTransform(pSkater);
    }

    if (GetBit(VInfo) == 1) pSkater->mPhysicsState = (EPhysicsState)GetNBitsUnsigned(VInfo, ReplayStateBits);

    if (GetBit(VInfo) == 1) pSkater->mAnim = GetNBitsUnsigned(VInfo, ReplayAnimBits);
    VInfo->OldAnim = pSkater->mAnim;

    if (!GetBit(VInfo))
        pSkater->mFrame = VInfo->OldFrame + GetNBitsUnsigned(VInfo, ReplayFrameStepBits);
    else
        pSkater->mFrame = GetNBitsUnsigned(VInfo, ReplayFrameBits);
    VInfo->OldFrame = pSkater->mFrame;

    if (GetBit(VInfo))
        pSkater->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
    else
        pSkater->mExtraFlags &= ~CSuper::EXTRAFLAGS_FLIPANIM;

    // Decode the compressed flip state.
    if (!GetBit(VInfo))
    {
        VInfo->OldFlipAngle = 0;
        VInfo->FlipAngleDelta = 0;
        pSkater->mFlipAngle = 0;
        pSkater->mFlipNum = 0;
    }
    else
    {
        pSkater->mFlipNum = ReplayFlipNum;
        for (i = 0; i < MAX_HUFF_BITS; i++)
        {
            if (!GetBit(VInfo)) break;
        }

        // A mistake of the original: without a correction the skater should turn on as
        // predicted, but keeps the angle of the frame before.
        if (FlipAngleBits[i])
        {
            Sint32 Delta = GetNBitsSigned(VInfo, FlipAngleBits[i]);
            pSkater->mFlipAngle = VInfo->OldFlipAngle + VInfo->FlipAngleDelta + Delta;
            VInfo->OldFlipAngle = pSkater->mFlipAngle;
            VInfo->FlipAngleDelta = Delta;
        }
    }

    VInfo->Yblanks += ReplayMinBlanks + GetNBitsUnsigned(VInfo, ReplayBlankBits);
    if (NChunks == ShowFrame)
    {
        Sint32 Delta = VInfo->Yblanks - Xblanks;
        for (i = 0; i < Delta; i++)
            VSync(0);
    }

    // Read sound command
    if (GetBit(VInfo))
    {
        if (GetBit(VInfo))
        {
            Sint32 SoundNum = GetNBitsUnsigned(VInfo, NUM_SFX_BITS);
            if (!ReplaySoundLockout) SFX_PlayX(SoundNum, NormalSoundVolume, 0);
        }
        else
        {
            Sint32 SoundNum = GetNBitsUnsigned(VInfo, NUM_SFX_BITS);
            if (!ReplaySoundLockout) SFX_Stop(SoundNum);
        }
    }

    // Replay blood-splat and trick-object events.
    if (GetBit(VInfo))
    {
        // The stream omits the live particle limit, even after a vehicle hit.
        if (GetBit(VInfo))
        {
            Sint32 BodyPart = GetNBitsUnsigned(VInfo, ReplaySplatHookBits);
            pSkater->BloodSplat(BodyPart, DefaultBloodSplatLimit);
        }

        // Read trick-object hit
        if (GetBit(VInfo))
        {
            Sint32 TrickObIndex = GetNBitsUnsigned(VInfo, ReplayTrickObBits);
            CTrickOb *pTrickOb = TrickObList;
            for (Sint32 i = 0; i < TrickObIndex; i++)
                pTrickOb = pTrickOb->mpNext;

            pTrickOb->mpItem = Spool_FindEnviroItem(pTrickOb->mChecksum);
            pTrickOb->mpItem->Flags |= ITEMFLAGS_RGB;
            pTrickOb->mpItem->RGB = TrickedItemColor;
            pTrickOb->mState = 1;
            if (pSkater == GSkater[0])
                pTrickOb->mPlayer = 1;
            else
                pTrickOb->mPlayer = 2;
            TrickPlayer = pTrickOb->mPlayer;
            Trig_SendPulse(Trig_GetLinksPointer(pTrickOb->mNode));
        }
    }

    // Hit the triggers and power-ups on the way from the position before to this one,
    // once there is a position before.
    if (VInfo->OldPos2.vx || VInfo->OldPos2.vy || VInfo->OldPos2.vz)
    {
        SLineInfo LInfo;
        Sint32 Player;
        CVector nearest;
        CVector Start;
        CVector End;

        LInfo.StartCoords.vx = VInfo->OldPos2.vx << FRACBITS;
        LInfo.StartCoords.vy = VInfo->OldPos2.vy << FRACBITS;
        LInfo.StartCoords.vz = VInfo->OldPos2.vz << FRACBITS;
        LInfo.EndCoords.vx = VInfo->OldPos.vx << FRACBITS;
        LInfo.EndCoords.vy = VInfo->OldPos.vy << FRACBITS;
        LInfo.EndCoords.vz = VInfo->OldPos.vz << FRACBITS;
        M3dColij_InitLineInfo(&LInfo);

        Player = pSkater->mIndex + 1;
        LInfo.RecordTriggerZoneHits = 1;
        Trig_ResetCPCollisionFlags(Player);
        pCurrentPlayer = pSkater;
        M3dZone_LineToItemNotSCached(&LInfo, 1);
        pCurrentPlayer = 0;
        Trig_ResetCPExecutedFlags(Player);

        Start.vx = VInfo->OldPos2.vx << FRACBITS;
        Start.vy = VInfo->OldPos2.vy << FRACBITS;
        Start.vz = VInfo->OldPos2.vz << FRACBITS;
        End.vx = VInfo->OldPos.vx << FRACBITS;
        End.vy = VInfo->OldPos.vy << FRACBITS;
        End.vz = VInfo->OldPos.vz << FRACBITS;

        CBody *pPowerUp = M3dColij_LineToSphere(Start, End, nearest, PowerUpList, 0, ONE);
        if (pPowerUp) pPowerUp->Die();
    }

    switch (pSkater->mAnim)
    {
    case SKATER_ANIM_RAIL_BAIL:
    case SKATER_ANIM_FALLBACK:
    case SKATER_ANIM_FACESMASH:
    case SKATER_ANIM_GETUP:
    case SKATER_ANIM_ROLL_AND_GETUP:
    case SKATER_ANIM_KNEE_SLIDE:
    case SKATER_ANIM_FALL_ON_BACK:
    case SKATER_ANIM_FACESMASH_ROLL: pSkater->BoardOff(); break;
    case SKATER_ANIM_MANUAL_BAIL:
        if (pSkater->mFrame < ManualBailBoardFrame)
            pSkater->BoardOn();
        else
            pSkater->BoardOff();
        break;
    case SKATER_ANIM_GETUP_FROM_ALL_FOURS:
        if (pSkater->mFrame >= GetupFromAllFoursBoardFrame)
            pSkater->BoardOn();
        else
            pSkater->BoardOff();
        break;
    case SKATER_ANIM_GETUP_FROM_ROLL:
        if (pSkater->mFrame >= GetupFromRollBoardFrame)
            pSkater->BoardOn();
        else
            pSkater->BoardOff();
        break;
    case SKATER_ANIM_GETUP_FROM_KNEES:
        if (pSkater->mFrame >= GetupFromKneesBoardFrame)
            pSkater->BoardOn();
        else
            pSkater->BoardOff();
        break;
    default: pSkater->BoardOn(); break;
    }

    if (NChunks != ShowFrame) VInfo->Yblanks = Xblanks;
}

/**
 * Plays back one frame of the skater's replay: picks the replay camera,
 * applies the next recorded frame, and updates grind sparks, shadow, glow,
 * platform bounce and water.  When the current stretch runs out, a highlight
 * reel moves on to its next highlight; otherwise playback stops and the
 * replay menu opens (not for the first skater of a two-player game).
 * During the end-of-heat screens the whole recording loops instead.
 *
 * @param pSkater  Skater being played back.
 */
void Video_Playback(CBruce *pSkater)
{
    SVideoInfo *VInfo;

    CamPt_SetClosestCamera(pSkater);

    if (pSkater == GSkater[0])
    {
        VInfo = &GVInfo1;
    }
    else
    {
        VInfo = &GVInfo2;
    }

    if (Status == STATUS_ENDHEATREPLAY || Status == STATUS_ENDHEATLADDER || Status == STATUS_ENDHEATJUDGES)
    {
        if (VInfo->FramesLeft == 0)
        {
            Sint32 StartFrame = 1;

            Front_GoToReplayRestart();
            Video_Start(pSkater, VIDEO_PLAYBACK, StartFrame, VideoNoEndFrame);
        }
    }

    if (VInfo->FramesLeft != 0)
    {
        GetDataChunk(pSkater, ShowFrame);
        VInfo->FramesLeft--;

        Sint32 IsAGrind = 0;
        switch (pSkater->mAnim)
        {
        case ANIM_MANUAL:
        case ANIM_NOSEBALANCE:
        case SKATER_ANIM_50_50:
        case SKATER_ANIM_BS_CROOKED:
        case SKATER_ANIM_BS_SMITH:
        case SKATER_ANIM_5_0_START:
        case SKATER_ANIM_NOSEGRIND_START:
        case SKATER_ANIM_50_50_START:
        case SKATER_ANIM_FS_CROOKED:
        case SKATER_ANIM_FS_SMITH:
        case SKATER_ANIM_BS_HURRICANE:
        case SKATER_ANIM_FS_HURRICANE: IsAGrind = 1; break;
        }

        // The second test for this animation changes nothing: it is among those above.
        if (pSkater->mPhysicsState == PHYSICS_ON_RAIL && (IsAGrind || pSkater->mAnim == SKATER_ANIM_BS_SMITH) && BitCount < MaxBitsForEffects)
        {
            CSVector Angles;

            COPYVEC(Angles, VInfo->Euler);
            Bit_SetSparkTrajectory(Angles);
            CSVector cone(GrindSparkPitchCone, GrindSparkYawCone, 0);
            Bit_SetSparkTrajectoryCone(cone);
            UseCacheForBits = 0;
            CVector SparkPos;
            SparkPos.vx = SparkPos.vz = 0;
            SparkPos.vy = RAIL_OFFSET;

            for (Sint32 i = 0; i < GrindSparkCount; i++)
            {
                CGrindSpark *pSpark = new CGrindSpark(pSkater, SparkPos, GrindSparkSpeed, GrindSparkGravity, GrindSparkLife);
            }

            UseCacheForBits = 1;
        }

        // The shadow is found again unless the skater is on the ground at
        // about the height of the last search.
        if (pSkater->mPhysicsState != PHYSICS_ON_GROUND || Abs(pSkater->mPos.vy - pSkater->mLastShadowCheckHeight) >= CBruce::ShadowCheckStep)
        {
            pSkater->mLastShadowCheckHeight = pSkater->mPos.vy;
            pSkater->DoShadowCheck();
        }
        else
        {
            pSkater->mShadowPos.vx = pSkater->mPos.vx;
            pSkater->mShadowPos.vz = pSkater->mPos.vz;
        }

        pSkater->GlowUpdate();
        if (VInfo->OldPos2.vx || VInfo->OldPos2.vy || VInfo->OldPos2.vz)
        {
            Platform_HandleBounce(pSkater);
        }
        pSkater->HandleWater();
    }
    else
    {
        if (VInfo->ReplayHighlight > 0 && VInfo->ReplayHighlight < MAX_HIGHLIGHTS && VInfo->Highlights[VInfo->ReplayHighlight].Score != 0)
        {
            Sint32 StartFrame = VInfo->Highlights[VInfo->ReplayHighlight].FromFrame;
            Sint32 EndFrame = VInfo->Highlights[VInfo->ReplayHighlight].ToFrame;
            if (EndFrame != VideoNoEndFrame)
            {
                VInfo->FramesLeft = EndFrame - StartFrame + 1;
            }
            VInfo->ReplayHighlight++;
            GVideoReplay++;
            Video_SyncObsIfNeeded();
        }
        else
        {
            Video_Stop(pSkater);
            if (GNumberOfPlayers == 1 || pSkater == GSkater[1])
            {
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
void Video_HandleStepping(void)
{
    if (GVInfo1.VideoMode != VIDEO_PLAYBACK || DemoTimer != 0)
    {
        if (DemoTimer != 0)
        {
            for (Sint32 p = 0; p < 2; p++)
            {
                if (Pad[p].Triangle.Triggered || Pad[p].Square.Triggered || Pad[p].LeftOne.Triggered || Pad[p].LeftTwo.Triggered || Pad[p].RightOne.Triggered ||
                    Pad[p].RightTwo.Triggered || Pad[p].Left.Triggered || Pad[p].Right.Triggered || Pad[p].Up.Triggered || Pad[p].Down.Triggered || Pad[p].Circle.Triggered ||
                    Pad[p].Select.Triggered)
                {
                    Pad[p].X.Triggered = 1;
                }
            }
        }
        return;
    }

    if (Status != STATUS_ENDHEATREPLAY && Status != STATUS_ENDHEATLADDER && Status != STATUS_ENDHEATJUDGES)
    {
        if (Pad[0].Square.Triggered || (GNumberOfPlayers == 2 && Pad[1].Square.Triggered))
        {
            Pad[0].Square.Triggered = 0;
            Pad[1].Square.Triggered = 0;
            GVInfo1.PlaybackFrozen ^= 1;
            GameFrozen = GVInfo1.PlaybackFrozen;
            MusicStopped = GVInfo1.PlaybackFrozen;
        }

        if (GVInfo1.PlaybackFrozen)
        {
            static Sint32 RepeatDelay = 0;
            GameFrozen = 1;

            if (Pad[0].Circle.Pressed || (GNumberOfPlayers == 2 && Pad[1].Circle.Pressed))
            {
                if (RepeatDelay != 0)
                {
                    RepeatDelay--;
                    return;
                }
                RepeatDelay = CircleRepeatDelay;
                GameFrozen = 0;
            }
            else if (Pad[0].Triangle.Pressed || (GNumberOfPlayers == 2 && Pad[1].Triangle.Pressed))
            {
                if (RepeatDelay != 0)
                {
                    RepeatDelay--;
                    return;
                }
                RepeatDelay = TriangleRepeatDelay;
                GameFrozen = 0;
            }
            else
            {
                RepeatDelay = 0;
            }
        }
    }
}

/**
 * Load the replay chosen from the memory card and take over its level, game
 * and highlights. The number of skaters is made negative to mark the restart
 * data as a loaded replay. When loading fails, EndCode says so.
 */
void Video_LoadReplay(void)
{
    char Name[32];

    Front_SetLoadAction(LOAD_VIDEO);
    MMU_GetFileName(Name);
    SVideoHead *pRestart = &GVideoRestart;
    if (!MMU_LoadVideoFromCard(GVInfo1.pBlockStart, GVInfo2.pBlockStart, Name))
    {
        EndCode = ENDCODE_LOADVIDEOFAILED;
        return;
    }

    SVideoHead *Head = GVInfo1.pHeader = Card_VideoHeader(GVInfo1.pBlockStart);
    pRestart->Level = Head->Level;
    pRestart->GGame = Head->GGame;
    GVInfo1.NumFrames = Head->NumFrames;
    for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
    {
        GVInfo1.Highlights[i] = Head->Highlights[i];
    }

    if (GVideoRestart.NumSkaters == 2)
    {
        SVideoHead *Head = Card_VideoHeader(GVInfo2.pBlockStart);
        GVInfo2.NumFrames = Head->NumFrames;
        for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
        {
            GVInfo2.Highlights[i] = Head->Highlights[i];
        }
    }

    GVideoReplay = ReplayWholeRun;
    GVideoRestart.NumSkaters = -GVideoRestart.NumSkaters;
}

/** Returned by ScanDataChunk for a frame that keeps the animation. */
enum { SameAnim = -1 };

/**
 * Read past one recorded frame.
 *
 * @param VInfo  Replay stream to read from.
 * @return The animation the frame changes to, or SameAnim.
 */
static Sint32 ScanDataChunk(SVideoInfo *VInfo)
{
    Sint32 i;
    Sint32 Anim = SameAnim;

    // Position
    for (i = 0; i < MAX_HUFF_BITS; i++)
    {
        if (!GetBit(VInfo)) break;
    }
    GetNBitsSigned(VInfo, PosBits[i]);
    GetNBitsSigned(VInfo, PosBits[i]);
    GetNBitsSigned(VInfo, PosBits[i]);

    // Rotation
    for (i = 0; i < MAX_HUFF_BITS; i++)
    {
        if (!GetBit(VInfo)) break;
    }
    GetNBitsSigned(VInfo, EulerBits[i]);
    GetNBitsSigned(VInfo, EulerBits[i]);
    GetNBitsSigned(VInfo, EulerBits[i]);

    // Physics state
    if (GetBit(VInfo) == 1) GetNBitsUnsigned(VInfo, ReplayStateBits);

    if (GetBit(VInfo) == 1) Anim = GetNBitsUnsigned(VInfo, ReplayAnimBits);

    // Frame
    if (!GetBit(VInfo))
        GetNBitsUnsigned(VInfo, ReplayFrameStepBits);
    else
        GetNBitsUnsigned(VInfo, ReplayFrameBits);

    // Mirrored
    GetBit(VInfo);

    // Board flip
    if (GetBit(VInfo))
    {
        for (i = 0; i < MAX_HUFF_BITS; i++)
        {
            if (!GetBit(VInfo)) break;
        }
        if (FlipAngleBits[i]) GetNBitsSigned(VInfo, FlipAngleBits[i]);
    }

    // Elapsed vertical blanks
    GetNBitsUnsigned(VInfo, ReplayBlankBits);

    // Sound command
    if (GetBit(VInfo))
    {
        GetBit(VInfo);
        GetNBitsUnsigned(VInfo, NUM_SFX_BITS);
    }

    // Blood splat and trick object
    if (GetBit(VInfo))
    {
        if (GetBit(VInfo)) GetNBitsUnsigned(VInfo, ReplaySplatHookBits);
        if (GetBit(VInfo)) GetNBitsUnsigned(VInfo, ReplayTrickObBits);
    }

    return Anim;
}

/**
 * Collect the animations that a loaded replay needs beyond the ones always
 * in memory, by reading through the recording of every skater.
 */
void Video_ScanAnimations(void)
{
    ExtraAnims_Reset();
    for (Sint32 i = 0; i < -GVideoRestart.NumSkaters; i++)
    {
        SVideoInfo Copy;

        if (i == 0)
        {
            Copy = GVInfo1;
        }
        else
        {
            Copy = GVInfo2;
        }

        SVideoInfo *VInfo = &Copy;
        VInfo->BitsLeft = 0;
        VInfo->Bits = 0;
        VInfo->CurCameraIndex = NoCamPt;
        VInfo->OldCameraIndex = NoOldCamPt;
        VInfo->CamXblanks = 0;
        VInfo->NoLOS = 0;
        VInfo->TabuCam = NoCamPt;
        VInfo->pStream = VInfo->pStreamStart;
        VInfo->FramesLeft = VInfo->NumFrames;

        for (Sint32 j = 0; j < VInfo->NumFrames; j++)
        {
            Sint32 Anim = ScanDataChunk(VInfo);
            if (Anim != SameAnim && !ExtraAnims_There(Anim))
            {
                ExtraAnims_Add(Anim);
            }
        }
    }
}

/**
 * Report whether a replay is playing back.
 *
 * @return True during playback, false while recording or with the replay off.
 */
bool Video_Playing(void)
{
    return GVInfo1.VideoMode == VIDEO_PLAYBACK;
}
