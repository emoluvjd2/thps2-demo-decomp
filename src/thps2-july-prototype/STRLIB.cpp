// STRLIB.cpp -- Finding a text in another, small letters, and blanks.

#include "TYPES.h"
#include "STRLIB.h"

/**
 * Convert an upper-case ASCII letter to lower case; other characters stay as
 * they are.
 */
#define LOWER_CASE(c) (((c) >= 'A' && (c) <= 'Z') ? (c) + ('a' - 'A') : (c))

/**
 * Finds the first occurrence of a substring, ignoring the case of letters.
 *
 * @param pHay String to search.
 * @param pNeedle Substring to locate.
 * @return A pointer to the first match, or null when no match exists or the
 *         substring is empty.
 */
char *strstr(char *pHay, char *pNeedle)
{
    char First = *pNeedle++;
    if (First == '\0')
    {
        return 0;
    }
    First = LOWER_CASE(First);

    while (true)
    {
        char hayCharacter = *pHay++;
        hayCharacter = LOWER_CASE(hayCharacter);
        if (hayCharacter != First)
        {
            if (hayCharacter == '\0')
            {
                return 0;
            }
            continue;
        }

        char *pH = pHay;
        char *pN = pNeedle;
        while (true)
        {
            char needleCharacter = *pN++;
            if (needleCharacter == '\0')
            {
                return pHay - 1;
            }
            char nextCharacter = *pH++;
            if (LOWER_CASE(needleCharacter) != LOWER_CASE(nextCharacter))
            {
                break;
            }
        }
    }
}

/**
 * Converts an ASCII string to lower case in place.
 *
 * @param p Null-terminated string to modify.
 */
void LowerCase(char *p)
{
    while (*p != '\0')
    {
        char letter = *p;
        if (letter >= 'A' && letter <= 'Z')
        {
            letter += 'a' - 'A';
        }
        *p++ = letter;
    }
}

/**
 * Reports whether the current character is horizontal whitespace.
 *
 * @param p Character position to inspect.
 * @return One for a space or tab; otherwise zero.
 */
Sint32 WhiteSpace(char *p)
{
    if (*p == ' ' || *p == '\t')
    {
        return 1;
    }
    return 0;
}
