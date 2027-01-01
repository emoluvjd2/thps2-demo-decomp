// TRICKWINDOW.cpp -- The window where tricks are bought and put on button
// combinations. Both the trick screen and the skater editor show it.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <STRINGS.H>
#include "TRICKWINDOW.h"
#include "CAREER.h"
#include "IMAGE.h"
#include "DBAPI.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "PAD.h"
#include "PLAYERS.h"
#include "SFX.h"
#include "STATS.h"
#include "SCREENELEMENTS.h"

/** Items of the first menu. */
enum ETrickSet {
    EDIT_TITLE = 4,
    EDIT_FLIPTRICKS = 5,
    EDIT_GRABTRICKS = 6,
    /** No menu has this item, so grinds that are not specials cannot be changed. */
    EDIT_GRINDTRICKS = 7,
    EDIT_LIPTRICKS = 8,
    EDIT_SPECIALS = 9,
    EDIT_DONE = 10
};

/** Identifier of the last item of the other menus, which goes back. */
static const Sint32 DoneItem = -1;

/** Tricks for the air, on the square and circle buttons. */
static const Sint32 AirTricks = FLAG_GRAB | FLAG_FLIP;

/** Where the trick names begin in the menu of combinations, and the prices in the menu of tricks. */
static const Sint32 TrickColumnX = 152;
static const Sint32 PriceColumnX = 160;

/** Frames of one blink of the number of specials, and those that remain when it is shown again. */
static const Sint32 BlinkFrames = 20;
static const Sint32 ShownBlinkFrames = 10;

/**
 * Write a combination in the letters that the symbol font shows as arrows and
 * buttons.
 */
static void GetComboText(SPlayerTrick *pCombo, char *pText)
{
    for (Sint32 i = 0; i < pCombo->NumPresses; i++)
    {
        switch (pCombo->Press[i])
        {
        case PAD_U: *pText++ = 'G'; break;
        case PAD_UR: *pText++ = 'I'; break;
        case PAD_R: *pText++ = 'F'; break;
        case PAD_DR: *pText++ = 'L'; break;
        case PAD_D: *pText++ = 'H'; break;
        case PAD_DL: *pText++ = 'K'; break;
        case PAD_L: *pText++ = 'E'; break;
        case PAD_UL: *pText++ = 'J'; break;
        case PAD_KICK: *pText++ = 'D'; break;
        case PAD_GRAB: *pText++ = 'B'; break;
        case PAD_GRIND: *pText++ = 'A'; break;
        case PAD_JUMP: *pText++ = 'C'; break;
        }
    }
    *pText = 0;
}

/** Build the window with the menu of the kinds of trick. */
TrickWindow::TrickWindow(Sint32 homeX, Sint32 homeY) : ScreenElementList(homeX, homeY, StartAtHome, StartAtHome)
{
    mHeadingFont = *FontManager::GetFont("s2menu1.fnt");
    mHeadingFont.JustX = JUST_LEFT;
    mHeadingFont.JustY = JUST_BASELINE;
    mHeadingFont.setRGB(128, 128, 128);
    mHeadingFont.Shadow = false;
    mHeadingFont.SpaceX = 0;
    mHeadingFont.SpaceY = 0;
    mHeadingFont.Scale = NormalTextScale;

    mLabelFont = *FontManager::GetFont("s2menu1.fnt");
    mLabelFont.JustX = JUST_CENTER;
    mLabelFont.JustY = JUST_BASELINE;
    mLabelFont.setRGB(128, 128, 128);
    mLabelFont.Shadow = false;
    mLabelFont.SpaceX = 0;
    mLabelFont.SpaceY = 0;
    mLabelFont.Scale = NormalTextScale;

    mValueFont = *FontManager::GetFont("s2font2.fnt");
    mValueFont.JustX = JUST_RIGHT;
    mValueFont.JustY = JUST_BASELINE;
    mValueFont.setRGB(128, 128, 128);
    mValueFont.Shadow = false;
    mValueFont.SpaceX = 0;

    mPromptFont = *FontManager::GetFont("s2font2.fnt");
    mPromptFont.JustX = JUST_LEFT;
    mPromptFont.JustY = JUST_BASELINE;
    mPromptFont.setRGB(128, 128, 128);
    mPromptFont.Shadow = false;
    mPromptFont.SpaceX = 0;

    mComboFont = *FontManager::GetFont("s2symbol.fnt");
    mComboFont.JustX = JUST_CENTER;
    mComboFont.JustY = JUST_BASELINE;
    mComboFont.setRGB(128, 128, 128);
    mComboFont.Shadow = false;
    mComboFont.SpaceX = 6;
    mComboFont.FixedWidth = 1;

    mDialogFont = *FontManager::GetFont("s2font1.fnt");
    mDialogFont.JustX = JUST_CENTER;
    mDialogFont.JustY = JUST_BASELINE;
    mDialogFont.setRGB(128, 128, 128);
    mDialogFont.Shadow = false;
    mDialogFont.SpaceX = 0;
    mDialogFont.SpaceY = 0;
    mDialogFont.Scale = NormalTextScale;

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpLeftArrow->JustX = JUST_RIGHT;
    mpLeftArrow->JustY = JUST_CENTER;
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpRightArrow->JustX = JUST_LEFT;
    mpRightArrow->JustY = JUST_CENTER;
    mpRightArrow->removeFromMemory();

    mpBuyTrickWindow = new BuyTrickWindow(&mHeadingFont, &mValueFont, 301, 161, StartAtHome, StartAtHome);
    addItem(mpBuyTrickWindow);
    mpDialogBox = 0;

    mpHeading = new TextScreenElement(GameText.pPickComboToModify, &mLabelFont, 154, 58, StartAtHome, StartAtHome);
    addItem(mpHeading);
    mpCombo = new TextScreenElement(GameText.pPickComboToModify, &mComboFont, 154, 68, StartAtHome, StartAtHome);
    addItem(mpCombo);

    set_up_initial_menu();

    PromptScreenElement *pPrompt = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mPromptFont, 39, PromptY, StartAtHome, HiddenPromptY);
    addItem(pPrompt);
    pPrompt = new PromptScreenElement("s2prmpt3.bmp", GameText.pUnassignTrick, &mPromptFont, 134, PromptY, StartAtHome, HiddenPromptY);
    addItem(pPrompt);
    mpUnassignPrompt = pPrompt;
    pPrompt = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mPromptFont, 300, PromptY, StartAtHome, HiddenPromptY);
    addItem(pPrompt);
    pPrompt = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mPromptFont, 396, PromptY, StartAtHome, HiddenPromptY);
    addItem(pPrompt);

    mState = STATE_EDITTRICKSET;
}

/** Free the menus, their items and properties, the boxes and the arrows. */
TrickWindow::~TrickWindow()
{
    delete mpEditMenu;
    delete mpConfigMenu;
    delete mpBuyMenu;
    delete mpTrickSetProperties;
    delete mpTitleProperties;
    delete mpComboProperties;
    delete mpTrickProperties;
    delete mpDoneProperties;
    delete mpEmptyProperties;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        delete mpEditMenuItem[i];
        delete mpConfigMenuItem[i];
        delete mpBuyMenuItem[i];
    }
    delete mpDialogBox;
    delete mpLeftArrow;
    delete mpRightArrow;
}

/**
 * Draw the heading and the boxes that go with what is being chosen, and move
 * the prompt that empties a combination, then the elements of the window. The place of the window is
 * added twice, which does no harm because both screens put it at 0, 0.
 */
void TrickWindow::draw(Sint32 x, Sint32 y)
{
    if (mHide) return;

    mpHeading->mHide = true;
    mpCombo->mHide = true;
    mpUnassignPrompt->mHomeY = HiddenPromptY;

    switch (mState)
    {
    case STATE_CONFIGTRICKS:
        mpHeading->setString(GameText.pPickComboToModify);
        mpHeading->mHide = false;
        mpUnassignPrompt->mHomeY = PromptY;
        DrawColoredBox2(42, 62, 224, 1, 64, 64, 128);
        break;

    case STATE_BUYTRICKS:
    {
        mpHeading->setString(GameText.pSelectNewTrickFor);
        mpHeading->mHide = false;

        char combo[32];
        Sint32 slot = mpConfigMenu->getHighlighted();
        if (get_trickset_flags(mpEditMenu->getHighlighted()) & FLAG_SPECIAL)
            GetComboText(&SpecialCodes[slot], combo);
        else
            GetComboText(&ButtonCodes[slot], combo);
        mpCombo->setString(combo);
        mpCombo->mHide = false;
        DrawColoredBox2(42, 72, 224, 1, 64, 64, 128);
        break;
    }

    case STATE_CONFIRMPURCHASE: DrawTransparentBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 32, 32, 32); break;
    }

    ScreenElementList::draw(mScreenX + x, mScreenY + y);
}

/** Move the elements of the window while it is shown. */
void TrickWindow::update()
{
    if (!mHide) ScreenElementList::update();
}

/** Make the menu of the kinds of trick, and the looks of all the menus. */
void TrickWindow::set_up_initial_menu()
{
    mpEditMenu = new ScrollingMenu2(42, 77, 239, 147, JUST_CENTER, 3, 3, true);
    mpConfigMenu = 0;
    mpBuyMenu = 0;

    mpTrickSetProperties = new TextMenuProperties;
    mpTrickSetProperties->TheFont = *FontManager::GetFont("s2font1.fnt");
    mpTrickSetProperties->TheFont.JustX = JUST_LEFT;
    mpTrickSetProperties->TheFont.JustY = JUST_BASELINE;
    mpTrickSetProperties->TheFont.setRGB(128, 128, 128);
    mpTrickSetProperties->TheFont.Shadow = false;
    mpTrickSetProperties->TheFont.SpaceX = 0;
    mpTrickSetProperties->TheFont.SpaceY = 0;
    mpTrickSetProperties->TheFont.Scale = NormalTextScale;
    mpTrickSetProperties->BigScale = LargeTextScale;
    mpTrickSetProperties->NormalScale = NormalTextScale;

    mpTitleProperties = new TextMenuProperties;
    *mpTitleProperties = *mpTrickSetProperties;
    mpTitleProperties->SelectedR = TitleRed;
    mpTitleProperties->SelectedG = TitleGreen;
    mpTitleProperties->SelectedB = TitleBlue;

    mpComboProperties = new TextMenuProperties;
    mpComboProperties->TheFont = *FontManager::GetFont("s2symbol.fnt");
    mpComboProperties->TheFont.JustX = JUST_LEFT;
    mpComboProperties->TheFont.JustY = JUST_BASELINE;
    mpComboProperties->TheFont.setRGB(255, 96, 32);
    mpComboProperties->TheFont.Shadow = false;
    mpComboProperties->TheFont.SpaceX = 6;
    mpComboProperties->TheFont.SpaceY = 0;
    mpComboProperties->TheFont.Scale = NormalTextScale;
    mpComboProperties->TheFont.FixedWidth = 1;
    mpComboProperties->BigScale = LargeTextScale;
    mpComboProperties->NormalScale = NormalTextScale;

    mpTrickProperties = new TextMenuProperties;
    mpTrickProperties->TheFont = *FontManager::GetFont("s2skata2.fnt");
    mpTrickProperties->TheFont.JustX = JUST_CENTER;
    mpTrickProperties->TheFont.JustY = JUST_BASELINE;
    mpTrickProperties->TheFont.setRGB(255, 96, 32);
    mpTrickProperties->TheFont.Shadow = false;
    mpTrickProperties->TheFont.SpaceX = 0;
    mpTrickProperties->TheFont.SpaceY = 0;
    mpTrickProperties->SelectedR = 192;
    mpTrickProperties->NormalR = 128;
    mpTrickProperties->SelectedG = 192;
    mpTrickProperties->NormalG = 128;
    mpTrickProperties->SelectedB = 192;
    mpTrickProperties->NormalB = 128;
    mpTrickProperties->TheFont.Scale = NormalTextScale;
    mpTrickProperties->BigScale = LargeTextScale;
    mpTrickProperties->NormalScale = NormalTextScale;

    mpDoneProperties = new TextMenuProperties;
    *mpDoneProperties = *mpTrickProperties;
    mpDoneProperties->TheFont.JustX = JUST_CENTER;
    mpDoneProperties->SelectedR = 192;
    mpDoneProperties->NormalR = 128;
    mpDoneProperties->SelectedG = 192;
    mpDoneProperties->NormalG = 128;
    mpDoneProperties->SelectedB = 192;
    mpDoneProperties->NormalB = 128;
    mpDoneProperties->BigScale = LargeTextScale;
    mpDoneProperties->NormalScale = NormalTextScale;

    mpEmptyProperties = new TextMenuProperties;
    *mpEmptyProperties = *mpTrickProperties;
    mpEmptyProperties->SelectedR = DimGoldRed;
    mpEmptyProperties->NormalR = DimGrayLevel;
    mpEmptyProperties->SelectedG = DimGoldGreen;
    mpEmptyProperties->NormalG = DimGrayLevel;
    mpEmptyProperties->SelectedB = DimGoldBlue;
    mpEmptyProperties->NormalB = DimGrayLevel;
    mpEmptyProperties->BigScale = LargeTextScale;
    mpEmptyProperties->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        mpEditMenuItem[i] = 0;
        mpConfigMenuItem[i] = 0;
        mpBuyMenuItem[i] = 0;
    }

    mpEditMenuItem[0] = new TitleMenuItem(EDIT_TITLE, GameText.pTrickSetup, *mpTitleProperties, true);
    mpEditMenuItem[1] = new TextMenuItem(EDIT_FLIPTRICKS, GameText.pFlipTricks, *mpTrickSetProperties);
    mpEditMenuItem[2] = new TextMenuItem(EDIT_GRABTRICKS, GameText.pGrabTricks, *mpTrickSetProperties);
    mpEditMenuItem[3] = new TextMenuItem(EDIT_LIPTRICKS, GameText.pLipTricks, *mpTrickSetProperties);
    mpEditMenuItem[4] = new TextMenuItem(EDIT_SPECIALS, GameText.pSpecials, *mpTrickSetProperties);
    mpEditMenuItem[5] = new TextMenuItem(EDIT_DONE, GameText.pContinue, *mpTrickSetProperties);
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpEditMenuItem[i]) mpEditMenu->addItem(mpEditMenuItem[i]);
    }

    mpEditMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpEditMenu->activate();
}

/**
 * Test whether a skater can be offered a trick. The tricks of the secret
 * skaters appear once those are available, and some of Spider-Man's are for
 * him alone.
 */
static bool IsTrickAvailable(Sint32 skater, Sint16 flags)
{
    if ((flags & (FLAG_SPIDERMAN | FLAG_ONE_SKATER)) == (FLAG_SPIDERMAN | FLAG_ONE_SKATER) && !(Stats[skater].Flags & SKATER_BLOODLESS)) return false;

    Sint32 spiderMan = NoSkater;
    Sint32 carrera = NoSkater;
    Sint32 officerDick = NoSkater;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (Stats[i].Flags & SKATER_BLOODLESS) spiderMan = i;
        if (Stats[i].Flags & SKATER_PRIVATE_CARRERA) carrera = i;
        if (Stats[i].Flags & SKATER_OFFICER_DICK) officerDick = i;
    }

    if (spiderMan != NoSkater && (flags & FLAG_SPIDERMAN) && !Stats[spiderMan].Available) return false;
    if (carrera != NoSkater && (flags & FLAG_CARRERA) && !Stats[carrera].Available) return false;
    if (officerDick != NoSkater && (flags & FLAG_OFFICERDICK) && !Stats[officerDick].Available) return false;
    return true;
}

/**
 * Make the menu of combinations for the kind of trick that was chosen, and the
 * menu of the tricks that fit, with their prices. For the air the kind that was
 * chosen comes before the other. Tricks that cost too much cannot be selected until
 * set_buy_menu decides again.
 */
void TrickWindow::set_menu()
{
    delete mpBuyMenu;
    delete mpConfigMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpBuyMenuItem[i])
        {
            delete mpBuyMenuItem[i];
            mpBuyMenuItem[i] = 0;
        }
        if (mpConfigMenuItem[i])
        {
            delete mpConfigMenuItem[i];
            mpConfigMenuItem[i] = 0;
        }
    }

    mpConfigMenu = new ScrollingMenu2(42, 67, 224, 125, JUST_LEFT, 3, 6, true);
    mpConfigMenu->DrawLines = true;
    Sint32 kind = get_trickset_flags(mpEditMenu->getHighlighted());
    if (kind & FLAG_SPECIAL)
        set_specials_menu();
    else
        set_tricks_menu();

    mpBuyMenu = new ScrollingMenu2(42, 77, 224, 115, JUST_LEFT, 3, 6, true);
    mpBuyMenu->DrawLines = true;

    char text[32];
    Sint32 count = 0;
    Sint32 trickCount = mTrickDatabase.GetTrickCount();
    for (Sint32 i = 0; i < trickCount; i++)
    {
        Sint32 fits = false;
        SGenericTrick *pTrick = mTrickDatabase.GetTrick(i);
        if (!IsTrickAvailable(FrontEnd2_SkaterManager.GetSkaterID(), pTrick->Flags))
        {
            printf("%s was not available\n", pTrick->Name);
            continue;
        }

        if (kind & FLAG_SPECIAL)
            fits = pTrick->Flags & FLAG_SPECIAL;
        else if (kind & (FLAG_GRIND | FLAG_LIP))
        {
            // Best guess: grinds and lip tricks had a branch of their own, with the same test as the rest.
            fits = (pTrick->Flags & kind) && !(pTrick->Flags & FLAG_SPECIAL);
        }
        else
        {
            fits = (pTrick->Flags & kind) && !(pTrick->Flags & FLAG_SPECIAL);
        }

        if (fits)
        {
            mpBuyMenuItem[count] = new ColumnTextMenuItem(pTrick->Address, pTrick->Name, *mpTrickProperties, 2, 0, 0);
            sprintf(text, "$%d", pTrick->Cost);
            SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
            Sint32 purchased = Career_IsTrickPurchased(pProgress, mTrickDatabase.TrickIndex(pTrick->Address));
            if (purchased)
                strcpy(text, GameText.pAvailable);
            else if (pTrick->Cost == 0)
                strcpy(text, GameText.pAvailable);
            mpBuyMenuItem[count]->setText(text, 1, PriceColumnX, mpTrickProperties);
            if (!purchased && pProgress->Cash < pTrick->Cost) mpBuyMenuItem[count]->Selectable = false;
            mpBuyMenu->addItem(mpBuyMenuItem[count]);
            count++;
        }
    }

    if (kind & AirTricks)
    {
        Sint32 otherKind = FLAG_GRAB;
        if (kind & FLAG_GRAB) otherKind = FLAG_FLIP;

        Sint32 otherCount = mTrickDatabase.GetTrickCount();
        for (Sint32 i = 0; i < otherCount; i++)
        {
            SGenericTrick *pTrick = mTrickDatabase.GetTrick(i);
            if ((pTrick->Flags & otherKind) && !(pTrick->Flags & FLAG_SPECIAL))
            {
                mpBuyMenuItem[count] = new ColumnTextMenuItem(pTrick->Address, pTrick->Name, *mpTrickProperties, 2, 0, 0);
                sprintf(text, "$%d", pTrick->Cost);
                SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
                Sint32 purchased = Career_IsTrickPurchased(pProgress, mTrickDatabase.TrickIndex(pTrick->Address));
                if (purchased)
                    strcpy(text, GameText.pAvailable);
                else if (pTrick->Cost == 0)
                    strcpy(text, GameText.pAvailable);
                mpBuyMenuItem[count]->setText(text, 1, PriceColumnX, mpTrickProperties);
                if (!purchased && pProgress->Cash < pTrick->Cost) mpBuyMenuItem[count]->Selectable = false;
                mpBuyMenu->addItem(mpBuyMenuItem[count]);
                count++;
            }
        }
    }

    sprintf(text, "            %s", GameText.pDone);
    mpBuyMenuItem[count] = new ColumnTextMenuItem(DoneItem, text, *mpTrickProperties, 2, 0, 0);
    mpBuyMenu->addItem(mpBuyMenuItem[count]);
    mpBuyMenu->activate();
}

/** Go back to the first item in every menu. */
void TrickWindow::reset_menus()
{
    if (mpEditMenu) mpEditMenu->resetMenu();
    if (mpConfigMenu) mpConfigMenu->resetMenu();
    if (mpBuyMenu) mpBuyMenu->resetMenu();
}

/** List every combination for special tricks. */
void TrickWindow::set_specials_menu()
{
    char text[32];
    Sint32 i = 0;

    while (true)
    {
        SPlayerTrick *pCombo = &SpecialCodes[i];
        if (pCombo->NumPresses == 0) break;
        GetComboText(pCombo, text);
        mpConfigMenuItem[i] = new ColumnTextMenuItem(i, text, *mpComboProperties, 2, 0, 0);
        mpConfigMenu->addItem(mpConfigMenuItem[i]);
        i++;
    }

    sprintf(text, "            %s", GameText.pDone);
    mpConfigMenuItem[i] = new TextMenuItem(DoneItem, text, *mpDoneProperties);
    mpConfigMenu->addItem(mpConfigMenuItem[i]);
    mpConfigMenu->activate();
}

/** List the ordinary combinations that go with the chosen kind of trick. */
void TrickWindow::set_tricks_menu()
{
    char text[32];
    Sint32 count = 0;
    Sint32 kind = get_trickset_flags(mpEditMenu->getHighlighted());

    for (Sint32 i = 0; i < TrickDatabase::NormalComboCount; i++)
    {
        if (ButtonCodes[i].NumPresses == 0) break;

        bool fits = false;
        Sint32 button = ButtonCodes[i].Press[ButtonCodes[i].NumPresses - 1];
        if (kind & FLAG_FLIP)
            fits = button == PAD_KICK && (ButtonCodes[i].Flags & AirTricks);
        else if (kind & FLAG_GRAB)
            fits = button == PAD_GRAB && (ButtonCodes[i].Flags & AirTricks);
        else if (kind & FLAG_LIP)
            fits = button == PAD_GRIND && (ButtonCodes[i].Flags & FLAG_LIP);
        else if (kind & FLAG_GRIND)
            fits = button == PAD_GRIND && (ButtonCodes[i].Flags & FLAG_GRIND);

        if (fits)
        {
            GetComboText(&ButtonCodes[i], text);
            mpConfigMenuItem[count] = new ColumnTextMenuItem(i, text, *mpComboProperties, 2, 0, 0);
            mpConfigMenu->addItem(mpConfigMenuItem[count]);
            count++;
        }
    }

    sprintf(text, "            %s", GameText.pDone);
    mpConfigMenuItem[count] = new TextMenuItem(DoneItem, text, *mpDoneProperties);
    mpConfigMenu->addItem(mpConfigMenuItem[count]);
    mpConfigMenu->activate();
}

/**
 * Run the menu of the kinds of trick: X goes on to the combinations of a kind
 * or leaves the window, Triangle goes back.
 */
Sint32 TrickWindow::handle_trickset_press()
{
    if (Pad[GActivePad].Up.Triggered || Pad[GActivePad].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    mpEditMenu->processPress(Menu_GetPress(GActivePad));
    mpEditMenu->update();
    mpEditMenu->draw();

    if (Pad[GActivePad].X.Triggered)
    {
        Pad[GActivePad].X.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        switch (mpEditMenu->getHighlighted())
        {
        case EDIT_FLIPTRICKS:
        case EDIT_GRABTRICKS:
        case EDIT_GRINDTRICKS:
        case EDIT_LIPTRICKS:
        case EDIT_SPECIALS:
            set_menu();
            mState = STATE_CONFIGTRICKS;
            break;
        case EDIT_DONE: return RESULT_DONE;
        }
    }
    if (Pad[GActivePad].Triangle.Triggered)
    {
        Pad[GActivePad].Triangle.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        return RESULT_BACK;
    }
    return RESULT_NONE;
}

/**
 * For a special combination, let the menu of tricks offer only those that fit it:
 * grinds need the triangle button, the other specials must not have it. What
 * the skater can neither do nor pay for stays closed. For the other combinations
 * every trick can be selected, also one that costs too much.
 */
void TrickWindow::set_buy_menu()
{
    if (get_trickset_flags(mpEditMenu->getHighlighted()) & FLAG_SPECIAL)
    {
        bool hasTriangle = false;
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpConfigMenuItem[i])
            {
                Sint32 slot = mpConfigMenu->getHighlighted();
                if (slot == mpConfigMenuItem[i]->ID)
                {
                    SPlayerTrick *pCombo = &SpecialCodes[slot];
                    hasTriangle = pCombo->Press[pCombo->NumPresses - 1] == PAD_GRIND;
                }
            }
        }

        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpBuyMenuItem[i] && mpBuyMenuItem[i]->ID != DoneItem)
            {
                SGenericTrick *pTrick = mTrickDatabase.FindTrick(mpBuyMenuItem[i]->ID);
                bool needsTriangle = (pTrick->Flags & FLAG_GRIND) != 0;
                SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
                if (!Career_IsTrickPurchased(pProgress, mTrickDatabase.TrickIndex(pTrick->Address)) && pProgress->Cash < pTrick->Cost)
                    mpBuyMenuItem[i]->Selectable = false;
                else if (hasTriangle == needsTriangle || mpBuyMenuItem[i]->ID == DoneItem)
                    mpBuyMenuItem[i]->Selectable = true;
                else
                    mpBuyMenuItem[i]->Selectable = false;
            }
        }
    }
    else
    {
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpBuyMenuItem[i]) mpBuyMenuItem[i]->Selectable = true;
        }
    }
    mpBuyMenu->resetMenu();
}

/**
 * Run the menu of combinations, with the trick on each of them: X goes on to
 * the tricks, Square empties the combination and Triangle goes back. L1 prints what
 * is highlighted in both menus.
 */
Sint32 TrickWindow::handle_configtricks_press()
{
    if (Pad[GActivePad].Up.Triggered || Pad[GActivePad].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    Sint32 kind = get_trickset_flags(mpEditMenu->getHighlighted());
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpConfigMenuItem[i] && mpConfigMenuItem[i]->ID != DoneItem)
        {
            Sint32 slot = mpConfigMenuItem[i]->ID;
            if (kind & FLAG_SPECIAL)
            {
                STrickConfig *pConfig = &Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Tricks;
                ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(GameText.pEmpty, 1, TrickColumnX, mpEmptyProperties);
                for (Sint32 j = 0; j < NUMSPECIALS; j++)
                {
                    if (i == pConfig->SpecialKeyCombo[j] && pConfig->SpecialTricks[j] != NO_TRICK)
                    {
                        SGenericTrick *pTrick = mTrickDatabase.GetTrick(pConfig->SpecialTricks[j]);
                        ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(pTrick->Name, 1, TrickColumnX, mpTrickProperties);
                    }
                }
            }
            else
            {
                STrickConfig *pConfig = &Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Tricks;
                if (pConfig->AssignedTricks[slot] != NO_TRICK)
                {
                    SGenericTrick *pTrick = mTrickDatabase.GetTrick(pConfig->AssignedTricks[slot]);
                    ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(pTrick->Name, 1, TrickColumnX, mpTrickProperties);
                }
                else
                    ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(GameText.pEmpty, 1, TrickColumnX, mpEmptyProperties);
            }
        }
    }

    mpConfigMenu->processPress(Menu_GetPress(GActivePad));
    mpConfigMenu->update();
    mpConfigMenu->draw();

    if (Pad[GActivePad].LeftOne.Triggered)
    {
        Pad[GActivePad].LeftOne.Triggered = 0;
        printf("Config = %d\n", mpConfigMenu->getHighlighted());
        printf("Buy = %d\n", mpBuyMenu->getHighlighted());
    }

    if (Pad[GActivePad].X.Triggered)
    {
        Pad[GActivePad].X.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        if (mpConfigMenu->getHighlighted() == DoneItem)
            mState = STATE_EDITTRICKSET;
        else
        {
            mState = STATE_BUYTRICKS;
            set_buy_menu();
        }
    }
    if (Pad[GActivePad].Square.Triggered)
    {
        Pad[GActivePad].Square.Triggered = 0;
        if (mpConfigMenu->getHighlighted() == DoneItem)
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        else
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            handle_unassign_trick();
        }
    }
    if (Pad[GActivePad].Triangle.Triggered)
    {
        Pad[GActivePad].Triangle.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        mState = STATE_EDITTRICKSET;
    }
    return RESULT_NONE;
}

/** Return the kind of trick that an item of the first menu stands for. */
Sint32 TrickWindow::get_trickset_flags(Sint32 trickSet)
{
    Sint32 kind = 0;
    switch (trickSet)
    {
    case EDIT_FLIPTRICKS: kind = FLAG_FLIP; break;
    case EDIT_GRABTRICKS: kind = FLAG_GRAB; break;
    case EDIT_GRINDTRICKS: kind = FLAG_GRIND; break;
    case EDIT_LIPTRICKS: kind = FLAG_LIP; break;
    case EDIT_SPECIALS: kind = FLAG_SPECIAL; break;
    }
    return kind;
}

/**
 * Run the menu of tricks: X puts a trick the skater has on the combination, or
 * asks whether to buy it; Triangle goes back. L1 prints what is highlighted in both
 * menus.
 */
Sint32 TrickWindow::handle_buytricks_press()
{
    if (Pad[GActivePad].Up.Triggered || Pad[GActivePad].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    mpBuyMenu->processPress(Menu_GetPress(GActivePad));
    mpBuyMenu->update();
    mpBuyMenu->draw();

    if (Pad[GActivePad].LeftOne.Triggered)
    {
        Pad[GActivePad].LeftOne.Triggered = 0;
        printf("Config = %d\n", mpConfigMenu->getHighlighted());
        printf("Buy = %d\n", mpBuyMenu->getHighlighted());
    }

    if (Pad[GActivePad].X.Triggered)
    {
        Pad[GActivePad].X.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        if (mpBuyMenu->getHighlighted() == DoneItem)
            mState = STATE_CONFIGTRICKS;
        else
        {
            SGenericTrick *pTrick = mTrickDatabase.FindTrick(mpBuyMenu->getHighlighted());
            SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
            Sint32 trick = mTrickDatabase.TrickIndex(pTrick->Address);
            if (Career_IsTrickPurchased(pProgress, trick))
            {
                handle_assign_trick(trick);
                mState = STATE_CONFIGTRICKS;
            }
            else if (pProgress->Cash < pTrick->Cost)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return RESULT_NONE;
            }
            else
            {
                char question[64];
                sprintf(question, GameText.pSpendOnTrick, pTrick->Cost, pTrick->Name);
                mpDialogBox = new DialogBox(&mDialogFont, question, 256, 120);
                mState = STATE_CONFIRMPURCHASE;
            }
        }
    }
    if (Pad[GActivePad].Triangle.Triggered)
    {
        Pad[GActivePad].Triangle.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        mState = STATE_CONFIGTRICKS;
    }
    return RESULT_NONE;
}

/** Put a trick on the highlighted combination, with a warning when no more specials can be used. */
void TrickWindow::handle_assign_trick(Sint32 trickIndex)
{
    printf("handling assigned trick\n");
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpConfigMenuItem[i])
        {
            Sint32 slot = mpConfigMenu->getHighlighted();
            if (slot == mpConfigMenuItem[i]->ID)
            {
                if (get_trickset_flags(mpEditMenu->getHighlighted()) & FLAG_SPECIAL)
                {
                    if (!Career_AssignSpecialTrick(Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID()), slot, trickIndex))
                    {
                        SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                        mpBuyTrickWindow->showWarning();
                        printf("too many specials\n");
                    }
                    else
                        printf("added special %d\n", trickIndex);
                }
                else
                    Career_AssignTrick(Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID()), slot, trickIndex);
            }
        }
    }
}

/** Empty the highlighted combination. */
void TrickWindow::handle_unassign_trick()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpConfigMenuItem[i])
        {
            if (mpConfigMenu->getHighlighted() == mpConfigMenuItem[i]->ID)
            {
                SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
                if (get_trickset_flags(mpEditMenu->getHighlighted()) & FLAG_SPECIAL)
                    Career_AssignSpecialTrick(pProgress, mpConfigMenuItem[i]->ID, NO_TRICK);
                else
                    Career_AssignTrick(pProgress, mpConfigMenuItem[i]->ID, NO_TRICK);
            }
        }
    }
}

/**
 * Run the question whether to buy the trick. Yes buys it and puts it on the
 * combination.
 */
Sint32 TrickWindow::handle_confirmpurchase_press()
{
    if (Pad[GActivePad].Up.Triggered || Pad[GActivePad].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    Sint32 answer = mpDialogBox->processPress(Menu_GetPress(GActivePad), BothPads);
    mpDialogBox->update();
    mpDialogBox->draw();

    if (answer == DIALOG_YES)
    {
        delete mpDialogBox;
        mpDialogBox = 0;
        mState = STATE_CONFIGTRICKS;

        SGenericTrick *pTrick = mTrickDatabase.FindTrick(mpBuyMenu->getHighlighted());
        SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
        Sint32 trick = mTrickDatabase.TrickIndex(pTrick->Address);
        if (Career_PurchaseTrick(pProgress, trick, pTrick->Cost)) handle_assign_trick(trick);
        set_menu();
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
    }
    else if (answer == DIALOG_NO)
    {
        delete mpDialogBox;
        mpDialogBox = 0;
        mState = STATE_BUYTRICKS;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
    }

    if (Pad[GActivePad].Triangle.Triggered)
    {
        Pad[GActivePad].Triangle.Triggered = 0;
        delete mpDialogBox;
        mpDialogBox = 0;
        mState = STATE_BUYTRICKS;
    }
    return RESULT_NONE;
}

/**
 * Pass the pad to the step the player is at: the kind of trick, the combination,
 * the trick, or the question whether to buy it.
 */
Sint32 TrickWindow::handlePress()
{
    switch (mState)
    {
    case STATE_EDITTRICKSET: return handle_trickset_press();
    case STATE_CONFIGTRICKS: return handle_configtricks_press();
    case STATE_BUYTRICKS: return handle_buytricks_press();
    case STATE_CONFIRMPURCHASE: return handle_confirmpurchase_press();
    }
    return RESULT_NONE;
}

/** Build the lines for the cash and for the specials in use, and their frame. */
BuyTrickWindow::BuyTrickWindow(Font *pLabelFont, Font *pValueFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    enum { ElementCount = 5 };
    ScreenElement *pElement[ElementCount];
    for (Sint32 i = 0; i < ElementCount; i++)
        pElement[i] = 0;

    mpCashItem = 0;
    pElement[0] = new TextScreenElement(GameText.pCashTotal, pLabelFont, 13, 23, StartAtHome, StartAtHome);
    ScoreScreenElement *pCash = new ScoreScreenElement(0, pValueFont, 182, 23);
    pElement[1] = pCash;
    mpCashItem = pCash;
    TextScreenElement *pSpecialsLabel = new TextScreenElement(GameText.pSpecialsUsed, pLabelFont, 13, 35, StartAtHome, StartAtHome);
    pElement[2] = pSpecialsLabel;
    mpSpecialsLabel = pSpecialsLabel;
    TextScreenElement *pSpecials = new TextScreenElement(GameText.pNOfN, pValueFont, 182, 35, StartAtHome, StartAtHome);
    pElement[3] = pSpecials;
    mpSpecials = pSpecials;
    pElement[4] = new SpriteScreenElement("s2win6.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    for (Sint32 i = 0; i < ElementCount; i++)
    {
        if (pElement[i] != 0) addItem(pElement[i]);
    }
    mBlinksLeft = 0;
    mBlinkTime = 0;
}

/** The list deletes the lines. */
BuyTrickWindow::~BuyTrickWindow()
{
}

/** Keep the cash and the number of specials up to date, and blink the specials after a warning. */
void BuyTrickWindow::update()
{
    if (mpCashItem) mpCashItem->setValue(Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Cash);
    if (mpSpecials)
    {
        mpSpecialsLabel->mHide = mpSpecials->mHide = mBlinkTime > ShownBlinkFrames;
        if (--mBlinkTime < 0)
        {
            if (mBlinksLeft > 0)
            {
                mBlinksLeft--;
                mBlinkTime = BlinkFrames;
            }
            else
                mBlinkTime = 0;
        }

        STrickConfig *pConfig = &Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Tricks;
        Sint32 used = 0;
        for (Sint32 i = 0; i < NUMSPECIALS; i++)
        {
            if (pConfig->SpecialTricks[i] != NO_TRICK) used++;
        }
        char text[32];
        sprintf(text, GameText.pNOfN, used, NUMSPECIALS);
        mpSpecials->setString(text);
    }
    ScreenElementList::update();
}

/** Start to blink the number of specials. */
void BuyTrickWindow::showWarning()
{
    mBlinksLeft = 2;
    mBlinkTime = BlinkFrames;
}
