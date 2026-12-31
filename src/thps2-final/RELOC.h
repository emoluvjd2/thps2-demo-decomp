// Code modules: parts of the program that are loaded when they are needed.
#ifndef RELOC_INC_H
#define RELOC_INC_H

#include "TYPES.h"

enum { RelocFunctionCount = 8 };

struct reloc_mod;

/** The start of a module's code: a function that fills in what the module offers. */
typedef void (*RelocStart)(reloc_mod *module);

/** A function of a module that the rest of the program can call: it reads its input and writes its result. */
typedef void (*RelocFunction)(const Uint32 *p_in, Uint32 *p_out);

/** A loaded module.  Its first instruction starts a function that fills this in. */
struct reloc_mod
{
    /** Called before the module is thrown away. */
    void (*pCleanup)(void);
    void *p_memory_block;
    Uint32 module_name_checksum;
    /** What the rest of the program can call, by number. */
    RelocFunction user_functions[RelocFunctionCount];
    reloc_mod *p_next;
    reloc_mod *p_prev;
};

/** Get ready to load modules. */
void Reloc_Init(void);

/** Load a module unless it is loaded already.  Its name has no extension. */
void Reloc_Load(char *pModuleName, Sint32 which_heap);

/** Throw a module away. */
void Reloc_Unload(char *pModuleName);
/** The same by the checksum of the module's name. */
void Reloc_Unload(Uint32 cs);

/** Call one of a module's functions, if the module is loaded and has it. */
void Reloc_Call(char *name, Sint32 function, const Uint32 *p_in, Uint32 *p_out);

/** Make a module's code run at the address it was loaded to. */
void Reloc_Relocate(Uint32 *table, void *code);

#endif // RELOC_INC_H
