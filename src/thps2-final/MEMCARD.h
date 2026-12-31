// MEMCARD.h -- Files on the memory card, and the screen that saves and loads them.
#ifndef MEMCARD_INC_H
#define MEMCARD_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "CARD.h"
#include "FRONT.h"
#include "DIALOGBOX.h"
#include "FONTTOOLS.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCREENTOOLS.h"

/** Kinds of files the game keeps on a memory card. */
enum EMemFileType {
    FILETYPE_ANY = 0,
    FILETYPE_CAREER = 1,
    /** Replay of one or both players. */
    FILETYPE_1P_REPLAY = 2,
    FILETYPE_PARK = 3,
    /** No file gets this kind. */
    FILETYPE_OTHER = 4
};

/** What a memory card screen is for. */
enum EMemActionType { ACTIONTYPE_LOAD = 0, ACTIONTYPE_SAVE = 1 };

/** What is known about the card in the slot. */
enum EMemCardStatus { MEMCARDSTATUS_OK = 0, MEMCARDSTATUS_NONE = 1, MEMCARDSTATUS_UNFORMATTED = 2, MEMCARDSTATUS_ERROR = 3, MEMCARDSTATUS_NEWCARD = 4 };

/** Whether a memory card screen can go on, or waits for the card. */
enum EMemScreenStatus { SCREENSTATUS_IDLE = 0, SCREENSTATUS_PROCESSING = 1 };

/** Lengths of names, and places in the name of a file on the card. */
enum EMemFileName {
    /** Letters the player may give a file, with the terminator. */
    MEM_USER_NAME_SIZE = 33,
    /** Letter for the kind of file, behind the product code and four letters that tell files apart. */
    MEM_NAME_TYPE = 16,
    /** Two digits in base 32 that count up with each file written. */
    MEM_NAME_SEQUENCE = 17,
    MEM_NAME_END = 19
};

/** Reads the directory of the memory card and moves files to and from it. */
class MemoryCardManager : public CClass
{
public:
    MemoryCardManager();
    virtual ~MemoryCardManager();

    Sint32 LatestFile();
    Sint32 GetSequence(Sint32 index);
    void PutSequence(char *digits, Sint32 sequence);
    Sint32 GetNumFiles();
    Sint32 FileCount(Sint32 fileType);
    char *UserFriendlyFileName(Sint32 index);
    bool UserFriendlyFileNameExists(const char *name);
    bool NameExistsElsewhere(const char *name, Sint32 index);
    bool FileNameExists(char *name);
    Sint32 FindFileName(char *name);
    void GetUniqueFileName(char *fileName, EMemFileType type, const char *name);
    void MakeRandomId(const char *name, char *id);
    EMemFileType GetFileType(Sint32 index);
    void GetFileDesc(Sint32 index, char *pBuf, Sint32 *pNumBlocks);
    Sint32 NumFreeBlocks();
    Sint32 BuildFileList(EMemFileType fileType);
    void UpdateScreenStatus(EMemScreenStatus *pScreenStatus);
    EMemCardStatus GetCardStatus();
    bool Format();
    bool Delete(Sint32 index);
    void AddSaveBuffer(char *pBuffer, Sint32 dataSize);
    bool Save(char *userFriendlyName, Sint32 index, EMemFileType fileType);
    bool Load(Sint32 index, EMemFileType fileType);
    void GetHeaderString(char *pString, EMemFileType type);

    DIRENTRY mFileList[MAX_BLOCKS];
    EMemFileType mFileType[MAX_BLOCKS];
    /** Nothing uses it. */
    Sint32 mFileSize[MAX_BLOCKS];
    /** Names the player gave the files. */
    char mFileName[MAX_BLOCKS][MEM_USER_NAME_SIZE];
    /** Filled in by the card library. */
    long mFileCount;
    EMemCardStatus mCardStatus;
    Sint32 mFreeBlocks;
    /** Nothing uses it. */
    Sint32 mResetList;
    Sint32 mNumSaveBuffers;
    /** Memory written after the header, or read from behind it. */
    char *mpBuffer[4];
    Sint32 mDataSize[4];
};

/** Prompts a memory card screen can show below it. */
enum EMemPrompt { PROMPT_UPDOWN_TO_SELECT = 1, PROMPT_SQ_TO_DEL = 2, PROMPT_X_TO_ACCEPT = 4, PROMPT_TRI_TO_BACK = 8 };

/** What the buttons do on a memory card screen. */
class MemoryCardScreenPrompts : public ScreenElementList
{
public:
    MemoryCardScreenPrompts();
    ~MemoryCardScreenPrompts();
    void Show(bool show, Uint32 prompts);

    PromptScreenElement *mpPromptElement[4];
    Font mFont1;
};

/** Steps of a memory card screen. */
enum EMemScreenState {
    DISPLAYSTATUS_FILELIST = 0,
    DISPLAYSTATUS_FULLCARD = 1,
    DISPLAYSTATUS_QUERY_FORMAT = 2,
    DISPLAYSTATUS_QUERY_OVERWRITE = 3,
    DISPLAYSTATUS_QUERY_DELETE = 4,
    DISPLAYSTATUS_QUERY_NAME = 5,
    DISPLAYSTATUS_FORMATTING = 6,
    DISPLAYSTATUS_DELETING = 7,
    DISPLAYSTATUS_SAVING = 8,
    DISPLAYSTATUS_LOADING = 9,
    DISPLAYSTATUS_NOFILES = 10,
    DISPLAYSTATUS_SAVED = 11,
    DISPLAYSTATUS_FORMATTED = 12,
    DISPLAYSTATUS_FAILED = 13,
    DISPLAYSTATUS_DELETED = 14,
    DISPLAYSTATUS_NAME_EXISTS = 15
};

/** How a memory card screen ended. */
enum EMemResult { MEMRESULT_NONE = 0, MEMRESULT_DONE = 1, MEMRESULT_BACK = 2 };

/** Most files a card holds, and the empty slot below them. */
static const Sint32 MaxMemItems = MAX_BLOCKS + 1;

/** Lists the files on the card, and saves, loads or deletes one of them. */
class MemoryCardScreen : public ScreenElementList
{
public:
    MemoryCardScreen(EMemFileType fileType, Sint32 displayPrompts, EMemActionType actionType);
    virtual ~MemoryCardScreen();
    void BuildFileList();
    void update();
    void UpdateFileSelect();
    void DrawFileSelect();
    void Draw();
    Uint32 ShowsBackPrompt();
    Uint32 ShowsAcceptPrompt();
    void draw(Sint32 x, Sint32 y);
    Sint32 IsDone();
    void AddSaveBuffer(void *pBuffer, Sint32 dataSize);

    Font mFont1;
    MemoryCardManager mMemoryCardManager;
    TextScreenElement *Title;
    TextScreenElement *BlocksNeeded;
    TextScreenElement *BlocksFree;
    TextScreenElement *DeleteText;
    ScrollingMenu2 *mMenu;
    /** Look of the files that can be chosen, and of the others. */
    TextMenuProperties *mProps;
    TextMenuProperties *mGreyProps;
    /** A ColumnTextMenuItem for each file, then an item without columns for the empty slot. */
    TextMenuItem *mItem[MaxMemItems];
    EMemScreenStatus mScreenStatus;
    EMemScreenState mDisplayStatus;
    EMemFileType mDesiredFileType;
    DialogBox *Question;
    TextBox *Message;
    /** Frames left to show a message before the card is busy. */
    Sint32 mDrawDelay;
    NameControl *mpNameControl;
    EMemActionType mActionType;
    /** Frames left to show that something worked. */
    Sint32 mTimeout;
    Sint32 mExitFlag;
    MemoryCardScreenPrompts *mpPrompts;
    Uint32 PromptMask;
};

void MMU_Init(void);
void MMU_Uninit(void);
void MMU_WaitForCard(void);
Sint32 MMU_GetRequiredBlocks(EMemFileType type, EMemActionType action);
void MMU_InitSaveCareerScreen(EPausedStatus returnToState, EPausedStatus nextState, Sint32 displayPrompts);
void MMU_InitSaveVideoScreen(EPausedStatus returnToState, EPausedStatus nextState, Sint32 numPlayers, Sint32 displayPrompts);
void MMU_InitSaveParkScreen(void *pPark, Sint32 size, Sint32 displayPrompts, bool overLast);
void MMU_InitLoadCareerScreen(bool displayPrompts, bool postLoad, bool disableQuickSave);
void MMU_InitLoadVideoScreen(Sint32 displayPrompts);
void MMU_InitLoadParkScreen(void *pBuffer, Sint32 dataSize);
Sint32 MMU_UpdateIngameScreen(void);
void MMU_DrawIngameScreen(void);
bool MMU_IngameScreenExists(void);
Uint32 MMU_ShowBackPrompt(void);
Uint32 MMU_ShowAcceptPrompt(void);
EPausedStatus MMU_FreeIngameScreen(Sint32 result);
void MMU_CareerLoaded(SCareer *pCareer);
void MMU_SaveVideoToDisk(char *save_file);
Sint32 MMU_LoadVideoHeaderFromDisk(char *file_name);
bool MMU_LoadVideoFromCard(unsigned long *pReplay1, unsigned long *pReplay2, char *fileName);
Sint32 MMU_LoadVideoFromDisk(unsigned long *pBuf, unsigned long *pBuf2, char *file_name);
void MMU_GetFileName(char *name);
void MMU_GetUserFileName(char *name);
void MMU_ResetQuickSave(void);
void MMU_ToSJIS(const char *pText, char *pSJIS);
void MMU_FromSJIS(const char *pSJIS, char *pText);

/** The career has been saved since the level was started. */
extern Sint32 MMU_AlreadySavedCareer;
/** The next save of the career writes to the file named below without asking. */
extern Sint32 MMU_UseQuickSave;
/** A loaded career is put to use at once. */
extern Sint32 MMU_PostLoad;
/** The file loaded or saved next is not the one quick saves write to. */
extern Sint32 MMU_DisableQuicksave;
/** The next save of a park writes to the file named below without asking. */
extern Sint32 MMU_UseQuickParkSave;
/** How a park is saved: over its last file, or to a file that the player chooses. */
enum EParkSaveState { PARK_SAVE_NONE = 0, PARK_SAVE_OVER_LAST = 1, PARK_SAVE_CHOOSING = 2 };

/** An EParkSaveState. */
extern Sint32 MMU_SavingParkState;

/** File that the quick saves of a career write to. */
extern char MMU_QuickSaveName[32];
/** File read last. */
extern char MMU_LastFileOpen[32];
/** Name the player gave the park saved or loaded last. */
extern char MMU_LastParkName[64];
/** Name to give the file being saved. */
extern char MMU_NameToSave[32];
/** File that the quick saves of a park write to. */
extern char MMU_QuickParkSaveName[32];

#endif // MEMCARD_INC_H
