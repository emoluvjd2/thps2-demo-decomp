// STATEDITMODULE.cpp -- Entry points of the code module of the skills screen.

#include "TYPES.h"
#include "RELOC.h"
#include "M3DSCREENELEMENT.h"
#include "SCREENELEMENTS.h"
#include "MENUITEMS.h"
#include "COLORMENUITEM.h"
#include "STATSWINDOW.h"
#include "STATSEDITOR.h"
#include "FRONTTOOLS.h"

static void StatsEditor_Cleanup(void);
static void StatsEditor_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Tell the program what it can call in this module. */
void StatEdit_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = StatsEditor_Cleanup;
    pModule->user_functions[0] = StatsEditor_DoMainMenu;
}

/** Nothing is left to do when the module is thrown away. */
static void StatsEditor_Cleanup(void)
{
}

/** Run the skills screen and hand back its result. */
static void StatsEditor_DoMainMenu(const Uint32 *, Uint32 *p_out)
{
    *p_out = StatsEditor_Main();
}

// The rest of the module.
#include "STATSWINDOW.cpp"
#include "STATSEDITOR.cpp"
#include "FRONTTOOLS.cpp"
