// PAD.cpp -- Controller polling, button history, analogue sticks, vibration
// and button remapping.

#include "TYPES.h"
#include "PAD.h"
#include "MAIN.h"
#include <LIBETC.H>
#include <LIBPAD.H>

/** ID bytes returned for a digital pad, an analogue pad, an analogue stick and a multitap. */
enum { DigitalPad = 0x41, AnaloguePad = 0x73, AnalogueStick = 0x53, Multitap = 0x80 };

/** Eight-byte controller packet decoded from a physical port or multitap. */
struct ControllerData {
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

/** Raw receive buffer filled by the PSY-Q pad library. */
struct ControllerBuffer {
    Uint8 pad[MultitapHeaderSize + ControllersPerPort * PacketSize];
};

static void ReadController(ControllerData *p_controller_data, Uint8 *p_buf);
void Pad_Clear(SControl *p_pad);

/** Persistent gameplay input state for the two supported controllers. */
SControl Pad[2] = {};

/** Raw library receive buffers for the two physical controller ports. */
ControllerBuffer controllers[2] = {};

/** Decoded state for the four possible multitap controllers on each port. */
ControllerData theControllers[2 * ControllersPerPort] = {};

/** Calibrated analogue-stick bounds and centers. */
Sint32 XMinL = 0;
Sint32 XMaxL = 255;
Sint32 YMinL = 0;
Sint32 YMaxL = 255;
Sint32 XMinR = 0;
Sint32 XMaxR = 255;
Sint32 YMinR = 0;
Sint32 YMaxR = 255;
Sint32 XCenterL = 128;
Sint32 YCenterL = 128;
Sint32 XCenterR = 128;
Sint32 YCenterR = 128;

/** Timer used by the unplugged-controller warning. */
Sint32 WarningTimer = 0;

/** Frames elapsed since the last controller activity. */
Sint32 Pad_IdleTime = 0;

/** DualShock actuator alignment packet sent when vibration is set up. */
static Uint8 align[6] = {0, 1, 255, 255, 255, 255};

/** Whether the controller subsystem has completed initialization. */
static Sint32 ControlSystemInitialised = 0;

/**
 * Point each pad's face-button remap links at its own buttons, clear both pads
 * and start controller communication.
 */
void Pad_InitAtStart(void)
{
    for (Sint32 i = 0; i < 2; ++i)
    {
        Pad[i].pTriangle = &Pad[i].Triangle;
        Pad[i].pCircle = &Pad[i].Circle;
        Pad[i].pSquare = &Pad[i].Square;
        Pad[i].pX = &Pad[i].X;
    }
    Pad_ClearAll();
    PadInitMtap(controllers[0].pad, controllers[1].pad);
    PadStartCom();
    Pad_IdleTime = 0;
    ResetMainDemoTimer();
    ControlSystemInitialised = 1;
}

/**
 * Request locked analogue mode on both physical controller ports.
 * The second request is made even if the first port is busy.
 */
void Pad_LockAnalog(void)
{
    PadSetMainMode(0, 1, 3);
    PadSetMainMode(16, 1, 3);
}

/**
 * Clear button, analogue, and reset state for one gameplay pad.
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
    for (Sint32 i = 0; i < 2; ++i)
    {
        Pad_ClearAllOne(i);
    }
}

/**
 * Clear every button-history record and reset the first pad's analogue values.
 *
 * @param p_pad Controller state whose twenty button records are cleared.
 */
void Pad_Clear(SControl *p_pad)
{
    SButton *pBut = &p_pad->Triangle;
    for (Sint32 i = 0; i < 20; ++i)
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
 * Clear the one-frame trigger flag from every button on a pad.
 *
 * @param p_pad Controller state whose twenty button triggers are cleared.
 */
void Pad_ClearTriggers(SControl *p_pad)
{
    SButton *pBut = &p_pad->Triangle;
    for (Sint32 i = 0; i < 20; ++i)
    {
        pBut->Triggered = 0;
        pBut++;
    }
}

/**
 * Start or update one DualShock actuator and its shutoff timer.
 *
 * @param index Gameplay-pad index.
 * @param time Number of updates before the actuator is stopped.
 * @param motor Actuator index, zero or one.
 * @param motor_value Value sent to the selected actuator.
 */
void Pad_ActuatorOn(Uint8 index, Uint16 time, Uint8 motor, Uint8 motor_value)
{
    Sint32 checkIndex = 0;
    Sint32 state;
    Uint8 *p_motor_value;
    Uint16 *p_motor_timer;

    if (GGame != GAME_HORSE)
    {
        checkIndex = index;
    }

    state = PadGetState((index > 0) ? 16 : 0);

    if (state != PadStateDiscon)
    {
        if (state == PadStateFindPad)
        {
            Pad[checkIndex].AlignCalled = 0;
        }

        if (Pad[checkIndex].AlignCalled == 0)
        {
            PadSetAct((index > 0) ? 16 : 0, &Pad[index].Motor0, 2);

            if (state == PadStateFindCTP1)
            {
                Pad[checkIndex].AlignCalled = 1;
            }
            else if (state == PadStateStable &&
                     PadSetActAlign((index > 0) ? 16 : 0, align) != 0)
            {
                Pad[checkIndex].AlignCalled = 1;
            }
        }

        p_motor_value = &Pad[index].Motor0 + motor;
        p_motor_timer = &Pad[index].Motor0Timer;

        *p_motor_value = motor_value;
        p_motor_timer[motor] = time;
    }
}

/**
 * Stop one DualShock actuator and clear its timer.
 *
 * @param index Gameplay-pad index.
 * @param motor Actuator index, zero or one.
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
    for (Sint32 controller_port = 0; controller_port < 2; controller_port++)
    {
        const Sint32 first = controller_port * ControllersPerPort;
        if (controllers[controller_port].pad[1] == Multitap)
        {
            ReadController(&theControllers[first],
                           &controllers[controller_port].pad[MultitapHeaderSize]);
            ReadController(&theControllers[first + 1],
                           &controllers[controller_port].pad[MultitapHeaderSize + PacketSize]);
            ReadController(&theControllers[first + 2],
                           &controllers[controller_port].pad[MultitapHeaderSize + 2 * PacketSize]);
            ReadController(&theControllers[first + 3],
                           &controllers[controller_port].pad[MultitapHeaderSize + 3 * PacketSize]);
        }
        else
        {
            ReadController(&theControllers[first],
                           controllers[controller_port].pad);
            theControllers[first + 1].type = 0;
            theControllers[first + 2].type = 0;
            theControllers[first + 3].type = 0;
        }
    }
}

/**
 * Decode one eight-byte controller packet and restart communication on a type change.
 *
 * A packet with status 0xFF marks the controller as absent. Restarting
 * communication also makes both pads realign their actuators.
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
    if (p_buf[0] == 0xFF)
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
 * Normalize one calibrated analogue axis to the signed gameplay range.
 *
 * @param x Raw axis value.
 * @param min Calibrated minimum.
 * @param max Calibrated maximum.
 * @param c Calibrated center.
 * @return A value from -127 to 127, with a 32-unit center dead zone.
 */
Sint32 Pad_Analog(Sint32 x, Sint32 min, Sint32 max, Sint32 c)
{
    if (x < min)
        return -127;
    if (max < x)
        return 127;
    if (x < c - 32)
    {
        Pad_IdleTime = 0;
        const Sint32 sample = x + 32;
        const Sint32 scaled = -127 * (c - sample);
        const Sint32 low = min + 32;
        return scaled / (c - low);
    }
    if (c + 32 < x)
    {
        Pad_IdleTime = 0;
        const Sint32 sample = x - 32;
        const Sint32 scaled = 127 * (sample - c);
        const Sint32 high = max - 32;
        return scaled / (high - c);
    }
    return 0;
}

/**
 * Poll both controller ports and update their digital, analogue, and motor state.
 *
 * Only the second pad's reset counter is advanced here, while its Start and
 * Select are both held. Reaching the reset count returns before the analogue
 * and button state is updated.
 *
 * @return 1 when either pad's reset counter has reached 120; otherwise 0.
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

    for (Sint32 i = 0; i < 2; ++i)
    {
        if (Pad[i].Motor0Timer != 0)
        {
            Pad[i].Motor0Timer--;
            if (Pad[i].Motor0Timer == 0)
            {
                Pad_ActuatorOff(i, 0);
            }
        }

        if (Pad[i].Motor1Timer != 0)
        {
            Pad[i].Motor1Timer--;
            if (Pad[i].Motor1Timer == 0)
            {
                Pad_ActuatorOff(i, 1);
            }
        }
    }

    ReadControllers();

    if (theControllers[0].type == DigitalPad || theControllers[0].type == AnaloguePad)
    {
        pad0 = ~((theControllers[0].button1 << 8) | theControllers[0].button2);
    }
    else
    {
        Pad_ActuatorOff(0, 0);
        Pad_ActuatorOff(0, 1);
        pad0 = 0;
    }

    if (theControllers[ControllersPerPort].type == DigitalPad ||
        theControllers[ControllersPerPort].type == AnaloguePad)
    {
        pad1 = ~((theControllers[ControllersPerPort].button1 << 8) |
                 theControllers[ControllersPerPort].button2);
    }
    else
    {
        Pad_ActuatorOff(1, 0);
        Pad_ActuatorOff(1, 1);
        pad1 = 0;
    }

    pad_data = (pad1 << 16) + pad0;
    Pad[0].Type = theControllers[0].type;
    Pad[1].Type = theControllers[ControllersPerPort].type;

    a0 = theControllers[0].analog0 & ~3;
    b0 = theControllers[0].analog1 & ~3;
    c0 = theControllers[0].analog2 & ~3;
    d0 = theControllers[0].analog3 & ~3;
    a1 = theControllers[ControllersPerPort].analog0 & ~3;
    b1 = theControllers[ControllersPerPort].analog1 & ~3;
    c1 = theControllers[ControllersPerPort].analog2 & ~3;
    d1 = theControllers[ControllersPerPort].analog3 & ~3;

    if (pad_data != 0 ||
        a0 != olda0 || b0 != oldb0 || c0 != oldc0 || d0 != oldd0 ||
        a1 != olda1 || b1 != oldb1 || c1 != oldc1 || d1 != oldd1)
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

    if (Pad[0].ResetCounter == 120 || Pad[1].ResetCounter == 120)
    {
        return 1;
    }

    for (Sint32 p = 0; p < 2; ++p)
    {
        if (Pad[p].Type == AnaloguePad || Pad[p].Type == AnalogueStick)
        {
            Pad[p].AnalogueAimLeftRight =
                Pad_Analog(theControllers[p * ControllersPerPort].analog0, XMinR, XMaxR, XCenterR);
            Pad[p].AnalogueAimForwardsBackwards =
                Pad_Analog(theControllers[p * ControllersPerPort].analog1, YMinR, YMaxR, YCenterR);
            Pad[p].AnalogueMoveLeftRight =
                Pad_Analog(theControllers[p * ControllersPerPort].analog2, XMinL, XMaxL, XCenterL);
            Pad[p].AnalogueMoveForwardsBackwards =
                Pad_Analog(theControllers[p * ControllersPerPort].analog3, YMinL, YMaxL, YCenterL);
        }
        else
        {
            Pad[p].AnalogueAimLeftRight = 0;
            Pad[p].AnalogueAimForwardsBackwards = 0;
            Pad[p].AnalogueMoveLeftRight = 0;
            Pad[p].AnalogueMoveForwardsBackwards = 0;
        }
    }

    for (Sint32 p = 0; p < 2; ++p)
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

        Pad_Button(pBut++, (pad_data & PADLleft) | ((Sint8)Pad[p].AnalogueMoveLeftRight < -40));
        Pad_Button(pBut++, (pad_data & PADLright) | ((Sint8)Pad[p].AnalogueMoveLeftRight > 40));
        Pad_Button(pBut++, (pad_data & PADLup) | ((Sint8)Pad[p].AnalogueMoveForwardsBackwards < -40));
        Pad_Button(pBut++, (pad_data & PADLdown) | ((Sint8)Pad[p].AnalogueMoveForwardsBackwards > 40));
        Pad_Button(pBut++, pad_data & PADi);
        Pad_Button(pBut++, pad_data & PADj);
        Pad_Button(pBut++, pad_data & PADstart);
        Pad_Button(pBut, pad_data & PADselect);
        pad_data >>= 16;
    }

    return 0;
}

/**
 * Undo Pad_Remap: copy each pad's Triangle, Square, Circle and X states back to
 * the buttons they were taken from.
 *
 * Left and Right are swapped back when the flip-screen cheat is on.
 */
void Pad_Restore(void)
{
    SButton TempButtonTriangle;
    SButton TempButtonX;
    SButton TempButtonCircle;
    SButton TempButtonSquare;

    for (Sint32 i = 0; i < 2; ++i)
    {
        TempButtonTriangle = Pad[i].Triangle;
        TempButtonCircle = Pad[i].Circle;
        TempButtonSquare = Pad[i].Square;
        TempButtonX = Pad[i].X;

        *Pad[i].pTriangle = TempButtonTriangle;
        *Pad[i].pCircle = TempButtonCircle;
        *Pad[i].pSquare = TempButtonSquare;
        *Pad[i].pX = TempButtonX;

        if (Cheat_FlipScreen)
        {
            SButton Temp = Pad[i].Right;
            Pad[i].Right = Pad[i].Left;
            Pad[i].Left = Temp;
        }
    }
}

/**
 * Load each pad's Triangle, Square, Circle and X states from the buttons the
 * controller configuration assigns to them.
 *
 * Left and Right are also swapped when the flip-screen cheat is on.
 */
void Pad_Remap(void)
{
    SButton TempButtonTriangle;
    SButton TempButtonX;
    SButton TempButtonCircle;
    SButton TempButtonSquare;

    for (Sint32 i = 0; i < 2; ++i)
    {
        TempButtonTriangle = *Pad[i].pTriangle;
        TempButtonCircle = *Pad[i].pCircle;
        TempButtonSquare = *Pad[i].pSquare;
        TempButtonX = *Pad[i].pX;

        Pad[i].Triangle = TempButtonTriangle;
        Pad[i].Circle = TempButtonCircle;
        Pad[i].Square = TempButtonSquare;
        Pad[i].X = TempButtonX;

        if (Cheat_FlipScreen)
        {
            SButton Temp = Pad[i].Right;
            Pad[i].Right = Pad[i].Left;
            Pad[i].Left = Temp;
        }
    }
}
