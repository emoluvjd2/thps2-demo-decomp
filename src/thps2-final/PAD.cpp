// PAD.cpp -- Controller polling, button history, analog sticks, vibration
// and button remapping.

#include "TYPES.h"
#include "PAD.h"
#include "MAIN.h"
#include <LIBETC.H>
#include <LIBPAD.H>

/** ID bytes returned for a digital pad, an analog pad, an analog stick and a multitap. */
enum { CTRL_STANDARD = 0x41, CTRL_ANALOGUEVIBRATOR = 0x73, CTRL_ANALOGUE2STICK = 0x53, CTRL_MULTITAP = 0x80 };

/** Port numbers of the pad library. */
enum { FirstPort = 0, SecondPort = 0x10 };

/** For PadSetMainMode: the analog mode, and that the player cannot leave it. */
enum { AnalogMode = 1, LockMode = 3 };

/** Status of a packet when no controller answered. */
enum { NoController = 0xFF };

/** Middle and end of a stick axis from the controller. Its two low bits are noise. */
enum { AxisCenter = 128, AxisMaximum = 255, AxisNoise = 3 };

/** Range of a stick axis in the game, and how far from the center it stays at zero. */
enum { ANALOGUE_RANGE = 127, ANALOGUE_DEADZONE = 32 };

/** Updates that Start and Select have to be held for Pad_Update to return 1. */
enum { RESET_DELAY = 120 };

/** What one controller sends: eight bytes. */
struct ControllerData
{
    Uint8 status;
    Uint8 type;
    Uint8 button1;
    Uint8 button2;
    Uint8 analog0;
    Uint8 analog1;
    Uint8 analog2;
    Uint8 analog3;
};

/** A multitap returns four packets after a two-byte header. */
static const Sint32 ControllersPerPort = 4;
static const Sint32 MultitapHeaderSize = 2;
static const Sint32 PacketSize = sizeof(ControllerData);

/** Where the pad library puts what a port sends. */
struct ControllerBuffer
{
    Uint8 pad[MultitapHeaderSize + ControllersPerPort * PacketSize];
};

static void ReadController(ControllerData *p_controller_data, Uint8 *p_buf);
void Pad_Clear(SControl *p_pad);

/** The two controllers. */
SControl Pad[NUMPADS] = {};

/** What the two ports sent. */
ControllerBuffer controllers[NUMPADS] = {};

/** The same for each controller, four to a port. */
ControllerData theControllers[NUMPADS * ControllersPerPort] = {};

/** Ends and middle of each stick axis. Nothing ever changes them. */
Sint32 XMinL = 0;
Sint32 XMaxL = AxisMaximum;
Sint32 YMinL = 0;
Sint32 YMaxL = AxisMaximum;
Sint32 XMinR = 0;
Sint32 XMaxR = AxisMaximum;
Sint32 YMinR = 0;
Sint32 YMaxR = AxisMaximum;
Sint32 XCenterL = AxisCenter;
Sint32 YCenterL = AxisCenter;
Sint32 XCenterR = AxisCenter;
Sint32 YCenterR = AxisCenter;

/** Nothing uses it. */
Sint32 WarningTimer = 0;

/** Updates since anyone touched a pad. Nothing reads it. */
Sint32 Pad_IdleTime = 0;

/** Tells a DualShock which of the two bytes sent to it is for which motor. */
static Uint8 align[6] = {0, 1, 255, 255, 255, 255};

/** Whether Pad_InitAtStart has run. Nothing reads it. */
static Sint32 ControlSystemInitialised = 0;

/**
 * Give the four shoulder buttons of each pad their own meaning, clear both pads
 * and start controller communication.
 */
void Pad_InitAtStart(void)
{
    for (Sint32 i = 0; i < NUMPADS; ++i)
    {
        Pad[i].pLeftOne = &Pad[i].LeftOne;
        Pad[i].pLeftTwo = &Pad[i].LeftTwo;
        Pad[i].pRightOne = &Pad[i].RightOne;
        Pad[i].pRightTwo = &Pad[i].RightTwo;
    }
    Pad_ClearAll();
    PadInitMtap(controllers[0].pad, controllers[1].pad);
    PadStartCom();
    Pad_IdleTime = 0;
    ResetMainDemoTimer();
    ControlSystemInitialised = 1;
}

/**
 * Request locked analog mode on both physical controller ports.
 * The second request is made even if the first port is busy.
 */
void Pad_LockAnalog(void)
{
    PadSetMainMode(FirstPort, AnalogMode, LockMode);
    PadSetMainMode(SecondPort, AnalogMode, LockMode);
}

/**
 * Clear button, analog, and reset state for one gameplay pad.
 *
 * @param pad Index of the gameplay pad to clear.
 */
void Pad_ClearAllOne(Sint32 pad)
{
    Pad_Clear(&Pad[pad]);
    Pad[pad].ResetCounter = 0;
    Pad[pad].AnalogueAimLeftRight = 0;
    Pad[pad].AnalogueAimForwardsBackwards = 0;
    Pad[pad].AnalogueMoveLeftRight = 0;
    Pad[pad].AnalogueMoveForwardsBackwards = 0;
}

/**
 * Clear both gameplay pads.
 */
void Pad_ClearAll(void)
{
    for (Sint32 i = 0; i < NUMPADS; ++i)
    {
        Pad_ClearAllOne(i);
    }
}

/**
 * Clear every button of a pad. A mistake: the sticks of the first pad are
 * centered, whichever pad is cleared.
 *
 * @param p_pad Controller state whose twenty button records are cleared.
 */
void Pad_Clear(SControl *p_pad)
{
    SButton *pBut = &p_pad->Triangle;
    for (Sint32 i = 0; i < SControl::ButtonCount; ++i)
    {
        pBut->Pressed = 0;
        pBut->Triggered = 0;
        pBut->PressedTime = 0;
        pBut->ReleasedTime = 0;
        pBut->TriggeredTime = 0;
        ++pBut;
    }

    Pad[0].AnalogueMoveForwardsBackwards = 0;
    Pad[0].AnalogueMoveLeftRight = 0;
    Pad[0].AnalogueAimForwardsBackwards = 0;
    Pad[0].AnalogueAimLeftRight = 0;
}

/**
 * Forget which buttons of a pad were just pressed.
 *
 * @param p_pad Controller state whose twenty button triggers are cleared.
 */
void Pad_ClearTriggers(SControl *p_pad)
{
    SButton *pBut = &p_pad->Triangle;
    for (Sint32 i = 0; i < SControl::ButtonCount; ++i)
    {
        pBut->Triggered = 0;
        pBut++;
    }
}

/**
 * Return the extended mode of a controller, which tells whether it has motors.
 *
 * Asks up to ten times for a controller that is ready.
 *
 * @param index Controller number; any but zero is the second one.
 * @return Terminal type of the extended mode, or zero without a controller, without
 *         such a mode or when the controller is never ready.
 */
Sint32 Pad_GetExtendedMode(Sint32 index)
{
    Sint32 port = index ? SecondPort : FirstPort;
    for (Sint32 tries = 9; tries != -1; tries--)
    {
        Sint32 state = PadGetState(port);

        if (state == PadStateDiscon) break;
        if (state == PadStateStable) return PadInfoMode(port, InfoModeCurExID, 0);
    }
    return 0;
}

/**
 * Run one motor of a DualShock for a while. The automatic test leaves the
 * motors alone.
 *
 * @param index Gameplay-pad index.
 * @param time Updates of the pads after which the motor stops.
 * @param motor SmallMotor or LargeMotor.
 * @param motor_value Value sent to the selected actuator.
 */
void Pad_ActuatorOn(Uint8 index, Uint16 time, Uint8 motor, Uint8 motor_value)
{
    if (GAutoTest) return;

    // In a HORSE game the first pad's record tells whether the motors are aligned.
    Sint32 checkIndex = 0;
    if (GGame != GAME_HORSE) checkIndex = index;

    Sint32 state = PadGetState((index > 0) ? SecondPort : FirstPort);

    if (state == PadStateDiscon) return;
    if (state == PadStateFindPad)
    {
        Pad[checkIndex].AlignCalled = 0;
    }

    if (Pad[checkIndex].AlignCalled == 0)
    {
        PadSetAct((index > 0) ? SecondPort : FirstPort, &Pad[index].Motor0, 2);

        if (state == PadStateFindCTP1)
        {
            Pad[checkIndex].AlignCalled = 1;
        }
        else if (state == PadStateStable && PadSetActAlign((index > 0) ? SecondPort : FirstPort, align) != 0)
        {
            Pad[checkIndex].AlignCalled = 1;
        }
    }

    Uint8 *p_motor_value = &Pad[index].Motor0;
    Uint16 *p_motor_timer = &Pad[index].Motor0Timer;

    p_motor_value[motor] = motor_value;
    p_motor_timer[motor] = time;
}

/**
 * Stop one DualShock actuator and clear its timer.
 *
 * @param index Gameplay-pad index.
 * @param motor SmallMotor or LargeMotor.
 */
void Pad_ActuatorOff(Uint8 index, Uint8 motor)
{
    Uint8 *p_motor_value = &Pad[index].Motor0 + motor;
    Uint16 *p_motor_timer = &Pad[index].Motor0Timer + motor;

    *p_motor_value = 0;
    *p_motor_timer = 0;
}

/**
 * Update one button's pressed, released, and triggered history.
 *
 * @param p_but Button history to update.
 * @param state Nonzero when the button is currently pressed.
 */
void Pad_Button(SButton *p_but, Sint32 state)
{
    p_but->TriggeredTime++;
    if (p_but->Pressed == 0)
    {
        if (state != 0)
        {
            p_but->Triggered = 1;
            p_but->TriggeredTime = 0;
        }
    }

    if (state != 0)
    {
        Pad_IdleTime = 0;
        ResetMainDemoTimer();
        p_but->Pressed = 1;
    }
    else
    {
        p_but->Pressed = 0;
    }

    if (p_but->Pressed != 0)
    {
        p_but->ReleasedTime = 0;
        p_but->PressedTime++;
    }
    else
    {
        p_but->PressedTime = 0;
        p_but->ReleasedTime++;
    }
}

/**
 * Decode both ports' receive buffers into theControllers.
 *
 * A port with a multitap fills all four of its entries; otherwise only the
 * first is filled and the other three are marked as having no controller.
 */
static void ReadControllers(void)
{
    for (Sint32 controller_port = 0; controller_port < NUMPADS; controller_port++)
    {
        const Sint32 first = controller_port * ControllersPerPort;
        if (controllers[controller_port].pad[1] == CTRL_MULTITAP)
        {
            ReadController(&theControllers[first], &controllers[controller_port].pad[MultitapHeaderSize]);
            ReadController(&theControllers[first + 1], &controllers[controller_port].pad[MultitapHeaderSize + PacketSize]);
            ReadController(&theControllers[first + 2], &controllers[controller_port].pad[MultitapHeaderSize + 2 * PacketSize]);
            ReadController(&theControllers[first + 3], &controllers[controller_port].pad[MultitapHeaderSize + 3 * PacketSize]);
        }
        else
        {
            ReadController(&theControllers[first], controllers[controller_port].pad);
            theControllers[first + 1].type = 0;
            theControllers[first + 2].type = 0;
            theControllers[first + 3].type = 0;
        }
    }
}

/**
 * Take over what one controller sent. When another type of controller is there
 * than before, the communication starts again and both pads align their motors
 * again.
 *
 * @param p_controller_data Decoded controller state to update.
 * @param p_buf Raw controller packet returned by the pad library.
 */
static void ReadController(ControllerData *p_controller_data, Uint8 *p_buf)
{
    Uint8 old_type = p_controller_data->type;
    p_controller_data->status = p_buf[0];
    p_controller_data->type = p_buf[1];
    p_controller_data->button1 = p_buf[2];
    p_controller_data->button2 = p_buf[3];
    p_controller_data->analog0 = p_buf[4];
    p_controller_data->analog1 = p_buf[5];
    p_controller_data->analog2 = p_buf[6];
    p_controller_data->analog3 = p_buf[7];
    if (p_buf[0] == NoController)
    {
        p_controller_data->type = 0;
    }
    else if (old_type != p_controller_data->type)
    {
        PadStopCom();
        PadStartCom();
        Pad[0].AlignCalled = 0;
        Pad[1].AlignCalled = 0;
    }
}

/**
 * Turn a position on a stick axis into the range that the game uses.
 *
 * @param x Raw axis value.
 * @param min Where the axis begins.
 * @param max Where the axis ends.
 * @param c Middle of the axis.
 * @return A value from -127 to 127; 0 for up to 32 to each side of the middle.
 */
Sint32 Pad_Analog(Sint32 x, Sint32 min, Sint32 max, Sint32 c)
{
    if (x < min) return -ANALOGUE_RANGE;
    if (max < x) return ANALOGUE_RANGE;
    if (x < c - ANALOGUE_DEADZONE)
    {
        Pad_IdleTime = 0;
        return -ANALOGUE_RANGE * (c - ANALOGUE_DEADZONE - x) / (c - ANALOGUE_DEADZONE - min);
    }
    if (c + ANALOGUE_DEADZONE < x)
    {
        Pad_IdleTime = 0;
        return ANALOGUE_RANGE * (x - (c + ANALOGUE_DEADZONE)) / (max - (c + ANALOGUE_DEADZONE));
    }
    return 0;
}

/**
 * Read both ports, and update the buttons, sticks and motors of both pads. Of
 * an analog stick only the sticks are read, not the buttons.
 *
 * By mistake only the second pad counts how long its Start and Select are both held; the
 * counter of the first pad stays 0. In the one update in which 120 is reached
 * the sticks and buttons stay as they were.
 *
 * @return 1 in that update, otherwise 0. No caller looks at it.
 */
Sint32 Pad_Update(void)
{
    Uint32 pad_data;
    SButton *pBut;
    Uint16 pad0;
    Uint16 pad1;
    static Sint32 olda0;
    static Sint32 oldb0;
    static Sint32 oldc0;
    static Sint32 oldd0;
    static Sint32 olda1;
    static Sint32 oldb1;
    static Sint32 oldc1;
    static Sint32 oldd1;
    Sint32 a0;
    Sint32 b0;
    Sint32 c0;
    Sint32 d0;
    Sint32 a1;
    Sint32 b1;
    Sint32 c1;
    Sint32 d1;

    for (Sint32 i = 0; i < NUMPADS; ++i)
    {
        if (Pad[i].Motor0Timer != 0)
        {
            Pad[i].Motor0Timer--;
            if (Pad[i].Motor0Timer == 0)
            {
                Pad_ActuatorOff(i, SmallMotor);
            }
        }

        if (Pad[i].Motor1Timer != 0)
        {
            Pad[i].Motor1Timer--;
            if (Pad[i].Motor1Timer == 0)
            {
                Pad_ActuatorOff(i, LargeMotor);
            }
        }
    }

    ReadControllers();

    if (theControllers[0].type == CTRL_STANDARD || theControllers[0].type == CTRL_ANALOGUEVIBRATOR)
    {
        pad0 = ~((theControllers[0].button1 << 8) | theControllers[0].button2);
    }
    else
    {
        Pad_ActuatorOff(0, SmallMotor);
        Pad_ActuatorOff(0, LargeMotor);
        pad0 = 0;
    }

    if (theControllers[ControllersPerPort].type == CTRL_STANDARD || theControllers[ControllersPerPort].type == CTRL_ANALOGUEVIBRATOR)
    {
        pad1 = ~((theControllers[ControllersPerPort].button1 << 8) | theControllers[ControllersPerPort].button2);
    }
    else
    {
        Pad_ActuatorOff(1, SmallMotor);
        Pad_ActuatorOff(1, LargeMotor);
        pad1 = 0;
    }

    pad_data = (pad1 << 16) + pad0;
    Pad[0].Type = theControllers[0].type;
    Pad[1].Type = theControllers[ControllersPerPort].type;

    a0 = theControllers[0].analog0 & ~AxisNoise;
    b0 = theControllers[0].analog1 & ~AxisNoise;
    c0 = theControllers[0].analog2 & ~AxisNoise;
    d0 = theControllers[0].analog3 & ~AxisNoise;
    a1 = theControllers[ControllersPerPort].analog0 & ~AxisNoise;
    b1 = theControllers[ControllersPerPort].analog1 & ~AxisNoise;
    c1 = theControllers[ControllersPerPort].analog2 & ~AxisNoise;
    d1 = theControllers[ControllersPerPort].analog3 & ~AxisNoise;

    if (pad_data != 0 || a0 != olda0 || b0 != oldb0 || c0 != oldc0 || d0 != oldd0 || a1 != olda1 || b1 != oldb1 || c1 != oldc1 || d1 != oldd1)
    {
        olda0 = a0;
        oldb0 = b0;
        oldc0 = c0;
        oldd0 = d0;
        olda1 = a1;
        oldb1 = b1;
        oldc1 = c1;
        oldd1 = d1;
    }
    else
    {
        Pad_IdleTime++;
    }

    if (((pad_data >> 16) & (PADstart | PADselect)) != (PADstart | PADselect))
    {
        Pad[1].ResetCounter = 0;
    }
    else
    {
        Pad[1].ResetCounter++;
    }

    if (Pad[0].ResetCounter == RESET_DELAY || Pad[1].ResetCounter == RESET_DELAY)
    {
        return 1;
    }

    for (Sint32 p = 0; p < NUMPADS; ++p)
    {
        if (Pad[p].Type == CTRL_ANALOGUEVIBRATOR || Pad[p].Type == CTRL_ANALOGUE2STICK)
        {
            Pad[p].AnalogueAimLeftRight = Pad_Analog(theControllers[p * ControllersPerPort].analog0, XMinR, XMaxR, XCenterR);
            Pad[p].AnalogueAimForwardsBackwards = Pad_Analog(theControllers[p * ControllersPerPort].analog1, YMinR, YMaxR, YCenterR);
            Pad[p].AnalogueMoveLeftRight = Pad_Analog(theControllers[p * ControllersPerPort].analog2, XMinL, XMaxL, XCenterL);
            Pad[p].AnalogueMoveForwardsBackwards = Pad_Analog(theControllers[p * ControllersPerPort].analog3, YMinL, YMaxL, YCenterL);
        }
        else
        {
            Pad[p].AnalogueAimLeftRight = 0;
            Pad[p].AnalogueAimForwardsBackwards = 0;
            Pad[p].AnalogueMoveLeftRight = 0;
            Pad[p].AnalogueMoveForwardsBackwards = 0;
        }
    }

    for (Sint32 p = 0; p < NUMPADS; ++p)
    {
        pBut = &Pad[p].Triangle;

        Pad_Button(pBut++, pad_data & PADRup);
        Pad_Button(pBut++, pad_data & PADRleft);
        Pad_Button(pBut++, pad_data & PADRright);
        Pad_Button(pBut++, pad_data & PADRdown);
        Pad_Button(pBut++, pad_data & PADL1);
        Pad_Button(pBut++, pad_data & PADL2);
        Pad_Button(pBut++, pad_data & PADR1);
        Pad_Button(pBut++, pad_data & PADR2);

        Pad_Button(pBut++, (pad_data & PADLleft) | (Pad[p].AnalogueMoveLeftRight < -ANALOGTRICKZONE));
        Pad_Button(pBut++, (pad_data & PADLright) | (Pad[p].AnalogueMoveLeftRight > ANALOGTRICKZONE));
        Pad_Button(pBut++, (pad_data & PADLup) | (Pad[p].AnalogueMoveForwardsBackwards < -ANALOGTRICKZONE));
        Pad_Button(pBut++, (pad_data & PADLdown) | (Pad[p].AnalogueMoveForwardsBackwards > ANALOGTRICKZONE));
        Pad_Button(pBut++, pad_data & PADi);
        Pad_Button(pBut++, pad_data & PADj);
        Pad_Button(pBut++, pad_data & PADstart);
        Pad_Button(pBut, pad_data & PADselect);
        pad_data >>= 16;
    }

    return 0;
}

/**
 * Undo Pad_Remap: put the states of each pad's four shoulder buttons back to
 * the buttons they were taken from.
 *
 * Left and Right, and L1 and R1, are first swapped back when one player skates
 * with the flip-screen cheat.
 */
void Pad_Restore(void)
{
    SButton TempButtonLeftOne;
    SButton TempButtonLeftTwo;
    SButton TempButtonRightOne;
    SButton TempButtonRightTwo;

    for (Sint32 i = 0; i < NUMPADS; ++i)
    {
        if (Cheat_FlipScreen && GNumberOfPlayers == 1)
        {
            SButton Temp = Pad[i].Right;
            Pad[i].Right = Pad[i].Left;
            Pad[i].Left = Temp;
            Temp = Pad[i].RightOne;
            Pad[i].RightOne = Pad[i].LeftOne;
            Pad[i].LeftOne = Temp;
        }

        TempButtonLeftOne = Pad[i].LeftOne;
        TempButtonLeftTwo = Pad[i].LeftTwo;
        TempButtonRightOne = Pad[i].RightOne;
        TempButtonRightTwo = Pad[i].RightTwo;

        *Pad[i].pLeftOne = TempButtonLeftOne;
        *Pad[i].pLeftTwo = TempButtonLeftTwo;
        *Pad[i].pRightOne = TempButtonRightOne;
        *Pad[i].pRightTwo = TempButtonRightTwo;
    }
}

/**
 * Take the states of each pad's four shoulder buttons from the ones that the
 * player's configuration assigns to them.
 *
 * Left and Right, and L1 and R1, are then swapped when one player skates with
 * the flip-screen cheat.
 */
void Pad_Remap(void)
{
    SButton TempButtonLeftOne;
    SButton TempButtonRightTwo;
    SButton TempButtonLeftTwo;
    SButton TempButtonRightOne;

    for (Sint32 i = 0; i < NUMPADS; ++i)
    {
        TempButtonLeftOne = *Pad[i].pLeftOne;
        TempButtonLeftTwo = *Pad[i].pLeftTwo;
        TempButtonRightOne = *Pad[i].pRightOne;
        TempButtonRightTwo = *Pad[i].pRightTwo;

        Pad[i].LeftOne = TempButtonLeftOne;
        Pad[i].LeftTwo = TempButtonLeftTwo;
        Pad[i].RightOne = TempButtonRightOne;
        Pad[i].RightTwo = TempButtonRightTwo;

        if (Cheat_FlipScreen && GNumberOfPlayers == 1)
        {
            SButton Temp = Pad[i].Right;
            Pad[i].Right = Pad[i].Left;
            Pad[i].Left = Temp;
            Temp = Pad[i].RightOne;
            Pad[i].RightOne = Pad[i].LeftOne;
            Pad[i].LeftOne = Temp;
        }
    }
}
