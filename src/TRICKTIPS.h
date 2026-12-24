// Public interface for the career trick tips.
#ifndef TRICKTIPS_INC_H
#define TRICKTIPS_INC_H

/** Initialize trick-tip state for a newly created skater. */
void TrickTips_Init(void);
/** Advance the active trick-tip monitor. */
void TrickTips_Update(void);
/** Draw the current trick-tip text. */
void TrickTips_Display(void);

#endif // TRICKTIPS_INC_H
