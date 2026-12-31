#ifndef COMPETITION_H
#define COMPETITION_H

#include "TYPES.h"
#include "FRONT.h"

struct CCompetition;

/** Reset the entrants, judges and scores and give the opponents random places. */
void Competition_Init(void);

/** Score the player's completed heat with the five judges. */
void Competition_JudgeLogic(void);

/** Draw the five judge scores, then the averaged heat score. */
void Competition_JudgeDisplay(void);

/** Skip the judge presentation to its end. */
void Competition_FullyDisplayJudge(void);

/** Score the opponents' heat as the ladder opens and advance the ladder timer. */
void Competition_LadderLogic(void);

/** Draw the three-heat standings, revealing entrants as the ladder timer runs. */
void Competition_LadderDisplay(void);

/** Skip the ladder presentation to its end. */
void Competition_FullyDisplayLadder(void);

/** Run the win/lose screen; once Activated, set Status to the next state. */
void Competition_WinLoseLogic(EPausedStatus &Status, Sint32 &Activated);

/** Rank the entrants, award the player's medal and draw the result. */
void Competition_WinLoseDisplay(void);

/** Run the ending medal screen; once Activated, set Status to the next state. */
void Competition_EndGameLogic(EPausedStatus &Status, Sint32 &Activated);

/** Draw the end-of-competition message and the player's three medals. */
void Competition_EndGameDisplay(void);

/** Compose the marquee's level, city and heat; before the first heat reset the competition. */
void Competition_ResetMarquee(void);

/** Scroll and draw the heat marquee text. */
void Competition_MarqueeDisplay(void);

/** Report whether the player has medals from all three competitions. */
bool Competition_WonGame(void);

/** Report whether the player has gold medals from all three competitions. */
bool Competition_WonGameAllGold(void);

/** Report whether all three competition heats have finished. */
bool Competition_IsOver(void);

/** Report whether the judge presentation has finished. */
bool Competition_JudgeFullyDisplayed(void);

/** Report whether the ladder presentation has finished. */
bool Competition_LadderFullyDisplayed(void);

/** Begin the next heat and report whether another heat remains. */
bool Competition_NewHeat(void);

#endif // COMPETITION_H
