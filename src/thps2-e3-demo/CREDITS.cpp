// CREDITS.cpp -- Will roll the credits. So far it only shows that a code module works.

#include "TYPES.h"
#include <STDIO.H>
#include "CREDITS.h"
#include "RELOC.h"
#include "SKATERVAB.h"

static void Credits_CleanUp(void);

/** Nothing uses these two, and what they were for is not known. */
static Sint32 UnusedSettings[2] = {1, 1};

/** Tell the main program what this code module offers. */
void Credits_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = Credits_CleanUp;
    pModule->user_functions[0] = Credits_DoCredits;
}

/** Nothing has to be cleaned up when the module is removed. */
static void Credits_CleanUp(void)
{
}

/** Show that the module was loaded and can be called. */
void Credits_DoCredits(const Uint32 *p_in, Uint32 *p_out)
{
    printf("Blimey!  Relocatable module actually worked!\n");
}
