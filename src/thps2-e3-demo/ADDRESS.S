/* ADDRESS.S -- Where the code ends, where the cleared memory starts and where the program ends. The name EndOfCode is a best guess. */

        .text
        .align  2
        .globl  EndOfCode
EndOfCode:
        jr      $31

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
