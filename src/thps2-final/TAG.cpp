// Tag, for two players. The skater who is it loses time until he touches the other one.

#include "TAG.h"
#include "BAIL.h"
#include "CBRUCE.h"
#include "CCAMERA.h"
#include "CVECTOROPS.h"
#include "DB.h"
#include "FRONTSTATUS.h"
#include "GLEVEL.h"
#include "LOCALTXT.h"
#include "M3DUTILS.h"
#include "MAIN.h"
#include "MESS.h"
#include "PANEL.h"
#include "PDOUBLEBUFFER.h"
#include "PHYSICS.h"
#include "RCOSSIN.h"
#include "SCREENTOOLS.h"
#include "UTILS.h"
#include <STDIO.H>

/** How long the skaters score points for the first turn, in 60ths of a second. */
static const Sint32 TAG_START_TIME = 600;

/** Score from which the other skater's stats go no lower. */
static const Sint32 SCORE_STAT_EFFECT_RANGE = 12000;

/** Score that lowers the other skater's stats by one point. */
static const Sint32 ScorePerStatPoint = 100;

/** Score from which the skater who is it reaches no farther. */
static const Sint32 SCORE_COLLISION_EFFECT_RANGE = 2000;

/** Reach of the skater who is it with no score, and the score that adds one unit to it. */
static const Sint32 TAG_COLLISION_RADIUS = 150;
static const Sint32 ScorePerReach = 20;

/** Dark green of the arrow that points to the other skater. */
static const Sint32 ArrowColor = 0x208020;

/** The skater who is it, whose clock runs, and the other one. */
CBruce *pTag_It;
CBruce *pTag_NotIt;

/** The stage of the game, one of ETagMode. */
Sint32 TagMode;

/** Start a game: the first skater counts as it until the scores decide. */
void Tag_Init()
{
    TagMode = TAG_INITIAL;
    pTag_It = GSkater[0];
    pTag_NotIt = GSkater[1];
}

/** Show a message in the middle of a skater's part of the screen. */
static void ShowMessage(CBruce *skater, char *text)
{
    Sint16 OffsetX;
    Sint16 OffsetY;
    Panel_GetViewportMessOffset(ViewportMode * 2 + skater->mPanelData.mPlayerNum, &OffsetX, &OffsetY);
    Mess_Message(text, Messprog_Goal, 0, OffsetX, OffsetY);
}

/**
 * Lower the stats of the skater who is not it as the other one's score rises,
 * by one point for each ScorePerStatPoint, and twice as fast for speed, which
 * alone may fall below zero.
 */
Sint32 Tag_StatMod(CBruce *pSkater, Sint32 Stat, Sint32 Value)
{
    if (pSkater == pTag_It) return Value;

    Sint32 Score = pTag_It->mPanelData.mTotalScore;
    if (Score < 0) Score = 0;
    if (Score > SCORE_STAT_EFFECT_RANGE) Score = SCORE_STAT_EFFECT_RANGE;

    Sint32 Loss = Score / ScorePerStatPoint;
    Value -= Loss;
    if (Stat == STATS_SPEED)
        Value -= Loss;
    else if (Value < 0)
        Value = 0;
    return Value;
}

/** Tell both skaters who is it. */
static void ShowWhosIt()
{
    Mess_DeleteMessage(GameText.pYoureIt);
    Mess_DeleteMessage(GameText.pRunAway);
    ShowMessage(pTag_It, GameText.pYoureIt);
    ShowMessage(pTag_NotIt, GameText.pRunAway);
}

/** Pass the turn to the other skater and start both scores over. */
void Tag_Swap()
{
    CBruce *It = pTag_It;
    pTag_It = pTag_NotIt;
    pTag_NotIt = It;
    pTag_It->mPanelData.mTotalScore = 0;
    pTag_NotIt->mPanelData.mTotalScore = 0;
    pTag_It->History_Reset();
    pTag_NotIt->History_Reset();
    ShowWhosIt();
}

/**
 * Pass the turn on when the skater who is it gets close to the other one, who
 * bails. A higher score lengthens his reach. Nothing happens while he is bailing
 * himself.
 *
 * @param pSkater  Not used.
 */
void Tag_CheckCollisions(CBruce *pSkater)
{
    if (pTag_It->mInBail) return;

    CVector Between = GSkater[0]->mPos - GSkater[1]->mPos;
    Sint32 Score = pTag_It->mPanelData.mTotalScore;
    if (Score > SCORE_COLLISION_EFFECT_RANGE) Score = SCORE_COLLISION_EFFECT_RANGE;
    Sint32 Reach = Score / ScorePerReach + TAG_COLLISION_RADIUS;
    if (Between.Length() < Reach)
    {
        pTag_NotIt->Bail(DefaultBailScript, DO_LIMIT);
        Tag_Swap();
    }
}

/**
 * Before the game, give the skaters ten seconds to score. The one with fewer
 * points is it then, and chance decides a tie. Until then both have the same time
 * left.
 */
void Tag_WhosIt()
{
    if (GGame != GAME_TAG || Status == STATUS_TIMESELECT) return;

    switch (TagMode)
    {
    case TAG_INITIAL:
        ShowMessage(GSkater[0], GameText.pTenSeconds);
        ShowMessage(GSkater[1], GameText.pTenSeconds);
        TagMode = TAG_START;
        break;

    case TAG_START:
    {
        pTag_NotIt->mPlayTime = pTag_It->mPlayTime;
        Sint32 Score1 = GSkater[0]->mPanelData.mTotalScore + GSkater[0]->mPanelData.mLandedTotal;
        Sint32 Score2 = GSkater[1]->mPanelData.mTotalScore + GSkater[1]->mPanelData.mLandedTotal;
        if (XFrames > TAG_START_TIME)
        {
            TagMode = TAG_PLAYING;
            if (Score1 > Score2)
            {
                pTag_It = GSkater[1];
                pTag_NotIt = GSkater[0];
            }
            else if (Score1 < Score2)
            {
                pTag_It = GSkater[0];
                pTag_NotIt = GSkater[1];
            }
            else
            {
                if (Rnd(256) & 1)
                {
                    pTag_It = GSkater[1];
                    pTag_NotIt = GSkater[0];
                }
                else
                {
                    pTag_It = GSkater[0];
                    pTag_NotIt = GSkater[1];
                }
            }
            ShowWhosIt();
        }
        break;
    }

    case TAG_PLAYING: break;
    }
}

/**
 * Draw one player's results: wins, losses and streak, under a line that says
 * whether he won this game. The winner's line pulses. His most tags are not
 * shown.
 */
void Tag_Stats(CBruce *skater, Sint32 x, Sint32 y, Sint32 r, Sint32 g, Sint32 b, Sint32 wins, Sint32 losses, Sint32 streak, Sint32 high_tags, Sint32 won)
{
    char Number[16];
    Sint32 Pulse = Vblanks * 2 % PulsePeriod;
    if (Pulse > PulsePeriod / 2) Pulse = PulsePeriod - Pulse;

    Mess_SetTextJustify(CENTREJUSTIFY);
    if (won == 1)
    {
        Mess_SetRGB(r + Pulse, g, b + PulsePeriod / 2 - Pulse, 0);
        Mess_SetScale(ZOOM_FULLSIZE_SCALE + Pulse * 2);
        Mess_DrawText(x + 98, y + 30, GameText.pWinner, 0);
    }
    else if (won == 0)
    {
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetRGB(r, g, b, 0);
        Mess_DrawText(x + 98, y + 30, GameText.pLoser, 0);
    }

    Mess_SetRGB(r, g, b, 0);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_DrawText(x + 20, y + 80, GameText.pWins, 0);
    Mess_DrawText(x + 20, y + 100, GameText.pLosses, 0);
    Mess_DrawText(x + 20, y + 120, GameText.pStreak, 0);

    Mess_SetTextJustify(RIGHTJUSTIFY);
    sprintf(Number, "%d", wins);
    Mess_DrawText(x + 164, y + 80, Number, 0);
    sprintf(Number, "%d", losses);
    Mess_DrawText(x + 164, y + 100, Number, 0);
    sprintf(Number, "%d", streak);
    Mess_DrawText(x + 164, y + 120, Number, 0);
}

/** Draw both players' results. The one with more time left has won, and the first player a tie. */
void Tag_EndingScreen()
{
    Sint32 Won1 = 0;
    Sint32 Won2 = 0;
    if (GSkater[1]->mPlayTime > GSkater[0]->mPlayTime)
        Won2 = 1;
    else
        Won1 = 1;

    Mess_SetScale(224);
    Tag_Stats(GSkater[0], 30, 40, 128, 128, 128, GWins1, GLosses1, GStreak1, GHighTags1, Won1);
    Tag_Stats(GSkater[1], 286, 40, 128, 128, 128, GWins2, GLosses2, GStreak2, GHighTags2, Won2);
}

/** Add a triangle in one color to the front of the picture. */
static inline void DrawTriangle(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 x2, Sint32 y2, Sint32 color)
{
    POLY_F3 *pTriangle = (POLY_F3 *)pPoly;
    pPoly = (Uint32 *)(pTriangle + 1);
    setRGB0(pTriangle, color, color >> 8, color >> 16);
    setPolyF3(pTriangle);
    setXY3(pTriangle, x0, y0, x1, y1, x2, y2);
    addPrim(pDoubleBuffer->PanelOT, pTriangle);
}

/**
 * Turn a point around the arrow's tail. The screen is wider than it is high in
 * pixels, so x is stretched to keep the shape.
 */
static inline void TurnPoint(Sint32 x, Sint32 y, Sint32 angle, Sint32 &turnedX, Sint32 &turnedY)
{
    Sint32 Sin = Sine(angle);
    Sint32 Cos = Cosine(angle);
    turnedX = (x * Cos - y * Sin) / ONE * 16 / 10;
    turnedY = (x * Sin + y * Cos) / ONE;
}

/** Draw an arrow from a point of the screen. At angle 0 it points up. */
static void DrawArrow(Sint32 x, Sint32 y, Sint32 length, Sint32 headLength, Sint32 headWidth, Sint32 angle, Sint32 color)
{
    Sint32 TipX;
    Sint32 TipY;
    TurnPoint(0, -length, angle, TipX, TipY);
    DrawLine(x, y, x + TipX, y + TipY, color);

    Sint32 RightX;
    Sint32 RightY;
    Sint32 LeftX;
    Sint32 LeftY;
    TurnPoint(headWidth, headLength - length, angle, RightX, RightY);
    TurnPoint(-headWidth, headLength - length, angle, LeftX, LeftY);
    DrawTriangle(x + RightX, y + RightY, x + LeftX, y + LeftY, x + TipX, y + TipY, color);
}

/** Draw an arrow with a shadow that points a skater to the other one, as seen from his camera. */
static void DrawDirection(CBruce *skater, CBruce *other, Sint32 x, Sint32 y)
{
    CVector View = skater->mPos - skater->mpCamera->mPos;
    View.vy = 0;
    M3dUtils_NormaliseVector(&View);
    CVector Target = other->mPos - skater->mPos;
    Target.vy = 0;
    M3dUtils_NormaliseVector(&Target);
    Sint32 TargetAngle = (QuarterTurn - ratan2(Target.vz, Target.vx)) & AngleMask;
    Sint32 ViewAngle = (QuarterTurn - ratan2(View.vz, View.vx)) & AngleMask;
    Sint32 Angle = (TargetAngle - ViewAngle) & AngleMask;
    DrawArrow(x, y, 20, 7, 2, Angle, ArrowColor);
    DrawArrow(x + 1, y + 1, 20, 8, 3, Angle, 0);
}

/**
 * Show the skater who is it where the other one is, with an arrow in his part
 * of the screen. The game never calls this: the 3D arrow in Display_Viewport took
 * its place.
 */
void Tag_Display()
{
    Sint32 X1 = 128;
    Sint32 Y1 = 80;
    Sint32 X2 = 384;
    Sint32 Y2 = 80;
    if (ViewportMode == VIEWPORT_TOP_BOTTOM)
    {
        X1 = 256;
        Y1 = 30;
        X2 = 256;
        Y2 = 150;
    }
    else if (ViewportMode == VIEWPORT_CORNERS)
    {
        Y1 = 30;
        Y2 = 150;
    }

    if (pTag_It == GSkater[0])
        DrawDirection(GSkater[0], GSkater[1], X1, Y1);
    else
        DrawDirection(GSkater[1], GSkater[0], X2, Y2);
}
