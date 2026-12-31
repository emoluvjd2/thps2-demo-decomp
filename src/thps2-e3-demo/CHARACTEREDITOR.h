// The screen where the player builds or changes a skater.
#ifndef CHARACTEREDITOR_INC_H
#define CHARACTEREDITOR_INC_H

#include "TYPES.h"
#include "CUSTOMSKATER.h"
#include "FONTTOOLS.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "SCUSTOMSKATER.h"

class DialogBox;
struct CSuper;
struct LevelUpWindow;
struct SCamera;
struct SViewport;

/** What handlePress of the editor found. */
enum EEditorResult { CREATE_WAITING = 0, CREATE_ACCEPTED = 1, CREATE_CANCELED = 2 };

/**
 * Three windows, one after the other, next to the turning skater: who he is, his looks and his skills.
 * The names of the functions that load and store the parts, and of those that draw and update one
 * window, are a best guess.
 */
struct CharacterEditor : ScreenElementList
{
    /** Start with a window; existing is set when only that one is shown. */
    CharacterEditor(Sint32 window, Sint32 existing);
    ~CharacterEditor();
    /** Take the parts from the skater that is saved. */
    void LoadParts();
    /** Save the parts that were chosen. */
    void StoreParts();
    /** Load the skater and place the camera. */
    void set_up_3d();
    void set_up_fonts();
    /** Build the menu of the present window. */
    void set_up_menu();
    /** Go to a window. */
    void SetWindow(Sint32 window);
    void update();
    void draw(Sint32 x, Sint32 y);
    /** Handle the pad; return an EEditorResult. */
    Sint32 handlePress();
    /** Draw the menu of clothes with the name of each choice. */
    void DrawAppearance();
    /** Draw the letters while a name is entered, otherwise the menu of who the skater is. */
    void DrawPersonalInfo();
    /** Draw the menu of the skills. */
    void DrawStats();
    /** Move through the menu of clothes and change the highlighted part of the skater. */
    void UpdateAppearance();
    /** Move through the menu of who the skater is, and change what is highlighted. */
    void UpdatePersonalInfo();
    /** Move through the menu of the skills. */
    void UpdateStats();
    /** Put the chosen colors on the skater. */
    void UpdateColors();
    /** Store the numbers of the chosen colors in the skater. */
    void StoreColors();
    /** Test whether the chosen head, torso or legs show a texture that not all of them have. */
    bool has_texture(Sint32 texture);
    /** Test whether the chest or the upper arms are bare. */
    bool is_skin(Sint32 texture);

    /** The windows in their order. */
    enum { CREATE_EDITPERSONALINFO = 0, CREATE_EDITAPPEARANCE = 1, CREATE_EDITSTATS = 2 };
    /** Skaters that are edited at a time. */
    enum { SkaterCount = 1 };
    enum { IconCount = 5 };

    Sprite2 *mpBackground;
    Font mTitleFont;
    /** Set, but nothing draws with it. */
    Font mFont;
    Font mPromptFont;
    Font mMenuFont;
    ScrollingMenu2 *mpMenu;
    VMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpProperties;
    TextMenuProperties *mpMenuProps;
    TextMenuProperties *mpValueProperties;
    /** Slot of the skater being edited. */
    Sint32 mSlot;
    CustomSkater mCustomSkater[SkaterCount];
    CSuper *mpSkater[SkaterCount];
    Sint32 mAnimRegion;
    Sint32 mWindow;
    /** Only one window is shown, for a skater the player has already chosen. */
    Sint32 mExisting;
    SpriteScreenElement *mpTitle;
    /** Texture set chosen for each part, by ETextureSetType. */
    Sint32 mPart[SCustomLook::PartCount];
    /** First head of the present complexion. */
    Sint32 mSkinParentID;
    /** Complexion: 0 to 2. */
    Sint32 mSkinTone;
    NameControl *mpNameControl;
    /** Pictures of the three styles and the two stances. */
    SpriteScreenElement *mpIcon[IconCount];
    Sprite2 *mpDots;
    LevelUpWindow *mpLevelUpWindow;
    DialogBox *mpDialogBox;
    TextScreenElement *mpName;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    ScreenLayoutTool *mpLayoutTool;
};

/** Run the screen from a window on; return MENU_BACK when the player went back, or 0. */
Sint32 CharacterEditor_Main(Sint32 window, Sint32 existing);

#endif // CHARACTEREDITOR_INC_H
