// CREDITS.cpp -- Rolls the credits over the screen. It is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CREDITS.h"
#include "CREDITSLINE.h"
#include "DBAPI.h"
#include "FILEIO.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "MAIN.h"
#include "MEM.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "REDBOOK.h"
#include "RELOC.h"
#include "SPOOL.h"
#include "UTILS.h"
#include "MENUITEMS.h"
#include "M3DSCREENELEMENT.h"
#include "COLORMENUITEM.h"
#include "FRONTTOOLS.h"

/** Most lines the credits have. */
enum { MaxCreditsLines = 1000 };

/** Most characters of a line. */
enum { MaxLineLength = 49 };

/** The credits roll by one screen line in four steps: 1 << 2. */
enum { StepsPerLineShift = 2 };

/** Color value at which a picture shows as it is. */
static const Uint8 FullBrightness = 128;

/** Added to a color of the background in each frame while it fades in. */
enum { BackgroundFadeStep = 2 };

/** Returned by CreditsTextDisplay::readLine at the end of the credits. */
enum { EndOfCredits = -1 };

/** The credits read from a text file, and how far they have rolled. */
class CreditsTextDisplay
{
public:
    CreditsTextDisplay(char *pFileName);
    ~CreditsTextDisplay();
    static void *operator new(Uint32 size) throw();
    static void operator delete(void *p);
    /** Roll on; false once the last line has passed. */
    bool update();
    void draw();
    /** Read one line and return its length, or -1 at the end of the text. */
    Sint32 readLine(char *pText);
    /** Read a command that starts a line and return its length, or 0. */
    Sint32 readCommand(char *pText);

    /** What a line of the file stands for. */
    enum { LINE_TEXT, LINE_BITMAP, LINE_MUSIC };

    /** Way rolled so far, in quarters of a screen line. */
    Sint32 mScroll;
    CreditsLine *mpLine[MaxCreditsLines];
    Sint32 mNumLines;
    /** Height of all lines. */
    Sint32 mHeight;
    /** Vertical blank of the last update. */
    Sint32 mTime;

    /** The line that was read last. */
    char mText[MaxLineLength + 1];
    Sint32 mType;
    Font *mpFont;
    /** Song to start, for a line of music. */
    Sint32 mGroup;
    Sint32 mChannel;
};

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
 * Roll the game's credits (0) or those of the music (1) until they have passed
 * or X, Triangle or Start is pressed. The background fades in meanwhile, its red
 * part before the others.
 */
void Credits_DoCredits(const Uint32 *p_in, Uint32 *p_out)
{
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sprite2 background("Creditsc.bmp", 1, 128, 128);
    background.removeFromMemory();
    background.Shaded = 1;
    background.R = 0;
    background.G = 0;
    background.B = 0;
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font1.fnt");

    char *pFileName[2] = {"credits.txt", "music.txt"};
    CreditsTextDisplay display(pFileName[*p_in]);

    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        if (Pad[0].X.Triggered || Pad[0].Triangle.Triggered || Pad[0].Start.Triggered) break;
        if (!display.update()) break;

        if (background.R < FullBrightness)
            background.R += BackgroundFadeStep;
        else
        {
            if (background.G < FullBrightness) background.G += BackgroundFadeStep;
            if (background.B < FullBrightness) background.B += BackgroundFadeStep;
        }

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

    Redbook_XAStop();
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    main_displayLoadingMessage(&CreditsTextLine::sHeadingFont, "Loading...");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2font1.fnt");
}

/** Allocate storage and zero it, rounded up to whole words. */
void *CreditsTextDisplay::operator new(Uint32 size) throw()
{
    void *pnew = Mem_New(size, SMALLHEAP, 1);
    Uint32 *p = (Uint32 *)pnew;
    Uint32 words = (size + 3) >> 2;
    for (Sint32 i = 0; i < words; i++)
        *p++ = 0;
    return pnew;
}

/** Free the storage. */
void CreditsTextDisplay::operator delete(void *p)
{
    Mem_Delete(p);
}

/** Read a file of credits and place its lines below each other, starting below the screen. */
CreditsTextDisplay::CreditsTextDisplay(char *pFileName)
{
    CreditsTextLine::sTextFont = *FontManager::GetFont("s2font2.fnt");
    CreditsTextLine::sTextFont.JustX = JUST_CENTER;
    CreditsTextLine::sTextFont.ShadowDx = 1;
    CreditsTextLine::sTextFont.ShadowDy = 1;
    CreditsTextLine::sTextFont.SpaceX = 2;
    CreditsTextLine::sTextFont.SpaceY = 2;

    CreditsTextLine::sHeadingFont = *FontManager::GetFont("s2font1.fnt");
    CreditsTextLine::sHeadingFont.JustX = JUST_CENTER;
    CreditsTextLine::sHeadingFont.ShadowDx = 3;
    CreditsTextLine::sHeadingFont.ShadowDy = 3;
    CreditsTextLine::sHeadingFont.SpaceX = 4;
    CreditsTextLine::sHeadingFont.SpaceY = 4;

    char *pFile = (char *)Mem_New(FileIO_Open(pFileName), BIGHEAP, 1, 0);
    FileIO_Load(pFile);
    FileIO_Sync();

    char *pText = pFile;
    Sint32 numLines;
    Sint32 height = 0;
    for (numLines = 0; numLines < MaxCreditsLines; numLines++)
    {
        Sint32 length = readLine(pText);
        if (length == EndOfCredits) break;
        pText += length;

        switch (mType)
        {
        case LINE_TEXT: mpLine[numLines] = new CreditsTextLine(mText, mpFont); break;
        case LINE_BITMAP: mpLine[numLines] = new CreditsBitmapLine(mText); break;
        case LINE_MUSIC: mpLine[numLines] = new CreditsMusicLine(mGroup, mChannel); break;
        }
        height += mpLine[numLines]->setup(height);
    }

    Mem_Delete(pFile);
    mHeight = height;
    mNumLines = numLines;
    mScroll = -(DbFrameBufferHeight << StepsPerLineShift);
    mTime = Vblanks;
    CreditsMusicLine::sAmPlayingASong = false;
}

/** Free the lines. */
CreditsTextDisplay::~CreditsTextDisplay()
{
    for (Sint32 i = 0; i < mNumLines; i++)
        delete mpLine[i];
}

/**
 * Roll the credits on by a quarter of a screen line for each vertical blank,
 * or by a whole one while Down is held. False once the last line has passed.
 */
bool CreditsTextDisplay::update()
{
    if (CreditsMusicLine::sAmPlayingASong) Redbook_XAUpdate();

    Sint32 elapsed = Vblanks - mTime;
    mTime = Vblanks;
    if (Pad[0].Down.Pressed)
        mScroll += elapsed << StepsPerLineShift;
    else
        mScroll += elapsed;
    return mScroll >> StepsPerLineShift <= mHeight;
}

/** Draw the lines; each one knows whether it is on the screen. */
void CreditsTextDisplay::draw()
{
    for (Sint32 i = 0; i < mNumLines; i++)
        mpLine[i]->draw(mScroll >> StepsPerLineShift);
}

/**
 * Read one line, first the commands it starts with and then its text, which is
 * a file name for a picture. Returns its length with the end of the line, or
 * EndOfCredits at the "#" that ends the credits.
 */
Sint32 CreditsTextDisplay::readLine(char *pText)
{
    Sint32 pos = 0;
    Sint32 length = 0;

    mpFont = &CreditsTextLine::sTextFont;
    mType = LINE_TEXT;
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
 * Read a command. "@f" with a digit chooses the large font, "@b" shows a
 * picture, and "@m" with two digits starts a song. The files have no others,
 * for which nothing is returned.
 */
Sint32 CreditsTextDisplay::readCommand(char *pText)
{
    if (pText[0] != '@') return 0;

    switch (pText[1])
    {
    case 'F':
    case 'f': mpFont = &CreditsTextLine::sHeadingFont; return 4;
    case 'B':
    case 'b': mType = LINE_BITMAP; return 3;
    case 'M':
    case 'm':
        mType = LINE_MUSIC;
        mGroup = pText[2] - '0';
        mChannel = pText[4] - '0';
        return 5;
    }
}

// The rest of the module.
#include "FRONTTOOLS.cpp"
