// The screen where a skater's boards and trucks are chosen.
#ifndef EQUIPSEL_INC_H
#define EQUIPSEL_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "SCENE.h"
#include "STATS.h"

struct SViewport;
struct Sprite2;
class DeckAllocator;
class DeckSpooler;

/** Viewport the boards are drawn in. */
extern SViewport *pViewport;

/** Skater whose board is in front, and the number of that board. */
extern Sint32 SelectedSet;
extern Sint32 SelectedDeck;

/** Directions a selector is pressed in. */
enum EEquipDirection { EQUIP_RIGHT, EQUIP_UP, EQUIP_LEFT, EQUIP_DOWN };

/** Allocate cleared memory for what has no class of its own for that. */
void *operator new(Uint32 size) throw();
/** Free such memory. */
void operator delete(void *storage) throw();

/** What the parts of the window have in common. */
class EquipSelClass
{
public:
    /** Allocate cleared memory for a part of the window. */
    static void *operator new(Uint32 size) throw() { return ::operator new(size); }
    /** Free the memory of a part of the window. */
    static void operator delete(void *storage) { ::operator delete(storage); }

    /** Whether up and down do nothing. */
    Sint32 mSingle;
    /** Never used. */
    Sint32 mUnused;
};

/** One of the two models that slide in and out of the window of the screen. */
class EquipSelector : public EquipSelClass
{
public:
    /** Where a selector is on its way through the window. */
    enum EState { ENTERING_WINDOW, INSIDE_WINDOW, LEAVING_WINDOW, OUTSIDE_WINDOW };

    EquipSelector();
    virtual ~EquipSelector();
    /** Move the model a step through the window. */
    virtual void update();
    /** Draw the model; each selector has its own. */
    virtual void draw(Sint32 x, Sint32 y) {}
    /** Handle a direction that has been pressed; each selector has its own answer. */
    virtual void handleInput(Sint32 press) {}
    /** Slide in or out. */
    void Select(bool selected);

    Sint32 mSelected;
    Sint32 mWindowState;
    /** Distance from the middle of the window, and the one it moves to. */
    Sint32 mWindowX;
    Sint32 mTargetWindowX;
};

/** Entries of the list of models of a selector. */
enum { EquipItemCount = 5 };

/** Sides of the barrel that boards are shown on. */
enum { DECKS_ON_SCREEN = 5 };

/** Boards a skater can have: a built skater also has the extra ones. */
enum { EXTENDED_DECKS_IN_BARREL = SkaterBoardCount + CustomBoardCount };

/** One side of the barrel. */
struct DeckMap
{
    Sint32 angle;
    Uint32 checksum;
};

/** The boards of one skater. */
struct DeckSet
{
    Sint32 skaterNumber;
    Sint32 numDecks;
    /** Board to go back to when the set is shown again. */
    Sint32 lastSelected;
    DeckAllocator *pAllocator[EXTENDED_DECKS_IN_BARREL];
};

/** Shows the boards on a turning barrel, with a barrel above another for each skater. */
class DeckDisplay : public EquipSelector
{
public:
    enum { MaxSets = 14 };

    DeckDisplay();
    ~DeckDisplay();
    void update();
    void draw(Sint32 x, Sint32 y);
    void handleInput(Sint32 press);
    /** Find the skaters whose boards can be shown and make their lists. */
    void SetupDeckInfo();
    /** Choose the next side of the barrel, or another barrel. */
    void RotateTargetSelection(Sint32 dir);
    /** Go a number of boards further and put the boards around it on the barrel. */
    void ChangeSelection(Sint32 dir);
    /** Show a board that has just been bought. */
    void UnlockDeck(Sint32 set, Sint32 deck);

    /** The sides of the barrel, in order. */
    static DeckMap sMap[DECKS_ON_SCREEN];

    Sint32 mNeedsInitialization;
    /** Shown over a board that is locked, one that can be bought and one that costs too much. */
    Sprite2 *mIconLocked;
    Sprite2 *mIconPurchase;
    Sprite2 *mIconCantAfford;
    /** Picture of a board that is locked or still being loaded. */
    char *mpLockedBmp;
    /** Side of the barrel that is turned to, and the one in front. */
    Sint32 mTargetSlot;
    Sint32 mDisplaySlot;
    Sint32 mTargetRot;
    Sint32 mCurrentRot;
    /** Angle between two sides. */
    Sint32 SlotDegrees;
    Sint32 mDecksRegion;
    Item mDeckItem[EquipItemCount];
    DeckSet mDeckSet[MaxSets];
    Sint32 mNumDeckSets;
    /** Barrel that is moved to, and the one in the window. */
    Sint32 mTargetSet;
    Sint32 mCurrentSet;
    Sint32 mTargetY;
    Sint32 mCurrentY;
    DeckSpooler *mpSpooler;
    Sint32 mCurrentDeck;
};

/** Shows how tight the trucks are and lets the player change it. */
class TruckDisplay : public EquipSelector
{
public:
    /** Names of the three settings. */
    enum { SettingCount = 3 };
    static char *sLabel[SettingCount];

    TruckDisplay();
    ~TruckDisplay();
    void update();
    void draw(Sint32 x, Sint32 y);
    void handleInput(Sint32 press);

    /** After a press the truck turns to the front and a tool comes down and turns. */
    enum EStep { ANIM_SPINNING, ANIM_CENTERING, ANIM_COMING_DOWN, ANIM_TURNING, ANIM_GOING_UP };

    Font mFont;
    /** Setting chosen: tight, medium or loose. */
    Sint32 mTrucks;
    /** Setting the tool has made. */
    Sint32 mLastTrucks;
    Sint32 mAnimState;
    Sint32 mToolY;
    Sint32 mRot;
    Sint32 mToolRot;
    Sint32 mTrucksRegion;
    Item mTruckItem[EquipItemCount];
};

#endif // EQUIPSEL_INC_H
