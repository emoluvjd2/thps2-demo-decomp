// Boxes with a message, and with a question to answer yes or no.
#ifndef DIALOGBOX_INC_H
#define DIALOGBOX_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "FONTTOOLS.h"

class VerticalMenu2;
class TextMenuItem;
class TextMenuProperties;

/** What a press did in a dialog box. */
enum EDialogAnswer { DIALOG_WAITING = 0, DIALOG_YES = 1, DIALOG_NO = 2 };

/** Most lines a text box holds. */
static const Sint32 MaxTextBoxLines = 8;

/** Characters of a line or a word of a text box, with the end of the string. */
static const Sint32 TextBoxLineSize = 128;

/** Several centered lines of text, which end at a point. */
class TextBox : public CClass
{
public:
    /** Make a box with a text that ends at a point. */
    TextBox(Font *font, const char *text, Sint32 x, Sint32 y);
    /** Destroy the box. */
    virtual ~TextBox();
    /** Draw the lines. */
    virtual void draw();
    /** Break a text into the lines of the box. */
    void setText(const char *text);

    Sint32 mX;
    Sint32 mY;
    Font *mpFont;
    char mpText[MaxTextBoxLines][TextBoxLineSize];
    Sint32 NumLines;
};

/** A question with a menu of yes and no below it. */
class DialogBox : public TextBox
{
public:
    /** Make a question that ends at a point, with its menu below. */
    DialogBox(Font *pFont, const char *pText, Sint32 x, Sint32 y);
    /** Release the menu, its answers and their style. */
    ~DialogBox();
    /** Choose the answer the box starts with. */
    void setDefault(bool yes);
    /** Draw the question and its answers. */
    void draw();
    /** Animate the menu. */
    virtual void update();
    /** Move between the answers or take one; return an EDialogAnswer. */
    Sint32 processPress(Sint32 press, Sint32 pad = 0);

    VerticalMenu2 *mpYesNoMenu;
    TextMenuItem *Yes;
    TextMenuItem *No;
    TextMenuProperties *mpProps;
};

#endif // DIALOGBOX_INC_H
