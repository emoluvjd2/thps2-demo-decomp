// CREDITS.cpp -- Rolls the credits over the screen. It is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDIO.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CREDITS.h"
#include "DBAPI.h"
#include "FILEIO.h"
#include "FONTTOOLS.h"
#include "FRONTEND2.h"
#include "IMAGE.h"
#include "MAIN.h"
#include "MEM.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "RELOC.h"
#include "SPOOL.h"
#include "UTILS.h"

/** Most lines the credits have. */
enum { MaxCreditsLines = 1000 };

/** Column in the middle of the screen. */
enum { ScreenMiddle = 256 };

/** Empty lines under each line. */
enum { LineGap = 2 };

/** Pictures drawn between two steps of the roll. */
enum { FramesPerStep = 2 };

/** Returned by CreditsTextLine::readLine at the end of the credits. */
enum { EndOfCredits = -1 };

/** The credits read from a text file, and how far they have rolled. */
class CreditsTextDisplay
{
public:
    CreditsTextDisplay();
    ~CreditsTextDisplay();
    /** Roll on; false once the last line has passed. */
    bool update();
    /** Draw the lines. */
    void draw();

    /** Way rolled so far, in screen lines. */
    Sint32 mScroll;
    CreditsTextLine *mpLine[MaxCreditsLines];
    Sint32 mNumLines;
    /** Height of all lines. */
    Sint32 mHeight;
    /** Pictures until the next step of the roll. */
    Sint32 mTime;
};

/** Reserve memory for an object of the credits, and clear it. */
void *operator new(Uint32 size) throw();

/** Free an object of the credits. */
void operator delete(void *pObject) throw();

static void Credits_CleanUp(void);

/** Tell the main program what this code module offers. */
void Credits_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = Credits_CleanUp;
    pModule->user_functions[0] = Credits_DoCredits;
}

/** Nothing is left to clean up when the module is thrown away. */
static void Credits_CleanUp(void)
{
}

/**
 * Roll the credits over their background until they have passed or X, Triangle
 * or Start is pressed.
 */
void Credits_DoCredits(const Uint32 *p_in, Uint32 *p_out)
{
    printf("Blimey!  Relocatable module actually worked!\n");
    printf("Boom boom! Boom boom!\n");

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sprite2 background("s2bgd4.bmp", 1, 128, 128);
    background.removeFromMemory();
    FontManager::LoadFont("ingame1.fnt");
    FontManager::LoadFont("credits.fnt");

    CreditsTextDisplay display;

    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        if (Pad[0].X.Triggered || Pad[0].Triangle.Triggered || Pad[0].Start.Triggered) break;
        if (!display.update()) break;

        display.draw();
        background.draw(0, 0, 0);
        DrawSync(0);
        Pause(1);

        // Show each picture for at least two vertical blanks.
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }

        Db_DisplayDraw();
        PollHost();
    }

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    FontManager::UnloadFont("credits.fnt");
    FontManager::UnloadFont("ingame1.fnt");
}

/** Reserve memory for an object of the credits, and clear it. */
void *operator new(Uint32 size) throw()
{
    void *pNew = Mem_New(size, SMALLHEAP, 1);
    Uint32 *p = (Uint32 *)pNew;
    Uint32 words = (size + 3) >> 2;
    for (Sint32 i = 0; i < words; i++)
        *p++ = 0;
    return pNew;
}

/** Free an object of the credits. */
void operator delete(void *pObject) throw()
{
    Mem_Delete(pObject);
}

/** Begin an empty line of text in the small font. */
CreditsTextLine::CreditsTextLine()
{
    mType = LINE_TEXT;
    mpSprite = 0;
    mpFont = &sFont1;
}

/** Free the picture. The font stays, as other lines use it too. */
CreditsTextLine::~CreditsTextLine()
{
    delete mpSprite;
}

/**
 * Read the line, first the commands it starts with and then its text, which is
 * a file name for a picture. Returns its length with the end of the line, or
 * EndOfCredits at the "#" that ends the credits.
 */
Sint32 CreditsTextLine::readLine(char *pText)
{
    Sint32 pos = 0;
    Sint32 length = 0;

    while (1)
    {
        Sint32 commandLength = readCommand(pText + pos);
        if (commandLength == 0) break;
        pos += commandLength;
    }

    while (length < MaxLineLength && pText[pos] != '\r' && pText[pos] != '#')
        mText[length++] = pText[pos++];
    mText[length] = 0;

    if (pText[pos] == '\r') pos += 2;
    if (pText[pos] == '#') pos = EndOfCredits;
    return pos;
}

/**
 * Read a command. "@f" with a digit chooses the large font, and "@b" shows a
 * picture. The file has no others, for which nothing is returned.
 */
Sint32 CreditsTextLine::readCommand(char *pText)
{
    if (pText[0] != '@') return 0;

    switch (pText[1])
    {
    case 'F':
    case 'f': mpFont = &sFont2; return 4;
    case 'B':
    case 'b': mType = LINE_BITMAP; return 3;
    }
}

/**
 * Place the line on the roll and return its height. An empty line is as high as
 * a "W"; a picture is loaded here and centered.
 */
Sint32 CreditsTextLine::setup(Sint32 y)
{
    mY = y;
    switch (mType)
    {
    case LINE_TEXT:
        if (mText[0] == 0)
        {
            mHeight = mpFont->height("W") + LineGap;
        }
        else
        {
            mHeight = mpFont->height(mText) + LineGap;
        }
        break;
    case LINE_BITMAP:
        mpSprite = new Sprite2(mText, 1, 0, 0);
        mpSprite->JustX = JUST_CENTER;
        mHeight = mpSprite->screenHeight() + LineGap;
        break;
    }
    return mHeight;
}

/** Draw the text or the picture if any of it is on the screen. */
void CreditsTextLine::draw(Sint32 scroll)
{
    Sint32 y = mY - scroll;
    if (y + mHeight > 0 && y < DbFrameBufferHeight)
    {
        switch (mType)
        {
        case LINE_TEXT: mpFont->draw(ScreenMiddle, y, mText, 0); break;
        case LINE_BITMAP: mpSprite->draw(ScreenMiddle, y, 0); break;
        }
    }
}

/** Read the file of the credits and place its lines below each other, starting below the screen. */
CreditsTextDisplay::CreditsTextDisplay()
{
    CreditsTextLine::sFont1 = *FontManager::GetFont("credits.fnt");
    CreditsTextLine::sFont1.JustX = JUST_CENTER;
    CreditsTextLine::sFont2 = *FontManager::GetFont("ingame1.fnt");
    CreditsTextLine::sFont2.JustX = JUST_CENTER;

    char *pFile = (char *)Mem_New(FileIO_Open("credits.txt"), BIGHEAP, 1, 0);
    FileIO_Load(pFile);
    FileIO_Sync();

    char *pText = pFile;
    Sint32 numLines;
    Sint32 height = 0;
    for (numLines = 0; numLines < MaxCreditsLines; numLines++)
    {
        mpLine[numLines] = new CreditsTextLine;
        Sint32 length = mpLine[numLines]->readLine(pText);
        if (length == EndOfCredits) break;
        pText += length;
        height += mpLine[numLines]->setup(height);
    }

    Mem_Delete(pFile);
    mNumLines = numLines;
    mHeight = height;
    mScroll = -DbFrameBufferHeight;
    mTime = FramesPerStep;
}

/** Free the lines, with the one that found the end of the text. */
CreditsTextDisplay::~CreditsTextDisplay()
{
    for (Sint32 i = 0; i < mNumLines + 1; i++)
        delete mpLine[i];
}

/** Roll the credits on by a screen line in every second picture. False once the last line has passed. */
bool CreditsTextDisplay::update()
{
    if (mTime == 0)
    {
        mTime = FramesPerStep;
        mScroll++;
    }
    mTime--;
    return mScroll <= mHeight;
}

/** Draw the lines; each one knows whether it is on the screen. */
void CreditsTextDisplay::draw()
{
    for (Sint32 i = 0; i < mNumLines; i++)
        mpLine[i]->draw(mScroll);
}
