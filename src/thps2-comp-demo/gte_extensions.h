// Game-specific GTE register-transfer helpers not supplied by Psy-Q.
#ifndef THPS2_GTE_EXTENSIONS_H
#define THPS2_GTE_EXTENSIONS_H

/** Set the translation vector to zero. */
#define m3d_ZeroTransVector()        \
    __asm__ volatile("ctc2 $0, $5\n" \
                     "ctc2 $0, $6\n" \
                     "ctc2 $0, $7")

/** Load one of the short vector registers IR1 to IR3. */
#define gte_ldir1(value) __asm__ volatile("mtc2 %0, $9" : : "r"(value))
#define gte_ldir2(value) __asm__ volatile("mtc2 %0, $10" : : "r"(value))
#define gte_ldir3(value) __asm__ volatile("mtc2 %0, $11" : : "r"(value))

/** Load one of the word vector registers MAC1 to MAC3. */
#define gte_ldmac1(value) __asm__ volatile("mtc2 %0, $25" : : "r"(value))
#define gte_ldmac2(value) __asm__ volatile("mtc2 %0, $26" : : "r"(value))
#define gte_ldmac3(value) __asm__ volatile("mtc2 %0, $27" : : "r"(value))

/**
 * Store the low halves of MAC1 to MAC3 in a short vector. The SDK's gte_stsv
 * stores IR1 to IR3 instead, which are limited to 16 bits.
 */
#define gte_stmacsv(r0)               \
    __asm__ volatile("mfc2 $8, $25;"  \
                     "mfc2 $9, $26;"  \
                     "mfc2 $10, $27;" \
                     "sh $8, 0(%0);"  \
                     "sh $9, 2(%0);"  \
                     "sh $10, 4(%0)"  \
                     :                \
                     : "r"(r0)        \
                     : "$8", "$9", "$10", "memory")

/** Load MAC1 to MAC3 from a word vector. */
#define gte_ldlvnl(v)                    \
    __asm__ volatile("lwc2 $25, 0(%0)\n" \
                     "lwc2 $26, 4(%0)\n" \
                     "lwc2 $27, 8(%0)"   \
                     :                   \
                     : "r"(v))

/** Load the color register with a packed color. */
#define m3d_ldrgb(value) __asm__ volatile("mtc2 %0, $6" : : "r"(value))

/** Load two packed elements of the rotation matrix; the fifth word has one. */
#define gte_ldrot0(value) __asm__ volatile("ctc2 %0, $0" : : "r"(value))
#define gte_ldrot1(value) __asm__ volatile("ctc2 %0, $1" : : "r"(value))
#define gte_ldrot2(value) __asm__ volatile("ctc2 %0, $2" : : "r"(value))
#define gte_ldrot3(value) __asm__ volatile("ctc2 %0, $3" : : "r"(value))
#define gte_ldrot4(value) __asm__ volatile("ctc2 %0, $4" : : "r"(value))

/** Load one of the three vectors: packed X and Y, then Z. */
#define gte_ldvxy0(value) __asm__ volatile("mtc2 %0, $0" : : "r"(value))
#define gte_ldvz0(value)  __asm__ volatile("mtc2 %0, $1" : : "r"(value))
#define gte_ldvxy1(value) __asm__ volatile("mtc2 %0, $2" : : "r"(value))
#define gte_ldvz1(value)  __asm__ volatile("mtc2 %0, $3" : : "r"(value))
#define gte_ldvxy2(value) __asm__ volatile("mtc2 %0, $4" : : "r"(value))
#define gte_ldvz2(value)  __asm__ volatile("mtc2 %0, $5" : : "r"(value))

/** The word that starts at a value, or a later one: two halfwords or four bytes at once. */
#define PACKED_WORD(value, index) ((const Sint32 *)&(value))[index]

#endif // THPS2_GTE_EXTENSIONS_H
