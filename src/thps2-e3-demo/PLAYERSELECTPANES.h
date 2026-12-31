// The panes of the skater selection: biography, the skater on show, his skills, the players
// and the menu for one skater.
#ifndef PLAYERSELECTPANES_INC_H
#define PLAYERSELECTPANES_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "CUSTOMSKATER.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "MENU.h"
#include "PSXFILE.h"
#include "SCENE.h"
#include "SCREENTOOLS.h"
#include "SPOOL.h"
#include "STATS.h"

struct CSuper;
struct SkaterScreenElement;

/** Part names from the hierarchy file of one model, and how many there are. */
struct hierarchyInfo
{
    char *PSH_Hierarchy[MaxPartNames];
    Sint32 mPartCount;
};

/** Loads models and portraits of the skaters in the background and keeps them. */
class SkaterDataCache : public CClass
{
public:
    /** Start without models. */
    SkaterDataCache();
    /** Delete the models. */
    virtual ~SkaterDataCache();
    /** Replace the model of a skater. */
    void SetSkaterData(Sint32 skaterNum, Uint32 *skaterData);
    /** Test whether a skater can be shown. */
    bool IsSkaterLoaded(Sint32 skaterNum);
    /** Put the model of a skater in a region. */
    void SetPSXRegion(Sint32 regionNum, Sint32 skaterNum);
    /** Find the animated part that each part of a skater's model belongs to. */
    void CalculateAnimOrder(Sint32 skaterNum, char **ppAnimHierarchy, Sint32 animPartCount, char **ppModelHierarchy, Sint32 modelPartCount);
    /** Give a body the part order of a skater. */
    void PatchAnimOrder(CSuper *pSuper, Sint32 skater);
    /** Forget the files on their way. */
    void Reset();
    /** Go on loading, starting with the skater on show. */
    void Update(Sint32 skaterNum);
    /** Test whether files are on their way. */
    bool still_spooling();
    /** Set the element to refresh when a file has arrived. */
    void SetScreenElement(SkaterScreenElement *pScreen);
    /** Give the skater on show the other costume and load its model. */
    void UpdateCostume();

    /** Take in the files that have arrived. */
    void continue_spooling();
    /** Send for the files of the nearest skater that is not loaded. */
    void calculate_next_spool_item(Sint32 skaterNum);

    /** Models in memory, or null. */
    Uint32 *mpModelFile[SkaterStatsCount];
    /** Never used. */
    Sint32 mUnusedModel;
    /** Animated part that each part of a skater's model belongs to. */
    Sint32 mAnimOrder[CREATE_PARTS][SkaterStatsCount];
    /** Stands for no request. */
    enum { NotRequested = -1 };
    /** Requests for the model, its part names and the portrait on their way. */
    Sint32 mPSXSpoolID;
    Sint32 mPSHSpoolID;
    Sint32 mBMPSpoolID;
    /** Skater whose files are on their way. */
    Sint32 mSkaterNum;
    /** Whether all files of a skater have arrived. */
    Sint32 mSkaterLoaded[SkaterStatsCount];
    /** Whether the portrait has arrived, or there is none. */
    Sint32 mBMPLoaded[SkaterStatsCount];
    /** Whether each skater wears the second costume. */
    Sint32 mAlternateCostume[SkaterStatsCount];
    /** Element to refresh when a file has arrived. */
    SkaterScreenElement *mpElement;
};

/** Biography of the skater, with a scroll bar. */
struct BioScreenElement : ScreenElementList
{
    /** Build the scroll bar, and the window. */
    BioScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the lines of the biography. */
    ~BioScreenElement();
    /** Draw the lines inside the window, then the window and its scroll bar. */
    void draw(Sint32 x, Sint32 y);
    /** Scroll, and write the biography again when the skater has changed. */
    void update();
    /** Move the biography up a pixel until its last line is in the window. */
    void HandleDown();
    /** Move the biography down a pixel until it starts at the top. */
    void HandleUp();

    /** Most lines of a biography. */
    enum { BIO_MAX_TEXT = 16 };
    /** Window that the text moves in, and how the scroll bar moves beside it. */
    enum { BIO_TEXT_OFFSET_Y = 20, BIO_LINE_SIZE = 10, BIO_LAST_LINE_Y = 72, BIO_WINDOW_HEIGHT = 67, BIO_SCROLLWIDGET_OFFSET_Y = 16, BIO_SCROLLBAR_TRAVEL = 49 };

    /** Height that does not fit. */
    Sint32 mSize;
    /** Lines of the biography. */
    ScreenElement *mpBioText[BIO_MAX_TEXT];
    /** Number of lines. */
    Sint32 mBioTextCount;
    /** Font of the biography. */
    Font *mpFont;
    /** Skater whose biography is shown. */
    Sint32 mSkater;
};

/** The skater on show, between two arrows, with icons and portrait. */
struct SkaterScreenElement : ScreenElementList
{
    /** Build the skater on show, in its window or larger without one. */
    SkaterScreenElement(Sint32 fullWindow, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the skaters, their pictures and the regions they are in. */
    ~SkaterScreenElement();
    /** Hide or show the arrows beside the skater. */
    void HideArrows(Sint32 hide);
    /** Turn the skater. */
    void RotateSkater(Sint32 angle);
    /** Build the loading text and the icons. */
    void LoadAllIcons();
    /** Draw the skater, or the memory card, and the portrait. */
    void draw(Sint32 x, Sint32 y);
    /** Go on loading textures and models. */
    void UpdateSpoolItems();
    /** Put the chosen skater on show. */
    void refresh();
    /** Blink the arrows, show the icons and run the animation. */
    void update();
    /** Build the body that shows every skater. */
    void LoadAllSkaters();
    /** Give the skater the other costume. */
    void AlternateCostume();
    /** Test whether the entry that loads a skater is on show. */
    bool LoadIsSelected();
    /** Turn of the skater in each frame while a button is held. */
    enum { TurnStep = 30 };
    /** Turn of the memory card in each frame. */
    enum { CardTurnStep = 60 };
    /** Whether the skater on show wears the second costume. */
    bool SecondCostume();
    /** Put the model of the chosen skater in the region of the one on show. */
    void ShowSkater();

    /** What a built skater's entry shows: the skater, or the memory card to load one from. */
    enum { SELECTED_SKATER = 0, SELECTED_CARD = 1 };
    /** Frames of a blink of the arrows, and those in which they show. */
    enum { ARROW_FLASH_TIME = 40, ARROW_ON_TIME = 20 };

    /** Entries of mpIcon. */
    enum { ICON_CUSTOM = 0, ICON_PRO = 1, ICON_STREET = 2, ICON_VERT = 3, ICON_ALLAROUND = 4, ICON_REGULAR = 5, ICON_GOOFY = 6, ICON_LOADING = 7, NUM_ICONS = 8 };

    /** Body that shows every skater. */
    CSuper *mpFrontEndSkater;
    /** What the entry of the built skater shows. */
    Sint32 mSelected;
    /** Whether the arrows are hidden. */
    Sint32 mAlwaysHideArrows;
    /** Frames since the arrows began to blink. */
    Sint32 mFlash;
    /** The icons, and the text shown while the skater loads. */
    ScreenElement *mpIcon[NUM_ICONS];
    /** Font of the loading text. */
    Font *mpFont;
    /** Whether the skater is shown larger, without the window. */
    Sint32 mFullWindow;
    /** Frame around the skater. */
    ScreenElement *mpSkaterWindow;
    /** Models in memory. */
    SkaterDataCache mSkaterDataCache;
    /** Picture for skaters whose portrait is not there yet. */
    Sprite2 *mpDefaultFaceSprite;
    /** Portraits in memory, or null. */
    Sprite2 *mpFaceSprite[SkaterStatsCount];
    /** Regions of the animations and of the model on show. */
    Sint32 mAnimRegion;
    Sint32 mModelRegionGeneric;
    /** Memory card shown for the entry that loads a skater, and its region. */
    Item mCardItem;
    Sint32 mCardRegion;
    /** Part names of the animations and of each model. */
    hierarchyInfo mAnimHierInfo;
    hierarchyInfo mModelHierInfo[SkaterStatsCount];
    /** File with the part names of the animations. */
    char *mpAnimHierData;
    /** Skaters built by the player. */
    enum { CustomSkatersShown = 1 };
    CustomSkater *mpCustomSkater[CustomSkatersShown];
    /** Whether the skaters built by the player still wait for textures. */
    Sint32 mSpoolingCustomSkater;
};

/** Skills of the skater. */
struct StatsScreenElement : ScreenElementList
{
    /** Build the pane with the picture of a row of points. */
    StatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the picture of a row of points. */
    ~StatsScreenElement();
    /** Draw a row of points for each skill. */
    void draw(Sint32 x, Sint32 y);
    /** Update the picture of a row of points. */
    void update();

    /** Picture of a point. */
    SpriteScreenElement *mpDots;
};

/** Tells which player chooses. */
struct MultiPlayerScreenElement : ScreenElementList
{
    /** Build the two lines of text. */
    MultiPlayerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** The list deletes the text. */
    ~MultiPlayerScreenElement();
    /** Write the number of the player who chooses. */
    void update();
    /** Put the text off the right edge of the screen, so that it slides in again. */
    void ResetStartingLocation();

    /** Font of the text. */
    Font *mpFont;
};

/** Menu for the skater that was chosen. */
struct MenuScreenElement : ScreenElementList
{
    /** What can be done with the skater. */
    enum EChoice { MENU_NONE = 0, MENU_CONTINUE = 1, MENU_APPEARANCE = 2, MENU_EDITSTATS = 3, MENU_EDITTRICKS = 4, MENU_SKATESHOP = 5 };

    /** Build the menu; only the career lets the skills be changed. */
    MenuScreenElement(Font *pFont, Sint32 x, Sint32 y);
    /** Delete the menu and what it shows. */
    ~MenuScreenElement();
    /** Go back to the first item. */
    void ResetChoice();
    /** Draw the menu and handle its buttons. */
    void draw(Sint32 x, Sint32 y);
    /** Name the item for the skater's looks: a style with a letter, or the appearance of a built skater. */
    void SetStyleText(Sint32 costume);
    /** Return what was chosen when the menu was last drawn. */
    Sint32 getSelection();

    /** The menu, its items and their looks. */
    ScrollingMenu2 *mpMenu;
    TextMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpProps;
    /** What was chosen, an EChoice. */
    Sint32 mSelection;
};

/** Make a model file smaller: drop all of its chunks, the animations among them, except the color table. */
void Spool_StripAnimFile(Uint32 *pPSX);

#endif // PLAYERSELECTPANES_INC_H
