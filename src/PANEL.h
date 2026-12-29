#ifndef THPS2_PANEL_H
#define THPS2_PANEL_H

#include "TYPES.h"
#include "SANIMFRAME.h"

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

struct CBruce;

/** Nonzero when the big-score cheat multiplies trick points by ten. */
extern Sint32 Cheat_BigScore;

/** Font of the messages in the game. */
extern Sint32 GGameFont;

/** Last held-trick score times its multiplier. */
extern Uint32 LastHoldingScore;

/** Set once Panel_addPrim has added a primitive; nothing reads it. */
extern bool prim_added;

/** Colors of a balance meter and of the mark on it, packed as 0x00BBGGRR. */
enum { BalanceLineColor = 0x0000FF, BalanceMarkerColor = 0x00FF00 };

/** Draw the vertical balance meter used by the gameplay display. */
void Panel_BalanceUD(Sint32 Balance, Sint32 Max, Sint32 Length, Sint32 x, Sint32 y,
                     Sint32 LineColor, Sint32 MarkerColor);

/** Add one primitive to the active panel ordering table. */
void Panel_addPrim(void *prim);

/** Load the panel's fonts and sprites. */
void Panel_Init(void);

/** Release resources owned by the gameplay panel. */
void Panel_Uninit(void);

/** Called once a frame; it is empty, as the panel is updated while it is drawn. */
void Panel_Update(void);

/** Draw all gameplay panel elements for the current frame. */
void Panel_Display(void);

/** Assign a skater its panel slot. */
void Panel_PlayerInit(Uint16 PlayerNum, CBruce *pPlayer);

/** Notify the panel that a skater has taken off. */
void Panel_TakeOff(CBruce *pPlayer);

/** Add held-trick points to the skater's most recent queued trick. */
void Panel_HoldTrick(CBruce *pPlayer, Sint32 Points);

/** Notify the panel that a skater has landed. */
void Panel_Land(CBruce *pPlayer);

/** Notify the panel that a skater has bailed. */
void Panel_Bail(CBruce *pPlayer);

/** Letters of S-K-A-T-E, as Panel_Letter takes them. */
enum ESkateLetter {
    SKATE_LETTER_S,
    SKATE_LETTER_K,
    SKATE_LETTER_A,
    SKATE_LETTER_T,
    SKATE_LETTER_E
};

/** Award one SKATE letter and report whether the word is complete. */
Sint32 Panel_Letter(Sint32 Letter);

/** Award one of the current level's tapes and announce it. */
void Panel_Tape(Sint32 Tape);

/** Count one more of the level's five goals; the number is not used. */
void Panel_GoalCounter(Sint32 N);

/** Build one textured panel primitive for an animation frame. */
POLY_FT4 *Panel_DrawTexturedPoly(SAnimFrame *pFrame);

/** Stretch one textured panel primitive to the requested screen position. */
void Panel_SetStretchedScreenCoords(
    Sint32 x, Sint32 y, POLY_FT4 *pPol, SAnimFrame *pFrame);

/** Build one flat-shaded panel rectangle. */
POLY_F4 *Panel_DrawFlatShadedPoly(
    Sint32 x, Sint32 y, Sint32 w, Sint32 h,
    Uint8 r, Uint8 g, Uint8 b, Sint32 sort);

#endif // THPS2_PANEL_H
