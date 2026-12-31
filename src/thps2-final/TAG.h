// Tag, for two players.
#ifndef TAG_INC_H
#define TAG_INC_H

#include "TYPES.h"

struct CBruce;

/** Stages of the game: before it, scoring for the first turn, and playing. */
enum ETagMode { TAG_INITIAL = 0, TAG_START = 1, TAG_PLAYING = 2 };

/** The skater who is it, whose clock runs, and the other one. */
extern CBruce *pTag_It;
extern CBruce *pTag_NotIt;

/** The stage of the game, one of ETagMode. */
extern Sint32 TagMode;

/** Let the skater who is it pass the turn on by touching the other one. */
void Tag_CheckCollisions(CBruce *pSkater);

/** Change a skater's stat for the part the skater plays in the game. */
Sint32 Tag_StatMod(CBruce *pSkater, Sint32 Stat, Sint32 Value);

/** Start a game of tag. */
void Tag_Init();

/** Pass the turn to the other skater. */
void Tag_Swap();

/** Let the scores of the first ten seconds decide who is it. */
void Tag_WhosIt();

/** Draw one player's results. */
void Tag_Stats(CBruce *skater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 wins, Sint32 losses, Sint32 streak, Sint32 high_tags, Sint32 won);

/** Draw both players' results. */
void Tag_EndingScreen();

/** Point the skater who is it to the other one with an arrow. Never called. */
void Tag_Display();

#endif // TAG_INC_H
