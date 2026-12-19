#ifndef THPS2_CMENU_H
#define THPS2_CMENU_H

#include "globals.h"
#include "CCLASS.h"

/** Display and animation state for one front-end menu entry. */
struct SEntry {
    char *pString;
    short CurrentScale;
    short TargetScale;
    short HiScale;
    short LowScale;
    unsigned char Clearance;
    unsigned char Visible;
    unsigned char Enabled;
    unsigned char HiR;
    unsigned char HiG;
    unsigned char HiB;
    unsigned char LowR;
    unsigned char LowG;
    unsigned char LowB;
    unsigned char FadeUpCounter;
};

/** Front-end text menu of up to fifteen entries with an optional cursor line. */
struct CMenu : CClass {
    unsigned char mJustification;
    unsigned char mRep;
    unsigned char mLine;
    unsigned char mHasCursor;
    unsigned char mCursorLine;
    unsigned char mNumLines;
    int mX;
    int mY;
    int mLineSep;
    struct SEntry mEntry[15];

    /** All front-end menus start centered with a larger selected line. */
    CMenu(int x = 256, int y = 0, unsigned char justification = 0,
          int highScale = 335, int lowScale = 256, int lineSeparation = 22);
    /** Destroy the menu, leaving its entry text with the caller. */
    virtual ~CMenu();
    /** Center the visible entries vertically. */
    void CentreY();
    /** Select one menu line. */
    void SetLine(unsigned char line);
    /** Find an entry by its displayed text. */
    int FindEntry(const char *text);
    /** Append a visible, enabled menu entry. */
    void AddEntry(const char *text);
    /** Make the named entry visible. */
    void EntryOn(const char *text);
    /** Hide the named entry. */
    void EntryOff(const char *text);
    /** Report whether the named entry is visible. */
    int IsEntryOn(const char *text);
    /** Compare text with the selected entry. */
    int ChoiceIs(const char *text);
    /** Draw the visible entries. */
    void Display();
    /** Advance menu input and selection animation. */
    void Update();
};

#endif // THPS2_CMENU_H
