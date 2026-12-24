// BADDY.cpp -- Scripted baddies: the script interpreter shared by every
// scripted object, and script-only actors with looping sounds, smoke jets and
// rain.

#include "TYPES.h"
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
#include "SLINESEG.h"
#include "CGPOLYLINE.h"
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
#include "CBIT.h"
#include "CSPARK.h"
#include "CSPECIALDISPLAY.h"
#include "CTEXTUREDRIBBON.h"
#include "CSMOKEJET.h"

// Globals
Sint32 NumBaddies = 0;
Sint32 NumGenericBaddies = 0;
Sint32 NumHoverSWATS = 0;
Sint32 NumZombies = 0;
CBody *BaddyList;

// Functions

/**
 * Initialize CBaddy defaults and bump the active baddy count.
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
 */
CBaddy::~CBaddy()
{
    Sint32 cnt = NumBaddies;
    Sint32 scriptData = mLoopingSound;
    NumBaddies = cnt - 1;
    if (scriptData != 0)
    {
        SFX_Stop(scriptData);
    }
}

/**
 * Send the death pulse once, mark the body dead and hide the item.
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
 */
void CBaddy::SendDeathPulse()
{
    Uint16 node;

    if ((mDeathPulseSent == '\0') &&
        (mNode != 0xffff)) {
        node = mNode;
        mDeathPulseSent = '\x01';
        Trig_SendPulse((Uint16 *)(OffsetList[node] + 3));
    }
}

/**
 * Advance the script pointer past the endif (0x4120) that closes the current
 * conditional block.  Nested conditionals (opcodes 0x4112-0x4116) are
 * counted so that their own endifs are skipped; the scan also stops after
 * reading an end-of-script word (0x4100).
 */
void CBaddy::SkipToEndif()
{
    Sint32 conditionals = 0;
    Sint32 endif_cmd = 16672;
    Sint32 if_cmd = 0x4100;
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
            if (token >= 16658 && token <= 16662)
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
 * @param p_script  Script command stream to execute.
 */
void CBaddy::ParseScript(Uint16 *p_script)
{
    mpScript = p_script;
    while (*mpScript != 0x4100)
    {
        Uint16 command = *mpScript++;
        if (command & 0x4000)
        {
            if (ExecuteCommand(command) == 0)
                return;
        }
        else if (command & 0x2000)
        {
            SetVariable(command);
        }
    }
    mDoScript = 0;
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
 * @param command  Script opcode to execute.
 * @return 0 when script execution must pause; otherwise 1.
 */
Sint32 CBaddy::ExecuteCommand(Uint16 command)
{
    switch (command)
    {
    case 0x42A0:
    {
        Uint16 type = *mpScript++;
        if (type & 0x2000)
        {
            type = GetVariable(type);
        }

        Uint32 flags = *mpScript++;
        Sint32 lifetime = *mpScript++;
        Sint32 gravity = *mpScript++;
        CPowerUp *p_powerup = PowerUp_Create(
            type, mPos,
            flags, lifetime, ZeroVector);
        if (p_powerup)
        {
            p_powerup->SetGravity(gravity << 12, 5);
        }
        return 1;
    }

    case 0x429E:
        if (mpCreatedByPlayer != 0)
        {
            if (mpCreatedByPlayer ==
                MechList)
            {
                CurrentWaterLevel = mPos.vy;
                break;
            }
            CurrentWaterLevel2 = mPos.vy;
            break;
        }
        CurrentWaterLevel = mPos.vy;
        CurrentWaterLevel2 = CurrentWaterLevel;
        break;

    case 0x42A2:
        CurrentWaterDamage = *mpScript++;
        break;

    case 0x429A:
    case 0x42A6:
    {
        CVector pos;
        if (command == 0x429A)
        {
            Uint16 node = *mpScript++;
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
            break;
        }
        break;
    }

    case 0x4227:
    {
        Uint16 interval = *mpScript++;
        if (interval)
        {
            mComplexSurfaceInterval = interval;
            mComplexSurfaceTimer = 0;
            mSpecificFlags |= 2;
            break;
        }
        mSpecificFlags &= ~2;
        break;
    }

    case 0x4298:
    {
        Uint16 shake = *mpScript++;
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

    case 0x4296:
        SFX_MIDIFadeIn(*mpScript++);
        return 1;

    case 0x4297:
        SFX_MIDIFadeOut(*mpScript++);
        return 1;

    case 0x4299:
        printf("ignoring script cmd: setting fmv track %d\n", *mpScript++);
        return 1;

    case 0x4293:
    {
        Uint32 *p_checksum = (Uint32 *)
            (((Uint32)mpScript + 3) & ~3);
        printf("ignoring script cmd: setting fmv checksum %x\n", p_checksum);
        mpScript = (Uint16 *)(p_checksum + 1);
        break;
    }

    case 0x4294:
        printf("ignoring script cmd: starting fmv\n");
        return 1;

    case 0x429D:
        printf("ignoring script cmd: starting framebuffer fmv\n");
        return 1;

    case 0x42B1:
    case 0x42B2:
    {
        Uint16 node = *mpScript++;
        if (node & 0x2000)
        {
            node = GetVariable(node);
        }
        Uint16 *p_links = Trig_GetLinksPointer(node);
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

    case 0x42B3:
    case 0x42B4:
    {
        Uint16 node = *mpScript++;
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

    case 0x42C0:
    {
        Uint16 goal = *mpScript++;
        if ((GGame == 1) && !Career_Got(1) &&
            ((GVInfo1.VideoMode ^ VIDEO_PLAYBACK) != 0))
        {
            Panel_GoalCounter(goal);
        }
        return 1;
    }

    case 0x42B0:
    {
        char *p_string = (char *)mpScript;
        while (*p_string)
        {
            ++p_string;
        }
        if ((Uint32)p_string & 1)
        {
            mpScript = (Uint16 *)(p_string + 1);
        }
        else
        {
            mpScript = (Uint16 *)(p_string + 2);
        }
        return 1;
    }

    case 0x4226:
        mVel.Clear();
        break;

    case 0x4200:
    {
        InitItem((char *)mpScript);
        char *p_string = (char *)mpScript;
        while (*p_string)
        {
            ++p_string;
        }
        if ((Uint32)p_string & 1)
        {
            mpScript = (Uint16 *)(p_string + 1);
        }
        else
        {
            mpScript = (Uint16 *)(p_string + 2);
        }
        return 1;
    }

    case 0x4106:
    {
        CVector dummy;
        Uint16 node = *mpScript++;
        if (node & 0x2000)
        {
            node = GetVariable(node);
        }
        Uint16 *pNode = Trig_GetPosition(dummy, node);
        mpScript = pNode + 3;
        return 1;
    }

    case 0x4104:
    {
        Uint16 label = *mpScript++;
        mpScriptLabel[label] = mpScript;
        break;
    }

    case 0x4105:
    {
        Uint16 *p_return = mpScript;
        while (*mpScript != 0x4100)
        {
            Uint16 script_command = *mpScript++;
            if (script_command == 0x4104)
            {
                Uint16 label = *mpScript++;
                mpScriptLabel[label] = mpScript;
            }
        }
        mpScript = p_return;
        break;
    }

    case 0x4101:
    {
        Uint16 label = *mpScript++;
        mpScript = mpScriptLabel[label];
        break;
    }

    case 0x4102:
    {
        Uint16 label = *mpScript++;
        mpScript = mpScriptLabel[label];
        return 0;
    }

    case 0x4116:
    {
        Uint32 flags = *mpScript++;
        if ((mSpecificFlags & flags) != 0)
        {
            SkipToEndif();
        }
        break;
    }

    case 0x4115:
    {
        Uint32 flags = *mpScript++;
        if ((mSpecificFlags & flags) != flags)
        {
            SkipToEndif();
        }
        break;
    }

    case 0x4110:
    case 0x4111:
    {
        Uint16 dummy_script[8];
        Sint32 dummy_script_index = 0;
        Sint32 var_id = *mpScript++;
        Uint16 *p_start = mpScript;
        Sint32 v0 = GetVariable(var_id);
        while (p_start != mpScript)
        {
            dummy_script[dummy_script_index] = *p_start++;
            ++dummy_script_index;
        }

        Sint32 v1 = *mpScript++;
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
        break;
    }

    case 0x4112:
    {
        Sint32 v0 = *mpScript++;
        if (v0 & 0x2000)
        {
            v0 = GetVariable(v0);
        }

        Sint32 v1 = *mpScript++;
        if (v1 & 0x2000)
        {
            v1 = GetVariable(v1);
        }

        if (v1 >= v0)
        {
            SkipToEndif();
        }
        break;
    }

    case 0x4113:
    {
        Sint32 v0 = *mpScript++;
        if (v0 & 0x2000)
        {
            v0 = GetVariable(v0);
        }

        Sint32 v1 = *mpScript++;
        if (v1 & 0x2000)
        {
            v1 = GetVariable(v1);
        }

        if (v0 >= v1)
        {
            SkipToEndif();
        }
        break;
    }

    case 0x4114:
    {
        Sint32 v0 = *mpScript++;
        if (v0 & 0x2000)
        {
            v0 = GetVariable(v0);
        }

        Sint32 v1 = *mpScript++;
        if (v1 & 0x2000)
        {
            v1 = GetVariable(v1);
        }

        if (v0 != v1)
        {
            SkipToEndif();
        }
        break;
    }

    case 0x4280:
    {
        mWaitTimer = *mpScript++;
        if (mWaitTimer & 0x2000)
        {
            mWaitTimer =
                GetVariable(mWaitTimer);
        }
        return 0;
    }

    case 0x4281:
        if (mInputFlagsCopy & 1)
        {
            return 1;
        }
        --mpScript;
        return 0;

    case 0x4240:
        mDoScript = 0;
        return 0;

    case 0x4107:
        return 0;

    case 0x4201:
    {
        Sint32 anim = *mpScript++;
        Sint32 direction = *mpScript++;
        CycleAnim(anim, direction);
        return 1;
    }

    case 0x4202:
        RunAnim(*mpScript++, 0, -1, -1);
        return 1;

    case 0x4203:
        mFlags &= ~1;
        break;

    case 0x4204:
        mFlags |= M3dItem_HiddenInBothViews;
        break;

    case 0x4205:
    {
        Die();
        return 1;
    }

    case 0x4290:
        // Unlike the looping command, this sound operand is sign-extended.
        SFX_PlayX((Sint16)*mpScript++, SfxUnityGain / 2, 0);
        return 1;

    case 0x4291:
        SFX_PlayPos(
            (Sint16)*mpScript++,
            mPos, 0);
        return 1;

    case 0x4292:
    {
        Uint16 sparks = *mpScript++;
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
        for (Sint32 i = 0; i < sparks; ++i)
        {
            if (Mem_GetFree(1) > 10000)
            {
                new CSpark(mPos, 32, 2 * ONE, 32);
            }
        }
        UseCacheForBits = 1;
        break;
    }

    case 0x429C:
        Flash_Screen(
            mpScript[0],
            mpScript[1],
            mpScript[2],
            mpScript[3], 0, mpScript[4]);
        mpScript += 5;
        break;

    // Commands a plain baddy does nothing for.  0x4120 (endif) and 0x4300 are
    // inferred: besides 0x4295 and 0x42A3 the demo has two such cases, one in
    // 0x4117-0x41FF and one above 0x42F5, and does not show which.
    case 0x4120:
    case 0x4295:
    case 0x42A3:
    case 0x4300:
        break;
    }
    return 1;
}

/**
 * Consume the next script word, resolving virtual-variable references.
 *
 * @return Script literal or virtual variable value.
 */
Uint16 CBaddy::GetScriptValue()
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
 * @param variable  Script variable selector.
 */
void CBaddy::SetVariable(Uint16 variable)
{
    switch (variable)
    {
    case 0x2135:
    {
        Uint32 *p_checksum =
            (Uint32 *)(((Sint32)mpScript + 3) & ~3);
        Uint32 val = *p_checksum;
        mpScript = (Uint16 *)(p_checksum + 1);
        mDeadChecksum = val;
        break;
    }
    case 0x212f:
    {
        Uint32 *p_checksum =
            (Uint32 *)(((Sint32)mpScript + 3) & ~3);
        Uint16 model = Spool_GetModel(
            *p_checksum, mRegion);
        mModel = model;
        mpScript = (Uint16 *)(p_checksum + 1);
        break;
    }
    case 0x2140:
    {
        Sint32 val = GetScriptValue();
        mPos.vx = (val << 16) >> 4;
        break;
    }
    case 0x2141:
    {
        Sint32 val = GetScriptValue();
        mPos.vy = (val << 16) >> 4;
        break;
    }
    case 0x2142:
    {
        Sint32 val = GetScriptValue();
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
        Sint16 val = *scriptPtr;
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
 * @param variable Script variable selector.
 * @return The selected signed 16-bit value, or zero when unavailable.
 */
Sint16 CBaddy::GetVariable(Uint16 variable)
{
    Sint16 value;

    switch (variable)
    {
    case 0x2136:
        value = GameFMV_CurrentFrame;
        break;

    case 0x2132:
        if (MechList != 0)
        {
            Uint32 dist = Utils_XZDist(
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
            return (Sint16)Utils_LineOfSight(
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
        value = (Sint16)(this->mPos.vx >> 12);
        break;

    case 0x2141:
        value = (Sint16)(this->mPos.vy >> 12);
        break;

    case 0x2142:
        value = (Sint16)(this->mPos.vz >> 12);
        break;

    case 0x2150:
        if (MechList != 0)
        {
            return (Sint16)(MechList->mPos.vx >> 12);
        }
        return 0;

    case 0x2151:
        if (MechList != 0)
        {
            return (Sint16)(MechList->mPos.vy >> 12);
        }
        return 0;

    case 0x2152:
        if (MechList != 0)
        {
            return (Sint16)(MechList->mPos.vz >> 12);
        }
        return 0;

    case 0x2100:
        value = this->mHealth;
        break;

    case 0x2129:
    {
        Uint16 *script = this->mpScript;
        Uint16 limit = *script;
        this->mpScript = script + 1;
        value = Rnd(limit);
        break;
    }

    case 0x2120:
    {
        Uint16 *script = this->mpScript;
        Uint8 index = *script;
        this->mpScript = script + 1;
        value = this->mRegister[index];
        break;
    }

    case 0x212A:
        value = this->mNode;
        break;

    case 0x212B:
    {
        Uint16 *script = this->mpScript;
        Uint16 node = *script;
        this->mpScript = script + 1;
        if (node & 0x2000)
        {
            node = GetVariable(node) & 0xFFFF;
        }

        Uint16 *p_links = Trig_GetLinksPointer(node);
        if (p_links[0] != 0)
        {
            return (Sint16)p_links[1];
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
 * @param p_info  Packed position, angle, and script data.
 * @param node_index  Index of the baddy's trigger node in OffsetList.
 */
CScriptOnlyBaddy::CScriptOnlyBaddy(Sint16 *p_info, Sint32 node_index)
{
    CBruce *createdByPlayer = pCurrentPlayer;
    mpCreatedByPlayer = createdByPlayer;
    Sint16 *pos = SquirtPos(p_info);
    Sint16 *angles = SquirtAngles(pos);
    mpScript = (Uint16 *)angles;
    Uint16 flags = mFlags;
    mLoopingSoundUpdate = -1;
    Uint16 bodyFlags = mCBodyFlags;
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
            for (Sint32 i = 0; i < mWeatherData; i++)
            {
                Sint32 idx = i;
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
 * Advance the script, looping audio and rain streaks. The actor dies once
 * its script ends.
 */
void CScriptOnlyBaddy::AI()
{
    Uint16 inputFlags = mInputFlags;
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
        // The actor saves SFX_v as a percentage when the loop starts.
        Sint32 t = SFXLEVEL;
        SFXLEVEL = t * mLoopingSoundVol / 100;
        SFX_ModifyPos(mLoopingSound, mPos, 0);
        SFXLEVEL = t;
    }

    if (mpWeather != 0)
    {
        Sint32 ground = MechList->mShadowPos.vy;
        Sint32 i = 0;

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
                    Sint32 randomX = (Rnd(2400) - 1200) << 12;
                    Sint32 randomY = (Rnd(400) - 1200) << 12;
                    Sint32 randomZ = (Rnd(2400) - 1200) << 12;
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
 * @param variable  Script variable selector.
 */
void CScriptOnlyBaddy::SetVariable(Uint16 variable)
{
    CBaddy::SetVariable(variable);
}

/**
 * Execute a script-only actor command (looping sounds, following the skater,
 * smoke jets and rain), passing any other command to CBaddy::ExecuteCommand.
 *
 * @param command  Script opcode to execute.
 * @return One when the command was handled, otherwise the base handler's result.
 */
Sint32 CScriptOnlyBaddy::ExecuteCommand(Uint16 command)
{
    CVector origin;
    Sint32 i;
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

        mLoopingSound = SFX_PlayX(*mpScript++, SfxUnityGain / 2, 0);
        mLoopingSoundUpdate = -1;
        mLoopingSoundVol = SFX_v;
        break;
    }

    case 0x4508:
    {
        if (mLoopingSound != 0)
        {
            SFX_Stop(mLoopingSound);
        }

        Uint16 sound = *mpScript++;
        mLoopingSoundUpdate = *mpScript++;
        mLoopingSound = SFX_PlayPos(sound, mPos, 0);
        mLoopingSoundVol = SFX_v;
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
        Uint16 *script = mpScript;
        Uint16 enabled = *script;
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
        Uint32 weatherCount = mWeatherData;
        mpWeather = weather;
        UseCacheForBits = 0;

        origin = mech->mPos;
        for (i = 0; i < mWeatherData; i++)
        {
            p_entry = &mpWeather[i];

            Sint32 offsetX = (Rnd(2400) - 1200) << 12;
            Sint32 offsetY = (Rnd(400) - 1200) << 12;
            Sint32 offsetZ = (Rnd(2400) - 1200) << 12;
            offset.vx = offsetX;
            offset.vy = offsetY;
            offset.vz = offsetZ;
            offset += origin;

            Sint32 velocityX = (Rnd(16) - 8) << 12;
            Sint32 velocityY = (Rnd(48) + 48) << 12;
            Sint32 velocityZ = (Rnd(16) - 8) << 12;
            p_entry->vel.Set(velocityX, velocityY, velocityZ);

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
        }

        UseCacheForBits = 1;
        break;
    }

    default:
        return CBaddy::ExecuteCommand(command);
    }

    return 1;
}
