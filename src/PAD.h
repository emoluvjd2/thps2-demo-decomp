#ifndef PAD_INC_H
#define PAD_INC_H

#include "TYPES.h"

/** One digital button's current state and frame-history counters. */
struct SButton {
    Uint8 Pressed;
    Uint8 Triggered;
    Sint32 PressedTime;
    Sint32 ReleasedTime;
    Sint32 TriggeredTime;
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
    Uint8 AnaloguePotMapping[4];
    Uint8 RawAnalogueMoveForwardsBackwards;
    Uint8 RawAnalogueMoveLeftRight;
    Uint8 RawAnalogueAimForwardsBackwards;
    Uint8 RawAnalogueAimLeftRight;
    char AnalogueMoveForwardsBackwards;
    char AnalogueMoveLeftRight;
    char AnalogueAimForwardsBackwards;
    char AnalogueAimLeftRight;
    Sint32 Type;
    Uint32 ResetCounter;
    Uint8 Motor0;
    Uint8 Motor1;
    Uint8 Lock;
    Uint8 AlignCalled;
    Uint16 Motor0Timer;
    Uint16 Motor1Timer;
    struct SButton *pTriangle;
    struct SButton *pSquare;
    struct SButton *pCircle;
    struct SButton *pX;
};

/** Shared gameplay input state for the two supported controllers. */
extern struct SControl Pad[2];

void Pad_InitAtStart(void);
void Pad_LockAnalog(void);
void Pad_ClearAllOne(Sint32 pad);
void Pad_ClearAll(void);
void Pad_ClearTriggers(SControl *p_pad);
void Pad_ActuatorOn(Uint8 index, Uint16 time,
                    Uint8 motor, Uint8 motor_value);
void Pad_ActuatorOff(Uint8 index, Uint8 motor);
Sint32 Pad_Update(void);
void Pad_Restore(void);
void Pad_Remap(void);

#endif // PAD_INC_H
