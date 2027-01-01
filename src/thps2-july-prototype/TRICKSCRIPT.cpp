// TRICKSCRIPT.cpp -- Trick scripts: the commands that drive a skater's animation,
// movement, sounds and score while a trick runs.

#include "TYPES.h"
#include "globals.h"
#include "TRICKSCRIPT.h"
#include "PHYSICS.h"
#include "SKATERANIMS.h"
#include "CBRUCE.h"
#include "EPHYSICSSTATE.h"
#include "SKATERHOOKS.h"
#include "MAIN.h"
#include "MIPS.h"
#include "M3DMATHS.h"
#include "M3DUTILS.h"
#include "FIXEDVECTORLENGTH.h"
#include "CVECTOROPS.h"
#include "PAD.h"
#include "SFX.h"
#include "UTILS.h"
#include "GLEVEL.h"
#include "RAIL.h"
#include <LIBGTE.H>
#include <STDIO.H>

/**
 * Read a byte of a script.
 *
 * @param p  Cursor, moved past the byte.
 */
Uint8 GetByte(Uint8 *&p)
{
    return *p++;
}

/**
 * Read a 16-bit number of a script, low byte first, in any alignment.
 *
 * @param p  Cursor, moved past the number.
 */
Sint16 GetWord(Uint8 *&p)
{
    Sint16 value = (p[1] << 8) + p[0];
    p += 2;
    return value;
}

/**
 * Turn a frame number from a trick script into a real animation frame.
 * ScriptTargetFrame means the current target frame, a non-negative value is an absolute frame,
 * and a negative value counts back from the target frame against the
 * direction of playback.
 *
 * @param Frame  Script frame value: ScriptTargetFrame, an absolute frame, or a
 *               negative offset from the target frame.
 * @return The resolved frame, clamped to the active animation.
 */
Sint16 CBruce::GetScriptFrame(Sint32 Frame)
{
    Sint32 NewFrame;

    if (Frame == ScriptTargetFrame)
    {
        return mTargetFrame;
    }
    if (Frame >= 0)
    {
        NewFrame = Frame;
        if (NewFrame > mNumFrames - 1)
        {
            NewFrame = mNumFrames - 1;
        }
    }
    else
    {
        if (mAnimDir > 0)
        {
            NewFrame = mTargetFrame + Frame;
            if (NewFrame < 0)
            {
                NewFrame = 0;
            }
        }
        else
        {
            NewFrame = mTargetFrame - Frame;
            if (NewFrame > mNumFrames - 1)
            {
                NewFrame = mNumFrames - 1;
            }
        }
    }
    return NewFrame;
}

/**
 * Run the current trick script until a command asks to wait.
 *
 * Commands set animation frames, velocity, trick state, sounds and several
 * gameplay flags. A command that waits steps the cursor back, so that it is
 * read again in the next frame. Branches hold offsets into the trick file.
 * TRICK_GOSUB keeps a single return address for TRICK_RETURN.
 */
void CBruce::UpdateScript()
{
    Sint32 Done = 0;

    do
    {
        switch (GetByte(mpTrick))
        {
        case TRICK_ANIM:
            mAnim = GetWord(mpTrick);
            mFrame = 0;
            break;

        case TRICK_SET_SCORE: mTrickPoints = GetWord(mpTrick); break;

        case TRICK_SET_NAME:
        {
            mpTrickName = (char *)mpTrick;
            Uint8 *pSkip = mpTrick;
            while (*pSkip)
                pSkip++;
            pSkip++;
            mpTrick = pSkip;
            break;
        }

        case TRICK_PLAY_FORWARDS: Debug_RunAnim(mAnim, __LINE__); break;

        case TRICK_REVERSE:
        {
            Sint32 temp = mStartFrame;
            mAnimFinished = 0;
            mAnimDir = -mAnimDir;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;
            break;
        }

        case TRICK_SKIP_FRAMES:
        {
            Sint32 Frames = GetWord(mpTrick);
            mFrame += mAnimDir * Frames;

            if (mAnimDir > 0)
            {
                if (mFrame < mStartFrame) mFrame = mStartFrame;
                if (mFrame > mTargetFrame) mFrame = mTargetFrame;
            }
            else
            {
                if (mFrame > mStartFrame) mFrame = mStartFrame;
                if (mFrame < mTargetFrame) mFrame = mTargetFrame;
            }
            break;
        }

        case TRICK_DISPLAY:
            if (mPhysicsState == PHYSICS_ON_RAIL)
            {
                Trick_Trick(mpTrickName, mTrickPoints, SpinLocked);
            }
            else
            {
                if (!mTrickTookOff) Trick_TakeOff();
                Trick_Trick(mpTrickName, mTrickPoints, SpinOpen);
            }
            mTrickAwarded = 1;
            break;

        case TRICK_WAIT_FRAME:
        {
            Sint32 targetFrame = GetScriptFrame(GetWord(mpTrick));
            if (mFrame * mAnimDir < targetFrame * mAnimDir && mAnimFinished == 0)
            {
                Done = 1;
                mpTrick -= 3;
            }

            break;
        }

        case TRICK_EXIT:
            mDoingATrick = 0;
            mDoingAScript = 0;
            mCanStartNextTrick = 1;
            Done = 1;
            break;

        case TRICK_FREEZE: mFrozen = GetWord(mpTrick); break;

        case TRICK_VELOCITY:
            mVel.vx = GetWord(mpTrick) * ONE;
            mVel.vy = GetWord(mpTrick) * ONE;
            mVel.vz = GetWord(mpTrick) * ONE;
            break;

        case TRICK_EXTEND_TO:
        {
            Sint32 targetFrame = GetScriptFrame(GetWord(mpTrick));
            if (mFrame * mAnimDir < targetFrame * mAnimDir && mAnimFinished == 0 && ActionButtonHeld() != 0)
            {
                Done = 1;
                mpTrick -= 3;
            }
            break;
        }

        case TRICK_TWEAK:
        {
            Sint32 points = GetWord(mpTrick);
            points += GetWord(mpTrick) * mHandPlantTweaked * mHandPlantTweaked / 1000;
            Trick_HoldTrick(points);
            break;
        }

        case TRICK_HOLD_TWEAK:
        {
            Sint32 points = GetWord(mpTrick);
            if (ActionButtonHeld() != 0)
            {
                Trick_HoldTrick(points);
                Done = 1;
                mpTrick -= 3;
            }
            break;
        }

        case TRICK_GOTO_HELD:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (ActionButtonHeld() != 0) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_PAUSE_ANIM: mAnimMode = ANIM_PAUSED; break;

        case TRICK_CONTINUE_ANIM: mAnimMode = ANIM_RUNSTOP; break;

        case TRICK_FRAMEDONE: Done = 1; break;

        case TRICK_GOTO:
        {
            Sint32 Offset = GetWord(mpTrick);
            mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_PINGPONG:
            mPingPongEnd = GetScriptFrame(GetWord(mpTrick));
            mPingPongStart = mFrame;
            mPingPongFrame = XFrames;
            mAnimMode = ANIM_PINGPONG;
            break;

        case TRICK_SETOFF:
        {
            Sint32 Offset = GetWord(mpTrick);
            mpOffTrick = GTricks + Offset;
            break;
        }

        case TRICK_SETJUMP:
        {
            Sint32 Offset = GetWord(mpTrick);
            mpJumpTrick = GTricks + Offset;
            break;
        }

        case TRICK_WAITRAIL:
            if (mOnRail != 0)
            {
                Done = 1;
                mpTrick--;
            }
            break;

        case TRICK_RAILFLIP: mRailFlip = GetWord(mpTrick); break;

        case TRICK_LOOP: mAnimMode = ANIM_LOOP; break;

        case TRICK_ANIMSPEED:
        {
            Sint32 fps = GetWord(mpTrick); // The game steps an animation 30 times a second.
            SetAnimSpeed(fps * 2 * AnimationFrameUnit / 60);
            break;
        }

        case TRICK_BAIL: Bail(DefaultBailScript, DO_LIMIT); break;

        case TRICK_DEBUG: mDebugScript = GetWord(mpTrick); break;

        case TRICK_DONE: mDoingATrick = 0; break;

        case TRICK_TURN:
        {
            SVECTOR RotAngle;
            MATRIX RotMatrix;
            Sint16 rotationY = GetWord(mpTrick);
            RotAngle.vx = RotAngle.vz = 0;
            RotAngle.vy = rotationY & AngleMask;
            RotMatrixYXZ(&RotAngle, &RotMatrix);
            MulMatrix(&mRotationMatrix, &RotMatrix);
            FRUVectorsFromRotMatrix();
            break;
        }

        case TRICK_MIRROR: mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM; break;

        case TRICK_HANDPLANTCORRECTION:
            mMaxHandPlant = GetWord(mpTrick);
            mHandPlantTweaked = 0;
            mVel.vx = 0;
            mVel.vz = 0;
            mOnRail = 0;
            mPhysicsState = PHYSICS_IN_HANDPLANT;
            mVel.vy = -mVel.vy;
            mPos = mRailPos;
            mPos += GROUND_OFFSET * mUp;
            CheckForLipGaps();
            mDoingWhatTrick = 0;
            mDoingATrick = 0;
            break;

        case TRICK_HANDPLANTEND:
            mManIsJumping = 0;
            StateTransition(PHYSICS_ON_GROUND, __LINE__);
            mTrickAwarded = 1;
            Trick_Land();
            mVel.vy = (mHandPlantTweaked * 3 / 2 + 40) * ONE;
            break;

        case TRICK_BOARDON: BoardOn(); break;

        case TRICK_BOARDOFF: BoardOff(); break;

        case TRICK_GRINDTWEAK: mGrindTweak = GetWord(mpTrick); break;

        case TRICK_RAILSLACK: mRailSlack = Abs(GetWord(mpTrick)); break;

        case TRICK_IFPARALLEL:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mRail_Parallel != 0) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_IFNOLLIE:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mJustNollied)
            {
                mJustNollied = 0;
                mpTrick = GTricks + Offset;
            }
            break;
        }

        case TRICK_IFBACKWARDS:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mRail_Backwards != 0) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_IFRIGHTOFRAIL:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mRail_RightOfRail != 0) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_IFFRONTSIDE:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mRail_FrontSide != 0) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_GRINDIFFLIPPED:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mRail_SkaterFlipped != 0) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_IFSWITCH:
        {
            Sint32 Offset = GetWord(mpTrick);
            Sint32 Flipped = (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0;
            if (Flipped != (Stats[mSkaterType].Ability[SkaterStanceSlot] == StanceRegular)) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_IFFORWARDS:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (Mips_CVecDotProd(&mFront, &mVel) < -ONE / 2) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_IFPHYSICSSTATE:
        {
            Sint32 State = GetByte(mpTrick);
            Sint32 Offset = GetWord(mpTrick);
            if (State == mPhysicsState) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_SPARKS: mRailSparks = GetWord(mpTrick); break;

        case TRICK_ROTATE:
        {
            Sint32 slot = GetWord(mpTrick);
            mRotateCount[slot] = GetWord(mpTrick);
            mRotateSpeed[slot] = GetWord(mpTrick);
            if (mRotateSpeed[slot] == 0)
            {
                mRotateCount[slot] = 0;
                mRotateTotal[slot] = 0;
            }
            break;
        }

        case TRICK_WAITROTATE:
            if (mRotateCount[0] != 0 || mRotateCount[1] != 0 || mRotateCount[2] != 0)
            {
                Done = 1;
                mpTrick--;
            }
            break;

        case TRICK_HEAVYFRICTION: mHeavyFriction = GetWord(mpTrick); break;

        case TRICK_IFINAIR:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mPhysicsState == PHYSICS_IN_AIR || mPhysicsState == PHYSICS_ON_INVISIBLE) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_BLOODSPLAT: BloodSplat(SKATER_HEAD_BLOOD_HOOK, DefaultBloodSplatLimit); break;

        case TRICK_DUST: mDust.Reset(mTerrain, DUST_BAIL); break;

        case TRICK_VIBRATE:
        {
            Sint16 time = Abs(GetWord(mpTrick));
            Sint32 motor = GetWord(mpTrick);
            Sint32 value = GetWord(mpTrick);
            Vibrate(time, motor, value);
            break;
        }

        case TRICK_BAILDONE:
            mInBail = 0;
            mHeavyFriction = 0;
            mKickLockout = BailLockoutFrames;
            if (mManIsCrouched != 0 && mPad->Square.Pressed != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                mManIsCrouched = 0;
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            mInBail = 0; // It is 0 already.
            mVel.vx = mVel.vy = mVel.vz = 0;
            BoardOn();
            break;

        case TRICK_IFBADLEDGE:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mRail_BadLedge != 0) mpTrick = GTricks + Offset;
            mRail_BadLedge = 0;
            break;
        }

        case TRICK_FLIPAFTER: mFlipAfter = 1; break;

        case TRICK_ROTATEAFTER: mRotateAfter = 1; break;

        case TRICK_PLAYSFX:
        {
            Sint32 sfx = GetWord(mpTrick);
            SFX_PlayX(sfx, NormalSoundVolume, 0);
            break;
        }

        case TRICK_PLAYSFX2:
        {
            Sint32 sfx = GetWord(mpTrick);
            Sint32 vol = GetWord(mpTrick);
            SFX_PlayX(sfx, vol, 0);
            break;
        }

        case TRICK_PLAYSFX3:
        {
            Sint32 sfx = GetWord(mpTrick);
            Sint32 vol = GetWord(mpTrick);
            Sint32 pitch = GetWord(mpTrick);
            SFX_PlayX(sfx, vol, pitch);
            break;
        }

        case TRICK_LIPSND:
        {
            // One sound for each material of a rail, in the order of ERailType.
            Sint32 sfx[NUM_RAIL_TYPES];
            for (Sint32 i = 0; i < NUM_RAIL_TYPES; i++)
                sfx[i] = GetWord(mpTrick);
            SFX_PlayX(sfx[mRailType], NormalSoundVolume, 0);
            if (mDebugScript) printf("TRICK_LIPSND %d,%d,%d,%d (%d)\n", sfx[0], sfx[1], sfx[2], sfx[3], mRailType);
            break;
        }

        case TRICK_RANDOMGOTO:
        {
            Sint32 narg = GetWord(mpTrick);
            mpTrick += Rnd(narg) * 2;
            Sint32 Offset = GetWord(mpTrick);
            mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_NOSPIN: mNoSpin = 1; break;

        case TRICK_CANSPIN: mNoSpin = 0; break;

        case TRICK_GOSUB:
        {
            Sint32 Offset = GetWord(mpTrick);
            mpReturn = mpTrick;
            mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_RETURN:
            mpTrick = mpReturn;
            mpReturn = 0;
            break;

        case TRICK_IFLEDGE:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mRail_LedgeType != RAIL_LEDGE_NONE) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_SETRAILBAIL: mRailBailNumber = GetWord(mpTrick); break;

        case TRICK_SETBAIL: mBailNumber = GetWord(mpTrick); break;

        case TRICK_MOVESIDEWAYS:
        {
            Sint32 side = GetWord(mpTrick);
            CVector sidevec = mRight;
            sidevec.vy = 0;
            M3dUtils_NormaliseVector(&sidevec);
            mPos = mPos + sidevec * side;
            break;
        }

        case TRICK_IFFLIPPED:
        {
            Sint32 Offset = GetWord(mpTrick);
            if ((mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_GRAVITY: mTrickGravity = GetWord(mpTrick); break;

        case TRICK_IFSPEEDGT:
        {
            Sint32 Value = GetWord(mpTrick);
            Sint32 Offset = GetWord(mpTrick);
            Sint32 Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
            if ((Spd >> FRACBITS) > Value) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_IFFRAME:
        {
            Sint32 targetFrame = GetScriptFrame(GetWord(mpTrick));
            Sint32 Offset = GetWord(mpTrick);
            if (mFrame * mAnimDir >= targetFrame * mAnimDir || mAnimFinished != 0)
            {
                mpTrick = GTricks + Offset;
            }
            break;
        }

        case TRICK_SETLISTNAME: // This and the next two are for the list of tricks.
        {
            Uint8 *pSkip = mpTrick;
            while (*pSkip)
                pSkip++;
            pSkip++;
            mpTrick = pSkip;
            break;
        }
        case TRICK_COST:
        case TRICK_SETLISTFLAGS: GetWord(mpTrick); break;

        case TRICK_MANUAL:
            mManual = GetByte(mpTrick);
            if (mNum180Spins == 0) mPerfectLanding = 0;
            break;

        case TRICK_IFMANUALFROMGROUND:
        {
            Sint32 Offset = GetWord(mpTrick);
            if (mManualFromGround) mpTrick = GTricks + Offset;
            break;
        }

        case TRICK_MANUALFRICTION: mManualFriction = GetWord(mpTrick); break;

        case TRICK_NOLLIEFLAG: mJustNollied = GetByte(mpTrick); break;

        case TRICK_ENDONGROUND:
            if (mManIsCrouched)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            break;

        case TRICK_CLEARBACKWARDS: mFlipBackwardsFlag = 1; break;

        default:
            // Show the unknown command, which the cursor is already past, and what is around it.
            printf("%d %d %d %d (%d) %d %d %d\n", mpTrick[-4], mpTrick[-3], mpTrick[-2], mpTrick[-1], mpTrick[0], mpTrick[1], mpTrick[2], mpTrick[3]);
            mDoingATrick = 0;
            break;
        }
    } while (!Done);
}

/**
 * Step over one command of a trick script.
 *
 * @param pTrick  The command.
 * @return The command after it.
 */
Uint8 *Trick_Skip(Uint8 *pTrick)
{
    switch (*pTrick)
    {
    case TRICK_PLAY_FORWARDS:
    case TRICK_REVERSE:
    case TRICK_EXIT:
    case TRICK_DISPLAY:
    case TRICK_PAUSE_ANIM:
    case TRICK_CONTINUE_ANIM:
    case TRICK_FRAMEDONE:
    case TRICK_WAITRAIL:
    case TRICK_LOOP:
    case TRICK_BAIL:
    case TRICK_DONE:
    case TRICK_MIRROR:
    case TRICK_WAITROTATE:
    case TRICK_BLOODSPLAT:
    case TRICK_BAILDONE:
    case TRICK_BOARDON:
    case TRICK_BOARDOFF:
    case TRICK_FLIPAFTER:
    case TRICK_NOSPIN:
    case TRICK_CANSPIN:
    case TRICK_RETURN:
    case TRICK_DUST:
    case TRICK_HANDPLANTEND:
    case TRICK_ENDONGROUND:
    case TRICK_CLEARBACKWARDS:
    case TRICK_ROTATEAFTER: pTrick++; break;

    case TRICK_MANUAL:
    case TRICK_NOLLIEFLAG: pTrick += 2; break;

    case TRICK_ANIM:
    case TRICK_SKIP_FRAMES:
    case TRICK_SET_SCORE:
    case TRICK_WAIT_FRAME:
    case TRICK_FREEZE:
    case TRICK_EXTEND_TO:
    case TRICK_HOLD_TWEAK:
    case TRICK_GOTO_HELD:
    case TRICK_GOTO:
    case TRICK_PINGPONG:
    case TRICK_SETOFF:
    case TRICK_RAILFLIP:
    case TRICK_ANIMSPEED:
    case TRICK_DEBUG:
    case TRICK_TURN:
    case TRICK_GRINDTWEAK:
    case TRICK_IFPARALLEL:
    case TRICK_IFBACKWARDS:
    case TRICK_IFRIGHTOFRAIL:
    case TRICK_IFFRONTSIDE:
    case TRICK_GRINDIFFLIPPED:
    case TRICK_SPARKS:
    case TRICK_SETJUMP:
    case TRICK_RAILSLACK:
    case TRICK_HEAVYFRICTION:
    case TRICK_IFINAIR:
    case TRICK_IFBADLEDGE:
    case TRICK_PLAYSFX:
    case TRICK_IFSWITCH:
    case TRICK_GOSUB:
    case TRICK_SETRAILBAIL:
    case TRICK_SETBAIL:
    case TRICK_IFLEDGE:
    case TRICK_MOVESIDEWAYS:
    case TRICK_IFFLIPPED:
    case TRICK_GRAVITY:
    case TRICK_HANDPLANTCORRECTION:
    case TRICK_IFFORWARDS:
    case TRICK_IFNOLLIE:
    case TRICK_COST:
    case TRICK_IFMANUALFROMGROUND:
    case TRICK_MANUALFRICTION:
    case TRICK_SETLISTFLAGS: pTrick += 3; break;

    case TRICK_IFPHYSICSSTATE: pTrick += 4; break;

    case TRICK_TWEAK:
    case TRICK_PLAYSFX2:
    case TRICK_IFSPEEDGT:
    case TRICK_IFFRAME: pTrick += 5; break;

    case TRICK_VELOCITY:
    case TRICK_ROTATE:
    case TRICK_PLAYSFX3:
    case TRICK_VIBRATE: pTrick += 7; break;

    case TRICK_LIPSND:
        pTrick += 9;
        // A mistake of the original: this runs on and skips up to the end of the next name.

    case TRICK_SET_NAME:
    case TRICK_SETLISTNAME:
    {
        pTrick++;
        Uint8 *pSkip = pTrick;
        while (*pSkip)
            pSkip++;
        pSkip++;
        pTrick = pSkip;
        break;
    }

    case TRICK_RANDOMGOTO:
    {
        pTrick++;
        Sint32 narg = GetWord(pTrick);
        pTrick += narg * 2;
        break;
    }

    case TRICK_NOP:
    default:
        printf("Script Error %d\n", *pTrick);
        pTrick++;
        break;
    }
    return pTrick;
}
