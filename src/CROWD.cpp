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

/** Sound aliases used for the crowd layers. */
enum {
    CrowdAmbience = 44,
    CrowdApplause = 46,
    CrowdGasp = 47,
    CrowdCheer = 48,
    CrowdOww = 49,
    CrowdBoo = 50,
    CrowdNonCompetitionCheer = 222,
    CrowdNonCompetitionGasp = 223
};

static const Sint32 CrowdVoiceCount = 1;
static const Sint32 CrowdReactionThreshold = SfxUnityGain / 8;

/** Runtime state for one ambient crowd voice. */
struct SCrowd {
    Sint32 Voice;
    Sint32 VolL;
    Sint32 VolR;
    Sint32 TargetL;
    Sint32 TargetR;
    Sint32 Pitch;
};

SCrowd Crowd[CrowdVoiceCount] = {};

Sint32 Crowd_Bored = 0;

void Crowd_Boo(Sint32 volume);

/** Crowd set-up; does nothing. */
void Crowd_Init(void)
{
}

/**
 * Start the crowd ambience in career mode with both channels silent.
 */
void Crowd_Start(void)
{
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    Crowd_Bored = 0;
    for (Sint32 i = 0; i < CrowdVoiceCount; ++i)
    {
        Crowd[i].Voice = SFX_PlayX(CrowdAmbience, 0, 0);
        printf("Pitch = %d \n", SFX_GetVoicePitch(Crowd[i].Voice));
        Crowd[i].VolL = Crowd[i].TargetL = Crowd[i].TargetR = Crowd[i].VolR = 0;
    }
}

/** Stops every active crowd ambience voice. */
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
 * Moves a scalar toward a target without overshooting it.
 *
 * @param Value Value updated in place.
 * @param Target Desired value.
 * @param Step Maximum change for this update.
 * @return Nonzero when the input had not yet reached the target.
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
        Value = Value + Step;
    }
    else
    {
        Value = Value - Step;
    }
    return 1;
}

/** Updates crowd voice panning and triggers boredom-driven boos. */
void Crowd_Update(void)
{
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    for (Sint32 i = 0; i < CrowdVoiceCount; ++i)
    {
        if (Crowd[i].Voice != 0)
        {
            if (Crowd_MoveTowards(Crowd[i].VolL, Crowd[i].TargetL, 100) ||
                Crowd_MoveTowards(Crowd[i].VolR, Crowd[i].TargetR, 100))
            {
                SFX_ModifyVol(Crowd[i].Voice, (Crowd[i].VolL * 2) / 3,
                              (Crowd[i].VolR * 2) / 3);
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
 * Plays a positive crowd reaction, with competition-specific layering.
 *
 * @param Score Score awarded by the current trick.
 */
void Crowd_Cheer(Sint32 Score)
{
    Sint32 Volume;

    if (Score == 0 || !Levels[GLevel].Crowd || GNumberOfPlayers >= 2)
        return;

    if (Levels[GLevel].isCompetition == 0)
    {
        if (Score > 15000)
        {
            // At 50,000 points the reaction reaches full volume.
            Sint32 Volume = (Score * (SfxUnityGain / 8)) / 6250;
            if (Volume > SfxUnityGain)
                Volume = SfxUnityGain;
            SFX_PlayX(CrowdNonCompetitionCheer, Volume, 0);
        }
        return;
    }
    if (Crowd_Bored)
    {
        if (Score >= 100)
            Crowd_Bored = 0;
        else
            --Crowd_Bored;
    }
    Volume = (Score * SfxUnityGain) / 1000;
    if (Volume > SfxUnityGain)
    {
        Volume = SfxUnityGain;
    }
    if (Volume > CrowdReactionThreshold)
    {
        SFX_PlayX(CrowdCheer, Volume, 0);
        SFX_PlayX(CrowdApplause, Volume, 0);
        if (Score >= 8000)
        {
            SFX_PlayX(CrowdOww, Volume, 0);
        }
    }
    else if (Score >= 400)
    {
        SFX_PlayX(CrowdApplause, Volume * 4, 0);
    }
}

/**
 * Plays the crowd's injury reaction and increments its boredom state.
 *
 * @param Speed Bail speed used to scale the reaction volume.
 */
void Crowd_Oww(Sint32 Speed)
{
    Sint32 Volume;
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    ++Crowd_Bored;
    Volume = (Speed * SfxUnityGain) / 80;
    if (Volume > SfxUnityGain)
    {
        Volume = SfxUnityGain;
    }
    if (Volume < CrowdReactionThreshold)
    {
        Volume = CrowdReactionThreshold;
    }
    SFX_PlayX(CrowdOww, Volume, 0);
}

/**
 * Plays a stronger crowd reaction and updates competition boredom.
 *
 * @param Score Score awarded by the current trick.
 */
void Crowd_Ahh(Sint32 Score)
{
    Sint32 Volume;

    if (!Levels[GLevel].Crowd || GNumberOfPlayers >= 2)
        return;

    if (Levels[GLevel].isCompetition == 0)
    {
        if (Score > 15000)
        {
            // At 50,000 points the reaction reaches full volume.
            Sint32 Volume = (Score * (SfxUnityGain / 8)) / 6250;
            if (Volume > SfxUnityGain)
                Volume = SfxUnityGain;
            SFX_PlayX(CrowdNonCompetitionGasp, Volume, 0);
        }
        return;
    }
    if (Score < 100)
    {
        Crowd_Bored += 2;
    }
    else
    {
        Crowd_Bored = 0;
    }
    Volume = (Score * SfxUnityGain) / 1000;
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
        SFX_PlayX(CrowdApplause, Volume / 2, 0);
    }
    SFX_PlayX(CrowdGasp, Volume, 0);
}

/**
 * Emits a randomized stereo boo while crowd ambience is active.
 *
 * @param Volume Base reaction volume before left/right randomization.
 */
void Crowd_Boo(Sint32 Volume)
{
    if (!Levels[GLevel].Crowd || GGame != GAME_CAREER)
        return;

    Sint16 vl = Volume * (Rnd(20) + 90) / 100;
    Sint16 vr = Volume * (Rnd(20) + 90) / 100;
    SFX_PlayLR(CrowdBoo, vl, vr, 0);
}
