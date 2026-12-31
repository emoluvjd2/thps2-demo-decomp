// The part of the skater editor where the looks of the skater are chosen.
#ifndef APPEARANCEWINDOW_INC_H
#define APPEARANCEWINDOW_INC_H

#include "TYPES.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "SCUSTOMSKATER.h"

class ColorMenuItem;
class CustomSkater;
struct SCamera;
struct SViewport;

/** Heads, clothes, logos and colors in a menu. */
struct AppearanceWindow : ScreenElementList
{
    AppearanceWindow(CustomSkater *pSkater, Sint32 homeX, Sint32 homeY);
    ~AppearanceWindow();
    /** Handle the pad; return a WINDOW_ value. */
    Sint32 handlePress();
    /** Move through the menu and change the highlighted part of the skater. */
    void update();
    /** Place the camera for the part of the body being chosen. */
    void SetCamera(SCamera *pCamera, SViewport *pViewport);
    /** Draw the menu with the name of each choice. */
    void draw(Sint32 x, Sint32 y);
    /** Highlight the first item. */
    void ResetMenu();
    /** Put the chosen colors on the skater. */
    void UpdateColors();
    /** Store the numbers of the chosen colors in the skater. */
    void StoreColors();
    /** Turn the skater into the maker of the game that he is named after; return whether there is one. */
    bool LoadTeamSkater();
    /** Nothing calls it, and it does nothing. */
    void Unused();

    /** First head of the present complexion. */
    Sint32 mSkinParentID;
    /** Complexion: 0 to 2. */
    Sint32 mSkinTone;
    /** Texture set chosen for each part, by ETextureSetType. */
    Sint32 mPart[SCustomInfo::PartCount];
    ScrollingMenu2 *mpMenu;
    /**
     * The items of the menu: a ColumnTextMenuItem for each choice shown by its
     * name, a ColorMenuItem for each color, and the item to continue.
     */
    VMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpProperties;
    TextMenuProperties *mpValueProperties;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    CustomSkater *mpSkater;

private:
    /** Build the menu: the choices, the colors and one item to continue. */
    void set_up_menu();
    /** Test whether the chosen head, torso or legs show a texture that not all of them have. */
    bool has_texture(Sint32 texture);
    /** Test whether the chest or the upper arms are bare. */
    bool is_skin(Sint32 texture);
};

#endif // APPEARANCEWINDOW_INC_H
