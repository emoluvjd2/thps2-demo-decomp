// DIALOGBOX.cpp -- Boxes with a message, and with a question to answer yes or no

#include <STRINGS.H>
#include <STDIO.H>
#include "DIALOGBOX.h"
#include "DBAPI.h"
#include "MENU.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "PAD.h"
#include "SFX.h"

/** Widest line of a text box, in pixels. */
static const Sint32 MaxLineWidth = 480;

/** Space between the text and the edge of its shade, in pixels. */
static const Sint32 ShadeMargin = 4;

/** How much darker the shade is than what is behind it. */
static const Sint32 ShadeLevel = 32;

/**
 * Construct a box of text.
 *
 * @param font  Font to draw with.
 * @param text  Text to break into lines.
 * @param x  Center of the lines in screen pixels.
 * @param y  Center of the box in screen pixels.
 */
TextBox::TextBox(Font *font, const char *text, Sint32 x, Sint32 y)
{
    mpFont = font;
    NumLines = 0;
    mX = x;
    mY = y;
    setText(text);
    Boxed = false;
}

/**
 * Destroy a box of text.
 */
TextBox::~TextBox()
{
}

/**
 * Draw the lines, and the shade behind them when the box has one.
 */
void TextBox::draw()
{
    Sint32 lineHeight = mpFont->height(mpText[0]) * 3 / 2;
    Sint32 width = 0;
    Sint32 y = mY - lineHeight * (NumLines - 1) / 2;
    Sint32 top = y - mpFont->heightAboveBaseline(mpText[0]);
    for (Sint32 i = 0; i < NumLines; i++)
    {
        mpFont->draw(mX, y, mpText[i], 0);
        y += lineHeight;
    }
    if (Boxed)
    {
        for (Sint32 i = 0; i < NumLines; i++)
        {
            if (mpFont->width(mpText[i]) > width) width = mpFont->width(mpText[i]);
        }
        DrawTransparentBox2(mX - width / 2 - ShadeMargin,
                            top - ShadeMargin,
                            width + 2 * ShadeMargin,
                            lineHeight * NumLines - mpFont->height(mpText[0]) / 2 + 2 * ShadeMargin,
                            ShadeLevel,
                            ShadeLevel,
                            ShadeLevel);
    }
}

/**
 * Copy the next word of a text. An ampersand ends a word too, and stays.
 *
 * @param text  Text to read.
 * @param word  Receives the word.
 * @return The text behind the word and its space.
 */
static const char *NextWord(const char *text, char *word)
{
    while (*text && *text != ' ' && *text != '&')
        *word++ = *text++;
    if (*text == ' ') text++;
    *word = 0;
    return text;
}

/**
 * Break a text into lines that fit the screen. An ampersand starts a new line.
 * Nothing checks that the text takes no more than MaxTextBoxLines.
 *
 * @param text  Text to break.
 */
void TextBox::setText(const char *text)
{
    char line[TextBoxLineSize];
    char word[TextBoxLineSize];
    NumLines = 0;
    const char *rest = text;
    for (Sint32 i = 0; i < MaxTextBoxLines; i++)
        strcpy(mpText[i], "");
    do
    {
        const char *next = NextWord(rest, word);
        bool lineHasText = strcmp(mpText[NumLines], "") != 0;
        sprintf(line, "%s%s%s", mpText[NumLines], lineHasText ? " " : "", word);
        if (mpFont->width(line) > MaxLineWidth)
        {
            // A single word that is too wide gets a line anyway; others are tried again on the next one.
            if (!strstr(line, " "))
            {
                strcpy(mpText[NumLines], line);
                rest = next;
                NumLines++;
            }
            else
            {
                NumLines++;
            }
        }
        else
        {
            strcpy(mpText[NumLines], line);
            rest = next;
        }
        if (*rest == '&')
        {
            rest++;
            NumLines++;
        }
    } while (*rest);
    NumLines++;
}

/**
 * Construct a question with the answer no chosen.
 *
 * @param pFont  Font to draw with.
 * @param pText  The question.
 * @param x  Center of the lines in screen pixels.
 * @param y  Center of the question in screen pixels.
 */
DialogBox::DialogBox(Font *pFont, const char *pText, Sint32 x, Sint32 y) : TextBox(pFont, pText, x, y)
{
    mpProps = new TextMenuProperties();
    mpProps->TheFont = *pFont;
    mpProps->TheFont.Scale = NormalTextScale;
    mpProps->BigScale = LargeTextScale;
    mpProps->NormalScale = NormalTextScale;
    mpYesNoMenu = new VerticalMenu2(0, y + 20, SCREENWIDTH, y + 60, JUST_CENTER, JUST_TOP, 3, true);
    Yes = new TextMenuItem(1, GameText.pYes, *mpProps);
    No = new TextMenuItem(0, GameText.pNo, *mpProps);
    mpYesNoMenu->addItem(Yes);
    mpYesNoMenu->addItem(No);
    mpYesNoMenu->activate();
    setDefault(false);
}

/**
 * Destroy the menu and its answers.
 */
DialogBox::~DialogBox()
{
    delete Yes;
    delete No;
    delete mpYesNoMenu;
    delete mpProps;
}

/**
 * Choose the answer the box starts with.
 *
 * @param yes  Start on yes.
 */
void DialogBox::setDefault(bool yes)
{
    mpYesNoMenu->setHighlighted(yes);
}

/**
 * Draw the question and its answers on a darkened screen.
 */
void DialogBox::draw()
{
    mpYesNoMenu->draw();
    TextBox::draw();
    DrawTransparentBox2(0, 0, SCREENWIDTH, SCREENHEIGHT, ShadeLevel, ShadeLevel, ShadeLevel);
}

/**
 * Animate the menu.
 */
void DialogBox::update()
{
    mpYesNoMenu->update();
}

/**
 * Move between the answers, or take one. Triangle answers no.
 *
 * @param press  Direction pressed.
 * @param pad  Pad that may answer, or BothPads.
 * @return An EDialogAnswer.
 */
Sint32 DialogBox::processPress(Sint32 press, Sint32 pad)
{
    if (press == PressUp || press == PressDown) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
    mpYesNoMenu->processPress(press);
    Sint32 first;
    Sint32 last;
    if (pad == BothPads)
    {
        first = 0;
        last = 1;
    }
    else
    {
        first = pad;
        last = pad;
    }
    for (Sint32 i = first; i <= last; i++)
    {
        if (Pad[i].X.Triggered)
        {
            SFX_PlayX(SND_BOX_ACCEPT, NormalSoundVolume, 0);
            Pad[i].X.Triggered = 0;
            if (mpYesNoMenu->getHighlighted() != 0) return DIALOG_YES;
            return DIALOG_NO;
        }
        if (Pad[i].Triangle.Triggered)
        {
            SFX_PlayX(SND_BOX_BACK, NormalSoundVolume, 0);
            Pad[i].Triangle.Triggered = 0;
            return DIALOG_NO;
        }
    }
    return DIALOG_WAITING;
}
