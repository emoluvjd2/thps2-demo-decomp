#ifndef PAD_INC_H
#define PAD_INC_H

#include "TYPES.h"

/** Pad number for the functions that can read both pads. */
enum { BothPads = -1 };

/** Pads that the game reads. */
enum { NUMPADS = 2 };

/** A stick within this distance of its center gives no direction. */
enum { ANALOGTRICKZONE = 40 };

/** ID bytes of no controller, a digital pad, an analog pad, an analog stick and a multitap. */
enum { CTRL_NONE = 0, CTRL_STANDARD = 0x41, CTRL_ANALOGUEVIBRATOR = 0x73, CTRL_ANALOGUE2STICK = 0x53, CTRL_MULTITAP = 0x80 };

/** One button. The three times count updates of the pads. */
struct SButton
{
    Uint8 Pressed;
    /** The button was pressed in this update, and nobody has taken notice of it yet. */
    Uint8 Triggered;
    /** How long the button has been held, or 0. */
    Sint32 PressedTime;
    /** How long it has not been held, or 0. */
    Sint32 ReleasedTime;
    /** How long ago it was last pressed. */
    Sint32 TriggeredTime;
};

/** The buttons, sticks and motors of one controller. */
struct SControl
{
    enum { ButtonCount = 20 };

    SButton Triangle;
    SButton Square;
    SButton Circle;
    SButton X;
    SButton LeftOne;
    SButton LeftTwo;
    SButton RightOne;
    SButton RightTwo;
    SButton Left;
    SButton Right;
    SButton Up;
    SButton Down;
    SButton AnalogueLeft; // The two sticks pressed down.
    SButton AnalogueRight;
    SButton Start;
    SButton Select;
    /** Nothing uses these four buttons and the eight bytes after them. */
    SButton Crouch;
    SButton Jump;
    SButton SmartBomb;
    SButton SelectWeapon;
    Uint8 AnaloguePotMapping[4];
    Uint8 RawAnalogueMoveForwardsBackwards;
    Uint8 RawAnalogueMoveLeftRight;
    Uint8 RawAnalogueAimForwardsBackwards;
    Uint8 RawAnalogueAimLeftRight;
    /** The sticks, from -127 to 127: the left one moves, the right one aims. */
    Sint8 AnalogueMoveForwardsBackwards;
    Sint8 AnalogueMoveLeftRight;
    Sint8 AnalogueAimForwardsBackwards;
    Sint8 AnalogueAimLeftRight;
    /** ID byte of the controller, or CTRL_NONE. */
    Sint32 Type;
    /** Updates that Start and Select have been held. It only counts for the second pad. */
    Uint32 ResetCounter;
    /** Strength of the two motors, and below how many updates they still run. */
    Uint8 Motor0;
    Uint8 Motor1;
    /** Nothing uses this. */
    Uint8 Lock;
    /** Whether the controller has been told which byte is for which motor. */
    Uint8 AlignCalled;
    Uint16 Motor0Timer;
    Uint16 Motor1Timer;
    /** The buttons that the four shoulder buttons are taken from. */
    SButton *pLeftOne;
    SButton *pLeftTwo;
    SButton *pRightOne;
    SButton *pRightTwo;
};

/** The two controllers. */
extern SControl Pad[NUMPADS];

/** Set up both pads and start reading the controllers. */
void Pad_InitAtStart(void);
/** Switch both controllers to analog mode and keep them in it. */
void Pad_LockAnalog(void);
/** Release every button of one pad, and center its sticks and those of the first pad. */
void Pad_ClearAllOne(Sint32 pad);
/** Release every button and center the sticks of both pads. */
void Pad_ClearAll(void);
/** Forget which buttons of a pad were pressed this frame. */
void Pad_ClearTriggers(SControl *p_pad);
/** Return the extended mode of a controller, or zero if it has none. */
Sint32 Pad_GetExtendedMode(Sint32 index);

/** Motors of a DualShock: the small one only runs or stops, the large one has a strength. */
enum { SmallMotor = 0, LargeMotor = 1 };
/** Run a motor at a strength for a number of updates of the pads. */
void Pad_ActuatorOn(Uint8 index, Uint16 time, Uint8 motor, Uint8 motor_value);
/** Stop a motor. */
void Pad_ActuatorOff(Uint8 index, Uint8 motor);
/** Read both controllers. Returns 1 when Start and Select were held long enough on the second pad; nothing looks at it. */
Sint32 Pad_Update(void);
/** Undo the player's configuration of the shoulder buttons. */
void Pad_Restore(void);
/** Apply the player's configuration of the shoulder buttons. */
void Pad_Remap(void);

#endif // PAD_INC_H
