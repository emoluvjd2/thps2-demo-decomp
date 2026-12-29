// CROWD.cpp -- Crowd sounds: the ambient crowd voice and the cheers, gasps,
// groans and boos that follow the skater's tricks and bails.

#include "TYPES.h"
#include "MAIN.h"
#include "CROWD.h"
#include "GLEVEL.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "STATS.h"
#include "UTILS.h"
#include <STDIO.H>

/** Voices that play the murmur. */
static const Sint32 CrowdVoiceCount = 1;
/** Most the volume of the murmur changes by in one update. */
static const Sint32 CrowdVolumeStep = 100;
/** A better trick than this gets a big cheer or gasp in a level without a competition. */
static const Sint32 MIN_CHEERING_SCORE = 15000;
/** The big cheer and the big gasp are at full volume from this score on. */
static const Sint32 MAX_CHEERING_SCORE = 50000;
/** The cheer and the gasp of a competition are at full volume from this score on. */
static const Sint32 CrowdLoudestScore = 1000;
/** The groan at a bail is at full volume from this speed on. */
static const Sint32 CrowdLoudestBailSpeed = 80;
/** A trick worth less than this bores the crowd. */
static const Sint32 CrowdDullScore = 100;
/**
 * A trick worth at least this much, but too little for a cheer, would get applause alone.
 * From 126 points on there is a cheer, so in fact a trick worth less gets nothing: a
 * mistake of the original.
 */
static const Sint32 CrowdApplauseScore = 400;
/** In a competition a trick worth at least this much gets a groan besides the cheer. */
static const Sint32 CrowdOwwScore = 8000;
/** Least volume of a groan. A cheer must be louder than this. */
static const Sint32 CrowdReactionThreshold = SfxUnityGain / 8;

/** A voice of the crowd's murmur; its volume wanders from one target to the next. */
struct SCrowd {
    Sint32 Voice;
    Sint32 VolL;
    Sint32 VolR;
    Sint32 TargetL;
    Sint32 TargetR;
    /** Nothing uses it. */
    Sint32 Pitch;
};

/** The voices of the crowd. */
SCrowd Crowd[CrowdVoiceCount] = {};

/** How bored the crowd is; it boos while this is not zero. */
Sint32 Crowd_Bored = 0;

/** Would set up the crowd when a level starts; it is empty. */
void Crowd_Init(void)
{
}

/**
 * Start the crowd's murmur in career mode, silent at first.
 */
void Crowd_Start(void)
{
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    Crowd_Bored = 0;
    for (Sint32 i = 0; i < CrowdVoiceCount; ++i)
    {
        Crowd[i].Voice = SFX_PlayX(SND_CROWDAMBIENCE, 0, 0);
        printf("Pitch = %d \n", SFX_GetVoicePitch(Crowd[i].Voice));
        Crowd[i].VolL = Crowd[i].TargetL = Crowd[i].TargetR = Crowd[i].VolR = 0;
    }
}

/** Stop the crowd's murmur. */
void Crowd_Stop(void)
{
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    for (Sint32 i = 0; i < CrowdVoiceCount; ++i)
    {
        if (Crowd[i].Voice != 0)
        {
            SFX_Stop(Crowd[i].Voice);
        }
        Crowd[i].Voice = 0;
    }
}

/**
 * Move a number toward a target without passing it.
 *
 * @param Value Number to change.
 * @param Target Number to reach.
 * @param Step Most the number may change by.
 * @return Zero when the number had reached the target already.
 */
Sint32 Crowd_MoveTowards(Sint32 &Value, Sint32 Target, Sint32 Step)
{
    if (Value == Target)
        return 0;
    if (Value > Target - Step && Value < Target + Step)
    {
        Value = Target;
    }
    else if (Value < Target)
    {
        Value += Step;
    }
    else
    {
        Value -= Step;
    }
    return 1;
}

/**
 * Let the volume of the crowd's murmur wander, and let a bored crowd boo now and
 * then.
 */
void Crowd_Update(void)
{
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    for (Sint32 i = 0; i < CrowdVoiceCount; ++i)
    {
        if (Crowd[i].Voice != 0)
        {
            if (Crowd_MoveTowards(Crowd[i].VolL, Crowd[i].TargetL, CrowdVolumeStep) ||
                Crowd_MoveTowards(Crowd[i].VolR, Crowd[i].TargetR, CrowdVolumeStep))
            {
                SFX_ModifyVol(Crowd[i].Voice, (Crowd[i].VolL * 2) / 3, (Crowd[i].VolR * 2) / 3);
            }
            else if (Rnd(30) == 0)
            {
                Crowd[i].TargetL = Rnd(SfxUnityGain / 2);
                Crowd[i].TargetR = Rnd(SfxUnityGain / 2);
            }
        }
    }
    if ((Crowd_Bored != 0) && (Rnd(50) == 0))
    {
        Crowd_Boo(Crowd_Bored * (SfxUnityGain / 2));
        Crowd_Bored--;
    }
}

/**
 * Cheer a trick. In a level without a competition only a score above 15,000 gets a cheer,
 * a big one. In a competition level the crowd cheers and claps above 125 points, groans
 * besides from 8,000 on, and gets less bored.
 *
 * @param Score Score awarded by the current trick.
 */
void Crowd_Cheer(Sint32 Score)
{
    if (Score == 0 || !Levels[GLevel].Crowd || GNumberOfPlayers >= 2)
        return;

    if (Levels[GLevel].isCompetition == 0)
    {
        if (Score > MIN_CHEERING_SCORE)
        {
            Sint32 Volume = (Score * (SfxUnityGain / 8)) / (MAX_CHEERING_SCORE / 8);
            if (Volume > SfxUnityGain)
                Volume = SfxUnityGain;
            SFX_PlayX(SND_LEVELCHEER, Volume, 0);
        }
        return;
    }
    if (Crowd_Bored)
    {
        if (Score >= CrowdDullScore)
            Crowd_Bored = 0;
        else
            --Crowd_Bored;
    }
    // A mistake of the original: above 131,071 points this overflows, and the volume can
    // come out as any number, a negative one too.
    Sint32 Volume = (Score * SfxUnityGain) / CrowdLoudestScore;
    if (Volume > SfxUnityGain)
    {
        Volume = SfxUnityGain;
    }
    if (Volume > CrowdReactionThreshold)
    {
        SFX_PlayX(SND_CROWDCHEER, Volume, 0);
        SFX_PlayX(SND_CROWDAPPLAUSE, Volume, 0);
        if (Score >= CrowdOwwScore)
        {
            SFX_PlayX(SND_CROWDAMAZED, Volume, 0);
        }
    }
    else if (Score >= CrowdApplauseScore)
    {
        SFX_PlayX(SND_CROWDAPPLAUSE, Volume * 4, 0);
    }
}

/**
 * Let the crowd groan at a bail without a score, which also bores it.
 *
 * @param Speed Speed of the bail; a faster one is louder.
 */
void Crowd_Oww(Sint32 Speed)
{
    Sint32 Volume;
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    ++Crowd_Bored;
    Volume = (Speed * SfxUnityGain) / CrowdLoudestBailSpeed;
    if (Volume > SfxUnityGain)
    {
        Volume = SfxUnityGain;
    }
    if (Volume < CrowdReactionThreshold)
    {
        Volume = CrowdReactionThreshold;
    }
    SFX_PlayX(SND_CROWDAMAZED, Volume, 0);
}

/**
 * Let the crowd gasp at a trick that ends in a bail. In a level without a competition only
 * a score above 15,000 gets a gasp, a big one. In a competition level a trick worth less
 * than 100 points bores the crowd, and any other ends its boredom.
 *
 * @param Score Score that is lost.
 */
void Crowd_Ahh(Sint32 Score)
{
    Sint32 Volume;

    if (!Levels[GLevel].Crowd || GNumberOfPlayers >= 2)
        return;

    if (Levels[GLevel].isCompetition == 0)
    {
        if (Score > MIN_CHEERING_SCORE)
        {
            Sint32 Volume = (Score * (SfxUnityGain / 8)) / (MAX_CHEERING_SCORE / 8);
            if (Volume > SfxUnityGain)
                Volume = SfxUnityGain;
            SFX_PlayX(SND_LEVELSUCK, Volume, 0);
        }
        return;
    }
    if (Score < CrowdDullScore)
    {
        Crowd_Bored += 2;
    }
    else
    {
        Crowd_Bored = 0;
    }
    Volume = (Score * SfxUnityGain) / CrowdLoudestScore;
    if (Volume > SfxUnityGain)
    {
        Volume = SfxUnityGain;
    }
    if (Volume < SfxUnityGain / 4)
    {
        Volume = SfxUnityGain / 4;
    }
    else
    {
        SFX_PlayX(SND_CROWDAPPLAUSE, Volume / 2, 0);
    }
    SFX_PlayX(SND_CROWDOW, Volume, 0);
}

/**
 * Let the crowd boo in career mode, a little louder on one side or the other.
 *
 * @param Volume Volume before each side is varied by up to a tenth.
 */
void Crowd_Boo(Sint32 Volume)
{
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    SFX_PlayLR(SND_CROWDBOO, Volume * (Rnd(20) + 90) / 100, Volume * (Rnd(20) + 90) / 100, 0);
}
