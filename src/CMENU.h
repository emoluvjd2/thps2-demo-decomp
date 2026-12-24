#ifndef THPS2_CMENU_H
#define THPS2_CMENU_H

#include "TYPES.h"
#include "globals.h"
#include "CCLASS.h"

/** Display and animation state for one front-end menu entry. */
struct SEntry {
    char *pString;
    s16 CurrentScale;
    s16 TargetScale;
    s16 HiScale;
    s16 LowScale;
    u8 Clearance;
    u8 Visible;
    u8 Enabled;
    u8 HiR;
    u8 HiG;
    u8 HiB;
    u8 LowR;
    u8 LowG;
    u8 LowB;
    u8 FadeUpCounter;
};

/** Front-end text menu of up to fifteen entries with an optional cursor line. */
struct CMenu : CClass {
    u8 mJustification;
    u8 mRep;
    u8 mLine;
    u8 mHasCursor;
    u8 mCursorLine;
    u8 mNumLines;
    s32 mX;
    s32 mY;
    s32 mLineSep;
    struct SEntry mEntry[15];

    /** All front-end menus start centered with a larger selected line. */
    CMenu(s32 x = 256, s32 y = 0, u8 justification = 0,
          s32 highScale = 335, s32 lowScale = 256, s32 lineSeparation = 22);
    /** Destroy the menu, leaving its entry text with the caller. */
    virtual ~CMenu();
    /** Center the visible entries vertically. */
    void CentreY();
    /** Select one menu line. */
    void SetLine(u8 line);
    /** Find an entry by its displayed text. */
    s32 FindEntry(const char *text);
    /** Append a visible, enabled menu entry. */
    void AddEntry(const char *text);
    /** Make the named entry visible. */
    void EntryOn(const char *text);
    /** Hide the named entry. */
    void EntryOff(const char *text);
    /** Report whether the named entry is visible. */
    s32 IsEntryOn(const char *text);
    /** Compare text with the selected entry. */
    s32 ChoiceIs(const char *text);
    /** Draw the visible entries. */
    void Display();
    /** Advance menu input and selection animation. */
    void Update();
};

#endif // THPS2_CMENU_H
