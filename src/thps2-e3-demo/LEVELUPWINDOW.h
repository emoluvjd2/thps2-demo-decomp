// The panel that shows the skater's cash and what the next skill point costs.
#ifndef LEVELUPWINDOW_INC_H
#define LEVELUPWINDOW_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "SCHARACTERPROGRESS.h"
#include "SCREENELEMENTS.h"
#include "STATS.h"

struct ScoreScreenElement;

/** Panel with the skater's cash and the price of the next skill point. */
struct LevelUpWindow : ScreenElementList
{
    /** Build the panel: cash, the price of a point and a frame. */
    LevelUpWindow(Font *pTitleFont, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the panel with its texts. */
    ~LevelUpWindow();
    /** Show the skater's cash and the price of the next point. */
    void refresh();
    /** Give back the points bought since the window was opened, and their price. The name is a best guess. */
    void RestorePoints();
    /** Exchange the points one style of skating adds for those of the present style. */
    void ChangeStyle(Sint32 oldStyle);
    /** Test whether points were bought since the window was opened. */
    bool PointsChanged();
    /** Return the question to ask before the points are kept. */
    char *GetConfirmationMessage();

    ScoreScreenElement *mpCashItem;
    ScoreScreenElement *mpNextPointItem;
    /** Skills and cash of the skater when the window was opened. */
    Uint8 mInitialPoints[NUMSTATS];
    Sint32 mInitialCash;
    /** The question of GetConfirmationMessage. */
    char mConfirmationMsg[128];
};

#endif // LEVELUPWINDOW_INC_H
