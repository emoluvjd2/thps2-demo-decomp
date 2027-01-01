// LIGHTEDITOR.cpp -- A screen for setting the light of a model by hand. Nothing
// opens it. The name of the file is a best guess.

#include "TYPES.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include "FONTTOOLS.h"
#include "FRONTSCREENS.h"
#include "MENU.h"
#include "PAD.h"
#include "RCOSSIN.h"
#include "DBAPI.h"
#include "LIGHTEDITOR.h"

/** How far the second pad changes a value in a frame, and the highest value. */
enum { LightValueStep = 64, MaxLightValue = 8192 };

/** Column of the values, and its place. */
enum { ValueColumn = 1, ValueColumnX = 100 };

/** What the light editor shows and changes, in the order of ELightValue. The name is a best guess. */
Sint32 LightValues[NUM_LIGHT_VALUES] = {0};

/**
 * Build the menu with a line for each value. How is a best guess; the names of the
 * lines are the game's.
 *
 * @param pLight The light to change.
 */
LightEditor::LightEditor(SLight *pLight) : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mpLight = pLight;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpItem[i] = 0;

    mpProps = new TextMenuProperties;
    mpItem[AMBIENT_RED] = new ColumnTextMenuItem(AMBIENT_RED, "amb r", *mpProps, 2, 0, 0);
    mpItem[AMBIENT_GREEN] = new ColumnTextMenuItem(AMBIENT_GREEN, "amb g", *mpProps, 2, 0, 0);
    mpItem[AMBIENT_BLUE] = new ColumnTextMenuItem(AMBIENT_BLUE, "amb b", *mpProps, 2, 0, 0);
    mpItem[TOP_RED] = new ColumnTextMenuItem(TOP_RED, "top r", *mpProps, 2, 0, 0);
    mpItem[TOP_GREEN] = new ColumnTextMenuItem(TOP_GREEN, "top g", *mpProps, 2, 0, 0);
    mpItem[TOP_BLUE] = new ColumnTextMenuItem(TOP_BLUE, "top b", *mpProps, 2, 0, 0);
    mpItem[MIDDLE_RED] = new ColumnTextMenuItem(MIDDLE_RED, "mid r", *mpProps, 2, 0, 0);
    mpItem[MIDDLE_GREEN] = new ColumnTextMenuItem(MIDDLE_GREEN, "mid g", *mpProps, 2, 0, 0);
    mpItem[MIDDLE_BLUE] = new ColumnTextMenuItem(MIDDLE_BLUE, "mid b", *mpProps, 2, 0, 0);
    mpItem[BOTTOM_RED] = new ColumnTextMenuItem(BOTTOM_RED, "bot r", *mpProps, 2, 0, 0);
    mpItem[BOTTOM_GREEN] = new ColumnTextMenuItem(BOTTOM_GREEN, "bot g", *mpProps, 2, 0, 0);
    mpItem[BOTTOM_BLUE] = new ColumnTextMenuItem(BOTTOM_BLUE, "bot b", *mpProps, 2, 0, 0);
    mpItem[LIGHT_ANGLE] = new ColumnTextMenuItem(LIGHT_ANGLE, "angle", *mpProps, 2, 0, 0);
    mpItem[LIGHT_ANGLE2] = new ColumnTextMenuItem(LIGHT_ANGLE2, "angle2", *mpProps, 2, 0, 0);

    mpMenu = new VerticalMenu2(0, 0, SCREENWIDTH, SCREENHEIGHT, JUST_LEFT, JUST_CENTER, 0);
    for (Sint32 i = 0; i < NUM_LIGHT_VALUES; i++)
        mpMenu->addItem(mpItem[i]);
    mpMenu->activate();
}

/** Release the menu and its lines. */
LightEditor::~LightEditor()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpItem[i];
    delete mpProps;
    delete mpMenu;
}

/**
 * Let the second pad move in the menu and change its values, give them to the
 * light, and draw the menu. Select prints the two directions. The second one has no
 * effect on the light.
 *
 * @param x,y How far the other parts of the screen are moved.
 */
void LightEditor::draw(Sint32 x, Sint32 y)
{
    if (Pad[1].Left.Pressed)
    {
        LightValues[mpMenu->getHighlighted()] -= LightValueStep;
        if (LightValues[mpMenu->getHighlighted()] < 0) LightValues[mpMenu->getHighlighted()] = 0;
        if (LightValues[mpMenu->getHighlighted()] > MaxLightValue) LightValues[mpMenu->getHighlighted()] = MaxLightValue;
    }
    else if (Pad[1].Right.Pressed)
    {
        LightValues[mpMenu->getHighlighted()] += LightValueStep;
        if (LightValues[mpMenu->getHighlighted()] < 0) LightValues[mpMenu->getHighlighted()] = 0;
        if (LightValues[mpMenu->getHighlighted()] > MaxLightValue) LightValues[mpMenu->getHighlighted()] = MaxLightValue;
    }

    if (Pad[1].Select.Triggered)
    {
        Pad[1].Select.Triggered = 0;
        printf("%d %d %d\n", Sine(LightValues[LIGHT_ANGLE]), 0, Cosine(LightValues[LIGHT_ANGLE]));
        printf("%d %d %d\n", Sine(LightValues[LIGHT_ANGLE2]), 0, Cosine(LightValues[LIGHT_ANGLE2]));
    }

    // Best guess. The program only shows that a test of the second pad stood here, that
    // what it guarded left this value at 0 again, and that the value is then given to
    // Left.Triggered. Which button was tested and what the lines were for is not known.
    // Written here as a count for a held Left, the way NumberMenuItem counts one down: it
    // starts again in every frame, so it is always 0.
    Sint32 leftRepeat = 0;
    if (Pad[1].Left.Pressed)
    {
        if (--leftRepeat < 0) leftRepeat = 0;
    }

    mpMenu->draw();
    mpMenu->processPress(Menu_GetPress(1));
    mpMenu->update();
    Pad[1].Left.Triggered = leftRepeat;
    Pad[1].Right.Triggered = 0;

    for (Sint32 i = 0; i < NUM_LIGHT_VALUES; i++)
    {
        char text[32];
        sprintf(text, "%d", LightValues[i]);
        mpItem[i]->setText(text, ValueColumn, ValueColumnX, mpProps);
    }

    mpLight->BackColor[0] = LightValues[AMBIENT_RED];
    mpLight->BackColor[1] = LightValues[AMBIENT_GREEN];
    mpLight->BackColor[2] = LightValues[AMBIENT_BLUE];
    mpLight->ColorMatrix[0][0] = LightValues[BOTTOM_RED];
    mpLight->ColorMatrix[1][0] = LightValues[BOTTOM_GREEN];
    mpLight->ColorMatrix[2][0] = LightValues[BOTTOM_BLUE];
    mpLight->ColorMatrix[0][1] = LightValues[TOP_RED];
    mpLight->ColorMatrix[1][1] = LightValues[TOP_GREEN];
    mpLight->ColorMatrix[2][1] = LightValues[TOP_BLUE];
    mpLight->ColorMatrix[0][2] = LightValues[MIDDLE_RED];
    mpLight->ColorMatrix[1][2] = LightValues[MIDDLE_GREEN];
    mpLight->ColorMatrix[2][2] = LightValues[MIDDLE_BLUE];
    mpLight->LightMatrix[2][0] = Sine(LightValues[LIGHT_ANGLE]);
    mpLight->LightMatrix[2][1] = 0;
    mpLight->LightMatrix[2][2] = Cosine(LightValues[LIGHT_ANGLE]);

    mpMenu->draw();
    ScreenElementList::draw(x, y);
}
