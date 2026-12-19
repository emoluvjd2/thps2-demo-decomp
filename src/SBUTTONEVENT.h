#ifndef SBUTTONEVENT_INC_H
#define SBUTTONEVENT_INC_H

/** One recorded pad-button transition and the frame count it happened at. */
struct SButtonEvent {
    unsigned char Button;
    unsigned char Pressed;
    unsigned int Time;
};

#endif // SBUTTONEVENT_INC_H
