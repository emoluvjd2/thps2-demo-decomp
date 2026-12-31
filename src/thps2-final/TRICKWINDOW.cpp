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
#include "FRONTTOOLS.h"

/** Items of the first menu. */
enum ETrickSet {
    EDIT_TITLE = 5,
    EDIT_FLIPTRICKS = 6,
    EDIT_GRABTRICKS = 7,
    /** No menu has this item, so grinds that are not specials cannot be changed. */
    EDIT_GRINDTRICKS = 8,
    EDIT_LIPTRICKS = 9,
    EDIT_SPECIALS = 10,
    EDIT_DONE = 11
};

/** Identifier of the last item of the other menus, which goes back. */
static const Sint32 DoneItem = -1;

/** Tricks for the air, on the square and circle buttons. */
static const Sint32 AirTricks = FLAG_GRAB | FLAG_FLIP;

/** Where the trick names begin in the menu of combinations, and the prices in the menu of tricks. */
static const Sint32 TrickColumnX = 152;
static const Sint32 PriceColumnX = 160;

/** Frames of one blink of a warning, and those that remain when it is shown again. */
static const Sint32 BlinkFrames = 20;
static const Sint32 ShownBlinkFrames = 10;

/** Frames between the repeats of a direction that is held, in the menus of combinations and tricks. */
static const Sint32 RepeatFrames = 3;

static const char AlreadyAssignedText[] = "Already assigned to";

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

/**
 * Build the window with the menu of the kinds of trick. McSqueeb, who is Tony
 * Hawk in another costume, gets his own tricks when his cheat is unlocked.
 */
TrickWindow::TrickWindow(Sint32 homeX, Sint32 homeY) : ScreenElementList(homeX, homeY, StartAtHome, StartAtHome)
{
    if (Career_CheatUnlocked(CHEAT_MCSQUEEB)) mTrickDatabase.PurchaseDefaultTricks(0, true);
    if (FrontEnd2_SkaterManager.GetSkaterID() == TonyHawk && FrontEnd2_SkaterManager.GetCostumeID() == McSqueebCostume)
        mpConfig = &GCareer.DefaultTricks;
    else
        mpConfig = &Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Tricks;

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

    mValueFont = *FontManager::GetFont("s2font3.fnt");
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

    mpBuyTrickWindow = new BuyTrickWindow(&mHeadingFont, &mValueFont, &mComboFont, 301, 161, StartAtHome, StartAtHome);
    addItem(mpBuyTrickWindow);
    mpDialogBox = 0;

    mpHeading = new TextScreenElement(GameText.pPickComboToModify, &mLabelFont, 154, 58, StartAtHome, StartAtHome);
    addItem(mpHeading);
    mpCombo = new TextScreenElement(GameText.pPickComboToModify, &mComboFont, 154, 68, StartAtHome, StartAtHome);
    addItem(mpCombo);

    set_up_initial_menu();

    mpPrompt[PROMPT_SELECT] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mPromptFont, 26, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[PROMPT_SELECT]);
    mpPrompt[PROMPT_UNASSIGN] = new PromptScreenElement("s2prmpt3.bmp", GameText.pUnassignTrick, &mPromptFont, 126, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[PROMPT_UNASSIGN]);
    mpPrompt[PROMPT_ACCEPT] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mPromptFont, 309, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[PROMPT_ACCEPT]);
    mpPrompt[PROMPT_BACK] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mPromptFont, 418, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[PROMPT_BACK]);

    mpSpecialsMaxed = new TextBox(&mDialogFont, GameText.pSpecialsMaxed, 256, 120);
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
    delete mpSpecialsMaxed;
}

/**
 * Draw the heading, the button prompts and the boxes that go with what is
 * being chosen, then the elements of the window. The place of the window is
 * added twice, which does no harm because both screens put it at 0, 0.
 */
void TrickWindow::draw(Sint32 x, Sint32 y)
{
    if (mHide) return;

    mpHeading->mHide = true;
    mpCombo->mHide = true;
    for (Sint32 i = 0; i < PROMPT_COUNT; i++)
        mpPrompt[i]->mHomeY = HiddenPromptY;

    switch (mState)
    {
    case STATE_EDITTRICKSET:
        mpPrompt[PROMPT_SELECT]->mHomeY = PromptY;
        mpPrompt[PROMPT_ACCEPT]->mHomeY = PromptY;
        mpPrompt[PROMPT_BACK]->mHomeY = PromptY;
        break;

    case STATE_CONFIGTRICKS:
        mpHeading->setString(GameText.pPickComboToModify);
        mpHeading->mHide = false;
        mpPrompt[PROMPT_SELECT]->mHomeY = PromptY;
        mpPrompt[PROMPT_UNASSIGN]->mHomeY = PromptY;
        mpPrompt[PROMPT_ACCEPT]->mHomeY = PromptY;
        mpPrompt[PROMPT_BACK]->mHomeY = PromptY;
        DrawColoredBox2(42, 62, 224, 1, 64, 64, 128);
        break;

    case STATE_BUYTRICKS:
    {
        mpHeading->setString(GameText.pSelectNewTrickFor);
        mpPrompt[PROMPT_SELECT]->mHomeY = PromptY;
        mpPrompt[PROMPT_ACCEPT]->mHomeY = PromptY;
        mpPrompt[PROMPT_BACK]->mHomeY = PromptY;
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

    case STATE_CONFIRMPURCHASE:
        mpPrompt[PROMPT_SELECT]->mHomeY = PromptY;
        mpPrompt[PROMPT_ACCEPT]->mHomeY = PromptY;
        mpPrompt[PROMPT_BACK]->mHomeY = PromptY;
        DrawTransparentBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 32, 32, 32);
        break;

    case STATE_SPECIALSMAXED:
        mpPrompt[PROMPT_ACCEPT]->mHomeY = PromptY;
        DrawTransparentBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, 32, 32, 32);
        mpSpecialsMaxed->draw();
        break;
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
    if ((flags & FLAG_MCSQUEEB) && (Stats[TonyHawk].Flags & SKATER_COSTUME3_LOCKED)) return false;
    return true;
}

/** Make the menu of combinations for the kind of trick that was chosen. */
void TrickWindow::set_menu()
{
    delete mpConfigMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpConfigMenuItem[i])
        {
            delete mpConfigMenuItem[i];
            mpConfigMenuItem[i] = 0;
        }
    }

    mpConfigMenu = new ScrollingMenu2(42, 67, 239, 125, JUST_LEFT, 3, 6, true);
    mpConfigMenu->DrawLines = true;
    if (get_trickset_flags(mpEditMenu->getHighlighted()) & FLAG_SPECIAL)
        set_specials_menu();
    else
        set_tricks_menu();
}

/**
 * Make the menu of the tricks that fit the chosen combination and that the
 * skater can have, with their prices. The cheapest come first; for the air,
 * the kind that was chosen comes before the other. The trick that is on the
 * combination starts highlighted.
 */
void TrickWindow::set_buy_menu()
{
    if (mpBuyMenu)
    {
        delete mpBuyMenu;
        mpBuyMenu = 0;
    }
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpBuyMenuItem[i])
        {
            delete mpBuyMenuItem[i];
            mpBuyMenuItem[i] = 0;
        }
    }

    mpBuyMenu = new ScrollingMenu2(42, 77, 239, 115, JUST_LEFT, 3, 6, true);
    mpBuyMenu->DrawLines = true;

    char text[32];
    Sint32 count = 0;
    Sint32 trickCount = mTrickDatabase.GetTrickCount();
    Sint32 index;
    Sint32 firstKind;
    Sint32 secondKind;
    Sint32 kind = get_trickset_flags(mpEditMenu->getHighlighted());
    Sint32 airKind = kind & AirTricks;

    for (index = 0; index < trickCount; index++)
    {
        bool fits = false;
        SGenericTrick *pTrick = mTrickDatabase.GetTrick(index);
        if (!IsTrickAvailable(FrontEnd2_SkaterManager.GetSkaterID(), pTrick->Flags)) continue;

        if (kind & FLAG_SPECIAL)
        {
            // Grinds and lip tricks go on the triangle button, the rest do not.
            bool hasTriangle = false;
            bool needsTriangle = (pTrick->Flags & (FLAG_GRIND | FLAG_LIP)) != 0;
            if (!(pTrick->Flags & FLAG_SPECIAL)) continue;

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
            fits = hasTriangle == needsTriangle;
        }
        else if (!(kind & (FLAG_GRIND | FLAG_LIP)) && airKind)
            fits = (pTrick->Flags & AirTricks) && !(pTrick->Flags & FLAG_SPECIAL);
        else if (pTrick->Flags & kind)
        {
            if (pTrick->Flags & FLAG_SPECIAL)
                fits = false;
            else
                fits = true;
        }

        if (fits)
        {
            mpBuyMenuItem[count] = new ColumnTextMenuItem(pTrick->Address, pTrick->Name, *mpTrickProperties, 2, 0, 0);
            sprintf(text, "$%d", pTrick->Cost);
            SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
            if (Career_IsTrickPurchased(pProgress, mTrickDatabase.TrickIndex(pTrick->Address)))
                strcpy(text, GameText.pAvailable);
            else if (pTrick->Cost == 0)
                strcpy(text, GameText.pAvailable);
            mpBuyMenuItem[count]->setText(text, 1, PriceColumnX, mpTrickProperties);
            count++;
        }
    }

    sort_buy_menu(count);

    if (airKind)
    {
        if (kind & FLAG_FLIP)
        {
            firstKind = FLAG_FLIP;
            secondKind = FLAG_GRAB;
        }
        else if (kind & FLAG_GRAB)
        {
            firstKind = FLAG_GRAB;
            secondKind = FLAG_FLIP;
        }
        for (Sint32 i = 0; i < count; i++)
        {
            if (mTrickDatabase.FindTrick(mpBuyMenuItem[i]->ID)->Flags & firstKind) mpBuyMenu->addItem(mpBuyMenuItem[i]);
        }
        for (Sint32 i = 0; i < count; i++)
        {
            if (mTrickDatabase.FindTrick(mpBuyMenuItem[i]->ID)->Flags & secondKind) mpBuyMenu->addItem(mpBuyMenuItem[i]);
        }
    }
    else
    {
        for (Sint32 i = 0; i < count; i++)
            mpBuyMenu->addItem(mpBuyMenuItem[i]);
    }

    for (Sint32 i = 0; i < count; i++)
    {
        // Best guess: a loop over the sorted tricks whose work was taken out.
    }

    sprintf(text, "            %s", GameText.pDone);
    mpBuyMenuItem[count] = new ColumnTextMenuItem(DoneItem, text, *mpTrickProperties, 2, 0, 0);
    mpBuyMenu->addItem(mpBuyMenuItem[count]);
    count++;
    mpBuyMenu->activate();
    mpBuyMenu->resetMenu();

    SGenericTrick *pSelected = get_selected_config_trick();
    if (pSelected)
    {
        for (Sint32 i = 0; i < count; i++)
        {
            if (mpBuyMenuItem[i]->ID == pSelected->Address)
            {
                mpBuyMenu->setHighlighted(mpBuyMenuItem[i]->ID);
                break;
            }
        }
    }
}

/** Return the trick on the highlighted combination, or 0 when it is empty. */
SGenericTrick *TrickWindow::get_selected_config_trick()
{
    Uint8 slot = mpConfigMenu->getHighlighted();
    Sint32 kind = get_trickset_flags(mpEditMenu->getHighlighted());
    SGenericTrick *pTrick = 0;
    if (kind & FLAG_SPECIAL)
    {
        for (Sint32 i = 0; i < NUMSPECIALS; i++)
        {
            if (mpConfig->SpecialKeyCombo[i] == slot && mpConfig->SpecialTricks[i] != NO_TRICK)
            {
                pTrick = mTrickDatabase.GetTrick(mpConfig->SpecialTricks[i]);
                break;
            }
        }
    }
    else
    {
        Sint32 trick = mpConfig->AssignedTricks[slot];
        if (trick != NO_TRICK) pTrick = mTrickDatabase.GetTrick(trick);
    }
    return pTrick;
}

/** Sort the first items of the list of tricks by price. */
void TrickWindow::sort_buy_menu(Sint32 count)
{
    enum { MaxSortedItems = 256 };
    Sint32 order[MaxSortedItems];
    Sint32 cost[MaxSortedItems];
    ColumnTextMenuItem *pSorted[MaxSortedItems];

    for (Sint32 i = 0; i < count; i++)
    {
        SGenericTrick *pTrick = mTrickDatabase.FindTrick(mpBuyMenuItem[i]->ID);
        Sint32 place;
        for (place = 0; place < i; place++)
        {
            if (pTrick->Cost < cost[place]) break;
        }
        for (Sint32 j = i; j >= place; j--)
        {
            order[j + 1] = order[j];
            cost[j + 1] = cost[j];
        }
        order[place] = i;
        cost[place] = pTrick->Cost;
    }

    for (Sint32 i = 0; i < count; i++)
        pSorted[i] = mpBuyMenuItem[order[i]];
    for (Sint32 i = 0; i < count; i++)
        mpBuyMenuItem[i] = pSorted[i];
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
    if (Pad[GActivePlayer].Up.Triggered || Pad[GActivePlayer].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    mpEditMenu->processPress(Menu_GetPress(GActivePlayer, false));
    mpEditMenu->update();
    mpEditMenu->draw();

    if (Pad[GActivePlayer].X.Triggered)
    {
        Pad[GActivePlayer].X.Triggered = 0;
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
    if (Pad[GActivePlayer].Triangle.Triggered)
    {
        Pad[GActivePlayer].Triangle.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        return RESULT_BACK;
    }
    return RESULT_NONE;
}

/**
 * Run the menu of combinations, with the trick on each of them: X goes on to
 * the tricks, Square empties the combination and Triangle goes back.
 */
Sint32 TrickWindow::handle_configtricks_press()
{
    if (Pad[GActivePlayer].Up.Triggered || Pad[GActivePlayer].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    Sint32 kind = get_trickset_flags(mpEditMenu->getHighlighted());
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpConfigMenuItem[i] && mpConfigMenuItem[i]->ID != DoneItem)
        {
            if (kind & FLAG_SPECIAL)
            {
                ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(GameText.pEmpty, 1, TrickColumnX, mpEmptyProperties);
                for (Sint32 j = 0; j < NUMSPECIALS; j++)
                {
                    if (i == mpConfig->SpecialKeyCombo[j] && mpConfig->SpecialTricks[j] != NO_TRICK)
                    {
                        SGenericTrick *pTrick = mTrickDatabase.GetTrick(mpConfig->SpecialTricks[j]);
                        ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(pTrick->Name, 1, TrickColumnX, mpTrickProperties);
                    }
                }
            }
            else if (mpConfig->AssignedTricks[mpConfigMenuItem[i]->ID] != NO_TRICK)
            {
                SGenericTrick *pTrick = mTrickDatabase.GetTrick(mpConfig->AssignedTricks[mpConfigMenuItem[i]->ID]);
                ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(pTrick->Name, 1, TrickColumnX, mpTrickProperties);
            }
            else
                ((ColumnTextMenuItem *)mpConfigMenuItem[i])->setText(GameText.pEmpty, 1, TrickColumnX, mpEmptyProperties);
        }
    }

    mpConfigMenu->processPress(Menu_GetPress(GActivePlayer, false, RepeatFrames));
    mpConfigMenu->update();
    mpConfigMenu->draw();

    if (Pad[GActivePlayer].X.Triggered)
    {
        Pad[GActivePlayer].X.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        if (mpConfigMenu->getHighlighted() == DoneItem)
            mState = STATE_EDITTRICKSET;
        else
        {
            mState = STATE_BUYTRICKS;
            set_buy_menu();
        }
    }
    if (Pad[GActivePlayer].Square.Triggered)
    {
        Pad[GActivePlayer].Square.Triggered = 0;
        if (mpConfigMenu->getHighlighted() == DoneItem || !get_selected_config_trick())
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        else
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            handle_unassign_trick();
        }
    }
    if (Pad[GActivePlayer].Triangle.Triggered)
    {
        Pad[GActivePlayer].Triangle.Triggered = 0;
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
 * asks whether to buy it; Triangle goes back.
 */
Sint32 TrickWindow::handle_buytricks_press()
{
    if (Pad[GActivePlayer].Up.Triggered || Pad[GActivePlayer].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    mpBuyMenu->processPress(Menu_GetPress(GActivePlayer, false, RepeatFrames));
    mpBuyMenu->update();
    mpBuyMenu->draw();

    // L1 has no use here; its press is only taken away.
    if (Pad[GActivePlayer].LeftOne.Triggered) Pad[GActivePlayer].LeftOne.Triggered = 0;

    if (Pad[GActivePlayer].X.Triggered)
    {
        Pad[GActivePlayer].X.Triggered = 0;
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
                mpBuyTrickWindow->showWarning(BuyTrickWindow::WARNING_CASH, 0);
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
    if (Pad[GActivePlayer].Triangle.Triggered)
    {
        Pad[GActivePlayer].Triangle.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        mState = STATE_CONFIGTRICKS;
    }
    return RESULT_NONE;
}

/**
 * Put a trick on the highlighted combination. A special trick is refused with
 * a warning when it is on another combination or when no more can be used.
 */
void TrickWindow::handle_assign_trick(Sint32 trickIndex)
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpConfigMenuItem[i])
        {
            Sint32 slot = mpConfigMenu->getHighlighted();
            if (slot == mpConfigMenuItem[i]->ID)
            {
                if (get_trickset_flags(mpEditMenu->getHighlighted()) & FLAG_SPECIAL)
                {
                    Uint8 move = 0;
                    if (Career_SpecialTrickAssigned(mpConfig, trickIndex, &move) && move != (Uint8)slot)
                    {
                        char combo[32];
                        GetComboText(&SpecialCodes[move], combo);
                        SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                        mpBuyTrickWindow->showWarning(BuyTrickWindow::WARNING_ASSIGNED, combo);
                    }
                    else if (!Career_AssignSpecialTrick(mpConfig, slot, trickIndex))
                    {
                        SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                        mpBuyTrickWindow->showWarning(BuyTrickWindow::WARNING_SPECIALS, 0);
                    }
                }
                else
                    Career_AssignTrick(mpConfig, slot, trickIndex);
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
                if (get_trickset_flags(mpEditMenu->getHighlighted()) & FLAG_SPECIAL)
                    Career_AssignSpecialTrick(mpConfig, mpConfigMenuItem[i]->ID, NO_TRICK);
                else
                    Career_AssignTrick(mpConfig, mpConfigMenuItem[i]->ID, NO_TRICK);
            }
        }
    }
}

/**
 * Run the question whether to buy the trick. Yes buys it and puts it on the
 * combination, unless it is a special and every special is in use.
 */
Sint32 TrickWindow::handle_confirmpurchase_press()
{
    if (Pad[GActivePlayer].Up.Triggered || Pad[GActivePlayer].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    Sint32 answer = mpDialogBox->processPress(Menu_GetPress(GActivePlayer, false), BothPads);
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
        if ((pTrick->Flags & FLAG_SPECIAL) && specials_maxed())
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            mpBuyTrickWindow->showWarning(BuyTrickWindow::WARNING_SPECIALS, 0);
            mState = STATE_SPECIALSMAXED;
            return RESULT_NONE;
        }
        if (Career_PurchaseTrick(pProgress, trick, pTrick->Cost)) handle_assign_trick(trick);

        Sint32 slot = mpConfigMenu->getHighlighted();
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            ColumnTextMenuItem *pItem = (ColumnTextMenuItem *)mpConfigMenuItem[i];
            if (pItem->ID == slot)
            {
                pItem->setText(pTrick->Name, 1, TrickColumnX, mpTrickProperties);
                break;
            }
        }
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
    }
    else if (answer == DIALOG_NO)
    {
        delete mpDialogBox;
        mpDialogBox = 0;
        mState = STATE_BUYTRICKS;
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
    }

    if (Pad[GActivePlayer].Triangle.Triggered)
    {
        Pad[GActivePlayer].Triangle.Triggered = 0;
        delete mpDialogBox;
        mpDialogBox = 0;
        mState = STATE_BUYTRICKS;
    }
    return RESULT_NONE;
}

/** Show that every special is in use until X goes back to the combinations. */
Sint32 TrickWindow::handle_specialsmaxed_press()
{
    if (Pad[GActivePlayer].X.Triggered)
    {
        Pad[GActivePlayer].X.Triggered = 0;
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        mState = STATE_CONFIGTRICKS;
    }
    return RESULT_NONE;
}

/**
 * Test whether every special is in use while the highlighted combination is
 * empty, so that a new special has no place.
 */
bool TrickWindow::specials_maxed()
{
    if (get_selected_config_trick()) return false;

    Sint32 used = 0;
    for (Sint32 i = 0; i < NUMSPECIALS; i++)
    {
        if (mpConfig->SpecialTricks[i] != NO_TRICK) used++;
    }
    return used >= NUMSPECIALS;
}

/**
 * Pass the pad to the step the player is at: the kind of trick, the combination,
 * the trick, the question whether to buy it, or the message that every special
 * is in use.
 */
Sint32 TrickWindow::handlePress()
{
    switch (mState)
    {
    case STATE_EDITTRICKSET: return handle_trickset_press();
    case STATE_CONFIGTRICKS: return handle_configtricks_press();
    case STATE_BUYTRICKS: return handle_buytricks_press();
    case STATE_CONFIRMPURCHASE: return handle_confirmpurchase_press();
    case STATE_SPECIALSMAXED: return handle_specialsmaxed_press();
    }
    return RESULT_NONE;
}

/** Build the lines for the cash and for the specials in use, and their frame. */
BuyTrickWindow::BuyTrickWindow(Font *pLabelFont, Font *pValueFont, Font *pComboFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mpCashLabel = new TextScreenElement(GameText.pCashTotal, pLabelFont, 13, 23, StartAtHome, StartAtHome);
    addItem(mpCashLabel);
    mpCashItem = new ScoreScreenElement(0, pValueFont, 182, 23);
    addItem(mpCashItem);
    mpSpecialsLabel = new TextScreenElement(GameText.pSpecialsUsed, pLabelFont, 13, 35, StartAtHome, StartAtHome);
    addItem(mpSpecialsLabel);
    mpSpecials = new TextScreenElement(GameText.pNOfN, pValueFont, 182, 35, StartAtHome, StartAtHome);
    addItem(mpSpecials);
    mpAssignedLabel = new TextScreenElement(AlreadyAssignedText, pLabelFont, 20, 23, StartAtHome, StartAtHome);
    addItem(mpAssignedLabel);
    mpAssigned = new TextScreenElement("A B A", pComboFont, 100, 35, StartAtHome, StartAtHome);
    addItem(mpAssigned);
    addItem(new SpriteScreenElement("s2win6.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));
    for (Sint32 i = 0; i < WARNING_COUNT; i++)
    {
        mBlinksLeft[i] = 0;
        mBlinkTime[i] = 0;
    }
}

/** The list deletes the lines. */
BuyTrickWindow::~BuyTrickWindow()
{
}

/**
 * Keep the cash and the number of specials up to date, and blink the lines
 * with a warning. While the warning about another combination blinks, it is
 * shown instead of the other lines.
 */
void BuyTrickWindow::update()
{
    for (Sint32 i = 0; i < WARNING_COUNT; i++)
    {
        if (--mBlinkTime[i] < 0)
        {
            if (mBlinksLeft[i] > 0)
            {
                mBlinksLeft[i]--;
                mBlinkTime[i] = BlinkFrames;
            }
            else
                mBlinkTime[i] = 0;
        }
    }

    if (mBlinksLeft[WARNING_ASSIGNED])
    {
        mpCashItem->mHide = true;
        mpCashLabel->mHide = true;
        mpSpecials->mHide = true;
        mpSpecialsLabel->mHide = true;
        mpAssignedLabel->mHide = mpAssigned->mHide = mBlinkTime[WARNING_ASSIGNED] > ShownBlinkFrames;
    }
    else
    {
        mpAssignedLabel->mHide = true;
        mpAssigned->mHide = true;
        if (mpCashItem)
        {
            mpCashItem->setValue(Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Cash);
            mpCashLabel->mHide = mpCashItem->mHide = mBlinkTime[WARNING_CASH] > ShownBlinkFrames;
        }
        if (mpSpecials)
        {
            STrickConfig *pConfig;
            if (FrontEnd2_SkaterManager.GetSkaterID() == TonyHawk && FrontEnd2_SkaterManager.GetCostumeID() == McSqueebCostume)
                pConfig = &GCareer.DefaultTricks;
            else
                pConfig = &Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->Tricks;
            Sint32 used = 0;
            mpSpecialsLabel->mHide = mpSpecials->mHide = mBlinkTime[WARNING_SPECIALS] > ShownBlinkFrames;
            for (Sint32 i = 0; i < NUMSPECIALS; i++)
            {
                if (pConfig->SpecialTricks[i] != NO_TRICK) used++;
            }
            char text[32];
            sprintf(text, GameText.pNOfN, used, NUMSPECIALS);
            mpSpecials->setString(text);
        }
    }
    ScreenElementList::update();
}

/** Start to blink one of the lines. */
void BuyTrickWindow::showWarning(Sint32 warning, char *pCombo)
{
    mBlinksLeft[warning] = 2;
    mBlinkTime[warning] = BlinkFrames;
    if (pCombo) mpAssigned->setString(pCombo);
    if (warning == WARNING_ASSIGNED) mBlinksLeft[WARNING_ASSIGNED] = 4;
}
