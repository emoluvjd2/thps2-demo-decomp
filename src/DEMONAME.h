#ifndef DEMONAME_INC_H
#define DEMONAME_INC_H

/**
 * Name of the replay that the attract mode shows next, defined by FRONT.cpp. The
 * main program moves its letter on after each one.
 */
extern char DemoName[30];

/** Place of the letter in DemoName, and the letters of the demos on the disc. */
enum { DemoLetterPlace = 4, FirstDemoLetter = 'A', LastDemoLetter = 'J' };

#endif // DEMONAME_INC_H
