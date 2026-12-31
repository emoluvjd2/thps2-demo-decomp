#ifndef THPS2_CMENU_H
#define THPS2_CMENU_H

#include "TYPES.h"
#include "globals.h"
#include "CCLASS.h"
#include "MESS.h"

/** Display and animation state for one front-end menu entry. */
struct SEntry
{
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

/** Scale of the chosen entry and pixels between two lines, unless a menu asks for others. */
enum { MenuHiScale = 335, MenuLineSep = 22 };

/** Front-end text menu of up to fifteen entries with an optional cursor line. */
struct CMenu : CClass
{
    Uint8 mJustification;
    Uint8 mRep;
    Uint8 mLine;
    Uint8 mHasCursor;
    Uint8 mCursorLine;
    Uint8 mNumLines;
    Sint32 mX;
    Sint32 mY;
    Sint32 mLineSep;
    /** SEntry::FadeUpCounter of an entry that has its full color. */
    enum { MAXMENUENTRIES = 15, EntryBrightness = 128 };
    SEntry mEntry[MAXMENUENTRIES];

    /** All front-end menus start centered with a larger selected line. */
    CMenu(Sint32 x = 256, Sint32 y = 0, Uint8 Justification = CENTREJUSTIFY, Sint32 HiScale = MenuHiScale, Sint32 LowScale = ZOOM_FULLSIZE_SCALE, Sint32 LineSep = MenuLineSep);
    /** Destroy the menu, leaving its entry text with the caller. */
    virtual ~CMenu();
    /** Center the visible entries vertically. */
    void CentreY();
    /** Select one menu line. */
    void SetLine(Uint8 Line);
    /** Find an entry by its displayed text. */
    Sint32 FindEntry(const char *pString);
    /** Append a visible, enabled menu entry. */
    void AddEntry(const char *pString);
    /** Make the named entry visible. */
    void EntryOn(const char *pString);
    /** Hide the named entry. */
    void EntryOff(const char *pString);
    /** Return the text of the selected entry. */
    char *GetChoice() { return mEntry[mLine].pString; }
    /** Dim the named entry and keep the selection off it. */
    void Disable(const char *pString);
    /** Report whether the named entry is visible. */
    Sint32 IsEntryOn(const char *pString);
    /** Compare text with the selected entry. */
    Sint32 ChoiceIs(const char *pString);
    /** Draw the visible entries. */
    void Display();
    /** Advance menu input and selection animation. */
    void Update();
};

#endif // THPS2_CMENU_H
