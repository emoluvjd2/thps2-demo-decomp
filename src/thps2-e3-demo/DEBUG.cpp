#include "TYPES.h"
#include "DEBUG.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>

/** Registers that are kept at an exception: the 32 of the processor, then five for the state it was in. */
enum { SavedCause = 35, SavedRegisterCount = 37 };

/** Kinds of exceptions, and where the cause register has the kind. */
enum { ExceptionKindCount = 16, ExceptionKindShift = 2 };

/** Names of the registers in the order in which they are kept. */
// clang-format off
static char *RegisterNames[SavedRegisterCount] = {
    "rzero", "rat", "rv0", "rv1", "ra0", "ra1", "ra2", "ra3", "rt0", "rt1", "rt2", "rt3", "rt4", "rt5", "rt6", "rt7", "rs0", "rs1", "rs2",
    "rs3", "rs4", "rs5", "rs6", "rs7", "rt8", "rt9", "rk0", "rk1", "rgp", "rsp", "rfp", "rra", "rhi", "rlo", "rsr", "rca", "repc",
};
// clang-format on

/** What each kind of exception means. */
static char *ExceptionNames[ExceptionKindCount] = {
    "External Interrupt.",
    "TLB Modification Exception.",
    "TLB Miss (Load or Fetch).",
    "TLB Miss (Store).",
    "Address Error (Load or Fetch).",
    "Address Error (Store).",
    "Bus Error (Fetch).",
    "Bus Error (Load or Store).",
    "Syscall.",
    "BreakPoint.",
    "Reserved Instruction.",
    "Coprocessor Unusable.",
    "Arithmetic Overflow.",
    "Unknown Exception.",
    "Unknown Exception.",
    "Unknown Exception.",
};

/**
 * Take a debug message. The game does nothing with it.
 *
 * @param p Debug message text.
 * @param line Source line that produced the message.
 * @param file Source file that produced the message.
 */
void Debug_String(char *p, Sint32 line, char *file)
{
}

/**
 * Print the kind of an exception and every register. A best guess: nothing calls
 * it, and only the names and the texts are left.
 *
 * @param pRegisters  The registers as they were at the exception.
 */
void Debug_PrintException(const Uint32 *pRegisters)
{
    printf("Exception Type : %s\n", ExceptionNames[(pRegisters[SavedCause] >> ExceptionKindShift) % ExceptionKindCount]);
    for (Sint32 i = 0; i < SavedRegisterCount; i++)
    {
        printf("%s %lx\n", RegisterNames[i], pRegisters[i]);
    }
}

/**
 * Write the kind of an exception on the screen. A best guess: nothing calls it, and
 * only its text is left.
 *
 * @param pRegisters  The registers as they were at the exception.
 */
void Debug_ShowException(const Uint32 *pRegisters)
{
    static Sint32 Unused[4]; // Nothing uses these. That they belong here is a best guess.

    FntPrint("Ex Type : %s\n", ExceptionNames[(pRegisters[SavedCause] >> ExceptionKindShift) % ExceptionKindCount]);
    FntFlush(-1);
}
