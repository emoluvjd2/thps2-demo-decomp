// The screen where the player builds or changes a skater.
#ifndef CHARACTEREDITOR_INC_H
#define CHARACTEREDITOR_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "SCREENTOOLS.h"
#include "SLIGHT.h"
#include "SVIEWPORT.h"

struct AppearanceWindow;
struct BioWindow;
struct CSuper;
class CustomSkater;
struct PromptScreenElement;
struct StatsWindow;
struct TrickWindow;

/** Four windows, one after the other, next to the turning skater. */
struct CharacterEditor : ScreenElementList
{
    CharacterEditor(Sint32 window, Sint32 existing);
    ~CharacterEditor();
    /** Load the skater and place the camera. */
    void set_up_3d();
    void set_up_fonts();
    /** Go to a window. */
    void SetWindow(Sint32 window);
    void update();
    void draw(Sint32 x, Sint32 y);
    /** Handle the pad; return a WINDOW_ value. */
    Sint32 handlePress();

    /** The windows in their order. */
    enum { CREATE_EDITPERSONALINFO = 0, CREATE_EDITAPPEARANCE = 1, CREATE_EDITSTATS = 2, CREATE_EDITTRICKS = 3 };
    enum { PromptCount = 6 };

    Sprite2 *mpBackground;
    Font mTitleFont;
    Font mPromptFont;
    PromptScreenElement *mpPrompt[PromptCount];
    CustomSkater *mpCustomSkater;
    CSuper *mpSkater;
    Sint32 mAnimRegion;
    Sint32 mWindow;
    /** Only one window is shown, for a skater the player has already chosen. */
    Sint32 mExisting;
    SViewport mViewport;
    SLight mLight;
    /** Textures were still loading in this frame, and in the one before. */
    Sint32 mLoading;
    Sint32 mWasLoading;
    StatsWindow *mpStatsWindow;
    TextScreenElement *mpName;
    SpriteScreenElement *mpTitle;
    BioWindow *mpBioWindow;
    TrickWindow *mpTrickWindow;
    AppearanceWindow *mpAppearanceWindow;
    /** Weight and style that the skater and its skills were last given. */
    Sint32 mWeight;
    Sint32 mStyle;

private:
    void apply_style();
    void show_prompts(bool show);
};

/** Run the screen from a window on; return MENU_BACK when the player went back, or 0. */
Sint32 CharacterEditor_Main(Sint32 window, Sint32 existing);

#endif // CHARACTEREDITOR_INC_H
