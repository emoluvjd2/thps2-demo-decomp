// The window that loads the newest career when the game is started.
#ifndef AUTOLOAD_INC_H
#define AUTOLOAD_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "MEMCARD.h"
#include "SCREENTOOLS.h"

class TextBox;
struct reloc_mod;

/** Looks for careers on the memory card and loads the one saved last. */
class AutoloadCareerScreen : public ScreenElementList
{
public:
    AutoloadCareerScreen();
    ~AutoloadCareerScreen();
    void update();
    void draw(Sint32 x, Sint32 y);
    /** Return MEMRESULT_DONE once a career was loaded or none can be, before that MEMRESULT_NONE. */
    Sint32 isDone();

    /** Steps of the window. */
    enum { STATE_SCANNING = 4, STATE_LOADING = 9, STATE_FAILED = 11 };

    /** Never used. */
    Sint32 mUnused;
    Font mFont;
    MemoryCardManager mManager;
    EMemScreenStatus mScreenStatus;
    Sint32 mState;
    TextBox *mpMessage;
    /** What isDone returns. */
    Sint32 mDone;
    /** Pictures left to show the name of the career before it is loaded. */
    Sint32 mDelay;
    /** Pictures left to show that loading failed. */
    Sint32 mMessageTime;
};

/** Tell the main program what this code module offers. */
void AutoloadCareer_InitModule(reloc_mod *pModule);

/** Run the screen for the main program, which gets its result. */
void AutoloadCareer_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Show the window by itself and return 0. */
Sint32 AutoloadCareer_Main(void);

#endif // AUTOLOAD_INC_H
