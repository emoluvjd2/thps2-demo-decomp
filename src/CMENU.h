#ifndef THPS2_CMENU_H
#define THPS2_CMENU_H

#include "TYPES.h"
#include "globals.h"
#include "CCLASS.h"

/** Display and animation state for one front-end menu entry. */
struct SEntry {
    char *pString;
    Sint16 CurrentScale;
    Sint16 TargetScale;
    Sint16 HiScale;
    Sint16 LowScale;
    Uint8 Clearance;
    Uint8 Visible;
    Uint8 Enabled;
    Uint8 HiR;
    Uint8 HiG;
    Uint8 HiB;
    Uint8 LowR;
    Uint8 LowG;
    Uint8 LowB;
    Uint8 FadeUpCounter;
};

/** Front-end text menu of up to fifteen entries with an optional cursor line. */
struct CMenu : CClass {
    Uint8 mJustification;
    Uint8 mRep;
    Uint8 mLine;
    Uint8 mHasCursor;
    Uint8 mCursorLine;
    Uint8 mNumLines;
    Sint32 mX;
    Sint32 mY;
    Sint32 mLineSep;
    struct SEntry mEntry[15];

    /** All front-end menus start centered with a larger selected line. */
    CMenu(Sint32 x = 256, Sint32 y = 0, Uint8 justification = 0,
          Sint32 highScale = 335, Sint32 lowScale = 256, Sint32 lineSeparation = 22);
    /** Destroy the menu, leaving its entry text with the caller. */
    virtual ~CMenu();
    /** Center the visible entries vertically. */
    void CentreY();
    /** Select one menu line. */
    void SetLine(Uint8 line);
    /** Find an entry by its displayed text. */
    Sint32 FindEntry(const char *text);
    /** Append a visible, enabled menu entry. */
    void AddEntry(const char *text);
    /** Make the named entry visible. */
    void EntryOn(const char *text);
    /** Hide the named entry. */
    void EntryOff(const char *text);
    /** Report whether the named entry is visible. */
    Sint32 IsEntryOn(const char *text);
    /** Compare text with the selected entry. */
    Sint32 ChoiceIs(const char *text);
    /** Draw the visible entries. */
    void Display();
    /** Advance menu input and selection animation. */
    void Update();
};

#endif // THPS2_CMENU_H
