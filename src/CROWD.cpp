// CROWD.cpp -- Crowd sounds: the ambient crowd voice and the cheers, gasps,
// groans and boos that follow the skater's tricks and bails.
// Object: CROWD.CPP, text 0x80020AAC-0x80021224

#include "MAIN.h"
#include "CROWD.h"
#include "GLEVEL.h"
#include "SFX.h"
#include "STATS.h"
#include "UTILS.h"
#include <STDIO.H>

/** Runtime state for the single ambient crowd voice. */
struct SCrowd {
    int Voice;
    int VolL;
    int VolR;
    int TargetL;
    int TargetR;
    int Pitch;
};

SCrowd Crowd[1] = {};

int Crowd_Bored = 0;

// Prototypes
void Crowd_Boo(int volume);

// Functions

/** Crowd set-up; does nothing. */
void Crowd_Init(void)
{
}

/**
 * On a level with a crowd, when GGame is 1, clears the boredom count and starts
 * the crowd ambience voice with both channel volumes at zero.
 */
void Crowd_Start(void)
{
    int i;

    if ((Levels[GLevel].Crowd != 0) && (GGame == 1))
    {
        Crowd_Bored = 0;
        for (i = 0; i < 1; i++)
        {
            Crowd[i].Voice = SFX_PlayX(44, 0, 0);
            printf("Pitch = %d \n",
                   SFX_GetVoicePitch(Crowd[i].Voice));
            Crowd[i].VolL = Crowd[i].TargetL = Crowd[i].TargetR = Crowd[i].VolR = 0;
        }
    }
}

/** Stops every active crowd ambience voice. */
void Crowd_Stop(void)
{
    int i;

    if ((Levels[GLevel].Crowd != 0) && (i = 0, GGame == 1))
    {
        do
        {
            if (Crowd[i].Voice != 0)
            {
                SFX_Stop(Crowd[i].Voice);
            }
            Crowd[i].Voice = 0;
            i = i + 1;
        } while (i < 1);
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
int Crowd_MoveTowards(int &Value, int Target, int Step)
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
    int i;

    if ((Levels[GLevel].Crowd != 0) && (GGame == 1))
    {
        for (i = 0; i < 1; i++)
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
                    Crowd[i].TargetL = Rnd(0x2000);
                    Crowd[i].TargetR = Rnd(0x2000);
                }
            }
        }
        if ((Crowd_Bored != 0) && (Rnd(50) == 0))
        {
            Crowd_Boo(Crowd_Bored << 13);
            Crowd_Bored--;
        }
    }
}

/**
 * Plays a positive crowd reaction, with competition-specific layering.
 *
 * @param Score Score awarded by the current trick.
 */
void Crowd_Cheer(int Score)
{
    if (((Score != 0) && (Levels[GLevel].Crowd != 0)) && (GNumberOfPlayers < 2))
    {
        if (Levels[GLevel].isCompetition == 0)
        {
            if (Score < 15001)
            {
                return;
            }
            int Volume = (Score << 11) / 6250;
            if (0x4000 < Volume)
            {
                Volume = 0x4000;
            }
            SFX_PlayX(222, Volume, 0);
            return;
        }
        if (Crowd_Bored != 0)
        {
            if (Score < 100)
            {
                goto reduce_boredom;
            }
            Crowd_Bored = 0;
            goto update_volume;
        reduce_boredom:
            Crowd_Bored--;
        }
    update_volume:
        int Volume = (Score << 14) / 1000;
        if (0x4000 < Volume)
        {
            Volume = 0x4000;
        }
        if (Volume >= 2049)
        {
            short vshort = Volume;
            SFX_PlayX(48, vshort, 0);
            SFX_PlayX(46, vshort, 0);
            if (Score >= 8000)
            {
                SFX_PlayX(49, vshort, 0);
            }
            return;
        }
        else
        {
            if (Score < 400)
            {
                return;
            }
            SFX_PlayX(46, (short)(Volume << 2), 0);
            return;
        }
    }
}

/**
 * Plays the crowd's injury reaction and increments its boredom state.
 *
 * @param Speed Bail speed used to scale the reaction volume.
 */
void Crowd_Oww(int Speed)
{
    int Volume;
    if ((Levels[GLevel].Crowd != 0) && (GGame == 1))
    {
        Crowd_Bored = Crowd_Bored + 1;
        Volume = (Speed << 14) / 80;
        if (0x4000 < Volume)
        {
            Volume = 0x4000;
        }
        if (Volume < 0x800)
        {
            Volume = 0x800;
        }
        SFX_PlayX(49, Volume, 0);
    }
}

/**
 * Plays a stronger crowd reaction and updates competition boredom.
 *
 * @param Score Score awarded by the current trick.
 */
void Crowd_Ahh(int Score)
{
    int Volume;

    if ((Levels[GLevel].Crowd != 0) && (GNumberOfPlayers < 2))
    {
        if (Levels[GLevel].isCompetition == 0)
        {
            int Volume;
            if (Score < 15001)
            {
                return;
            }
            Volume = (Score << 11) / 6250;
            if (0x4000 < Volume)
            {
                Volume = 0x4000;
            }
            SFX_PlayX(223, Volume, 0);
            return;
        }
        if (Score < 100)
        {
            Crowd_Bored = Crowd_Bored + 2;
        }
        else
        {
            Crowd_Bored = 0;
        }
        Volume = (Score << 14) / 1000;
        if (0x4000 < Volume)
        {
            Volume = 0x4000;
        }
        if (Volume < 0x1000)
        {
            Volume = 0x1000;
        }
        else
        {
            SFX_PlayX(0x2e, (short)((unsigned int)((Volume + ((unsigned int)Volume >> 0x1f)) * 0x8000) >> 0x10),
                      0);
        }
        SFX_PlayX(47, Volume, 0);
    }
}

/**
 * Emits a randomized stereo boo while crowd ambience is active.
 *
 * @param Volume Base reaction volume before left/right randomization.
 */
void Crowd_Boo(int Volume)
{
    short vl;
    short vr;
    int iVar1;
    int iVar2;

    if ((Levels[GLevel].Crowd != 0) && (GGame == 1))
    {
        iVar1 = Rnd(20);
        vl = (short)((Volume * (iVar1 + 90)) / 100);
        iVar2 = Rnd(20);
        vr = (short)((Volume * (iVar2 + 90)) / 100);
        SFX_PlayLR(50, vl, vr, 0);
    }
}
