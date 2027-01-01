// REDBOOK.cpp -- CD-XA music playback.

#include "TYPES.h"
#include "REDBOOK.h"
#include "REDBOOKSTATE.h"
#include "RANDOMPARAMS.h"
#include "FILEIO.h"
#include "SPOOLQUEUE.h"
#include "SPOOLSTATE.h"
#include <STDDEF.H>
#include <LIBCD.H>
#include <STDIO.H>

/** XA tracks are interleaved in groups of eight channels. */
static const Sint32 XAGroupCount = 1;
static const Sint32 XATRACKS_PER_GROUP = 8;
static const Sint32 XASectorsPerUnit = 8;
static const Sint32 XAUnusedTrack = -1;

/** Scale of the volume without a fade, and what a slow fade would take off it in each frame. */
static const Sint32 MAX_FADE_SCALE = 255;
static const Sint32 XAFadeStep = 3;
/** Percentage of the volume that the XA tracks are played at. */
static const Sint32 XAVolumePercent = 60;
/**
 * Updates before the drive is asked again: after a track was started or stopped (one second
 * at the 25 frames a second of PAL), and while one plays.
 */
static const Sint32 XAStartDelay = 25;
static const Sint32 XACheckDelay = 4;
/** Sectors the head may be away from the start of a track when it begins to play. */
static const Sint32 XASeekTolerance = 16;
/** Sectors before the end of a track that already count as its end. */
static const Sint32 END_SONG_THRESHOLD = 131;

/** Length of each channel's track in each XA group, in units of 8 sectors; -1 marks an unused channel. */
Sint32 XAGroupSectorLengths[XAGroupCount][XATRACKS_PER_GROUP] = {
    {2251, 2250, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack},
};

/** Starting offset of each XA group within COMPILED.XA, in units of 8 sectors. */
Sint32 XAGroupStartingSector[XAGroupCount] = {0};

/** Priority of the current track. Stopping sets it to -1; nothing reads it. */
Sint32 Redbook_XACurrentPriority = -1;
/** Sector of the disc where COMPILED.XA starts. */
Sint32 Redbook_XAStartSector = 0;
/** Updates to wait before the drive is asked again. */
Sint32 Redbook_XACompleteTimer = 0;
/** Whether a track plays, so that the update must watch for its end. */
bool Redbook_XACheckSectorOnVSync = false;
/** Whether the drive is in the mode for XA playback. */
bool Redbook_XAModeSet = false;
/** Whether playback is paused. */
Sint32 Redbook_XAPaused = 0;
/** Whether COMPILED.XA was found on the disc. */
bool Redbook_XAValid = false;
/** Group and channel of the current track. */
Sint32 Redbook_XACurrentGroup = 0;
Sint32 Redbook_XACurrentChannel = 0;
/** Set when a track could not be started and the next update must try again. */
Sint32 Redbook_XATryAgain = 0;
/** Set while the drive moves to the start of a track. */
Sint32 Redbook_XASeeking = 0;
/** Volume of the fade, from MAX_FADE_SCALE down to 0. */
Sint32 Redbook_XAFadeScale = MAX_FADE_SCALE;
/** Set while the music fades out. */
Sint32 Redbook_XAFading = 0;

static void Redbook_InitialRand(Sint32 a);
static Sint32 Redbook_Rnd(Sint32 n);
bool Redbook_XAPlay(Sint32 group, Sint32 channel);

/** State of the generator that picks a random track. */
static Sint32 RandSeed;
static Sint32 RandA;
static Sint32 RandB;

/**
 * Seed the private XA track-selection generator.
 *
 * @param a  Initial generator state.
 */
static void Redbook_InitialRand(Sint32 a)
{
    RandSeed = a;
    RandA = RandInitialMultiplier;
    RandB = RandInitialIncrement;
}

/**
 * Advance the private generator and scale its low 16 bits to a channel range.
 *
 * @param n  Exclusive upper bound.
 * @return A pseudo-random value from 0 to n - 1.
 */
static Sint32 Redbook_Rnd(Sint32 n)
{
    RandSeed = RandSeed * RandA + RandB;
    RandA = (RandA ^ RandSeed) + (RandSeed >> 4);
    RandB -= RandIncrementStep;
    RandB += RandSeed >> 3;
    return ((RandSeed & RandSampleMask) * n) >> RandSampleBits;
}

/**
 * Select the CD-ROM mode used for XA playback.
 */
void Redbook_SetXAMode(void)
{
    Uint8 mode = CdlModeSpeed | CdlModeRT | CdlModeSF;
    CdControl(CdlSetmode, &mode, CdControlComeback);
    if (CdControlComeback[0])
    {
        Redbook_XAModeSet = true;
    }
}

/**
 * Hook for allowing or forbidding XA playback; the body is empty.
 *
 * @param allow  Whether XA playback is allowed; unused.
 */
void Redbook_XAAllow(bool allow)
{
}

/**
 * Set the volume of the CD. Both sides get XALEVEL scaled by the fade scale and
 * then to XAVolumePercent. The gradual fade is switched off: the fade scale goes
 * straight to zero once a fade has begun.
 */
void Redbook_XAUpdateVolume(void)
{
    Sint32 vl;
    Sint32 vr;
    CdlATV atv;

    if (Redbook_XAFading)
    {
        Redbook_XAFadeScale -= XAFadeStep;
        if (Redbook_XAFadeScale < 0)
        {
            Redbook_XAFadeScale = 0;
        }
    }

    if (Redbook_XAFading)
    {
        Redbook_XAFadeScale = 0;
    }

    vl = vr = XALEVEL * Redbook_XAFadeScale / MAX_FADE_SCALE;
    if (vl > XA_MAX_VOL)
    {
        vl = XA_MAX_VOL;
    }
    if (vr > XA_MAX_VOL)
    {
        vr = XA_MAX_VOL;
    }

    atv.val2 = atv.val3 = 0;
    vl = vl * XAVolumePercent / 100;
    vr = vr * XAVolumePercent / 100;
    atv.val0 = vl;
    atv.val1 = vr;
    CdMix(&atv);
}

/**
 * Locate the XA archive and reset playback state.
 */
void Redbook_XAInit(void)
{
    CdlFILE p_xa_file;

    Redbook_InitialRand(0x75DE7);
    if (CdSearchFile(&p_xa_file, "\\COMPILED.XA;1"))
    {
        Redbook_XAStartSector = CdPosToInt(&p_xa_file.pos);
        Redbook_XAValid = true;
    }
    else
    {
        Redbook_XAValid = false;
    }
    Redbook_XACompleteTimer = XAStartDelay;
    Redbook_XAPaused = 0;
    Redbook_XACurrentGroup = 0;
    Redbook_XACurrentChannel = 0;
    Redbook_XATryAgain = 0;
    Redbook_XASeeking = 0;
    Redbook_XACheckSectorOnVSync = false;
    Redbook_XAModeSet = false;
    Redbook_XACurrentSector = Redbook_XAStartSector;
    Redbook_XAEndSector = Redbook_XAStartSector;
}

/**
 * Pick a random valid XA song-table entry, then start that group/track.
 *
 * @return Whether playback started seeking (see Redbook_XAPlay).
 */
bool Redbook_XAPlayRandom(void)
{
    Sint32 group;
    Sint32 channel;
    Sint32 track;
    do
    {
        track = Redbook_Rnd(XAGroupCount * XATRACKS_PER_GROUP);
        channel = track / XATRACKS_PER_GROUP;
        group = channel;
        channel = track % XATRACKS_PER_GROUP;
    } while (XAGroupSectorLengths[group][channel] == XAUnusedTrack);
    return Redbook_XAPlay(group, channel);
}

/** The sector the CD head is at, from the drive's last answer to CdlGetlocP. */
#define XA_HEAD_SECTOR CdPosToInt((CdlLOC *)&CdControlComeback[5])

/**
 * Start playing once the CD head is within XASeekTolerance sectors of the requested one.
 *
 * @return True when playback has begun, false while the head still moves.
 */
bool Redbook_XASeek(void)
{
    CdlLOC pos;
    CdIntToPos(Redbook_XACurrentSector, &pos);
    CdControl(CdlGetlocP, 0, CdControlComeback);
    Sint32 diff = XA_HEAD_SECTOR - Redbook_XACurrentSector;
    if (diff < 0)
    {
        diff = -diff;
    }
    if (diff > XASeekTolerance)
    {
        return false;
    }
    CdControl(CdlReadS, (Uint8 *)&pos, CdControlComeback);
    if (!CdControlComeback[0])
    {
        return false;
    }
    CdControlF(CdlDemute, 0);
    Redbook_XACheckSectorOnVSync = true;
    Redbook_XASeeking = 0;
    return true;
}

/**
 * Configure and begin an XA group/channel selection.
 *
 * @param group  XA sector-table group.
 * @param channel  Channel within the group.
 * @return True when the drive moves to the track; false when it must be tried
 *         again, or when there is no music file.
 */
bool Redbook_XAPlay(Sint32 group, Sint32 channel)
{
    CdlFILTER filter;
    CdlLOC pos;

    if (!Redbook_XAValid)
    {
        return false;
    }
    Redbook_XAPaused = 0;
    Redbook_XAFading = 0;
    Redbook_XAFadeScale = MAX_FADE_SCALE;
    Redbook_XACurrentGroup = group;
    Redbook_XACurrentChannel = channel;
    Redbook_XACurrentSector = Redbook_XAStartSector + XAGroupStartingSector[group] * XASectorsPerUnit;
    Redbook_XARemember(&Paused_SongPos);

    Redbook_XAEndSector = Redbook_XACurrentSector + XAGroupSectorLengths[group][channel] * XASectorsPerUnit - END_SONG_THRESHOLD;

    if (Loading || SpoolQ[SpoolPos].Occupied || SpoolerBlocksFileIO || GameFMV_Active)
    {
        goto try_again;
    }

    if (!Redbook_XAModeSet)
    {
        Redbook_SetXAMode();
    }
    if (!Redbook_XAModeSet)
    {
        goto try_again;
    }

    // Play only the sectors of the channel and move to the start of the track.
    filter.file = 1;
    filter.chan = channel;
    CdControl(CdlSetfilter, (Uint8 *)&filter, CdControlComeback);
    if (!CdControlComeback[0])
    {
        goto try_again;
    }

    CdIntToPos(Redbook_XACurrentSector, &pos);
    CdControlF(CdlSeekP, (Uint8 *)&pos);
    if (!CdControlComeback[0])
    {
        goto try_again;
    }

    Redbook_XAUpdateVolume();
    Redbook_XACompleteTimer = XAStartDelay;
    Redbook_XATryAgain = 0;
    Redbook_XASeeking = 1;
    return true;

try_again:
    Redbook_XATryAgain = 1;
    return false;
}

/**
 * Stop XA playback and reset its mode/priority state.
 */
void Redbook_XAStop(void)
{
    Redbook_XACheckSectorOnVSync = false;
    Redbook_XACompleteTimer = XAStartDelay;
    Redbook_XACurrentPriority = -1;
    Redbook_XAModeSet = false;
    CdControlF(CdlMute, 0);
}

/**
 * Advance to the next valid XA track and play it.
 */
void Redbook_XANextTrack(void)
{
    Redbook_XAStop();
    Sint32 group = Redbook_XACurrentGroup;
    Sint32 channel = Redbook_XACurrentChannel;
    do
    {
        channel++;
        if (channel >= XATRACKS_PER_GROUP)
        {
            group++;
            channel = 0;
        }
        if (group >= XAGroupCount)
        {
            group = 0;
        }
    } while (XAGroupSectorLengths[group][channel] == XAUnusedTrack);
    Redbook_XAPlay(group, channel);
}

/**
 * Pause or resume XA playback at the remembered disc sector.
 *
 * @param pauseIt  True to pause; false to resume.
 */
void Redbook_XAPause(bool pauseIt)
{
    if (pauseIt == Redbook_XAPaused)
    {
        return;
    }
    if (pauseIt)
    {
        CdControlF(CdlMute, 0);
        CdControlB(CdlPause, 0, 0);
        CdControl(CdlGetlocP, 0, CdControlComeback);
        Redbook_XACurrentSector = XA_HEAD_SECTOR;
    }
    else
    {
        CdlLOC pos;
        CdIntToPos(Redbook_XACurrentSector, &pos);
        while (CdControl(CdlSetloc, (Uint8 *)&pos, 0) == 0)
            ;
        CdControl(CdlReadS, (Uint8 *)&pos, CdControlComeback);
        CdControlF(CdlDemute, 0);
    }
    Redbook_XAPaused = pauseIt;
}

/**
 * Keep the music going: start, retry and end tracks. Called once per frame.
 */
void Redbook_XAUpdate(void)
{
    if (!Redbook_XAValid) return;
    if (Redbook_XAPaused) return;

    if (Redbook_XAFading)
    {
        Redbook_XAUpdateVolume();
    }

    if (Redbook_XACompleteTimer)
    {
        Redbook_XACompleteTimer--;
        return;
    }

    if (Redbook_XATryAgain)
    {
        Redbook_XAPlay(Redbook_XACurrentGroup, Redbook_XACurrentChannel);
        return;
    }

    if (Redbook_XASeeking)
    {
        Redbook_XASeek();
        return;
    }

    if (Redbook_XACheckSectorOnVSync)
    {
        Sint32 ret = CdSync(1, CdControlComeback);
        if (ret == CdlDiskError)
        {
            Redbook_XACheckSectorOnVSync = false;
            printf("CdlDiskError!\n");
            Redbook_XANextTrack();
            return;
        }
        if (ret != CdlComplete) return;

        if (Redbook_XACurrentSector >= Redbook_XAEndSector)
        {
            Redbook_XANextTrack();
            return;
        }

        if (CdLastCom() == CdlGetlocP)
        {
            ret = XA_HEAD_SECTOR;
            if (ret > 0)
            {
                CdControl(CdlNop, 0, CdControlComeback);
                if ((CdControlComeback[0] & CdlStatSeek) == 0)
                {
                    Redbook_XACurrentSector = ret;
                }
                Redbook_XACompleteTimer = XACheckDelay;
            }
        }

        CdControlF(CdlGetlocP, 0);
    }
}

/**
 * End the XA music. It was meant to fade out, but the next volume update turns
 * it off.
 */
void Redbook_XABeginFade(void)
{
    Redbook_XAFadeScale = MAX_FADE_SCALE;
    Redbook_XAFading = 1;
}

/** End and current sector of the playing XA track. */
Sint32 Redbook_XAEndSector = 0;
Sint32 Redbook_XACurrentSector = 0;

/** CD command result: status bytes, then a CdlLOC position from byte 5. */
Uint8 CdControlComeback[8] = {0};

/**
 * Copy the active XA selection into a song-position record.
 *
 * @param pSongPos  Record receiving the current group, channel, and sector.
 */
void Redbook_XARemember(SONG_POS *pSongPos)
{
    pSongPos->group = Redbook_XACurrentGroup;
    pSongPos->channel = Redbook_XACurrentChannel;
    pSongPos->sector = Redbook_XACurrentSector;
}

/**
 * Restore a remembered XA selection or restart its group/channel.
 *
 * @param pSongPos  Previously remembered group, channel, and sector.
 */
void Redbook_XARestore(SONG_POS *pSongPos)
{
    if (pSongPos->group == Redbook_XACurrentGroup && pSongPos->channel == Redbook_XACurrentChannel)
    {
        Redbook_XACurrentSector = pSongPos->sector;
    }
    else
    {
        Redbook_XAStop();
        Redbook_XAPlay(pSongPos->group, pSongPos->channel);
    }
}
