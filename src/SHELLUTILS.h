// Shell drawing services shared with gameplay and the front end.
#ifndef SHELLUTILS_INC_H
#define SHELLUTILS_INC_H

/** Draw a flat quad of colour (r, g, b) at (x, y), w wide and h high. */
void DrawColoredBox(int x, int y, int w, int h, unsigned char r,
                    unsigned char g, unsigned char b);

/** Clip the shell drawing that follows to the rectangle at (x, y), w by h. */
void SetClippingBox(int x, int y, int w, int h);

/** Rewind the shell ordering-table cursor to the back of the table. */
void ResetOT(void);

#endif // SHELLUTILS_INC_H
