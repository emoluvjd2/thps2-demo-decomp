// REDBOOK.cpp -- CD-XA music playback.

#include "TYPES.h"
#include "REDBOOK.h"
#include "REDBOOKSTATE.h"
#include "RANDOMPARAMS.h"
#include "FILEIO.h"
#include "SPOOL.h"
#include "SPOOLQUEUE.h"
#include "SPOOLSTATE.h"
#include <STDDEF.H>
#include <LIBCD.H>
#include <STDIO.H>

// XA tracks are interleaved in groups of eight channels.
static const Sint32 XAGroupCount = 1;
static const Sint32 XAChannelsPerGroup = 8;
static const Sint32 XASectorsPerUnit = 8;
static const Sint32 XAUnusedTrack = -1;

/** Length of each channel's track in each XA group, in units of 8 sectors; -1 marks an unused channel. */
Sint32 XAGroupSectorLengths[XAGroupCount][XAChannelsPerGroup] = {{
    2251, 2250, XAUnusedTrack, XAUnusedTrack,
    XAUnusedTrack, XAUnusedTrack, XAUnusedTrack, XAUnusedTrack,
}};

// Starting offset of each XA group within COMPILED.XA, in units of 8 sectors.
Sint32 XAGroupStartingSector[XAGroupCount] = {0};

/* XA playback state. */
Sint32 Redbook_XACurrentPriority = -1;
Sint32 Redbook_XAStartSector = 0;
Sint32 Redbook_XACompleteTimer = 0;
bool Redbook_XACheckSectorOnVSync = false;
bool Redbook_XAModeSet = false;
Sint32 Redbook_XAPaused = 0;
bool Redbook_XAValid = false;
Sint32 Redbook_XACurrentGroup = 0;
Sint32 Redbook_XACurrentChannel = 0;
Sint32 Redbook_XATryAgain = 0;
Sint32 Redbook_XASeeking = 0;
Sint32 Redbook_XAFadeScale = 255;
Sint32 Redbook_XAFading = 0;

static void Redbook_InitialRand(Sint32 a);
static Sint32 Redbook_Rnd(Sint32 n);
bool Redbook_XAPlay(Sint32 group, Sint32 channel);

static Sint32 RandSeed;
static Sint32 RandA;
static Sint32 RandB;

// Functions

/**
 * Seed the private XA track-selection generator.
 *
 * @param a  Initial generator state.
 */
static void Redbook_InitialRand(Sint32 a) {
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
static Sint32 Redbook_Rnd(Sint32 n) {
    RandSeed = RandSeed * RandA + RandB;
    RandA = (RandA ^ RandSeed) + (RandSeed >> 4);
    RandB -= RandIncrementStep;
    RandB += RandSeed >> 3;
    return ((RandSeed & RandSampleMask) * n) >> RandSampleBits;
}

/**
 * Select the CD-ROM mode used for XA playback.
 */
void Redbook_SetXAMode(void) {
    Uint8 mode;
    mode = 200;
    CdControl(14, &mode, CdControlComeback);
    if (CdControlComeback[0]) {
        Redbook_XAModeSet = 1;
    }
}

/**
 * Hook for allowing or forbidding XA playback; the body is empty.
 *
 * @param allow  Whether XA playback is allowed; unused.
 */
void Redbook_XAAllow(bool allow) {
}

/**
 * Update the XA attenuation and apply it to the CD mixer.  Both channels get
 * XALEVEL scaled by the fade scale and then to 60 percent; while a fade is
 * active the fade scale drops straight to zero.
 */
void Redbook_XAUpdateVolume(void) {
    Sint32 vl;
    Sint32 vr;
    CdlATV atv;

    if (Redbook_XAFading) {
        Redbook_XAFadeScale -= 3;
        if (Redbook_XAFadeScale < 0) {
            Redbook_XAFadeScale = 0;
        }
    }

    if (Redbook_XAFading) {
        Redbook_XAFadeScale = 0;
    }

    vl = vr = XALEVEL * Redbook_XAFadeScale / 255;
    if (vl > 255) {
        vl = 255;
    }
    if (vr > 255) {
        vr = 255;
    }

    atv.val2 = atv.val3 = 0;
    vl = vl * 60 / 100;
    vr = vr * 60 / 100;
    atv.val0 = vl;
    atv.val1 = vr;
    CdMix(&atv);
}

/**
 * Locate the XA archive and reset playback state.
 */
void Redbook_XAInit(void) {
    CdlFILE p_xa_file;

    Redbook_InitialRand(0x75DE7);
    CdlFILE *found = CdSearchFile(&p_xa_file, "\\COMPILED.XA;1");
    if (found) {
        Redbook_XAStartSector = CdPosToInt(&p_xa_file.pos);
        Redbook_XAValid = 1;
    } else {
        Redbook_XAValid = 0;
    }
    Redbook_XACompleteTimer = 30;
    Redbook_XAPaused = 0;
    Redbook_XACurrentGroup = 0;
    Redbook_XACurrentChannel = 0;
    Redbook_XATryAgain = 0;
    Redbook_XASeeking = 0;
    Redbook_XACheckSectorOnVSync = 0;
    Redbook_XAModeSet = 0;
    Redbook_XACurrentSector = Redbook_XAStartSector;
    Redbook_XAEndSector = Redbook_XAStartSector;
}

/**
 * Pick a random valid XA song-table entry, then start that group/track.
 *
 * @return Whether playback started seeking (see Redbook_XAPlay).
 */
bool Redbook_XAPlayRandom(void) {
    Sint32 group;
    Sint32 channel;
    Sint32 track;
    do {
        track = Redbook_Rnd(XAGroupCount * XAChannelsPerGroup);
        group = track;
        channel = track % XAChannelsPerGroup;
        group /= XAChannelsPerGroup;
    } while (XAGroupSectorLengths[group][channel] == XAUnusedTrack);
    return Redbook_XAPlay(group, channel);
}

/**
 * Check whether the CD head has reached the requested XA sector.
 *
 * @return True after read-ahead begins, false while seeking continues.
 */
bool Redbook_XASeek(void) {
    CdlLOC pos;
    CdIntToPos(Redbook_XACurrentSector, &pos);
    CdControl(17, 0, CdControlComeback);
    Sint32 diff = CdPosToInt((CdlLOC *)&CdControlComeback[5]) -
        Redbook_XACurrentSector;
    if (diff < 0) {
        diff = -diff;
    }
    if (diff >= 17) {
        return false;
    }
    CdControl(27, (Uint8 *)&pos, CdControlComeback);
    if (!CdControlComeback[0]) {
        return false;
    }
    CdControlF(12, 0);
    Redbook_XACheckSectorOnVSync = 1;
    Redbook_XASeeking = 0;
    return true;
}

/**
 * Configure and begin an XA group/channel selection.
 *
 * @param group  XA sector-table group.
 * @param channel  Channel within the group.
 * @return true once playback has started seeking; false when it must retry.
 */
bool Redbook_XAPlay(Sint32 group, Sint32 channel) {
    CdlFILTER filter;
    CdlLOC pos;

    if (!Redbook_XAValid) {
        return false;
    }
    Redbook_XAPaused = 0;
    Redbook_XAFading = 0;
    Redbook_XAFadeScale = 255;
    Redbook_XACurrentGroup = group;
    Redbook_XACurrentChannel = channel;
    Redbook_XACurrentSector = Redbook_XAStartSector +
                              XAGroupStartingSector[group] * XASectorsPerUnit;
    Redbook_XARemember(&Paused_SongPos);

    Redbook_XAEndSector = Redbook_XACurrentSector +
                          XAGroupSectorLengths[group][channel] * XASectorsPerUnit - 131;

    if (Loading != 0) {
        goto try_again;
    }

    if (SpoolQ[SpoolPos].Occupied != 0) {
        goto try_again;
    }

    if (SpoolerBlocksFileIO) {
        goto try_again;
    }
    if (GameFMV_Active != 0) {
        goto try_again;
    }

    if (!Redbook_XAModeSet) {
        Redbook_SetXAMode();
        if (!Redbook_XAModeSet) {
            goto try_again;
        }
    }

    {
        /*
         * Filter the XA stream to file 1 and the requested channel, then seek
         * to the track's start sector and set the XA volume.
         */
        filter.file = 1;
        filter.chan = channel;
        CdControl(13, (Uint8 *)&filter, CdControlComeback);
        if (!CdControlComeback[0]) {
            goto try_again;
        }
        CdIntToPos(Redbook_XACurrentSector, &pos);
        CdControlF(22, (Uint8 *)&pos);
        if (!CdControlComeback[0]) {
            goto try_again;
        }
        Redbook_XAUpdateVolume();
        Redbook_XACompleteTimer = 30;
        Redbook_XATryAgain = 0;
        Redbook_XASeeking = 1;
        return true;
    }

try_again:
    Redbook_XATryAgain = 1;
    return false;
}

/**
 * Stop XA playback and reset its mode/priority state.
 */
void Redbook_XAStop(void) {
    Redbook_XACheckSectorOnVSync = 0;
    Redbook_XACompleteTimer = 30;
    Redbook_XACurrentPriority = -1;
    Redbook_XAModeSet = 0;
    CdControlF(11, 0);
}

/**
 * Advance to the next valid XA track and play it.
 */
void Redbook_XANextTrack(void) {
    Redbook_XAStop();
    Sint32 group = Redbook_XACurrentGroup;
    Sint32 channel = Redbook_XACurrentChannel;
    do {
        channel = channel + 1;
        if (channel >= XAChannelsPerGroup) {
            group = group + 1;
            channel = 0;
        }
        if (group >= XAGroupCount) {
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
void Redbook_XAPause(bool pauseIt) {
    if (pauseIt == Redbook_XAPaused) {
        return;
    }
    if (pauseIt) {
        CdControlF(11, 0);
        CdControlB(9, 0, 0);
        CdControl(17, 0, CdControlComeback);
        Redbook_XACurrentSector =
            CdPosToInt((CdlLOC *)&CdControlComeback[5]);
    } else {
        CdlLOC pos;
        CdIntToPos(Redbook_XACurrentSector, &pos);
        do {
        } while (CdControl(2, (Uint8 *)&pos, 0) == 0);
        CdControl(27, (Uint8 *)&pos, CdControlComeback);
        CdControlF(12, 0);
    }
    Redbook_XAPaused = pauseIt;
}

/**
 * Advance the XA playback state machine once per update.
 */
void Redbook_XAUpdate(void) {
    if (!Redbook_XAValid) return;
    if (Redbook_XAPaused) return;

    if (Redbook_XAFading) {
        Redbook_XAUpdateVolume();
    }

    if (Redbook_XACompleteTimer) {
        Redbook_XACompleteTimer = Redbook_XACompleteTimer - 1;
        return;
    }

    if (Redbook_XATryAgain) {
        Redbook_XAPlay(Redbook_XACurrentGroup, Redbook_XACurrentChannel);
        return;
    }

    if (Redbook_XASeeking) {
        Redbook_XASeek();
        return;
    }

    if (!Redbook_XACheckSectorOnVSync) return;

    Sint32 ret = CdSync(1, CdControlComeback);
    if (ret == 5) {
        Redbook_XACheckSectorOnVSync = 0;
        printf("CdlDiskError!\n");
        Redbook_XANextTrack();
        return;
    }
    if (ret != 2) return;

    if (Redbook_XACurrentSector >= Redbook_XAEndSector) {
        Redbook_XANextTrack();
        return;
    }

    Sint32 lastCmd = CdLastCom();
    if (lastCmd != 17) {
        CdControlF(17, 0);
        return;
    }

    ret = CdPosToInt((CdlLOC *)&CdControlComeback[5]);
    if (ret <= 0) {
        CdControlF(17, 0);
        return;
    }

    CdControl(1, 0, CdControlComeback);
    if ((CdControlComeback[0] & 0x40) == 0) {
        Redbook_XACurrentSector = ret;
    }
    Redbook_XACompleteTimer = 4;

    CdControlF(17, 0);
}

/**
 * Begin fading out the XA music; the next volume update silences it.
 */
void Redbook_XABeginFade(void) {
    Redbook_XAFadeScale = 255;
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
void Redbook_XARemember(SONG_POS *pSongPos) {
    Sint32 group = Redbook_XACurrentGroup;
    Sint32 channel = Redbook_XACurrentChannel;
    Sint32 sector = Redbook_XACurrentSector;
    pSongPos->group = group;
    pSongPos->channel = channel;
    pSongPos->sector = sector;
}

/**
 * Restore a remembered XA selection or restart its group/channel.
 *
 * @param pSongPos  Previously remembered group, channel, and sector.
 */
void Redbook_XARestore(SONG_POS *pSongPos) {
    if (pSongPos->group == Redbook_XACurrentGroup &&
        pSongPos->channel == Redbook_XACurrentChannel) {
        Redbook_XACurrentSector = pSongPos->sector;
    } else {
        Redbook_XAStop();
        Redbook_XAPlay(pSongPos->group, pSongPos->channel);
    }
}
