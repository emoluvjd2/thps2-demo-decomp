// RELOC.cpp -- Code modules: parts of the program that are loaded when they are needed.

#include "TYPES.h"
#include "RELOC.h"
#include "FILEIO.h"
#include "MEM.h"

/** What an entry of a relocation table changes, in the low two bits of its offset. */
enum ERelocType {
    RELOC_WORD = 0,
    /** The upper half of an address.  The whole address follows in the table. */
    RELOC_HIGH = 1,
    RELOC_LOW = 2,
    RELOC_JUMP = 3,
    /** The bits of an entry that hold its kind. */
    RELOC_KIND_MASK = 3
};

/** The bits of a jump instruction that hold the number of the word it jumps to. */
static const Uint32 JumpTargetMask = 0x03FFFFFF;

/** Marks the end of a relocation table. */
static const Uint32 RelocEnd = 0xFFFFFFFF;

/** The modules that are loaded. */
static reloc_mod *pModules = 0;

/** Nothing uses this one. */
static Sint32 UnusedModuleCount = 0;

/**
 * Return the checksum of a module's name, by which the module is known. Only the
 * lowest bit of each character counts, because the character is never shifted.
 */
static Uint32 Checksum(char *name)
{
    Uint32 sum = NameChecksumStart;
    while (1)
    {
        Uint8 c = *name++;
        if (!c) break;
        c ^= sum;
        for (Sint32 i = 0; i < 8; i++)
        {
            sum = (sum << 1) | (sum >> 31);
            if (c & 1) sum ^= NameChecksumPolynomial;
        }
    }
    return sum;
}

/** Cleanup of a module that has none of its own. */
static void NoCleanup(void)
{
}

/** Get ready to load modules. There is nothing to do for that. */
void Reloc_Init(void)
{
}

/**
 * Load a module unless it is loaded already: its code from NAME.bin and its
 * relocation table from NAME.rel. Then run its first instruction, which starts
 * the function that fills in what the module offers.
 *
 * @param pModuleName  Name of the module, without an extension.
 * @param which_heap  Heap the two files are loaded to, SMALLHEAP or BIGHEAP.
 */
void Reloc_Load(char *pModuleName, Sint32 which_heap)
{
    char fileName[32];
    Uint32 checksum = Checksum(pModuleName);
    reloc_mod *module;

    for (module = pModules; module != 0; module = module->p_next)
        if (checksum == module->module_name_checksum) return;

    module = (reloc_mod *)Mem_New(sizeof(reloc_mod), SMALLHEAP, 1);
    module->p_prev = 0;
    module->p_next = pModules;
    if (pModules != 0) pModules->p_prev = module;
    pModules = module;
    module->module_name_checksum = checksum;
    module->pCleanup = NoCleanup;

    char *dest = fileName;
    char *source = pModuleName;
    while (*source != 0)
        *dest++ = *source++;
    *dest++ = '.';
    *dest++ = 'b';
    *dest++ = 'i';
    *dest++ = 'n';
    *dest = 0;
    module->p_memory_block = FileIO_OpenLoad(fileName, which_heap);
    dest -= 3;
    *dest++ = 'r';
    *dest++ = 'e';
    *dest++ = 'l';
    *dest = 0;
    Uint32 *table = (Uint32 *)FileIO_OpenLoad(fileName, which_heap);
    Reloc_Relocate(table, module->p_memory_block);
    Mem_Delete(table);
    ((RelocStart)module->p_memory_block)(module);
}

/** Throw a module away by its name. */
void Reloc_Unload(char *pModuleName)
{
    Reloc_Unload(Checksum(pModuleName));
}

/** Let a module clean up, then free its code and forget it. */
void Reloc_Unload(Uint32 cs)
{
    for (reloc_mod *module = pModules; module != 0; module = module->p_next)
    {
        if (cs == module->module_name_checksum)
        {
            if (module->pCleanup != 0) module->pCleanup();
            Mem_Delete(module->p_memory_block);
            if (module->p_prev != 0) module->p_prev->p_next = module->p_next;
            if (module->p_next != 0) module->p_next->p_prev = module->p_prev;
            if (pModules == module) pModules = module->p_next;
            Mem_Delete(module);
            return;
        }
    }
}

/** Call one of a module's functions, if the module is loaded and has it. */
void Reloc_Call(char *name, Sint32 function, const Uint32 *p_in, Uint32 *p_out)
{
    Uint32 checksum = Checksum(name);
    for (reloc_mod *module = pModules; module != 0; module = module->p_next)
    {
        if (checksum == module->module_name_checksum && module->user_functions[function] != 0)
        {
            module->user_functions[function](p_in, p_out);
            return;
        }
    }
}

/**
 * Make a module's code run at the address it was loaded to.
 *
 * @param table  Places in the code that hold an address, each with its kind.
 * @param code  The code, linked as if it started at address zero.
 */
void Reloc_Relocate(Uint32 *table, void *code)
{
    Uint32 base = (Uint32)code;
    while (*table != RelocEnd)
    {
        Uint32 entry = *table++;
        Uint32 *word = (Uint32 *)(base + (entry & ~RELOC_KIND_MASK));
        switch (entry & RELOC_KIND_MASK)
        {
        case RELOC_WORD: *word += base; break;
        case RELOC_HIGH: *word = (*word & 0xFFFF0000) | (((*table++ + base + 0x8000) >> 16) & 0xFFFF); break;
        case RELOC_LOW: *word = (*word & 0xFFFF0000) | ((*word + base) & 0xFFFF); break;
        case RELOC_JUMP: *word = (*word & ~JumpTargetMask) | ((((*word & JumpTargetMask) << 2) + base >> 2) & JumpTargetMask); break;
        }
    }
}
