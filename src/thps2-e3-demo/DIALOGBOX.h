// Boxes with a question to answer yes or no.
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

/** A question with a menu of yes and no below it. */
class DialogBox : public CClass
{
public:
    /** Characters of the question, with the end of the string. */
    enum { TextSize = 128 };

    /** Make a question around a point, with its menu. */
    DialogBox(Font *pFont, const char *pText, Sint32 x, Sint32 y);
    /** Release the menu, its answers and their style. */
    ~DialogBox();
    /** Draw the question and its answers. */
    void draw();
    /** Animate the menu. */
    void update();
    /** Move between the answers or take one; return an EDialogAnswer. */
    Sint32 processPress(Sint32 press);

    Sint32 mX;
    Sint32 mY;
    VerticalMenu2 *mpYesNoMenu;
    TextMenuItem *Yes;
    TextMenuItem *No;
    Font *mpFont;
    char mpText[TextSize];
    TextMenuProperties *mpProps;
};

#endif // DIALOGBOX_INC_H
