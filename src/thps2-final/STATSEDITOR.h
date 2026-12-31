// STATSEDITOR.H -- The screen where skill points are bought for a skater.
#ifndef STATSEDITOR_INC_H
#define STATSEDITOR_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "SCREENTOOLS.h"
#include "SLIGHT.h"
#include "SVIEWPORT.h"

struct CSuper;
struct StatsWindow;

/** The skills of the current player's skater next to the turning skater. */
struct StatsEditor : ScreenElementList
{
    StatsEditor();
    ~StatsEditor();
    void set_up_fonts();
    /** Load the skater and place the camera. */
    void set_up_3d();
    void draw(Sint32 x, Sint32 y);
    void update();
    /** Handle the pad; return a WINDOW_ value. */
    Sint32 handlePress();

    Sprite2 *mpBackground;
    Font mTitleFont;
    Font mPromptFont;
    Sint32 mAnimRegion;
    Sint32 mModelRegion;
    CSuper *mpBuildSkater;
    SViewport mViewport;
    SLight mLight;
    StatsWindow *mpWindow;
};

/** Run the screen; return MENU_BACK when the player went back, otherwise 0. */
Sint32 StatsEditor_Main(void);

#endif // STATSEDITOR_INC_H
