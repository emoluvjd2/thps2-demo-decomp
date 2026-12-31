/* ADDRESS.S -- Where the cleared memory starts and where the program ends. */

        .rdata
        .align  2
        .globl  StartOfBSS
StartOfBSS:
        .word   _bss_obj

        .section .TheEnd
        .align  2
        .globl  TopOfCode
TopOfCode:
        .word   _TheEnd_objend
