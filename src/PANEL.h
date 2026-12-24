#ifndef THPS2_PANEL_H
#define THPS2_PANEL_H

#include "TYPES.h"
#include "SANIMFRAME.h"

#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

struct CBruce;

/** Nonzero when the big-score cheat multiplies trick points by ten. */
extern s32 Cheat_BigScore;

/** Font used by in-game panel messages. */
extern s32 GGameFont;

/** Most recent held-trick score including its multiplier. */
extern u32 LastHoldingScore;

/** Set when the panel has submitted a primitive for the current display. */
extern bool prim_added;

/** Draw the vertical balance meter used by the gameplay display. */
void Panel_BalanceUD(s32 balance, s32 max, s32 length, s32 x, s32 y,
                     s32 lineColor, s32 markerColor);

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
void Panel_PlayerInit(u16 playerNumber, CBruce *player);

/** Notify the panel that a skater has taken off. */
void Panel_TakeOff(CBruce *player);

/** Add held-trick points to the skater's most recent queued trick. */
void Panel_HoldTrick(CBruce *player, s32 points);

/** Notify the panel that a skater has landed. */
void Panel_Land(CBruce *player);

/** Notify the panel that a skater has bailed. */
void Panel_Bail(CBruce *player);

/** Award one SKATE letter and report whether the word is complete. */
s32 Panel_Letter(s32 letter);

/** Award one of the current level's tapes and announce it. */
void Panel_Tape(s32 tape);

/** Advance the current level's panel goal counter. */
void Panel_GoalCounter(s32 count);

/** Build one textured panel primitive for an animation frame. */
POLY_FT4 *Panel_DrawTexturedPoly(SAnimFrame *frame);

/** Stretch one textured panel primitive to the requested screen position. */
void Panel_SetStretchedScreenCoords(
    s32 x, s32 y, POLY_FT4 *poly, SAnimFrame *frame);

/** Build one flat-shaded panel rectangle. */
POLY_F4 *Panel_DrawFlatShadedPoly(
    s32 x, s32 y, s32 width, s32 height,
    u8 red, u8 green, u8 blue, s32 sort);

#endif // THPS2_PANEL_H
