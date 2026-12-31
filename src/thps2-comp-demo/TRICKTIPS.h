// Public interface for the career trick tips.
#ifndef TRICKTIPS_INC_H
#define TRICKTIPS_INC_H

/** Forget what was counted and shown, at the start of a level. */
void TrickTips_Init(void);
/** Watch the skater for one frame and put a tip on screen when one is due. */
void TrickTips_Update(void);
/** Draw the tip that is on screen. */
void TrickTips_Display(void);

#endif // TRICKTIPS_INC_H
