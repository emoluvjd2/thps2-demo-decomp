// CREEDITMODULE.cpp -- Entry points of the code module of the skater editor.

#include "TYPES.h"
#include "FRONTEND2STATE.h"
#include "RELOC.h"
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "COLORMENUITEM.h"
#include "STATSWINDOW.h"
#include "SCREENELEMENTS.h"
#include "TRICKWINDOW.h"
#include "BIOWINDOW.h"
#include "APPEARANCEWINDOW.h"
#include "CHARACTEREDITOR.h"
#include "FRONTTOOLS.h"

static void CharacterEditor_Cleanup(void);
static void CharacterEditor_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Tell the program what it can call in this module. */
void CreEdit_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = CharacterEditor_Cleanup;
    pModule->user_functions[0] = CharacterEditor_DoMainMenu;
}

/** Nothing is left to do when the module is thrown away. */
static void CharacterEditor_Cleanup(void)
{
}

/** Run the skater editor from the given window on, and hand back its result. */
static void CharacterEditor_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = CharacterEditor_Main(*p_in, GEditExistingSkater);
}

// The rest of the module.
#include "CHARACTEREDITOR.cpp"
#include "STATSWINDOW.cpp"
#include "BIOWINDOW.cpp"
#include "TRICKWINDOW.cpp"
#include "APPEARANCEWINDOW.cpp"
#include "FRONTTOOLS.cpp"
