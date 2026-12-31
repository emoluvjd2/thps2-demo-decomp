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
#include "PICKUPS.h"
#include "SMOKE.h"
#include "FLASH.h"
#include <STDIO.H>
#include "MECHLIST.h"
#include "BODYLISTS.h"
#include "CBIT.h"
#include "CSPARK.h"
#include "CSMOKEJET.h"
#include "TRIGNODE.h"
#include "ANGLE.h"

/**
 * Strengths of a camera shake in a script; any other number is a big one. Their
 * order is the reverse of the one in EShakeType.
 */
enum { ScriptShakeSmall = 0, ScriptShakeMedium = 1 };

/** Rain falls in a square around the skater and starts at a height in a range above him. */
enum { RainWidth = 2400, RainStartHeight = 1200, RainStartRange = 400 };

// Globals

/** Baddies that exist now, and the first of them. */
Sint32 NumBaddies = 0;
CBody *BaddyList;

// Functions

/**
 * Create a baddy without a trigger node or a sound, and count it.
 */
CBaddy::CBaddy()
{
    mNode = NO_NODE;
    mRMinor = 128;
    mVerticalCompliance = 32;
    mPushVal = 64;
    mWaitTimer = 0;
    mpWeaponAttributes = 0;
    mLoopingSound = 0;
    mLoopingSoundUpdate = NoLoopingSoundUpdate;
    NumBaddies++;
}

/**
 * Count the baddy out and stop its looping sound.
 */
CBaddy::~CBaddy()
{
    NumBaddies--;
    if (mLoopingSound != 0)
    {
        SFX_Stop(mLoopingSound);
    }
}

/**
 * Send the death pulse once, mark the body dead and hide the item.
 */
void CBaddy::Die()
{
    if (IsDead()) return;

    SendDeathPulse();
    mCBodyFlags |= CBODY_ZOMBIE;
    Hide();
}

/**
 * Send the death pulse once for a valid linked trigger node.
 */
void CBaddy::SendDeathPulse()
{
    if (!mDeathPulseSent && mNode != NO_NODE)
    {
        mDeathPulseSent = 1;
        // The links of an object node follow its type, its object's type and a word.
        Trig_SendPulse((Uint16 *)(OffsetList[mNode] + 3));
    }
}

/**
 * Advance the script pointer past the endif that closes the current
 * conditional block.  Nested conditionals are counted so that their own endifs
 * are skipped; the scan also stops after reading the end of the script.
 */
void CBaddy::SkipToEndif()
{
    Uint16 token;
    Sint32 conditionals = 0;
    do
    {
        token = *mpScript++;
        if (token == C_ENDIF)
        {
            if (conditionals == 0) return;
            conditionals--;
        }
        else if (token >= C_IF_GT && token <= C_IF_FLAG_CLEAR)
        {
            conditionals++;
        }
    } while (token != C_DONE);
}

/**
 * Run the baddy's script from p_script until a command pauses it or the
 * end of the script is reached.  Command words are passed to ExecuteCommand;
 * variable words are assignments passed to SetVariable.  Reaching the end of the
 * script clears mDoScript; a pause leaves mpScript at the point to resume from.
 *
 * @param p_script  Script command stream to execute.
 */
void CBaddy::ParseScript(Uint16 *p_script)
{
    mpScript = p_script;
    while (*mpScript != C_DONE)
    {
        Uint16 command = *mpScript++;
        if (command & BASE_COMMAND)
        {
            if (ExecuteCommand(command) == 0) return;
        }
        else if (command & BASE_VARIABLE)
        {
            SetVariable(command);
        }
    }
    StopScript();
}

/**
 * Execute one script command common to every baddy, reading its operands
 * from mpScript.  The command set covers script flow (labels, jumps, jumps
 * into a trigger node's script, and the if-flags / compare-variables
 * conditionals), adding to or subtracting from variables, waiting (a frame
 * count, or until a signal comes in), stopping the script, animation,
 * item flags and death, sounds and music fades, sparks, screen flash, camera
 * shake, power-up creation, water level and damage, trigger signals and
 * pulses, and the career goal counter.  Operands that name a variable are
 * read through GetVariable.  Movie commands only print a message, and explosions
 * are skipped.
 *
 * @param command  Script opcode to execute.
 * @return 0 when script execution must pause; otherwise 1.
 */
Sint32 CBaddy::ExecuteCommand(Uint16 command)
{
    switch (command)
    {
    case C_MAKE_POWERUP:
    {
        Uint16 type = *mpScript++;
        if (type & BASE_VARIABLE)
        {
            type = GetVariable(type);
        }

        Uint16 flags = *mpScript++;
        Uint16 lifetime = *mpScript++;
        Sint32 gravity = *mpScript++;
        CPowerUp *p_powerup = PowerUp_Create(type, mPos, flags, lifetime, PowerUpNoNode);
        if (p_powerup)
        {
            p_powerup->SetGravity(gravity * ONE, PickupFriction);
        }
        return 1;
    }

    case C_SET_WATER_LEVEL:
        if (mpCreatedByPlayer != 0)
        {
            if (mpCreatedByPlayer == MechList)
            {
                CurrentWaterLevel = mPos.vy;
            }
            else
            {
                CurrentWaterLevel2 = mPos.vy;
            }
        }
        else
        {
            CurrentWaterLevel = mPos.vy;
            CurrentWaterLevel2 = CurrentWaterLevel;
        }
        break;

    case C_SET_WATER_DAMAGE: CurrentWaterDamage = *mpScript++; break;

    // Explosions, at a node or at the baddy, which this game leaves out: only the operands
    // are read. The last kind has three more. What the kinds were is not known.
    case C_EXPLODE_NODE:
    case C_EXPLODE:
    {
        CVector pos;
        if (command == C_EXPLODE_NODE)
        {
            Uint16 node = *mpScript++;
            if (node & BASE_VARIABLE)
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
        case 1: break;
        case 2:
            GetScriptValue();
            mpScript += 2;
            break;
        }
        break;
    }

    case C_FOLLOW_COMPLEX_SURFACE:
    {
        Uint16 interval = *mpScript++;
        if (interval)
        {
            mComplexSurfaceInterval = interval;
            mComplexSurfaceTimer = 0;
            mSpecificFlags |= GLOBAL_FLAG_FOLLOW_COMPLEX_SURFACE;
        }
        else
        {
            mSpecificFlags &= ~GLOBAL_FLAG_FOLLOW_COMPLEX_SURFACE;
        }
        break;
    }

    case C_SHAKE_CAMERA:
    {
        Uint16 shake = *mpScript++;
        if (shake & BASE_VARIABLE)
        {
            shake = GetVariable(shake);
        }

        if (CameraList == 0)
        {
            return 1;
        }
        if (shake == ScriptShakeSmall)
        {
            CAMERA_FIRST->Shake(mPos, CAMERASHAKE_SMALL);
            return 1;
        }
        else if (shake == ScriptShakeMedium)
        {
            CAMERA_FIRST->Shake(mPos, CAMERASHAKE_MEDIUM);
            return 1;
        }
        CAMERA_FIRST->Shake(mPos, CAMERASHAKE_BIG);
        return 1;
    }

    case C_MIDI_FADE_IN:
    {
        Uint16 ticks = *mpScript++;
        SFX_MIDIFadeIn(ticks);
        return 1;
    }

    case C_MIDI_FADE_OUT:
    {
        Uint16 ticks = *mpScript++;
        SFX_MIDIFadeOut(ticks);
        return 1;
    }

    case C_SET_FMV_TRACK:
    {
        Uint16 track = *mpScript++;
        printf("ignoring script cmd: setting fmv track %d\n", track);
        return 1;
    }

    case C_SET_FMV_CHECKSUM:
    {
        // A mistake of the original: the message shows where the checksum is, not its value.
        Uint32 *p_checksum = WHOLE_WORDS(Uint32, mpScript);
        printf("ignoring script cmd: setting fmv checksum %x\n", p_checksum);
        mpScript = (Uint16 *)(p_checksum + 1);
        break;
    }

    case C_START_FMV: printf("ignoring script cmd: starting fmv\n"); return 1;

    case C_START_FRAMEBUFFER_FMV: printf("ignoring script cmd: starting framebuffer fmv\n"); return 1;

    case C_SEND_SIGNAL_TO_LINKS:
    case C_SEND_PULSE_TO_LINKS:
    {
        Uint16 node = *mpScript++;
        if (node & BASE_VARIABLE)
        {
            node = GetVariable(node);
        }
        Uint16 *p_links = Trig_GetLinksPointer(node);
        if (command == C_SEND_SIGNAL_TO_LINKS)
        {
            SendSignalToLinks(p_links);
        }
        else
        {
            Trig_SendPulse(p_links);
        }
        return 1;
    }

    case C_SEND_SIGNAL_TO_NODE:
    case C_SEND_PULSE_TO_NODE:
    {
        Uint16 node = *mpScript++;
        if (node & BASE_VARIABLE)
        {
            node = GetVariable(node);
        }
        if (command == C_SEND_SIGNAL_TO_NODE)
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

    case C_GOALCOUNTER:
    {
        Uint16 goal = *mpScript++;
        // A goal reached in a replay does not count.
        if (GGame == GAME_CAREER && !Career_GotGoalType(GOAL_TARGETS) && !Video_Playing())
        {
            Panel_GoalCounter(goal);
        }
        return 1;
    }

    // The text is not shown.
    case C_TEXT_MESSAGE:
    {
        // The script goes on at the next word after the text's terminator.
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

    case C_ZERO_VELOCITY: mVel.Clear(); break;

    case C_INIT_ITEM:
    {
        InitItem((char *)mpScript);

        // The script goes on at the next word after the item's name.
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

    case C_SET_SCRIPT_NODE:
    {
        Uint16 node = *mpScript++;
        Uint16 *pNode;
        CVector dummy;
        if (node & BASE_VARIABLE)
        {
            node = GetVariable(node);
        }
        pNode = Trig_GetPosition(dummy, node);
        pNode += AngleWords;
        mpScript = pNode;
        return 1;
    }

    case C_LABEL:
    {
        Uint16 label = *mpScript++;
        mpScriptLabel[label] = mpScript;
        break;
    }

    case C_READ_LABELS:
    {
        Uint16 *p_return = mpScript;
        while (*mpScript != C_DONE)
        {
            Uint16 script_command = *mpScript++;
            if (script_command == C_LABEL)
            {
                Uint16 label = *mpScript++;
                mpScriptLabel[label] = mpScript;
            }
        }
        mpScript = p_return;
        break;
    }

    case C_GOTO:
    {
        Uint16 label = *mpScript++;
        mpScript = mpScriptLabel[label];
        break;
    }

    case C_GOTO_BREAK:
    {
        Uint16 label = *mpScript++;
        mpScript = mpScriptLabel[label];
        return 0;
    }

    case C_IF_FLAG_CLEAR:
    {
        Uint16 flags = *mpScript++;
        if ((mSpecificFlags & flags) != 0)
        {
            SkipToEndif();
        }
        break;
    }

    case C_IF_FLAG_SET:
    {
        Uint16 flags = *mpScript++;
        if ((mSpecificFlags & flags) != flags)
        {
            SkipToEndif();
        }
        break;
    }

    // The next three commands work on the level's saved bits: the first sets
    // one, the second skips to the endif when one is not set, and the third does
    // the same for a goal.
    case C_SET_CAREER_FLAG:
    {
        Uint16 bit = *mpScript++;
        if (GGame == GAME_CAREER)
        {
            Career_GetCharacterProgress(GSkater[0]->mSkaterType, GSkater[0]->mCustomSkaterID)->Medals[GLevel] |= 1 << bit;
        }
        break;
    }

    case C_IF_CAREER_FLAG:
    {
        Uint16 bit = *mpScript++;
        if (((Career_GetCharacterProgress(GSkater[0]->mSkaterType, GSkater[0]->mCustomSkaterID)->Medals[GLevel] >> bit) & 1) == 0)
        {
            SkipToEndif();
        }
        break;
    }

    case C_IF_CAREER_GOAL:
    {
        Uint16 goal = *mpScript++;
        if (((Career_GetCharacterProgress(GSkater[0]->mSkaterType, GSkater[0]->mCustomSkaterID)->GoalMask[GLevel] >> goal) & 1) == 0)
        {
            SkipToEndif();
        }
        break;
    }

    case C_ADD:
    case C_SUB:
    {
        // SetVariable reads its value from the script, so give it a short one that holds
        // the variable's other operands and the result.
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
        if (v1 & BASE_VARIABLE)
        {
            v1 = GetVariable(v1);
        }
        dummy_script[dummy_script_index] = (command == C_ADD) ? v0 + v1 : v0 - v1;

        p_start = mpScript;
        mpScript = dummy_script;
        SetVariable(var_id);
        mpScript = p_start;
        break;
    }

    case C_IF_GT:
    {
        Sint32 v0 = *mpScript++;
        if (v0 & BASE_VARIABLE)
        {
            v0 = GetVariable(v0);
        }

        Sint32 v1 = *mpScript++;
        if (v1 & BASE_VARIABLE)
        {
            v1 = GetVariable(v1);
        }

        if (v1 >= v0)
        {
            SkipToEndif();
        }
        break;
    }

    case C_IF_LT:
    {
        Sint32 v0 = *mpScript++;
        if (v0 & BASE_VARIABLE)
        {
            v0 = GetVariable(v0);
        }

        Sint32 v1 = *mpScript++;
        if (v1 & BASE_VARIABLE)
        {
            v1 = GetVariable(v1);
        }

        if (v0 >= v1)
        {
            SkipToEndif();
        }
        break;
    }

    case C_IF_EQ:
    {
        Sint32 v0 = *mpScript++;
        if (v0 & BASE_VARIABLE)
        {
            v0 = GetVariable(v0);
        }

        Sint32 v1 = *mpScript++;
        if (v1 & BASE_VARIABLE)
        {
            v1 = GetVariable(v1);
        }

        if (v0 != v1)
        {
            SkipToEndif();
        }
        break;
    }

    case C_WAIT:
    {
        mWaitTimer = *mpScript++;
        if (mWaitTimer & BASE_VARIABLE)
        {
            mWaitTimer = GetVariable(mWaitTimer);
        }
        return 0;
    }

    case C_WAIT_FOR_SIGNAL:
        if (mInputFlagsCopy & INPUT_SIGNAL)
        {
            return 1;
        }
        --mpScript;
        return 0;

    case C_DO_PATTERN: StopScript(); return 0;

    case C_BREAK: return 0;

    case C_CYCLE_ANIM:
    {
        Uint16 anim = *mpScript++;
        Uint16 direction = *mpScript++;
        CycleAnim(anim, direction);
        return 1;
    }

    case C_RUN_ANIM:
    {
        Uint16 anim = *mpScript++;
        RunAnim(anim, 0, END, NO_TURN_BACK);
        return 1;
    }

    case C_DISPLAY_ON:
        // The item stays hidden in the second view.
        Show();
        break;

    case C_DISPLAY_OFF: Hide(); break;

    case C_DIE_QUIETLY: Die(); return 1;

    case C_PLAY_SFX:
    {
        Sint16 sound = *mpScript++;
        SFX_PlayX(sound, NormalSoundVolume, 0);
        return 1;
    }

    case C_PLAY_POSITIONAL_SFX:
    {
        Sint16 sound = *mpScript++;
        SFX_PlayPos(sound, mPos, 0);
        return 1;
    }

    case C_SPARK:
    {
        Uint16 sparks = *mpScript++;
        if (BitCount < MaxBitsForEffects)
        {
            CSVector cone;
            Bit_SetSparkTrajectory(mAngles);
            cone.Set(EighthTurn, FullTurn, 0);
            Bit_SetSparkTrajectoryCone(cone);
            Bit_SetSparkSize(1);
            Bit_SetSparkRGB(128, 128, 128);
            Bit_SetSparkFadeRGB(4, 4, 4);

            UseCacheForBits = 0;
            for (Sint32 i = 0; i < sparks; ++i)
            {
                if (Mem_GetFree(BIGHEAP) > MinMemoryForEffects)
                {
                    new CSpark(mPos, 32, 2 * ONE, 32);
                }
            }
            UseCacheForBits = 1;
        }
        break;
    }

    case C_FLASH_SCREEN:
        Flash_Screen(mpScript[0], mpScript[1], mpScript[2], mpScript[3], 0, mpScript[4]);
        mpScript += 5;
        break;

    // Commands a plain baddy does nothing for. That C_ENDIF and C_STOP_LOOPING_SFX are
    // among them is a best guess. What 0x4295 and 0x42A3 were is not known.
    case C_ENDIF:
    case 0x4295:
    case 0x42A3:
    case C_STOP_LOOPING_SFX: break;
    }
    return 1;
}

/**
 * Consume the next script word. A word that names a variable stands for its
 * value; a negative number is never taken for one.
 *
 * @return The number in the script, or the variable's value.
 */
Uint16 CBaddy::GetScriptValue()
{
    Uint16 value = *mpScript++;
    if ((value & SCRIPT_NEGATIVE_BIT) == 0)
    {
        if (value & BASE_VARIABLE)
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
    case V_DEAD_CHECKSUM:
    {
        Uint32 *p_checksum = WHOLE_WORDS(Uint32, mpScript);
        mDeadChecksum = *p_checksum;
        mpScript = (Uint16 *)(p_checksum + 1);
        break;
    }
    case V_MODEL_CHECKSUM:
    {
        Uint32 *p_checksum = WHOLE_WORDS(Uint32, mpScript);
        mModel = Spool_GetModel(*p_checksum, mRegion);
        mpScript = (Uint16 *)(p_checksum + 1);
        break;
    }
    case V_MY_X_POS:
    {
        Sint16 x = GetScriptValue();
        mPos.vx = x << FRACBITS;
        break;
    }
    case V_MY_Y_POS:
    {
        Sint16 y = GetScriptValue();
        mPos.vy = y << FRACBITS;
        break;
    }
    case V_MY_Z_POS:
    {
        Sint16 z = GetScriptValue();
        mPos.vz = z << FRACBITS;
        break;
    }
    case V_ALLOW_WATER_CLIP:
    {
        Uint16 test_water = *mpScript++;
        if (test_water != 0)
        {
            mFlags |= ITEMFLAGS_INWATER;
        }
        else
        {
            mFlags &= ~ITEMFLAGS_INWATER;
        }
        break;
    }
    case V_VERTICAL_COMPLIANCE: mVerticalCompliance = *mpScript++; break;
    case V_INPUT_SIGNAL: mInputSignal = *mpScript++; break;
    case V_INPUT_HIT: mHit = *mpScript++; break;
    case V_HEALTH: mHealth = *mpScript++; break;
    case V_COLLISION_RADIUS: mRMinor = *mpScript++; break;
    case V_ATTRIBUTE:
    {
        Uint16 index = *mpScript++;
        mBaddyAttributes[index] = *mpScript++;
        break;
    }
    case V_PATTERN: mPattern = *mpScript++; break;
    case V_SUBPATTERN: mSubPattern = *mpScript++; break;
    case V_REGISTER:
    {
        Uint16 index = *mpScript++;
        Uint16 value = GetScriptValue();
        SetRegister(index, value);
        break;
    }
    case V_ANIM_SPEED:
    {
        Sint16 speed = *mpScript++;
        mAnimSpeed = speed;
        break;
    }
    case V_GROUND_TO_ORIGIN: mGroundToOrigin = *mpScript++; break;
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
    switch (variable)
    {
    case V_VIDEO_FRAME: return GameFMV_CurrentFrame;

    case V_BRUCE_XZ_DIST:
        if (MechList != 0)
        {
            Uint32 dist = Utils_XZDist(mPos, MechList->mPos);
            if (dist > MAX_SCRIPT_VALUE)
            {
                dist = MAX_SCRIPT_VALUE;
            }
            return dist;
        }
        return MAX_SCRIPT_VALUE;

    case V_BRUCE_LINEOFSIGHT:
        if (MechList != 0)
        {
            CVector eye_pos = mPos;
            eye_pos.vy -= mOriginToEye << FRACBITS;
            return Utils_LineOfSight(eye_pos, MechList->mPos);
        }
        return 0;

    case V_VERTICAL_COMPLIANCE: return mVerticalCompliance;

    case V_INPUT_SIGNAL: return mInputSignal;

    case V_INPUT_HIT: return mHit;

    case V_MY_X_POS: return mPos.vx >> FRACBITS;

    case V_MY_Y_POS: return mPos.vy >> FRACBITS;

    case V_MY_Z_POS: return mPos.vz >> FRACBITS;

    case V_BRUCE_X_POS:
        if (MechList != 0)
        {
            return MechList->mPos.vx >> FRACBITS;
        }
        return 0;

    case V_BRUCE_Y_POS:
        if (MechList != 0)
        {
            return MechList->mPos.vy >> FRACBITS;
        }
        return 0;

    case V_BRUCE_Z_POS:
        if (MechList != 0)
        {
            return MechList->mPos.vz >> FRACBITS;
        }
        return 0;

    case V_HEALTH: return mHealth;

    case V_RANDOM: return Rnd(*mpScript++);

    case V_REGISTER:
    {
        Uint8 index = *mpScript++;
        return GetRegister(index);
    }

    case V_MY_NODE: return mNode;

    case V_LINKED_NODE:
    {
        Uint16 node = *mpScript++;
        if (node & BASE_VARIABLE)
        {
            node = GetVariable(node);
        }

        Uint16 *p_links = Trig_GetLinksPointer(node);
        if (p_links[0] != 0)
        {
            return p_links[1];
        }
        return 0;
    }
    }

    return 0;
}

/**
 * Initialize a script-only baddy from trigger data and attach it to the baddy list.
 *
 * @param p_info  Packed position, angle, and script data.
 * @param node_index  Index of the baddy's trigger node in OffsetList.
 */
CScriptOnlyBaddy::CScriptOnlyBaddy(Sint16 *p_info, Sint32 node_index)
{
    mpCreatedByPlayer = pCurrentPlayer;
    mpScript = (Uint16 *)SquirtAngles(SquirtPos(p_info));
    mLoopingSoundUpdate = NoLoopingSoundUpdate;
    StartScript();
    mNode = node_index;
    Hide();
    SetScriptOnly();
    AttachTo(&BaddyList);
    mRMinor = 0;
    mType = SCRIPTONLYBADDY;
}

/**
 * Take the actor off the baddy list, stop its looping sound and delete its
 * smoke jet and rain.
 */
CScriptOnlyBaddy::~CScriptOnlyBaddy()
{
    DeleteFrom(&BaddyList);

    if (mLoopingSound != 0)
    {
        SFX_Stop(mLoopingSound);
    }

    delete mpSmokeJet;

    if (mpWeather != 0)
    {
        for (Sint32 i = 0; i < mWeatherData; i++)
        {
            SRainEntry *p_entry = &mpWeather[i];
            delete p_entry->p_line;
        }
        Mem_Delete(mpWeather);
    }
}

/**
 * Advance the script, looping audio and rain streaks. The actor dies once
 * its script ends.
 */
void CScriptOnlyBaddy::AI()
{
    Hide();
    mInputFlagsCopy = mInputFlags;
    if (mInputFlags & INPUT_SIGNAL)
    {
        mInputFlags &= ~INPUT_SIGNAL;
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

    if (mLoopingSoundUpdate != NoLoopingSoundUpdate)
    {
        if (TTime % mLoopingSoundUpdate == 0)
        {
            // Play the loop at the percentage of the sound level it started with.
            Sint32 t = SFXLEVEL;
            SFXLEVEL = t * mLoopingSoundVol / 100;
            SFX_ModifyPos(mLoopingSound, mPos, 0);
            SFXLEVEL = t;
        }
    }

    if (mpWeather != 0)
    {
        Sint32 ground = MechList->mShadowPos.vy;
        for (Sint32 i = 0; i < mWeatherData; i++)
        {
            SRainEntry *p_entry = &mpWeather[i];
            CVector pos = p_entry->p_line->mStart;
            pos += p_entry->vel;

            if (pos.vy > ground)
            {
                CVector offset((Rnd(RainWidth) - RainWidth / 2) << FRACBITS, (Rnd(RainStartRange) - RainStartHeight) << FRACBITS, (Rnd(RainWidth) - RainWidth / 2) << FRACBITS);
                pos = MechList->mPos + offset;
            }

            // The streak reaches back along its fall, bent by the camera's motion.
            p_entry->p_line->mStart = pos;
            p_entry->p_line->mSegs[0].End = (pos - p_entry->vel) + (CameraList->mVel >> 1);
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
    switch (command)
    {
    case C_PLAY_LOOPING_SFX:
        if (mLoopingSound != 0)
        {
            SFX_Stop(mLoopingSound);
        }

        mLoopingSound = SFX_PlayX(*mpScript++, NormalSoundVolume, 0);
        mLoopingSoundUpdate = NoLoopingSoundUpdate;
        mLoopingSoundVol = SFX_v;
        break;

    case C_PLAY_LOOPING_POSITIONAL_SFX:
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

    case C_STOP_LOOPING_SFX:
        if (mLoopingSound != 0)
        {
            SFX_Stop(mLoopingSound);
        }
        mLoopingSound = 0;
        break;

    case C_SNAP_TO_BRUCE:
        if (MechList != 0)
        {
            mPos = MechList->mPos;
        }
        break;

    case C_BUBBLES:
        // Nothing here makes bubbles. Only a script can test this flag.
        if (*mpScript++ != 0)
        {
            SpecificFlagsOn(SCRIPTONLYBADDY_FLAG_CREATE_BUBBLES);
        }
        else
        {
            SpecificFlagsOff(SCRIPTONLYBADDY_FLAG_CREATE_BUBBLES);
        }
        break;

    case C_SMOKEJET_EXTRA:
        mpScript += 4;
        // This one has four more operands in front, which are not used; fall through.
    case C_SMOKEJET_ON:
        mpSmokeJet =
            new CSmokeJet(mPos, mAngles, mpScript[0], SMOKE_PERMANENT_LIFETIME, mpScript[1], mpScript[2], mpScript[3], mpScript[4], mpScript[5], ReflectionMapTextureChecksum);
        mpSmokeJet->mProtected = 1;
        mpScript += 6;
        break;

    case C_FIREJET_ON:
        mpSmokeJet = new CSmokeJet(mPos, mAngles, mpScript[0], SMOKE_PERMANENT_LIFETIME, mpScript[1], mpScript[2], mpScript[3], mpScript[4], mpScript[5], SmokeJetTextureChecksum);
        mpScript += 6;
        break;

    case C_SMOKEJET_OFF:
        delete mpSmokeJet;
        mpSmokeJet = 0;
        break;

    case C_MAKE_RAIN:
    {
        mWeatherData = GetScriptValue();
        mpWeather = (SRainEntry *)Mem_New(mWeatherData * sizeof(SRainEntry), SMALLHEAP, 1);
        UseCacheForBits = 0;

        CVector origin = MechList->mPos;
        for (Sint32 i = 0; i < mWeatherData; i++)
        {
            SRainEntry *p_entry = &mpWeather[i];
            CVector offset((Rnd(RainWidth) - RainWidth / 2) << FRACBITS, (Rnd(RainStartRange) - RainStartHeight) << FRACBITS, (Rnd(RainWidth) - RainWidth / 2) << FRACBITS);
            offset += origin;
            p_entry->vel.Set((Rnd(16) - 8) << FRACBITS, (Rnd(48) + 48) << FRACBITS, (Rnd(16) - 8) << FRACBITS);

            // The streak reaches back along its fall, bent by the camera's motion.
            CGPolyLine *p_droplet = new CGPolyLine(1);
            p_entry->p_line = p_droplet;
            p_droplet->mProtected = 1;
            p_droplet->mStart = offset;
            p_droplet->mSegs->End = (offset - p_entry->vel) + (CameraList->mVel >> 1);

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

    default: return CBaddy::ExecuteCommand(command);
    }

    return 1;
}
