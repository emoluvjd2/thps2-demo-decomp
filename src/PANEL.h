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

/** Font used by in-game panel messages. */
extern Sint32 GGameFont;

/** Most recent held-trick score including its multiplier. */
extern Uint32 LastHoldingScore;

/** Set when the panel has submitted a primitive for the current display. */
extern bool prim_added;

/** Draw the vertical balance meter used by the gameplay display. */
void Panel_BalanceUD(Sint32 balance, Sint32 max, Sint32 length, Sint32 x, Sint32 y,
                     Sint32 lineColor, Sint32 markerColor);

/** Add one primitive to the active panel ordering table. */
void Panel_addPrim(void *primitive);

/** Load the gameplay panel's fonts, animation and sprites. */
void Panel_Init(void);

/** Release resources owned by the gameplay panel. */
void Panel_Uninit(void);

/** Per-frame panel update hook; does nothing. */
void Panel_Update(void);

/** Draw all gameplay panel elements for the current frame. */
void Panel_Display(void);

/** Assign a skater its panel slot. */
void Panel_PlayerInit(Uint16 playerNumber, CBruce *player);

/** Notify the panel that a skater has taken off. */
void Panel_TakeOff(CBruce *player);

/** Add held-trick points to the skater's most recent queued trick. */
void Panel_HoldTrick(CBruce *player, Sint32 points);

/** Notify the panel that a skater has landed. */
void Panel_Land(CBruce *player);

/** Notify the panel that a skater has bailed. */
void Panel_Bail(CBruce *player);

/** Award one SKATE letter and report whether the word is complete. */
Sint32 Panel_Letter(Sint32 letter);

/** Award one of the current level's tapes and announce it. */
void Panel_Tape(Sint32 tape);

/** Advance the current level's panel goal counter. */
void Panel_GoalCounter(Sint32 count);

/** Build one textured panel primitive for an animation frame. */
POLY_FT4 *Panel_DrawTexturedPoly(SAnimFrame *frame);

/** Stretch one textured panel primitive to the requested screen position. */
void Panel_SetStretchedScreenCoords(
    Sint32 x, Sint32 y, POLY_FT4 *poly, SAnimFrame *frame);

/** Build one flat-shaded panel rectangle. */
POLY_F4 *Panel_DrawFlatShadedPoly(
    Sint32 x, Sint32 y, Sint32 width, Sint32 height,
    Uint8 red, Uint8 green, Uint8 blue, Sint32 sort);

#endif // THPS2_PANEL_H
