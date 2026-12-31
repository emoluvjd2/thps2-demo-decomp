// The screen where skill points are bought for a skater.
#ifndef STATSEDITOR_INC_H
#define STATSEDITOR_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "MENU.h"
#include "SCREENTOOLS.h"

class DialogBox;
struct CSuper;
struct LevelUpWindow;

/** The skills of the current player's skater in a menu, next to the turning skater. */
struct StatsEditor : ScreenElementList
{
    StatsEditor();
    ~StatsEditor();
    void set_up_fonts();
    /** Load the skater and place the camera. */
    void set_up_3d();
    /** Build the menu: one item for each skill and one to continue. */
    void set_up_menu();
    void draw(Sint32 x, Sint32 y);
    void update();
    /** What a press did. */
    enum EResult { ResultNone = 0, ResultDone = 1, ResultBack = 2 };
    /** Handle the pad and return an EResult. */
    Sint32 handlePress();

    Sprite2 *mpBackground;
    Font mTitleFont;
    /** Set up, but nothing is drawn with it. */
    Font mFont;
    Font mPromptFont;
    Font mMenuFont;
    ScrollingMenu2 *mpMenu;
    VMenuItem *mpMenuItem[MaxMenuItems];
    /** Nothing uses this style. */
    TextMenuProperties *mpProperties;
    /** Look of the menu's items. */
    TextMenuProperties *mpMenuProps;
    /** Nothing uses this style. */
    TextMenuProperties *mpValueProperties;
    Sint32 mAnimRegion;
    Sint32 mModelRegion;
    /** Picture of the window behind the list of skills; nothing reads this. */
    SpriteScreenElement *mpTitle;
    Sprite2 *mpDots;
    LevelUpWindow *mpLevelUpWindow;
    DialogBox *mpDialogBox;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    CSuper *mpBuildSkater;
};

/** Run the screen; return MENU_BACK when the player went back, otherwise 0. */
Sint32 StatsEditor_Main(void);

#endif // STATSEDITOR_INC_H
