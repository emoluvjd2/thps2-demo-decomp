// APPEARANCEWINDOW.cpp -- The part of the skater editor where the heads,
// clothes, logos and colors of the skater are chosen.

#include "TYPES.h"
#include "APPEARANCEWINDOW.h"
#include "BIOWINDOW.h"
#include "CAREER.h"
#include "CREATE.h"
#include "CREATETEXTURESETDATABASE.h"
#include "CUSTOMSKATER.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "PAD.h"
#include "PLAYERS.h"
#include "SCAMERA.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "STATSWINDOW.h"
#include "SVIEWPORT.h"
#include "UTILS.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "COLORMENUITEM.h"
#include "DBAPI.h"

/** Items of the menu. */
enum EAppearanceItem {
    APPEARANCE_CHEST_TEX = 1,
    APPEARANCE_SHIN_TEX = 2,
    APPEARANCE_SHOE_TEX = 3,
    APPEARANCE_CAP_COLOR = 4,
    APPEARANCE_SHIRT_COLOR = 5,
    APPEARANCE_SLEEVE_COLOR = 6,
    APPEARANCE_PANTS_COLOR = 7,
    APPEARANCE_HEAD_UNIFIED = 8,
    APPEARANCE_TORSO_UNIFIED = 9,
    APPEARANCE_LEGS_UNIFIED = 10,
    APPEARANCE_SKIN = 11
};

/** Places in the list of menu items. */
enum EAppearanceSlot {
    APPEARANCE_SLOT_COMPLEXION = 0,
    APPEARANCE_SLOT_HEAD = 1,
    APPEARANCE_SLOT_CAP_COLOR = 2,
    APPEARANCE_SLOT_TORSO = 3,
    APPEARANCE_SLOT_LOGO = 4,
    APPEARANCE_SLOT_SHIRT_COLOR = 5,
    APPEARANCE_SLOT_SLEEVE_COLOR = 6,
    APPEARANCE_SLOT_LEGS = 7,
    APPEARANCE_SLOT_PANTS_COLOR = 8,
    APPEARANCE_SLOT_SHINS = 9,
    APPEARANCE_SLOT_SHOES = 10,
    APPEARANCE_SLOT_CONTINUE = 11
};

/** The colors to choose from. The first leaves the clothes as they are. */
SSwatchColor Swatches[NUM_SWATCHES] = {
    {0, 127, 127},
    {0, 0, 255},
    {80, 33, 127},
    {0, 0, 102},
    {0, 25, 25},
    {30, 127, 255},
    {20, 127, 127},
    {10, 229, 229},
    {340, 127, 127},
    {340, 127, 102},
    {290, 102, 153},
    {290, 127, 127},
    {290, 153, 102},
    {260, 127, 127},
    {230, 102, 191},
    {230, 127, 127},
    {230, 153, 127},
    {200, 102, 191},
    {200, 127, 127},
    {200, 153, 102},
    {210, 102, 191},
    {210, 127, 127},
    {210, 153, 102},
    {160, 127, 127},
    {90, 102, 191},
    {90, 127, 127},
    {90, 153, 102},
    {60, 191, 255},
    {70, 191, 255},
    {50, 165, 216},
    {25, 165, 216},
    {25, 102, 216},
    {25, 153, 102},
    {110, 127, 127},
    {120, 127, 127},
    {130, 127, 102},
};

/** Complexions go from 0 to this one. */
static const Sint32 LastSkinTone = MAX_SKIN_TONE - 1;

/** Where the names of the choices are centered. */
static const Sint32 ChoiceX = 160;

/** Read the skater's parts from the career, see his complexion from the head, and build the menu. */
AppearanceWindow::AppearanceWindow(CustomSkater *pSkater, Sint32 homeX, Sint32 homeY) : ScreenElementList(homeX, homeY, StartAtHome, StartAtHome)
{
    for (Sint32 i = 0; i < SCustomInfo::PartCount; i++)
        mPart[i] = CURRENT_CUSTOM_SKATER.Parts[i];

    mSkinTone = GCreateTextureSetDatabase->GetTextureSet(mPart[HEAD_BODY_GROUP])->mpTexture[0]->mpFilename[SKIN_TONE_DIGIT] - '1';
    mSkinParentID = mPart[HEAD_BODY_GROUP];
    mpSkater = pSkater;

    mpLeftArrow = new Sprite2("s2arrow6.bmp", 1, 0, 0);
    mpLeftArrow->JustX = JUST_RIGHT;
    mpLeftArrow->JustY = JUST_CENTER;
    mpLeftArrow->removeFromMemory();

    mpRightArrow = new Sprite2("s2arrow7.bmp", 1, 0, 0);
    mpRightArrow->JustX = JUST_LEFT;
    mpRightArrow->JustY = JUST_CENTER;
    mpRightArrow->removeFromMemory();

    set_up_menu();
}

/** Build the menu: the choices, the colors and one item to continue. */
void AppearanceWindow::set_up_menu()
{
    mpMenu = new ScrollingMenu2(42, 47, 239, 150, JUST_LEFT, 3, 6, true);
    mpMenu->DrawLines = true;

    mpProperties = new TextMenuProperties;
    mpProperties->TheFont = *FontManager::GetFont("s2menu1.fnt");
    mpProperties->TheFont.JustX = JUST_RIGHT;
    mpProperties->TheFont.JustY = JUST_BASELINE;
    mpProperties->TheFont.setRGB(255, 96, 32);
    mpProperties->TheFont.Shadow = false;
    mpProperties->TheFont.SpaceX = 0;
    mpProperties->TheFont.SpaceY = 0;
    mpProperties->TheFont.Scale = NormalTextScale;
    mpProperties->BigScale = LargeTextScale;
    mpProperties->NormalScale = NormalTextScale;

    mpValueProperties = new TextMenuProperties;
    mpValueProperties->TheFont = *FontManager::GetFont("s2skata2.fnt");
    mpValueProperties->TheFont.JustX = JUST_CENTER;
    mpValueProperties->TheFont.JustY = JUST_BASELINE;
    mpValueProperties->TheFont.setRGB(255, 96, 32);
    mpValueProperties->TheFont.Shadow = false;
    mpValueProperties->TheFont.SpaceX = 0;
    mpValueProperties->TheFont.SpaceY = 0;
    mpValueProperties->TheFont.Scale = NormalTextScale;
    mpValueProperties->BigScale = LargeTextScale;
    mpValueProperties->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    char text[32];
    sprintf(text, "         %s", GameText.pContinue);

    ColorMenuItem *pColor;
    mpMenuItem[APPEARANCE_SLOT_COMPLEXION] = new ColumnTextMenuItem(APPEARANCE_SKIN, GameText.pComplexion, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_HEAD] = new ColumnTextMenuItem(APPEARANCE_HEAD_UNIFIED, GameText.pHead, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    pColor = new ColorMenuItem(APPEARANCE_CAP_COLOR, GameText.pCapColor, *mpProperties, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_CAP_COLOR] = pColor;
    pColor->setVal(mpSkater->mColor[SKATERCOLOR_CAP]);
    mpMenuItem[APPEARANCE_SLOT_TORSO] = new ColumnTextMenuItem(APPEARANCE_TORSO_UNIFIED, GameText.pTorso, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_LOGO] = new ColumnTextMenuItem(APPEARANCE_CHEST_TEX, GameText.pLogo, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    pColor = new ColorMenuItem(APPEARANCE_SHIRT_COLOR, GameText.pShirtColor, *mpProperties, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_SHIRT_COLOR] = pColor;
    pColor->setVal(mpSkater->mColor[SKATERCOLOR_SHIRT]);
    pColor = new ColorMenuItem(APPEARANCE_SLEEVE_COLOR, GameText.pSleeveColor, *mpProperties, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_SLEEVE_COLOR] = pColor;
    pColor->setVal(mpSkater->mColor[SKATERCOLOR_SLEEVES]);
    mpMenuItem[APPEARANCE_SLOT_LEGS] = new ColumnTextMenuItem(APPEARANCE_LEGS_UNIFIED, GameText.pLegs, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    pColor = new ColorMenuItem(APPEARANCE_PANTS_COLOR, GameText.pPantsColor, *mpProperties, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_PANTS_COLOR] = pColor;
    pColor->setVal(mpSkater->mColor[SKATERCOLOR_PANTS]);
    mpMenuItem[APPEARANCE_SLOT_SHINS] = new ColumnTextMenuItem(APPEARANCE_SHIN_TEX, GameText.pShins, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_SHOES] = new ColumnTextMenuItem(APPEARANCE_SHOE_TEX, GameText.pShoes, *mpProperties, 2, mpLeftArrow, mpRightArrow);
    mpMenuItem[APPEARANCE_SLOT_CONTINUE] = new TextMenuItem(MENU_CONTINUE, text, *mpProperties);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0) mpMenu->addItem(mpMenuItem[i]);
    }

    mpMenu->activate();
}

/** Delete the menu and keep the chosen parts in the career. */
AppearanceWindow::~AppearanceWindow()
{
    delete mpMenu;
    delete mpProperties;
    delete mpValueProperties;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mpLeftArrow;
    delete mpRightArrow;

    for (Sint32 i = 0; i < SCustomInfo::PartCount; i++)
        CURRENT_CUSTOM_SKATER.Parts[i] = mPart[i];
}

/**
 * X on the last item accepts the skater; on any other item it goes on to the
 * next one.  Triangle closes the window.
 *
 * @return WINDOW_OPEN, or how the window was left.
 */
Sint32 AppearanceWindow::handlePress()
{
    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        if (mpMenu->getHighlighted() == MENU_CONTINUE) return WINDOW_ACCEPTED;
        mpMenu->processPress(PressDown);
    }

    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        return WINDOW_CLOSED;
    }
    return WINDOW_OPEN;
}

/** Move through the menu, and change the highlighted part of the skater with left and right. */
void AppearanceWindow::update()
{
    if (!mHide)
    {
        bool previous = false;
        bool next = false;

        if (Pad[0].Left.Triggered)
        {
            // The items with a color take the press themselves.
            Sint32 item = mpMenu->getHighlighted();
            if (item < APPEARANCE_CAP_COLOR || item > APPEARANCE_PANTS_COLOR)
            {
                SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
                Pad[0].Left.Triggered = 0;
            }
            previous = true;
        }
        if (Pad[0].Right.Triggered)
        {
            // The items with a color take the press themselves.
            Sint32 item = mpMenu->getHighlighted();
            if (item < APPEARANCE_CAP_COLOR || item > APPEARANCE_PANTS_COLOR)
            {
                SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
                Pad[0].Right.Triggered = 0;
            }
            next = true;
        }

        mpMenu->processPress(Menu_GetPress(0));
        mpMenu->update();

        if (previous || next)
        {
            Sint32 item = mpMenu->getHighlighted();

            Sint32 slot;
            for (slot = 0; slot < MaxMenuItems; slot++)
            {
                if (item == mpMenuItem[slot]->ID) break;
            }

            switch (item)
            {
            case APPEARANCE_SKIN:
                mSkinTone += next ? 1 : -1;
                if (mSkinTone < 0)
                    mSkinTone = LastSkinTone;
                else if (mSkinTone > LastSkinTone)
                    mSkinTone = 0;
                mPart[HEAD_BODY_GROUP] =
                    GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, GCreateTextureSetDatabase->RootTextureSetID(NoBaseSet, mPart[HEAD_BODY_GROUP]), next ? 1 : -1);
                mSkinParentID = mPart[HEAD_BODY_GROUP];
                mpSkater->SetTextures(HEAD_BODY_GROUP, mPart[HEAD_BODY_GROUP], mSkinTone);
                mpSkater->SynchronizeFace(mPart[UPPER_LOGO], mPart[LOWER_BODY_GROUP], mPart[SHIN_BODY_GROUP], mSkinTone);
                break;
            case APPEARANCE_HEAD_UNIFIED:
                mPart[HEAD_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(mSkinParentID, mPart[HEAD_BODY_GROUP], next ? 1 : -1);
                mpSkater->SetTextures(HEAD_BODY_GROUP, mPart[HEAD_BODY_GROUP], mSkinTone);
                break;
            case APPEARANCE_TORSO_UNIFIED:
                mPart[TORSO_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[TORSO_BODY_GROUP], next ? 1 : -1);
                mPart[UPPER_LOGO] = mPart[TORSO_BODY_GROUP];
                mpSkater->SetTextures(TORSO_BODY_GROUP, mPart[UPPER_LOGO], mSkinTone);
                break;
            case APPEARANCE_CHEST_TEX:
                mPart[UPPER_LOGO] = GCreateTextureSetDatabase->NextTextureSetID(mPart[TORSO_BODY_GROUP], mPart[UPPER_LOGO], next ? 1 : -1);
                mpSkater->SetTextures(TORSO_BODY_GROUP, mPart[UPPER_LOGO], mSkinTone);
                break;
            case APPEARANCE_LEGS_UNIFIED:
                mPart[LOWER_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[LOWER_BODY_GROUP], next ? 1 : -1);
                mpSkater->SetTextures(LOWER_BODY_GROUP, mPart[LOWER_BODY_GROUP], mSkinTone);
                mpSkater->SetTextures(SHOE_BODY_GROUP, mPart[SHOE_BODY_GROUP], mSkinTone);
                break;
            case APPEARANCE_SHIN_TEX:
                mPart[SHIN_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[SHIN_BODY_GROUP], next ? 1 : -1);
                mpSkater->SetTextures(SHIN_BODY_GROUP, mPart[SHIN_BODY_GROUP], mSkinTone);
                break;
            case APPEARANCE_SHOE_TEX:
                mPart[SHOE_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[SHOE_BODY_GROUP], next ? 1 : -1);
                mpSkater->SetTextures(SHOE_BODY_GROUP, mPart[SHOE_BODY_GROUP], mSkinTone);
                break;
            case APPEARANCE_SHIRT_COLOR:
                // The sleeves take each new color of the shirt.
                for (Sint32 i = 0; i < MaxMenuItems; i++)
                {
                    if (mpMenuItem[i] != 0 && mpMenuItem[i]->ID == APPEARANCE_SLEEVE_COLOR)
                    {
                        Sint32 color = ((ColorMenuItem *)mpMenuItem[slot])->getVal();
                        ((ColorMenuItem *)mpMenuItem[i])->setVal(color);
                    }
                }
                break;
            }

            UpdateColors();
            ScreenElementList::update();
        }
    }
}

/**
 * Bring the camera close to the part of the body that is being chosen, or show
 * the whole skater. The angles and the edges of the view are set as well.
 */
void AppearanceWindow::SetCamera(SCamera *pCamera, SViewport *pViewport)
{
    pCamera->Angles.vx = 0;
    pCamera->Angles.vy = 0;
    pCamera->Angles.vz = 0;
    pCamera->Position.vx = 0;
    pCamera->Position.vy = 0;
    pCamera->Position.vz = 0;
    pViewport->xL = SCREENWIDTH / 2;
    pViewport->yT = 40;
    pViewport->xR = SCREENWIDTH;
    pViewport->yB = 202;
    pViewport->TanHalf = ModelViewTanHalf;

    if (!mHide)
    {
        switch (mpMenu->getHighlighted())
        {
        case APPEARANCE_CAP_COLOR:
        case APPEARANCE_HEAD_UNIFIED:
            pCamera->Position.vy = -120;
            pCamera->Position.vz = -168;
            return;
        case APPEARANCE_CHEST_TEX:
        case APPEARANCE_SHIRT_COLOR:
        case APPEARANCE_SLEEVE_COLOR:
        case APPEARANCE_TORSO_UNIFIED:
            pCamera->Position.vy = -115;
            pCamera->Position.vz = -168;
            return;
        case APPEARANCE_PANTS_COLOR:
        case APPEARANCE_LEGS_UNIFIED:
            pCamera->Position.vy = -30;
            pCamera->Position.vz = -192;
            return;
        case APPEARANCE_SHIN_TEX:
        case APPEARANCE_SHOE_TEX:
            pCamera->Position.vy = -15;
            pCamera->Position.vz = -192;
            return;
        case MENU_CONTINUE:
        case APPEARANCE_SKIN: break;
        }
    }

    pCamera->Position.vy = -65;
    pCamera->Position.vz = -288;
    pViewport->yT = 0;
    pViewport->yB = SCREENHEIGHT;
}

/**
 * Write the name of each choice next to its title, and draw the menu. The logo of a
 * bare chest is called a tattoo.
 */
void AppearanceWindow::draw(Sint32 x, Sint32 y)
{
    if (!mHide)
    {
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpMenuItem[i] != 0 && (mpMenuItem[i]->ID < APPEARANCE_CAP_COLOR || mpMenuItem[i]->ID > APPEARANCE_PANTS_COLOR) && mpMenuItem[i]->ID != MENU_CONTINUE)
            {
                char text[16];

                switch (mpMenuItem[i]->ID)
                {
                case APPEARANCE_TORSO_UNIFIED:
                {
                    SCreateTextureSet *pTorso = GCreateTextureSetDatabase->GetTextureSet(mPart[TORSO_BODY_GROUP]);
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(pTorso->mpDescription, 1, ChoiceX, mpValueProperties);
                    for (Sint32 j = 0; j < MaxMenuItems; j++)
                    {
                        if (mpMenuItem[j] != 0 && mpMenuItem[j]->ID == APPEARANCE_CHEST_TEX)
                        {
                            if (strcmp(pTorso->mpGeomName, "noshirt") == 0 || strcmp(pTorso->mpGeomName, "skinelbw") == 0)
                                ((ColumnTextMenuItem *)mpMenuItem[j])->setText(GameText.pTattoo, 0, 0, mpProperties);
                            else
                                ((ColumnTextMenuItem *)mpMenuItem[j])->setText(GameText.pLogo, 0, 0, mpProperties);
                        }
                    }
                    break;
                }
                case APPEARANCE_LEGS_UNIFIED:
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[LOWER_BODY_GROUP])->mpDescription, 1, ChoiceX, mpValueProperties);
                    break;
                case APPEARANCE_HEAD_UNIFIED:
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[HEAD_BODY_GROUP])->mpDescription, 1, ChoiceX, mpValueProperties);
                    break;
                case APPEARANCE_SKIN:
                    sprintf(text, "%s %d", GameText.pType, mSkinTone + 1);
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(text, 1, ChoiceX, mpValueProperties);
                    break;
                case APPEARANCE_SHIN_TEX:
                    if (mpMenuItem[i]->Selectable)
                        ((ColumnTextMenuItem *)mpMenuItem[i])
                            ->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[SHIN_BODY_GROUP])->mpDescription, 1, ChoiceX, mpValueProperties);
                    else
                        ((ColumnTextMenuItem *)mpMenuItem[i])->setText("", 1, ChoiceX, mpValueProperties);
                    break;
                case APPEARANCE_SHOE_TEX:
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[SHOE_BODY_GROUP])->mpDescription, 1, ChoiceX, mpValueProperties);
                    break;
                case APPEARANCE_CHEST_TEX:
                    if (mPart[UPPER_LOGO] != mPart[TORSO_BODY_GROUP])
                        ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mpDescription, 1, ChoiceX, mpValueProperties);
                    else
                        ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GameText.pNoneWorn, 1, ChoiceX, mpValueProperties);
                    break;
                default:
                    // No item of the menu gets here.
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GameText.pUnavailable, 1, ChoiceX, mpValueProperties);
                    break;
                }
                mpMenuItem[i]->JustX = JUST_CENTER;
            }
        }
        mpMenu->draw();
        ScreenElementList::draw(mScreenX + x, mScreenY + y);
    }
}

/** Highlight the first item. */
void AppearanceWindow::ResetMenu()
{
    mpMenu->resetMenu();
}

/**
 * Recolor the clothes with the chosen colors, set the colors that the bars in
 * the menu start from, and gray out what the chosen clothes do not have.
 */
void AppearanceWindow::UpdateColors()
{
    Sint32 hue;
    Sint32 saturation;
    Sint32 value;
    Sint32 baseHue;
    Sint32 baseSaturation;
    Sint32 baseValue;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            if (mpMenuItem[i]->ID == APPEARANCE_CAP_COLOR)
            {
                mpMenuItem[i]->Selectable = has_texture(TEXPART_CAP);
                if (mpMenuItem[i]->Selectable)
                {
                    ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                    mpSkater->SetHSV(TEXPART_CAP, hue, saturation, value, 0);
                    mpSkater->GetRepresentativeHSV(TEXPART_CAP, &baseHue, &baseSaturation, &baseValue, 0);
                    ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                }
                mpSkater->UpdateColor(TEXPART_CAP, 0);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_CHEST_TEX)
            {
                mpMenuItem[i]->Selectable = GCreateTextureSetDatabase->NextTextureSetID(mPart[TORSO_BODY_GROUP], mPart[UPPER_LOGO], 1) != mPart[UPPER_LOGO];
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_SHIN_TEX)
            {
                mpMenuItem[i]->Selectable = has_texture(TEXPART_SHIN);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_SHIRT_COLOR)
            {
                mpMenuItem[i]->Selectable = !is_skin(TEXPART_CHEST);
                SCreateTextureSet *pTorso = GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO]);
                if (mpMenuItem[i]->Selectable)
                {
                    ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                    mpSkater->SetHSV(TEXPART_CHEST, hue, saturation, value, pTorso->mpTexture[0]->mHasLogo);
                    mpSkater->GetRepresentativeHSV(TEXPART_CHEST, &baseHue, &baseSaturation, &baseValue, pTorso->mpTexture[0]->mHasLogo);
                    ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                }
                mpSkater->UpdateColor(TEXPART_CHEST, pTorso->mpTexture[0]->mHasLogo);
                mpSkater->UpdateColor(TEXPART_BICEP, 0);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_SLEEVE_COLOR)
            {
                mpMenuItem[i]->Selectable = !is_skin(TEXPART_BICEP);
                if (mpMenuItem[i]->Selectable)
                {
                    ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                    mpSkater->SetHSV(TEXPART_BICEP, hue, saturation, value, 0);
                    mpSkater->GetRepresentativeHSV(TEXPART_BICEP, &baseHue, &baseSaturation, &baseValue, 0);
                    ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                }
                mpSkater->UpdateColor(TEXPART_BICEP, 0);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_PANTS_COLOR)
            {
                ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                mpSkater->SetHSV(TEXPART_THIGH, hue, saturation, value, 0);
                mpSkater->GetRepresentativeHSV(TEXPART_THIGH, &baseHue, &baseSaturation, &baseValue, 0);
                ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                mpSkater->UpdateColor(TEXPART_THIGH, 0);
            }
        }
    }
}

/** Store the numbers of the colors chosen in the menu in the skater. */
void AppearanceWindow::StoreColors()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        ColorMenuItem *pItem = (ColorMenuItem *)mpMenuItem[i];
        if (pItem != 0)
        {
            switch (pItem->ID)
            {
            case APPEARANCE_CAP_COLOR: mpSkater->mColor[SKATERCOLOR_CAP] = pItem->getVal(); break;
            case APPEARANCE_SHIRT_COLOR: mpSkater->mColor[SKATERCOLOR_SHIRT] = pItem->getVal(); break;
            case APPEARANCE_SLEEVE_COLOR: mpSkater->mColor[SKATERCOLOR_SLEEVES] = pItem->getVal(); break;
            case APPEARANCE_PANTS_COLOR: mpSkater->mColor[SKATERCOLOR_PANTS] = pItem->getVal(); break;
            }
        }
    }
}

/**
 * Test whether the chosen head has a cap, the torso forearms of their own, or the legs show
 * the socks. Every skater has the other textures.
 */
bool AppearanceWindow::has_texture(Sint32 texture)
{
    switch (texture)
    {
    case TEXPART_CAP: return GCreateTextureSetDatabase->GetTextureSet(mPart[HEAD_BODY_GROUP])->mHasExtraPart != 0;
    case TEXPART_FOREARM: return GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mHasExtraPart != 0;
    case TEXPART_SHIN: return GCreateTextureSetDatabase->GetTextureSet(mPart[LOWER_BODY_GROUP])->mHasExtraPart != 0;
    }
    return true;
}

/**
 * Test whether the chest or the upper arms are bare: their textures then come in every
 * complexion. For any other texture nothing is returned, and nothing asks for one.
 */
bool AppearanceWindow::is_skin(Sint32 texture)
{
    switch (texture)
    {
    case TEXPART_CHEST: return GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mpTexture[0]->mpFilename[SKIN_TONE_DIGIT] != '0';
    case TEXPART_BICEP: return GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mpTexture[1]->mpFilename[SKIN_TONE_DIGIT] != '0';
    }
}
