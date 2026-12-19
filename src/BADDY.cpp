// BADDY.cpp -- Scripted baddies: the script interpreter shared by every
// scripted object, and script-only actors with looping sounds, smoke jets and
// rain.
// Object: BADDY.CPP, text 0x8004080C-0x80042364

#include "BADDY.h"
#include "M3D.h"

#include "globals.h"
#include "BIT.h"
#include "CAMERALIST.h"
#include "VIDEOINFO.h"
#include "SVIDEOINFO.h"
#include "VIDEO.h"
#include "GAMEFMV.h"
#include "TRIGSTATE.h"
#include "SOUNDLEVELS.h"
#include "CBADDY.h"
#include "MAIN.h"
#include "MECH.h"
#include "OB.h"
#include "CITEM.h"
#include "CBODY.h"
#include "CSUPER.h"
#include "CPOWERUP.h"
#include "SPOOL.h"
#include "TRIG.h"
#include "TRIGOBJECT.h"
#include "PANEL.h"
#include "CCAMERA.h"

// Fixed-point vector operators.
#include "CVECTOROPS.h"
#include "ZEROVECTOR.h"
#include "SFX.h"
#include "MEM.h"
#include "CAREER.h"
#include "UTILS.h"
#include "POWERUP.h"
#include "SMOKE.h"
#include "FLASH.h"
#include <STDIO.H>
#include "MECHLIST.h"
#include "BODYLISTS.h"
#include "SFXV.h"
#include "CBIT.h"
#include "CSPARK.h"
#include "CSPECIALDISPLAY.h"
#include "CTEXTUREDRIBBON.h"
#include "CSMOKEJET.h"
#include "SLINESEG.h"
#include "CGPOLYLINE.h"

struct CBruce;

/** One rain streak: its velocity and the line drawn for it. */
struct SRainEntry {
    struct CVector vel;
    struct CGPolyLine *p_line;
};

// Globals

struct CGPolyLine;

/** Clear the three components of a CVector. */
static inline void Baddy_ClearVector(CVector &vector)
{
    vector.vz = 0;
    vector.vy = 0;
    vector.vx = 0;
}

// Globals
int NumBaddies = 0;
int NumGenericBaddies = 0;
int NumHoverSWATS = 0;
int NumZombies = 0;
CBody *BaddyList;

// Functions

/**
 * Initialize CBaddy defaults and bump the active baddy count.
 *
 * Address:   0x8004080C
 * CBaddy::CBaddy(void)
 */
CBaddy::CBaddy()
{
    mNode = 0xFFFF;
    mRMinor = 128;
    mVerticalCompliance = 32;
    mPushVal = 64;
    mWaitTimer = 0;
    mpWeaponAttributes = 0;
    mLoopingSound = 0;
    mLoopingSoundUpdate = -1;
    NumBaddies++;
}

/**
 * Destroy CBaddy-owned sound state.
 *
 * Address:   0x80040880
 * CBaddy::~CBaddy()
 */
CBaddy::~CBaddy()
{
    int cnt = NumBaddies;
    int scriptData = mLoopingSound;
    NumBaddies = cnt - 1;
    if (scriptData != 0)
    {
        SFX_Stop(scriptData);
    }
}

/**
 * Send the death pulse once, mark the body dead and hide the item.
 *
 * Address:   0x800408F4
 * CBaddy::Die(void)
 */
void CBaddy::Die()
{
    if (IsDead() == 0)
    {
        SendDeathPulse();
        mCBodyFlags |= MarkedDead;
        mFlags |= M3dItem_HiddenInBothViews;
    }
}

/**
 * Send the death pulse once for a valid linked trigger node.
 *
 * Address:   0x80040940
 * CBaddy::SendDeathPulse(void)
 */
void CBaddy::SendDeathPulse()
{
    ushort node;

    if ((mDeathPulseSent == '\0') &&
        (mNode != 0xffff)) {
        node = mNode;
        mDeathPulseSent = '\x01';
        Trig_SendPulse((ushort *)(OffsetList[node] + 3));
    }
}

/**
 * Advance the script pointer past the endif (0x4120) that closes the current
 * conditional block.  Nested conditionals (opcodes 0x4112-0x4116) are
 * counted so that their own endifs are skipped; the scan also stops after
 * reading an end-of-script word (0x4100).
 *
 * Address:   0x8004099C
 * CBaddy::SkipToEndif(void)
 */
void CBaddy::SkipToEndif()
{
    int conditionals = 0;
    int endif_cmd = 16672;
    int if_cmd = 0x4100;
    Uint16 token;
    do
    {
        Uint16 *scriptPtr = mpScript;
        token = *scriptPtr;
        mpScript = scriptPtr + 1;
        if (token == endif_cmd)
        {
            if (conditionals == 0)
                return;
            conditionals--;
        }
        else
        {
            if ((Uint32)(token - 16658) < 5)
            {
                conditionals++;
            }
        }
    } while (token != if_cmd);
}

/**
 * Run the baddy's script from p_script until a command pauses it or the
 * end-of-script word (0x4100) is reached.  Words with bit 0x4000 set are
 * commands passed to ExecuteCommand; words with bit 0x2000 set are variable
 * assignments passed to SetVariable.  Reaching the end of the script clears
 * mDoScript; a pause leaves mpScript at the point to resume from.
 *
 * Address:   0x800409F4
 * CBaddy::ParseScript(unsigned short *)
 *
 * @param p_script  Script command stream to execute.
 */
void CBaddy::ParseScript(Uint16 *p_script)
{
    mpScript = p_script;
    Uint16 cmd = *p_script;
    if (cmd == 0x4100)
        goto end_mark;
    do
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 command = *scriptPtr;
        scriptPtr++;
        mpScript = scriptPtr;
        if (command & 0x4000)
        {
            int result = ExecuteCommand(command);
            if (result == 0)
                goto ret0;
            goto loop_cont;
        }
        {
            int masked = command & 0x2000;
            if (masked)
            {
                SetVariable(command);
            }
        }
    loop_cont:
        ;
        Uint16 *scriptPtr2 = mpScript;
        cmd = *scriptPtr2;
    } while (cmd != 0x4100);
end_mark:
    mDoScript = 0;
ret0:
    ;
}

/**
 * Execute one script command common to every baddy, reading its operands
 * from mpScript.  The command set covers script flow (labels, jumps, jumps
 * into a trigger node's script, and the if-flags / compare-variables
 * conditionals), adding to or subtracting from variables, waiting (a frame
 * count, or until input bit 0 is set), stopping the script, animation,
 * item flags and death, sounds and music fades, sparks, screen flash, camera
 * shake, power-up creation, water level and damage, trigger signals and
 * pulses, and the career goal counter.  Operands flagged with 0x2000 are
 * read through GetVariable.  FMV commands are consumed and ignored.
 *
 * Address:   0x80040AB4
 * CBaddy::ExecuteCommand(unsigned short)
 *
 * @param command  Script opcode to execute.
 * @return 0 when script execution must pause; otherwise 1.
 */
int CBaddy::ExecuteCommand(unsigned short command)
{
    int dispatchCommand = command;

    // Dispatch through a comparison tree over the sparse opcodes.
    if (command == 0x4281)
    {
        goto command_4281;
    }
    if (dispatchCommand < 0x4282)
    {
        if (command == 0x4115)
        {
            goto command_4115;
        }
        if (dispatchCommand < 0x4116)
        {
            if (command == 0x4107)
            {
                goto command_4107;
            }
            if (dispatchCommand < 0x4108)
            {
                if (command == 0x4104)
                {
                    goto command_4104;
                }
                if (dispatchCommand < 0x4105)
                {
                    if (command == 0x4101)
                    {
                        goto command_4101;
                    }
                    if (command == 0x4102)
                    {
                        goto command_4102;
                    }
                    goto command_default;
                }
                if (command == 0x4105)
                {
                    goto command_4105;
                }
                if (command == 0x4106)
                {
                    goto command_4106;
                }
                goto command_default;
            }
            if (command == 0x4112)
            {
                goto command_4112;
            }
            if (dispatchCommand < 0x4113)
            {
                if (dispatchCommand < 0x4110)
                {
                    goto command_default;
                }
                goto command_4110_4111;
            }
            if (command == 0x4113)
            {
                goto command_4113;
            }
            if (command == 0x4114)
            {
                goto command_4114;
            }
            goto command_default;
        }

        if (command == 0x4203)
        {
            goto command_4203;
        }
        if (dispatchCommand < 0x4204)
        {
            if (command == 0x4200)
            {
                goto command_4200;
            }
            if (dispatchCommand < 0x4201)
            {
                if (command == 0x4116)
                {
                    goto command_4116;
                }
                goto command_default;
            }
            if (command == 0x4201)
            {
                goto command_4201;
            }
            if (command == 0x4202)
            {
                goto command_4202;
            }
            goto command_default;
        }
        if (command == 0x4226)
        {
            goto command_4226;
        }
        if (dispatchCommand < 0x4227)
        {
            if (command == 0x4204)
            {
                goto command_4204;
            }
            if (command == 0x4205)
            {
                goto command_4205;
            }
            goto command_default;
        }
        if (command == 0x4240)
        {
            goto command_4240;
        }
        if (dispatchCommand < 0x4241)
        {
            if (command == 0x4227)
            {
                goto command_4227;
            }
            goto command_default;
        }
        if (command == 0x4280)
        {
            goto command_4280;
        }
        goto command_default;
    }

    if (command == 0x429D)
    {
        goto command_429D;
    }
    if (dispatchCommand < 0x429E)
    {
        if (command == 0x4295)
        {
            goto command_default;
        }
        if (dispatchCommand < 0x4296)
        {
            if (command == 0x4292)
            {
                goto command_4292;
            }
            if (dispatchCommand < 0x4293)
            {
                if (command == 0x4290)
                {
                    goto command_4290;
                }
                if (command == 0x4291)
                {
                    goto command_4291;
                }
                goto command_default;
            }
            if (command == 0x4293)
            {
                goto command_4293;
            }
            if (command == 0x4294)
            {
                goto command_4294;
            }
            goto command_default;
        }
        if (command == 0x4298)
        {
            goto command_4298;
        }
        if (dispatchCommand < 0x4299)
        {
            if (command == 0x4296)
            {
                goto command_4296;
            }
            if (command == 0x4297)
            {
                goto command_4297;
            }
            goto command_default;
        }
        if (command == 0x429A)
        {
            goto command_429A;
        }
        if (dispatchCommand < 0x429A)
        {
            goto command_4299;
        }
        if (command == 0x429C)
        {
            goto command_429C;
        }
        goto command_default;
    }

    if (command == 0x42B0)
    {
        goto command_42B0;
    }
    if (dispatchCommand < 0x42B1)
    {
        if (command == 0x42A2)
        {
            goto command_42A2;
        }
        if (dispatchCommand < 0x42A3)
        {
            if (command == 0x429E)
            {
                goto command_429E;
            }
            if (command == 0x42A0)
            {
                goto command_42A0;
            }
            goto command_default;
        }
        if (command == 0x42A3)
        {
            goto command_default;
        }
        if (command == 0x42A6)
        {
            goto command_42A6;
        }
        goto command_default;
    }
    if (dispatchCommand < 0x42B5)
    {
        if (dispatchCommand < 0x42B3)
        {
            goto command_42B1_42B2;
        }
        goto command_42B3_42B4;
    }
    if (command == 0x42C0)
    {
        goto command_42C0;
    }
    goto command_default;

    {
    command_42A0:
    {
        unsigned short type = *mpScript++;
        if (type & 0x2000)
        {
            type = GetVariable(type);
        }

        unsigned int flags = *mpScript++;
        int lifetime = *mpScript++;
        int gravity = *mpScript++;
        CPowerUp *p_powerup = PowerUp_Create(
            type, mPos,
            flags, lifetime, ZeroVector);
        if (p_powerup)
        {
            p_powerup->SetGravity(gravity << 12, 5);
        }
        return 1;
    }

    command_429E:
        if (mpCreatedByPlayer != 0)
        {
            if ((CBody *)mpCreatedByPlayer ==
                MechList)
            {
                CurrentWaterLevel = mPos.vy;
                goto command_default;
            }
            CurrentWaterLevel2 = mPos.vy;
            goto command_default;
        }
        CurrentWaterLevel = mPos.vy;
        CurrentWaterLevel2 = CurrentWaterLevel;
        goto command_default;

    command_42A2:
        CurrentWaterDamage = *mpScript++;
        goto command_default;

    command_429A:
    command_42A6:
    {
        CVector pos;
        if (command == 0x429A)
        {
            unsigned short node = *mpScript++;
            if (node & 0x2000)
            {
                node = GetVariable(node);
            }
            Trig_GetPosition(pos, node);
        }
        else
        {
            pos = mPos;
        }
        switch (*mpScript++)
        {
        case 0:
        case 1:
            break;
        case 2:
            GetScriptValue();
            mpScript += 2;
            goto command_default;
        }
        return 1;
    }

    command_4227:
    {
        unsigned short interval = *mpScript++;
        if (interval)
        {
            mComplexSurfaceInterval = interval;
            mComplexSurfaceTimer = 0;
            mSpecificFlags |= 2;
            goto command_default;
        }
        mSpecificFlags &= ~2U;
        goto command_default;
    }

    command_4298:
    {
        unsigned short shake = *mpScript++;
        if (shake & 0x2000)
        {
            shake = GetVariable(shake);
        }

        if (CameraList == 0)
        {
            return 1;
        }
        if (shake == 0)
        {
            ((CCamera *)CameraList)->Shake(
                mPos,
                CAMERASHAKE_SMALL);
            return 1;
        }
        if (shake == 1)
        {
            ((CCamera *)CameraList)->Shake(
                mPos,
                CAMERASHAKE_MEDIUM);
            return 1;
        }
        ((CCamera *)CameraList)->Shake(
            mPos,
            CAMERASHAKE_BIG);
        return 1;
    }

    command_4296:
        SFX_MIDIFadeIn(*mpScript++);
        return 1;

    command_4297:
        SFX_MIDIFadeOut(*mpScript++);
        return 1;

    command_4299:
        printf("ignoring script cmd: setting fmv track %d\n", *mpScript++);
        return 1;

    command_4293:
    {
        unsigned int *p_checksum = (unsigned int *)
            (((unsigned int)mpScript + 3) & ~3U);
        printf("ignoring script cmd: setting fmv checksum %x\n", p_checksum);
        mpScript = (unsigned short *)(p_checksum + 1);
        goto command_default;
    }

    command_4294:
        printf("ignoring script cmd: starting fmv\n");
        return 1;

    command_429D:
        printf("ignoring script cmd: starting framebuffer fmv\n");
        return 1;

    command_42B1_42B2:
    {
        unsigned short node = *mpScript++;
        if (node & 0x2000)
        {
            node = GetVariable(node);
        }
        unsigned short *p_links = Trig_GetLinksPointer(node);
        if (command == 0x42B1)
        {
            SendSignalToLinks(p_links);
        }
        else
        {
            Trig_SendPulse(p_links);
        }
        return 1;
    }

    command_42B3_42B4:
    {
        unsigned short node = *mpScript++;
        if (node & 0x2000)
        {
            node = GetVariable(node);
        }
        if (command == 0x42B3)
        {
            SendSignalToNode(BaddyList, node);
            SendSignalToNode(EnvironmentalObjectList, node);
        }
        else
        {
            Trig_SendPulseToNode(node);
        }
        return 1;
    }

    command_42C0:
    {
        unsigned short goal = *mpScript++;
        if ((GGame == 1) && !Career_Got(1) &&
            ((GVInfo1.VideoMode ^ VIDEO_PLAYBACK) != 0))
        {
            Panel_GoalCounter(goal);
        }
        return 1;
    }

    command_42B0:
    {
        char *p_string = (char *)mpScript;
        while (*p_string)
        {
            ++p_string;
        }
        if ((unsigned int)p_string & 1)
        {
            mpScript = (unsigned short *)(p_string + 1);
        }
        else
        {
            mpScript = (unsigned short *)(p_string + 2);
        }
        return 1;
    }

    command_4226:
        Baddy_ClearVector(
            mVel);
        goto command_default;

    command_4200:
    {
        InitItem((char *)mpScript);
        char *p_string = (char *)mpScript;
        while (*p_string)
        {
            ++p_string;
        }
        if ((unsigned int)p_string & 1)
        {
            mpScript = (unsigned short *)(p_string + 1);
        }
        else
        {
            mpScript = (unsigned short *)(p_string + 2);
        }
        return 1;
    }

    command_4106:
    {
        CVector dummy;
        unsigned short node = *mpScript++;
        if (node & 0x2000)
        {
            node = GetVariable(node);
        }
        unsigned short *pNode = Trig_GetPosition(dummy, node);
        mpScript = pNode + 3;
        return 1;
    }

    command_4104:
    {
        unsigned short label = *mpScript++;
        mpScriptLabel[label] = mpScript;
        goto command_default;
    }

    command_4105:
    {
        unsigned short *p_return = mpScript;
        while (*mpScript != 0x4100)
        {
            unsigned short script_command = *mpScript++;
            if (script_command == 0x4104)
            {
                unsigned short label = *mpScript++;
                mpScriptLabel[label] = mpScript;
            }
        }
        mpScript = p_return;
        goto command_default;
    }

    command_4101:
    {
        unsigned short label = *mpScript++;
        mpScript = mpScriptLabel[label];
        goto command_default;
    }

    command_4102:
    {
        unsigned short label = *mpScript++;
        mpScript = mpScriptLabel[label];
        return 0;
    }

    command_4116:
    {
        unsigned int flags = *mpScript++;
        if ((mSpecificFlags & flags) == 0)
        {
            goto command_default;
        }
        goto skip_to_endif;
    }

    command_4115:
    {
        unsigned int flags = *mpScript++;
        if ((mSpecificFlags & flags) == flags)
        {
            goto command_default;
        }
        goto skip_to_endif;
    }

    command_4110_4111:
    {
        unsigned short dummy_script[8];
        int dummy_script_index = 0;
        int var_id = *mpScript++;
        unsigned short *p_start = mpScript;
        int v0 = GetVariable(var_id);
        if (p_start != mpScript)
        {
            do
            {
                dummy_script[dummy_script_index] = *p_start++;
                ++dummy_script_index;
            }
            while (p_start != mpScript);
        }

        int v1 = *mpScript++;
        if (v1 & 0x2000)
        {
            v1 = GetVariable(v1);
        }
        dummy_script[dummy_script_index] =
            (command == 0x4110) ? v0 + v1 : v0 - v1;

        p_start = mpScript;
        mpScript = dummy_script;
        SetVariable(var_id);
        mpScript = p_start;
        goto command_default;
    }

    command_4112:
    {
        int v0 = *mpScript++;
        if (v0 & 0x2000)
        {
            v0 = GetVariable(v0);
        }

        int v1 = *mpScript++;
        if (v1 & 0x2000)
        {
            v1 = GetVariable(v1);
        }

        if (v1 < v0)
        {
            goto command_default;
        }
        goto skip_to_endif;
    }

    command_4113:
    {
        int v0 = *mpScript++;
        if (v0 & 0x2000)
        {
            v0 = GetVariable(v0);
        }

        int v1 = *mpScript++;
        if (v1 & 0x2000)
        {
            v1 = GetVariable(v1);
        }

        if (v0 < v1)
        {
            goto command_default;
        }
        goto skip_to_endif;
    }

    command_4114:
    {
        int v0 = *mpScript++;
        if (v0 & 0x2000)
        {
            v0 = GetVariable(v0);
        }

        int v1 = *mpScript++;
        if (v1 & 0x2000)
        {
            v1 = GetVariable(v1);
        }

        if (v0 == v1)
        {
            goto command_default;
        }
    }

    skip_to_endif:
        SkipToEndif();
        return 1;

    command_4280:
    {
        mWaitTimer = *mpScript++;
        if (mWaitTimer & 0x2000)
        {
            mWaitTimer =
                GetVariable(mWaitTimer);
        }
        return 0;
    }

    command_4281:
        if (mInputFlagsCopy & 1)
        {
            return 1;
        }
        --mpScript;
        return 0;

    command_4240:
        mDoScript = 0;
        return 0;

    command_4107:
        return 0;

    command_4201:
    {
        int anim = *mpScript++;
        int direction = *mpScript++;
        CycleAnim(anim, direction);
        return 1;
    }

    command_4202:
        RunAnim(*mpScript++, 0, -1, -1);
        return 1;

    command_4203:
        mFlags &= ~1;
        goto command_default;

    command_4204:
        mFlags |= M3dItem_HiddenInBothViews;
        goto command_default;

    command_4205:
    {
        Die();
        return 1;
    }

    command_4290:
        SFX_PlayX((short)*mpScript++, 0x2000, 0);
        return 1;

    command_4291:
        SFX_PlayPos(
            (short)*mpScript++,
            mPos, 0);
        return 1;

    command_4292:
    {
        unsigned short sparks = *mpScript++;
        if (BitCount >= 200)
        {
            return 1;
        }

        Bit_SetSparkTrajectory(
            mAngles);
        CSVector cone;
        cone.Set(512, 0x1000, 0);
        Bit_SetSparkTrajectoryCone(cone);
        Bit_SetSparkSize(1);
        Bit_SetSparkRGB(128, 128, 128);
        Bit_SetSparkFadeRGB(4, 4, 4);

        UseCacheForBits = 0;
        for (int i = 0; i < sparks; ++i)
        {
            if (Mem_GetFree(1) > 10000)
            {
                new CSpark(mPos, 32, 2 * ONE, 32);
            }
        }
        UseCacheForBits = 1;
        goto command_default;
    }

    command_429C:
        Flash_Screen(
            mpScript[0],
            mpScript[1],
            mpScript[2],
            mpScript[3], 0, mpScript[4]);
        mpScript += 5;
        goto command_default;

    command_default:
        return 1;
    }
}

/**
 * Consume the next script word, resolving virtual-variable references.
 *
 * @return Script literal or virtual variable value.
 */
unsigned short CBaddy::GetScriptValue()
{
    Uint16 *scriptPtr = mpScript;
    Uint16 value = *scriptPtr;
    mpScript = scriptPtr + 1;
    if ((value & 0x8000) == 0)
    {
        if (value & 0x2000)
        {
            value = GetVariable(value);
        }
    }
    return value;
}

/**
 * Store one script-visible baddy variable.
 *
 * Address:   0x800419A4
 * CBaddy::SetVariable(unsigned short)
 *
 * @param variable  Script variable selector.
 */
void CBaddy::SetVariable(unsigned short variable)
{
    switch (variable)
    {
    case 0x2135:
    {
        unsigned int *p_checksum =
            (unsigned int *)(((int)mpScript + 3) & ~3);
        unsigned int val = *p_checksum;
        mpScript = (Uint16 *)(p_checksum + 1);
        mDeadChecksum = val;
        break;
    }
    case 0x212f:
    {
        unsigned int *p_checksum =
            (unsigned int *)(((int)mpScript + 3) & ~3);
        Uint16 model = Spool_GetModel(
            *p_checksum, mRegion);
        mModel = model;
        mpScript = (Uint16 *)(p_checksum + 1);
        break;
    }
    case 0x2140:
    {
        int val = GetScriptValue();
        mPos.vx = (val << 16) >> 4;
        break;
    }
    case 0x2141:
    {
        int val = GetScriptValue();
        mPos.vy = (val << 16) >> 4;
        break;
    }
    case 0x2142:
    {
        int val = GetScriptValue();
        mPos.vz = (val << 16) >> 4;
        break;
    }
    case 0x2131:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        if (val != 0)
        {
            mFlags =
                mFlags | 8;
        }
        else
        {
            mFlags =
                mFlags & 0xFFF7;
        }
        break;
    }
    case 0x212e:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mVerticalCompliance = val;
        break;
    }
    case 0x212c:
    {
        Uint16 *scriptPtr = mpScript;
        Uint8 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mInputSignal = val;
        break;
    }
    case 0x212d:
    {
        Uint16 *scriptPtr = mpScript;
        Uint8 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mHit = val;
        break;
    }
    case 0x2100:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mHealth = val;
        break;
    }
    case 0x2101:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mRMinor = val;
        break;
    }
    case 0x2125:
    {
        Uint16 *p = mpScript;
        Uint16 idx = *p;
        p++;
        mpScript = p;
        Uint16 val2 = *p;
        p++;
        mBaddyAttributes[idx] = val2;
        mpScript = p;
        break;
    }
    case 0x2114:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mPattern = val;
        break;
    }
    case 0x2115:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mSubPattern = val;
        break;
    }
    case 0x2120:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 idx = *scriptPtr;
        mpScript = scriptPtr + 1;
        Uint16 val = GetScriptValue();
        mRegister[idx & 0xFF] = val;
        break;
    }
    case 0x2121:
    {
        Uint16 *scriptPtr = mpScript;
        short val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mAnimSpeed = val;
        break;
    }
    case 0x2122:
    {
        Uint16 *scriptPtr = mpScript;
        Uint16 val = *scriptPtr;
        mpScript = scriptPtr + 1;
        mGroundToOrigin = val;
        break;
    }
    }
}

/**
 * Read a script-visible baddy variable.
 *
 * Address:   0x80041C28
 * CBaddy::GetVariable(unsigned short)
 *
 * @param variable Script variable selector.
 * @return The selected signed 16-bit value, or zero when unavailable.
 */
short CBaddy::GetVariable(unsigned short variable)
{
    short value;

    switch (variable)
    {
    case 0x2136:
        value = GameFMV_CurrentFrame;
        break;

    case 0x2132:
        if (MechList != 0)
        {
            unsigned int dist = Utils_XZDist(
                this->mPos,
                MechList->mPos);
            if (dist >= 0x2000)
            {
                dist = 0x1FFF;
            }
            value = dist;
            break;
        }
        return 0x1FFF;

    case 0x2133:
        if (MechList != 0)
        {
            CVector eye_pos = this->mPos;
            eye_pos.vy -= this->mOriginToEye << 12;
            return (short)Utils_LineOfSight(
                eye_pos,
                MechList->mPos);
        }
        return 0;

    case 0x212E:
        value = this->mVerticalCompliance;
        break;

    case 0x212C:
        value = this->mInputSignal;
        break;

    case 0x212D:
        value = this->mHit;
        break;

    case 0x2140:
        value = (short)(this->mPos.vx >> 12);
        break;

    case 0x2141:
        value = (short)(this->mPos.vy >> 12);
        break;

    case 0x2142:
        value = (short)(this->mPos.vz >> 12);
        break;

    case 0x2150:
        if (MechList != 0)
        {
            return (short)(MechList->mPos.vx >> 12);
        }
        return 0;

    case 0x2151:
        if (MechList != 0)
        {
            return (short)(MechList->mPos.vy >> 12);
        }
        return 0;

    case 0x2152:
        if (MechList != 0)
        {
            return (short)(MechList->mPos.vz >> 12);
        }
        return 0;

    case 0x2100:
        value = this->mHealth;
        break;

    case 0x2129:
    {
        unsigned short *script = this->mpScript;
        unsigned short limit = *script;
        this->mpScript = script + 1;
        value = Rnd(limit);
        break;
    }

    case 0x2120:
    {
        unsigned short *script = this->mpScript;
        unsigned char index = *script;
        this->mpScript = script + 1;
        value = this->mRegister[index];
        break;
    }

    case 0x212A:
        value = this->mNode;
        break;

    case 0x212B:
    {
        unsigned short *script = this->mpScript;
        unsigned short node = *script;
        this->mpScript = script + 1;
        if (node & 0x2000)
        {
            node = GetVariable(node) & 0xFFFF;
        }

        unsigned short *p_links = Trig_GetLinksPointer(node);
        if (p_links[0] != 0)
        {
            return (short)p_links[1];
        }
        return 0;
    }

    default:
        return 0;
    }

    return value;
}

/**
 * Initialize a script-only baddy from trigger data and attach it to the baddy list.
 *
 * Address:   0x80041E80
 * CScriptOnlyBaddy::(short *, int)
 *
 * @param p_info  Packed position, angle, and script data.
 * @param node_index  Index of the baddy's trigger node in OffsetList.
 */
CScriptOnlyBaddy::CScriptOnlyBaddy(short *p_info, int node_index)
{
    CBruce *createdByPlayer = pCurrentPlayer;
    mpCreatedByPlayer = createdByPlayer;
    short *pos = SquirtPos(p_info);
    short *angles = SquirtAngles(pos);
    mpScript = (Uint16 *)angles;
    unsigned short flags = mFlags;
    mLoopingSoundUpdate = -1;
    unsigned short bodyFlags = mCBodyFlags;
    mDoScript = 1;
    mNode = node_index;
    flags |= M3dItem_HiddenInBothViews;
    bodyFlags &= ~0x10;
    mFlags = flags;
    mCBodyFlags = bodyFlags;
    AttachTo(&BaddyList);
    mRMinor = 0;
    mType = ScriptOnlyObjectType;
}

/**
 * Destroy script-only baddy effects and weather state.
 *
 * Address:   0x80041F38
 * CScriptOnlyBaddy::~CScriptOnlyBaddy()
 */
CScriptOnlyBaddy::~CScriptOnlyBaddy()
{
    DeleteFrom(&BaddyList);

    if (mLoopingSound != 0)
    {
        SFX_Stop(mLoopingSound);
    }

    {
        CSmokeJet *obj = mpSmokeJet;
        if (obj != 0)
        {
            delete obj;
        }
    }

    {
        SRainEntry *arr = mpWeather;
        if (arr != 0)
        {
            for (int i = 0; i < mWeatherData; i++)
            {
                int idx = i;
                SRainEntry *base = mpWeather;
                SRainEntry *p_entry = &base[idx];
                CGPolyLine *obj = p_entry->p_line;
                if (obj != 0)
                {
                    delete obj;
                }
            }
            Mem_Delete(mpWeather);
        }
    }

}

/**
 * Advance script state, looping audio, and rain streaks; the actor dies once
 * its script ends.
 *
 * Address:   0x80042054
 * CScriptOnlyBaddy::AI(void)
 */
void CScriptOnlyBaddy::AI()
{
    unsigned short inputFlags = mInputFlags;
    mFlags |= M3dItem_HiddenInBothViews;
    mInputFlagsCopy = inputFlags;

    if (inputFlags & 1)
    {
        mInputFlags = inputFlags & 0xFFFE;
        mInputSignal++;
    }

    if (mDoScript != 0)
    {
        if (mWaitTimer != 0)
        {
            mWaitTimer--;
        }
        else
        {
            ParseScript(mpScript);
        }
    }
    else
    {
        Die();
    }

    if (mLoopingSoundUpdate != -1 &&
        TTime % mLoopingSoundUpdate == 0)
    {
        int t = SFXLEVEL;
        unsigned int sound = mLoopingSound;
        SFXLEVEL = t * mLoopingSoundVol / 100;
        SFX_ModifyPos(
            sound,
            mPos,
            0);
        SFXLEVEL = t;
    }

    if (mpWeather != 0)
    {
        int ground = MechList->mShadowPos.vy;
        int i = 0;

        if (mWeatherData != 0)
        {
            CVector pos;

            do
            {
                SRainEntry *p_entry = &mpWeather[i];

                {
                    CGPolyLine *line = p_entry->p_line;
                    pos = line->mStart;
                }
                pos += p_entry->vel;

                if (ground < pos.vy)
                {
                    CVector offset;
                    int randomX = (Rnd(2400) - 1200) << 12;
                    int randomY = (Rnd(400) - 1200) << 12;
                    int randomZ = (Rnd(2400) - 1200) << 12;
                    offset.vx = randomX;
                    offset.vy = randomY;
                    offset.vz = randomZ;
                    pos = MechList->mPos + offset;
                }

                p_entry->p_line->mStart = pos;
                SLineSeg *segment = p_entry->p_line->mSegs;
                CVector offset =
                    (pos - p_entry->vel) + (CameraList->mVel >> 1);
                segment->End = offset;

                i++;
            } while (i < mWeatherData);
        }
    }
}

/**
 * Store one script variable.  Script-only actors add no variables of their
 * own; this passes straight through to CBaddy::SetVariable.
 *
 * Address:   0x80042344
 * CScriptOnlyBaddy::SetVariable(unsigned short)
 *
 * @param variable  Script variable selector.
 */
void CScriptOnlyBaddy::SetVariable(unsigned short variable)
{
    CBaddy::SetVariable(variable);
}

/**
 * Execute a script-only actor command (looping sounds, following the skater,
 * smoke jets and rain), passing any other command to CBaddy::ExecuteCommand.
 *
 * Address:   0x80042364
 * CScriptOnlyBaddy::ExecuteCommand(unsigned short)
 *
 * @param command  Script opcode to execute.
 * @return One when the command was handled, otherwise the base handler's result.
 */
int CScriptOnlyBaddy::ExecuteCommand(unsigned short command)
{
    CVector origin;
    int i;
    SRainEntry *p_entry;
    CVector offset;
    CGPolyLine *p_droplet;

    switch (command)
    {
    case 0x4507:
    {
        if (mLoopingSound != 0)
        {
            SFX_Stop(mLoopingSound);
        }

        unsigned short *script = mpScript;
        unsigned short sound = *script;
        mpScript = script + 1;
        unsigned int handle = SFX_PlayX(sound, 0x2000, 0);
        int volume = SFX_v;
        mLoopingSound = handle;
        mLoopingSoundUpdate = -1;
        mLoopingSoundVol = volume;
        break;
    }

    case 0x4508:
    {
        if (mLoopingSound != 0)
        {
            SFX_Stop(mLoopingSound);
        }

        unsigned short sound = *mpScript++;
        mLoopingSoundUpdate = *mpScript++;
        unsigned int handle = SFX_PlayPos(
            sound,
            mPos,
            0);
        int volume = SFX_v;
        mLoopingSound = handle;
        mLoopingSoundVol = volume;
        break;
    }

    case 0x4509:
        if (mLoopingSound != 0)
        {
            SFX_Stop(mLoopingSound);
        }
        mLoopingSound = 0;
        break;

    case 0x4506:
        if (MechList != 0)
        {
            mPos =
                MechList->mPos;
        }
        break;

    case 0x4700:
    {
        unsigned short *script = mpScript;
        unsigned short enabled = *script;
        mpScript = script + 1;
        if (enabled != 0)
        {
            mSpecificFlags |= 0x100;
        }
        else
        {
            mSpecificFlags &= ~0x100;
        }
        break;
    }

    case 0x4504:
        mpScript += 4;
        // Fall through: this variant skips four leading script parameters.
    case 0x429B:
    {
        CSmokeJet *smoke = new CSmokeJet(
            mPos, mAngles, mpScript[0], SMOKE_PERMANENT_LIFETIME,
            mpScript[1], mpScript[2], mpScript[3], mpScript[4],
            mpScript[5], ReflectionMapTextureChecksum);

        mpSmokeJet = smoke;
        smoke->mProtected = 1;
        mpScript += 6;
        break;
    }

    case 0x42A1:
    {
        CSmokeJet *smoke = new CSmokeJet(
            mPos, mAngles, mpScript[0], SMOKE_PERMANENT_LIFETIME,
            mpScript[1], mpScript[2], mpScript[3], mpScript[4],
            mpScript[5], SmokeJetTextureChecksum);

        mpSmokeJet = smoke;
        mpScript += 6;
        break;
    }

    case 0x429F:
    {
        CSmokeJet *smoke = mpSmokeJet;
        if (smoke != 0)
        {
            delete smoke;
        }
        mpSmokeJet = 0;
        break;
    }

    case 0x4503:
    {
        mWeatherData = GetScriptValue();
        SRainEntry *weather = (SRainEntry *)Mem_New(
            mWeatherData << 4, 0, 1);
        CBody *mech = MechList;
        unsigned int weatherCount = mWeatherData;
        mpWeather = weather;
        UseCacheForBits = 0;

        origin = mech->mPos;
        i = 0;
        if (weatherCount != 0)
        {
            do
            {
                p_entry = &mpWeather[i];

                int offsetX = (Rnd(2400) - 1200) << 12;
                int offsetY = (Rnd(400) - 1200) << 12;
                int offsetZ = (Rnd(2400) - 1200) << 12;
                offset.vx = offsetX;
                offset.vy = offsetY;
                offset.vz = offsetZ;
                offset += origin;

                int velocityX = (Rnd(16) - 8) << 12;
                int velocityY = (Rnd(48) + 48) << 12;
                int velocityZ = (Rnd(16) - 8) << 12;
                p_entry->vel.vx = velocityX;
                p_entry->vel.vy = velocityY;
                p_entry->vel.vz = velocityZ;

                p_droplet = new CGPolyLine(1);

                p_entry->p_line = p_droplet;
                p_droplet->mProtected = 1;
                p_droplet->mStart = offset;

                SLineSeg *segment = p_droplet->mSegs;
                segment->End =
                    (offset - p_entry->vel) + (CameraList->mVel >> 1);

                p_droplet->mStartR = 64;
                p_droplet->mStartG = 64;
                p_droplet->mStartB = 80;
                p_droplet->mSegs->r = 16;
                p_droplet->mSegs->g = 16;
                p_droplet->mSegs->b = 32;
                p_droplet->SetSemiTransparent();

                i++;
            } while (i < mWeatherData);
        }

        UseCacheForBits = 1;
        break;
    }

    default:
        return CBaddy::ExecuteCommand(command);
    }

    return 1;
}
