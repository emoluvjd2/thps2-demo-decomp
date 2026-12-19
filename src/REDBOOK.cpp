// REDBOOK.cpp -- CD-XA music playback.
// Object: REDBOOK.CPP, text 0x80032890-0x800330EC

#include "REDBOOK.h"
#include "FILEIO.h"
#include "SPOOL.h"
#include <STDDEF.H>
#include <LIBCD.H>
#include <STDIO.H>

#include "SPOOLQUEUE.h"

// XA track tables and playback state
/** Length of each channel's track in each XA group, in units of 8 sectors; -1 marks an unused channel. */
int XAGroupSectorLengths[1][8] = {{
    2251, 2250, -1, -1, -1, -1, -1, -1,
}};

// Starting offset of each XA group within COMPILED.XA, in units of 8 sectors.
int XAGroupStartingSector[1] = {0};

/* XA playback state. */
int Redbook_XACurrentPriority = -1;
int Redbook_XAStartSector = 0;
int Redbook_XACompleteTimer = 0;
bool Redbook_XACheckSectorOnVSync = false;
bool Redbook_XAModeSet = false;
int Redbook_XAPaused = 0;
bool Redbook_XAValid = false;
int Redbook_XACurrentGroup = 0;
int Redbook_XACurrentChannel = 0;
int Redbook_XATryAgain = 0;
int Redbook_XASeeking = 0;
int Redbook_XAFadeScale = 255;
int Redbook_XAFading = 0;

static void Redbook_InitialRand(int a);
static int Redbook_Rnd(int n);
bool Redbook_XAPlay(int group, int channel);

static int RandSeed;
static int RandA;
static int RandB;

// Functions

/**
 * Seed the private XA track-selection generator.
 *
 * Address: 0x80032890
 *
 * @param a  Initial generator state.
 */
static void Redbook_InitialRand(int a) {
    RandSeed = a;
    RandA = 0x12B9B0A1;
    RandB = 0x0AA2FB3F;
}

/**
 * Advance the private generator and scale its low word to a range.
 *
 * Address: 0x800328B4
 *
 * @param n  Exclusive upper bound.
 * @return A pseudo-random value from 0 to n - 1.
 */
static int Redbook_Rnd(int n) {
    RandSeed = RandSeed * RandA +
        RandB;
    RandA = (RandA ^ RandSeed) +
        (RandSeed >> 4);
    int addend = RandB + 0xEFEFEFF0;
    RandB = addend + (RandSeed >> 3);
    return ((RandSeed & 0xFFFF) * n) >> 16;
}

/**
 * Select the CD-ROM mode used for XA playback.
 *
 * Address: 0x80032910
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
 * Address: 0x80032954
 *
 * @param allow  Whether XA playback is allowed; unused.
 */
void Redbook_XAAllow(bool allow) {
}

/**
 * Update the XA attenuation and apply it to the CD mixer.  Both channels get
 * XALEVEL scaled by the fade scale and then to 60 percent; while a fade is
 * active the fade scale drops straight to zero.
 *
 * Address: 0x8003295C
 */
void Redbook_XAUpdateVolume(void) {
    int vl;
    int vr;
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
 *
 * Address: 0x80032A5C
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
 * Address: 0x80032AE4
 *
 * @return Whether playback started seeking (see Redbook_XAPlay).
 */
bool Redbook_XAPlayRandom(void) {
    int group;
    int channel;
    int track;
    do {
        track = Redbook_Rnd(8);
        group = track;
        channel = track % 8;
        group /= 8;
    } while (XAGroupSectorLengths[group][channel] == -1);
    return Redbook_XAPlay(group, channel);
}

/**
 * Check whether the CD head has reached the requested XA sector.
 *
 * Address: 0x80032B60
 *
 * @return True after read-ahead begins, false while seeking continues.
 */
bool Redbook_XASeek(void) {
    CdlLOC pos;
    CdIntToPos(Redbook_XACurrentSector, &pos);
    CdControl(17, 0, CdControlComeback);
    int diff = CdPosToInt((CdlLOC *)&CdControlComeback[5]) -
        Redbook_XACurrentSector;
    if (diff < 0) {
        diff = -diff;
    }
    if (diff >= 17) {
        return false;
    }
    CdControl(27, (u_char *)&pos, CdControlComeback);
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
 * Address: 0x80032C00
 *
 * @param group  XA sector-table group.
 * @param channel  Channel within the group.
 * @return true once playback has started seeking; false when it must retry.
 */
bool Redbook_XAPlay(int group, int channel) {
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
                              XAGroupStartingSector[group] * 8;
    Redbook_XARemember(&Paused_SongPos);

    Redbook_XAEndSector = Redbook_XACurrentSector +
                          XAGroupSectorLengths[group][channel] * 8 - 131;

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
        CdControlF(22, (u_char *)&pos);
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
 *
 * Address: 0x80032DB8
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
 *
 * Address: 0x80032DF4
 */
void Redbook_XANextTrack(void) {
    Redbook_XAStop();
    int group = Redbook_XACurrentGroup;
    int channel = Redbook_XACurrentChannel;
    do {
        channel = channel + 1;
        if (channel >= 8) {
            group = group + 1;
            channel = 0;
        }
        if (group > 0) {
            group = 0;
        }
    } while (XAGroupSectorLengths[group][channel] == -1);
    Redbook_XAPlay(group, channel);
}

/**
 * Pause or resume XA playback at the remembered disc sector.
 *
 * Address: 0x80032E78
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
        } while (CdControl(2, (u_char *)&pos, 0) == 0);
        CdControl(27, (u_char *)&pos, CdControlComeback);
        CdControlF(12, 0);
    }
    Redbook_XAPaused = pauseIt;
}

/**
 * Advance the XA playback state machine once per update.
 *
 * Address: 0x80032F2C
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

    int ret = CdSync(1, CdControlComeback);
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

    int lastCmd = CdLastCom();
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
 *
 * Address: 0x800330B8
 */
void Redbook_XABeginFade(void) {
    Redbook_XAFadeScale = 255;
    Redbook_XAFading = 1;
}

/** End and current sector of the playing XA track. */
int Redbook_XAEndSector = 0;
int Redbook_XACurrentSector = 0;

/** CD command result: status bytes, then a CdlLOC position from byte 5. */
Uint8 CdControlComeback[8] = {0};

/**
 * Copy the active XA selection into a song-position record.
 *
 * Address: 0x800330D0
 *
 * @param pSongPos  Record receiving the current group, channel, and sector.
 */
void Redbook_XARemember(SONG_POS *pSongPos) {
    int group = Redbook_XACurrentGroup;
    int channel = Redbook_XACurrentChannel;
    int sector = Redbook_XACurrentSector;
    pSongPos->group = group;
    pSongPos->channel = channel;
    pSongPos->sector = sector;
}

/**
 * Restore a remembered XA selection or restart its group/channel.
 *
 * Address: 0x800330EC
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
