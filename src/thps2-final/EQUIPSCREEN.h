// The screen that picks a board, and what it shows.
#ifndef EQUIPSCREEN_INC_H
#define EQUIPSCREEN_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "SCENE.h"
#include "STATS.h"

class BoardStatsScreenElement;
class CashWindow;
class DeckDisplay;
class DeckNameScreenElement;
class DialogBox;
class EquipSelector;
class ModelScreenElement;
class TruckDisplay;
struct NameScreenElement;
struct PromptScreenElement;
struct ScoreScreenElement;

/** What the screen is used for. */
enum EEquipMode { MODE_DECKS, MODE_TRUCKS, NUM_MODES };

/** The whole screen. */
class EquipScreen : public ScreenElementList
{
public:
    /** Buttons explained at the bottom. */
    enum { PROMPT_SELECT, PROMPT_SPONSOR, PROMPT_TRUCKS, PROMPT_ACCEPT, PROMPT_BACK, PROMPT_DECKS, NUM_PROMPTS };

    /** Load the pictures and fonts, and put the parts of the screen together. */
    EquipScreen();
    /** Throw the background away. */
    ~EquipScreen();
    /** Handle the answer to a question and the buttons, and move the parts. */
    void update();
    /** Draw the question if there is one, the parts and the background. */
    void draw();
    /** Nothing has to be refreshed. */
    void refresh();
    /** Test whether the player has left the screen, and set the result: 1, or MENU_BACK. */
    Sint32 isDone(Sint32 *pResult);

    Sint32 mWhichSelector;
    ModelScreenElement *mModelsWindow;
    DeckNameScreenElement *mDeckName;
    CashWindow *mCashWindow;
    Sint32 mAsking;
    Sint32 mIsDone;
    /** Asks whether to buy the board, or null. */
    DialogBox *mpDialog;
    Font mFont2;
    Font mFont1;
    Sprite2 *mBackground;
    PromptScreenElement *mPromptItem[NUM_PROMPTS];
    /** Logo of each skater's sponsor, or null. */
    SpriteScreenElement *mpLogo[SkaterStatsCount];
    /** Never used. */
    Sint32 mUnused[10];
};

/** Four rows of dots for the qualities of the board, with the next ones marked. */
class BoardStatsScreenElement : public ScreenElement
{
public:
    enum { NUM_BARS = 4 };

    /** Load the pictures of the rows. */
    BoardStatsScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Throw the rows and the dots away. */
    ~BoardStatsScreenElement();
    /** Draw the rows below each other. */
    void draw(Sint32 x, Sint32 y);
    /** Show the qualities that go with the number of boards the skater has, and those of one more. */
    void update();
    /** Return a quality of a board, or of the trucks. */
    Sint32 GetBoardStat(Sint32 stat, Sint32 skater, Sint32 deck);
    /** Count the boards the skater has. */
    Sint32 CountDecks();

    LightBar *mpLightBar[NUM_BARS];
    Sprite2 *mpBarSprite;
    /** Set to -1 at the start; nothing reads them. */
    Sint32 mUnusedStat;
    Sint32 mUnusedValue;
    Sint32 mUnusedOldValue;
};

/** The skater's cash and the cost of the board. */
class CashWindow : public ScreenElementList
{
public:
    enum { LineCount = 2 };

    /** Set up the window and its two lines. */
    CashWindow(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** The list throws the lines away. */
    ~CashWindow();
    /** Show other amounts when the board or the cash has changed. */
    void update();
    /** Move the window into the screen or out of it. */
    void SetOnScreen(Sint32 onscreen);

    Font mFont;
    Font mFont2;
    Sint32 mSet;
    Sint32 mDeck;
    Sint32 mCash;
    /** Column of the window when it is shown. */
    Sint32 mOrigHomeX;
    Sint32 mOnScreen;
    TextScreenElement *mpText[LineCount];
    ScoreScreenElement *mpScore[LineCount];
    SpriteScreenElement *mpBackground;
};

/** The window with the boards or the trucks, and the arrows around it. */
class ModelScreenElement : public ScreenElement
{
public:
    enum { ArrowCount = 4 };

    /** Set up the boards, the trucks and the arrows. */
    ModelScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Throw both models and the arrows away. */
    ~ModelScreenElement();
    /** Move both models. */
    void update();
    /** Draw the blinking arrows and the models inside the window. */
    void draw(Sint32 x, Sint32 y);
    /** Pass a press on to the model in the window. */
    void handleInput(Sint32 press);
    /** Slide the boards or the trucks in, and the other out. */
    void Select(Sint32 mode);
    /** Show a board that has just been bought. */
    void UnlockDeck(Sint32 set, Sint32 deck);

    Sint32 mWhichSelector;
    EquipSelector *mpSelector[NUM_MODES];
    Sint32 mWidth;
    Sint32 mHeight;
    /** Left, right, up and down. */
    Sprite2 *mpArrow[ArrowCount];
    Sint32 mArrowTimer;
};

/** Name of the board, which slides out before another slides in. */
class DeckNameScreenElement : public ScreenElementList
{
public:
    enum EState { STATE_CHANGE, STATE_SHOWN, STATE_LEAVING = 3 };

    /** Set up the line with the name. */
    DeckNameScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** The list throws the name away. */
    ~DeckNameScreenElement();
    /** Show the name of a board, or how it can be had. */
    void update(Sint32 set, Sint32 deck);
    /** Copy the first name of a skater. */
    void CopyFirstName(Sint32 skater, char *pName);

    NameScreenElement *mpName;
    Font mFont;
    Sint32 mOriginalHomeX;
    /** Never used. */
    Sint32 mSpacing;
    /** Board on show and the skater it belongs to, and the ones to show next. */
    Sint32 mSet;
    Sint32 mDeck;
    Sint32 mTargetSet;
    Sint32 mTargetDeck;
    Sint32 mState;
    /** Never used. */
    Sint32 mCount;
};

#endif // EQUIPSCREEN_INC_H
