#ifndef PAD_INC_H
#define PAD_INC_H

#include "TYPES.h"

/** One digital button's current state and frame-history counters. */
struct SButton {
    u8 Pressed;
    u8 Triggered;
    s32 PressedTime;
    s32 ReleasedTime;
    s32 TriggeredTime;
};

/** Decoded gameplay state, motor state, and remap targets for one pad. */
struct SControl {
    struct SButton Triangle;
    struct SButton Square;
    struct SButton Circle;
    struct SButton X;
    struct SButton LeftOne;
    struct SButton LeftTwo;
    struct SButton RightOne;
    struct SButton RightTwo;
    struct SButton Left;
    struct SButton Right;
    struct SButton Up;
    struct SButton Down;
    struct SButton AnalogueLeft;
    struct SButton AnalogueRight;
    struct SButton Start;
    struct SButton Select;
    struct SButton Crouch;
    struct SButton Jump;
    struct SButton SmartBomb;
    struct SButton SelectWeapon;
    u8 AnaloguePotMapping[4];
    u8 RawAnalogueMoveForwardsBackwards;
    u8 RawAnalogueMoveLeftRight;
    u8 RawAnalogueAimForwardsBackwards;
    u8 RawAnalogueAimLeftRight;
    char AnalogueMoveForwardsBackwards;
    char AnalogueMoveLeftRight;
    char AnalogueAimForwardsBackwards;
    char AnalogueAimLeftRight;
    s32 Type;
    u32 ResetCounter;
    u8 Motor0;
    u8 Motor1;
    u8 Lock;
    u8 AlignCalled;
    u16 Motor0Timer;
    u16 Motor1Timer;
    struct SButton *pTriangle;
    struct SButton *pSquare;
    struct SButton *pCircle;
    struct SButton *pX;
};

/** Shared gameplay input state for the two supported controllers. */
extern struct SControl Pad[2];

void Pad_InitAtStart(void);
void Pad_LockAnalog(void);
void Pad_ClearAllOne(s32 pad);
void Pad_ClearAll(void);
void Pad_ClearTriggers(SControl *p_pad);
void Pad_ActuatorOn(u8 index, u16 time,
                    u8 motor, u8 motor_value);
void Pad_ActuatorOff(u8 index, u8 motor);
s32 Pad_Update(void);
void Pad_Restore(void);
void Pad_Remap(void);

#endif // PAD_INC_H
