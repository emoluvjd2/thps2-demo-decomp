#ifndef STRICKQUEUE_INC_H
#define STRICKQUEUE_INC_H

/** One queued trick script with the frame and button event that requested it. */
struct STrickQueue {
    short *pTrick;
    unsigned int Time;
    int Button;
    unsigned int EventTime;
};

#endif // STRICKQUEUE_INC_H
