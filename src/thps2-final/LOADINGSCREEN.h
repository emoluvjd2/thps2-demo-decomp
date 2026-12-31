// The picture, text and progress bar shown while a level loads.
#ifndef LOADINGSCREEN_INC_H
#define LOADINGSCREEN_INC_H

#include "TYPES.h"

/** Which line under the picture asks for a button. */
enum ELoadingPrompt {
    /** X leaves the screen, and triangle goes back to the menus. */
    LOADINGPROMPT_BACKOUT = 0,
    /** Only backing out leaves the screen. */
    LOADINGPROMPT_BACKOUTONLY = 1,
    /** X leaves the screen. There is no way back. */
    LOADINGPROMPT_XONLY = 2
};

/** Text of a loading screen: a title and lines, ended by an empty string. */
extern char *pLevelEditorPlayText[];
extern char *pLoadingTestPlayText[];
extern char *pLoadingPracticeText[];
extern char *pLoadingSingleText[];
extern char *pLoadingTrickText[];
extern char *pLoadingHorseText[];
extern char *pLoadingGraffitiText[];
extern char *pLoadingTagText[];
extern char *pLoadingContestText[];

/** Draw a picture with a title, lines of text and the prompt over it. */
void LoadingScreen_Text(char *picture, char **lines, Uint8 prompt);

/** Stop the progress bar where it stands. */
void LoadingScreen_GaugeOff(void);

/** Draw the progress bar for the time that has gone by. */
void LoadingScreen_UpdateProgress(void);

/** Draw the progress bar, and make it slower while rails are being made. */
void LoadingScreen_UpdateProgressForRailGeneration(bool slower);

/** Copy the picture without its progress bar over the one with it. */
void LoadingScreen_RemoveBar(void);

/** Show the loading screen of the level and game about to start. */
void LoadingScreen_StartLoading(Uint8 prompt);

/** Take the bar away and wait for a button. */
void LoadingScreen_EndLoading(void);

#endif // LOADINGSCREEN_INC_H
