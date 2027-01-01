// REDBOOK.cpp -- CD-XA music playback.

#include "TYPES.h"
#include "REDBOOK.h"
#include "REDBOOKSTATE.h"
#include "RANDOMPARAMS.h"
#include "GLEVEL.h"
#include "FILEIO.h"
#include "FRONT.h"
#include "MAIN.h"
#include "SPOOL.h"
#include "SPOOLQUEUE.h"
#include "SPOOLSTATE.h"
#include <STDDEF.H>
#include <LIBCD.H>
#include <STDIO.H>

/** XA tracks are interleaved in groups of eight channels. */
static const Sint32 XAGroupCount = 4;
static const Sint32 XATRACKS_PER_GROUP = 8;
static const Sint32 XASectorsPerUnit = 8;
static const Sint32 XAUnusedTrack = -1;
/** Tracks before this one are the sounds of the levels, the others are songs. */
static const Sint32 XAFirstSong = 16;

/** Scale of the volume without a fade, and what a fade takes off it in each frame. */
static const Sint32 MAX_FADE_SCALE = 255;
static const Sint32 XAFadeStep = 3;
/** Percentage of the volume that the XA tracks are played at. */
static const Sint32 XAVolumePercent = 60;
/**
 * Updates before the drive is asked again: after a track was started or stopped, and while one
 * plays.
 */
static const Sint32 XAStartDelay = 30;
static const Sint32 XACheckDelay = 4;
/** Sectors the head may be away from the start of a track when it begins to play. */
static const Sint32 XASeekTolerance = 16;
/** Sectors before the end of a track that already count as its end. */
static const Sint32 END_SONG_THRESHOLD = 131;

/** Length of each channel's track in each XA group, in units of 8 sectors; -1 marks an unused channel. */
Sint32 XAGroupSectorLengths[XAGroupCount][XATRACKS_PER_GROUP] = {
    {2245, 2112, 1800, 2245, 2055, 2245, 2482, 1802},
    {2245, 2533, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack},
    {3862, 4072, 4402, 4340, 4301, 4301, 3938, 3914},
    {3748, 3337, 3088, 3052, 2877, 2765, 2166, XAUnusedTrack},
};

/** Starting offset of each XA group within COMPILED.XA, in units of 8 sectors. */
Sint32 XAGroupStartingSector[XAGroupCount] = {0, 2482, 5015, 9417};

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
 * Test whether the current track is one of the levels' own sounds.
 */
bool Redbook_XAIsLevelTrack(void)
{
    return Redbook_XACurrentGroup * XATRACKS_PER_GROUP + Redbook_XACurrentChannel < XAFirstSong;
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
 * then to 60 percent. A level's own sounds, which play when the music is turned
 * off, follow SFXLEVEL instead, but only while the game runs. During a fade the
 * fade scale falls by 3 each time.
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

    vr = vl = XALEVEL * Redbook_XAFadeScale / MAX_FADE_SCALE;
    if (XALEVEL == 0 && GameFrozen == 0 && GamePaused == 0 && InFrontEnd == 0)
    {
        vr = vl = SFXLEVEL * XA_MAX_VOL / MaxSoundVolume * Redbook_XAFadeScale / MAX_FADE_SCALE;
    }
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
 * Print how many songs there are, locate the XA archive and reset playback state.
 */
void Redbook_XAInit(void)
{
    CdlFILE p_xa_file;
    Sint32 songs = 0;

    for (Sint32 track = 0; track < XAGroupCount * XATRACKS_PER_GROUP; track++)
    {
        if (track >= XAFirstSong)
        {
            Sint32 group = track / XATRACKS_PER_GROUP;
            Sint32 channel = track % XATRACKS_PER_GROUP;
            if (XAGroupSectorLengths[group][channel] != XAUnusedTrack)
            {
                songs++;
            }
        }
    }
    printf("There are %d songs\n", songs);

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
 * Start a random song, or the level's own sounds when the music is turned off.
 */
void Redbook_XAPlayRandom(void)
{
    Sint32 group;
    Sint32 channel;
    Sint32 track;
    if (XALEVEL == 0)
    {
        track = GLevel;
        group = track / XATRACKS_PER_GROUP;
        channel = track % XATRACKS_PER_GROUP;
        Redbook_XAPlay(group, channel);
    }
    else
    {
        do
        {
            track = Redbook_Rnd(XAGroupCount * XATRACKS_PER_GROUP);
            group = track / XATRACKS_PER_GROUP;
            channel = track % XATRACKS_PER_GROUP;
        } while (XAGroupSectorLengths[group][channel] == XAUnusedTrack || track < XAFirstSong);
        Redbook_XAPlay(group, channel);
    }
}

/** The sector the CD head is at, from the drive's last answer to CdlGetlocP. */
#define XA_HEAD_SECTOR CdPosToInt((CdlLOC *)&CdControlComeback[5])

/**
 * Start playing once the CD head is within XASeekTolerance sectors of the
 * requested one.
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
 * Stop XA playback and reset its mode.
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
 * Play the next song, or the level's own sounds when the music is turned off.
 */
void Redbook_XANextTrack(void)
{
    Redbook_XAStop();
    Sint32 group = Redbook_XACurrentGroup;
    Sint32 channel = Redbook_XACurrentChannel;
    Sint32 track;
    if (XALEVEL == 0)
    {
        group = GLevel / XATRACKS_PER_GROUP;
        channel = GLevel % XATRACKS_PER_GROUP;
        Redbook_XAPlay(group, channel);
    }
    else
    {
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
            track = group * XATRACKS_PER_GROUP + channel;
        } while (XAGroupSectorLengths[group][channel] == XAUnusedTrack || track < XAFirstSong);
        Redbook_XAPlay(group, channel);
    }
    Redbook_XARemember(&Paused_SongPos);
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
 *
 * The level's own sounds follow when the music is turned off, and a song when it
 * is turned on again.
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

    if ((XALEVEL != 0 && Redbook_XAIsLevelTrack()) || (XALEVEL == 0 && !Redbook_XAIsLevelTrack()))
    {
        Redbook_XAPlayRandom();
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
 * Begin fading out the XA music. Each volume update takes it down by XAFadeStep of MAX_FADE_SCALE.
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
