#ifndef CARDTITLE_H
#define CARDTITLE_H

#include "CARD.h"

/** The name editor supports full-width A through Z and the full-width space. */
enum CardSjis {
    SJIS_LETTER_LEAD = 0x82,
    SJIS_LETTER_OFFSET = 0x60 - 'A',
    SJIS_SYMBOL_LEAD = 0x81,
    SJIS_SPACE_TRAIL = 0x40,
    SJIS_LONG_VOWEL_TRAIL = 0x5B,
};

// Shift-JIS pairs for the three card browser titles.
#define SJIS_CAPITAL(c) SJIS_LETTER_LEAD, (c) + SJIS_LETTER_OFFSET
#define SJIS_BLANK      SJIS_SYMBOL_LEAD, SJIS_SPACE_TRAIL

// clang-format off
/** THPS CAREER followed by a separator and the player name. */
static const char CARD_GTITLE[] = {
    SJIS_CAPITAL('T'), SJIS_CAPITAL('H'), SJIS_CAPITAL('P'), SJIS_CAPITAL('S'),
    SJIS_BLANK,
    SJIS_CAPITAL('C'), SJIS_CAPITAL('A'), SJIS_CAPITAL('R'),
    SJIS_CAPITAL('E'), SJIS_CAPITAL('E'), SJIS_CAPITAL('R'),
    SJIS_BLANK, SJIS_SYMBOL_LEAD, SJIS_LONG_VOWEL_TRAIL, SJIS_BLANK,
    0, 0
};

/** THPS REPLAY followed by a separator and the player name. */
static const char CARD_VTITLE[] = {
    SJIS_CAPITAL('T'), SJIS_CAPITAL('H'), SJIS_CAPITAL('P'), SJIS_CAPITAL('S'),
    SJIS_BLANK,
    SJIS_CAPITAL('R'), SJIS_CAPITAL('E'), SJIS_CAPITAL('P'),
    SJIS_CAPITAL('L'), SJIS_CAPITAL('A'), SJIS_CAPITAL('Y'),
    SJIS_BLANK, SJIS_SYMBOL_LEAD, SJIS_LONG_VOWEL_TRAIL, SJIS_BLANK,
    0, 0
};

/** THPS PARK followed by a separator and the name of the park. */
static const char CARD_PTITLE[] = {
    SJIS_CAPITAL('T'), SJIS_CAPITAL('H'), SJIS_CAPITAL('P'), SJIS_CAPITAL('S'),
    SJIS_BLANK,
    SJIS_CAPITAL('P'), SJIS_CAPITAL('A'), SJIS_CAPITAL('R'), SJIS_CAPITAL('K'),
    SJIS_BLANK, SJIS_SYMBOL_LEAD, SJIS_LONG_VOWEL_TRAIL, SJIS_BLANK,
    0, 0
};
// clang-format on

#undef SJIS_BLANK
#undef SJIS_CAPITAL

// Replace the two-byte terminator of the selected title with the name of the player or the park.
enum CardTitleOffset {
    CARD_CAREER_NAME_OFFSET = sizeof(CARD_GTITLE) - CARD_TITLE_CHAR_BYTES,
    CARD_REPLAY_NAME_OFFSET = sizeof(CARD_VTITLE) - CARD_TITLE_CHAR_BYTES,
    CARD_PARK_NAME_OFFSET = sizeof(CARD_PTITLE) - CARD_TITLE_CHAR_BYTES
};

#endif // CARDTITLE_H
